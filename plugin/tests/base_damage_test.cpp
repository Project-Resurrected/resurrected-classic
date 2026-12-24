// 1.06b's extra point of weapon damage (D2Common 0x6fdb9460, 0x6fdb9b50).
#include "base_damage.h"

#include <cstdio>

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
    using base_damage::HasPoint;
    using base_damage::WithPoint;
    Check(HasPoint(10, false, false), "enhanced damage on any item");
    Check(!HasPoint(0, false, true), "plain + damage on a magic, rare or set item");
    Check(HasPoint(0, true, true), "plain + damage on a unique item");
    Check(!HasPoint(0, true, false), "a unique item without damage mods");

    Check(WithPoint(5, 5) == 6 && WithPoint(6, 6) == 7, "Stoutnail: 5-6 becomes 6-7");
    Check(WithPoint(WithPoint(5, 5), 5) == 6, "a second mod or a reload adds nothing");
    Check(WithPoint(0, 0) == 0, "a damage pair the weapon does not have stays empty");
    Check(WithPoint(3, 5) == 3, "a damage something else changed stays");
    return g_failed;
}
