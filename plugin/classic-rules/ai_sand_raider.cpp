// ai-sand-raider: Sand Raiders (D2R think 0x5b3530) think as in 1.06b D2Game 0x6fd2fa10.
//
// They count their thinks. At AIParam 5 the glow shows, past it they are enraged until the next blow, and 6 later they calm down.
// In 1.06b the glow costs no pause, an enraged raider circles 35 rolls in 100 less instead of never, a weak one looks for another
// monster 10 times (D2R 7), and every plain blow is A1. aip1-5 must be 1.06b's AIParam 1-5. 1.09d is the same; the hook site and
// the skill from the row are Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

Think g_sandRaider = nullptr;

// 1.06b's callback 0x6fd2fc60: the nearest living monster at least 3 away.
auto SandRaiderOther(Game*, Unit* self, Unit* candidate, Search* out) noexcept -> Unit* {
    if (move.unitType(candidate) == 1 && !move.dead(candidate)) {
        const int32_t dist = move.distance(self, candidate);
        if (dist > 2) {
            KeepNearest(out, candidate, dist);
        }
    }
    return nullptr;
}

void SandRaiderThink(Game* game, Unit* unit, Context* c) noexcept {
    if (!Ready(c)) {
        g_sandRaider(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "Sand Raider");
    constexpr int32_t stateBlue = 0x5a, stateRed = 0x5b;
    int32_t& thinks = c->Memory(0);
    int32_t& enraged = c->Memory(1);
    int32_t& searches = c->Memory(2);
    const int32_t id = move.classId(unit);
    const bool isBlue = id == 30 || id == 32;
    if (thinks == 0) {
        move.setState(unit, stateBlue, 0);
        move.setState(unit, stateRed, 0);
        enraged = 0;
    }
    ++thinks;
    if (thinks == c->Aip(5)) {
        move.overlay(unit, isBlue ? 0x96 : 0x2e, 0);
    } else if (thinks > c->Aip(5)) {
        move.setState(unit, isBlue ? stateBlue : stateRed, 1);
        enraged = 1;
    }
    if (searches < 10 && move.lifePercent(unit) < c->Aip(1)) {
        Search other;
        move.search(game, unit, &other, SandRaiderOther, SearchNear);
        if (other.found != nullptr) {
            move.approach(game, unit, other.found, 0);
            return;
        }
        ++searches;
    }
    if (Chance(unit, c->Aip(2) - 35 * enraged) && c->dist > 3) {
        move.circle(game, unit, c->target, 0, 0);
        return;
    }
    if (c->contact == 0) {
        if (Chance(unit, c->Aip(2))) {
            move.approach(game, unit, c->target, 0);
            return;
        }
    } else if (enraged == 1) {
        move.cast(game, unit, c->SkillMode(1), c->Skill(1), c->target, 0, 0, 0);
        thinks = 0;
        enraged = 0;
        return;
    } else if (Chance(unit, c->Aip(3))) {
        move.attack(game, unit, A1, c->target);
        return;
    }
    if (thinks > c->Aip(5) + 6) {
        thinks = 0;
        enraged = 0;
    }
    move.idle(game, unit, c->Aip(4));
}

}  // namespace

void InstallAiSandRaider(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x20, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56};
    Hook(context, 0x5b3530, entry, SandRaiderThink, &g_sandRaider, "Sand Raider", report, size);
}
