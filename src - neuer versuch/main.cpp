#include "clap/clap.h"
#include "plugin_instance.h"
#include <cstring>

// Platform-neutral export macro (Windows/macOS/Linux)
#if defined(_WIN32) || defined(__CYGWIN__)
  #if defined(__GNUC__)
    #define GM_EXPORT __attribute__((dllexport))
  #else
    #define GM_EXPORT __declspec(dllexport)
  #endif
#elif defined(__GNUC__) && (__GNUC__ >= 4)
  #define GM_EXPORT __attribute__((visibility("default")))
#else
  #define GM_EXPORT
#endif

static const char* const kFeatures[] = {
    CLAP_PLUGIN_FEATURE_INSTRUMENT,
    CLAP_PLUGIN_FEATURE_NOTE_EFFECT,
    CLAP_PLUGIN_FEATURE_UTILITY,
    nullptr
};

const clap_plugin_descriptor_t g_desc = {
    CLAP_VERSION_INIT,
    "com.thombarath.genmachine",
    "GenMachine",
    "Thom (local)",
    "",
    "",
    "",
    "0.4",
    "GenMachine: generative MIDI instrument (Arp/Random test).",
    kFeatures
};

static uint32_t factory_count(const clap_plugin_factory_t*) {
    return 1;
}

static const clap_plugin_descriptor_t* factory_desc(const clap_plugin_factory_t*, uint32_t index) {
    if (index >= 1) {
        return nullptr;
    }
    return &g_desc;
}

static const clap_plugin_t* factory_create(const clap_plugin_factory_t*, const clap_host_t* host, const char* plugin_id) {
    if (host == nullptr) {
        return nullptr;
    }
    if (plugin_id == nullptr) {
        return nullptr;
    }
    if (std::strcmp(plugin_id, g_desc.id) != 0) {
        return nullptr;
    }
    if (!clap_version_is_compatible(host->clap_version)) {
        return nullptr;
    }

    return gm_create_plugin(host);
}

static const clap_plugin_factory_t g_factory = {
    factory_count,
    factory_desc,
    factory_create
};

static const void* entry_get_factory(const char* factory_id) {
    if (factory_id == nullptr) {
        return nullptr;
    }
    if (std::strcmp(factory_id, CLAP_PLUGIN_FACTORY_ID) != 0) {
        return nullptr;
    }
    return &g_factory;
}

extern "C" GM_EXPORT const clap_plugin_entry_t clap_entry = {
    CLAP_VERSION_INIT,
    nullptr,
    nullptr,
    entry_get_factory
};

