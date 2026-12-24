// hitrecovery: which hits put a player or monster into hit recovery, as in 1.06b.
//
// 1.06b D2Game 0x6fd1d0f0: a hit with more physical damage than a twelfth of the target's maximum life, unless the target is
// frozen or poisoned; for a player the mode must allow it (0x6fced6d0). No chance, and elemental damage does not count.
// D2R 0x44fba0 compares all damage with 1/16 of the life, or 1/8, 1/32, 1/64 by the weapon's hit class, and rolls below 1/4.
// A stunning hit skips this test in both games. The 10 frames D2R waits after a recovery are 0 in ports/difficulty.py.
#include <D2RLPlugin/api.h>

#include "d2r.h"

#include <cstdint>
#include <cstdio>

namespace hit_recovery {

auto HardEnough(int32_t physical, int32_t maxLife) noexcept -> bool {
    return physical > maxLife / 12;
}

// 1.06b's mode gate for a player, for the modes D2R's own gate (0x42bfb0) lets through.
auto ModeAllows(int32_t mode, int32_t classId, int32_t skillId) noexcept -> bool {
    constexpr int32_t Kick = 0xc, Skill1 = 0xd, Sequence = 0x12, Amazon = 0, Inferno = 41;
    return mode != Kick && !(mode == Skill1 && classId == Amazon) && !(mode == Sequence && skillId != Inferno);
}

namespace {

constexpr uint8_t Entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x6c, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18};
constexpr uint64_t IgnoresHit = 0x44fba0;  // (unit, damage record, hit class) -> non-zero: no recovery
constexpr uint64_t HasMode = 0x1a2d30;     // (data flag, monstats row, mode) -> int
constexpr uint64_t SkillId = 0x33e080;     // (skill or null) -> id
constexpr int DamagePhysical = 0x18;
constexpr int32_t Frozen = 1, Poisoned = 2, MonsterGetHit = 3;

auto Ignores(d2r::Unit* unit, const void* damage, int32_t) noexcept -> int32_t {
    using HasStateFn = int32_t (*)(d2r::Unit*, int32_t state) noexcept;
    using UnitFn = int32_t (*)(d2r::Unit*) noexcept;
    using HasModeFn = int32_t (*)(uint32_t dataFlag, int32_t classId, int32_t mode) noexcept;
    using SkillFn = const void* (*)(d2r::Unit*) noexcept;
    using SkillIdFn = int32_t (*)(const void*) noexcept;
    const auto hasState = d2r::Engine<HasStateFn>(d2r::rva::UnitHasState);
    if (hasState(unit, Frozen) != 0 || hasState(unit, Poisoned) != 0 ||
        !HardEnough(d2r::At<int32_t>(damage, DamagePhysical), d2r::Engine<UnitFn>(d2r::rva::UnitMaxLife)(unit))) {
        return 1;
    }
    const int32_t type = d2r::At<int32_t>(unit, d2r::rva::UnitType), classId = d2r::At<int32_t>(unit, d2r::rva::UnitClassId);
    if (type == 1) {
        return d2r::Engine<HasModeFn>(HasMode)(d2r::api.unitDataFlag(unit), classId, MonsterGetHit) == 0;
    }
    return type == 0 && !ModeAllows(d2r::At<int32_t>(unit, d2r::rva::UnitMode), classId,
                                    d2r::Engine<SkillIdFn>(SkillId)(d2r::Engine<SkillFn>(d2r::rva::CurrentSkill)(unit)));
}

int32_t (*g_ignores)(d2r::Unit*, const void*, int32_t) noexcept = nullptr;

}  // namespace
}  // namespace hit_recovery

void InstallHitRecovery(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace hit_recovery;
    if (!context->InstallInlineHook(IgnoresHit, Entry, sizeof(Entry), Ignores, &g_ignores)) {
        std::snprintf(report, size, "failed: 0x%llx is not the expected code", static_cast<unsigned long long>(IgnoresHit));
        return;
    }
    std::snprintf(report, size, "on: physical damage above 1/12 of the life starts hit recovery");
}
