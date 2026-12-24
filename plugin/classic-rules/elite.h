// The monsters 1.06b's crushing blow and open wounds do nothing to: a set "champion" or "unique" flag in the spawn record
// (+0xc and +0x10, read by D2Game 0x6fcdb850 and 0x6fcdb870). Champions, uniques and super uniques have it, minions do not,
// and the monster setup 0x6fcd9d60 sets it on the classes below (its switch at 0x6fcda39f; the maggot queens share a base).
// The Summoner is a boss in monstats but not in that switch.
#pragma once
#include "d2r.h"

#include <cstdint>

namespace elite {

constexpr uint16_t TypeFlags = 0x2 | 0x4 | 0x8;  // D2R: super unique, champion, unique

constexpr auto BossClass(int32_t classId) noexcept -> bool {
    switch (classId) {
        case 156:                                               // Andariel
        case 211:                                               // Duriel
        case 242:                                               // Mephisto
        case 243:                                               // Diablo
        case 256:                                               // Izual
        case 267:                                               // Blood Raven
        case 284: case 285: case 286: case 287: case 288:       // maggot queens
        case 366:                                               // Compelling Orb
        case 402:                                               // The Smith
            return true;
        default:
            return false;
    }
}

inline auto Is(d2r::Unit* monster) noexcept -> bool {
    // D2R 0x38e870 (monster, mask) -> bool in AL: one of the mask's type flags is set
    using HasTypeFn = bool (*)(d2r::Unit*, uint16_t) noexcept;
    return BossClass(d2r::At<int32_t>(monster, d2r::rva::UnitClassId)) || d2r::Engine<HasTypeFn>(0x38e870)(monster, TypeFlags);
}

}  // namespace elite
