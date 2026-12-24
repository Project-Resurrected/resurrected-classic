// minions: a unique's minions keep the plain monster's level and experience.
//
// 1.06b gives 3 levels and 5 times the experience in the handler of monster modifier 4, D2Game 0x6fcdb960, and only when
// its last argument says "leader". Minions get 0 there, both when they spawn (0x6fcdd870) and when they come back with
// their area (0x6fcde1df).
// D2R passes the same argument (0x49e780 and 0x499210) but its handler 0x495390 never reads it. Champions and uniques,
// super uniques too, get 1 and keep the bonus; a champion's 2 levels and 3 times are in the same handler.
#include "byte_patch.h"

namespace minions {

constexpr byte_patch::Patch Patches[] = {
    // the first of two "is it a monster" checks -> test r8d,r8d / je 0x4954ed (return) / jmp 0x4953bc (the second check)
    {0x495399, "leader only", 11, {0x48, 0x85, 0xc9, 0x74, 0x0a, 0xe8, 0x2d, 0x66, 0xeb, 0xff, 0x83},
     {0x45, 0x85, 0xc0, 0x0f, 0x84, 0x4b, 0x01, 0x00, 0x00, 0xeb, 0x18}},
};

}  // namespace minions

void InstallMinions(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, minions::Patches, report, size)) {
        std::snprintf(report, size, "on: minions of uniques get no extra levels or experience");
    }
}
