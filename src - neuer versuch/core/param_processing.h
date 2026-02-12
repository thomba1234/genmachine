// =======================================================
// GM-MOD-00X — param_processing.h
// PURPOSE:
//   Public semantic interface for param_processing.cpp
//   Extracted without semantic changes
// =======================================================
#pragma once

#include <cstdint>
#include <vector>

// -------------------------------------------------------
// ENUMS — semantic results only
// -------------------------------------------------------
enum class ResetAction {
    NONE,
    RESET_LAST,
    RESET_ALL
};

enum class LatchMode {
    OFF,
    HOLD,
    TOGGLE,
    STACK,
    CHORD
};

enum class RunCommand {
    STOP,
    START,
    TOGGLE
};

enum class RateMode {
    DIVIDED,
    FREE_LEFT,
    FREE_RIGHT
};

// -------------------------------------------------------
// RESULT STRUCT — pure meaning container
// -------------------------------------------------------
struct ParamResult {

    ResetAction resetAction = ResetAction::NONE;

    bool freezeNotes  = false;
    bool freezeParams = false;
    bool freezeLock   = false;

    LatchMode latchMode = LatchMode::OFF;

    bool latchClear = false;

    RunCommand runCommand = RunCommand::STOP;

    RateMode rateMode = RateMode::DIVIDED;
    bool hasRateFactor = false;
    double rateFactor = 0.0;

    double swing = 0.0;

    double densityRaw = 1.0;
    double densityTransformed = 1.0;
    bool allowByDensity = true;

    bool scaleEnabled = false;
    uint8_t scaleRoot = 0;
    std::vector<int8_t> scalePattern;

    std::vector<int16_t> chordNotes;

    bool allowNewNote = true;

    bool hasSelectedNote = false;
    int16_t selectedNote = 0;

    std::vector<int16_t> voicedNotes;

    int octaveShift = 0;

    double par[24] = {0.0};
};

// -------------------------------------------------------
// MAIN SEMANTIC PROCESSOR — declaration only
// -------------------------------------------------------
void process_param_semantics(
    const int gm[42],
    const double gmCont[42],
    uint8_t lastNote,
    const std::vector<uint8_t>& heldNotes,
    uint32_t activeVoices,
    uint32_t stepIndex,
    bool isOffbeat,
    double rand01,
    uint32_t randInt,
    ParamResult& out
);
