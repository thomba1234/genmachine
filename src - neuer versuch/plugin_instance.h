#pragma once

#include <cstdlib>
#include <cstring>
#include <clap/clap.h>
#include "core_process.h"
#include "params.h"
#include "state.h"
#include "state/plugin_state.h"  // Neuer Include für PluginRuntimeState
#include "engines/engine_registry.h" // M3: EngineRegistry per Plugin-Instanz (Owner)

static constexpr const char* GM_NOTE_PORT_IN_NAME  = "Notes In";
static constexpr const char* GM_NOTE_PORT_OUT_NAME = "Notes Out";

struct PluginInstance {
    clap_plugin_t plugin;
    const clap_host_t* host;
    GenMachineState state;

    // param_values:
    // Host-sichtbarer Parameterpuffer.
    double param_values[GM_PARAM_COUNT];

    // rt:
    // Interner Runtime-Container (pending/commit etc.).
    PluginRuntimeState rt;  // Neuer Member für den Aggregat-Container

    // engines:
    // M3: Per-Instanz EngineRegistry (Owner der Engines)
    EngineRegistry engines;
};

inline PluginInstance* inst(const clap_plugin_t* p) {
    return p ? static_cast<PluginInstance*>(p->plugin_data) : nullptr;
}

inline GenMachineState* st(const clap_plugin_t* p) {
    PluginInstance* i = inst(p);
    return i ? &i->state : nullptr;
}

double* gm_param_values_mut(const clap_plugin_t* plugin);
const double* gm_param_values_ro(const clap_plugin_t* plugin);
uint32_t gm_param_values_count();

const clap_plugin_t* gm_create_plugin(const clap_host_t* host);
