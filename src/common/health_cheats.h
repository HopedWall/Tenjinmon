#pragma once
// The health cheats, the same for every release of the game: a player's health is an int16 (300 when full) in the
// player's block. Run once a frame:
//   one_hit_ko      player 2 is down to 1 point, so the next hit wins the round (F5 toggles it while playing)
//   full_health     player 1 keeps the health the round started with
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstdint>

#include "app/app.h"
#include "common/cheats.h"
#include "core/log.h"
#include "kernel/kernel.h"

namespace cheats {
// player_health: player 1's health, stride: the size of a player's block
inline void Health(uint32_t player_health, uint32_t stride) {
    auto health = [&](int player) -> int16_t& {
        return *static_cast<int16_t*>(kernel::HostPtr(player_health + player * stride));
    };
    static bool ko = one_hit_ko, f5_down = false;
    bool f5 = (GetAsyncKeyState(VK_F5) & 0x8000) && GetForegroundWindow() == static_cast<HWND>(app::Window());
    if (f5 && !f5_down && one_hit_ko) {
        ko = !ko;
        LOGI("cheats: one hit KO %s", ko ? "on" : "off");
    }
    f5_down = f5;
    if (ko && health(1) > 1) health(1) = 1;
    if (full_health) {
        // the highest health seen since the last round start (when health goes back up to full)
        static int16_t full = 0, last = 0;
        int16_t hp = health(0);
        if (hp > last || hp > full) full = hp;
        if (hp > 0 && hp < full) health(0) = full;
        last = health(0);
    }
}
}  // namespace cheats
