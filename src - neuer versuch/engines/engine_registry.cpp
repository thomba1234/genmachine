
// src/engines/engine_registry.cpp
#include "engine_registry.h"

// CONTRACT (GM-MOD-007-RC-PATCH-3):
// - Diese Datei implementiert nur: Engine-Factory-Instanziierung, Ownership, Mode-Auswahl.
// - Keine Chordify/Scale-Logik.
// - Keine Parameter-Propagation Policy (auch nicht für THRU).

EngineBase* create_seq_engine_01();
EngineBase* create_seq_engine_02();
EngineBase* create_seq_engine_03();
EngineBase* create_seq_engine_04();
EngineBase* create_seq_engine_05();
EngineBase* create_seq_engine_06();
EngineBase* create_seq_engine_07();
EngineBase* create_seq_engine_08();
EngineBase* create_seq_engine_09();
EngineBase* create_seq_engine_10();
EngineBase* create_seq_engine_11();
EngineBase* create_seq_engine_12();
EngineBase* create_seq_engine_13();
EngineBase* create_seq_engine_arp();
EngineBase* create_seq_engine_random();

EngineBase* create_step_engine_01();
EngineBase* create_step_engine_02();
EngineBase* create_step_engine_03();
EngineBase* create_step_engine_04();
EngineBase* create_step_engine_05();

EngineRegistry::EngineRegistry() {
    seq_engines_[0]  = create_seq_engine_01();       // Mode 1
    seq_engines_[1]  = create_seq_engine_02();       // Mode 2
    seq_engines_[2]  = create_seq_engine_03();       // Mode 3
    seq_engines_[3]  = create_seq_engine_04();       // Mode 4
    seq_engines_[4]  = create_seq_engine_05();       // Mode 5
    seq_engines_[5]  = create_seq_engine_06();       // Mode 6
    seq_engines_[6]  = create_seq_engine_07();       // Mode 7
    seq_engines_[7]  = create_seq_engine_08();       // Mode 8
    seq_engines_[8]  = create_seq_engine_09();       // Mode 9
    seq_engines_[9]  = create_seq_engine_10();       // Mode 10
    seq_engines_[10] = create_seq_engine_11();       // Mode 11
    seq_engines_[11] = create_seq_engine_12();       // Mode 12
    seq_engines_[12] = create_seq_engine_13();       // Mode 13
    seq_engines_[13] = create_seq_engine_arp();      // Mode 14
    seq_engines_[14] = create_seq_engine_random();   // Mode 15

    step_engines_[0] = create_step_engine_01();
    step_engines_[1] = create_step_engine_02();
    step_engines_[2] = create_step_engine_03();
    step_engines_[3] = create_step_engine_04();
    step_engines_[4] = create_step_engine_05();
}

EngineRegistry::~EngineRegistry() {
    for (auto* e : seq_engines_) {
        delete e;
    }
    for (auto* e : step_engines_) {
        delete e;
    }
}

EngineBase* EngineRegistry::seq_engine_for_mode(uint32_t seqModeValue) {
    if (seqModeValue == 0 || seqModeValue == 16) {
        return nullptr;
    }
    if (seqModeValue < 1 || seqModeValue > 15) {
        return nullptr;
    }
    return seq_engines_[seqModeValue - 1];
}

EngineBase* EngineRegistry::step_engine_for_mode(uint32_t stepModeValue) {
    if (stepModeValue == 0 || stepModeValue == 6) {
        return nullptr;
    }
    if (stepModeValue < 1 || stepModeValue > 5) {
        return nullptr;
    }
    return step_engines_[stepModeValue - 1];
}

EngineBase* EngineRegistry::active_engine_for_modes(uint32_t seqModeValue, uint32_t stepModeValue) {
    if (stepModeValue >= 1 && stepModeValue <= 5) {
        return step_engine_for_mode(stepModeValue);
    }
    return seq_engine_for_mode(seqModeValue);
}

const char* EngineRegistry::display_name_for_engine(const EngineBase* engine) {
    if (engine == nullptr) {
        return kThruName;
    }
    return engine->display_name();
}

