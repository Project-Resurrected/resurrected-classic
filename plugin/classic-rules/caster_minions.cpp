// castermin: a unique's minions are monsters of its own class, casters too.
//
// 1.06b D2Game 0x6fcdd610 spawns the leader's class with two exceptions, Radament's skeletons (class 229 -> 3) and
// Griswold's zombies (365 -> 6). D2R 0x49ead0 takes the class from the leader's minion1 cell instead, so a shaman leads
// Fallen, a Fetish shaman Fetishes, a Greater Mummy skeletons and Lord De Seis Doom Knights.
// Only random uniques (0x499af8) and super uniques (0x49a090) call it. Normal packs read minion1 elsewhere and keep it.
#include "sig_patch.h"

namespace caster_minions {

sig_patch::Entry MinionClass {"minion class", "monsters", sig_patch::Kind::Code, 0, 0, "48 8b f8 48 85 c0 74 49 66 83 78 5a 00"};

constexpr uint32_t SkipTo = 0x51;  // from the site to test r13d,r13d (0x49eb9b), where the class is used
constexpr sig_patch::Site Sites[] = {
    {&MinionClass, 32,
     {0x48, 0x8b, 0xf8, 0x48, 0x85, 0xc0, 0x74, 0x49, 0x66, 0x83, 0x78, 0x5a, 0x00, 0x7c, 0x42, 0x48,
      0x8b, 0xcd, 0xe8, 0x7f, 0xb5, 0xea, 0xff, 0x0f, 0xb6, 0xc8, 0xe8, 0x27, 0x1f, 0xe6, 0xff, 0x48},
     {0x41, 0x81, 0xfd, 0xe5, 0x00, 0x00, 0x00,  // cmp r13d,229 (the leader's class)
      0x75, 0x06,                                // jne +6
      0x41, 0xbd, 0x03, 0x00, 0x00, 0x00,        // mov r13d,3
      0x41, 0x81, 0xfd, 0x6d, 0x01, 0x00, 0x00,  // cmp r13d,365
      0x75, 0x06,                                // jne +6
      0x41, 0xbd, 0x06, 0x00, 0x00, 0x00,        // mov r13d,6
      0xeb, SkipTo - 32}},                       // jmp to the use
};

}  // namespace caster_minions

void InstallCasterMinions(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace caster_minions;
    sig_patch::Entry* const entries[] = {&MinionClass};
    if (sig_patch::Resolve(context->exeBase, entries, report, size) && sig_patch::Apply(*context, Sites, report, size)) {
        std::snprintf(report, size, "on: a unique's minions have its own class");
    }
}
