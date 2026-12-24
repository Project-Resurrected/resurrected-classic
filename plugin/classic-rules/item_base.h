// The weapons and armor 1.06b marks spawnable. D2R also marks the exceptional versions and three armors.
#pragma once

#include <cstdint>

namespace item_quality {

constexpr uint32_t Code(const char (&code)[4]) noexcept {
    return static_cast<uint32_t>(code[0] | code[1] << 8 | code[2] << 16 | ' ' << 24);
}

constexpr bool Offered(uint32_t code, uint32_t normal, bool spawnable, bool quest, int version) noexcept {
    return spawnable && !quest && version == 0 && code == normal && code != Code("bhm") && code != Code("bsh") && code != Code("spk");
}

}  // namespace item_quality
