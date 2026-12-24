// ai-evil-hole: an Evil Hole (AI EvilHole, D2R think 0x5ae410) opens when its target is 10 or nearer, as in 1.06b D2Game 0x6fd331e0.
//
// D2R waits until 5. The rest is cells: aip1 10 (monsters in the hole) and aip2 25, because D2R lets out one every second wait and
// 1.06b one every 50 frames. 1.09d is the same.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch EvilHoleOpens[] = {
    {0x5ae472, "cmp ebx, 5", 3, {0x83, 0xfb, 0x05}, {0x83, 0xfb, 0x0a}},
};

}  // namespace

void InstallAiEvilHole(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, EvilHoleOpens, report, size)) {
        std::snprintf(report, size, "on: Evil Holes open as in 1.06b");
    }
}
