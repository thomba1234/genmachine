// src/params/params.cpp
#include "params.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>

// -----------------------------------------------------------------------------
// Parameter name constants (unverändert strukturell)
// -----------------------------------------------------------------------------

static constexpr const char* GM_001_NAME = "SeqMode";
static constexpr const char* GM_002_NAME = "StepMode";
static constexpr const char* GM_003_NAME = "Reset";
static constexpr const char* GM_004_NAME = "Freeze";
static constexpr const char* GM_005_NAME = "Latch";
static constexpr const char* GM_006_NAME = "LatchClear";
static constexpr const char* GM_007_NAME = "StartStop";
static constexpr const char* GM_008_NAME = "Rate";
static constexpr const char* GM_009_NAME = "Swing";
static constexpr const char* GM_010_NAME = "Density";
static constexpr const char* GM_011_NAME = "Scale";
static constexpr const char* GM_012_NAME = "Chord";
static constexpr const char* GM_013_NAME = "Poly";
static constexpr const char* GM_014_NAME = "Note";
static constexpr const char* GM_015_NAME = "MVoice";
static constexpr const char* GM_016_NAME = "MMusical";
static constexpr const char* GM_017_NAME = "Octave";

static constexpr const char* GM_018_NAME = "Par01";
static constexpr const char* GM_019_NAME = "Par02";
static constexpr const char* GM_020_NAME = "Par03";
static constexpr const char* GM_021_NAME = "Par04";
static constexpr const char* GM_022_NAME = "Par05";
static constexpr const char* GM_023_NAME = "Par06";
static constexpr const char* GM_024_NAME = "Par07";
static constexpr const char* GM_025_NAME = "Par08";
static constexpr const char* GM_026_NAME = "Par09";
static constexpr const char* GM_027_NAME = "Par10";
static constexpr const char* GM_028_NAME = "Par11";
static constexpr const char* GM_029_NAME = "Par12";
static constexpr const char* GM_030_NAME = "Par13";
static constexpr const char* GM_031_NAME = "Par14";
static constexpr const char* GM_032_NAME = "Par15";
static constexpr const char* GM_033_NAME = "Par16";
static constexpr const char* GM_034_NAME = "Par17";
static constexpr const char* GM_035_NAME = "Par18";
static constexpr const char* GM_036_NAME = "Par19";
static constexpr const char* GM_037_NAME = "Par20";
static constexpr const char* GM_038_NAME = "Par21";
static constexpr const char* GM_039_NAME = "Par22";
static constexpr const char* GM_040_NAME = "Par23";
static constexpr const char* GM_041_NAME = "Par24";

// -----------------------------------------------------------------------------
// Display Tables (index-aligned, keine Generierung)
// -----------------------------------------------------------------------------

static const char* kSeqModeText[] = {
    "THRU",   // 0
    "S01",    // 1
    "S02",    // 2
    "S03",    // 3
    "S04",    // 4
    "S05",    // 5
    "S06",    // 6
    "S07",    // 7
    "S08",    // 8
    "S09",    // 9
    "S10",    // 10
    "S11",    // 11
    "S12",    // 12
    "S13",    // 13
    "ARP",    // 14
    "RND",    // 15
    "THRU"    // 16
};

static const char* kStepModeText[] = {
    "THRU","ST1","ST2","ST3","ST4","ST5","THRU"
};

static const char* kResetText[] = { "OFF","LAST","ALL","OFF" };
static const char* kFreezeText[] = { "OFF","NOTES","LOCK","PRM","OFF" };
static const char* kLatchText[] = { "OFF","HOLD","TGL","STK","CHRD","OFF" };
static const char* kLatchClearText[] = { "OFF","CLR" };
static const char* kStartStopText[] = { "STOP","START","TGL" };

static const char* kRateText[] = {
    "FREE","1/1","1/2","1/4","1/4T","1/8","1/8T","1/8.",
    "1/16","1/16T","1/32","1/32T","1/64","FREE"
};

static const char* kScaleText[] = {
    "OFF","AUTO","MAJ","MIN","DOR","PHR","LYD","MIX",
    "LOC","HMIN","MMIN","PMAJ","PMIN","OFF"
};

static const char* kChordText[] = {
    "OFF","AUTO","MAJ","MIN","S2","S4","M7","m7","7",
    "DIM","AUG","5","PWR","6","m6","CLST","OCT","5STK","OFF"
};

