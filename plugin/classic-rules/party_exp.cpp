// partyexp: a kill's experience is split by level among the living party members in the same area, with no party bonus and
// a tenth more for the killer.
//
// 1.06b D2Game 0x6fd1e900: each = experience / (sum of the levels), at least 1; a member gets each * level (0x6fd1ecd0),
// the killer a tenth more; the level difference then counts for each one (0x6fd1eb00). Members are picked by area alone
// (0x6fd18720). A kill by a dead player or monster, such as poison that outlives its player, gives nobody experience
// (0x6fd1e944, 0x6fd1e92d).
// D2R 0x44a3b0 does the same except for a range of 80 (0x44fd50), 89/256 more for each extra member, no killer share, and
// no check for a dead killer: alone or with one living member in range, the dead player gets it all (0x44a602).
//
// Not ported: a living minion's kill while its owner is dead. 1.06b pays the dead owner a share on top of the others'.
#include "byte_patch.h"
#include "d2r.h"

#include <algorithm>
#include <cstddef>
#include <cstring>

namespace party_exp {

constexpr auto Share(int32_t experience, int32_t levelSum, int32_t level, bool killer) noexcept -> int32_t {
    const int32_t share = std::max(experience / levelSum, 1) * level;
    return killer ? share + share / 10 : share;
}

// What 0x44fd50 fills on the stack of 0x44a3b0, at rsp+40h.
struct Members {
    d2r::Unit* victim;
    d2r::Unit* unit[8];
    int32_t level[8];
    int32_t count;
    int32_t levelSum;
};
static_assert(offsetof(Members, level) == 0x48 && offsetof(Members, count) == 0x68 && offsetof(Members, levelSum) == 0x6c);

constexpr byte_patch::Patch Patches[] = {
    // cmp ebx,80 * 80 / ja out -> nop nop
    {0x44fe79, "range", 8, {0x81, 0xfb, 0x00, 0x19, 0x00, 0x00, 0x77, 0x50}, {0x81, 0xfb, 0x00, 0x19, 0x00, 0x00, 0x90, 0x90}},
    // The killer's unit type is asked twice, for 0 and for 1. Now once, and 0x34c2c0 (dead) takes the second call:
    // test eax,eax / je on / mov rcx,rdi / call 0x34b9d0 -> dec eax / jg out / mov rcx,rdi / call 0x34c2c0
    {0x44a3ef, "killer type", 12, {0x85, 0xc0, 0x74, 0x11, 0x48, 0x8b, 0xcf, 0xe8, 0xd5, 0x15, 0xf0, 0xff},
     {0xff, 0xc8, 0x7f, 0x0c, 0x48, 0x8b, 0xcf, 0xe8, 0xc5, 0x1e, 0xf0, 0xff}},
    // cmp eax,1 / jne 0x44a709 -> test eax,eax / je on / out: jmp 0x44a709
    {0x44a3fb, "dead killer", 9, {0x83, 0xf8, 0x01, 0x0f, 0x85, 0x05, 0x03, 0x00, 0x00},
     {0x85, 0xc0, 0x74, 0x05, 0xe9, 0x05, 0x03, 0x00, 0x00}},
};

// The split for two members or more, 0x44a62e to 0x44a6e1: its first bytes become a call to Split and a jump to the end.
// The function keeps the game in rsi, the killer in rbx, the experience in r15 and the monster's level in r13.
constexpr uint64_t SplitRva = 0x44a62e;
constexpr uint64_t SplitEnd = 0x44a6e1;
constexpr uint8_t SplitExpected[36] = {
    0x0f, 0x29, 0xb4, 0x24, 0xc0, 0x00, 0x00, 0x00,  // movaps [rsp+0c0h],xmm6
    0x0f, 0x57, 0xf6,                                // xorps xmm6,xmm6
    0x49, 0x63, 0xc0,                                // movsxd rax,r8d
    0x48, 0x6b, 0xc0, 0x59,                          // imul rax,rax,89
    0x66, 0x41, 0x0f, 0x6e, 0xc1,                    // movd xmm0,r9d
    0xf3, 0x0f, 0xe6, 0xc0,                          // cvtdq2pd xmm0,xmm0
    0x48, 0x83, 0xe8, 0x59,                          // sub rax,89
    0x49, 0x0f, 0xaf, 0xc7,                          // imul rax,r15
    0x48,
};
constexpr uint8_t SplitCode[36] = {
    0x48, 0x8b, 0xce,                    // mov rcx,rsi
    0x48, 0x8d, 0x54, 0x24, 0x40,        // lea rdx,[rsp+40h]
    0x4c, 0x8b, 0xc3,                    // mov r8,rbx
    0x45, 0x8b, 0xcf,                    // mov r9d,r15d
    0x44, 0x89, 0x6c, 0x24, 0x20,        // mov [rsp+20h],r13d
    0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,  // mov rax,Split
    0xff, 0xd0,                          // call rax
    0xe9, 0x8f, 0x00, 0x00, 0x00,        // jmp 0x44a6e1
};
constexpr size_t SplitAddress = 21;  // the operand of mov rax

// The two calls the replaced loop makes, which Split makes instead.
constexpr uint8_t GainCall[] = {0xe8, 0x2d, 0x46, 0x00, 0x00};   // 0x44a6ae: call 0x44ece0
constexpr uint8_t AwardCall[] = {0xe8, 0x1c, 0x4c, 0x00, 0x00};  // 0x44a6bf: call 0x44f2e0
// (game, player, level, monster level, share) -> the share after the level difference and the player's own bonuses
using GainFn = int32_t (*)(d2r::Game*, d2r::Unit*, int32_t, int32_t, int32_t) noexcept;
using AwardFn = void (*)(d2r::Game*, d2r::Unit*, int32_t level, int32_t gain) noexcept;

void Split(d2r::Game* game, const Members* members, d2r::Unit* killer, int32_t experience, int32_t monsterLevel) noexcept {
    const auto gain = d2r::Engine<GainFn>(0x44ece0);
    const auto award = d2r::Engine<AwardFn>(0x44f2e0);
    for (int i = 0; i < members->count; ++i) {
        d2r::Unit* member = members->unit[i];
        const int32_t level = members->level[i];
        const int32_t share = Share(experience, members->levelSum, level, member == killer);
        award(game, member, level, gain(game, member, level, monsterLevel, share));
    }
}

}  // namespace party_exp

