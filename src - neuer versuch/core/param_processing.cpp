/// =======================================================
// GM-MOD-00X — param_processing.cpp
// PURPOSE:
//   Pure semantic definition of GM_003 .. GM_041
//   NO execution, NO state mutation, NO scheduling
//   Mechanical meaning only
// =======================================================

#include "param_processing.h"

#include <algorithm>

// -------------------------------------------------------
// CONSTANTS
// -------------------------------------------------------
static constexpr uint8_t MIN_MIDI_NOTE = 0;
static constexpr uint8_t MAX_MIDI_NOTE = 127;

// -------------------------------------------------------
// HELPERS
// -------------------------------------------------------
static inline int16_t clampNote(int16_t n) {
    return std::max<int16_t>(MIN_MIDI_NOTE, std::min<int16_t>(MAX_MIDI_NOTE, n));
}

// -------------------------------------------------------
// MAIN SEMANTIC PROCESSOR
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
) {
    // ---------------------------------------------------
    // GM_003 — Reset
    // ---------------------------------------------------
    switch (gm[3]) {
        case 1: out.resetAction = ResetAction::RESET_LAST; break;
        case 2: out.resetAction = ResetAction::RESET_ALL;  break;
        default: out.resetAction = ResetAction::NONE;      break;
    }

    // ---------------------------------------------------
    // GM_004 — Freeze
    // ---------------------------------------------------
    out.freezeNotes  = (gm[4] == 1);
    out.freezeLock   = (gm[4] == 2);
    out.freezeParams = (gm[4] == 3);

    // ---------------------------------------------------
    // GM_005 — Latch
    // ---------------------------------------------------
    switch (gm[5]) {
        case 1: out.latchMode = LatchMode::HOLD;   break;
        case 2: out.latchMode = LatchMode::TOGGLE; break;
        case 3: out.latchMode = LatchMode::STACK;  break;
        case 4: out.latchMode = LatchMode::CHORD;  break;
        default: out.latchMode = LatchMode::OFF;   break;
    }

    // ---------------------------------------------------
    // GM_006 — LatchClear
    // ---------------------------------------------------
    out.latchClear = (gm[6] == 1);

    // ---------------------------------------------------
    // GM_007 — StartStop
    // ---------------------------------------------------
    switch (gm[7]) {
        case 1: out.runCommand = RunCommand::START;  break;
        case 2: out.runCommand = RunCommand::TOGGLE; break;
        default: out.runCommand = RunCommand::STOP;  break;
    }

    // ---------------------------------------------------
    // GM_008 — Rate
    // ---------------------------------------------------
    if (gm[8] == 0) {
        out.rateMode = RateMode::FREE_LEFT;
        out.hasRateFactor = false;
    } else if (gm[8] == 13) {
        out.rateMode = RateMode::FREE_RIGHT;
        out.hasRateFactor = false;
    } else {
        out.rateMode = RateMode::DIVIDED;
        out.hasRateFactor = true;

        static const double table[] = {
            0.0,
            1.0,
            0.5,
            0.25,
            1.0/6.0,
            0.125,
            1.0/12.0,
            0.1875,
            1.0/16.0,
            1.0/24.0,
            1.0/32.0,
            1.0/48.0,
            1.0/64.0
        };

        int idx = gm[8];
        if (idx < 1) idx = 1;
        if (idx > 12) idx = 12;
        out.rateFactor = table[idx];
    }

    // ---------------------------------------------------
    // GM_009 — Swing
    // ---------------------------------------------------
    out.swing = gmCont[9];

    // ---------------------------------------------------
    // GM_010 — Density raw
    // ---------------------------------------------------
    out.densityRaw = std::clamp(gmCont[10], 0.0, 1.0);

    // ---------------------------------------------------
    // GM_016 — Musicality transform
    // ---------------------------------------------------
    {
        double d = out.densityRaw;

        switch (gm[16]) {
            case 2: d = isOffbeat ? d * 0.8 : d; break;
            case 3: d = (rand01 < 0.5) ? d : d * 0.7; break;
            case 4: d = d * (0.3 + rand01 * 0.7); break;
            default: break;
        }

        d = std::clamp(d, 0.0, 1.0);
        out.densityTransformed = d;
        out.allowByDensity = (rand01 <= d);
    }

    // ---------------------------------------------------
    // GM_011 — Scale
    // ---------------------------------------------------
    out.scaleEnabled = false;
    out.scalePattern.clear();
    out.scaleRoot = lastNote % 12;

    if (gm[11] != 0 && gm[11] != 13) {
        out.scaleEnabled = true;

        if (gm[11] == 1) {
            static const int8_t maj[7] = {0,2,4,5,7,9,11};
            out.scalePattern.assign(maj, maj+7);
        } else {
            static const int8_t patterns[][7] = {
                {0,2,4,5,7,9,11},
                {0,2,3,5,7,8,10},
                {0,2,3,5,7,9,10},
                {0,1,3,5,7,8,10},
                {0,2,4,6,7,9,11},
                {0,2,4,5,7,9,10},
                {0,1,3,5,6,8,10},
                {0,2,3,5,7,8,11},
                {0,2,3,5,7,9,11},
                {0,2,4,7,9,0,0},
                {0,3,5,7,10,0,0}
            };
            static const int plen[] = {7,7,7,7,7,7,7,7,7,5,5};

            int idx = gm[11] - 2;
            if (idx < 0) idx = 0;
            if (idx > 10) idx = 10;

            out.scalePattern.assign(patterns[idx], patterns[idx] + plen[idx]);
        }
    }

    // ---------------------------------------------------
    // GM_014 — Note Selection
    // ---------------------------------------------------
    out.hasSelectedNote = false;
    out.selectedNote = 0;

    if (!heldNotes.empty()) {
        out.hasSelectedNote = true;

        switch (gm[14]) {
            case 1:
                out.selectedNote = *std::max_element(heldNotes.begin(), heldNotes.end());
                break;
            case 2:
                out.selectedNote = *std::min_element(heldNotes.begin(), heldNotes.end());
                break;
            case 3: {
                std::vector<uint8_t> sorted = heldNotes;
                std::sort(sorted.begin(), sorted.end());
                out.selectedNote = sorted[sorted.size() / 2];
                break;
            }
            case 4:
                out.selectedNote = 60;
                break;
            case 5:
                out.selectedNote = out.scaleRoot + 60;
                break;
            case 6:
            default:
                out.selectedNote = heldNotes.back();
                break;
        }
    }

    // ---------------------------------------------------
    // GM_012 — Chord
    // ---------------------------------------------------
    out.chordNotes.clear();

    if (out.hasSelectedNote) {
        int r = out.selectedNote;

        switch (gm[12]) {
            case 1:
            case 2: out.chordNotes = {r, r+4, r+7}; break;
            case 3: out.chordNotes = {r, r+3, r+7}; break;
            case 4: out.chordNotes = {r, r+2, r+7}; break;
            case 5: out.chordNotes = {r, r+5, r+7}; break;
            case 6: out.chordNotes = {r, r+4, r+7, r+11}; break;
            case 7: out.chordNotes = {r, r+3, r+7, r+10}; break;
            case 8: out.chordNotes = {r, r+4, r+7, r+10}; break;
            case 9: out.chordNotes = {r, r+3, r+6}; break;
            case 10: out.chordNotes = {r, r+4, r+8}; break;
            case 11: out.chordNotes = {r, r+7}; break;
            case 12: out.chordNotes = {r, r+7, r+12}; break;
            case 13: out.chordNotes = {r, r+4, r+7, r+9}; break;
            case 14: out.chordNotes = {r, r+3, r+7, r+9}; break;
            case 15: out.chordNotes = {r, r+1, r+2}; break;
            case 16: out.chordNotes = {r, r+12, r+24}; break;
            case 17: out.chordNotes = {r, r+7, r+19}; break;
            default: break;
        }
    }

    // ---------------------------------------------------
    // GM_013 — Poly
    // ---------------------------------------------------
    switch (gm[13]) {
        case 1: out.allowNewNote = (activeVoices < 8); break;
        case 2: out.allowNewNote = (activeVoices == 0); break;
        case 3: out.allowNewNote = true; break;
        default: out.allowNewNote = true; break;
    }

    // ---------------------------------------------------
    // GM_015 — MVoice
    // ---------------------------------------------------
    out.voicedNotes = out.chordNotes;

    if (!out.voicedNotes.empty()) {
        int root = out.selectedNote;

        switch (gm[15]) {
            case 1:
                break;
            case 2:
                for (size_t i = 1; i < out.voicedNotes.size(); ++i)
                    out.voicedNotes[i] += 12;
                break;
            case 3:
                for (size_t i = 0; i < out.voicedNotes.size(); ++i)
                    if (i % 2 == 1) out.voicedNotes[i] += 12;
                break;
            case 4:
                if (out.voicedNotes.size() > 1)
                    out.voicedNotes[1] -= 12;
                break;
            case 5:
                for (auto &n : out.voicedNotes)
                    n += (rand01 < 0.5 ? 0 : 12);
                break;
            case 6:
                for (auto &n : out.voicedNotes)
                    n = root + (root - n);
                break;
            case 7:
                for (size_t i = 0; i < out.voicedNotes.size(); ++i)
                    out.voicedNotes[i] += 12 * static_cast<int>(i);
                break;
            case 8:
                for (size_t i = 0; i < out.voicedNotes.size(); ++i)
                    out.voicedNotes[i] -= 12 * static_cast<int>(i);
                break;
            default:
                break;
        }
    }

    // ---------------------------------------------------
    // GM_017 — Octave
    // ---------------------------------------------------
    switch (gm[17]) {
        case 1: out.octaveShift = -24; break;
        case 2: out.octaveShift = -12; break;
        case 3: out.octaveShift = 0;   break;
        case 4: out.octaveShift = 12;  break;
        case 5: out.octaveShift = 24;  break;
        case 6: out.octaveShift = (static_cast<int>(randInt % 5) - 2) * 12; break;
        case 7: out.octaveShift = (stepIndex % 2 == 0) ? 12 : -12; break;
        case 8: out.octaveShift = (static_cast<int>(stepIndex % 3) - 1) * 12; break;
        default: out.octaveShift = 0; break;
    }

    for (auto &n : out.voicedNotes)
        n = clampNote(n + out.octaveShift);

    // ---------------------------------------------------
    // GM_018..GM_041 — Par passthrough
    // ---------------------------------------------------
    for (int i = 0; i < 24; ++i)
        out.par[i] = gmCont[18 + i];
}
