#pragma once
// The unlock_costumes cheat, the same for every release of the game. A character (0 to 24) has up to
// max_costumes[character] costumes and the save unlocks unlocked[unlock_index[character]] of them (the count the
// game raises as the character clears modes). Run once a frame, it keeps every count at the character's maximum;
// the game writes the counts into its save the next time it saves.
#include <cstdint>

#include "common/cheats.h"
#include "kernel/kernel.h"

namespace cheats {
inline void UnlockCostumes(uint32_t unlock_index, uint32_t unlocked, uint32_t max_costumes) {
    if (!unlock_costumes) return;
    constexpr uint32_t kCharacters = 25;
    auto byte = [](uint32_t va) -> uint8_t& { return *static_cast<uint8_t*>(kernel::HostPtr(va)); };
    for (uint32_t character = 0; character < kCharacters; character++) {
        uint8_t& count = byte(unlocked + byte(unlock_index + character));
        // several characters with one costume share the first count: only ever raise it
        if (count < byte(max_costumes + character)) count = byte(max_costumes + character);
    }
}
}  // namespace cheats
