// Controls: controller remapping and keyboard / mouse buttons, read from the settings file the launcher writes.
//   keyboard = true                  keyboard and mouse drive controller 1 while the game window has the focus
//   padbind_<control> = "<control>"  the physical controller control (Xbox layout) that drives this one, "None" for none
//   keybind_<control> = "S,Down"     keys or mouse buttons (LMB, RMB, MMB), optionally with Shift+, Ctrl+, Alt+
// Controls: a b x y black white left_trigger right_trigger start back dpad_up dpad_down dpad_left dpad_right
// lstick_up lstick_down lstick_left lstick_right lstick_press rstick_up rstick_down rstick_left rstick_right rstick_press
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <array>
#include <chrono>
#include <cstdlib>
#include <cctype>
#include <mutex>
#include <string>
#include <vector>

#include <toml++/toml.hpp>

#include "app/app.h"
#include "common/controls.h"
#include "core/input.h"
#include "core/log.h"

namespace controls {

namespace {

// the controls of the console's controller, in the order of the tables below
enum Control : uint8_t {
    kA, kB, kX, kY, kBlack, kWhite, kLeftTrigger, kRightTrigger,  // analog, input::Pad::analog order
    kStart, kBack, kDpadUp, kDpadDown, kDpadLeft, kDpadRight, kLStickPress, kRStickPress,
    kLStickUp, kLStickDown, kLStickLeft, kLStickRight, kRStickUp, kRStickDown, kRStickLeft, kRStickRight,
    kCount, kNone = 0xFF,
};

struct Def {
    const char* option;  // after padbind_ / keybind_
    const char* pad;     // the name a padbind value uses for this physical control, null when not remappable
    const char* key;     // default keys
};

// defaults match the launcher's (launcher/ControlsPage.cs)
constexpr Def kDefs[kCount] = {
    {"a", "A", "S"},
    {"b", "B", "D"},
    {"x", "X", "A"},
    {"y", "Y", "W"},
    {"black", "Black", "1"},
    {"white", "White", "3"},
    {"left_trigger", "LT", "Q"},
    {"right_trigger", "RT", "E"},
    {"start", "Start", "Return"},
    {"back", "Back", "Z,Tab"},
    {"dpad_up", "DpadUp", "Up"},
    {"dpad_down", "DpadDown", "Down"},
    {"dpad_left", "DpadLeft", "Left"},
    {"dpad_right", "DpadRight", "Right"},
    {"lstick_press", "LS", "F"},
    {"rstick_press", "RS", "K"},
    {"lstick_up", nullptr, "Up"},
    {"lstick_down", nullptr, "Down"},
    {"lstick_left", nullptr, "Left"},
    {"lstick_right", nullptr, "Right"},
    {"rstick_up", nullptr, ""},
    {"rstick_down", nullptr, ""},
    {"rstick_left", nullptr, ""},
    {"rstick_right", nullptr, ""},
};

// input::Pad::buttons bit of a digital control
int ButtonBit(Control c) {
    switch (c) {
        case kDpadUp: return 0;
        case kDpadDown: return 1;
        case kDpadLeft: return 2;
        case kDpadRight: return 3;
        case kStart: return 4;
        case kBack: return 5;
        case kLStickPress: return 6;
        case kRStickPress: return 7;
        default: return -1;
    }
}

struct Key {
    int vk = 0;
    bool shift = false, ctrl = false, alt = false;
};

struct Binds {
    bool keyboard = true;
    std::array<uint8_t, kCount> pad{};             // physical control per control
    std::array<std::string, kCount> key_text{};    // as written
    std::array<std::vector<Key>, kCount> keys{};
};

std::vector<Key> ParseKeys(const std::string& text);

// the defaults, also without a settings file (the runtime calls Load only when it reads one)
Binds Defaults() {
    Binds b;
    for (int c = 0; c < kCount; c++) {
        b.pad[c] = uint8_t(c);
        b.key_text[c] = kDefs[c].key;
        b.keys[c] = ParseKeys(b.key_text[c]);
    }
    return b;
}

std::mutex g_lock;
Binds g_binds = Defaults();

int VirtualKey(const std::string& name) {
    if (name.size() == 1 && std::isalnum(uint8_t(name[0]))) return std::toupper(uint8_t(name[0]));
    if (name.size() >= 2 && name[0] == 'F' && std::isdigit(uint8_t(name[1]))) {
        int n = std::atoi(name.c_str() + 1);
        if (n >= 1 && n <= 24) return VK_F1 + n - 1;
    }
    if (name.rfind("Numpad", 0) == 0 && name.size() == 7 && std::isdigit(uint8_t(name[6]))) return VK_NUMPAD0 + (name[6] - '0');
    static const std::pair<const char*, int> kNames[] = {
        {"LMB", VK_LBUTTON}, {"RMB", VK_RBUTTON}, {"MMB", VK_MBUTTON}, {"Backtick", VK_OEM_3}, {"Minus", VK_OEM_MINUS},
        {"Plus", VK_OEM_PLUS}, {"Comma", VK_OEM_COMMA}, {"Period", VK_OEM_PERIOD}, {"Semicolon", VK_OEM_1},
        {"Slash", VK_OEM_2}, {"Backslash", VK_OEM_5}, {"LBracket", VK_OEM_4}, {"RBracket", VK_OEM_6},
        {"Quote", VK_OEM_7}, {"Return", VK_RETURN}, {"Space", VK_SPACE}, {"Tab", VK_TAB}, {"Backspace", VK_BACK},
        {"Delete", VK_DELETE}, {"Insert", VK_INSERT}, {"Home", VK_HOME}, {"End", VK_END}, {"PageUp", VK_PRIOR},
        {"PageDown", VK_NEXT}, {"Left", VK_LEFT}, {"Right", VK_RIGHT}, {"Up", VK_UP}, {"Down", VK_DOWN},
        {"NumpadPlus", VK_ADD}, {"NumpadMinus", VK_SUBTRACT}, {"NumpadStar", VK_MULTIPLY},
        {"NumpadSlash", VK_DIVIDE}, {"Pause", VK_PAUSE}, {"CapsLock", VK_CAPITAL}, {"NumLock", VK_NUMLOCK},
        {"ScrollLock", VK_SCROLL},
    };
    for (auto& [n, vk] : kNames)
        if (name == n) return vk;
    return 0;
}

// "Shift+Up,S" into keys; unknown names are skipped
std::vector<Key> ParseKeys(const std::string& text) {
    std::vector<Key> out;
    size_t start = 0;
    while (start <= text.size()) {
        size_t end = text.find(',', start);
        std::string item = text.substr(start, end == std::string::npos ? std::string::npos : end - start);
        Key k;
        for (;;) {
            if (item.rfind("Shift+", 0) == 0) k.shift = true, item.erase(0, 6);
            else if (item.rfind("Ctrl+", 0) == 0) k.ctrl = true, item.erase(0, 5);
            else if (item.rfind("Alt+", 0) == 0) k.alt = true, item.erase(0, 4);
            else break;
        }
        if (!item.empty() && item != "None") {
            k.vk = VirtualKey(item);
            if (k.vk) out.push_back(k);
            else LOGW("controls: unknown key %s", item.c_str());
        }
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return out;
}

uint8_t PadControl(const std::string& name) {
    for (int c = 0; c < kCount; c++)
        if (kDefs[c].pad && name == kDefs[c].pad) return uint8_t(c);
    return kNone;
}

bool Down(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

bool Held(const Key& k) {
    return Down(k.vk) && (!k.shift || Down(VK_SHIFT)) && (!k.ctrl || Down(VK_CONTROL)) && (!k.alt || Down(VK_MENU));
}

// the value of a physical control of a polled pad: 0-255
uint8_t Value(const input::Pad& p, uint8_t c) {
    if (c == kNone) return 0;
    if (c <= kRightTrigger) return p.analog[c];
    int bit = ButtonBit(Control(c));
    return bit >= 0 && (p.buttons >> bit & 1) ? 0xFF : 0;
}

void Set(input::Pad& p, int c, uint8_t v) {
    if (c <= kRightTrigger) {
        p.analog[c] = std::max(p.analog[c], v);
    } else if (int bit = ButtonBit(Control(c)); bit >= 0 && v >= 0x80) {
        p.buttons |= uint16_t(1u << bit);
    }
}

}  // namespace

void Load(const void* table) {
    const auto& t = *static_cast<const toml::table*>(table);
    Binds b;
    b.keyboard = t["keyboard"].value_or(true);
    for (int c = 0; c < kCount; c++) {
        b.pad[c] = uint8_t(c);
        if (kDefs[c].pad)
            if (auto v = t[std::string("padbind_") + kDefs[c].option].value<std::string>()) b.pad[c] = PadControl(*v);
        b.key_text[c] = t[std::string("keybind_") + kDefs[c].option].value_or(std::string(kDefs[c].key));
        b.keys[c] = ParseKeys(b.key_text[c]);
    }
    std::lock_guard lock(g_lock);
    g_binds = std::move(b);
}

void Save(void* table) {
    auto& t = *static_cast<toml::table*>(table);
    std::lock_guard lock(g_lock);
    t.insert_or_assign("keyboard", g_binds.keyboard);
    for (int c = 0; c < kCount; c++) {
        if (kDefs[c].pad && g_binds.pad[c] != c)
            t.insert_or_assign(std::string("padbind_") + kDefs[c].option,
                               g_binds.pad[c] == kNone ? std::string("None") : std::string(kDefs[g_binds.pad[c]].pad));
        if (g_binds.key_text[c] != kDefs[c].key)
            t.insert_or_assign(std::string("keybind_") + kDefs[c].option, g_binds.key_text[c]);
    }
}

void Pad(int port, input::Pad& p) {
    std::lock_guard lock(g_lock);
    const Binds& b = g_binds;
    // controller remapping: every control takes the value of the physical control bound to it
    if (p.connected) {
        input::Pad in = p;
        p.buttons = 0;
        std::fill(std::begin(p.analog), std::end(p.analog), uint8_t(0));
        for (int c = 0; c < kStart + 8; c++) Set(p, c, Value(in, b.pad[c]));
    }
    // scripted input for unattended test runs, without the window's focus: XBE_INPUT=seconds:control,...
    // (seconds since start, control as in keybind_<control>), each press held for 150 ms
    if (port == 0) {
        static const auto t0 = std::chrono::steady_clock::now();
        static const std::vector<std::pair<double, int>> script = [] {
            std::vector<std::pair<double, int>> s;
            const char* e = std::getenv("XBE_INPUT");
            while (e && *e) {
                std::string item;
                while (*e && *e != ',') item += *e++;
                if (*e) e++;
                size_t colon = item.find(':');
                if (colon == std::string::npos) continue;
                for (int c = 0; c < kCount; c++)
                    if (item.substr(colon + 1) == kDefs[c].option) s.emplace_back(std::atof(item.c_str()), c);
            }
            return s;
        }();
        double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        for (auto& [at, c] : script)
            if (t >= at && t < at + 0.15) p.connected = true, Set(p, c, 0xFF);
    }
    // keyboard and mouse: controller 1, only while the game window has the focus
    if (port != 0 || !b.keyboard) return;
    p.connected = true;
    if (GetForegroundWindow() != static_cast<HWND>(app::Window())) return;
    auto held = [&](int c) {
        for (const Key& k : b.keys[c])
            if (Held(k)) return true;
        return false;
    };
    for (int c = 0; c < kStart + 8; c++)
        if (held(c)) {
            Set(p, c, 0xFF);
            LOG_FIRST(4, "controls: keyboard drives %s", kDefs[c].option);
        }
    auto stick = [&](int16_t& x, int16_t& y, int up, int down, int left, int right) {
        int dx = (held(right) ? 1 : 0) - (held(left) ? 1 : 0), dy = (held(up) ? 1 : 0) - (held(down) ? 1 : 0);
        if (dx) x = int16_t(dx > 0 ? 32767 : -32768);
        if (dy) y = int16_t(dy > 0 ? 32767 : -32768);
    };
    stick(p.lx, p.ly, kLStickUp, kLStickDown, kLStickLeft, kLStickRight);
    stick(p.rx, p.ry, kRStickUp, kRStickDown, kRStickLeft, kRStickRight);
}

}  // namespace controls
