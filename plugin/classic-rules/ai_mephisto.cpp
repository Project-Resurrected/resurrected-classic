// ai-mephisto: Mephisto (D2R think 0x5b1ca0) thinks as in 1.06b D2Game 0x6fd33a00.
//
// D2R's states are 1.06b's, but in 1.06b
// - in reach of his target he starts a volley on 11 rolls in 100 (D2R reads aip1) and otherwise strikes or casts the nova;
// - the volley picks each of his three missiles a third of the time at any difficulty, never Blizzard or Frost Nova, and keeps
//   its target;
// - a move that cannot start is not replaced by another one.
// The poison missile is skill 183 with missile 276 in 1.06b and D2R's own skill 334 (MephistoMissile) here; the merged row must
// name it as one of his skills. The hook site is Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

constexpr int32_t PrimeBolt = 186, PrimeLightning = 185, PrimePoisonNova = 192, MephistoMissile = 334;

Think g_mephisto = nullptr;

// Between volleys he circles; a volley repeats until a roll ends it. Gives the state to keep: none once the count is used up.
auto MephistoVolley(Game* game, Unit* unit, const Context& c, int32_t bonus, int32_t state) noexcept -> int32_t {
    int32_t& count = c.Memory(0);
    int32_t& casting = c.Memory(1);
    if (--count == 0) {
        state = 0;
    }
    if (casting == 0) {
        casting = 2;
        move.circle(game, unit, c.target, 3, 0);
        return state;
    }
    ++casting;
    const int32_t roll = move.roll(unit, 100);
    move.cast(game, unit, A2, roll < 33 ? PrimeBolt : roll < 66 ? PrimeLightning : MephistoMissile, c.target, 0, 0, 0);
    if (Chance(unit, 50 - bonus)) {
        casting = 0;
    }
    return state;
}

// Gives the state he keeps for his next think.
auto MephistoAct(Game* game, Unit* unit, const Context& c) noexcept -> int32_t {
    const int32_t life = move.lifePercent(unit);
    const int32_t bonus = life < 100 ? (100 - life) / 5 : 0;
    int32_t state = c.Memory(2);
    const auto startVolley = [&]() noexcept {
        c.Memory(0) = move.roll(unit, 3) + 3;
        return 2;
    };
    if (c.contact != 0) {
        state = move.roll(unit, 100) <= 10 ? startVolley() : 3;
    } else if (c.dist > 20) {
        state = 4;
    } else if (state == 0) {
        if (life <= 20 && c.dist < 5 && Chance(unit, 40)) {
            state = 1;
        } else if (Chance(unit, bonus + 50)) {
            state = startVolley();
        }
    }
    switch (state) {
    case 1:  // runs away
        move.speed(unit, 0, 50, 0);
        return move.flee(game, unit, c.target, 8, 1) != 0 ? 0 : MephistoVolley(game, unit, c, bonus, 0);
    case 2:
        return MephistoVolley(game, unit, c, bonus, 2);
    case 3:
        if (!Chance(unit, bonus + 80)) {
            move.speed(unit, 0, 50, 0);
            move.circle(game, unit, c.target, 3, 0);
        } else if (Chance(unit, 80 - bonus)) {
            move.attack(game, unit, A1, c.target);
        } else {
            move.cast(game, unit, A2, PrimePoisonNova, c.target, 0, 0, 0);
        }
        return 0;
    case 4:
        move.speed(unit, 0, 50, 0);
        move.chase(game, unit, c.target, 6, 0);
        return 0;
    default:
        if (!Chance(unit, 65)) {
            move.idle(game, unit, 10);
        } else if (Chance(unit, 65) || c.dist > 5) {
            move.circle(game, unit, c.target, 4, 0);
        } else {
            move.speed(unit, 0, 0, 4);
            move.approach(game, unit, c.target, 7);
        }
        return 0;
    }
}

void MephistoThink(Game* game, Unit* unit, Context* c) noexcept {
    if (!Ready(c)) {
        g_mephisto(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "Mephisto");
    c->Memory(2) = MephistoAct(game, unit, *c);
}

}  // namespace

void InstallAiMephisto(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x55, 0x56, 0x57, 0x41, 0x54,
                                        0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xec, 0x60};
    Hook(context, 0x5b1ca0, entry, MephistoThink, &g_mephisto, "Mephisto", report, size);
}
