// auramana: an aura pays only for a pulse that did something, as in 1.06b.
//
// 1.06b D2Game 0x6fd4bb80 leaves periodic skills out of the general charge (0x6fd44180). Prayer takes its cost itself, once for a
// pulse that healed somebody (0x6fd48f70, 0x6fd490bd); at full life it takes nothing. D2R's aura functions still do the same
// (0x563d90 for Prayer), but 0x43acb0, which runs every pulse, charges the general cost (0x436830) on top: Prayer paid at full
// life and twice while it healed. Auras now go past that charge.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch Patches[] = {
    // Charged when the skill has no start function or has UseManaOnDo; rsi is the skill's record. The two flag tests now use
    // their mask 0x20 directly, which makes room for the first two instructions.
    {0x43b101, "general charge of a pulse", 35,
     {0x48, 0x0f, 0xbf, 0x46, 0x4c,                          // movsx rax,word [rsi+4Ch] (srvstfunc)
      0x48, 0x8d, 0x0d, 0xf3, 0x4e, 0xbc, 0xff,              // lea rcx,[image]
      0x48, 0x83, 0xbc, 0xc1, 0x10, 0xe7, 0x38, 0x02, 0x00,  // cmp qword [rcx+rax*8+238E710h],0
      0x74, 0x0c,                                            // je charge
      0x0f, 0xb6, 0x46, 0x28,                                // movzx eax,byte [rsi+28h]
      0x84, 0x05, 0xc2, 0xe5, 0x95, 0x01,                    // test [1D996E4h],al (UseManaOnDo)
      0x74, 0x16},                                           // je after the charge
     {0xf6, 0x46, 0x24, 0x20,                                // test byte [rsi+24h],20h (Aura)
      0x75, 0x33,                                            // jne after the charge
      0x48, 0x0f, 0xbf, 0x46, 0x4c,                          // movsx rax,word [rsi+4Ch]
      0x48, 0x8d, 0x0d, 0xed, 0x4e, 0xbc, 0xff,              // lea rcx,[image]
      0x48, 0x83, 0xbc, 0xc1, 0x10, 0xe7, 0x38, 0x02, 0x00,  // cmp qword [rcx+rax*8+238E710h],0
      0x74, 0x06,                                            // je charge
      0xf6, 0x46, 0x28, 0x20,                                // test byte [rsi+28h],20h
      0x74, 0x16}},                                          // je after the charge
};

}  // namespace

void InstallAuraMana(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, Patches, report, size)) {
        std::snprintf(report, size, "on: Prayer costs mana once for a pulse that heals, nothing at full life");
    }
}
