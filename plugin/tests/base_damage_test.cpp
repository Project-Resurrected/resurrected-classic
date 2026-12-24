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
    using base_damage::WithPoint;
    Check(WithPoint(5, 5, 100) == 6 && WithPoint(6, 6, 100) == 7, "Stoutnail: 5-6 becomes 6-7");
    Check(WithPoint(1, 1, 0) == 1 && WithPoint(4, 4, 0) == 4, "Gull: plain + damage leaves the dagger's 1-4");
    Check(WithPoint(WithPoint(5, 5, 100), 5, 100) == 6, "a second mod or a reload adds nothing");
    Check(WithPoint(0, 0, 100) == 0, "a damage pair the weapon does not have stays empty");
    Check(WithPoint(3, 5, 100) == 3, "a damage something else changed stays");
    return g_failed;
}
