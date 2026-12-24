// noplayers: /players and the saved player count do nothing (owner decision, docs/adr/0003-ruleset.md).
//
// 1.06b's count, D2Game 0x6fce9920, is the living players in the game and nothing else. D2R's count 0x4251e0 raises it to
// the setting at 0x2aa6a30. Leaving this part out gives /players back, which is how a tester reaches 8 players alone.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch Patches[] = {
    // mov eax,[setting] / cmp eax,edx -> xor eax,eax / nop x4 / cmp eax,edx
    {0x42521c, "player count", 8, {0x8b, 0x05, 0x0e, 0x18, 0x68, 0x02, 0x3b, 0xc2},
     {0x31, 0xc0, 0x90, 0x90, 0x90, 0x90, 0x3b, 0xc2}},
    // the chat command, which would still announce a change: mov [rsp+8],rbx / push rdi / sub rsp,50h -> ret
    {0xe0220, "/players", 10, {0x48, 0x89, 0x5c, 0x24, 0x08, 0x57, 0x48, 0x83, 0xec, 0x50},
     {0xc3, 0x89, 0x5c, 0x24, 0x08, 0x57, 0x48, 0x83, 0xec, 0x50}},
};

}  // namespace

void InstallNoPlayersCommand(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, Patches, report, size)) {
        std::snprintf(report, size, "on: /players has no effect");
    }
}
