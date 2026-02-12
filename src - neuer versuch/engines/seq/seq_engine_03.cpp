#include "engine_base.h"
// ENGINE CONTRACT:
// Diese Engine hält internen Zustand.
// Reset erfolgt EXTERN.
// Keine Annahmen über Reset-Zeitpunkt.

struct SeqEngine03 final : EngineBase {
uint32_t step_index = 0;
const char* display_name() const override { return "ENG03"; }
void setParameter(GMParamId, float) override {}

void process_step(const EngineTimingInfo&, const NoteContext& ctx,
                  EngineNoteOnRequest* reqs, int* req_count, int req_cap) override {
    *req_count = 0;
    if (!ctx.chord_keys || ctx.chord_key_count == 0) {
        ++step_index;
        return;
    }

    int n = (int)ctx.chord_key_count;
    if (n > req_cap) n = req_cap;

    for (int i = 0; i < n; ++i) {
        reqs[i] = { ctx.chord_keys[i], ctx.source_channel, 1.0f,
                    (int)(step_index + i), 0.5f };
    }
    *req_count = n;
    ++step_index;
}

};

EngineBase* create_seq_engine_03() { return new SeqEngine03(); }

