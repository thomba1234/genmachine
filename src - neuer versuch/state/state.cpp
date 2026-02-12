// src/state/state.cpp
#include "state.h"
#include "plugin_instance.h"

#include <cstdint>
#include <cstring>

static constexpr char     STATE_MAGIC[4]  = { 'G', 'M', 'S', 'T' };
static constexpr uint32_t STATE_VERSION   = 2;

static bool state_save(const clap_plugin_t* plugin, const clap_ostream_t* stream);
static bool state_load(const clap_plugin_t* plugin, const clap_istream_t* stream);

// LEGACY_COMPAT init style (no designated initializers)
static const clap_plugin_state_t g_state = {
    state_save,
    state_load
};

extern "C" const clap_plugin_state_t* get_state(void)
{
    return &g_state;
}

static bool write_exact(const clap_ostream_t* stream, const void* data, uint32_t sizeBytes)
{
    const int64_t w = stream->write(stream, data, sizeBytes);
    return w == static_cast<int64_t>(sizeBytes);
}

static bool read_exact(const clap_istream_t* stream, void* data, uint32_t sizeBytes)
{
    const int64_t r = stream->read(stream, data, sizeBytes);
    return r == static_cast<int64_t>(sizeBytes);
}

static bool state_save(const clap_plugin_t* plugin, const clap_ostream_t* stream)
{
    // SoT-KLARSTELLUNG (LOCKED, pre-core):
    // - param_values[] und rt.params.* werden beide persistiert (aktueller Stand).
    // - Diese Doppelung ist bewusst "pre-core" und muss erst nach freigegebener
    //   State-Format-Spec konsolidiert werden.
    // - KEIN Format-/Version-Bump, KEINE Mapping-Tabelle, KEINE Entfernung von rt.* Persistenz.
    //   (pending_* Reproduzierbarkeit ist gefordert.)

    // WICHTIG (LOCKED, pre-core):
    // - Persistiert wird Core/Plugin-Runtime (u.a. rt.rng, rt.params, rt.notes, clock/step sofern enthalten).
    // - Engine-interner Laufzustand (z.B. engine-eigener step_index) ist NICHT Teil dieses Formats.
    // - Daher kann Save/Load Drift sichtbar machen: Core-Step/RNG sind reproduzierbar,
    //   Engine-internes Step-Timing jedoch nicht, bis Engine-State explizit belegt/persistiert wird.


    if (plugin == nullptr)
        return false;
    if (stream == nullptr)
        return false;

    // MAGIC (4 bytes)
    if (!write_exact(stream, STATE_MAGIC, static_cast<uint32_t>(sizeof(STATE_MAGIC))))
        return false;

    // VERSION (uint32)
    const uint32_t version = STATE_VERSION;
    if (!write_exact(stream, &version, static_cast<uint32_t>(sizeof(version))))
        return false;

    // PARAM_COUNT (uint32) = GM_PARAM_COUNT
    const uint32_t paramCount = static_cast<uint32_t>(GM_PARAM_COUNT);
    if (!write_exact(stream, &paramCount, static_cast<uint32_t>(sizeof(paramCount))))
        return false;

    // Payload: GM_PARAM_COUNT * double
    PluginInstance* pi = inst(plugin);
    if (pi == nullptr)
        return false;

    const uint32_t payloadBytes = static_cast<uint32_t>(sizeof(double) * GM_PARAM_COUNT);
    if (!write_exact(stream, pi->param_values, payloadBytes))
        return false;

    // Extras (GMEX v1) for PluginInstance::rt
    uint32_t extrasByteCount = 4 + 4 + (sizeof(double) * GM_PARAM_COUNT) * 2 + GM_PARAM_COUNT + 1 + (128 * 3) + sizeof(int32_t) + (SchedulerState::MAX_OFFS * (sizeof(int64_t) + sizeof(int16_t))) + 128 + (1 + 128 + 128) + (1 + 1) + sizeof(uint32_t);

    if (!write_exact(stream, &extrasByteCount, static_cast<uint32_t>(sizeof(extrasByteCount))))
        return false;

    static constexpr char EXTRAS_MAGIC[4] = { 'G', 'M', 'E', 'X' };
    if (!write_exact(stream, EXTRAS_MAGIC, static_cast<uint32_t>(sizeof(EXTRAS_MAGIC))))
        return false;

    const uint32_t extrasVersion = 1;
    if (!write_exact(stream, &extrasVersion, static_cast<uint32_t>(sizeof(extrasVersion))))
        return false;

    // Block A — ParamRuntimeState (pi->rt.params)
    if (!write_exact(stream, pi->rt.params.p_values, static_cast<uint32_t>(sizeof(double) * GM_PARAM_COUNT)))
        return false;

    if (!write_exact(stream, pi->rt.params.pending_values, static_cast<uint32_t>(sizeof(double) * GM_PARAM_COUNT)))
        return false;

    {
        uint8_t pendingValidU8[GM_PARAM_COUNT];
        for (uint32_t i = 0; i < static_cast<uint32_t>(GM_PARAM_COUNT); ++i)
            pendingValidU8[i] = pi->rt.params.pending_valid[i] ? 1u : 0u;

        if (!write_exact(stream, pendingValidU8, static_cast<uint32_t>(sizeof(pendingValidU8))))
            return false;
    }

    {
        const uint8_t freezeParamsU8 = pi->rt.params.freeze_params_active ? 1u : 0u;
        if (!write_exact(stream, &freezeParamsU8, static_cast<uint32_t>(sizeof(freezeParamsU8))))
            return false;
    }

    // Block B — NoteSoTState (pi->rt.notes)
    if (!write_exact(stream, pi->rt.notes.held, static_cast<uint32_t>(sizeof(pi->rt.notes.held))))
        return false;

    if (!write_exact(stream, pi->rt.notes.latched, static_cast<uint32_t>(sizeof(pi->rt.notes.latched))))
        return false;

    if (!write_exact(stream, pi->rt.notes.active_out, static_cast<uint32_t>(sizeof(pi->rt.notes.active_out))))
        return false;

    // Block C — SchedulerState (pi->rt.scheduler)
    if (!write_exact(stream, &pi->rt.scheduler.offs_count, static_cast<uint32_t>(sizeof(pi->rt.scheduler.offs_count))))
        return false;

    for (int i = 0; i < SchedulerState::MAX_OFFS; ++i) {
        if (!write_exact(stream, &pi->rt.scheduler.offs[i].sample, static_cast<uint32_t>(sizeof(pi->rt.scheduler.offs[i].sample))))
            return false;
        if (!write_exact(stream, &pi->rt.scheduler.offs[i].key, static_cast<uint32_t>(sizeof(pi->rt.scheduler.offs[i].key))))
            return false;
    }

    // Block D — LatchState (pi->rt.latch)
    if (!write_exact(stream, pi->rt.latch.pressed, static_cast<uint32_t>(sizeof(pi->rt.latch.pressed))))
        return false;

    // Block E — FreezeState (pi->rt.freeze)
    {
        const uint8_t freezeActiveU8 = pi->rt.freeze.freeze_active ? 1u : 0u;
        if (!write_exact(stream, &freezeActiveU8, static_cast<uint32_t>(sizeof(freezeActiveU8))))
            return false;
    }

    if (!write_exact(stream, pi->rt.freeze.locked_notes, static_cast<uint32_t>(sizeof(pi->rt.freeze.locked_notes))))
        return false;

    if (!write_exact(stream, pi->rt.freeze.frozen_out, static_cast<uint32_t>(sizeof(pi->rt.freeze.frozen_out))))
        return false;

    // Block F — ResetState (pi->rt.reset)
    if (!write_exact(stream, &pi->rt.reset.mode, static_cast<uint32_t>(sizeof(pi->rt.reset.mode))))
        return false;

    {
        const uint8_t resetReqU8 = pi->rt.reset.request_pending ? 1u : 0u;
        if (!write_exact(stream, &resetReqU8, static_cast<uint32_t>(sizeof(resetReqU8))))
            return false;
    }

    // Block G — RNGState (pi->rt.rng)
    if (!write_exact(stream, &pi->rt.rng.rng_state, static_cast<uint32_t>(sizeof(pi->rt.rng.rng_state))))
        return false;

    return true;
}

