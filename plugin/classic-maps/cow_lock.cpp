// cowlock: whoever saw the Cow King die cannot open the cow level again in that difficulty.
//
// 1.06b D2Game 0x6fd04a60 (open the portal) refuses a player with bit 10 of quest 4. 0x6fd04730 (the Cow King dies) sets it
// for a killer who has finished Terror's End and for everybody in the cow level. D2R still sets it the same way (0x5e2a7f,
// 0x5e2b47), but its opener 0x5da2a0 no longer asks for it.
#include "byte_patch.h"
#include "d2r.h"

namespace cow_lock {

constexpr uint64_t OpenRva = 0x5da2a0;
constexpr uint8_t OpenEntry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x55, 0x56, 0x57, 0x48, 0x83, 0xec, 0x50, 0x48, 0x8b, 0xfa};
constexpr int32_t Quest = 4, CowKingDead = 10;
constexpr int32_t CannotDoThat = 0x15;  // what the opener answers to every other refusal

using OpenFn = int32_t (*)(d2r::Game*, d2r::Unit*) noexcept;
using PlayerDataFn = uint8_t* (*)(d2r::Unit*) noexcept;
using QuestFlagFn = int32_t (*)(void* record, int32_t quest, int32_t bit) noexcept;
using MessageFn = void (*)(d2r::Unit*, int32_t message, d2r::Unit*) noexcept;
OpenFn g_open = nullptr;

auto Open(d2r::Game* game, d2r::Unit* player) noexcept -> int32_t {
    uint8_t* data = d2r::Engine<PlayerDataFn>(d2r::rva::UnitPlayerData)(player);
    const auto difficulty = d2r::At<uint8_t>(game, d2r::rva::GameDifficulty);
    void* record = d2r::At<void*>(data, d2r::rva::PlayerQuests + difficulty * 8);
    if (d2r::Engine<QuestFlagFn>(d2r::rva::QuestFlag)(record, Quest, CowKingDead) != 0) {
        d2r::Engine<MessageFn>(d2r::rva::ClientMessage)(player, CannotDoThat, player);
        return 0;
    }
    return g_open(game, player);
}

}  // namespace cow_lock

void InstallCowLock(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace cow_lock;
    if (context->InstallInlineHook(OpenRva, OpenEntry, sizeof(OpenEntry), Open, &g_open)) {
        std::snprintf(report, size, "on: the cow level stays closed after the Cow King dies");
    } else {
        std::snprintf(report, size, "failed: 0x%llx (open the cow level) is not the expected code; nothing patched",
                      static_cast<unsigned long long>(OpenRva));
    }
}
