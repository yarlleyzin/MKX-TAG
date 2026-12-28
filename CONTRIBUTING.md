# Contributing

Bug reports with logs are the most useful contribution right now. Portuguese and English are both welcome.

## Ground rules
- Offline and local modes only. Nothing that touches online play, DRM, unlocks, saves or achievements.
- No game files in issues or pull requests: no executables, packages, extracted interface files, debug symbols, dumps or saves.
- No code copied from other projects without a compatible license and credit.
- Say what you tested and how. "Compiles" and "worked in a match" are different claims.

## Building
1. Install Visual Studio 2022 Build Tools with the C++ x64 workload.
2. Run `src/build.bat`. The plugin goes to `dist/MKXTag.asi`. Warnings are errors.
3. Run `instalador/build.ps1` to build `dist/MKX-TAG-Setup.exe`, which carries only the hashes of the mod files. It needs `dinput8.dll` (Ultimate ASI Loader x64 v10.1.4) and `MKXTag.ini` in `dist/`.

If `vcvars64.bat` is somewhere else, set the `VCVARS` variable to its path.

## Code map
| File | Role |
|---|---|
| `src/main.cpp`, `support.cpp` | Startup, executable check, INI, log, hooks |
| `src/native.def`, `native.h` | Game routines and offsets for build 5780873 |
| `src/menu.cpp` | Tag Team option in the game menu |
| `src/select.cpp` | Team panel on the character screen |
| `src/tag.cpp`, `cpu.h` | Swaps, assists, Tag Cancel, round rules, CPU |
| `src/hud_native.cpp` | Second health bar and team texts |
| `src/ui_view.cpp`, `ui_gfx.cpp` | Drawing of the team panel |
| `src/selftest.cpp` | Bench tests, run against an image of your own executable |
| `instalador/` | Installer window, rollback and removal (C#, .NET Framework) |

## Conventions
- Every hook checks the original bytes first and refuses to install if they differ.
- Mod logic runs on the game thread, inside a guard. A failure turns off its part of the mod, not the game.
- Code comments and log lines are in Portuguese without accents.
- Do not guess addresses, structure layouts or move names. Explain how you confirmed them.

## Pull requests
Keep each one to a single change, update `CHANGELOG.md` and list the manual tests you ran.

By contributing you agree that your contribution is distributed under the [MIT License](LICENSE).
