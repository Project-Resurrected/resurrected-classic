// classicmode: every new character is a Classic one (save version 1), so only the five original classes can be made.
//
// The create screen numbers the game versions 1 Classic, 2 Lord of Destruction, 3 Reign of the Warlock and starts on the
// newest one the account owns. Create (0x154d5f0) takes the version from the panel (+0x19c) and refuses a class that
// version does not have (0x154f780), so a panel that only ever holds 1 also refuses the Assassin, Druid and Warlock.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch Patches[] = {
    // the version chosen in the drop-down: mov al,1 / ret
    {0x154ec90, "chosen version", 9, {0x40, 0x53, 0x57, 0x41, 0x56, 0x48, 0x83, 0xec, 0x60},
     {0xb0, 0x01, 0xc3, 0x41, 0x56, 0x48, 0x83, 0xec, 0x60}},
    // the drop-down's list: jump past the Lord of Destruction and the Warlock entry
    {0x155694f, "list: expansion", 4, {0x84, 0xc0, 0x75, 0x11}, {0x84, 0xc0, 0xeb, 0x11}},
    {0x1556969, "list: Warlock", 4, {0x84, 0xc0, 0x74, 0x11}, {0x84, 0xc0, 0xeb, 0x11}},
    // the version the screen starts on: setne al / add al,2 becomes mov al,1 / nop x3
    {0x154f586, "start version", 5, {0x0f, 0x95, 0xc0, 0x04, 0x02}, {0xb0, 0x01, 0x90, 0x90, 0x90}},
    {0x154fa8e, "reset version", 5, {0x0f, 0x95, 0xc0, 0x04, 0x02}, {0xb0, 0x01, 0x90, 0x90, 0x90}},
    // the panel's version before anything is chosen: mov byte [rbx+0x19c],3 -> 1
    {0x154bc97, "panel version", 7, {0xc6, 0x83, 0x9c, 0x01, 0x00, 0x00, 0x03}, {0xc6, 0x83, 0x9c, 0x01, 0x00, 0x00, 0x01}},
    // picking a class only the expansion has must not raise the version: jne -> jmp, and mov edx,3 -> 1
    {0x1554c2d, "expansion class", 4, {0x3c, 0x01, 0x75, 0x09}, {0x3c, 0x01, 0xeb, 0x09}},
    {0x1554c51, "Warlock class", 5, {0xba, 0x03, 0x00, 0x00, 0x00}, {0xba, 0x01, 0x00, 0x00, 0x00}},
    // the legacy screen's Expansion check box, read twice: setne al / inc al becomes mov al,1 / nop x3
    {0x154ec83, "legacy create", 5, {0x0f, 0x95, 0xc0, 0xfe, 0xc0}, {0xb0, 0x01, 0x90, 0x90, 0x90}},
    {0x1555f35, "legacy check box", 5, {0x0f, 0x95, 0xc0, 0xfe, 0xc0}, {0xb0, 0x01, 0x90, 0x90, 0x90}},
};

}  // namespace

void InstallClassicMode(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, Patches, report, size)) {
        std::snprintf(report, size, "on: new characters are Classic only");
    }
}