static const char* kPolyText[] = { "OFF","AUTO","MONO","POLY","OFF" };
static const char* kNoteText[] = { "AUTO","TOP","BOT","SMRT","C","ROOT","AUTO" };
static const char* kMVoiceText[] = {
    "OFF","CLS","OPN","SPR","DRP","RND","MIR","UP","DN","OFF"
};

static const char* kMMusicalText[] = {
    "OFF","STBL","GRV","MUS","WILD","OFF"
};

static const char* kOctaveText[] = {
    "OFF","-2","-1","0","+1","+2","RND","BNC","CYC","OFF"
};

static const char* kParText[] = { "OFF","OFF" };

// -----------------------------------------------------------------------------
// Param Count
// -----------------------------------------------------------------------------

static uint32_t params_count(const clap_plugin_t*)
{
    return GM_PARAM_COUNT;
}

// -----------------------------------------------------------------------------
// Param Info
// -----------------------------------------------------------------------------

static bool params_get_info(const clap_plugin_t* plugin, uint32_t index, clap_param_info_t* info)
{
    (void)plugin;

    if (info == nullptr)
        return false;

    if (index >= GM_PARAM_COUNT)
        return false;

    std::memset(info, 0, sizeof(*info));
    info->id = index;
    info->flags = CLAP_PARAM_IS_AUTOMATABLE;
    info->default_value = 0.0;

    switch (index)
    {
        case GM_001:
            std::strncpy(info->name, GM_001_NAME, sizeof(info->name));
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0; info->max_value = 16; info->step_count = 17;
            info->flags |= CLAP_PARAM_IS_STEPPED;
            break;

        case GM_002:
            std::strncpy(info->name, GM_002_NAME, sizeof(info->name));
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0; info->max_value = 6; info->step_count = 7;
            info->flags |= CLAP_PARAM_IS_STEPPED;
            break;

        case GM_003:
            std::strncpy(info->name, GM_003_NAME, sizeof(info->name));
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0; info->max_value = 3; info->step_count = 4;
            info->flags |= CLAP_PARAM_IS_STEPPED;
            break;

        case GM_004:
            std::strncpy(info->name, GM_004_NAME, sizeof(info->name));
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0; info->max_value = 4; info->step_count = 5;
            info->flags |= CLAP_PARAM_IS_STEPPED;
            break;

        case GM_005:
            std::strncpy(info->name, GM_005_NAME, sizeof(info->name));
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0; info->max_value = 5; info->step_count = 6;
            info->flags |= CLAP_PARAM_IS_STEPPED;
            break;

        case GM_006:
            std::strncpy(info->name, GM_006_NAME, sizeof(info->name));
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0; info->max_value = 1; info->step_count = 2;
            info->flags |= CLAP_PARAM_IS_STEPPED;
            break;

        case GM_007:
            std::strncpy(info->name, GM_007_NAME, sizeof(info->name));
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0; info->max_value = 2; info->step_count = 3;
            info->flags |= CLAP_PARAM_IS_STEPPED;
            break;

        case GM_008:
            std::strncpy(info->name, GM_008_NAME, sizeof(info->name));
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0; info->max_value = 13; info->step_count = 14;
            info->flags |= CLAP_PARAM_IS_STEPPED;
            break;

        case GM_009:
            std::strncpy(info->name, GM_009_NAME, sizeof(info->name));
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0.0; info->max_value = 1.0; info->step_count = 0;
            break;

        case GM_010:
            std::strncpy(info->name, GM_010_NAME, sizeof(info->name));
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0.0; info->max_value = 1.0; info->step_count = 0;
            break;

        case GM_011:
            std::strncpy(info->name, GM_011_NAME, sizeof(info->name));
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0; info->max_value = 13; info->step_count = 14;
            info->flags |= CLAP_PARAM_IS_STEPPED;
            break;

        case GM_012:
            std::strncpy(info->name, GM_012_NAME, sizeof(info->name));
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0; info->max_value = 18; info->step_count = 19;
            info->flags |= CLAP_PARAM_IS_STEPPED;
            break;

        case GM_013:
            std::strncpy(info->name, GM_013_NAME, sizeof(info->name));
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0; info->max_value = 4; info->step_count = 5;
            info->flags |= CLAP_PARAM_IS_STEPPED;
            break;

        case GM_014:
            std::strncpy(info->name, GM_014_NAME, sizeof(info->name));
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0; info->max_value = 6; info->step_count = 7;
            info->flags |= CLAP_PARAM_IS_STEPPED;
            break;

        case GM_015:
            std::strncpy(info->name, GM_015_NAME, sizeof(info->name));
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0; info->max_value = 9; info->step_count = 10;
            info->flags |= CLAP_PARAM_IS_STEPPED;
            break;

        case GM_016:
            std::strncpy(info->name, GM_016_NAME, sizeof(info->name));
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0; info->max_value = 5; info->step_count = 6;
            info->flags |= CLAP_PARAM_IS_STEPPED;
            break;

        case GM_017:
            std::strncpy(info->name, GM_017_NAME, sizeof(info->name));
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0; info->max_value = 9; info->step_count = 10;
            info->flags |= CLAP_PARAM_IS_STEPPED;
            break;

        case GM_018: case GM_019: case GM_020: case GM_021:
        case GM_022: case GM_023: case GM_024: case GM_025:
        case GM_026: case GM_027: case GM_028: case GM_029:
        case GM_030: case GM_031: case GM_032: case GM_033:
        case GM_034: case GM_035: case GM_036: case GM_037:
        case GM_038: case GM_039: case GM_040: case GM_041:
            std::snprintf(info->name, sizeof(info->name), "Par%02u", index - GM_018 + 1);
            info->name[sizeof(info->name) - 1] = '\0';
            info->min_value = 0; info->max_value = 1; info->step_count = 0;
            break;
    }

    return true;
}

