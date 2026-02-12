// src/state/state.h
#pragma once

#include "clap/clap.h"
#include <clap/ext/state.h>
#include <cstdint>

#ifdef __cplusplus

// Forward declaration for runtime bridge (non-owning)
struct PluginRuntimeState;

// Forward declaration for M3 engine registry bridge (non-owning)
struct EngineRegistry;

// GM-MOD-006 (Core Process) — Minimaler State-Träger für Phase 1 (A-001..A-006)
// Zweck: Persistente Block-zu-Block Kontinuität für Timing/Step/Transport.
// Hinweis: KEIN PatternLength hier (A-007A bleibt separater Data-Anchor).

struct GenMachineState {
    // Clock-Phase fortschreiben (Phase in Samples)
    int64_t clock_phase_samples = 0;

    // Step-Fälligkeit / StepIndex
    int32_t step_index = 0;

    // Transport-Sprung erkennen (Vergleich über Blockgrenzen)
    int64_t last_abs_sample = 0;

    // Transport Running-State (Stop/Run/Jumps unterscheiden helfen)
    uint8_t transport_was_running = 0;

    // --- M2: lastNote Anchor (param_processing input) ---
    // Persistenter "letzter Note"-Wert über Blockgrenzen.
    // Wird im Core aus Live-Input aktualisiert (Note-On).
    uint8_t last_note = 0;

    // --- M2 Runtime Bridge (non-owning) ---
    PluginRuntimeState* rt = nullptr;
    double*             param_values = nullptr;

    // --- M3 Engine Registry Bridge (non-owning) ---
    EngineRegistry*     engine_registry = nullptr;
};

extern "C" {
#endif

const clap_plugin_state_t* get_state(void);

#ifdef __cplusplus
}
#endif

