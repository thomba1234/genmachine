#include "engine_base.h"
// ENGINE CONTRACT:
// Diese Engine hält internen Zustand.
// Reset erfolgt EXTERN.
// Keine Annahmen über Reset-Zeitpunkt.

struct SeqEngine09 final : EngineBase {
uint32_t step_index = 0;
const char* display_name() const override { return "ENG09"; }
void setParameter(GMParamId, float) override {}

void process_step(const EngineTimingInfo&, const NoteContext& ctx,
                  EngineNoteOnRequest* reqs, int* req_count, int req_cap) override {
    *req_count = 0;
    if (step_index % 4 == 3) {
        ++step_index;
        return;
    }

    if (req_cap > 0) {
        reqs[0] = { ctx.source_key, ctx.source_channel, 1.0f,
                    (int)step_index, 0.5f };
        *req_count = 1;
    }
    ++step_index;
}

};

EngineBase* create_seq_engine_09() { return new SeqEngine09(); }

