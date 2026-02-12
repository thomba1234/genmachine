// ============================================================
// GM-MOD-006 — Core Process Implementation
// FILE: core_process.cpp
// PATCHED — explicit EffectiveMode + THRU + NoteContext
// ============================================================

#include "core_process.h"

#include "state.h"
#include "state/plugin_state.h"
#include "param_processing.h"

#include <array>
#include <vector>
#include <cmath>

static inline uint32_t rng_next_u32(uint32_t& s) {
    s = s * 1664525u + 1013904223u;
    return s;
}

static inline double u32_to_unit01(uint32_t u) {
    return u / 4294967296.0;
}

enum class EffectiveMode {
    THRU,
    SEQ,
    STEP
};

clap_process_status process_block(
    GenMachineState&       state,
    const clap_process_t*  process
) {
    if (!process) return CLAP_PROCESS_CONTINUE;

    const uint32_t frames_count = process->frames_count;

    // ---------------------------------------------------------
    // Transport
    // ---------------------------------------------------------
    bool running = false;
    bool seeking = false;

    if (process->transport) {
        running =
            (process->transport->flags & CLAP_TRANSPORT_IS_PLAYING) != 0;
        seeking =
            (process->transport->flags & CLAP_TRANSPORT_IS_SEEKING) != 0;
    }

    state.transport_was_running = running;

    // ---------------------------------------------------------
    // SEEK abort
    // ---------------------------------------------------------
    if (seeking) {
        if (state.rt) {
            PluginRuntimeState& rt = *state.rt;
            for (uint32_t k = 0; k < 128; ++k) {
                if (rt.notes.active_out[k]) {
                    clap_event_note_t ev{};
                    ev.header.size     = sizeof(ev);
                    ev.header.time     = 0;
                    ev.header.space_id = CLAP_CORE_EVENT_SPACE_ID;
                    ev.header.type     = CLAP_EVENT_NOTE_OFF;
                    ev.key             = k;
                    ev.channel         = 0;
                    ev.note_id         = -1;
                    ev.port_index      = 0;
                    process->out_events->try_push(
                        process->out_events, &ev.header);
                }
                rt.notes.active_out[k] = 0;
            }
            rt.scheduler.offs_count = 0;
        }
        state.clock_phase_samples = 0;
        state.step_index          = 0;
        return CLAP_PROCESS_CONTINUE;
    }

    state.clock_phase_samples += frames_count;
    state.last_abs_sample     += frames_count;
    const int64_t abs_sample   = state.last_abs_sample;

    if (!state.rt || !state.param_values)
        return CLAP_PROCESS_CONTINUE;

    PluginRuntimeState& rt  = *state.rt;
    ParamRuntimeState&  prt = rt.params;

    // ---------------------------------------------------------
    // Pending params
    // ---------------------------------------------------------
    for (uint32_t i = 0; i < GM_PARAM_COUNT; ++i) {
        const double host_v   = state.param_values[i];
        const double active_v = prt.p_values[i];
        if (host_v != active_v) {
            prt.pending_values[i] = host_v;
            prt.pending_valid[i]  = true;
        } else {
            prt.pending_valid[i] = false;
        }
    }

    const bool freezeParams =
        (static_cast<int>(state.param_values[GM_004]) == 3);

    // ---------------------------------------------------------
    // Rate / Step
    // ---------------------------------------------------------
    static const double rateTable[] = {
        0.0,1.0,0.5,0.25,1.0/6.0,0.125,1.0/12.0,0.1875,
        1.0/16.0,1.0/24.0,1.0/32.0,1.0/48.0,1.0/64.0
    };

    int64_t step_samples = 0;
    if (process->transport &&
        process->transport->tempo > 0.0 &&
        rt.sample_rate > 0.0)
    {
        const int rateIdx =
            static_cast<int>(prt.p_values[GM_008]);
        if (rateIdx > 0 && rateIdx < 13) {
            step_samples =
                static_cast<int64_t>(
                    (rt.sample_rate * 60.0 /
                     process->transport->tempo) *
                    rateTable[rateIdx]);
        }
    }

    bool stepBoundaryHit = false;
    uint32_t t_in_block  = 0;

    if (step_samples > 0) {
        int64_t phase =
            (state.clock_phase_samples - frames_count) % step_samples;
        if (phase < 0) phase += step_samples;
        if (phase + frames_count >= step_samples) {
            t_in_block =
                static_cast<uint32_t>(step_samples - phase);
        }
        while (state.clock_phase_samples >= step_samples) {
            state.clock_phase_samples -= step_samples;
            ++state.step_index;
            stepBoundaryHit = true;
        }
    }

    if (stepBoundaryHit && !freezeParams) {
        for (uint32_t i = 0; i < GM_PARAM_COUNT; ++i) {
            if (prt.pending_valid[i]) {
                prt.p_values[i] = prt.pending_values[i];
                prt.pending_valid[i] = false;
            }
        }
    }

    // ---------------------------------------------------------
    // INPUT
    // ---------------------------------------------------------
    if (process->in_events) {
        const uint32_t ev_count =
            process->in_events->size(process->in_events);
        for (uint32_t i = 0; i < ev_count; ++i) {
            const clap_event_header_t* ev =
                process->in_events->get(process->in_events, i);
            if (!ev) continue;
            if (ev->type == CLAP_EVENT_NOTE_ON ||
                ev->type == CLAP_EVENT_NOTE_OFF)
            {
                const auto* ne =
                    reinterpret_cast<const clap_event_note_t*>(ev);
                const bool on = ev->type == CLAP_EVENT_NOTE_ON;
                rt.notes.held[ne->key] = on;
                if (on)
                    state.last_note =
                        static_cast<uint8_t>(ne->key);
            }
        }
    }

    // ---------------------------------------------------------
    // Param semantics
    // ---------------------------------------------------------
    int gm[42] = {0};
    double gmCont[42] = {0.0};
    for (uint32_t k = 1; k <= 41; ++k) {
        gm[k]     = static_cast<int>(prt.p_values[k-1]);
        gmCont[k] = prt.p_values[k-1];
    }

    std::vector<uint8_t> heldNotes;
    for (uint32_t k = 0; k < 128; ++k)
        if (rt.notes.held[k])
            heldNotes.push_back(static_cast<uint8_t>(k));

    ParamResult paramResult{};
    process_param_semantics(
        gm, gmCont,
        state.last_note,
        heldNotes,
        0,
        static_cast<uint32_t>(state.step_index),
        (state.step_index & 1) != 0,
        0.0, 0,
        paramResult
    );

    // ---------------------------------------------------------
    // EFFECTIVE MODE (CORE FIX)
    // ---------------------------------------------------------
    EffectiveMode mode;
    if (gm[2] >= 1 && gm[2] <= 5)
        mode = EffectiveMode::STEP;
    else if (gm[1] > 0)
        mode = EffectiveMode::SEQ;
    else
        mode = EffectiveMode::THRU;

    // ---------------------------------------------------------
    // THRU MODE
    // ---------------------------------------------------------
    if (mode == EffectiveMode::THRU) {
        if (process->in_events && process->out_events) {
            const uint32_t ev_count =
                process->in_events->size(process->in_events);
            for (uint32_t i = 0; i < ev_count; ++i) {
                const clap_event_header_t* ev =
                    process->in_events->get(process->in_events, i);
                if (ev &&
                    (ev->type == CLAP_EVENT_NOTE_ON ||
                     ev->type == CLAP_EVENT_NOTE_OFF))
                {
                    process->out_events->try_push(
                        process->out_events, ev);
                }
            }
        }
        return CLAP_PROCESS_CONTINUE;
    }

    // ---------------------------------------------------------
    // ENGINE (SEQ / STEP)
    // ---------------------------------------------------------
    if (stepBoundaryHit && running && state.engine_registry) {

        EngineBase* eng =
            state.engine_registry->active_engine_for_modes(
                static_cast<uint32_t>(gm[1]),
                static_cast<uint32_t>(gm[2]));

        if (eng) {
            EngineTimingInfo ti{};
            ti.t_in_block   = t_in_block;
            ti.abs_sample   = abs_sample;
            ti.step_samples = step_samples;

            std::array<uint8_t,128> chordBuf{};
            NoteContext ctx{};
            ctx.source_key = state.last_note;
            ctx.chord_keys = chordBuf.data();
            ctx.chord_key_count = 0;

            static constexpr int REQ_CAP = 128;
            std::array<EngineNoteOnRequest, REQ_CAP> reqs{};
            int req_count = 0;

            eng->process_step(
                ti, ctx, reqs.data(), &req_count, REQ_CAP);

            for (int i = 0; i < req_count; ++i) {
                const auto& r = reqs[i];
                clap_event_note_t ev{};
                ev.header.size = sizeof(ev);
                ev.header.time = t_in_block;
                ev.header.space_id = CLAP_CORE_EVENT_SPACE_ID;
                ev.header.type = CLAP_EVENT_NOTE_ON;
                ev.key = r.key;
                ev.channel = r.channel;
                ev.velocity = r.velocity;
                ev.note_id = r.note_id;
                ev.port_index = 0;
                process->out_events->try_push(
                    process->out_events, &ev.header);
            }
        }
    }

    return CLAP_PROCESS_CONTINUE;
}
