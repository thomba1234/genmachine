// plugin_instance.cpp
#include "plugin_instance.h"
#include <cstdlib>
#include <cstring>

extern const clap_plugin_descriptor_t g_desc;

double* gm_param_values_mut(const clap_plugin_t* plugin) {
    if (plugin == nullptr) return nullptr;
    PluginInstance* i = inst(plugin);
    if (i == nullptr) return nullptr;
    return i->param_values;
}

const double* gm_param_values_ro(const clap_plugin_t* plugin) {
    if (plugin == nullptr) return nullptr;
    PluginInstance* i = inst(plugin);
    if (i == nullptr) return nullptr;
    return i->param_values;
}

uint32_t gm_param_values_count() {
    return GM_PARAM_COUNT;
}

static uint32_t note_ports_count(const clap_plugin_t*, bool) {
    return 1;
}

static bool note_ports_get(const clap_plugin_t*, uint32_t index, bool is_input, clap_note_port_info_t* info) {
    if (index != 0 || !info) {
        return false;
    }

    info->id = 0;
    info->supported_dialects = CLAP_NOTE_DIALECT_CLAP | CLAP_NOTE_DIALECT_MIDI;
    info->preferred_dialect = CLAP_NOTE_DIALECT_CLAP;
    std::strncpy(info->name, is_input ? GM_NOTE_PORT_IN_NAME : GM_NOTE_PORT_OUT_NAME, sizeof(info->name));
    info->name[sizeof(info->name) - 1] = '\0';
    return true;
}

static const clap_plugin_note_ports_t g_note_ports = {
    note_ports_count,
    note_ports_get
};

static bool plugin_init(const clap_plugin_t*) {
    return true;
}

static void plugin_destroy(const clap_plugin_t* p) {
    if (!p) return;

    PluginInstance* i = inst(p);
    if (!i) return;

    // Defined cleanup path for PluginInstance without inventing external teardown logic.
    // (No assumptions about GenMachineState internals; no process/activate/deactivate semantics changed.)
    i->host = nullptr;

    i->plugin.desc = nullptr;
    i->plugin.plugin_data = nullptr;
    i->plugin.init = nullptr;
    i->plugin.destroy = nullptr;
    i->plugin.activate = nullptr;
    i->plugin.deactivate = nullptr;
    i->plugin.start_processing = nullptr;
    i->plugin.stop_processing = nullptr;
    i->plugin.reset = nullptr;
    i->plugin.process = nullptr;
    i->plugin.get_extension = nullptr;
    i->plugin.on_main_thread = nullptr;

    delete i;
}

static bool plugin_activate(const clap_plugin_t* p, double sample_rate, uint32_t, uint32_t) {
    inst(p)->rt.sample_rate = sample_rate;
    return true;
}

static void plugin_deactivate(const clap_plugin_t*) {
}

static bool plugin_start_processing(const clap_plugin_t*) {
    return true;
}

static void plugin_stop_processing(const clap_plugin_t*) {
}

static void plugin_reset(const clap_plugin_t* p) {
    if (!p) return;

    GenMachineState* s = st(p);
    PluginInstance*  i = inst(p);
    if (!s || !i) return;

    // Re-bind runtime bridge (non-owning, same as in process)
    s->rt = &i->rt;
    s->param_values = i->param_values;

    // M3 Engine Registry bridge (non-owning)
    s->engine_registry = &i->engines;

    // Core timing state
    s->clock_phase_samples = 0;
    s->step_index = 0;
    s->last_note = 0;

    // Latch state
    std::memset(i->rt.latch.pressed, 0, sizeof(i->rt.latch.pressed));

    // Note state
    std::memset(i->rt.notes.held,       0, sizeof(i->rt.notes.held));
    std::memset(i->rt.notes.latched,    0, sizeof(i->rt.notes.latched));
    std::memset(i->rt.notes.active_out, 0, sizeof(i->rt.notes.active_out));

    // Scheduler state
    i->rt.scheduler.offs_count = 0;
    std::memset(i->rt.scheduler.offs, 0, sizeof(i->rt.scheduler.offs));

    // Freeze state
    i->rt.freeze.freeze_active = 0;
    std::memset(i->rt.freeze.locked_notes, 0, sizeof(i->rt.freeze.locked_notes));
    std::memset(i->rt.freeze.frozen_out,   0, sizeof(i->rt.freeze.frozen_out));

    // Intentionally NOT touching:
    // - param_values / rt.params.*
    // - sample_rate
    // - rng_state
}

static clap_process_status plugin_process(const clap_plugin_t* p, const clap_process_t* pr) {
    if (!p || !pr) return CLAP_PROCESS_CONTINUE;

    GenMachineState* s = st(p);
    if (!s) return CLAP_PROCESS_CONTINUE;

    PluginInstance* i = inst(p);
    if (!i) return CLAP_PROCESS_CONTINUE;

    // M2 Runtime Bridge binding (non-owning)
    s->rt = &i->rt;
    s->param_values = i->param_values;

    // M3 Engine Registry bridge (non-owning)
    s->engine_registry = &i->engines;

    return process_block(*s, pr);
}

static const void* plugin_get_extension(const clap_plugin_t*, const char* id) {
    if (!id) return nullptr;
    if (std::strcmp(id, CLAP_EXT_NOTE_PORTS) == 0) return &g_note_ports;
    if (std::strcmp(id, CLAP_EXT_PARAMS) == 0) return get_params();
    if (std::strcmp(id, CLAP_EXT_STATE) == 0) return get_state();
    return nullptr;
}

static void plugin_on_main_thread(const clap_plugin_t*) {
}

const clap_plugin_t* gm_create_plugin(const clap_host_t* host) {
    if (!host) return nullptr;

    PluginInstance* i = static_cast<PluginInstance*>(std::calloc(1, sizeof(PluginInstance)));
    if (!i) return nullptr;

    gm_params_write_defaults(i->param_values, GM_PARAM_COUNT);

    i->host = host;
    i->plugin.desc = &g_desc;
    i->plugin.plugin_data = i;
    i->plugin.init = plugin_init;
    i->plugin.destroy = plugin_destroy;
    i->plugin.activate = plugin_activate;
    i->plugin.deactivate = plugin_deactivate;
    i->plugin.start_processing = plugin_start_processing;
    i->plugin.stop_processing = plugin_stop_processing;
    i->plugin.reset = plugin_reset;
    i->plugin.process = plugin_process;
    i->plugin.get_extension = plugin_get_extension;
    i->plugin.on_main_thread = plugin_on_main_thread;

    return &i->plugin;
}

// POST-PATCH ASSERTIONS:
// - plugin_instance.cpp contains: "extern const clap_plugin_descriptor_t g_desc;"
// - plugin_instance.cpp contains: "i->plugin.desc = &g_desc;"
// - plugin_instance.cpp contains: "GM_NOTE_PORT_IN_NAME" in strncpy line
