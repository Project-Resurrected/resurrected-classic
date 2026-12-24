// The rule of base_damage.cpp without the game: enhanced damage gives the weapon's own damage 1.06b's extra point.
#pragma once

namespace base_damage {

// Only the table's own number is raised, so a second run changes nothing. 0: the weapon has no such damage.
constexpr int WithPoint(int now, int table, int percent) {
    return percent != 0 && table > 0 && now == table ? now + 1 : now;
}

}  // namespace base_damage
