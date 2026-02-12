// src/state/plugin_state.h
#pragma once

#include <cstdint>
#include "params.h"

// GM-MOD-004a (LOCKED)
// Reiner Datencontainer für Parameter-Runtime-Storage.
// Keine Funktionen, keine Initialisierung, keine Logik.
//
// Invarianten (nur dokumentarisch):
// - Arrays sind exakt GM_PARAM_COUNT groß.
// - Wenn pending_valid[i] == false, ist pending_values[i] semantisch irrelevant.
// - freeze_params_active ist ein Datenflag; Durchsetzung findet nicht in 004a statt.

struct ParamRuntimeState {
    double p_values[GM_PARAM_COUNT];
    double pending_values[GM_PARAM_COUNT];
    bool   pending_valid[GM_PARAM_COUNT];

    uint8_t freeze_params_active; // geändert von bool auf uint8_t
};

// -----------------------------------------------------------------------------
// GM-MOD-004b (DRAFT)
// Reine Runtime-Substates als Datencontainer (ohne Logik, ohne Initialisierung).
// -----------------------------------------------------------------------------

struct ScheduledOff {
    int64_t sample;
    int16_t key;
};

struct SchedulerState {
    static constexpr int MAX_OFFS = 256;
    ScheduledOff offs[MAX_OFFS];
    int32_t offs_count; // unverändert auf int32_t
};

struct NoteSoTState {
    uint8_t held[128];
    uint8_t latched[128];
    uint8_t active_out[128];
};

struct LatchState {
    uint8_t pressed[128];
    uint8_t prev_pressed[128];
};

struct FreezeState {
    uint8_t freeze_active; // geändert von bool auf uint8_t
    uint8_t locked_notes[128];
    uint8_t frozen_out[128];
};

struct ResetState {
    uint8_t mode;
    uint8_t request_pending; // geändert von bool auf uint8_t
};

struct RNGState {
    uint32_t rng_state;
};

struct PluginRuntimeState {
    double sample_rate;
    ParamRuntimeState params;
    NoteSoTState notes;
    SchedulerState scheduler;
    LatchState latch;
    FreezeState freeze;
    ResetState reset;
    RNGState rng;
};
