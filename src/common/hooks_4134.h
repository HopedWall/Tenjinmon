#pragma once
// The hooks of the releases built with the 4134 libraries (Europe, and the Japanese executable DOA3++ is made from):
// the same fixes and cheats as the USA release's (src/game/hooks.cpp, which explains each of them). Their game code
// is nearly the same, at other addresses, and was compiled with other settings than the USA one: several small
// functions the USA hooks use are inlined here. Each release's hooks.cpp defines the functions (FN_...) and the data
// addresses (namespace addr), then includes this.
#include "xdk/hle.h"

#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstring>
#include <string>

#include "app/app.h"

#include "common/cheats.h"
#include "common/costume_cheat.h"
#include "common/health_cheats.h"

#define HOOK_IMP_(name) __imp__##name
#define HOOK_IMP(name) HOOK_IMP_(name)  // the recompiled function a hook replaces

using namespace addr;

// CRI ADX error report (format, ...): formats the message into kAdxMessage, then calls the title's error callback
X86_EXTERN_FUNC(HOOK_IMP(FN_ADX_ERROR));
X86_FUNC(FN_ADX_ERROR) {
    uint32_t from = kernel::R32(ctx.esp);
    HOOK_IMP(FN_ADX_ERROR)(ctx, base);
    const char* msg = static_cast<const char*>(kernel::HostPtr(kAdxMessage));
    LOG_FIRST(32, "adx: error \"%.200s\" from %08X", std::string(msg, strnlen(msg, 0x100)).c_str(), from);
    static std::atomic<int> stacks{0};
    if (stacks++ < 2) kernel::LogGuestStack(ctx, 48);
}

// CRI ADX idle thread: the loop stops at a pending suspension on every turn
X86_EXTERN_FUNC(HOOK_IMP(FN_ADX_IDLE));
X86_FUNC(FN_ADX_IDLE) {
    auto* count = static_cast<volatile uint32_t*>(kernel::HostPtr(kIdleCount));
    auto* stop = static_cast<volatile uint32_t*>(kernel::HostPtr(kIdleStop));
    while (!*stop) {
        *count = *count + 1;
        kernel::SuspendPoint();
    }
    HOOK_IMP(FN_ADX_IDLE)(ctx, base);  // the stop flag is set: the original exits the thread
}

// Planar shadows get a small depth bias through D3DDevice_SetRenderState_ZBias (kSetZBias)
X86_EXTERN_FUNC(HOOK_IMP(FN_SHADOWS));
X86_FUNC(FN_SHADOWS) {
    constexpr uint32_t kShadowZBias = 4;
    kernel::CallGuest(ctx, kSetZBias, {kShadowZBias});
    HOOK_IMP(FN_SHADOWS)(ctx, base);
    kernel::CallGuest(ctx, kSetZBias, {0});
}

// A player's block is 0x68 bytes, as in the USA release: the human flag at +0, the character at +1, health at +0x20
namespace {
constexpr uint32_t kPlayerStride = 0x68;
}  // namespace

// Once a frame: the main loop calls FN_FRAME right after D3DDevice_Swap. The Ein cheat sets the save's unlock flag
// (kEinUnlocked).
void OmegaCourse();
void OmegaScenes();
X86_EXTERN_FUNC(HOOK_IMP(FN_FRAME));
X86_FUNC(FN_FRAME) {
    if (cheats::unlock_ein) *static_cast<uint8_t*>(kernel::HostPtr(kEinUnlocked)) = 1;
    cheats::Health(kPlayerHealth, kPlayerStride);
    cheats::UnlockCostumes(kCostumeUnlockIndex, kCostumesUnlocked, kCostumesMax);
    OmegaScenes();
    OmegaCourse();
    HOOK_IMP(FN_FRAME)(ctx, base);
}

namespace {
constexpr uint8_t kGenraCharacter = 18;
uint8_t g_dice_pick = 0;  // what the dice drew before the cheat made it Genra
bool g_flow_hidden = false, g_genra_hidden = false;  // player 1 shows the dice's pick until the next boss check
}  // namespace