static bool state_load(const clap_plugin_t* plugin, const clap_istream_t* stream)
{
    // SoT-KLARSTELLUNG (LOCKED, pre-core):
    // - param_values[] und rt.params.* werden beide persistiert (aktueller Stand).
    // - Diese Doppelung ist bewusst "pre-core" und muss erst nach freigegebener
    //   State-Format-Spec konsolidiert werden.
    // - KEIN Format-/Version-Bump, KEINE Mapping-Tabelle, KEINE Entfernung von rt.* Persistenz.
    //   (pending_* Reproduzierbarkeit ist gefordert.)

    if (plugin == nullptr)
        return false;
    if (stream == nullptr)
        return false;

    PluginInstance* pi = inst(plugin);
    if (pi == nullptr)
        return false;

    // MAGIC (4 bytes)
    char magic[4]{};
    if (!read_exact(stream, magic, static_cast<uint32_t>(sizeof(magic))))
        return false;
    if (std::memcmp(magic, STATE_MAGIC, sizeof(STATE_MAGIC)) != 0)
        return false;

    // VERSION (uint32)
    uint32_t version = 0;
    if (!read_exact(stream, &version, static_cast<uint32_t>(sizeof(version))))
        return false;
    if (version != STATE_VERSION)
        return false;

    // PARAM_COUNT (uint32)
    uint32_t paramCount = 0;
    if (!read_exact(stream, &paramCount, static_cast<uint32_t>(sizeof(paramCount))))
        return false;
    if (paramCount != static_cast<uint32_t>(GM_PARAM_COUNT))
        return false;

    // Payload: GM_PARAM_COUNT * double  -> pi->param_values
    const uint32_t payloadBytes = static_cast<uint32_t>(sizeof(double) * GM_PARAM_COUNT);
    if (!read_exact(stream, pi->param_values, payloadBytes))
        return false;

    // Extras ByteCount (uint32) – read and ignore value except for presence.
    uint32_t extrasByteCount = 0;
    if (!read_exact(stream, &extrasByteCount, static_cast<uint32_t>(sizeof(extrasByteCount))))
        return false;

    // Extras MAGIC "GMEX"
    char extrasMagic[4]{};
    if (!read_exact(stream, extrasMagic, static_cast<uint32_t>(sizeof(extrasMagic))))
        return false;
    static constexpr char EXTRAS_MAGIC[4] = { 'G', 'M', 'E', 'X' };
    if (std::memcmp(extrasMagic, EXTRAS_MAGIC, sizeof(EXTRAS_MAGIC)) != 0)
        return false;

    // Extras VERSION (uint32)
    uint32_t extrasVersion = 0;
    if (!read_exact(stream, &extrasVersion, static_cast<uint32_t>(sizeof(extrasVersion))))
        return false;
    if (extrasVersion != 1u)
        return false;

    // Block A — ParamRuntimeState (pi->rt.params)
    if (!read_exact(stream, pi->rt.params.p_values, static_cast<uint32_t>(sizeof(double) * GM_PARAM_COUNT)))
        return false;

    if (!read_exact(stream, pi->rt.params.pending_values, static_cast<uint32_t>(sizeof(double) * GM_PARAM_COUNT)))
        return false;

    {
        uint8_t pendingValidU8[GM_PARAM_COUNT]{};
        if (!read_exact(stream, pendingValidU8, static_cast<uint32_t>(sizeof(pendingValidU8))))
            return false;
        for (uint32_t i = 0; i < static_cast<uint32_t>(GM_PARAM_COUNT); ++i)
            pi->rt.params.pending_valid[i] = pendingValidU8[i] ? true : false;
    }

    {
        uint8_t freezeParamsU8 = 0;
        if (!read_exact(stream, &freezeParamsU8, static_cast<uint32_t>(sizeof(freezeParamsU8))))
            return false;
        pi->rt.params.freeze_params_active = freezeParamsU8 ? 1u : 0u;
    }

    // Block B — NoteSoTState (pi->rt.notes)
    if (!read_exact(stream, pi->rt.notes.held, static_cast<uint32_t>(sizeof(pi->rt.notes.held))))
        return false;

    if (!read_exact(stream, pi->rt.notes.latched, static_cast<uint32_t>(sizeof(pi->rt.notes.latched))))
        return false;

    if (!read_exact(stream, pi->rt.notes.active_out, static_cast<uint32_t>(sizeof(pi->rt.notes.active_out))))
        return false;

    // Block C — SchedulerState (pi->rt.scheduler)
    if (!read_exact(stream, &pi->rt.scheduler.offs_count, static_cast<uint32_t>(sizeof(pi->rt.scheduler.offs_count))))
        return false;

    for (int i = 0; i < SchedulerState::MAX_OFFS; ++i) {
        if (!read_exact(stream, &pi->rt.scheduler.offs[i].sample, static_cast<uint32_t>(sizeof(pi->rt.scheduler.offs[i].sample))))
            return false;
        if (!read_exact(stream, &pi->rt.scheduler.offs[i].key, static_cast<uint32_t>(sizeof(pi->rt.scheduler.offs[i].key))))
            return false;
    }

    // Block D — LatchState (pi->rt.latch)
    if (!read_exact(stream, pi->rt.latch.pressed, static_cast<uint32_t>(sizeof(pi->rt.latch.pressed))))
        return false;

    // Block E — FreezeState (pi->rt.freeze)
    {
        uint8_t freezeActiveU8 = 0;
        if (!read_exact(stream, &freezeActiveU8, static_cast<uint32_t>(sizeof(freezeActiveU8))))
            return false;
        pi->rt.freeze.freeze_active = freezeActiveU8 ? 1u : 0u;
    }

    if (!read_exact(stream, pi->rt.freeze.locked_notes, static_cast<uint32_t>(sizeof(pi->rt.freeze.locked_notes))))
        return false;

    if (!read_exact(stream, pi->rt.freeze.frozen_out, static_cast<uint32_t>(sizeof(pi->rt.freeze.frozen_out))))
        return false;

    // Block F — ResetState (pi->rt.reset)
    if (!read_exact(stream, &pi->rt.reset.mode, static_cast<uint32_t>(sizeof(pi->rt.reset.mode))))
        return false;

    {
        uint8_t resetReqU8 = 0;
        if (!read_exact(stream, &resetReqU8, static_cast<uint32_t>(sizeof(resetReqU8))))
            return false;
        pi->rt.reset.request_pending = resetReqU8 ? 1u : 0u;
    }

    // Block G — RNGState (pi->rt.rng)
    if (!read_exact(stream, &pi->rt.rng.rng_state, static_cast<uint32_t>(sizeof(pi->rt.rng.rng_state))))
        return false;

    return true;
}

