// lowexp: below level 25, a monster 10 or more levels above gives 5% of its experience.
//
// 1.06b D2Game 0x6fd1eb00, for a monster more than 5 levels above: 88, 68, 36, 15, then 5 percent; for one more than 5
// below: 81, 62, 43, 24, then 5. From level 25 a higher monster gives level / monster level instead. D2R 0x44fef0 has the
// same steps and the same percents in 256ths, except the last one above, which is 5 / 256 (2%).
#include "byte_patch.h"

namespace low_level_exp {

constexpr uint8_t In256ths(int percent) noexcept { return static_cast<uint8_t>((percent * 256 + 50) / 100); }

constexpr byte_patch::Patch Patches[] = {
    // the last two of the eleven values at 0x1d1ac68: 9 levels above, and 10 or more
    {0x1d1ac8c, "10 levels above", 8, {In256ths(15), 0, 0, 0, 5, 0, 0, 0}, {In256ths(15), 0, 0, 0, In256ths(5), 0, 0, 0}},
};

}  // namespace low_level_exp

void InstallLowLevelExp(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, low_level_exp::Patches, report, size)) {
        std::snprintf(report, size, "on: below level 25, 5%% experience from monsters 10 levels above");
    }
}
