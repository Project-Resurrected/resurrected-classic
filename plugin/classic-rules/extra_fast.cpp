// extrafast: Extra Fast adds at most 60% speed, and the leader attacks twice as fast.
//
// 1.06b D2Game 0x6fcdbf20 adds 0x800 / velocity - 128 to the speed (stat 67), 60 at most, and 10 where that is negative.
// Its last argument says "leader", and only then the attack rate (stat 68) gets +100. Every monster has 100 to start with.
// D2R 0x496300 allows 100, gives at least 10 and leaves the attack rate alone. It is handed the same argument (0x49e780 and
// 0x49e860 pass 1, 0x499210 passes 0 for minions) and ignores it. Both stats set the animation rate and go to the client
// (UpdateAnimRate and Send Other in itemstatcost).
#include "sig_patch.h"

namespace extra_fast {

sig_patch::Entry Handler {"Extra Fast", "monsters", sig_patch::Kind::Code, 0, 0,
                          "40 57 48 83 ec 20 48 8b f9 48 85 c9 74 0a e8 ?? ?? ?? ?? 83 f8 01"};
sig_patch::Entry AddStat {"add to a stat", "stats", sig_patch::Kind::Rip, 1, 5, "e8 ?? ?? ?? ?? c6 46 08 00 44 89 36"};
constexpr uint8_t HandlerStart[] = {0x40, 0x57, 0x48, 0x83, 0xec, 0x20, 0x48, 0x8b, 0xf9, 0x48, 0x85, 0xc9};

constexpr int32_t Speed = 67, AttackRate = 68, LeaderAttackRate = 100;
constexpr int Velocity = 0x68;  // int16 in the monstats record

constexpr int32_t SpeedBonus(int32_t velocity) noexcept {
    if (velocity <= 0) {
        return 0;
    }
    const int32_t bonus = 0x800 / velocity - 0x80;
    return bonus < 0 ? 10 : bonus > 60 ? 60 : bonus;
}

using HandlerFn = void (*)(d2r::Unit* monster, int32_t modifier, int32_t leader) noexcept;
HandlerFn g_original = nullptr;

void Hooked(d2r::Unit* monster, int32_t, int32_t leader) noexcept {
    if (monster == nullptr || d2r::At<int32_t>(monster, d2r::rva::UnitType) != d2r::rva::UnitMonster) {
        return;
    }
    const auto* const record = d2r::Engine<const uint8_t* (*)(uint32_t, int32_t) noexcept>(d2r::sig::MonStatsRecord)(
        d2r::api.unitDataFlag(monster), d2r::At<int32_t>(monster, d2r::rva::UnitClassId));
    if (record == nullptr) {
        return;
    }
    const auto add = d2r::Engine<void (*)(d2r::Unit*, int32_t, int32_t, int32_t) noexcept>(AddStat);
    if (const int32_t bonus = SpeedBonus(d2r::At<int16_t>(record, Velocity)); bonus != 0) {
        add(monster, Speed, bonus, 0);
    }
    if (leader != 0) {
        add(monster, AttackRate, LeaderAttackRate, 0);
    }
}

}  // namespace extra_fast

void InstallExtraFast(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace extra_fast;
    sig_patch::Entry* const entries[] = {&Handler, &AddStat};
    if (!sig_patch::Resolve(context->exeBase, entries, report, size)) {
        return;
    }
    const bool ok = context->InstallInlineHook(Handler.rva, HandlerStart, sizeof(HandlerStart), Hooked, &g_original);
    std::snprintf(report, size, ok ? "on: Extra Fast gives 60%% speed at most, and its leader double attack rate"
                                   : "failed: the Extra Fast handler is not the expected code");
}
