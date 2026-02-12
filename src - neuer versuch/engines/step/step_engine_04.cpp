#include "engine_base.h"
// ENGINE CONTRACT:
// Diese Engine hält internen Zustand.
// Reset erfolgt EXTERN.
// Keine Annahmen über Reset-Zeitpunkt.

struct StepEngine04 final : EngineBase {
uint32_t step_index = 0;
const char* display_name() const override { return "STEP04"; }
void setParameter(GMParamId, float) override {}

void process_step(const EngineTimingInfo&, const NoteContext& ctx,
                  EngineNoteOnRequest* reqs, int* req_count, int req_cap) override {
    *req_count = 0;
    if (!ctx.chord_keys || ctx.chord_key_count == 0 || req_cap <= 0) {
        ++step_index;
        return;
    }

    int idx = step_index % ctx.chord_key_count;
    reqs[0] = { ctx.chord_keys[idx], ctx.source_channel, 1.0f,
                (int)step_index, 0.5f };
    *req_count = 1;
    ++step_index;
}

};

EngineBase* create_step_engine_04() { return new StepEngine04(); }

