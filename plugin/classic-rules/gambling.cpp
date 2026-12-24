// gambling: the gamble window and its prices as in 1.06b.
//
// 1.06b D2Game 0x6fd23ce0 offers 12 random items; a ring or amulet is as likely as any other item, and a bought one leaves
// its place empty. D2R 0x541880 offers 14 with a ring and an amulet first, and 0x53d850 refills the place.
// The price is (cost * 5 + 600) * 5, half for armor, at most 800,000 (D2Common 0x6fdbe190), whatever the item turns out to
// be. The tables hold it as "gamble cost", which D2R still reads for items of format 0; an item of a Classic game has 2.
#include "byte_patch.h"

namespace gambling {

constexpr byte_patch::Patch Patches[] = {
    // cmp ebp,2 / jge random pick -> cmp ebp,0
    {0x541a25, "ring and amulet", 3, {0x83, 0xfd, 0x02}, {0x83, 0xfd, 0x00}},
    // cmp ebp,14 -> 12
    {0x541a7c, "item count", 3, {0x83, 0xfd, 0x0e}, {0x83, 0xfd, 0x0c}},
    // je (not a gamble) -> jmp past the refill
    {0x53e7f2, "refill", 6, {0x0f, 0x84, 0x99, 0x04, 0x00, 0x00}, {0x90, 0xe9, 0x99, 0x04, 0x00, 0x00}},
    // cmp ax,r12w (1) -> cmp al,100: read the column for every format below expansion's
    {0x36f252, "price", 4, {0x66, 0x41, 0x3b, 0xc4}, {0x3c, 0x64, 0x90, 0x90}},
};

}  // namespace gambling

void InstallGambling(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, gambling::Patches, report, size)) {
        std::snprintf(report, size, "on: 12 random gambles at 1.06b's prices, no refill");
    }
}
