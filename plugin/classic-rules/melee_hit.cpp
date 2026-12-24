// crushblow and openwounds: the two rules a player's melee hit can roll, as in 1.06b.
//
// Both only work for a player's melee hit on a monster that is no champion, unique or boss (elite.h); resistance and the
// number of players do not matter.
// Crushing blow, 1.06b D2Game 0x6fd3d840 (stat 136): after the hit's own damage, half of the life that remains is lost.
// Leap Attack cannot: its landing counts as "not melee" there (0x6fd3b432), but not for open wounds, which roll earlier.
// Open wounds, 0x6fd3d780 (stat 135): the target regenerates 20 less a frame (20/256 of a life point) for 100 + 2 x the
// attacker's level frames.
//
// D2R runs its own two from the item events in itemstatcost, inside D2RCore.dll. patches/130-melee-hit-events.json empties
// those cells, so D2R's never run, and this rolls both around D2R's hit 0x44ce80, on the hits that raise "domeleedamage".
#include <D2RLPlugin/api.h>

#include "d2r.h"
#include "elite.h"

#include <cstdint>
#include <cstdio>

namespace melee_hit {

constexpr uint16_t Landed = 0x01, Killed = 0x02, NoEvents = 0x20;  // the damage record's result flags

// 0x44ce80 raises domeleedamage under these conditions.
auto Raises(int32_t missile, uint16_t flags) noexcept -> bool {
    return missile == 0 && (flags & (Landed | NoEvents)) == Landed;
}

auto Crushes(int32_t skillId) noexcept -> bool {
    constexpr int32_t LeapAttack = 143;
    return skillId != LeapAttack;
}

auto LifeLeft(int32_t life) noexcept -> int32_t {
    return life >> 1;
}

auto WoundFrames(int32_t level) noexcept -> int32_t {
    return 100 + 2 * level;
}

namespace {

constexpr uint8_t Entry[] = {0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x56, 0x41, 0x57,
                             0x48, 0x8d, 0xac, 0x24, 0xe8, 0xfe, 0xff, 0xff};
constexpr int DamageFlags = 0x04;
constexpr int StatLevel = 12, StatRegeneration = 74, StatOpenWounds = 135, StatCrushingBlow = 136;
constexpr int StateOpenWounds = 62;
constexpr int32_t WoundRegeneration = -20;
constexpr uint64_t SkillId = 0x33e080;  // (skill or null) -> id

struct StateListRequest {  // for d2r::rva::NewStateList
    d2r::Unit* source;
    d2r::Unit* target;
    int32_t skill, level, frames, stat, value, state;
    void* onExpire;
};
static_assert(sizeof(StateListRequest) == 0x30);

using HitFn = void (*)(void* game, d2r::Unit* attacker, d2r::Unit* target, int32_t missile, void* damage) noexcept;
using SetStatFn = void (*)(d2r::Unit*, int32_t stat, int32_t value, int32_t layer) noexcept;
using NewStateListFn = void* (*)(StateListRequest*) noexcept;

HitFn g_hit = nullptr;
bool g_crushing = false, g_wounds = false;

auto CurrentSkillId(d2r::Unit* unit) noexcept -> int32_t {
    using SkillFn = const void* (*)(d2r::Unit*) noexcept;
    using SkillIdFn = int32_t (*)(const void*) noexcept;
    return d2r::Engine<SkillIdFn>(SkillId)(d2r::Engine<SkillFn>(d2r::rva::CurrentSkill)(unit));
}

auto Rolls(d2r::Unit* attacker, int32_t stat) noexcept -> bool {
    const int32_t chance = d2r::api.unitStat(attacker, stat, 0);
    return chance > 0 && d2r::RandomBelow(d2r::api.unitSeed(attacker), 100) < static_cast<uint32_t>(chance);
}

void Hit(void* game, d2r::Unit* attacker, d2r::Unit* target, int32_t missile, void* damage) noexcept {
    const bool raises = attacker != nullptr && target != nullptr && Raises(missile, d2r::At<uint16_t>(damage, DamageFlags));
    g_hit(game, attacker, target, missile, damage);
    // The hit clears "landed" on a target that cannot be hit
    if (!raises || (d2r::At<uint16_t>(damage, DamageFlags) & (Landed | Killed)) != Landed ||
        d2r::At<int32_t>(attacker, d2r::rva::UnitType) != 0 || d2r::At<int32_t>(target, d2r::rva::UnitType) != 1 ||
        elite::Is(target)) {
        return;
    }
    if (g_wounds && Rolls(attacker, StatOpenWounds)) {
        StateListRequest wound = {attacker, target, 0, 1, WoundFrames(d2r::api.unitStat(attacker, StatLevel, 0)),
                                  StatRegeneration, WoundRegeneration, StateOpenWounds, nullptr};
        d2r::Engine<NewStateListFn>(d2r::rva::NewStateList)(&wound);
    }
    if (g_crushing && Crushes(CurrentSkillId(attacker)) && Rolls(attacker, StatCrushingBlow)) {
        const int32_t life = d2r::api.unitStat(target, d2r::rva::StatLife, 0);
        if (life > 1) {
            d2r::Engine<SetStatFn>(d2r::rva::SetUnitStat)(target, d2r::rva::StatLife, LifeLeft(life), 0);
        }
    }
}

// The two parts share one hook.
void Install(const D2RL::PluginContext* context, bool& part, const char* on, char* report, size_t size) noexcept {
    if (g_hit == nullptr && !context->InstallInlineHook(d2r::rva::HitEvents, Entry, sizeof(Entry), Hit, &g_hit)) {
        std::snprintf(report, size, "failed: 0x%llx is not the expected code",
                      static_cast<unsigned long long>(d2r::rva::HitEvents));
        return;
    }
    part = true;
    std::snprintf(report, size, "%s", on);
}

}  // namespace
}  // namespace melee_hit

void InstallCrushingBlow(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    melee_hit::Install(context, melee_hit::g_crushing, "on: crushing blow halves the life of normal monsters", report, size);
}

void InstallOpenWounds(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    melee_hit::Install(context, melee_hit::g_wounds, "on: open wounds is a small bleed on normal monsters", report, size);
}
