// ai-fallen-shaman: Fallen Shamans (D2R think 0x5b3fd0) think as in 1.06b D2Game 0x6fd30030.
//
// In 1.06b a shaman in melee always strikes; he raises the dead of his own group only, within 24, on one aip1 roll, and throws
// fire at a target nearer than 15 when that fails; otherwise he throws it at the nearest target on aip2 or circles on aip3.
// D2R also raises other shamans' fallen and rolls more often. aip1-3 must be 1.06b's AIParam 1-3. The hook site is Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

Think g_fallenShaman = nullptr;

void FallenShamanThink(Game* game, Unit* unit, Context* c) noexcept {
    if (!Ready(c)) {
        g_fallenShaman(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "Fallen Shaman");
    if (c->contact != 0) {
        move.attack(game, unit, A1, c->target);
        return;
    }
    const auto fire = [&](Unit* at) noexcept { move.cast(game, unit, c->SkillMode(2), c->Skill(2), at, 0, 0, 0); };
    GroupEvent alarm;
    alarm.type = EventAlarm;
    Search corpses;
    corpses.radius = 24;
    move.search(game, unit, &corpses, nullptr, SearchOwnCorpses);
    if (corpses.found != nullptr && corpses.count != 0 && Chance(unit, c->Aip(1))) {
        move.tellGroup(game, unit, &alarm);
        if (move.canUse(game, unit, c->Skill(1), corpses.found, 0, 0) != 0) {
            move.castSequence(game, unit, c->Skill(1), corpses.found, 0, 0);
            return;
        }
        if (c->dist < 15) {
            fire(c->target);
            return;
        }
    }
    int32_t dist = c->dist, contact = 0;
    Unit* nearest = move.nearest(game, unit, &dist, &contact);
    if (nearest != nullptr && dist < 15 && Chance(unit, c->Aip(2))) {
        move.tellGroup(game, unit, &alarm);
        fire(nearest);
    } else if (Chance(unit, c->Aip(3))) {
        move.circle(game, unit, c->target, 3, 0);
    } else {
        move.idle(game, unit, 10);
    }
}

}  // namespace

void InstallAiFallenShaman(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x40, 0x53, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56,
                                        0x41, 0x57, 0x48, 0x81, 0xec, 0xf0, 0x00, 0x00, 0x00};
    Hook(context, 0x5b3fd0, entry, FallenShamanThink, &g_fallenShaman, "Fallen Shaman", report, size);
}
