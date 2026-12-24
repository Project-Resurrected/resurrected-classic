// sequences: 1.06b's frame lists for Jab, Impale, Double Swing, Frenzy, Lightning, Chain Lightning and Leap Attack.
//
// A sequence skill plays a list of animation frames, some of which carry an event: 1 is a hit, 3 the swing sound. The lists
// are in the program, not in a table: 1.06b D2Common 0x6fdf5de0, one per sequence and weapon class, D2R 0x2386650. Lists 1 to
// 15 are all of Classic's. The ones not named here hold the same frames in both games. Host and client read the same D2R table
// (0x3cb890), so the part only changes data there. The one exception is Double Swing's hand, see below.
#include <D2RLPlugin/api.h>

#include "byte_patch.h"
#include "d2r.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <span>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace sequences {

// D2R's layouts
struct Frame {
    uint8_t mode, number, event = 0;
};
struct FrameBytes {
    uint8_t unused[2], mode, number, direction, event;
};
struct Entry {
    uint64_t frames;
    uint32_t count, length, step, unused;
};
static_assert(sizeof(FrameBytes) == 6 && sizeof(Entry) == 24);

template <size_t N>
constexpr auto List(const Frame (&frames)[N]) noexcept -> std::array<FrameBytes, N> {
    std::array<FrameBytes, N> list {};
    for (size_t i = 0; i < N; ++i) {
        list[i] = {{0, 0}, frames[i].mode, frames[i].number, 0, frames[i].event};
    }
    return list;
}

// Two stabs; D2R has three.
constexpr auto JabOneHand = List({{7, 5}, {7, 6, 3}, {7, 8}, {7, 9, 1}, {7, 10}, {7, 11}, {7, 13}, {8, 6, 3}, {8, 8}, {8, 9, 1},
    {8, 10}, {8, 13}});
constexpr auto JabTwoHand = List({{7, 2}, {7, 7, 3}, {7, 9}, {7, 10, 1}, {7, 12}, {7, 13}, {7, 15}, {8, 4}, {8, 6, 3}, {8, 9},
    {8, 10, 1}, {8, 11}, {8, 13}, {8, 15}});
constexpr auto ImpaleOneHand = List({{7, 0}, {7, 1}, {7, 2}, {7, 3}, {7, 3}, {7, 4}, {7, 4}, {7, 5}, {7, 5}, {7, 6}, {7, 7, 1},
    {7, 8}, {7, 9}, {7, 10}, {7, 10}, {7, 10}, {7, 10}, {7, 10}, {7, 11}, {7, 12}, {7, 13}, {7, 14}});
constexpr auto ImpaleTwoHand = List({{7, 0}, {7, 1}, {7, 2}, {7, 3}, {7, 4}, {7, 5}, {7, 6}, {7, 6}, {7, 7}, {7, 7}, {7, 8}, {7, 8},
    {7, 9, 1}, {7, 10}, {7, 11}, {7, 11}, {7, 11}, {7, 11}, {7, 11}, {7, 12}, {7, 13}, {7, 14}, {7, 15}, {7, 16}, {7, 17}});
constexpr auto Lightning = List({{10, 0}, {10, 1}, {10, 2}, {10, 3}, {10, 4}, {10, 5}, {10, 6}, {10, 7}, {10, 8}, {10, 9, 1},
    {10, 9}, {10, 9}, {10, 9}, {10, 9}, {10, 10}, {10, 9}, {10, 9}, {10, 9}, {10, 9}, {10, 10}, {10, 11}, {10, 12}, {10, 13}});

// 1.06b's Barbarian leaps with one list whatever the weapon (0x6fd9bb2e). D2R has it for bare hands and two weapons, and longer
// ones for the rest, although its landing (0x568920) always resumes at place 16, the hit of the short list.
constexpr uint64_t LeapAttackFrames = 0x2384830;
constexpr uint32_t LeapAttackCount = 22;

