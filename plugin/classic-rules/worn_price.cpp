// wornprice: a worn item sells for less, as in 1.06b.
//
// 1.06b D2Common 0x6fdbe190 multiplies the price a vendor pays by durability / maximum durability. D2R 0x37041f only pays
// nothing for a broken ethereal item; the patches open that branch to every item and put the formula in it.
#include "byte_patch.h"

namespace worn_price {

constexpr byte_patch::Patch Patches[] = {
    // je (not ethereal) -> nop
    {0x370473, "ethereal only", 2, {0x74, 0x32}, {0x90, 0x90}},
    // ebx maximum durability, eax durability, r15d price. test ebx,ebx / je +9 stay; then
    //   imul r15d / idiv ebx / xchg eax,r15d / nop      64 bits in between, so no price overflows
    {0x37049a, "price", 13, {0x85, 0xdb, 0x74, 0x09, 0x85, 0xc0, 0x7f, 0x05, 0x33, 0xc0, 0x44, 0x8b, 0xf8},
     {0x85, 0xdb, 0x74, 0x09, 0x41, 0xf7, 0xef, 0xf7, 0xfb, 0x41, 0x97, 0x66, 0x90}},
};

}  // namespace worn_price

void InstallWornPrice(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, worn_price::Patches, report, size)) {
        std::snprintf(report, size, "on: vendors pay less for a worn item");
    }
}
