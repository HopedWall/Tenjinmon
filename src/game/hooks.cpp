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

#include <algorithm>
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
void OmegaStageNotes();
X86_EXTERN_FUNC(__imp__sub_00153EF0);
X86_FUNC(sub_00153EF0) {
    constexpr uint32_t kEinUnlocked = 0x488837;
    if (cheats::unlock_ein) *static_cast<uint8_t*>(kernel::HostPtr(kEinUnlocked)) = 1;
    HealthCheats();
    OmegaStageNotes();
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
// drew, so the match runs as a normal one; player 1 is Genra again from the function's first call.
X86_EXTERN_FUNC(__imp__sub_0002BED0);
X86_FUNC(sub_0002BED0) {
    auto* p1 = static_cast<uint8_t*>(kernel::HostPtr(kP1Character));
    auto* p2 = static_cast<uint8_t*>(kernel::HostPtr(kP1Character + kPlayerStride));
    bool hide = cheats::play_genra && *p1 == kGenraCharacter && *p2 != kGenraCharacter;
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

// Genra's spells belong to the code of Omega's stage (stage 73, 0xE9960 to 0xF0800): its per-frame update (0xF0750)
// starts them from his moves, 0xEA2C0 tests their hits, 0xEB280 and 0xEB6C0 serve the fight code and 0xEE200 sets the
// stage up. Each of its functions looks for the side of character 18 and gives up when that side is on a controller
// (byte +0 of the player block, 19 places), so a player's Genra only plays the animations. For these calls a human
// Genra counts as the computer's.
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
GENRA_STAGE_FUNC(sub_000F0750)
GENRA_STAGE_FUNC(sub_000EA2C0)
GENRA_STAGE_FUNC(sub_000EB280)
GENRA_STAGE_FUNC(sub_000EB6C0)
GENRA_STAGE_FUNC(sub_000EE200)

// Stages. The loader keeps two stage slots (the current one is byte 0x48E611, a mode loads the next fight's stage
// into the other while the current fight runs) and the game notes each slot's stage at 0x484D74 + slot. Every load
// goes through 0x80BD0(0, kind, slot, id, 0, 0) with kind 2 for a stage, or through 0x7F150, 0x7F410 and 0x7E3D0;
// 0x7EF60, 0x7EDE0 and 0x7EC00 tell where a stage is and whether it is loaded; 0x72E60 gives the current fight's
// stage (the select screen's choice, Story mode's list or a mode's fixed stage). The omega_stage cheat turns every
// stage into Omega's (73, which the select screen never offers), where Genra's spells work: in the loads, in the
// lookups and, once a frame, in the slots' notes.
namespace {
constexpr uint8_t kOmegaStage = 73, kFirstStage = 52, kLastStage = 77;
constexpr uint32_t kSlotStage = 0x484D74, kLoaderSlots = 0x4A108E;
// Only in a game mode (byte 0x48A528, 0 before one is chosen): the opening's scripted scenes keep their stages, and
// so does the attract demo (0x50380, byte 0x48E620 set while it runs), which sets its stage up in a reduced way (as
// stage 50) that the code of Omega's stage does not survive.
bool OmegaStage() {
    constexpr uint32_t kGameMode = 0x48A528, kAttract = 0x48E620;
    return cheats::omega_stage && *static_cast<uint8_t*>(kernel::HostPtr(kGameMode)) &&
           !*static_cast<uint8_t*>(kernel::HostPtr(kAttract));
}
}  // namespace
X86_EXTERN_FUNC(__imp__sub_00080BD0);
X86_FUNC(sub_00080BD0) {
    constexpr uint32_t kStageLoad = 2;
    if (OmegaStage() && uint8_t(kernel::R32(ctx.esp + 8)) == kStageLoad)
        *static_cast<uint8_t*>(kernel::HostPtr(ctx.esp + 16)) = kOmegaStage;
    __imp__sub_00080BD0(ctx, base);
}
// the stage argument of a guest function, at esp + offset on entry; a negative one means no stage and stays
void OmegaStageArgument(X86Context& ctx, uint32_t offset) {
    auto* stage = static_cast<int8_t*>(kernel::HostPtr(ctx.esp + offset));
    if (OmegaStage() && *stage >= 0) *stage = int8_t(kOmegaStage);
}
#define OMEGA_STAGE_FUNC(name, offset) \
    X86_EXTERN_FUNC(__imp__##name);    \
    X86_FUNC(name) {                   \
        OmegaStageArgument(ctx, offset); \
        __imp__##name(ctx, base);      \
    }
OMEGA_STAGE_FUNC(sub_0007EF60, 4)  // (stage): the slot that holds it or is loading it
OMEGA_STAGE_FUNC(sub_0007EDE0, 4)  // (stage): the slot that holds it
OMEGA_STAGE_FUNC(sub_0007EC00, 8)  // (slot, stage): the slot holds it, loaded
OMEGA_STAGE_FUNC(sub_0007F410, 4)  // (stage): notes it for the slot that holds it, or asks for the load
OMEGA_STAGE_FUNC(sub_0007F150, 8)  // (slot, stage): notes it and asks for the load
OMEGA_STAGE_FUNC(sub_0007E3D0, 8)  // (slot, stage): asks for the load
X86_EXTERN_FUNC(__imp__sub_00072E60);
X86_FUNC(sub_00072E60) {
    __imp__sub_00072E60(ctx, base);
    if (OmegaStage()) ctx.eax = (ctx.eax & ~0xFFu) | kOmegaStage;
}
void OmegaStageNotes() {
    if (!OmegaStage()) return;
    for (int slot = 0; slot < 2; slot++) {
        // the loader's record of the slot: a load is pending, its stage, the stage it holds
        auto* loader = static_cast<uint8_t*>(kernel::HostPtr(kLoaderSlots + slot * 3));
        if ((loader[0] ? loader[1] : loader[2]) != kOmegaStage) continue;  // not one of the loads above
        auto* stage = static_cast<uint8_t*>(kernel::HostPtr(kSlotStage + slot));
        if (*stage >= kFirstStage && *stage <= kLastStage) *stage = kOmegaStage;
    }
}

// Costumes and styles. A character (0 to 24) has up to 0x36806C[character] costumes, of which the save unlocks
// 0x487806[0x309CB8[character]], and each costume has one to four styles (hair and the like, chosen with X and Y on
// the select screen): their numbers are the bytes at *(0x3680F0 + character * 4), and the models of every costume and
// style follow each other in the list at *(0x368088 + character * 4). Costumes past these are extra ones (0x7FB70).
// The select screen goes through five functions only; what a fight keeps is the model. The style_costumes cheat makes
// every style a costume of its own for them: costume n is then the n-th model of the list.
namespace {
struct Styles {
    int costumes = 0;  // unlocked costumes
    int models = 0;    // their styles, all together
    uint8_t count[4] = {};
    explicit Styles(uint8_t character) {
        constexpr uint32_t kUnlockIndex = 0x309CB8, kUnlocked = 0x487806, kCostumes = 0x36806C, kStyleCounts = 0x3680F0;
        constexpr uint8_t kLastCharacter = 24;
        if (character > kLastCharacter) return;
        auto byte = [](uint32_t va) { return *static_cast<uint8_t*>(kernel::HostPtr(va)); };
        costumes = std::min({int(byte(kUnlocked + byte(kUnlockIndex + character))), int(byte(kCostumes + character)), 4});
        uint32_t list = kernel::R32(kStyleCounts + character * 4);
        for (int c = 0; c < costumes; c++) models += count[c] = byte(list + c);
    }
};
uint8_t& ByteArgument(X86Context& ctx, int index) {  // on entry
    return *static_cast<uint8_t*>(kernel::HostPtr(ctx.esp + 4 + 4 * index));
}
void ReturnByte(X86Context& ctx, int value) { ctx.eax = (ctx.eax & ~0xFFu) | uint8_t(value); }
}  // namespace

// (character): the costumes the dice draws from
X86_EXTERN_FUNC(__imp__sub_000C7CE0);
X86_FUNC(sub_000C7CE0) {
    Styles styles(ByteArgument(ctx, 0));
    __imp__sub_000C7CE0(ctx, base);
    if (cheats::style_costumes && styles.models) ReturnByte(ctx, styles.models);
}
// (character): the costumes the select screen offers, extra ones included
X86_EXTERN_FUNC(__imp__sub_000C8140);
X86_FUNC(sub_000C8140) {
    Styles styles(ByteArgument(ctx, 0));
    __imp__sub_000C8140(ctx, base);
    if (cheats::style_costumes && styles.models) ReturnByte(ctx, uint8_t(ctx.eax) - styles.costumes + styles.models);
}
// (character, costume): the styles of a costume
X86_EXTERN_FUNC(__imp__sub_000C7CB0);
X86_FUNC(sub_000C7CB0) {
    Styles styles(ByteArgument(ctx, 0));
    __imp__sub_000C7CB0(ctx, base);
    if (cheats::style_costumes && styles.models) ReturnByte(ctx, 1);
}
// (character, costume, style): the model
X86_EXTERN_FUNC(__imp__sub_000C81B0);
X86_FUNC(sub_000C81B0) {
    if (Styles styles(ByteArgument(ctx, 0)); cheats::style_costumes && styles.models) {
        uint8_t &costume = ByteArgument(ctx, 1), &style = ByteArgument(ctx, 2);
        int n = costume;
        if (n >= styles.models) {
            costume = uint8_t(n - styles.models + styles.costumes);  // an extra costume
        } else {
            int c = 0;
            while (n >= styles.count[c]) n -= styles.count[c++];
            costume = uint8_t(c), style = uint8_t(n);
        }
    }
    __imp__sub_000C81B0(ctx, base);
}
// (character, model, style out): the costume of a model
X86_EXTERN_FUNC(__imp__sub_000C8290);
X86_FUNC(sub_000C8290) {
    Styles styles(ByteArgument(ctx, 0));
    uint32_t style_out = kernel::R32(ctx.esp + 12);
    __imp__sub_000C8290(ctx, base);
    if (!cheats::style_costumes || !styles.models) return;
    auto* style = static_cast<uint8_t*>(kernel::HostPtr(style_out));
    int costume = uint8_t(ctx.eax);
    if (costume >= styles.costumes) {
        ReturnByte(ctx, costume - styles.costumes + styles.models);
        return;
    }
    int n = *style;
    for (int c = 0; c < costume; c++) n += styles.count[c];
    ReturnByte(ctx, n);
    *style = 0;
}
