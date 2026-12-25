// bossitems: the shares of the three qualities, which item stays, and the walk through a treasure class.
#include "boss_items.cpp"

#include <vector>

namespace {

int g_failed = 0;
void Check(int got, int want, const char* what) {
    if (got != want) {
        std::printf("FAILED: %s: %d, not %d\n", what, got, want);
        ++g_failed;
    }
}

// Drops with items of these qualities: how many were made, and how many of them taken back.
void Dropped(int wanted, std::vector<int> qualities, int made, int back, const char* what) {
    int gotMade = 0, gotBack = 0;
    boss_items::Drop(
        wanted, [&]() -> int* { return gotMade < static_cast<int>(qualities.size()) ? &qualities[gotMade++] : nullptr; },
        [](const int* item) { return *item; }, [&](const int*) { ++gotBack; });
    Check(gotMade, made, what);
    Check(gotBack, back, what);
}

}  // namespace

int main() {
    using namespace boss_items;
    int count[8] = {};
    for (uint32_t roll = 0; roll < 100; ++roll) {
        ++count[Quality(roll)];
    }
    Check(count[Rare], 60, "rare");
    Check(count[Unique], 30, "unique");
    Check(count[Set], 10, "set");
    Check(UpgradePercent(0), 0, "exceptional in Normal");
    Check(UpgradePercent(2), 40, "exceptional in Hell");

    Dropped(Rare, {Rare}, 1, 0, "the first fits");
    Dropped(Unique, {Rare}, 1, 0, "rare for unique");
    Dropped(Set, {4, 4, Set}, 3, 2, "the third fits");
    Dropped(Set, {4, 4, 4, 4, Set}, 4, 3, "the fourth stays");
    Dropped(Set, {}, 0, 0, "nothing can be made");

    const Share shares[] = {{0, 0, 11, IsClass, {}}, {10, 10, 12, IsClass, {}}, {20, 20, 13, 0, {}}};
    Check(Pick(shares, 3, 0)->id, 11, "first share");
    Check(Pick(shares, 3, 9)->id, 11, "end of the first share");
    Check(Pick(shares, 3, 10)->id, 12, "second share");
    Check(Pick(shares, 3, 21)->id, 13, "last share");
    Check(Pick(shares, 0, 0) == nullptr, 1, "an empty class");
    Check(ListName(0x3f) == nullptr, 1, "Izual has no bonus");
    return g_failed;
}
