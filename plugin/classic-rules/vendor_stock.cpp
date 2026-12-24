// vendorstock: what vendors offer, as in 1.06b.
//
// D2R 0x53c9f0 is 1.06b's own fill routine (D2Game 0x6fd216b0) with later rules added; the patches take those out:
//   the vendor's level is yours, not yours + 5 (both stop at 12, 20, 28, 36 by act in Normal: actinfo.txt)
//   an item above that level is still offered, and plain items do not stop at level 25
//   level 25 does not add 1 to 3 magic items of each kind
//   no exceptional items in Nightmare and Hell (1.06b 0x6fd21940 makes none), and the better potions there from level 1
#include "byte_patch.h"

namespace vendor_stock {

constexpr byte_patch::Patch Patches[] = {
    // lea r8d,[rax+5] -> [rax+0]
    {0x53ca65, "vendor level", 4, {0x44, 0x8d, 0x40, 0x05}, {0x44, 0x8d, 0x40, 0x00}},
    // jg next item -> nop
    {0x53cae6, "item level", 6, {0x0f, 0x8f, 0x52, 0x03, 0x00, 0x00}, {0x66, 0x0f, 0x1f, 0x44, 0x00, 0x00}},
    // jl -> jmp: below level 25
    {0x53caf0, "plain items", 2, {0x7c, 0x08}, {0xeb, 0x08}},
    {0x53cd2f, "more magic items", 2, {0x7c, 0x13}, {0xeb, 0x13}},
    // jle no upgrade -> nop: your level against 25
    {0x540f30, "better potions", 6, {0x0f, 0x8e, 0xa9, 0x01, 0x00, 0x00}, {0x66, 0x0f, 0x1f, 0x44, 0x00, 0x00}},
    // jae -> jmp: the exceptional roll missed
    {0x540f90, "exceptional, Nightmare", 2, {0x73, 0x33}, {0xeb, 0x33}},
    {0x54108d, "exceptional, Hell", 2, {0x73, 0x26}, {0xeb, 0x26}},
};

}  // namespace vendor_stock

void InstallVendorStock(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, vendor_stock::Patches, report, size)) {
        std::snprintf(report, size, "on: vendors offer what 1.06b's do");
    }
}
