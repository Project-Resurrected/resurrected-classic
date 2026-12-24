// ai-corrupt-archer: Corrupt Archers (AI CorruptArcher, D2R think 0x5ad600) step 9 tiles at a time, as in 1.06b D2Game 0x6fd2eb70.
//
// They come closer beyond 10 and run in beyond 20 less 3 per difficulty, 9 tiles either way. D2R uses its thresholds, aip8 and
// aip5, for the distance too. The rest is D2R's think with 1.06b's numbers (docs/ai-cells.md).
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch ArcherSteps[] = {
    {0x5ad7c6, "closes in aip8", 8, {0x45, 0x0f, 0xb6, 0x8f, 0xba, 0x00, 0x00, 0x00}, {0x41, 0xb9, 0x09, 0x00, 0x00, 0x00, 0x66, 0x90}},
    {0x5ad809, "runs aip5", 8, {0x45, 0x0f, 0xb6, 0x8f, 0xa8, 0x00, 0x00, 0x00}, {0x41, 0xb9, 0x09, 0x00, 0x00, 0x00, 0x66, 0x90}},
};

}  // namespace

void InstallAiCorruptArcher(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, ArcherSteps, report, size)) {
        std::snprintf(report, size, "on: Corrupt Archers step as in 1.06b");
    }
}
