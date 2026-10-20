// Hooks for default.xbe. A strong definition replaces the recompiled function at that address, for example:
//
// #include "xdk/hle.h"
//
// X86_EXTERN_FUNC(__imp__sub_00012345);
// X86_FUNC(sub_00012345) {
//     __imp__sub_00012345(ctx, base);  // the original
// }
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <atomic>
#include <cstring>
#include <string>

#include "app/app.h"

#include "common/cheats.h"
#include "xdk/hle.h"

// CRI ADX error report (format, ...): formats the message into 0xC03220, then calls the title's error callback
X86_EXTERN_FUNC(__imp__sub_00170330);
X86_FUNC(sub_00170330) {
    uint32_t from = kernel::R32(ctx.esp);
    __imp__sub_00170330(ctx, base);
    const char* msg = static_cast<const char*>(kernel::HostPtr(0xC03220));
    LOG_FIRST(32, "adx: error \"%.200s\" from %08X", std::string(msg, strnlen(msg, 0x100)).c_str(), from);
    static std::atomic<int> stacks{0};
    if (stacks++ < 2) kernel::LogGuestStack(ctx, 48);
}

// CRI ADX idle thread (0x16A530): spins on a counter until its stop flag is set. It is created suspended at priority
// 2, ADXM_Lock resumes it and ADXM_Unlock suspends it again: on the console's one core the spinning thread keeps
// every lower priority thread off the processor while the lock is held. The runtime suspends a thread only at its
// next kernel call, which this loop never makes, so once resumed it kept spinning and starved the game (very slow
// play, slow boots). The loop now stops at a pending suspension on every turn.
X86_EXTERN_FUNC(__imp__sub_0016A530);
X86_FUNC(sub_0016A530) {
    constexpr uint32_t kIdleCount = 0xB24D40, kIdleStop = 0xB24D58;
    auto* count = static_cast<volatile uint32_t*>(kernel::HostPtr(kIdleCount));
    auto* stop = static_cast<volatile uint32_t*>(kernel::HostPtr(kIdleStop));
    while (!*stop) {
        *count = *count + 1;
        kernel::SuspendPoint();
    }
    __imp__sub_0016A530(ctx, base);  // the stop flag is set: the original exits the thread
}

// Planar shadows (0x4ED10: the shadow mesh twice, stencil marked then drawn darkened) lie on the receiver's plane and
// pass the LEQUAL depth test only where rounding favours them on the host GPU: black speckles instead of shadows. They
// get a small depth bias through the title's own D3DDevice_SetRenderState_ZBias (0x1B2730), taken off afterwards.
X86_EXTERN_FUNC(__imp__sub_0004ED10);
X86_FUNC(sub_0004ED10) {
    constexpr uint32_t kSetZBias = 0x1B2730, kShadowZBias = 4;
    kernel::CallGuest(ctx, kSetZBias, {kShadowZBias});
    __imp__sub_0004ED10(ctx, base);
    kernel::CallGuest(ctx, kSetZBias, {0});
}

// Player n's health (int16, 300 when full) is at 0x484C68 + n * 0x68. The health cheats run once a frame:
//   one_hit_ko      player 2 is down to 1 point, so the next hit wins the round (F5 toggles it while playing)
//   full_health     player 1 keeps the health the round started with
namespace {
constexpr uint32_t kPlayerHealth = 0x484C68, kPlayerStride = 0x68;
int16_t& Health(int player) { return *static_cast<int16_t*>(kernel::HostPtr(kPlayerHealth + player * kPlayerStride)); }

void HealthCheats() {
    static bool ko = cheats::one_hit_ko, f5_down = false;
    bool f5 = (GetAsyncKeyState(VK_F5) & 0x8000) && GetForegroundWindow() == static_cast<HWND>(app::Window());
    if (f5 && !f5_down && cheats::one_hit_ko) {
        ko = !ko;
        LOGI("cheats: one hit KO %s", ko ? "on" : "off");
    }
    f5_down = f5;
    if (ko && Health(1) > 1) Health(1) = 1;
    if (cheats::full_health) {
        // the highest health seen since the last round start (when health goes back up to full)
        static int16_t full = 0, last = 0;
        int16_t hp = Health(0);
        if (hp > last || hp > full) full = hp;
        if (hp > 0 && hp < full) Health(0) = full;
        last = Health(0);
    }
}
}  // namespace

// End of a frame (Present, 0x153EF0). The Ein cheat sets the save's unlock flag at 0x488837 every frame, so it holds
// after the save is loaded; the game writes it into DOA3SAVE.DAT the next time it saves. The flag is the one
// 0x84EF1 sets when Hayate's ranking name is EIN.
X86_EXTERN_FUNC(__imp__sub_00153EF0);
X86_FUNC(sub_00153EF0) {
    constexpr uint32_t kEinUnlocked = 0x488837;
    if (cheats::unlock_ein) *static_cast<uint8_t*>(kernel::HostPtr(kEinUnlocked)) = 1;
    HealthCheats();
    __imp__sub_00153EF0(ctx, base);
}
