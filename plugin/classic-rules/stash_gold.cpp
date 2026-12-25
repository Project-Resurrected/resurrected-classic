// stashgold: the stash takes 50,000 gold more for every ten levels, as in 1.06b.
//
// 1.06b D2Common 0x6fdd92d0: (level / 10 + 1) * 50,000. D2R 0x34b310 answers 2,500,000 to all 21 places that ask. Only
// three get the new limit: the maximum the stash shows, and a deposit on the client and on the server. The others
// compare a total with it and set the stash to zero when it is higher: both loaders (0x4207bf, 0x53128a), and every
// payment, withdrawal and death (0x541830, 0x4bb362, 0x425df3...). They keep D2R's number, so gold a character already
// has above the new limit stays and can be taken out or spent. 1.06b's own loader empties such a stash (D2Game
// 0x6fcf8bbb).
#include "byte_patch.h"
#include "d2r.h"

#include <intrin.h>

#include <algorithm>

namespace stash_gold {

constexpr int32_t EngineLimit = 2'500'000;
constexpr int32_t Level = 12, StashGold = 15;  // stats

constexpr auto Limit(int32_t level) noexcept -> int32_t { return (level / 10 + 1) * 50'000; }

constexpr uint64_t GetterRva = 0x34b310;
constexpr uint8_t Getter[16] = {0xb8, 0xa0, 0x25, 0x26, 0x00, 0xc3,  // mov eax,2500000 / ret
                                0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc};

struct Call {
    uint64_t rva;
    uint8_t code[5];
};
constexpr Call Shown = {0x23b00f, {0xe8, 0xfc, 0x02, 0x11, 0x00}};
constexpr Call ClientDeposit = {0x14f585b, {0xe8, 0xb0, 0x5a, 0xe5, 0xfe}};
constexpr Call ServerDeposit = {0x4bb11b, {0xe8, 0xf0, 0x01, 0xe9, 0xff}};

// `from`: where the call returns to.
auto Answer(uint64_t from, d2r::Unit* unit) noexcept -> int32_t {
    const auto is = [from](const Call& call) noexcept { return from == call.rva + sizeof(call.code); };
    const bool deposit = is(ClientDeposit) || is(ServerDeposit);
    if (unit == nullptr || (!deposit && !is(Shown))) {
        return EngineLimit;
    }
    const int32_t limit = Limit(d2r::api.unitStat(unit, Level, 0));
    // Both deposits subtract the gold in the stash: over the limit there is no room, never less than none.
    return deposit ? std::max(limit, d2r::api.unitStat(unit, StashGold, 0)) : limit;
}

__declspec(noinline) auto OnGetter(d2r::Unit* unit) noexcept -> int32_t {
    return Answer(reinterpret_cast<uint64_t>(_ReturnAddress()) - d2r::imageBase, unit);
}

}  // namespace stash_gold

void InstallStashGold(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace stash_gold;
    for (const Call& call : {Shown, ClientDeposit, ServerDeposit}) {
        if (!context->CheckExpectedBytes(call.rva, call.code, sizeof(call.code)) ||
            byte_patch::ReplacedByLoader(reinterpret_cast<const uint8_t*>(context->exeBase), call.rva)) {
            std::snprintf(report, size, "failed: 0x%llx (stash limit) is not the expected code; nothing patched",
                          static_cast<unsigned long long>(call.rva));
            return;
        }
    }
    // mov rax,OnGetter / jmp rax, in the getter and the padding after it
    byte_patch::Patch patch = {GetterRva, "stash limit", sizeof(Getter), {},
                               {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xe0, 0xcc, 0xcc, 0xcc, 0xcc}};
    std::memcpy(patch.expected, Getter, sizeof(Getter));
    const auto target = reinterpret_cast<uint64_t>(&OnGetter);
    std::memcpy(patch.bytes + 2, &target, sizeof(target));
    if (byte_patch::Apply(*context, std::span(&patch, 1), report, size)) {
        std::snprintf(report, size, "on: the stash holds 50,000 gold, and 50,000 more for every ten levels");
    }
}
