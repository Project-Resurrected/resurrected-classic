// charge: Charge multiplies the speed, as in 1.06b.
//
// 1.06b D2Game 0x6fd4aea6 and D2Client 0x6fb7cfc5: RunVelocity * stat 67% * Param1%, which is 150, for players and
// monsters. D2R adds the two, RunVelocity * (stat 67, at least 50, + 150)%: the server (0x564dc0) from calc2, the
// client (0x22e1a0) from Param1. The least is now 25%, which chill alone reaches and which walking has in both games.
// 1.06b has none here, and chill with Holy Freeze would send the charge backwards.
#include "byte_patch.h"

namespace charge {

constexpr byte_patch::Patch Patches[] = {
    // mov edi,50 -> 25
    {0x22e47b, "client least", 5, {0xbf, 0x32, 0x00, 0x00, 0x00}, {0xbf, 0x19, 0x00, 0x00, 0x00}},
    // test rax,rax / je / mov eax,[rax+Param1] / add edi,eax -> lea esi,[rsi+rsi*2] / sar esi,1 / nop: the velocity times 150%
    {0x22e495, "client speed", 13, {0x48, 0x85, 0xc0, 0x74, 0x06, 0x8b, 0x80, 0xb8, 0x01, 0x00, 0x00, 0x03, 0xf8},
     {0x8d, 0x34, 0x76, 0xd1, 0xfe, 0x0f, 0x1f, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00}},
    // mov r8d,50 / cmp ebx,r8d / cmovg r8d,ebx / add r8d,eax -> push 25 / pop r8 / cmp / cmovg / lea esi,[rsi+rsi*2] / sar esi,1
    {0x5650e3, "server speed", 16, {0x41, 0xb8, 0x32, 0x00, 0x00, 0x00, 0x41, 0x3b, 0xd8, 0x44, 0x0f, 0x4f, 0xc3, 0x44, 0x03, 0xc0},
     {0x6a, 0x19, 0x41, 0x58, 0x41, 0x3b, 0xd8, 0x44, 0x0f, 0x4f, 0xc3, 0x8d, 0x34, 0x76, 0xd1, 0xfe}},
};

}  // namespace charge

void InstallCharge(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, charge::Patches, report, size)) {
        std::snprintf(report, size, "on: Charge moves at 150%% of the run speed");
    }
}
