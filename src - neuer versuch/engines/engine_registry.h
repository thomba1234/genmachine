// src/engines/engine_registry.h
#pragma once

#include "engine_base.h"
#include <cstdint>

// ============================================================
// ST-02 — Restart-Semantik, Engine-State nicht persistiert
// ============================================================
// SEMANTIK: Der Engine-State wird nicht im State gespeichert und
// beim Laden des States (z.B. nach Reset) wird die Engine 
// in den Zustand des Resets zurückgesetzt.
//
// **ST-02_SEMANTICS = RESTART_AS_RESET**
// **ST-02_ENGINE_STATE = NOT_PERSISTED**
// **ST-02_ON_LOAD = APPLY_RESET_MECHANIC**
//
// Dies bedeutet, dass der Engine-State bei einem Load immer wie ein 
// Reset behandelt wird, ohne dass die Engine-Parameter von einem 
// früheren Zustand wiederhergestellt werden.
//

// CONTRACT (GM-MOD-007-R-PATCH-2):
// - EngineRegistry ist ausschließlich Mode-Gatekeeper (StepMode override SeqMode) und THRU==nullptr.
// - EngineRegistry führt keine Chordify/Scale-Logik aus.
// - EngineRegistry entscheidet nicht, ob Engines bei THRU Parameter-Updates erhalten.

struct EngineRegistry {
    EngineRegistry();
    ~EngineRegistry();

    // Methode zum Abrufen des Engines basierend auf dem StepMode-Wert
    EngineBase* seq_engine_for_mode(uint32_t seqModeValue);

    // Methode zum Abrufen des Engines basierend auf dem StepMode-Wert
    EngineBase* step_engine_for_mode(uint32_t stepModeValue);

    // Methode zum Abrufen des aktiven Engines basierend auf beiden Mode-Werten
    EngineBase* active_engine_for_modes(uint32_t seqModeValue, uint32_t stepModeValue);

    // Gibt den Display-Namen einer Engine zurück
    const char* display_name_for_engine(const EngineBase* engine);

private:
    static constexpr const char* kThruName = "THRU";

    // Array zum Speichern der SeqMode Engines
    EngineBase* seq_engines_[15]{};

    // Array zum Speichern der StepMode Engines
    EngineBase* step_engines_[5]{};
};
