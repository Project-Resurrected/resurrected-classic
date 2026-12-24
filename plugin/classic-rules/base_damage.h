// The numbers of base_damage.cpp without the game: 1.06b's damage of an item with enhanced damage.
#pragma once

namespace base_damage {

// The table's one-hand damage and the point; the game multiplies it by the percentage. Also what a bow shoots with.
constexpr int OneHand(int oneHand) { return oneHand + 1; }

// The percentage's share of the one-hand damage and the plain rest of the two-hand damage; the game leaves this one alone.
constexpr int TwoHand(int oneHand, int twoHand, int percent) {
    return twoHand + 1 + OneHand(oneHand) * percent / 100;
}

}  // namespace base_damage
