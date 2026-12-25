// modifierchain: the timer of one modifier sets off the delayed effect of every modifier the unique has, as in 1.06b.
//
// 1.06b D2Game 0x6fcb4200 stores a timer (event 7) without the modifier that asked for it, and its callback 0x6fcdd390 runs the
// third function of all nine modifiers (0x6fcdd280, table 0x6fd5f478):
//   fire and cold, at death: each modifier asks for a timer 4 frames later, and each timer runs both: 2 explosions and 2 cold novas
//   fire and lightning, at each hit recovery: lightning's timer, 2 frames later, also runs the explosion; at death fire's timer runs both
// D2R 0x49d240 gets the modifier's id with the timer and runs only that one. With an id 1.06b has (1 to 31) it now takes the
// loop it has for the other events, which runs all nine. Later modifiers (32 to 44) keep their own timers; no monster of the
// classic game has one, so the loop does not meet them.
// It cannot run away: of these functions only killself (21) asks for a new timer, one for one, while its monster is frozen.
#include "sig_patch.h"

namespace modifier_chain {
namespace {

// 0x49d2ac, in the branch of event 2 (the timer): eax is the id less 1, rdi the event in the loop, rsi the nine modifiers
sig_patch::Entry g_site {"modifier timer", "classic-rules", sig_patch::Kind::Code, 10, 0, "8b bc 24 80 00 00 00 8d 47 ff 83 f8 2b 76 23"};
constexpr sig_patch::Site Sites[] = {
    // cmp eax,43 / jbe 0x49d2d4 / a check for debugging -> cmp eax,30 / ja 0x49d2d4 / mov edi,2 / jmp 0x49d3a4 (the loop)
    {&g_site, 15,
     {0x83, 0xf8, 0x2b, 0x76, 0x23, 0x48, 0x8d, 0x84, 0x24, 0x80, 0x00, 0x00, 0x00, 0x48, 0x8d},
     {0x83, 0xf8, 0x1e, 0x77, 0x23, 0xbf, 0x02, 0x00, 0x00, 0x00, 0xe9, 0xe9, 0x00, 0x00, 0x00}},
};

}  // namespace
}  // namespace modifier_chain

void InstallModifierChain(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace modifier_chain;
    sig_patch::Entry* const entries[] = {&g_site};
    if (sig_patch::Resolve(context->exeBase, entries, report, size) && sig_patch::Apply(*context, Sites, report, size)) {
        std::snprintf(report, size, "on: the delayed effects of a unique's modifiers set each other off");
    }
}
