#include "engine_base.h"
// ENGINE CONTRACT:
// Diese Engine hält internen Zustand.
// Reset erfolgt EXTERN.
// Keine Annahmen über Reset-Zeitpunkt.

struct SeqEngine12 final : EngineBase {
uint32_t step_index = 0;
const char* display_name() const override { return "ENG12"; }
void setParameter(GMParamId, float) override {}

void process_step(const EngineTimingInfo&, const NoteContext& ctx,
                  EngineNoteOnRequest* reqs, int* req_count, int req_cap) override {
    *req_count = 0;
    if (req_cap <= 0) return;

    int jump = (step_index % 3 == 0) ? 12 : 0;
    reqs[0] = { ctx.source_key + jump, ctx.source_channel, 1.0f,
                (int)step_index, 0.5f };
    *req_count = 1;
    ++step_index;
}

};

EngineBase* create_seq_engine_12() { return new SeqEngine12(); }

