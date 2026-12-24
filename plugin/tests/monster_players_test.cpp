// monplayers: 1.06b's life and experience for 1 to 8 players, and the bytes that carry them.
#include "monster_players.cpp"

#include <cstring>

int main() {
    using namespace monster_players;
    int failed = 0;
    const auto check = [&failed](bool ok, const char* what) {
        if (!ok) {
            std::printf("FAILED: %s\n", what);
            ++failed;
        }
    };
    for (int n = 1; n <= 8; ++n) {
        constexpr int Life = 445, Experience = 30000;
        check(Life + Life * LifePercent(n) / 100 == Life * n, "life is n times the monster's");
        const int classic = Experience + (n - 1) * Experience / 3 * 2;
        const int ours = Experience + Experience * ExpPercent(n) / 100;
        check(ours - classic <= Experience / 200 && classic - ours <= Experience / 200, "experience within half a percent");
    }
    check(ExpPercent(2) == 67 && ExpPercent(8) == 467, "67% for the second player, 467% for seven more");

    const byte_patch::Patch& life = Patches[1];  // 6 to 8 players: 250, 300, 350 -> 500, 600, 700
    check(life.rva == 0x1d3d4a8 + 24 && life.size == 12, "slot 6 of the life table");
    check(life.expected[0] == 250 && life.expected[4] == 44 && life.expected[5] == 1, "D2R's values are expected");
    check(life.bytes[0] == 0xf4 && life.bytes[1] == 1 && life.bytes[8] == 0xbc && life.bytes[9] == 2, "little-endian values");

    const byte_patch::Patch& revive = Patches[5];
    int32_t call = 0;
    std::memcpy(&call, revive.bytes + 8, 4);
    check(revive.rva == 0x55e9c6 && revive.rva + 12 + call == 0x2f48c0, "revive reads the base stat");
    check(revive.bytes[6] == 7, "of the maximum life");
    check(revive.rva + 16 + revive.bytes[15] == 0x55e9f8, "and goes on where the current life is set");
    return failed;
}
