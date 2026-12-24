// portals: anybody may use a town portal unless they are hostile, and nobody enters the cow level without Terror's End.
//
// 1.06b D2Game 0x6fce5fb0 (use a portal) refuses two things: another player's portal while the user is hostile to somebody
// (0x6fce9b30), and a portal to level 39 while the user's quest 0x1a is open, whoever made it.
// D2R 0x58f680 keeps the first. It adds that the owner must be in the user's party, and asks for the destination's levels.txt
// QuestFlag only at another player's object 59, so not at the cube's cow portal (object 60).
// patches/160-town-portals.json clears QuestFlag on every level but the cow level: without it this part would lock areas.
#include "byte_patch.h"

namespace portals {

constexpr byte_patch::Patch Patches[] = {
    // cmp eax,-1 / je 0x58f7c0 -> jmp: past the party test
    {0x58f748, "party", 5, {0x83, 0xf8, 0xff, 0x74, 0x73}, {0x83, 0xf8, 0xff, 0xeb, 0x73}},
    // cmp dword [rax+20h],59 / jne 0x58f939 -> jmp 0x58f8b9: the quest test for every portal
    {0x58f85a, "quest", 10, {0x83, 0x78, 0x20, 0x3b, 0x0f, 0x85, 0xd5, 0x00, 0x00, 0x00},
     {0xeb, 0x5d, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90}},
};

}  // namespace portals

void InstallPortals(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, portals::Patches, report, size)) {
        std::snprintf(report, size, "on: town portals need no party, the cow level needs Terror's End");
    }
}
