#include "engine_base.h"
// ENGINE CONTRACT:
// Diese Engine hält internen Zustand.
// Reset erfolgt EXTERN.
// Keine Annahmen über Reset-Zeitpunkt.

struct SeqEngine13 final : EngineBase {
uint32_t step_index = 0;
const char* display_name() const override { return "ENG13"; }
void setParameter(GMParamId, float) override {}

void process_step(const EngineTimingInfo&, const NoteContext& ctx,
                  EngineNoteOnRequest* reqs, int* req_count, int req_cap) override {
    *req_count = 0;
    if (req_cap < 3) {
        ++step_index;
        return;
    }

    for (int i = 0; i < 3; ++i) {
        reqs[i] = { ctx.source_key + i * 2, ctx.source_channel,
                    1.0f, (int)(step_index + i), 0.3f };
    }
    *req_count = 3;
    ++step_index;
}

};

EngineBase* create_seq_engine_13() { return new SeqEngine13(); }

