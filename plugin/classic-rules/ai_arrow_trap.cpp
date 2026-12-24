// ai-arrow-trap: the wall traps that shoot arrows (AI Trap-RightArrow and Trap-LeftArrow, D2R thinks 0x5b5f60 and 0x5b5b40) wait
// 200 frames after a special shot, as in 1.06b D2Game 0x6fd352e0 and 0x6fd35420.
//
// 1.06b keeps both waits in one field: 30 frames after any shot, 200 after a special one. D2R writes the 200 (aip4) to a field that
// nothing reads, so its special traps shoot every 30. The patch writes it to the field the gate reads. The range and the 30 are
// cells: aip1-3 must be 6, 14, 30. 1.09d is the same; the patch sites are Resurrected 09's.
#include "byte_patch.h"

namespace {

// mov [r14+4Ch], eax -> mov [r14+44h], eax
constexpr byte_patch::Patch ArrowTrapWait[] = {
    {0x5b6057, "right trap's special wait", 4, {0x41, 0x89, 0x46, 0x4c}, {0x41, 0x89, 0x46, 0x44}},
    {0x5b5c37, "left trap's special wait", 4, {0x41, 0x89, 0x46, 0x4c}, {0x41, 0x89, 0x46, 0x44}},
};

}  // namespace

void InstallAiArrowTrap(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, ArrowTrapWait, report, size)) {
        std::snprintf(report, size, "on: arrow traps wait as in 1.06b");
    }
}
