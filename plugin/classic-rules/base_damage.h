// The rule of base_damage.cpp without the game: which weapon damage gets 1.06b's extra point.
#pragma once

namespace base_damage {

// `plain`: the item also has a mod that adds to this damage without a percentage. That counts on unique items only.
constexpr bool HasPoint(int percent, bool unique, bool plain) { return percent != 0 || (unique && plain); }

// Only the table's own number is raised, so a second run changes nothing. 0: the weapon has no such damage.
constexpr int WithPoint(int now, int table) { return table > 0 && now == table ? now + 1 : now; }

}  // namespace base_damage
