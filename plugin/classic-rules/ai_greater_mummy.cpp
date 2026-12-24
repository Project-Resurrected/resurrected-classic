// ai-greater-mummy: Greater Mummies and Radament (AI GreaterMummy, D2R think 0x5b05a0) circle as in 1.06b D2Game 0x6fd2f6e0.
//
// With undead around and nothing to cast, a 1.06b mummy always circles its target; D2R does on 50 rolls in 100 and else waits
// 6 frames. The rest is D2R's think with 1.06b's numbers: aip1-4 must be AIParam 1-4 and aip5 25 (0x6fd2f900 looks 25 far,
// 35 for Radament; D2R adds his 10 itself). 1.09d is the same; the patch site is Resurrected 09's.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch GreaterMummyCircles[] = {
    // cmp r8d,50 / jge: the wait
    {0x5b0a2f, "wait instead of circling", 6, {0x41, 0x83, 0xf8, 0x32, 0x7d, 0x12}, {0x41, 0x83, 0xf8, 0x32, 0x90, 0x90}},
};

}  // namespace

void InstallAiGreaterMummy(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, GreaterMummyCircles, report, size)) {
        std::snprintf(report, size, "on: Greater Mummies circle as in 1.06b");
    }
}
