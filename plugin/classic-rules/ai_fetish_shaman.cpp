// ai-fetish-shaman: Fetish Shamans (D2R think 0x5aefb0) think as in 1.06b D2Game 0x6fd2bcd0.
//
// Both breathe fire on a target within the skill's level in distance, which stays D2R's code. Beyond that, in 1.06b
// - he raises a dead minion of his own within 100 on aip1 + 8 for each such corpse;
// - with no fetish left in his group he closes in to breathing range on 80 rolls in 100;
// - he puts Fetish Aura on a member of his group on aip2 when his target is nearer than 20.
// D2R has neither of the last two. aip1 and aip2 must be 1.06b's AIParam 1 and 2 (30, 45). The hook site is Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

constexpr int32_t StateInferno = 12, StateFetishAura = 25;

Think g_fetishShaman = nullptr;

struct FetishGroup {
    bool fetishes = false;    // one that still can be targeted
    Unit* toBless = nullptr;  // the first member alive within 26 without the aura
};
// 1.06b's callback 0x6fd2bf40; it stops at the member it picks.
auto FetishMembers(Game* game, Unit* unit) noexcept -> FetishGroup {
    FetishGroup found;
    move.group(game, unit, &found, [](Game* g, Unit* self, Unit* member, void* out) noexcept {
        auto& to = *static_cast<FetishGroup*>(out);
        const int32_t base = move.baseClass(g, member);
        to.fetishes = to.fetishes || ((base == 141 || base == 396) && move.targetable(member) != 0);
        if (move.distance(self, member) <= 26 && !move.hasState(member, StateFetishAura) && !move.dead(member)) {
            to.toBless = member;
        }
        return to.toBless != nullptr;
    });
    return found;
}

void FetishShamanThink(Game* game, Unit* unit, Context* c) noexcept {
    // D2R's row: Skill1 breathes fire, Skill2 is Fetish Aura and Skill3 raises (327, not 1.06b's 181, which he does not own).
    const int32_t reach = Ready(c) ? (std::max)(1, move.skillLevel(unit, c->Skill(1))) : 0;
    if (!Ready(c) || (c->dist < reach && !move.hasState(unit, StateInferno))) {
        g_fetishShaman(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "Fetish Shaman");
    if (move.hasState(unit, StateInferno)) {
        move.setState(unit, StateInferno, 0);
    }
    Search corpses;
    corpses.radius = 100;
    move.search(game, unit, &corpses, nullptr, SearchOwnCorpses);
    if (corpses.found != nullptr && Chance(unit, c->Aip(1) + corpses.count * 8) &&
        move.canUse(game, unit, c->Skill(3), corpses.found, 0, 0) != 0) {
        if (corpses.dist > 15) {
            move.chase(game, unit, corpses.found, 10, 0);
        } else {
            GroupEvent raising;
            raising.type = EventRaising;
            raising.aboutType = 1;
            raising.aboutId = d2r::At<uint32_t>(corpses.found, d2r::rva::UnitIdField);
            move.tellGroup(game, unit, &raising);
            move.castSequence(game, unit, c->Skill(3), corpses.found, 0, 0);
        }
        return;
    }
    if (c->dist > reach) {
        const FetishGroup group = FetishMembers(game, unit);
        if (!group.fetishes && Chance(unit, 80)) {
            move.chase(game, unit, c->target, static_cast<uint8_t>(reach - 1), 0);
            return;
        }
        if (group.toBless != nullptr && c->dist < 20 && Chance(unit, c->Aip(2))) {
            move.cast(game, unit, SC, c->Skill(2), group.toBless, 0, 0, 0);
            return;
        }
    }
    if (Chance(unit, 50)) {
        move.circle(game, unit, c->target, 4, 0);
    } else {
        move.idle(game, unit, 10);
    }
}

}  // namespace

void InstallAiFetishShaman(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x20, 0x55, 0x56, 0x57,
                                        0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57};
    Hook(context, 0x5aefb0, entry, FetishShamanThink, &g_fetishShaman, "Fetish Shaman", report, size);
}
