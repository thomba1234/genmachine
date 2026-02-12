#include "engine_base.h"
// ENGINE CONTRACT:
// Diese Engine hält internen Zustand.
// Reset erfolgt EXTERN.
// Keine Annahmen über Reset-Zeitpunkt.

struct StepEngine03 final : EngineBase {
uint32_t step_index = 0;
const char* display_name() const override { return "STEP03"; }
void setParameter(GMParamId, float) override {}

void process_step(const EngineTimingInfo&, const NoteContext& ctx,
                  EngineNoteOnRequest* reqs, int* req_count, int req_cap) override {
    *req_count = 0;
    if (req_cap <= 0) return;

    float vel = (step_index % 3 == 0) ? 1.0f : 0.3f;
    reqs[0] = { ctx.source_key, ctx.source_channel, vel,
                (int)step_index, 0.5f };
    *req_count = 1;
    ++step_index;
}

};

EngineBase* create_step_engine_03() { return new StepEngine03(); }

