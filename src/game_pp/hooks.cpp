// Hooks for the DOA3++ default.xbe (a mod of the Japanese release's, XDK 4134, built 8 February 2002): where the
// functions and data of common/hooks_4134.h are in this image
#include <cstdint>

#define FN_ADX_ERROR sub_0019A330
#define FN_ADX_IDLE sub_001926B0
#define FN_SHADOWS sub_00051D90
#define FN_FRAME sub_0017BCE0
#define FN_SELECT_CONFIRM sub_000CC980
#define FN_FIGHT_FLOW sub_000244C0
#define FN_AFTER_BOSS_CHECK_A sub_00029CC0
#define FN_AFTER_BOSS_CHECK_B sub_00029BF0
#define FN_AFTER_BOSS_CHECK_C sub_00029D50
#define FN_INPUT sub_00012980
#define FN_BUTTONS sub_00019790
#define FN_OMEGA_UPDATE sub_000F6610
#define FN_OMEGA_A sub_000FC1C0
#define FN_OMEGA_B sub_000FE310
#define FN_OMEGA_C sub_000FE790
#define FN_FIGHT_STAGE sub_00077DC0
#define FN_COURSE_A sub_00072F50
#define FN_COURSE_B sub_000762B0
#define FN_COURSE_C sub_00076AC0
#define FN_COURSE_D sub_0007761D
#define FN_COURSE_E sub_000777BD
#define FN_COURSE_F sub_00077870
#define FN_COURSE_G sub_0007AB2D
#define FN_COURSE_H sub_0007B3D0
#define FN_COURSE_I sub_0007B700
#define FN_COURSE_J sub_0007B960
#define FN_COURSE_K sub_0007BD50
#define FN_COSTUME_COUNT sub_000CD7C0
#define FN_STYLE_PICK sub_000CD110
#define FN_COSTUME_MODEL sub_000CD870
#define FN_MODEL_COSTUME sub_000CD900

namespace addr {
constexpr uint32_t
    kAdxMessage = 0xC75500,
    kIdleCount = 0x40C700,
    kIdleStop = 0x40C718,
    kSetZBias = 0x1DE390,
    kPlayerHealth = 0x59CF78,
    kP1Character = 0x59CF59,
    kEinUnlocked = 0x5A0B47,
    kChoices = 0x588838,
    kChoiceCount = 0x9B7C30,
    kCharacters = 0x59CF44,
    kCostumes = 0x9B7C00,
    kModels = 0x5A26F8,
    kModels2 = 0x5A2620,
    kModelLists = 0x29C728,
    kSelectMode = 0x596A33,
    kMode10Characters = 0x599881,
    kMode10Models = 0x599886,
    kGameMode = 0x5A2858,
    kAttract = 0x5A6938,
    kCostumeUnlockIndex = 0x2FF868,
    kCostumesUnlocked = 0x59FB16,
    kCostumesMax = 0x29C70C,
    kStyleCounts = 0x29C790,
    kSceneRecords = 0x2DE6B0,
    kCourseStages = 0x5B1440,
    kUnlockedCostumeLists = 0x7DDE0;  // a function
}  // namespace addr

#include "common/hooks_4134.h"
