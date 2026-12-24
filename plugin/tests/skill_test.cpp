// The 1.06b skill formulas.
#include "freezing_arrow.cpp"
#include "iron_maiden_merc.cpp"
#include "lightning_mastery.cpp"
#include "monster_bolts.cpp"
#include "multishot.cpp"

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++g_failed;
    }
}
}  // namespace

int main() {
    using namespace lightning_mastery;
    Check(Percent(0) == 0 && Percent(1) == 15 && Percent(20) == 63, "Lightning Mastery 0, 15, 63%");
    // base, shift, least, percent: 1.06b takes the percent before the shift
    Check(Cost(24, 8, 1, 0) == 24 * 256, "without the mastery the full cost");
    Check(Cost(24, 8, 1, 15) == 21 * 256 && Cost(24, 8, 1, 63) == 9 * 256, "24 mana: 21 at 15%, 9 at 63%");
    Check(Cost(1, 7, 1, 63) == 256, "never below 1 point");
    Check(InTab(54) && !InTab(47), "Teleport, not Fire Ball");
    Check(Refund(15 * 256, 15 * 256, 6 * 256) == 9 * 256 && Refund(15 * 256, 15 * 256, 15 * 256) == 0, "15 mana taken, 9 back");
    Check(Refund(1920, 3840, 1536) == 1152 && Refund(0, 3840, 1536) == 0 && Refund(-9, 3840, 1536) == 0, "half a charge, none, and mana gained");
    for (const auto& site : Sites) {
        if (site.size == 5) {
            const auto target = [&](const uint8_t* code) {
                int32_t distance;
                std::memcpy(&distance, code + 1, sizeof(distance));
                return site.rva + 5 + distance;
            };
            Check(target(site.expected) == ServerCharge && target(site.bytes) == Sites[0].rva, "a call of the charge goes to the plugin");
            continue;
        }
        Check((site.bytes[0] == 0x48 && site.bytes[1] == 0xb8) || (site.bytes[0] == 0x49 && site.bytes[1] == 0xba), "the call's target sits where the address goes");
    }
    Check(monster_bolts::Level(334, 5, 26) == 26 && monster_bolts::Level(335, 3, 60) == 60, "the monster's level");
    Check(monster_bolts::Level(185, 6, 26) == 6 && monster_bolts::Level(337, 4, 26) == 4, "other skills keep theirs, Hydra too");
    const auto& maiden = iron_maiden_merc::Sites[0];
    Check(std::memcmp(maiden.expected, maiden.bytes, 10) == 0 && maiden.bytes[10] == 0x90 && maiden.bytes[11] == 0x90, "only the hireling jump goes");
    Check(freezing_arrow::Physical(100, 300, 50, 0) == 150 && freezing_arrow::Physical(300, 100, 50, 40) == 210, "low + roll, then the percent");
    Check(freezing_arrow::Physical(100, 100, 0, -200) == 10, "at least a tenth");
    Check(freezing_arrow::WithoutOwnHit(3) == 1, "the arrow goes, without its own hit");
    int32_t shots = 0, sumX = 0, farthest = 0;
    multishot::Shots(2, 10, 20, 1, 0, [&](int32_t x, int32_t) { ++shots, sumX += x, farthest = std::max(farthest, x); });
    Check(multishot::Pairs(3) == 1 && shots == 4 && sumX == 40 && farthest == 12, "one pair for an odd id, two for an even one");
    for (const auto& site : multishot::Sites) {
        const size_t address = &site == multishot::Sites ? multishot::ServerAddress : multishot::ClientAddress;
        Check(site.bytes[address - 2] == 0x48 && site.bytes[address - 1] == 0xb8, "multishot: the address follows mov rax");
    }
    return g_failed == 0 ? 0 : 1;
}
