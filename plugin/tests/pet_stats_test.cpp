// petstats: which pets get their owner's level, which keep their own, and that no other monster is touched.
#include "pet_stats.cpp"

using pet_stats::Level;
using pet_stats::LevelOf;

int main() {
    int owner = 0, own = 0;
    for (int32_t monster = -1; monster < 1000; ++monster) {
        owner += LevelOf(monster) == Level::Owner;
        own += LevelOf(monster) == Level::Own;
    }
    static_assert(LevelOf(289) == Level::Owner && LevelOf(292) == Level::Owner && LevelOf(364) == Level::Owner);
    static_assert(LevelOf(356) == Level::Own && LevelOf(357) == Level::Own);
    static_assert(LevelOf(288) == Level::Engine && LevelOf(293) == Level::Engine && LevelOf(362) == Level::Engine);
    if (owner != 6 || own != 2) {
        std::printf("FAILED: %d with their owner's level, %d with their own\n", owner, own);
        return 1;
    }
    return 0;
}
