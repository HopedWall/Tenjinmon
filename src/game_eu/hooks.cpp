// Hooks for the European default.xbe (XDK 4134, built 14 February 2002). The same fixes and cheats as the USA
// release's (src/game/hooks.cpp, which explains each of them), at this image's addresses. Its game code was compiled
// with other settings: several small functions the USA hooks use are inlined here.
#include "xdk/hle.h"

#define NOMINMAX
#include <windows.h>

#include <atomic>
#include <cstring>
#include <string>

#include "app/app.h"

#include "common/cheats.h"
#include "common/health_cheats.h"

// CRI ADX error report (format, ...): formats the message into 0xC30560, then calls the title's error callback
X86_EXTERN_FUNC(__imp__sub_0019ACA0);
X86_FUNC(sub_0019ACA0) {
    uint32_t from = kernel::R32(ctx.esp);
    __imp__sub_0019ACA0(ctx, base);
    const char* msg = static_cast<const char*>(kernel::HostPtr(0xC30560));
    LOG_FIRST(32, "adx: error \"%.200s\" from %08X", std::string(msg, strnlen(msg, 0x100)).c_str(), from);
    static std::atomic<int> stacks{0};
    if (stacks++ < 2) kernel::LogGuestStack(ctx, 48);
}

// CRI ADX idle thread (0x193020): the loop stops at a pending suspension on every turn
X86_EXTERN_FUNC(__imp__sub_00193020);
X86_FUNC(sub_00193020) {
    constexpr uint32_t kIdleCount = 0x40D140, kIdleStop = 0x40D158;
    auto* count = static_cast<volatile uint32_t*>(kernel::HostPtr(kIdleCount));
    auto* stop = static_cast<volatile uint32_t*>(kernel::HostPtr(kIdleStop));
    while (!*stop) {
        *count = *count + 1;
        kernel::SuspendPoint();
    }
    __imp__sub_00193020(ctx, base);  // the stop flag is set: the original exits the thread
}

// Planar shadows (0x51D70) get a small depth bias through D3DDevice_SetRenderState_ZBias (0x1DECD0)
X86_EXTERN_FUNC(__imp__sub_00051D70);
X86_FUNC(sub_00051D70) {
    constexpr uint32_t kSetZBias = 0x1DECD0, kShadowZBias = 4;
    kernel::CallGuest(ctx, kSetZBias, {kShadowZBias});
    __imp__sub_00051D70(ctx, base);
    kernel::CallGuest(ctx, kSetZBias, {0});
}

// Player n's block is at 0x59D998 + n * 0x68, as the USA release's at 0x484C48: its health at +0x20
namespace {
constexpr uint32_t kPlayerHealth = 0x59D9B8, kPlayerStride = 0x68;
}  // namespace

// Once a frame: the main loop (0xA6590) calls 0x17C5C0 right after D3DDevice_Swap. The Ein cheat sets the save's
// unlock flag at 0x5A1587.
X86_EXTERN_FUNC(__imp__sub_0017C5C0);
X86_FUNC(sub_0017C5C0) {
    constexpr uint32_t kEinUnlocked = 0x5A1587;
    if (cheats::unlock_ein) *static_cast<uint8_t*>(kernel::HostPtr(kEinUnlocked)) = 1;
    cheats::Health(kPlayerHealth, kPlayerStride);
    __imp__sub_0017C5C0(ctx, base);
}

namespace {
constexpr uint32_t kP1Character = 0x59D999;  // player n's character at + n * kPlayerStride
constexpr uint8_t kGenraCharacter = 18;
uint8_t g_dice_pick = 0;  // what the dice drew before the cheat made it Genra
bool g_flow_hidden = false, g_genra_hidden = false;  // player 1 shows the dice's pick until the next boss check
}  // namespace

// Character select dice. The confirm (0xCCA20(player, ...)) gives every choice of the player that is the dice (0xFF
// at 0x589278 + player * 5 + n) a random character and costume; the draw is inlined here, so the play_genra cheat
// replaces what the function stored for the player's first dice: the character (two places), the costume, the model
// (two places) and, in mode 10, that mode's own copy. Genra is character 18, his one costume's model the first of
// his list (*(0x29D138 + character * 4)).
X86_EXTERN_FUNC(__imp__sub_000CCA20);
X86_FUNC(sub_000CCA20) {
    constexpr uint32_t kChoices = 0x589278, kChoiceCount = 0x972C90, kCharacters = 0x59D984, kCostumes = 0x972C60;
    constexpr uint32_t kModels = 0x5A3138, kModels2 = 0x5A3060, kModelLists = 0x29D138;
    constexpr uint32_t kSelectMode = 0x597473, kMode10Characters = 0x59A2C1, kMode10Models = 0x59A2C6;
    constexpr uint8_t kDice = 0xFF;
    auto byte = [](uint32_t va) -> uint8_t& { return *static_cast<uint8_t*>(kernel::HostPtr(va)); };
    uint32_t player = kernel::R32(ctx.esp + 4);
    int first = -1;
    if (cheats::play_genra && player < 2)
        for (int n = 0; n < int8_t(byte(kChoiceCount + player)) && n < 5; n++)
            if (byte(kChoices + player * 5 + n) == kDice) {
                first = n;
                break;
            }
    __imp__sub_000CCA20(ctx, base);
    if (first < 0) return;
    uint32_t at = player * 5 + first;
    uint8_t pick = byte(kChoices + at);
    if (pick == kDice || pick == kGenraCharacter) return;
    g_dice_pick = pick;
    uint8_t model = byte(kernel::R32(kModelLists + kGenraCharacter * 4));
    byte(kChoices + at) = byte(kCharacters + at) = kGenraCharacter;
    byte(kCostumes + at) = 0;
    byte(kModels + at) = byte(kModels2 + at) = model;
    if (byte(kSelectMode) == 10) {
        byte(kMode10Characters + player * 16 + first) = kGenraCharacter;
        byte(kMode10Models + player * 16 + first) = model;
    }
}

