// championdamage: a champion's highest damage doubles and its lowest stays, as in 1.06b.
//
// 1.06b D2Game 0x6fcdc250 doubles stat 22 (highest damage) and the attack rating. `strong` (0x6fcdbdb0) doubles both ends.
// D2R 0x495500 gives a champion stat 25 (damagepercent), which raises both; stat 17 raises only the highest (0x44d882). Its
// halving for class 118, the Gloams, in both handlers is not in 1.06b. The percents are monumod's constants 10 and 11.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch Patches[] = {
    {0x495686, "champion damage stat", 4, {0x41, 0x8d, 0x51, 0x19}, {0x41, 0x8d, 0x51, 0x11}},  // lea edx,[r9+25] -> 17
    {0x495672, "champion Gloam", 2, {0x75, 0x09}, {0xeb, 0x09}},                                // jne -> jmp
    {0x4962ba, "strong Gloam", 2, {0x75, 0x09}, {0xeb, 0x09}},
};

}  // namespace

void InstallChampionDamage(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, Patches, report, size)) {
        std::snprintf(report, size, "on: a champion doubles its highest damage only");
    }
}
