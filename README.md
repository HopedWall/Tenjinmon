# Tenjinmon

**Dead or Alive 3, now on PC.**

Tenjinmon is a native Windows port of the original Xbox version of *Dead or Alive 3*
(Tecmo / Team Ninja, 2001), built with **static recompilation**: the game's x86 code is
translated ahead of time into C++ and compiled for x86-64. It runs on top of the
[Xbox XBE Recomp](https://github.com/TGP482/XboxXBERecomp) SDK, which provides the Xbox
kernel, Direct3D 8 on a Direct3D 12 renderer and DirectSound on XAudio2.

> [!IMPORTANT]
> Neither this repository nor the releases contain any **game data** or code recompiled from
> the game. You need your own copy of the game (the files of the original Xbox disc) and you
> build the game executable from it yourself (see [Building from source](#building-from-source)).

## FAQs

**Is this project AI-assisted?**

Yes, Claude Code was used extensively in the development of this project. I am a professional software developer myself but have not experience in either reverse engineering or game dev in general, so without Claude this wouldn't have been possible. I would have enjoyed writing this myself but it would have taken ages and most probably would never have existed.

**Is this an official port?**

Absolutely not, this a fan project coming from a long time DoA fan. This is 100% free and I do not accept donations. All it costed me was a few afternoons and a Claude Pro subscription. This is NOT endorsed or associated with Koei Tecmo.

**Why this game?**

I have been in love with the DoA series ever since the first Xbox launch. DoA3 now plays quite well with some emulators (e.g. [xbased](https://github.com/crazyriddler/xbased) and [HakuX](https://github.com/rfandango/hakuX)) but I still wanted to create a recomp just for fun.

**Does this recomp support DoA3++?**

Yes it does! You just need to provide the DoA3++ files to the launcher.

**I heard this recomp supports cheats...**

It's mostly time savers for unlocking costumes and characters. Also you can play as Genra/Omega :) (just make sure to also enable "Fight on Omega's stage" if you want to use his spells, since they only work there)

## Supported releases

Each release of the game is a different executable on the disc, so each gets its own recompiled
executable. The launcher starts the one that matches the game it is given.

| Release | Title ID | `default.xbe` SHA-1 | XDK libraries | Executable |
|---|---|---|---|---|
| USA | `54430001` | `5dda6ba2714f377ba89f28d6828f75faace07038` | 3911 (D3D8 3925, DSOUND 3936) | `DOA3.exe` |
| Europe | `4D53002D` | `2525f85758b22e303e4ca712b8436f744f523d73` | 4134 | `DOA3EU.exe` |
| DOA3++ mod 1.49 | `54430000` | `5cabdb1f7ee86ccec1400fc8520957ae541b6f77` | 4134 | `DOA3PP.exe` |

The European release is the later one: more costumes, a new opening movie and other changes.
*DOA3++* is a fan mod that replaces three files of the game (`default.xbe`, a modified Japanese
executable, `loadfile.afs` and the opening movie); the other files come from the European game.
Every release keeps its own save (`hdd\E\TDATA\<title ID>` in the data folder).

## Releases

A release (`Tenjinmon-<version>.zip`) holds the launcher (`Tenjinmon.exe`, it needs the
[.NET 9 Desktop Runtime](https://dotnet.microsoft.com/download/dotnet/9.0)), this README and
the license. Build the game executable from your copy of the game first, then put
`Tenjinmon.exe` in this folder (it finds the executables in `outuild
elease` on its
own) or set *Game executable* in its Game tab. `tools\make_release.ps1` packages a release and
refuses any other file.

## Status

- USA: playable, menus, character select, matches and Story mode up to and including the final
  boss, mostly at 60 FPS, with keyboard / mouse or a controller.
- Europe: boots, plays the opening and runs menus and matches; less tested than the USA release.
- DOA3++: runs menus, matches and Story mode; less tested than the USA release.
- Stage effects (snow, planar shadows, environment maps, the final stage's afterimage) render
  like on the console.
- Not tested yet: online play and every mode and stage.

## Launcher

`launcher/` is a small Windows launcher (`tools\build_launcher.cmd` builds it into
`build\launcher\Tenjinmon.exe`, it needs the .NET 9 SDK):

- **Graphics**: display mode, resolution, internal resolution, frame rate, texture
  filtering and VSync.
- **Game**: the game (the disc image `.iso` itself or the folder with `default.xbe`), the
  data folder (`Documents\Tenjinmon` by default: the game's settings, the saves in `hdd`,
  logs and captures) and the game executable. It shows which release the game is and starts
  that release's executable.
  *Set up the DOA3++ mod* takes the folder the mod's archive was extracted to, adds the files
  it lacks from your European game (hard links where it can, so they take no space) and makes
  that folder the game.
  *Install the booster disc's costumes* (USA release only: the later ones have them already)
  adds the 25 costumes of the *Dead or Alive 3 Booster Disc* from your copy of it (its disc
  image, or the folder with its files): like the disc's own installer, it copies each
  costume's two files from the disc's `loadfile.afs` into the game's title data
  (`hdd\E\TDATA\54430001`), where the game looks for `<name>??.*` at boot.
- **Controls**: controller remapping (each Xbox control can take another physical control)
  and keyboard / mouse button bindings with alternative keys; keyboard and mouse drive
  controller 1 while the game window has the focus.
- **Cheats**: *Unlock Ein*, with an optional backup of the save data first. It sets the
  save's unlock flag (`0x488837`), the one the game sets when Hayate's ranking name is
  EIN; the game keeps it in the save from then on.
  *Unlock all costumes* keeps every character's count of unlocked costumes (in the save too)
  at the character's maximum; the booster disc's costumes are separate files and stay as they are.
  *Opponent goes down in one hit* keeps player 2's health at 1 (the quick way to the final
  boss of Story mode; F5 toggles it while playing) and *Player 1 always at full health* restores
  player 1's health after every hit. Player n's health is the int16 at `0x484C68 + n * 0x68`.
  *Play as Genra* makes the character select's random (dice) choice pick Genra, the final boss
  (character 18), who is not on the select screen. His spells belong to the code of Omega's stage, so
  they work only there. *Fight on Omega's stage* makes every fight use that stage (stage 73).
  *Alternative styles as separate costumes* turns every style of a costume (hair and the like, X and Y
  on the select screen) into a costume of its own.
  The addresses above are the USA release's; the European release and DOA3++ have the same
  cheats at their own addresses (`src/common/hooks_4134.h`).
- **Advanced**: detailed log (on by default; `logs` keeps the last three runs as `doa3.log`,
  `doa3.1.log` and `doa3.2.log`) and F3 frame captures for bug reports, extra options and the
  command line used.

It writes the game's `settings.toml` into the data folder and starts the game executable
with `--data_dir=<folder>` and `--game=<disc image or folder>`.

## Building from source

The recompiled code is not part of the repository: it is generated from your own copy of
the game during the build.

### Requirements

- Windows 10/11 x64 and a Direct3D 12 GPU.
- [Git](https://git-scm.com/download/win) and [Python 3.10+](https://www.python.org/downloads/)
  (the `py` launcher is used by the tools).
- **Visual Studio 2022** with **Desktop development with C++**, **C++ Clang tools for
  Windows** and **C++ CMake tools for Windows**. A standalone LLVM in
  `C:\Program Files\LLVM` is used when present.

### Setup

1. Put the game files (`default.xbe` with the `.afs` and `.sfd` files beside it) in the
   `assets` folder for the USA release, in `assets_eu` for the European one, in `assets_pp` for
   DOA3++ (the mod's three files, with the European game's other files). Any of them can be there.
2. Run `build.bat`. The first build clones and patches the SDK
   (`tools\setup_sdk.cmd`), recompiles each `default.xbe` it finds and builds
   `out\build\release\DOA3.exe` (USA), `DOA3EU.exe` (Europe) and `DOA3PP.exe` (DOA3++).

### How the port is put together

| Path | What it is |
|---|---|
| `config/game.toml`, `game_eu.toml`, `game_pp.toml` | Recompiler input for each release: code sections and the addresses of the XDK functions and data the runtime replaces. |
| `tools/make_config.py` | Writes those configs from an [XbSymbolDatabase](https://github.com/Cxbx-Reloaded/XbSymbolDatabase) scan of each `default.xbe`; the SDK has no signatures for these early XDKs. |
| `patches/xboxxberecomp-99078b1.patch` | Changes to the SDK: XDK 3925 and 4134 support (render state, texture stage state and texture op numbering, older D3D8 entry points, point sprites), XAPI fibers, kernel fixes, a single core scheduling mode and debugging aids. |
| `src/common/game_info.cpp` | Game settings for the runtime; puts the game's threads on one host core with their priorities, which the CRI ADX middleware relies on. |
| `src/common/controls.cpp` | Controller remapping and keyboard / mouse buttons from the `padbind_*` and `keybind_*` settings the launcher writes. |
| `src/game/hooks.cpp` | The USA release's hooks: ADX error logging, the depth bias for planar shadows and the cheats. |
| `src/common/hooks_4134.h`, `src/game_eu/hooks.cpp`, `src/game_pp/hooks.cpp` | The same for the European release and DOA3++, whose game code is nearly the same: one set of hooks, and each image's addresses. |

Every layout value the runtime needs from the XDK libraries is listed, with the instruction
that proves it, in the SDK patch's `xdk/3925/layout.toml` (USA) and `xdk/4134/layout.toml`
(Europe and DOA3++).

### Debugging

| Variable / tool | Effect |
|---|---|
| `XBE_LOG=1` | A release build writes every log line, flushed, and logs the guest thread stacks every 10 seconds. |
| `XBE_CAPTURE_DIR=captures` | F3 saves the current frame: every draw with its state, the targets, textures and shaders. |
| `XBE_CAPTURE_AFTER=s,s,...` | Captures frames at those times after boot. |
| `XBE_CAPTURE_STEPS=n` | Also saves the render target every n draws of a captured frame. |
| `XBE_LOG_IO=1` | Logs every file read and write. |
| `XBE_INPUT=s:control,...` | Presses controller 1 controls (names as in `keybind_<control>`, e.g. `60:start,63:a`) at those times, without the window's focus, for unattended test runs. |
| `XBE_PERF=1` | Frame timing once a second. |
| `tools\run.ps1` | Runs the game for a while with logging, optionally capturing frames, and prints the end of the log. |
| `tools\play_capture.cmd` | Plays with F3 captures enabled. |
| `tools\xbedis.py` | Disassembles functions of `default.xbe`. |

## Credits

- [Xbox XBE Recomp](https://github.com/TGP482/XboxXBERecomp), the recompiler and runtime
  this port is built on.
- [XbSymbolDatabase](https://github.com/Cxbx-Reloaded/XbSymbolDatabase), used to locate the
  XDK functions in `default.xbe`.
- [xemu](https://github.com/xemu-project/xemu) and
  [Cxbx-Reloaded](https://github.com/Cxbx-Reloaded/Cxbx-Reloaded) as references for the
  console's behaviour. This project does not use any emulator code.

## License

The code in this repository is released under the BSD 3-Clause license (see `LICENSE`).
The SDK and its dependencies keep their own licenses (`THIRD_PARTY.txt` in the SDK).
*Dead or Alive* is a trademark of Koei Tecmo; this project is not affiliated with it.
