// Hooks for default.xbe. A strong definition replaces the recompiled function at that address, for example:
//
// #include "xdk/hle.h"
//
// X86_EXTERN_FUNC(__imp__sub_00012345);
// X86_FUNC(sub_00012345) {
//     __imp__sub_00012345(ctx, base);  // the original
// }
#include <atomic>
#include <cstring>
#include <string>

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

// End of a frame (Present, 0x153EF0). The Ein cheat sets the save's unlock flag at 0x488837 every frame, so it holds
// after the save is loaded; the game writes it into DOA3SAVE.DAT the next time it saves. The flag is the one
// 0x84EF1 sets when Hayate's ranking name is EIN.
X86_EXTERN_FUNC(__imp__sub_00153EF0);
X86_FUNC(sub_00153EF0) {
    constexpr uint32_t kEinUnlocked = 0x488837;
    if (cheats::unlock_ein) *static_cast<uint8_t*>(kernel::HostPtr(kEinUnlocked)) = 1;
    __imp__sub_00153EF0(ctx, base);
}

// Frame wait (frames): the boot task yields to the next frames. Skipping the intro ends two of its loops early:
// the copyright warning at 0x22330 (counter in esi counting up to frames per second * 30, 30 seconds) and the TECMO
// logo at 0x833E0 (esi counting down from 168 frames), after which the opening movie starts as usual.
namespace {
constexpr uint32_t kFramesPerSecond = 0x2FD55C;  // byte
constexpr uint32_t kWarningLoop = 0x22337, kLogoLoop = 0x83455;  // return addresses of their frame waits
}  // namespace
X86_EXTERN_FUNC(__imp__sub_0009E562);
X86_FUNC(sub_0009E562) {
    if (cheats::skip_intro) {
        uint32_t from = *static_cast<uint32_t*>(kernel::HostPtr(ctx.esp));
        if (from == kWarningLoop) ctx.esi = *static_cast<uint8_t*>(kernel::HostPtr(kFramesPerSecond)) * 30u + 1;
        if (from == kLogoLoop) ctx.esi = 1;
    }
    __imp__sub_0009E562(ctx, base);
}
