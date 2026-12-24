// multishot: a Multiple Shots boss fires 3 or 5 missiles instead of always 3, as in 1.06b.
//
// 1.06b D2Game 0x6fcdce30 adds pairs beside each missile, one round or two. The roll's seed is a constant and the boss's id,
// so a boss keeps its number, and the client gets the same one. The second pair is twice as far from the middle.
// D2R 0x4a0c40 (server) and 0x1e1630 (client) still make that seed and add one pair without a roll.
// Which missiles are left out is NoMultiShot in the missile table (merge/ports/skills.py).
#include "byte_patch.h"
#include "d2r.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include <cstring>

namespace multishot {

// 1 or 2 pairs: 1.06b's roll of 0 or 1 from the seed {'SEIS', id}, plus 1
auto Pairs(uint32_t bossId) noexcept -> int32_t {
    return static_cast<int32_t>((0x53454953u * 0x6ac690c5u + bossId) & 1) + 1;
}

// Each site replaces the pair's code: the engine's registers become arguments, then it goes on after the second missile.
constexpr size_t ServerAddress = 32, ClientAddress = 23;  // of the call's target in "mov rax,imm64"
constexpr byte_patch::Patch Sites[] = {
    {0x4a0e76, "server pair", 47,
     {0x49, 0x8b, 0xcc, 0xe8, 0x42, 0xa8, 0xea, 0xff, 0x49, 0x8b, 0xcc, 0x8b, 0xf8, 0xe8, 0xe8, 0xa5, 0xf1, 0xff, 0x49, 0x8b, 0xcc, 0x8b, 0xd8,
      0xe8, 0xbe, 0xb5, 0xf1, 0xff, 0x45, 0x33, 0xc0, 0x8d, 0x0c, 0x2e, 0x44, 0x89, 0x44, 0x24, 0x50, 0x41, 0x8b, 0xd5, 0x89, 0x4c, 0x24, 0x48, 0x41},
     {0x48, 0x8b, 0x8c, 0x24, 0xb0, 0x00, 0x00, 0x00,  // mov rcx,[rsp+0xb0] (the game)
      0x49, 0x8b, 0xd7,                                // mov rdx,r15 (the boss)
      0x4d, 0x8b, 0xc4,                                // mov r8,r12 (the missile)
      0x45, 0x8b, 0xcd,                                // mov r9d,r13d (target x)
      0x89, 0x6c, 0x24, 0x20,                          // mov [rsp+0x20],ebp (target y)
      0x44, 0x89, 0x74, 0x24, 0x28,                    // mov [rsp+0x28],r14d (x step)
      0x89, 0x74, 0x24, 0x30,                          // mov [rsp+0x30],esi (y step)
      0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,              // mov rax,ServerPairs
      0xff, 0xd0,                                      // call rax
      0xe9, 0x8c, 0x00, 0x00, 0x00}},                  // jmp 0x4a0f31
    {0x1e18df, "client pair", 38,
     {0x48, 0x8b, 0xcd, 0xe8, 0xd9, 0x9d, 0x16, 0x00, 0x48, 0x8b, 0xcd, 0x8b, 0xf8, 0xe8, 0x7f, 0x9b, 0x1d, 0x00, 0x48, 0x8b, 0xcd, 0x8b, 0xd8,
      0xe8, 0x55, 0xab, 0x1d, 0x00, 0x8b, 0x94, 0x24, 0xc8, 0x00, 0x00, 0x00, 0x47, 0x8d, 0x0c},
     {0x49, 0x8b, 0xce,                    // mov rcx,r14 (the boss)
      0x48, 0x8b, 0xd5,                    // mov rdx,rbp (the missile)
      0x45, 0x8b, 0xc5,                    // mov r8d,r13d (target x)
      0x45, 0x8b, 0xcc,                    // mov r9d,r12d (target y)
      0x89, 0x74, 0x24, 0x20,              // mov [rsp+0x20],esi (x step)
      0x44, 0x89, 0x7c, 0x24, 0x28,        // mov [rsp+0x28],r15d (y step)
      0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,  // mov rax,ClientPairs
      0xff, 0xd0,                          // call rax
      0xe9, 0x70, 0x00, 0x00, 0x00}},      // jmp 0x1e1975
};

// fire(x, y) for each added missile
template <class Fire>
void Shots(uint32_t bossId, int32_t x, int32_t y, int32_t stepX, int32_t stepY, Fire fire) noexcept {
    for (int32_t left = Pairs(bossId); left > 0; --left, stepX *= 2, stepY *= 2) {
        fire(x - stepX, y + stepY);
        fire(x + stepX, y - stepY);
    }
}

namespace {

constexpr int UnitClass = 0x04, UnitId = 0x08, UnitInstance = 0x12c;
constexpr uint64_t MissileSkill = 0x3bc450, MissileLevel = 0x3bb470;  // (missile)
constexpr uint64_t ServerFire = 0x4333f0;  // (game, class, owner, skill, level, the missile's +0x12c, 0, 0, x, y, 0)
constexpr uint64_t ClientFire = 0x1b9da0;  // (owner, class, x, y, skill, level, the missile's +0x12c, 0, 0)

auto Of(d2r::Unit* missile, uint64_t what) noexcept -> int32_t {
    return d2r::Engine<int32_t (*)(d2r::Unit*) noexcept>(what)(missile);
}

void ServerPairs(void* game, d2r::Unit* boss, d2r::Unit* missile, int32_t x, int32_t y, int32_t stepX, int32_t stepY) noexcept {
    using Fn = void* (*)(void*, int32_t, d2r::Unit*, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t) noexcept;
    Shots(d2r::At<uint32_t>(boss, UnitId), x, y, stepX, stepY, [&](int32_t toX, int32_t toY) {
        d2r::Engine<Fn>(ServerFire)(game, d2r::At<int32_t>(missile, UnitClass), boss, Of(missile, MissileSkill),
                                    Of(missile, MissileLevel), d2r::At<int32_t>(missile, UnitInstance), 0, 0, toX, toY, 0);
    });
}

void ClientPairs(d2r::Unit* boss, d2r::Unit* missile, int32_t x, int32_t y, int32_t stepX, int32_t stepY) noexcept {
    using Fn = void* (*)(d2r::Unit*, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t) noexcept;
    Shots(d2r::At<uint32_t>(boss, UnitId), x, y, stepX, stepY, [&](int32_t toX, int32_t toY) {
        d2r::Engine<Fn>(ClientFire)(boss, d2r::At<int32_t>(missile, UnitClass), toX, toY, Of(missile, MissileSkill),
                                    Of(missile, MissileLevel), d2r::At<int32_t>(missile, UnitInstance), 0, 0);
    });
}

}  // namespace
}  // namespace multishot

void InstallMultishot(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace multishot;
    HMODULE self = nullptr;  // the game holds pointers into this plugin from now on
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            reinterpret_cast<LPCWSTR>(&ServerPairs), &self)) {
        std::snprintf(report, size, "failed: the plugin could not be kept loaded; nothing patched");
        return;
    }
    byte_patch::Patch patches[] = {Sites[0], Sites[1]};
    const void* const server = reinterpret_cast<const void*>(&ServerPairs);
    const void* const client = reinterpret_cast<const void*>(&ClientPairs);
    std::memcpy(patches[0].bytes + ServerAddress, &server, sizeof(server));
    std::memcpy(patches[1].bytes + ClientAddress, &client, sizeof(client));
    if (byte_patch::Apply(*context, patches, report, size)) {
        std::snprintf(report, size, "on: a Multiple Shots boss fires 3 or 5 missiles");
    }
}
