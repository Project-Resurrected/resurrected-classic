// openwounds: open wounds is a small bleed on normal monsters, as in 1.06b.
//
// 1.06b D2Game 0x6fd3d780, the event of item stat 135: only a player's melee swing (raised in 0x6fd1dfa0), only against a
// monster that is no champion, unique or boss (elite.h). The target regenerates 20 less a frame (20/256 of a life point) for
// 100 + 2 x the attacker's level frames, whatever the level.
// D2R rolls the same chance, but the loss grows with the level, lasts 200 frames, and missiles, players and elites count.
// Its body lives in D2RCore.dll 0x3ce6c0 (found by Resurrected 09). This part rewrites the middle of it, from the level
// curve to the fields of the timed stat, as a call to Duration().
#include <D2RLPlugin/api.h>

#include "core_patch.h"
#include "elite.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace open_wounds {

constexpr int32_t Regeneration = -20;

auto Frames(int32_t level) noexcept -> int32_t {
    return 100 + 2 * level;
}

// In D2RCore.dll
constexpr uint64_t CurveRva = 0x3ce753;   // mov ebx,40: the level curve, the player divisor and the elite test follow
constexpr uint64_t ResumeRva = 0x3ce802;  // mov [rsp+0x40],ebx: the timed stat's amount
constexpr uint64_t LeaveRva = 0x3ce849;   // the epilogue, returns ebx
constexpr uint64_t BlockRva = 0x630160;   // the timed stat's first fields {skill 0, level 1, 200 frames, stat 74}
constexpr uint64_t SlotRva = 0x3ce878;    // int3 padding behind the function, room for the address of Duration()
constexpr size_t PatchSize = 63;
static_assert(CurveRva + PatchSize <= ResumeRva);

// At the curve: eax the attacker's level, rsi the attacker, rdi the target, ebp the event.
void BuildPatch(uint8_t (&out)[PatchSize]) noexcept {
    const uint8_t code[PatchSize] = {
        0x89, 0xc1,                                 // +0  mov ecx,eax
        0x48, 0x89, 0xfa,                           // +2  mov rdx,rdi
        0x49, 0x89, 0xf0,                           // +5  mov r8,rsi
        0x41, 0x89, 0xe9,                           // +8  mov r9d,ebp
        0xff, 0x15, 0, 0, 0, 0,                     // +11 call [slot]
        0x31, 0xdb,                                 // +17 xor ebx,ebx
        0x85, 0xc0,                                 // +19 test eax,eax
        0x0f, 0x84, 0, 0, 0, 0,                     // +21 je leave
        0x48, 0x89, 0x74, 0x24, 0x20,               // +27 mov [rsp+0x20],rsi
        0x48, 0x89, 0x7c, 0x24, 0x28,               // +32 mov [rsp+0x28],rdi
        0x0f, 0x28, 0x05, 0, 0, 0, 0,               // +37 movaps xmm0,[block]
        0x0f, 0x11, 0x44, 0x24, 0x30,               // +44 movups [rsp+0x30],xmm0
        0x89, 0x44, 0x24, 0x38,                     // +49 mov [rsp+0x38],eax (the frames, over the 200)
        0xbb, 0, 0, 0, 0,                           // +53 mov ebx,Regeneration
        0xe9, 0, 0, 0, 0,                           // +58 jmp resume
    };
    std::memcpy(out, code, sizeof(code));
    const auto displacement = [&out](size_t at, uint64_t target) {
        const auto value = static_cast<int32_t>(static_cast<int64_t>(target) - static_cast<int64_t>(CurveRva + at + 4));
        std::memcpy(out + at, &value, sizeof(value));
    };
    displacement(13, SlotRva);
    displacement(23, LeaveRva);
    displacement(40, BlockRva);
    std::memcpy(out + 54, &Regeneration, sizeof(Regeneration));
    displacement(59, ResumeRva);
}

namespace {

constexpr int MeleeEvent = 5;  // domeleedamage; 6 is a missile's

constexpr uint64_t ExpectedRva = CurveRva - 16;  // the attacker's level into eax, then the first curve instruction
constexpr uint8_t Expected[] = {
    0x48, 0x89, 0xf1, 0xba, 0x0c, 0x00, 0x00, 0x00, 0x45, 0x31, 0xc0, 0xe8, 0x7d, 0xa4, 0x00, 0x00, 0xbb, 0x28, 0x00, 0x00,
};
constexpr uint64_t ExpectedTailRva = 0x3ce7ea;  // neg ebx, the timed stat, the resume point
constexpr uint8_t ExpectedTail[] = {
    0xf7, 0xdb, 0x48, 0x89, 0x74, 0x24, 0x20, 0x48, 0x89, 0x7c, 0x24, 0x28, 0x0f, 0x28, 0x05, 0x63, 0x19, 0x26, 0x00,
    0x0f, 0x11, 0x44, 0x24, 0x30, 0x89, 0x5c, 0x24, 0x40, 0xc7, 0x44, 0x24, 0x44, 0x3e, 0x00, 0x00, 0x00,
};
constexpr uint8_t ExpectedLeave[] = {0x48, 0x8b, 0x44, 0x24, 0x60, 0x48, 0x31, 0xe0};
constexpr uint8_t ExpectedSlot[] = {0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc};
constexpr int32_t ExpectedBlock[] = {0, 1, 200, 74};

// Called by the patched body. 0: no wound.
auto Duration(int32_t level, d2r::Unit* target, d2r::Unit* attacker, int32_t event) noexcept -> int32_t {
    if (event != MeleeEvent || d2r::At<int32_t>(attacker, d2r::rva::UnitType) != 0 ||
        d2r::At<int32_t>(target, d2r::rva::UnitType) != 1 || elite::Is(target)) {
        return 0;
    }
    return Frames(level);
}

}  // namespace
}  // namespace open_wounds

void InstallOpenWounds(const D2RL::PluginContext*, char* report, size_t size) noexcept {
    using namespace open_wounds;
    uint8_t* const core = core_patch::Base(report, size);
    if (core == nullptr) {
        return;
    }
    if (std::memcmp(core + ExpectedRva, Expected, sizeof(Expected)) != 0 ||
        std::memcmp(core + ExpectedTailRva, ExpectedTail, sizeof(ExpectedTail)) != 0 ||
        std::memcmp(core + LeaveRva, ExpectedLeave, sizeof(ExpectedLeave)) != 0 ||
        std::memcmp(core + SlotRva, ExpectedSlot, sizeof(ExpectedSlot)) != 0 ||
        std::memcmp(core + BlockRva, ExpectedBlock, sizeof(ExpectedBlock)) != 0) {
        std::snprintf(report, size, "failed: D2RCore.dll 0x%llx is not the expected code; nothing patched",
                      static_cast<unsigned long long>(CurveRva));
        return;
    }
    uint8_t code[PatchSize];
    BuildPatch(code);
    const void* const duration = reinterpret_cast<const void*>(&Duration);
    if (!core_patch::Pin(duration) || !core_patch::Write(core + SlotRva, &duration, sizeof(duration)) ||
        !core_patch::Write(core + CurveRva, code, sizeof(code))) {
        std::snprintf(report, size, "failed: D2RCore.dll 0x%llx could not be written; D2R's open wounds stays",
                      static_cast<unsigned long long>(CurveRva));
        return;
    }
    std::snprintf(report, size, "on: open wounds is a small bleed on normal monsters");
}
