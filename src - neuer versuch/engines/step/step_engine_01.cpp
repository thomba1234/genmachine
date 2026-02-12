#include "engine_base.h"
// ENGINE CONTRACT:
// Diese Engine hält internen Zustand.
// Reset erfolgt EXTERN.
// Keine Annahmen über Reset-Zeitpunkt.

struct StepEngine01 final : EngineBase {
uint32_t step_index = 0;
const char* display_name() const override { return "STEP01"; }
void setParameter(GMParamId, float) override {}

void process_step(const EngineTimingInfo&, const NoteContext& ctx,
                  EngineNoteOnRequest* reqs, int* req_count, int req_cap) override {
    *req_count = 0;
    if (req_cap <= 0) return;

    reqs[0] = { ctx.source_key, ctx.source_channel, 1.0f,
                (int)step_index, 0.1f };
    *req_count = 1;
    ++step_index;
}

};

EngineBase* create_step_engine_01() { return new StepEngine01(); }