// Character select dice. The confirm (FN_SELECT_CONFIRM(player, ...)) gives every choice of the player that is the
// dice (0xFF at kChoices + player * 5 + n) a random character and costume; the draw is inlined here, so the play_genra cheat
// replaces what the function stored for the player's first dice: the character (two places), the costume, the model
// (two places) and, in mode 10, that mode's own copy. Genra is character 18, his one costume's model the first of
// his list (*(kModelLists + character * 4)).
X86_EXTERN_FUNC(HOOK_IMP(FN_SELECT_CONFIRM));
X86_FUNC(FN_SELECT_CONFIRM) {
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
    HOOK_IMP(FN_SELECT_CONFIRM)(ctx, base);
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

// Fight flow, once a frame per fighter (FN_FIGHT_FLOW): its boss check turns a match with character 18 into
// the boss fight. With player 1 as Genra (and not player 2) the call sees player 1 as the character the dice really
// drew; player 1 is Genra again from the function's first call after the check (FN_AFTER_BOSS_CHECK_A to C).
X86_EXTERN_FUNC(HOOK_IMP(FN_FIGHT_FLOW));
X86_FUNC(FN_FIGHT_FLOW) {
    auto* p1 = static_cast<uint8_t*>(kernel::HostPtr(kP1Character));
    auto* p2 = static_cast<uint8_t*>(kernel::HostPtr(kP1Character + kPlayerStride));
    bool hide = cheats::play_genra && *p1 == kGenraCharacter && *p2 != kGenraCharacter;
    if (hide) *p1 = g_dice_pick, g_flow_hidden = true;
    HOOK_IMP(FN_FIGHT_FLOW)(ctx, base);
    if (hide) *p1 = kGenraCharacter, g_flow_hidden = false;
}
void RestoreGenra(bool& hidden) {
    if (!hidden) return;
    *static_cast<uint8_t*>(kernel::HostPtr(kP1Character)) = kGenraCharacter;
    hidden = false;
}
#define RESTORE_GENRA_FUNC(name, hidden)  \
    X86_EXTERN_FUNC(HOOK_IMP(name));       \
    X86_FUNC(name) {                      \
        RestoreGenra(hidden);             \
        HOOK_IMP(name)(ctx, base);         \
    }
RESTORE_GENRA_FUNC(FN_AFTER_BOSS_CHECK_A, g_flow_hidden)
RESTORE_GENRA_FUNC(FN_AFTER_BOSS_CHECK_B, g_flow_hidden)
RESTORE_GENRA_FUNC(FN_AFTER_BOSS_CHECK_C, g_flow_hidden)

// Player input (FN_INPUT, once a frame, every player in turn): a player on a controller whose character is 18 or 23
// gets no button handling. For player 1 as Genra the check sees the dice's real pick until the button handling
// (FN_BUTTONS) starts, which runs with Genra.
X86_EXTERN_FUNC(HOOK_IMP(FN_INPUT));
X86_FUNC(FN_INPUT) {
    auto* p1 = static_cast<uint8_t*>(kernel::HostPtr(kP1Character));
    auto* p2 = static_cast<uint8_t*>(kernel::HostPtr(kP1Character + kPlayerStride));
    bool hide = cheats::play_genra && *p1 == kGenraCharacter && *p2 != kGenraCharacter;
    if (hide) *p1 = g_dice_pick, g_genra_hidden = true;
    HOOK_IMP(FN_INPUT)(ctx, base);
    if (hide) *p1 = kGenraCharacter, g_genra_hidden = false;
}
RESTORE_GENRA_FUNC(FN_BUTTONS, g_genra_hidden)

// Genra's spells belong to the code of Omega's stage (stage 73): its per-frame update (FN_OMEGA_UPDATE) reaches the
// 19 places that give up when the side of character 18 is on a controller; FN_OMEGA_A to C serve the fight code. For
// these calls a human Genra counts as the computer's.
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
    X86_EXTERN_FUNC(HOOK_IMP(name));       \
    X86_FUNC(name) {                      \
        ComputerGenra computer;           \
        HOOK_IMP(name)(ctx, base);         \
    }
GENRA_STAGE_FUNC(FN_OMEGA_UPDATE)
GENRA_STAGE_FUNC(FN_OMEGA_A)
GENRA_STAGE_FUNC(FN_OMEGA_B)
GENRA_STAGE_FUNC(FN_OMEGA_C)

// Stages. FN_FIGHT_STAGE gives the current fight's stage (the select screen's choice, a mode's fixed stage or the
// first of a course); a mode with several fights (Story, Time Attack, Survival) lists its stages at kCourseStages
// when it starts and asks for each next one from there, with code that is inlined all over this release. The
// omega_stage cheat makes them all Omega's (73): what FN_FIGHT_STAGE returns, once a frame the list, and the stage
// a scripted scene asks for. Only in a
// game mode (byte kGameMode, 0 before one is chosen) and outside the attract demo (byte kAttract set while it runs).
namespace {
constexpr uint8_t kOmegaStage = 73, kFirstStage = 52, kLastStage = 90;
bool OmegaStage() {
    return cheats::omega_stage && *static_cast<uint8_t*>(kernel::HostPtr(kGameMode)) &&
           !*static_cast<uint8_t*>(kernel::HostPtr(kAttract));
}
}  // namespace
X86_EXTERN_FUNC(HOOK_IMP(FN_FIGHT_STAGE));
X86_FUNC(FN_FIGHT_STAGE) {
    HOOK_IMP(FN_FIGHT_STAGE)(ctx, base);
    if (OmegaStage()) ctx.eax = (ctx.eax & ~0xFFu) | kOmegaStage;
}
// Scripted scenes (Story mode's cutscenes, the opening) are 114 records of 20 bytes, pointed to by the table at
// kSceneRecords, with the scene's stage at +12; the fight after a cutscene stays on its stage. While the cheat
// applies, every record's stage is Omega's; the records get their own stages back when it stops applying (the
// opening and the attract demo run outside a game mode).
void OmegaScenes() {
    constexpr int kScenes = 114, kSceneStage = 12;
    static uint8_t original[kScenes];
    static bool changed = false;
    bool wanted = OmegaStage();
    if (wanted == changed) return;
    changed = wanted;
    for (int n = 0; n < kScenes; n++) {
        auto* stage = static_cast<uint8_t*>(kernel::HostPtr(kernel::R32(kSceneRecords + n * 4) + kSceneStage));
        if (wanted) {
            original[n] = *stage;
            if (*stage >= kFirstStage && *stage <= kLastStage) *stage = kOmegaStage;
        } else {
            *stage = original[n];
        }
    }
}
void OmegaCourse() {
    constexpr int kCourseLength = 16;
    if (!OmegaStage()) return;
    auto* stages = static_cast<uint8_t*>(kernel::HostPtr(kCourseStages));
    for (int n = 0; n < kCourseLength; n++)
        if (stages[n] >= kFirstStage && stages[n] <= kLastStage) stages[n] = kOmegaStage;
}
// The functions that write the list or read it (FN_COURSE_A to K): the list is Omega's before and after each, since a
// mode may write an entry and use it within one frame.
#define OMEGA_COURSE_FUNC(name)           \
    X86_EXTERN_FUNC(HOOK_IMP(name));      \
    X86_FUNC(name) {                      \
        OmegaCourse();                    \
        HOOK_IMP(name)(ctx, base);        \
        OmegaCourse();                    \
    }
OMEGA_COURSE_FUNC(FN_COURSE_A)
OMEGA_COURSE_FUNC(FN_COURSE_B)
OMEGA_COURSE_FUNC(FN_COURSE_C)
OMEGA_COURSE_FUNC(FN_COURSE_D)
OMEGA_COURSE_FUNC(FN_COURSE_E)
OMEGA_COURSE_FUNC(FN_COURSE_F)
OMEGA_COURSE_FUNC(FN_COURSE_G)
OMEGA_COURSE_FUNC(FN_COURSE_H)
OMEGA_COURSE_FUNC(FN_COURSE_I)
OMEGA_COURSE_FUNC(FN_COURSE_J)
OMEGA_COURSE_FUNC(FN_COURSE_K)

// Costumes and styles. A character (0 to 24) has up to kCostumesMax[character] costumes, of which the save unlocks
// kCostumesUnlocked[kCostumeUnlockIndex[character]], and each costume has one or more styles (hair and the like):
// their numbers are the bytes at *(kStyleCounts + character * 4), and the models of every costume and style follow
// each other in the character's model list. Costumes past these are extra ones. The style_costumes cheat makes
// every style a costume of its own for the select screen's functions, which take their arguments in registers here:
//   FN_COSTUME_COUNT(al character)                        the costumes offered, extra ones included
//   FN_STYLE_PICK(al costume, dl character, ecx player)   the style the button held at the confirm asks for
//   FN_COSTUME_MODEL(al character, dl costume, style)     the model
//   FN_MODEL_COSTUME(cl character, model, style out)      the costume of a model
namespace {
struct Styles {
    int costumes = 0;  // unlocked costumes
    int models = 0;    // their styles, all together
    uint8_t count[8] = {};
    explicit Styles(uint8_t character) {
        constexpr uint8_t kLastCharacter = 24;
        if (character > kLastCharacter) return;
        auto byte = [](uint32_t va) { return *static_cast<uint8_t*>(kernel::HostPtr(va)); };
        costumes = std::min({int(byte(kCostumesUnlocked + byte(kCostumeUnlockIndex + character))),
                             int(byte(kCostumesMax + character)), 8});
        uint32_t list = kernel::R32(kStyleCounts + character * 4);
        for (int c = 0; c < costumes; c++) models += count[c] = byte(list + c);
    }
};
uint8_t LowByte(uint32_t reg) { return uint8_t(reg); }
void SetLowByte(uint32_t& reg, int value) { reg = (reg & ~0xFFu) | uint8_t(value); }
}  // namespace

X86_EXTERN_FUNC(HOOK_IMP(FN_COSTUME_COUNT));
X86_FUNC(FN_COSTUME_COUNT) {
    Styles styles(LowByte(ctx.eax));
    HOOK_IMP(FN_COSTUME_COUNT)(ctx, base);
    if (cheats::style_costumes && styles.models) SetLowByte(ctx.eax, LowByte(ctx.eax) - styles.costumes + styles.models);
}
X86_EXTERN_FUNC(HOOK_IMP(FN_STYLE_PICK));
X86_FUNC(FN_STYLE_PICK) {
    HOOK_IMP(FN_STYLE_PICK)(ctx, base);
    if (cheats::style_costumes) SetLowByte(ctx.eax, 0);  // the costume says it all
}
X86_EXTERN_FUNC(HOOK_IMP(FN_COSTUME_MODEL));
X86_FUNC(FN_COSTUME_MODEL) {
    if (Styles styles(LowByte(ctx.eax)); cheats::style_costumes && styles.models) {
        auto* style = static_cast<uint8_t*>(kernel::HostPtr(ctx.esp + 4));
        int n = LowByte(ctx.edx);
        if (n >= styles.models) {
            SetLowByte(ctx.edx, n - styles.models + styles.costumes);  // an extra costume
        } else {
            int c = 0;
            while (n >= styles.count[c]) n -= styles.count[c++];
            SetLowByte(ctx.edx, c);
            *style = uint8_t(n);
        }
    }
    HOOK_IMP(FN_COSTUME_MODEL)(ctx, base);
}
X86_EXTERN_FUNC(HOOK_IMP(FN_MODEL_COSTUME));
X86_FUNC(FN_MODEL_COSTUME) {
    Styles styles(LowByte(ctx.ecx));
    uint32_t from = kernel::R32(ctx.esp), style_out = kernel::R32(ctx.esp + 8);
    HOOK_IMP(FN_MODEL_COSTUME)(ctx, base);
    if (!cheats::style_costumes || !styles.models) return;
    // one caller compares the costume with the number the save unlocks: it keeps the game's own numbering
    if (from >= kUnlockedCostumeLists && from < kUnlockedCostumeLists + 0x100) return;
    auto* style = static_cast<uint8_t*>(kernel::HostPtr(style_out));
    int costume = LowByte(ctx.eax);
    if (costume >= styles.costumes) {
        SetLowByte(ctx.eax, costume - styles.costumes + styles.models);
        return;
    }
    int n = *style;
    for (int c = 0; c < costume; c++) n += styles.count[c];
    SetLowByte(ctx.eax, n);
    *style = 0;
}
