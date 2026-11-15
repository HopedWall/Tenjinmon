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
#include <chrono>
#include <cstdlib>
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

namespace {
constexpr uint32_t kP1Character = 0x484C49;  // player n's character at + n * kPlayerStride
constexpr uint8_t kGenraCharacter = 18;
uint8_t g_dice_pick = 0;  // what the dice drew before the cheat made it Genra
bool g_flow_hidden = false, g_genra_hidden = false;  // player 1 shows the dice's pick until the next boss check
}  // namespace

// Character select dice: a player whose choice is the dice (0xFF at 0x4705C4 + player * 5) gets a random grid slot
// at confirm (0xC6160), turned into a character by 0xC7BE0(slot) and drawn again if the slot is empty or not allowed.
// The play_genra cheat makes that draw Genra (character 18: grid slot 16, which the select screen never shows). His
// costume count is 1, so the costume draw that follows (modulo the count) is safe. A draw again right after a
// forced Genra (a team mode refusing a second Genra) gets the game's own pick, so the loop always ends.
X86_EXTERN_FUNC(__imp__sub_000C7BE0);
X86_FUNC(sub_000C7BE0) {
    constexpr uint32_t kDiceDraw = 0xC6187, kGenra = kGenraCharacter;
    static std::chrono::steady_clock::time_point last_forced{};
    bool dice = kernel::R32(ctx.esp) == kDiceDraw;
    __imp__sub_000C7BE0(ctx, base);
    if (!dice || !cheats::play_genra) return;
    // the loop draws again within the same frame; a later confirm is a new pick
    auto now = std::chrono::steady_clock::now();
    if (now - last_forced < std::chrono::milliseconds(500)) return;
    last_forced = now;
    uint8_t pick = uint8_t(ctx.eax);
    if (pick != 0xFF && pick != 0xFE && pick != kGenra) g_dice_pick = pick;
    ctx.eax = (ctx.eax & ~0xFFu) | kGenra;
}

// Fight flow, once a frame per fighter (0x2BED0): a match with character 18 on either side becomes the boss fight
// (state 0x15 at +0xAF8 of every fighter), which expects the boss as the computer's player 2 and never hands player 1
// the controls. With player 1 as Genra (and not player 2) the call sees player 1 as the character the dice really
// drew, so the match runs as a normal one; player 1 is Genra again from the function's first call. The
// genra_boss_mode cheat keeps the boss fight (its camera and flow) instead.
X86_EXTERN_FUNC(__imp__sub_0002BED0);
X86_FUNC(sub_0002BED0) {
    auto* p1 = static_cast<uint8_t*>(kernel::HostPtr(kP1Character));
    auto* p2 = static_cast<uint8_t*>(kernel::HostPtr(kP1Character + kPlayerStride));
    bool hide = cheats::play_genra && !cheats::genra_boss_mode && *p1 == kGenraCharacter && *p2 != kGenraCharacter;
    if (hide) *p1 = g_dice_pick, g_flow_hidden = true;
    __imp__sub_0002BED0(ctx, base);
    if (hide) *p1 = kGenraCharacter, g_flow_hidden = false;
}

// The boss check (0x2BFE4) comes before the fight flow's first call: from there on player 1 is Genra again, so the
// rest of the frame (his spells among it) sees him
void RestoreGenra(bool& hidden) {
    if (!hidden) return;
    *static_cast<uint8_t*>(kernel::HostPtr(kP1Character)) = kGenraCharacter;
    hidden = false;
}
X86_EXTERN_FUNC(__imp__sub_000254B0);
X86_FUNC(sub_000254B0) {
    RestoreGenra(g_flow_hidden);
    __imp__sub_000254B0(ctx, base);
}
X86_EXTERN_FUNC(__imp__sub_00025400);
X86_FUNC(sub_00025400) {
    RestoreGenra(g_flow_hidden);
    __imp__sub_00025400(ctx, base);
}
X86_EXTERN_FUNC(__imp__sub_00025550);
X86_FUNC(sub_00025550) {
    RestoreGenra(g_flow_hidden);
    __imp__sub_00025550(ctx, base);
}

// Player input (0x11FD0, once a frame, every player in turn): a player on a controller whose character is 18
// or 23 gets no button handling (0x1209B), the computer drives the bosses. For player 1 as Genra the check sees the
// dice's real pick until the button handling (0x200A0) starts, which runs with Genra, so the buttons do his moves.
X86_EXTERN_FUNC(__imp__sub_00011FD0);
X86_FUNC(sub_00011FD0) {
    auto* p1 = static_cast<uint8_t*>(kernel::HostPtr(kP1Character));
    auto* p2 = static_cast<uint8_t*>(kernel::HostPtr(kP1Character + kPlayerStride));
    bool hide = cheats::play_genra && *p1 == kGenraCharacter && *p2 != kGenraCharacter;
    if (hide) *p1 = g_dice_pick, g_genra_hidden = true;
    __imp__sub_00011FD0(ctx, base);
    if (hide) *p1 = kGenraCharacter, g_genra_hidden = false;
}
X86_EXTERN_FUNC(__imp__sub_000200A0);
X86_FUNC(sub_000200A0) {
    RestoreGenra(g_genra_hidden);  // the check is behind: the buttons do his moves, spells included
    __imp__sub_000200A0(ctx, base);
}
