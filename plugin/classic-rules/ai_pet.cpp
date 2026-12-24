// ai-pet: golems, raised skeletons and mages and the Valkyrie follow their owner as in 1.06b D2Game 0x6fd290d0 and 0x6fd29360.
//
// They share one think, NecroPet (D2R 0x5c1400). Its target choice and its blows are 1.06b's. In 1.06b
// - a pet with a target outside town never leaves it to follow. D2R calls it back past 28 from the owner and warps it past 50;
// - without one it follows past 6 + half the owner's pets, at most 25, and warps past 100 (D2R: 7 or 8, at most 36, and 50);
// - it steps aside for the owner within 25 of the owner's trail (D2R 28 and 30);
// - it never skips following by chance (D2R 15 rolls in 100).
// The walk itself is D2R's (0x5bc940), which tries more free spots than 1.06b's 0x6fd29500 before it gives up.
// D2R's follow function 0x5bd1e0 also serves hirelings, so the hook acts only for the two calls in the pets' think.
#include "ai.h"

#include "byte_patch.h"

#include <intrin.h>

namespace {

using namespace ai;

using PetFollowFn = int64_t (*)(Game*, Unit* pet, Unit* target, Unit* owner, int32_t contact, Context*, int32_t, int32_t) noexcept;
PetFollowFn g_petFollow = nullptr;

enum PetWalk : int32_t { WalkAside = 0, WalkTo = 1, WalkStay = 2, WalkWarp = 3, WalkOffTrail = 4, WalkCircle = 5 };

struct PetView {
    int32_t dist;         // pet to owner
    int32_t reach;        // how far it may stray
    int32_t trail;        // pet to the newest point of the owner's trail
    int32_t ownerMode;    // plrmode
    bool ownerOnWay;      // the owner's path has not arrived in x nor in y
    bool sameArea;
};
auto PetReach(int32_t pets) noexcept -> int32_t { return (std::min)(25, 6 + pets / 2); }
auto PetFollowMode(const PetView& v) noexcept -> PetWalk {
    PetWalk walk = v.ownerMode == 2 || v.ownerMode == 3 || v.ownerMode == 6 || v.ownerOnWay ? WalkAside : WalkStay;
    if (!v.sameArea || v.dist > v.reach) {
        walk = WalkTo;
    }
    if (v.dist > 100) {
        walk = WalkWarp;
    }
    if (v.trail < 25 && (walk == WalkStay || (walk == WalkTo && v.dist < 25))) {
        walk = WalkOffTrail;
    }
    return walk;
}

template <class R, class... A>
auto Call(uint64_t rva, A... args) noexcept -> R {
    return d2r::Engine<R (*)(A...) noexcept>(rva)(args...);
}
auto AreaOf(Unit* unit) noexcept -> int32_t {
    int32_t x = 0, y = 0;
    d2r::UnitXY(unit, &x, &y);
    return Call<int32_t>(0x2efa80, Call<void*>(0x34b440, unit), x, y);
}

auto PetFollow(Game* game, Unit* pet, Unit* target, Unit* owner, int32_t contact) noexcept -> int64_t {
    static std::atomic<uint32_t> count;
    Ran(count, "pet follows its owner");
    const auto walk = [&](PetWalk how, int32_t reach) noexcept {
        return Call<int64_t>(0x5bc940, game, owner, pet, int32_t {how}, 0, 0, static_cast<uint8_t>(reach));
    };
    PetView v {};
    v.dist = move.distance(pet, owner);
    v.ownerMode = d2r::At<int32_t>(owner, d2r::rva::UnitMode);
    v.reach = PetReach(Call<int32_t>(0x4ff480, owner));
    if (v.dist <= 1 && v.ownerMode == 1 && contact == 0) {
        return walk(WalkCircle, v.reach);
    }
    const bool inTown = Call<int32_t>(0x2f0750, Call<void*>(0x34b440, pet)) != 0;
    if (target != nullptr && !inTown) {
        return 0;  // the think goes on to fight
    }
    const auto* path = d2r::At<const uint8_t*>(owner, d2r::rva::UnitPath);
    const auto* player = Call<const uint8_t*>(0x34b240, owner);
    v.ownerOnWay = Call<uint8_t>(0x490c20, owner) != 0 && d2r::At<uint16_t>(path, 0x10) != d2r::At<uint16_t>(path, 0x18) &&
                   d2r::At<uint16_t>(path, 0x12) != d2r::At<uint16_t>(path, 0x1a);
    v.sameArea = AreaOf(owner) == AreaOf(pet);
    v.trail = Call<int32_t>(0x596980, pet, d2r::At<int32_t>(player, 0x1c0), d2r::At<int32_t>(player, 0x1c4));
    return walk(PetFollowMode(v), v.reach);
}

auto PetFollowHook(Game* game, Unit* pet, Unit* target, Unit* owner, int32_t contact, Context* c, int32_t skip,
                   int32_t base) noexcept -> int64_t {
    const uint64_t from = reinterpret_cast<uint64_t>(_ReturnAddress()) - d2r::imageBase;
    const bool fromPet = from == 0x5c12e6 || from == 0x5c1d08;  // golems, skeletons, Valkyrie; raised mages
    return fromPet ? PetFollow(game, pet, target, owner, contact) : g_petFollow(game, pet, target, owner, contact, c, skip, base);
}

constexpr byte_patch::Patch PetLeash[] = {
    // cmp r15d,50 / jle: the warp before the think looks for a target
    {0x5c1136, "warp past 50", 6, {0x41, 0x83, 0xff, 0x32, 0x7e, 0x26}, {0x41, 0x83, 0xff, 0x32, 0xeb, 0x26}},
    // cmp r15d,28 / jle: the call back past 28
    {0x5c1181, "call back past 28", 6, {0x41, 0x83, 0xff, 0x1c, 0x7e, 0x2d}, {0x41, 0x83, 0xff, 0x1c, 0xeb, 0x2d}},
};

}  // namespace

void InstallAiPet(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x10, 0x48, 0x89, 0x6c, 0x24, 0x18,
                                        0x48, 0x89, 0x74, 0x24, 0x20, 0x48, 0x89, 0x4c, 0x24, 0x08};
    static constexpr uint8_t call[] = {0xe8};
    if (!context->CheckExpectedBytes(0x5c12e1, call, 1) || !context->CheckExpectedBytes(0x5c1d03, call, 1)) {
        std::snprintf(report, size, "failed: the pets' think is not the expected code; they stay as D2R has them");
        return;
    }
    if (!Hook(context, 0x5bd1e0, entry, PetFollowHook, &g_petFollow, "pets", report, size)) {
        return;
    }
    if (byte_patch::Apply(*context, PetLeash, report, size)) {
        std::snprintf(report, size, "on: golems, raised skeletons and mages and the Valkyrie follow as in 1.06b");
    }
}
