#pragma once
// Cheats, set in the settings file (the launcher writes them)
namespace cheats {
// Ein is selectable: the save's unlock flag, which entering EIN as Hayate's ranking name sets
extern bool unlock_ein;
// player 2 goes down in one hit, for reaching the final boss of Story mode quickly (F5 toggles it while playing)
extern bool one_hit_ko;
// the character select dice gives Genra
extern bool play_genra;
// every fight takes place on Omega's stage (Genra's spells exist only there)
extern bool omega_stage;
// every style of a costume (X and Y on the select screen) is a costume of its own
extern bool style_costumes;
// every costume of every character is unlocked in the save
extern bool unlock_costumes;
// player 1 keeps full health
extern bool full_health;
}  // namespace cheats
