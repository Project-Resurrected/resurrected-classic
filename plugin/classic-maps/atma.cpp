// atma: Atma does not heal.
//
// 1.06b D2Game 0x6fd23f10 heals at NPC classes 0x94, 0xb2, 0xff and 0x195; Atma is 0xb0. D2R 0x53fc50 heals where byte 6 of
// the NPC's built-in record is set, and it is set for Atma. Site from Resurrected 09.
#include "byte_patch.h"

namespace atma {

constexpr byte_patch::Patch Patches[] = {
    {0x237eb40, "Atma's record", 7, {0xb0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01}, {0xb0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
};

}  // namespace atma

void InstallAtma(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, atma::Patches, report, size)) {
        std::snprintf(report, size, "on: Atma does not heal");
    }
}