// Double Swing and Frenzy play the same frames in both games; the two hits come later in 1.06b.
constexpr byte_patch::Patch DoubleSwing[] = {
    {0x2384308, "Double Swing, first hit", 12, {0, 0, 7, 7, 0, 1, 0, 0, 7, 9, 0, 0}, {0, 0, 7, 7, 0, 0, 0, 0, 7, 9, 0, 1}},
    {0x2384326, "Double Swing, D2R's second hit", 6, {0, 0, 15, 2, 0, 1}, {0, 0, 15, 2, 0, 0}},
    {0x238433e, "Double Swing, second hit", 6, {0, 0, 15, 8, 0, 0}, {0, 0, 15, 8, 0, 1}},
    // D2R's server gives the first hit to the right hand when its place in the list is even: 4, then 9. 1.06b's are 5 and 13, and
    // it tells them apart by the animation frame (D2Game 0x6fd39f97). Here the first hit is any before place 9.
    // and eax,0x80000001 / jge / dec eax / or eax,-2 / inc eax / test eax,eax / je -> cmp eax,9 / jmp to the last / ... / jl
    {0x567905, "Double Swing's hand", 18,
     {0x25, 0x01, 0x00, 0x00, 0x80, 0x7d, 0x07, 0xff, 0xc8, 0x83, 0xc8, 0xfe, 0xff, 0xc0, 0x85, 0xc0, 0x0f, 0x84},
     {0x83, 0xf8, 0x09, 0xeb, 0x0b, 0x7d, 0x07, 0xff, 0xc8, 0x83, 0xc8, 0xfe, 0xff, 0xc0, 0x85, 0xc0, 0x0f, 0x8c}},
};

constexpr size_t PatchCount = std::size(DoubleSwing) + 2 + 2 + 14 + 5;

auto BuildPatches(uint64_t imageBase) noexcept -> std::array<byte_patch::Patch, PatchCount> {
    std::array<byte_patch::Patch, PatchCount> patches {};
    size_t used = 0;
    for (const byte_patch::Patch& patch : DoubleSwing) {
        patches[used++] = patch;
    }
    const auto replace = [&](const char* what, uint64_t entry, uint64_t oldFrames, uint32_t oldCount, uint64_t frames,
                             size_t frameCount) {
        const auto count = static_cast<uint32_t>(frameCount);
        const Entry before = {imageBase + oldFrames, oldCount, oldCount, 0x100, 0};
        const Entry after = {frames, count, count, 0x100, 0};
        static_assert(sizeof(Entry) <= sizeof(byte_patch::Patch::expected));
        byte_patch::Patch& patch = patches[used++];
        patch = {entry, what, sizeof(Entry), {}, {}};
        std::memcpy(patch.expected, &before, sizeof(before));
        std::memcpy(patch.bytes, &after, sizeof(after));
    };
    const auto address = [](const auto& list) { return reinterpret_cast<uint64_t>(list.data()); };
    replace("Jab, one hand", 0x2383168, 0x2383060, 18, address(JabOneHand), JabOneHand.size());
    replace("Jab, two hands", 0x2383180, 0x23830d0, 21, address(JabTwoHand), JabTwoHand.size());
    replace("Impale, one hand", 0x2383e28, 0x2383d00, 21, address(ImpaleOneHand), ImpaleOneHand.size());
    replace("Impale, two hands", 0x2383e40, 0x2383d80, 24, address(ImpaleTwoHand), ImpaleTwoHand.size());
    for (uint64_t weapon = 0; weapon < 14; ++weapon) {
        replace("Lightning", 0x2384530 + weapon * sizeof(Entry), 0x23844b0, 19, address(Lightning), Lightning.size());
    }
    const auto leapAttack = [&](uint64_t entry, uint64_t oldFrames, uint32_t oldCount) {
        replace("Leap Attack", entry, oldFrames, oldCount, imageBase + LeapAttackFrames, LeapAttackCount);
    };
    leapAttack(0x2384ad8, 0x23848c0, 25);  // one hand, stab
    leapAttack(0x2384af0, 0x2384960, 28);  // two hands, stab
    leapAttack(0x2384b08, 0x23848c0, 25);  // one hand, swing
    leapAttack(0x2384b20, 0x2384a10, 27);  // two hands, swing
    leapAttack(0x2384b68, 0x2384960, 28);  // staff
    return patches;
}

}  // namespace sequences

void InstallSequences(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace sequences;
    HMODULE self = nullptr;  // the game holds pointers to this plugin's lists from now on
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            reinterpret_cast<LPCWSTR>(Lightning.data()), &self)) {
        std::snprintf(report, size, "failed: the plugin could not be kept loaded; nothing patched");
        return;
    }
    if (byte_patch::Apply(*context, BuildPatches(d2r::imageBase), report, size)) {
        std::snprintf(report, size, "on: Jab strikes twice; hits and frames of the sequence skills as in 1.06b");
    }
}
