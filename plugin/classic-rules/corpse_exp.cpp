// corpseexp: experience lost at death is gone; the corpse holds none of it.
//
// 1.06b D2Game 0x6fce9960 lowers the experience at death and keeps no record of the loss, and nothing that handles the
// corpse writes the experience stat. D2R's corpse maker 0x42c110 puts 75% of the loss on the corpse, which returns it when
// picked up. Hook site from Resurrected 09, whose 1.09d value is 50.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch Patches[] = {
    // imul r9,rcx,75 -> 0 / mov rcx,[rsp+58h]
    {0x42c71d, "corpse experience", 9, {0x4c, 0x6b, 0xc9, 0x4b, 0x48, 0x8b, 0x4c, 0x24, 0x58},
     {0x4c, 0x6b, 0xc9, 0x00, 0x48, 0x8b, 0x4c, 0x24, 0x58}},
};

}  // namespace

void InstallCorpseExp(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, Patches, report, size)) {
        std::snprintf(report, size, "on: a corpse returns no experience");
    }
}
