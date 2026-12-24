// whirlwind: one attack every 4 frames, whatever the weapon, as in 1.06b.
//
// 1.06b D2Game 0x6fd3be80 makes one attack (skill Param3) at each hit frame of the skill's sequence and sets the sequence
// back to its frame 3. The next hit is its frame 7 (sequence 10, D2Common 0x6fdf5090), and a sequence plays one frame each
// game frame (speed.cpp). Weapon speed, speed bonuses and a second weapon change nothing.
// D2R 0x568f40 waits for the weapon's own attack time (0x56ac00, only Whirlwind calls it) and attacks twice with two weapons.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch Patches[] = {
    // the frames to the next attack -> mov eax,4 / ret
    {0x56ac00, "attack time", 6, {0x48, 0x89, 0x5c, 0x24, 0x18, 0x55}, {0xb8, 0x04, 0x00, 0x00, 0x00, 0xc3}},
    // the number of attacks, 1 + (two weapons): setne dil / setne cl -> nop (the registers are 0)
    {0x5691ba, "two weapons", 4, {0x40, 0x0f, 0x95, 0xc7}, {0x0f, 0x1f, 0x40, 0x00}},
    {0x5691fe, "one weapon", 3, {0x0f, 0x95, 0xc1}, {0x0f, 0x1f, 0x00}},
};

}  // namespace

void InstallWhirlwind(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, Patches, report, size)) {
        std::snprintf(report, size, "on: Whirlwind attacks every 4 frames");
    }
}
