// blocklock: when a blocked hit makes a player play the block animation, as in 1.06b.
//
// 1.06b D2Game 0x6fd1d0f0: only when the hit carried more physical damage than a twelfth of the player's maximum life, and
// not while frozen or poisoned. It may cut an attack or a cast short and may follow the last block at once; only the mode
// (0x6fced6d0) can refuse it. A blocked melee hit never rolls its damage (0x6fd1dfa0), so it carries 0 and shows nothing:
// in practice only strong missiles do. Whether a hit is blocked is not touched here (block.cpp).
// D2R's branch, 0x44ae33 in the hit reaction 0x44a9b0, has no such limit but asks for no pending attack, 10 frames since the
// last hit recovery and more than 15 frames since the last block. Its damage record is filled the same way (0x44b600).
#include <D2RLPlugin/api.h>

#include "byte_patch.h"
#include "d2r.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace block_lock {

// 1.06b's mode gate, for the modes D2R's own gate (0x42bfb0) lets through.
auto ModeAllows(int32_t mode, int32_t classId, int32_t skillId) noexcept -> bool {
    constexpr int32_t Kick = 0xc, Skill1 = 0xd, Sequence = 0x12, Amazon = 0, Inferno = 41;
    return mode != Kick && !(mode == Skill1 && classId == Amazon) && !(mode == Sequence && skillId != Inferno);
}

auto HardEnough(int32_t physical, int32_t maxLife) noexcept -> bool {
    return physical > maxLife / 12;
}

constexpr uint64_t Rva = 0x44ae33, StartRva = 0x44aea5, LeaveRva = 0x44b27d;

// rdi the player, rbx the damage record; both exits only need the registers a call keeps.
auto BuildPatch(const void* starts) noexcept -> byte_patch::Patch {
    byte_patch::Patch patch = {Rva, "block branch", 64,
        {0x45, 0x33, 0xc9, 0x45, 0x33, 0xc0, 0x48, 0x8b, 0xd7, 0x48, 0x8b, 0xcd, 0xe8, 0xec, 0x03, 0x04,
         0x00, 0x85, 0xc0, 0x0f, 0x9f, 0xc0, 0x40, 0x84, 0xf6, 0x0f, 0x84, 0x2b, 0x04, 0x00, 0x00, 0x84,
         0xc0, 0x0f, 0x85, 0x23, 0x04, 0x00, 0x00, 0xb9, 0x00, 0x40, 0x00, 0x00, 0x66, 0x85, 0x4b, 0x04,
         0x0f, 0x85, 0x14, 0x04, 0x00, 0x00, 0x45, 0x33, 0xc0, 0x48, 0x8b, 0xcf, 0x41, 0x8d, 0x50, 0x5f},
        {}};
    std::memcpy(patch.bytes, patch.expected, sizeof(patch.bytes));
    const uint8_t code[] = {
        0x48, 0x8b, 0xcf,                    // +0  mov rcx,rdi
        0x48, 0x8b, 0xd3,                    // +3  mov rdx,rbx
        0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,  // +6  mov rax,starts
        0xff, 0xd0,                          // +16 call rax
        0x84, 0xc0,                          // +18 test al,al
        0x0f, 0x84, 0, 0, 0, 0,              // +20 je leave
        0xe9, 0, 0, 0, 0,                    // +26 jmp start
    };
    std::memcpy(patch.bytes, code, sizeof(code));
    std::memcpy(patch.bytes + 8, &starts, sizeof(starts));
    const auto jump = [&patch](size_t at, uint64_t target) {
        const auto displacement = static_cast<int32_t>(static_cast<int64_t>(target) - static_cast<int64_t>(Rva + at + 4));
        std::memcpy(patch.bytes + at, &displacement, sizeof(displacement));
    };
    jump(22, LeaveRva);
    jump(27, StartRva);
    return patch;
}

namespace {

constexpr int DamageFlags = 0x04, DamagePhysical = 0x18;
constexpr uint16_t NoReaction = 0x4000;
constexpr int32_t Frozen = 1, Poisoned = 2;
constexpr uint64_t SkillId = 0x33e080;  // (skill or null) -> id

auto Starts(d2r::Unit* player, const void* damage) noexcept -> bool {
    using HasStateFn = int32_t (*)(d2r::Unit*, int32_t state) noexcept;
    using UnitFn = int32_t (*)(d2r::Unit*) noexcept;
    using SkillFn = const void* (*)(d2r::Unit*) noexcept;
    using SkillIdFn = int32_t (*)(const void*) noexcept;
    const auto hasState = d2r::Engine<HasStateFn>(d2r::rva::UnitHasState);
    if ((d2r::At<uint16_t>(damage, DamageFlags) & NoReaction) != 0 || hasState(player, Frozen) != 0 ||
        hasState(player, Poisoned) != 0 ||
        !HardEnough(d2r::At<int32_t>(damage, DamagePhysical), d2r::Engine<UnitFn>(d2r::rva::UnitMaxLife)(player))) {
        return false;
    }
    return ModeAllows(d2r::At<int32_t>(player, d2r::rva::UnitMode), d2r::At<int32_t>(player, d2r::rva::UnitClassId),
                      d2r::Engine<SkillIdFn>(SkillId)(d2r::Engine<SkillFn>(d2r::rva::CurrentSkill)(player)));
}

}  // namespace
}  // namespace block_lock

void InstallBlockLock(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace block_lock;
    HMODULE self = nullptr;  // the game holds a pointer into this plugin from now on
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            reinterpret_cast<LPCWSTR>(&Starts), &self)) {
        std::snprintf(report, size, "failed: the plugin could not be kept loaded; nothing patched");
        return;
    }
    const byte_patch::Patch patches[] = {BuildPatch(reinterpret_cast<const void*>(&Starts))};
    if (byte_patch::Apply(*context, patches, report, size)) {
        std::snprintf(report, size, "on: only hard hits show a block, without a wait between blocks");
    }
}