// Fight flow, once a frame per fighter (0x24450): its boss check (0x245D2) turns a match with character 18 into
// the boss fight. With player 1 as Genra (and not player 2) the call sees player 1 as the character the dice really
// drew; player 1 is Genra again from the function's first call after the check (0x29C90, 0x29BC0, 0x29D20).
X86_EXTERN_FUNC(__imp__sub_00024450);
X86_FUNC(sub_00024450) {
    auto* p1 = static_cast<uint8_t*>(kernel::HostPtr(kP1Character));
    auto* p2 = static_cast<uint8_t*>(kernel::HostPtr(kP1Character + kPlayerStride));
    bool hide = cheats::play_genra && *p1 == kGenraCharacter && *p2 != kGenraCharacter;
    if (hide) *p1 = g_dice_pick, g_flow_hidden = true;
    __imp__sub_00024450(ctx, base);
    if (hide) *p1 = kGenraCharacter, g_flow_hidden = false;
}
void RestoreGenra(bool& hidden) {
    if (!hidden) return;
    *static_cast<uint8_t*>(kernel::HostPtr(kP1Character)) = kGenraCharacter;
    hidden = false;
}
#define RESTORE_GENRA_FUNC(name, hidden)  \
    X86_EXTERN_FUNC(__imp__##name);       \
    X86_FUNC(name) {                      \
        RestoreGenra(hidden);             \
        __imp__##name(ctx, base);         \
    }
RESTORE_GENRA_FUNC(sub_00029C90, g_flow_hidden)
RESTORE_GENRA_FUNC(sub_00029BC0, g_flow_hidden)
RESTORE_GENRA_FUNC(sub_00029D20, g_flow_hidden)

// Player input (0x12980, once a frame, every player in turn): a player on a controller whose character is 18 or 23
// gets no button handling (0x12A4D). For player 1 as Genra the check sees the dice's real pick until the button
// handling (0x197B0) starts, which runs with Genra.
X86_EXTERN_FUNC(__imp__sub_00012980);
X86_FUNC(sub_00012980) {
    auto* p1 = static_cast<uint8_t*>(kernel::HostPtr(kP1Character));
    auto* p2 = static_cast<uint8_t*>(kernel::HostPtr(kP1Character + kPlayerStride));
    bool hide = cheats::play_genra && *p1 == kGenraCharacter && *p2 != kGenraCharacter;
    if (hide) *p1 = g_dice_pick, g_genra_hidden = true;
    __imp__sub_00012980(ctx, base);
    if (hide) *p1 = kGenraCharacter, g_genra_hidden = false;
}
RESTORE_GENRA_FUNC(sub_000197B0, g_genra_hidden)

// Genra's spells belong to the code of Omega's stage (stage 73, around 0xF65A0 to 0xFE7B0): its per-frame update
// (0xF65A0) reaches the 19 places that give up when the side of character 18 is on a controller; 0xFC160, 0xFE2C0 and
// 0xFE740 serve the fight code. For these calls a human Genra counts as the computer's.
namespace {
struct ComputerGenra {
    uint8_t* human[2] = {};
    uint8_t shown = 0;  // the dice's pick, while player 1 shows it to the boss checks
    ComputerGenra() {
        if (!cheats::play_genra) return;
        if (g_flow_hidden || g_genra_hidden) {
            auto* p1 = static_cast<uint8_t*>(kernel::HostPtr(kP1Character));
            shown = *p1, *p1 = kGenraCharacter;
        }
        for (int p = 0; p < 2; p++) {
            auto* blk = static_cast<uint8_t*>(kernel::HostPtr(kP1Character - 1 + p * kPlayerStride));
            if (blk[1] == kGenraCharacter && blk[0] == 1) human[p] = blk, blk[0] = 0;
        }
    }
    ~ComputerGenra() {
        for (uint8_t* h : human)
            if (h) *h = 1;
        if (g_flow_hidden || g_genra_hidden) *static_cast<uint8_t*>(kernel::HostPtr(kP1Character)) = shown;
    }
};
}  // namespace
#define GENRA_STAGE_FUNC(name)            \
    X86_EXTERN_FUNC(__imp__##name);       \
    X86_FUNC(name) {                      \
        ComputerGenra computer;           \
        __imp__##name(ctx, base);         \
    }
GENRA_STAGE_FUNC(sub_000F65A0)
GENRA_STAGE_FUNC(sub_000FC160)
GENRA_STAGE_FUNC(sub_000FE2C0)
GENRA_STAGE_FUNC(sub_000FE740)

// The current fight's stage (0x77C70: the select screen's choice, Story mode's list or a mode's fixed stage). The
// omega_stage cheat makes it Omega's (73), in a game mode (byte 0x5A3298, 0 before one is chosen) and outside the
// attract demo (0x53770, byte 0x5A7378 set while it runs). This release requests its stage loads inline, so only the
// fights whose stage comes from here change: the first fight of a mode, not the next stages of a course.
X86_EXTERN_FUNC(__imp__sub_00077C70);
X86_FUNC(sub_00077C70) {
    constexpr uint32_t kGameMode = 0x5A3298, kAttract = 0x5A7378;
    constexpr uint8_t kOmegaStage = 73;
    __imp__sub_00077C70(ctx, base);
    if (cheats::omega_stage && *static_cast<uint8_t*>(kernel::HostPtr(kGameMode)) &&
        !*static_cast<uint8_t*>(kernel::HostPtr(kAttract)))
        ctx.eax = (ctx.eax & ~0xFFu) | kOmegaStage;
}
