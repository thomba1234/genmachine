
// src/engines/engine_base.h
#pragma once

#include <cstdint>
#include "params.h"

// ============================================================
// GM-MOD-007 — Engine Base Interface (LOCKED)
//
// - Definiert den einzigen Basistyp "EngineBase".
// - Engine ist Generator: erzeugt ausschließlich Note-On-Requests.
// - Gate als gate_ratio relativ zu step_samples (G2).
// - Keine Implementierungslogik in diesem Interface.
// - CLAP-Typen dürfen nicht in Signaturen/Structs verwendet werden.
//
// KLARSTELLUNG (LOCKED):
// - Dieses Interface ist im aktuellen Code-Stand die einzige gültige Engine-Schnittstelle.
// - Es enthält keine Lifecycle/Reset/Clock-Methoden und darf ohne explizite Spec-Freigabe nicht erweitert werden.
// - Reset/Determinismus-Steuerung erfolgt außerhalb dieses Interfaces.
// ============================================================

// Timing-Informationen für einen Step-Aufruf.
struct EngineTimingInfo {
    uint32_t t_in_block;
    int64_t  abs_sample;
    int64_t  step_samples;
};

// NoteContext Contract (GM-MOD-007-PATCH-1):
// - Non-owning (borrow-only) Pointer + Count für chordifizierte Keys.
// - EDGE (Contract):
//   - Wenn chord_keys == nullptr → chord_key_count MUSS 0 sein
//   - Wenn chord_key_count == 0 → chord_keys DARF nullptr sein
struct NoteContext {
    uint8_t        source_key;
    uint8_t        source_channel;
    const uint8_t* chord_keys;
    uint32_t       chord_key_count;
};

// Note-On Request (Vorschlag) inkl. gate_ratio.
struct EngineNoteOnRequest {
    int   key;
    int   channel;
    float velocity;
    int   note_id;
    float gate_ratio;
};

// Reines Interface: nur pure virtual Methoden.
struct EngineBase {
    virtual ~EngineBase() = default;

    virtual const char* display_name() const = 0;
    virtual void setParameter(GMParamId id, float normalized) = 0;

    virtual void process_step(
        const EngineTimingInfo& timing,
        const NoteContext&      note_ctx,
        EngineNoteOnRequest*    reqs,
        int*                    req_count,
        int                     req_cap
    ) = 0;
};
