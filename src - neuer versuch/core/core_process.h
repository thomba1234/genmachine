// ============================================================
// GM-MOD-006 — Core Process Interface
// SCOPE: core_process.h
// STATUS: LOCKED
// ============================================================
//
// Öffentliche, stabile Entry-Point-Definition für den Core-Process.
// Definiert die minimale API-Grenze zwischen Plugin/Host und Core.
//
// VERBOTEN:
// - Implementierungslogik
// - Weitere Includes außer <clap/clap.h>
// - Parameter-, Engine- oder Runtime-State-Definitionen
// - Inline-Funktionen, Defaults, Konstanten, Strings
// ============================================================

#pragma once

#include <clap/clap.h>

// Forward Declaration — Handle auf Core-State
struct GenMachineState;

// Exakter Core-Prozess-Entry-Point (einzig erlaubt)
clap_process_status process_block(
    GenMachineState&       state,
    const clap_process_t*  process
);
