#include <thread>

#include "app/app.h"
#include "common/cheats.h"
#include "common/controls.h"
#include "kernel/kernel.h"

namespace cheats {
bool unlock_ein = false;
bool one_hit_ko = false;
bool full_health = false;
bool play_genra = false;
bool omega_stage = false;
bool style_costumes = false;
bool unlock_costumes = false;
}  // namespace cheats

namespace {
// CRI ADX keeps its threads apart by priority on the console's one core (ADXM_Lock raises the caller's priority and
// even leaves the count up across threads), so every guest thread shares one host core, the last one, at its priority
void Init() {
    unsigned cores = std::thread::hardware_concurrency();
    kernel::SetGuestCore(cores > 1 ? int(cores - 1) : 0);
}
}  // namespace

// what the runtime asks of the game; strings must be set, hooks may stay null
const app::GameInfo app::kGame = {
    .title = L"Dead or Alive 3",               // window and splash
    .short_title = L"DOA3",               // message boxes
    .name = L"DOA3",                      // window classes, crash dumps, handover event
    .log = "doa3",                        // log file prefix
    .settings = "settings.toml",          // settings file beside the exe
    .splash = L"splash",                  // optional splash.png or splash.bmp beside the exe
    .missing = L"Put the game in the assets folder: its disc image (.iso), or default.xbe with its folders beside it.",
    .images = {{"default.xbe", "DOA3"}},  // each recompiled xbe and its exe, for title launches
    .options = {{"cheat_unlock_ein", &cheats::unlock_ein, nullptr},
                 {"cheat_one_hit_ko", &cheats::one_hit_ko, nullptr},
                 {"cheat_full_health", &cheats::full_health, nullptr},
                 {"cheat_play_genra", &cheats::play_genra, nullptr},
                 {"cheat_omega_stage", &cheats::omega_stage, nullptr},
                 {"cheat_style_costumes", &cheats::style_costumes, nullptr},
                 {"cheat_unlock_costumes", &cheats::unlock_costumes, nullptr}},  // game settings kept in the settings file
    .load = controls::Load,                      // reads more from the settings file's toml::table
    .save = controls::Save,                      // writes more into it
    .init = Init,                         // after the settings load, before the window and boot
    .loaded = nullptr,                    // image in memory, before its entry point runs
    .window = nullptr,                    // the game window is up
    .message = nullptr,                   // window messages first; true takes one
    .ui = nullptr,                        // ImGui drawing each frame
    .pad = controls::Pad,                       // changes a polled pad
    .rumble = nullptr,                    // changes a rumble before it is set
};
