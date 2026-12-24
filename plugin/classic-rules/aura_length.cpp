// auralength: an aura's effect lasts 200 frames (8 seconds) from the last pulse, as in 1.06b.
//
// 1.06b D2Game: every aura function gives 200 to 0x6fd444b0, for party members (Might 0x6fd49530) and for enemies (Conviction
// 0x6fd49aa0, Holy Freeze 0x6fd4a320) alike. Changing the aura takes it off the Paladin at once (0x6fd45a20) and leaves the
// others their time; D2R does the same (0x438a70).
// D2R's aura functions pass the frames until just after the next pulse (0x434cc0). They all hand their effect to 0x5616f0,
// which nothing else uses, so the time is set there. The part conviction hooks the function's first 23 bytes, before this.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch Patches[] = {
    // r12 is the aura's record: skill +4, level +8, duration +10h, which is read again at 0x5617fd. rbp-19h is the effect for
    // 0x433d20. Copying skill and level in one go makes the room.
    {0x561724, "duration of an aura's effect", 35,
     {0x41, 0x8b, 0x44, 0x24, 0x04,                    // mov eax,[r12+4]
      0x89, 0x45, 0xf7,                                // mov [rbp-9],eax
      0x41, 0x8b, 0x44, 0x24, 0x08,                    // mov eax,[r12+8]
      0x89, 0x45, 0xfb,                                // mov [rbp-5],eax
      0x41, 0x8b, 0x44, 0x24, 0x10,                    // mov eax,[r12+10h]
      0x89, 0x45, 0xff,                                // mov [rbp-1],eax
      0xc7, 0x45, 0x03, 0xff, 0xff, 0xff, 0xff,        // mov dword [rbp+3],-1
      0x44, 0x89, 0x7d, 0x07},                         // mov [rbp+7],r15d
     {0x49, 0x8b, 0x44, 0x24, 0x04,                    // mov rax,[r12+4]
      0x48, 0x89, 0x45, 0xf7,                          // mov [rbp-9],rax
      0xb8, 0xc8, 0x00, 0x00, 0x00,                    // mov eax,200
      0x41, 0x89, 0x44, 0x24, 0x10,                    // mov [r12+10h],eax
      0x89, 0x45, 0xff,                                // mov [rbp-1],eax
      0xc7, 0x45, 0x03, 0xff, 0xff, 0xff, 0xff,        // mov dword [rbp+3],-1
      0x44, 0x89, 0x7d, 0x07,                          // mov [rbp+7],r15d
      0x66, 0x90}},                                    // nop
};

}  // namespace

void InstallAuraLength(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, Patches, report, size)) {
        std::snprintf(report, size, "on: an aura's effect lasts 8 seconds from its last pulse");
    }
}
