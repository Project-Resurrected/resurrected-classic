// crushblow: crushing blow halves a normal monster's life, as in 1.06b.
//
// 1.06b D2Game 0x6fd3d840, the event of item stat 136: only a player's melee hit counts (0x6fd1c440 passes "not a missile"),
// only against a monster that is no champion, unique or boss (elite.h). It runs after the hit's own damage and leaves half of
// the life that remains. Resistance and the number of players do not matter.
// D2R rolls the same chance, but takes a quarter (an eighth from bosses) before the damage, less the physical resistance and
// less again with more players. Its body lives in D2RCore.dll 0x3cec90 (found by Resurrected 09). This part replaces that
// body with a note of the target, and halves its life once the hit (D2R 0x44ce80) is done.
#include <D2RLPlugin/api.h>

#include "core_patch.h"
#include "elite.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace crushing_blow {

auto Applies(int attackerType, int targetType, bool missile) noexcept -> bool {
    return attackerType == 0 && targetType == 1 && !missile;
}

auto LifeLeft(int32_t life) noexcept -> int32_t {
    return life >> 1;
}

namespace {

constexpr uint64_t SinkRva = 0x3cec90;  // in D2RCore.dll
constexpr uint8_t SinkEntry[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55,
                                 0x53, 0x48, 0x83, 0xec, 0x68, 0x4d, 0x89, 0xce, 0x4c, 0x89, 0xc6};
constexpr uint8_t HitEntry[] = {0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x56, 0x41, 0x57,
                                0x48, 0x8d, 0xac, 0x24, 0xe8, 0xfe, 0xff, 0xff};
constexpr int ParamsMissile = 0x14, DamageFlags = 0x04;  // bytes: the event was a missile's; the hit's result flags
constexpr uint8_t Killed = 0x2;
constexpr int StatLife = 6;

using HitFn = void (*)(void* game, d2r::Unit* attacker, d2r::Unit* target, int32_t missile, void* damage) noexcept;
using SetStatFn = void (*)(d2r::Unit*, int32_t stat, int32_t value, int32_t layer) noexcept;

HitFn g_hit = nullptr;
thread_local d2r::Unit* g_struck = nullptr;  // the target of a crushing blow rolled inside the current hit

// In place of D2RCore's body, which is called when the roll succeeded. Returns whether a blow landed.
auto Sink(void*, d2r::Unit* attacker, d2r::Unit* target, const void* params) noexcept -> int32_t {
    if (attacker == nullptr || target == nullptr ||
        !Applies(d2r::At<int32_t>(attacker, d2r::rva::UnitType), d2r::At<int32_t>(target, d2r::rva::UnitType),
                 d2r::At<uint8_t>(params, ParamsMissile) != 0) ||
        elite::Is(target)) {
        return 0;
    }
    g_struck = target;
    return 1;
}

void Hit(void* game, d2r::Unit* attacker, d2r::Unit* target, int32_t missile, void* damage) noexcept {
    d2r::Unit* const outer = g_struck;
    g_struck = nullptr;
    g_hit(game, attacker, target, missile, damage);
    if (g_struck != nullptr && g_struck == target && (d2r::At<uint8_t>(damage, DamageFlags) & Killed) == 0) {
        const int32_t life = d2r::api.unitStat(target, StatLife, 0);
        if (life > 1) {
            d2r::Engine<SetStatFn>(d2r::rva::SetUnitStat)(target, StatLife, LifeLeft(life), 0);
        }
    }
    g_struck = outer;
}

}  // namespace
}  // namespace crushing_blow

void InstallCrushingBlow(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace crushing_blow;
    uint8_t* const core = core_patch::Base(report, size);
    if (core == nullptr) {
        return;
    }
    if (std::memcmp(core + SinkRva, SinkEntry, sizeof(SinkEntry)) != 0) {
        std::snprintf(report, size, "failed: D2RCore.dll 0x%llx is not the expected code; nothing patched",
                      static_cast<unsigned long long>(SinkRva));
        return;
    }
    if (!context->InstallInlineHook(d2r::rva::HitEvents, HitEntry, sizeof(HitEntry), Hit, &g_hit)) {
        std::snprintf(report, size, "failed: 0x%llx is not the expected code; nothing patched",
                      static_cast<unsigned long long>(d2r::rva::HitEvents));
        return;
    }
    uint8_t jump[14] = {0xff, 0x25, 0, 0, 0, 0};  // jmp [rip+0], then the address
    const void* const sink = reinterpret_cast<const void*>(&Sink);
    std::memcpy(jump + 6, &sink, sizeof(sink));
    if (!core_patch::Pin(sink) || !core_patch::Write(core + SinkRva, jump, sizeof(jump))) {
        std::snprintf(report, size, "failed: D2RCore.dll 0x%llx could not be written; D2R's crushing blow stays",
                      static_cast<unsigned long long>(SinkRva));
        return;
    }
    std::snprintf(report, size, "on: crushing blow halves the life of normal monsters");
}
