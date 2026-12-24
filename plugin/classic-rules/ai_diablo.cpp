// ai-diablo: Diablo (D2R think 0x5c8d40) waits 10 frames when he picks nothing to do, as in 1.06b D2Game 0x6fd33e60.
//
// D2R waits 12, 8 or 4 by difficulty. The rest of his think is 1.06b's; his skill modes are cells (docs/ai-cells.md).
#include "byte_patch.h"

namespace {

// Loads 10 and jumps over the choice, to the shared idle call at 0x5c9453.
constexpr byte_patch::Patch DiabloWaits[] = {
    {0x5c9422, "the wait by difficulty", 10, {0x41, 0x0f, 0xb6, 0x4e, 0x38, 0xbe, 0x0c, 0x00, 0x00, 0x00},
     {0xbe, 0x0a, 0x00, 0x00, 0x00, 0xeb, 0x2a, 0x90, 0x90, 0x90}},
};

}  // namespace

void InstallAiDiablo(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, DiabloWaits, report, size)) {
        std::snprintf(report, size, "on: Diablo waits as in 1.06b");
    }
}
