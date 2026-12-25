// flatreduction: "damage reduced by X" comes off after the resistance and in full, as in 1.06b.
//
// 1.06b D2Game 0x6fd1be60: each kind of damage takes its resistance first, then loses the whole reduction, and stops at 0.
// Stat 34 counts for physical damage; stat 35 for fire, lightning, cold and magic damage and for the life, mana and stamina a
// monster drains (the table at 0x6fd59850). Poison and the lengths lose nothing.
// D2R 0x4523e0 takes the reduction off before the resistance, 0x44df10 scales it by the missile's DamageRate / 1024 first, and
// drains are left out. dr_cap.cpp and monster_resist.cpp patch the resistance just above.
#include "sig_patch.h"

namespace flat_reduction {
namespace {

sig_patch::Entry g_step {"reduction after resistance", "damage", sig_patch::Kind::Code, 0, 0, "eb 12 49 63 46 20"};
sig_patch::Entry g_physical {"physical DamageRate", "damage", sig_patch::Kind::Code, 16, 0,
                             "41 8d 50 22 e8 ?? ?? ?? ?? 8b c8 c1 e1 08 85 c9 0f 84 ?? ?? ?? ??"};
sig_patch::Entry g_magic {"magic DamageRate", "damage", sig_patch::Kind::Code, 16, 0,
                          "41 8d 50 23 e8 ?? ?? ?? ?? 8b c8 c1 e1 08 85 c9 0f 84 ?? ?? ?? ??"};
sig_patch::Entry g_life {"life drain", "damage", sig_patch::Kind::Code, 0, 0, "44 89 b5 e0 01 00 00 89 8d e4 01 00 00"};
sig_patch::Entry g_mana {"mana drain", "damage", sig_patch::Kind::Code, 0, 0, "44 89 b5 20 02 00 00"};
sig_patch::Entry g_stamina {"stamina drain", "damage", sig_patch::Kind::Code, 0, 0, "44 89 b5 60 02 00 00"};
sig_patch::Entry* const Entries[] = {&g_step, &g_physical, &g_magic, &g_life, &g_mana, &g_stamina};

// The step works on edi, the damage, more than 0; ecx, the resistance; r13d, set when the hit ignores positive resistances and
// the reduction, ebp then being min(resistance, 0); rsi+0x30, the three reductions; [r14+0x20], which of them the kind takes.
// It leaves ebp, the resistance used, and edi for the absorption at 0x452614.
constexpr sig_patch::Site Sites[] = {
    {&g_step, 51,
     {0xeb, 0x12, 0x49, 0x63, 0x46, 0x20, 0x8b, 0xe9, 0x2b, 0x7c, 0x86, 0x30, 0x85, 0xff, 0x0f, 0x8e, 0xd5,
      0x00, 0x00, 0x00, 0x85, 0xed, 0x0f, 0x84, 0xcd, 0x00, 0x00, 0x00, 0xb9, 0x64, 0x00, 0x00, 0x00, 0x3b,
      0xe9, 0x8b, 0xc1, 0x0f, 0x4c, 0xc5, 0x2b, 0xc8, 0x8b, 0xe8, 0x81, 0xff, 0x00, 0x00, 0x10, 0x00, 0x7e},
     {0xeb, 0x02,                      // jmp +2 (r13d set)
      0x8b, 0xe9,                      // mov ebp,ecx
      0xb9, 0x64, 0x00, 0x00, 0x00,    // mov ecx,100
      0x3b, 0xe9, 0x0f, 0x4f, 0xe9,    // cmp ebp,ecx / cmovg ebp,ecx
      0x8b, 0xc1, 0x2b, 0xc5,          // mov eax,ecx / sub eax,ebp
      0x48, 0x0f, 0xaf, 0xc7,          // imul rax,rdi
      0x33, 0xd2, 0x48, 0xf7, 0xf1,    // xor edx,edx / div rcx
      0x45, 0x85, 0xed, 0x75, 0x0c,    // test r13d,r13d / jne to mov edi,eax
      0x49, 0x63, 0x56, 0x20,          // movsxd rdx,[r14+0x20]
      0x2b, 0x44, 0x96, 0x30,          // sub eax,[rsi+rdx*4+0x30]
      0x79, 0x02, 0x33, 0xc0,          // jns +2 / xor eax,eax
      0x8b, 0xf8,                      // mov edi,eax
      0xe9, 0xb6, 0x00, 0x00, 0x00}},  // jmp to the absorption
    // je past the scaling -> jmp
    {&g_physical, 6, {0x0f, 0x84, 0x93, 0x00, 0x00, 0x00}, {0x90, 0xe9, 0x93, 0x00, 0x00, 0x00}},
    {&g_magic, 6, {0x0f, 0x84, 0x93, 0x00, 0x00, 0x00}, {0x90, 0xe9, 0x93, 0x00, 0x00, 0x00}},
    // the reduction a drain takes: r14d (0, none) -> edi, which holds 2 (stat 35) since 0x44e187
    {&g_life, 7, {0x44, 0x89, 0xb5, 0xe0, 0x01, 0x00, 0x00}, {0x89, 0xbd, 0xe0, 0x01, 0x00, 0x00, 0x90}},
    {&g_mana, 7, {0x44, 0x89, 0xb5, 0x20, 0x02, 0x00, 0x00}, {0x89, 0xbd, 0x20, 0x02, 0x00, 0x00, 0x90}},
    {&g_stamina, 7, {0x44, 0x89, 0xb5, 0x60, 0x02, 0x00, 0x00}, {0x89, 0xbd, 0x60, 0x02, 0x00, 0x00, 0x90}},
};

}  // namespace
}  // namespace flat_reduction

void InstallFlatReduction(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace flat_reduction;
    if (sig_patch::Resolve(context->exeBase, Entries, report, size) && sig_patch::Apply(*context, Sites, report, size)) {
        std::snprintf(report, size, "on: flat damage reduction counts in full, after the resistance");
    }
}