// -----------------------------------------------------------------------------
// Value → Text
// -----------------------------------------------------------------------------

static bool params_value_to_text(const clap_plugin_t* plugin, clap_id id,
                                 double value, char* buffer, uint32_t size)
{
    if (!plugin || !buffer || size == 0)
        return false;

    if (static_cast<uint32_t>(id) >= GM_PARAM_COUNT)
        return false;

    // Meta holen -> robust clampen auch wenn der Host "Quatsch" liefert
    clap_param_info_t info{};
    if (!params_get_info(plugin, static_cast<uint32_t>(id), &info))
        return false;

    // Clamp auf Meta-Range
    double v = std::clamp(value, info.min_value, info.max_value);

    // Floats (GM_009/GM_010): Prozentanzeige nach Clamp (0.1)
    if (id == GM_009 || id == GM_010) {
        int p = static_cast<int>(std::round(v * 100.0));
        if (p < 0) p = 0;
        if (p > 100) p = 100;
        std::snprintf(buffer, size, "%d%%", p);
        buffer[size - 1] = '\0';
        return true;
    }

    // Stepped: nach Clamp runden, dann Indexbereich clampen
    if (info.flags & CLAP_PARAM_IS_STEPPED)
        v = std::round(v);

    int vi   = static_cast<int>(v);
    int vmin = static_cast<int>(info.min_value);
    int vmax = static_cast<int>(info.max_value);
    if (vi < vmin) vi = vmin;
    if (vi > vmax) vi = vmax;

    const char* text = nullptr;

    switch (static_cast<uint32_t>(id))
    {
        case GM_001: {
            const int n = static_cast<int>(sizeof(kSeqModeText) / sizeof(kSeqModeText[0]));
            if (vi < 0) vi = 0; if (vi >= n) vi = n - 1;
            text = kSeqModeText[vi];
            break;
        }
        case GM_002: {
            const int n = static_cast<int>(sizeof(kStepModeText) / sizeof(kStepModeText[0]));
            if (vi < 0) vi = 0; if (vi >= n) vi = n - 1;
            text = kStepModeText[vi];
            break;
        }
        case GM_003: {
            const int n = static_cast<int>(sizeof(kResetText) / sizeof(kResetText[0]));
            if (vi < 0) vi = 0; if (vi >= n) vi = n - 1;
            text = kResetText[vi];
            break;
        }
        case GM_004: {
            const int n = static_cast<int>(sizeof(kFreezeText) / sizeof(kFreezeText[0]));
            if (vi < 0) vi = 0; if (vi >= n) vi = n - 1;
            text = kFreezeText[vi];
            break;
        }
        case GM_005: {
            const int n = static_cast<int>(sizeof(kLatchText) / sizeof(kLatchText[0]));
            if (vi < 0) vi = 0; if (vi >= n) vi = n - 1;
            text = kLatchText[vi];
            break;
        }
        case GM_006: {
            const int n = static_cast<int>(sizeof(kLatchClearText) / sizeof(kLatchClearText[0]));
            if (vi < 0) vi = 0; if (vi >= n) vi = n - 1;
            text = kLatchClearText[vi];
            break;
        }
        case GM_007: {
            const int n = static_cast<int>(sizeof(kStartStopText) / sizeof(kStartStopText[0]));
            if (vi < 0) vi = 0; if (vi >= n) vi = n - 1;
            text = kStartStopText[vi];
            break;
        }
        case GM_008: {
            const int n = static_cast<int>(sizeof(kRateText) / sizeof(kRateText[0]));
            if (vi < 0) vi = 0; if (vi >= n) vi = n - 1;
            text = kRateText[vi];
            break;
        }

        case GM_011: {
            const int n = static_cast<int>(sizeof(kScaleText) / sizeof(kScaleText[0]));
            if (vi < 0) vi = 0; if (vi >= n) vi = n - 1;
            text = kScaleText[vi];
            break;
        }
        case GM_012: {
            const int n = static_cast<int>(sizeof(kChordText) / sizeof(kChordText[0]));
            if (vi < 0) vi = 0; if (vi >= n) vi = n - 1;
            text = kChordText[vi];
            break;
        }
        case GM_013: {
            const int n = static_cast<int>(sizeof(kPolyText) / sizeof(kPolyText[0]));
            if (vi < 0) vi = 0; if (vi >= n) vi = n - 1;
            text = kPolyText[vi];
            break;
        }
        case GM_014: {
            const int n = static_cast<int>(sizeof(kNoteText) / sizeof(kNoteText[0]));
            if (vi < 0) vi = 0; if (vi >= n) vi = n - 1;
            text = kNoteText[vi];
            break;
        }
        case GM_015: {
            const int n = static_cast<int>(sizeof(kMVoiceText) / sizeof(kMVoiceText[0]));
            if (vi < 0) vi = 0; if (vi >= n) vi = n - 1;
            text = kMVoiceText[vi];
            break;
        }
        case GM_016: {
            const int n = static_cast<int>(sizeof(kMMusicalText) / sizeof(kMMusicalText[0]));
            if (vi < 0) vi = 0; if (vi >= n) vi = n - 1;
            text = kMMusicalText[vi];
            break;
        }
        case GM_017: {
            const int n = static_cast<int>(sizeof(kOctaveText) / sizeof(kOctaveText[0]));
            if (vi < 0) vi = 0; if (vi >= n) vi = n - 1;
            text = kOctaveText[vi];
            break;
        }

        case GM_018: case GM_019: case GM_020: case GM_021:
        case GM_022: case GM_023: case GM_024: case GM_025:
        case GM_026: case GM_027: case GM_028: case GM_029:
        case GM_030: case GM_031: case GM_032: case GM_033:
        case GM_034: case GM_035: case GM_036: case GM_037:
        case GM_038: case GM_039: case GM_040: case GM_041: {
            const int n = static_cast<int>(sizeof(kParText) / sizeof(kParText[0]));
            if (vi < 0) vi = 0; if (vi >= n) vi = n - 1;
            text = kParText[vi];
            break;
        }

        default:
            return false;
    }

    std::strncpy(buffer, text, size);
    buffer[size - 1] = '\0';
    return true;
}