void InstallPartyExp(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace party_exp;
    if (!context->CheckExpectedBytes(SplitRva, SplitExpected, sizeof(SplitExpected)) ||
        !context->CheckExpectedBytes(0x44a6ae, GainCall, sizeof(GainCall)) ||
        !context->CheckExpectedBytes(0x44a6bf, AwardCall, sizeof(AwardCall))) {
        std::snprintf(report, size, "failed: 0x%llx (party split) is not the expected code; nothing patched",
                      static_cast<unsigned long long>(SplitRva));
        return;
    }
    if (!byte_patch::Apply(*context, Patches, report, size)) {
        return;
    }
    uint8_t code[sizeof(SplitCode)];
    std::memcpy(code, SplitCode, sizeof(code));
    const auto split = reinterpret_cast<uint64_t>(&Split);
    std::memcpy(code + SplitAddress, &split, sizeof(split));
    if (!context->PatchBytes(SplitRva, SplitExpected, sizeof(SplitExpected), code, sizeof(code))) {
        std::snprintf(report, size, "failed: 0x%llx (party split) could not be written; the other changes stay",
                      static_cast<unsigned long long>(SplitRva));
        return;
    }
    std::snprintf(report, size,
                  "on: party experience by level in the same area, no party bonus, killer +10%%, none for a dead killer");
}
