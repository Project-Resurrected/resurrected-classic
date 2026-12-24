// ai-maggot-queen: Sand Maggot Queens (AI SandMaggotQueen, D2R think 0x5b1930) rest as long as in 1.06b D2Game 0x6fd2d180.
//
// After an egg a queen rests AIParam 2 frames, the same number she takes for laying it; D2R rests 25 times that. 1.06b's tables
// keep one byte of an AIParam (Fog 0x6ff69a1d), so Coldworm's 300 is 44 frames and the other queens' 275 is 19: aip2 must be those.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch MaggotQueenRest[] = {
    // imul r8d, r8d, 25 -> 1
    {0x5b1960, "rest", 4, {0x45, 0x6b, 0xc0, 0x19}, {0x45, 0x6b, 0xc0, 0x01}},
};

}  // namespace

void InstallAiMaggotQueen(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, MaggotQueenRest, report, size)) {
        std::snprintf(report, size, "on: Maggot Queens rest as long as in 1.06b");
    }
}