// -----------------------------------------------------------------------------
// Value Handling
// -----------------------------------------------------------------------------

static bool params_get_value(const clap_plugin_t* plugin, clap_id id, double* value)
{
    if (plugin == nullptr)
        return false;

    if (value == nullptr)
        return false;

    const double* values = gm_param_values_ro(plugin);
    if (values == nullptr)
        return false;

    const uint32_t count = gm_param_values_count();
    if (static_cast<uint32_t>(id) >= count)
        return false;

    *value = values[static_cast<uint32_t>(id)];
    return true;
}

static bool params_set_value(const clap_plugin_t* plugin, clap_id id, double value)
{
    if (plugin == nullptr)
        return false;

    double* values = gm_param_values_mut(plugin);
    if (values == nullptr)
        return false;

    const uint32_t count = gm_param_values_count();
    if (static_cast<uint32_t>(id) >= count)
        return false;

    clap_param_info_t info{};
    if (!params_get_info(plugin, static_cast<uint32_t>(id), &info))
        return false;

    double v = std::clamp(value, info.min_value, info.max_value);
    if (info.flags & CLAP_PARAM_IS_STEPPED)
        v = std::round(v);

    values[static_cast<uint32_t>(id)] = v;
    return true;
}

// -----------------------------------------------------------------------------
// CLAP Params Struct
// -----------------------------------------------------------------------------

static const clap_plugin_params_t g_params = {
    params_count,
    params_get_info,
    params_get_value,
    params_set_value,
    params_value_to_text,
    nullptr,
    nullptr
};

const clap_plugin_params_t* get_params()
{
    return &g_params;
}
