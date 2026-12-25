// movespeed: players walk and run from 1.06b's base speed.
//
// Both games set a walk or run to WalkVelocity * (stat 67 + the faster run/walk of items)%, at least 25% (1.06b
// D2Common 0x6fdd6aa0, D2R 0x350b40). Running first adds RunVelocity * 100 / WalkVelocity - 100 to stat 67
// (0x6fdd6060, 0x34c880). Armour takes its speed cell off it, chill 50, Holy Freeze its percentage; Vigor and
// Increased Speed add theirs. Stat 67 starts at 75 for a 1.06b player (D2Game 0x6fceb0a0, and 0x6fcf8970 after a
// load), at 100 in D2R, whose table has 6 and 9 for 1.06b's 7 and 11 (merge/ports/characters.py). So 1.06b walks at 7
// * 75% = 5.25 and runs at 7 * (75 + 57)% = 9.24. Monsters start at 75 in both games. The walk and run animations take
// the same percentage, in 1.06b too.
#include "byte_patch.h"

namespace move_speed {

constexpr byte_patch::Patch Patches[] = {
    // lea edx,[r9+67] / lea r8d,[r9+100] -> 75, before the call that sets the stat
    {0xfee13, "client player", 8, {0x41, 0x8d, 0x51, 0x43, 0x45, 0x8d, 0x41, 0x64}, {0x41, 0x8d, 0x51, 0x43, 0x45, 0x8d, 0x41, 0x4b}},
    {0x420ba3, "loaded player", 8, {0x41, 0x8d, 0x51, 0x43, 0x45, 0x8d, 0x41, 0x64}, {0x41, 0x8d, 0x51, 0x43, 0x45, 0x8d, 0x41, 0x4b}},
    {0x53146d, "loaded player, second format", 8, {0x41, 0x8d, 0x51, 0x43, 0x45, 0x8d, 0x41, 0x64},
     {0x41, 0x8d, 0x51, 0x43, 0x45, 0x8d, 0x41, 0x4b}},
    // the same with r14
    {0x52d970, "new player", 8, {0x41, 0x8d, 0x56, 0x43, 0x45, 0x8d, 0x46, 0x64}, {0x41, 0x8d, 0x56, 0x43, 0x45, 0x8d, 0x46, 0x4b}},
};

}  // namespace move_speed

void InstallMoveSpeed(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, move_speed::Patches, report, size)) {
        std::snprintf(report, size, "on: players walk and run at 1.06b's speed");
    }
}
