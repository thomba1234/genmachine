// src/params/params.h
#pragma once

#include <clap/clap.h>
#include <cstdint>
#include <cstddef>
#include <cstring>

enum GMParamId : uint32_t {
    GM_001 = 0,
    GM_002 = 1,
    GM_003 = 2,
    GM_004 = 3,
    GM_005 = 4,
    GM_006 = 5,
    GM_007 = 6,
    GM_008 = 7,
    GM_009 = 8,
    GM_010 = 9,
    GM_011 = 10,
    GM_012 = 11,
    GM_013 = 12,
    GM_014 = 13,
    GM_015 = 14,
    GM_016 = 15,
    GM_017 = 16,
    GM_018 = 17,
    GM_019 = 18,
    GM_020 = 19,
    GM_021 = 20,
    GM_022 = 21,
    GM_023 = 22,
    GM_024 = 23,
    GM_025 = 24,
    GM_026 = 25,
    GM_027 = 26,
    GM_028 = 27,
    GM_029 = 28,
    GM_030 = 29,
    GM_031 = 30,
    GM_032 = 31,
    GM_033 = 32,
    GM_034 = 33,
    GM_035 = 34,
    GM_036 = 35,
    GM_037 = 36,
    GM_038 = 37,
    GM_039 = 38,
    GM_040 = 39,
    GM_041 = 40,

    GM_PARAM_COUNT = 41u
};

void gm_params_write_defaults(double* out_values, uint32_t out_count);

const clap_plugin_params_t* get_params();

