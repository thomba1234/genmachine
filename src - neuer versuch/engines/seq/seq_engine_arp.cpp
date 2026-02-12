#include "engine_base.h"
// ENGINE CONTRACT:
// Diese Engine hält internen Zustand.
// Reset erfolgt EXTERN.
// Keine Annahmen über Reset-Zeitpunkt.

struct SeqEngineArp final : EngineBase {
uint32_t step_index = 0;

const char* display_name() const override { return "ARP"; }

void setParameter(GMParamId, float) override {}

void process_step(const EngineTimingInfo&, const NoteContext& ctx,
                  EngineNoteOnRequest* reqs, int* req_count, int req_cap) override {
    *req_count = 0;
    if (req_cap <= 0) return;

    int key = ctx.source_key;
    if (ctx.chord_key_count > 0 && ctx.chord_keys) {
        key = ctx.chord_keys[step_index % ctx.chord_key_count];
    }

    reqs[0] = { key, ctx.source_channel, 1.0f, (int)step_index, 0.5f };
    *req_count = 1;
    ++step_index;
}

};

EngineBase* create_seq_engine_arp() { return new SeqEngineArp(); }

