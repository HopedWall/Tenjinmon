// Hooks for the European default.xbe (XDK 4134, built 14 February 2002): where the functions and data of
// common/hooks_4134.h are in this image
#include <cstdint>

#define FN_ADX_ERROR sub_0019ACA0
#define FN_ADX_IDLE sub_00193020
#define FN_SHADOWS sub_00051D70
#define FN_FRAME sub_0017C5C0
#define FN_SELECT_CONFIRM sub_000CCA20
#define FN_FIGHT_FLOW sub_00024450
#define FN_AFTER_BOSS_CHECK_A sub_00029C90
#define FN_AFTER_BOSS_CHECK_B sub_00029BC0
#define FN_AFTER_BOSS_CHECK_C sub_00029D20
#define FN_INPUT sub_00012980
#define FN_BUTTONS sub_000197B0
#define FN_OMEGA_UPDATE sub_000F65A0
#define FN_OMEGA_A sub_000FC160
#define FN_OMEGA_B sub_000FE2C0
#define FN_OMEGA_C sub_000FE740
#define FN_FIGHT_STAGE sub_00077C70
#define FN_COURSE_A sub_00072D90
#define FN_COURSE_B sub_00076130
#define FN_COURSE_C sub_00076940
#define FN_COURSE_D sub_000774CD
#define FN_COURSE_E sub_0007766D
#define FN_COURSE_F sub_00077720
#define FN_COURSE_G sub_0007A9ED
#define FN_COURSE_H sub_0007B290
#define FN_COURSE_I sub_0007B5C0
#define FN_COURSE_J sub_0007B820
#define FN_COURSE_K sub_0007BC10
#define FN_COSTUME_COUNT sub_000CD860
#define FN_STYLE_PICK sub_000CD1B0
#define FN_COSTUME_MODEL sub_000CD910
#define FN_MODEL_COSTUME sub_000CD9A0

namespace addr {
constexpr uint32_t
    kAdxMessage = 0xC30560,
    kIdleCount = 0x40D140,
    kIdleStop = 0x40D158,
    kSetZBias = 0x1DECD0,
    kPlayerHealth = 0x59D9B8,
    kP1Character = 0x59D999,
    kEinUnlocked = 0x5A1587,
    kChoices = 0x589278,
    kChoiceCount = 0x972C90,
    kCharacters = 0x59D984,
    kCostumes = 0x972C60,
    kModels = 0x5A3138,
    kModels2 = 0x5A3060,
    kModelLists = 0x29D138,
    kSelectMode = 0x597473,
    kMode10Characters = 0x59A2C1,
    kMode10Models = 0x59A2C6,
    kGameMode = 0x5A3298,
    kAttract = 0x5A7378,
    kCostumeUnlockIndex = 0x300268,
    kCostumesUnlocked = 0x5A0556,
    kCostumesMax = 0x29D11C,
    kStyleCounts = 0x29D1A0,
    kSceneRecords = 0x2DF0B0,
    kCourseStages = 0x5B1E80,
    kUnlockedCostumeLists = 0x7DCA0;  // a function
}  // namespace addr

#include "common/hooks_4134.h"
