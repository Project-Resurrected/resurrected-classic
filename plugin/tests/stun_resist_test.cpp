// stunresist: who resists a stun, and where the patched code goes.
#include "stun_resist.cpp"

#include "fake_engine.h"

namespace {
uint32_t g_seed[2];
auto Seed(d2r::Unit*) noexcept -> uint32_t* { return g_seed; }
}  // namespace

int main() {
    using namespace stun_resist;
    int failed = 0;
    const auto check = [&failed](bool ok, const char* what) {
        if (!ok) {
            std::printf("FAILED: %s\n", what);
            ++failed;
        }
    };
    int rolls = 0;
    const auto resists = [&rolls](int32_t classId, uint16_t flags, uint32_t roll) {
        return Resists(classId, flags, [&rolls, roll](uint32_t below) { return ++rolls, below == 2 ? roll : 99; });
    };
    check(!resists(0, 0, 0) && !resists(0, 0x10, 0) && rolls == 0, "a plain monster and a minion never resist, without a roll");
    for (const uint16_t flag : {uint16_t {0x2}, uint16_t {0x4}, uint16_t {0x8}}) {
        check(resists(0, flag, 0) && !resists(0, flag, 1), "super uniques, champions and uniques resist on a roll of 0");
    }
    check(resists(256, 0, 0) && !resists(256, 0, 1), "Izual resists half");
    check(!resists(250, 0, 0), "the Summoner does not resist");
    for (const int32_t boss : {156, 211, 242, 243}) {
        check(resists(boss, 0, 0) && resists(boss, 0, 1), "the act bosses always resist");
    }

    // through the engine's structures: half of many rolls of the attacker's seed
    d2r::api.unitSeed = Seed;
    uint8_t data[0x40] = {}, target[0x200] = {};
    const uint8_t* const dataAddress = data;
    std::memcpy(target + d2r::rva::UnitData, &dataAddress, sizeof(dataAddress));
    data[TypeFlags] = 0x8;
    g_seed[0] = 12345;
    g_seed[1] = 666;
    int resisted = 0;
    for (int i = 0; i < 10000; ++i) {
        resisted += TargetResists(nullptr, reinterpret_cast<d2r::Unit*>(target)) ? 1 : 0;
    }
    check(resisted > 4800 && resisted < 5200, "a unique resists about half");

    constexpr uint64_t Start = 0x451c67;
    int32_t end = 0;
    std::memcpy(&end, Site.bytes + 22, sizeof(end));
    check(Start + 26 + end == 0x451e31, "resisted: the end of the function");
    check(Start + 28 + Site.bytes[27] == 0x451cc7, "not resisted: after the boss test");
    check(Site.bytes[Address - 2] == 0x48 && Site.bytes[Address - 1] == 0xb8, "the function's address follows mov rax");
    return failed;
}
