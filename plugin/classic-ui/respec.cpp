// respec: Akara does not offer to reset stat and skill points. 1.06b has no such reset.
//
// D2R 0x1148ef fills an NPC's menu and leaves the entry with string 11168 (respec) out once its quest flag is used up. The
// jump past the entry becomes unconditional, so no NPC shows it. The reset has no other way in: the Token of Absolution is
// a version 100 item, which a Classic game does not have.
#include "byte_patch.h"

namespace respec {

constexpr byte_patch::Patch Patches[] = {
    // test eax,eax / jne 0x114d52 -> nop / jmp
    {0x114c33, "respec entry", 8, {0x85, 0xc0, 0x0f, 0x85, 0x17, 0x01, 0x00, 0x00},
     {0x85, 0xc0, 0x90, 0xe9, 0x17, 0x01, 0x00, 0x00}},
};

}  // namespace respec

void InstallRespec(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, respec::Patches, report, size)) {
        std::snprintf(report, size, "on: no stat and skill reset at Akara");
    }
}
