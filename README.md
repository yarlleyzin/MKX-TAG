<p align="center"><img src="docs/images/banner.png" alt="MKX TAG: Tag Team, local 2v2 combat. Unofficial fan mod" width="100%"></p>

<h1 align="center">MKX TAG</h1>
<p align="center"><b>Local 2 vs 2 tag team fights for Mortal Kombat XL on PC, picked from the game's own menu.</b></p>

<p align="center">
<a href="../../releases"><img src="https://img.shields.io/badge/version-1.0.0_RC1-A92729?style=flat-square&labelColor=000000" alt="Version 1.0.0 RC1"></a>
<a href="#requirements"><img src="https://img.shields.io/badge/platform-Windows_x64_%C2%B7_Steam-555555?style=flat-square&labelColor=000000" alt="Platform: Windows x64, Steam"></a>
<a href="#requirements"><img src="https://img.shields.io/badge/mode-offline_only-555555?style=flat-square&labelColor=000000" alt="Offline only"></a>
<a href="#security"><img src="https://img.shields.io/badge/VirusTotal-ZIP_0/68_%C2%B7_plugin_1/70-555555?style=flat-square&labelColor=000000" alt="VirusTotal results"></a>
<a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-555555?style=flat-square&labelColor=000000" alt="MIT license"></a>
</p>

<p align="center">English | <a href="README.pt-BR.md">Português</a></p>

<p align="center"><a href="https://github.com/user-attachments/assets/87bac18b-e665-4762-abc5-6b6560991b4e"><img src="docs/images/trailer.png" alt="Watch the trailer" width="720"></a><br><sub>Click to watch the trailer (54 s, real gameplay).</sub></p>

> **Release candidate.** Tag Team was played in full matches against the CPU. The two-player mode and Single Fight with the mod installed still need testing in 1.0.0 RC1. See [what has been tested](#what-has-been-tested).

MKX TAG adds **Tag Team** right below **Single Fight** in the Mortal Kombat XL menu. Choose Single Fight and you play the original game. Choose Tag Team and four fighters enter the match: swap in the middle of a fight, call your partner for an assist, or cut a hit with a Tag Cancel and let your partner finish the combo.

It is a free, unofficial fan mod. It runs offline only, changes no game file and uninstalls completely.

## Contents
[See it in action](#see-it-in-action) · [Bonus: 60 fps](#bonus-x-rays-at-60-fps) · [Features](#features) · [Requirements](#requirements) · [Install](#install) · [Controls](#controls) · [How it works](#how-tag-team-works) · [Tested](#what-has-been-tested) · [Security](#security) · [Limitations](#known-limitations) · [FAQ](#faq) · [Bugs](#reporting-bugs) · [Changelog](CHANGELOG.md) · [Credits](#credits-and-dependencies)

## See it in action
All recorded in version 1.0.0 RC1, against the CPU. The game is running in Portuguese.

| | |
|---|---|
| <img src="docs/media/swap.gif" width="400" alt="Swap"><br>**Swap.** Bring in the other fighter mid-fight. | <img src="docs/media/assist.gif" width="400" alt="Assist"><br>**Assist.** Your partner comes in, strikes and leaves. |
| <img src="docs/media/tag-cancel.gif" width="400" alt="Tag Cancel"><br>**Tag Cancel.** Cut the hit and let your partner carry on the combo. | <img src="docs/media/xray-60fps.gif" width="400" alt="Bonus: X-Rays at 60 fps"><br>**Bonus: X-Rays at 60 fps.** This GIF runs at 18 fps; see the real thing in the trailer. |
| <img src="docs/images/menu.jpg" width="400" alt="Tag Team in the game menu"><br>Tag Team ("Luta em Duplas") in the game menu | <img src="docs/images/team-panel.jpg" width="400" alt="Picking the partner, skin and variation"><br>Picking the partner, skin and variation |
| <img src="docs/images/hud.jpg" width="400" alt="Two health bars and the assist-ready sign"><br>Two health bars and the assist-ready sign | <img src="docs/images/three-fighters.jpg" width="400" alt="Three fighters on screen during an assist"><br>Three fighters on screen during an assist |

## Bonus: X-Rays at 60 fps
In the original game, X-Rays and Fatalities run at 30 frames per second. In Tag Team, the mod draws them at **60 real frames**, at the same speed and with no frame generation. In an X-Ray recorded in 1.0.0 RC1, all 360 frames checked over 6 seconds were different.

It is an extra, not a requirement. You control it with the `XRay60` line in `MKXTag.ini`:

| Value | Effect |
|---|---|
| `0` | Off, as in the original |
| `1` | Tag Team only (default) |
| `2` | Every offline mode |

## Features
- **A real menu option.** Tag Team is an extra entry in the game's own menu, for one player against the CPU and for two players on the same PC.
- **Four fighters per match**, each with their own skin and variation.
- **Two stacked health bars per team**, built from pieces of the game's interface.
- **Individual health.** When a fighter falls, the partner comes in. A round ends when the whole team is down or time runs out.
- **Assists** for 33 characters.
- **Tag Cancel** to continue a combo with your partner.
- **A CPU that plays as a team** and follows the game's difficulty setting.
- **Bonus: X-Rays and Fatalities at a real 60 fps** in Tag Team, with no frame generation. [Details](#bonus-x-rays-at-60-fps).
- **Rematch** with the same mode and teams.
- **Safe installer**: finds the game, checks the version, backs up your saves, rolls back and removes everything.

## Requirements
| | |
|---|---|
| Game | Mortal Kombat XL on Steam |
| Version | `MK10.exe` build **5780873** (SHA-256 `769de6179d1d564e1980cdca0de47c3472d335bbcca106937ec0a51d83601cd8`) |
| System | 64-bit Windows |
| Mode | Local Versus, with Steam in offline mode |

Any other version of the executable is refused by the installer, and the mod turns itself off.

## Install
1. Download `MKXTag-v1.0.0-RC.zip` from the [Releases](../../releases) page.
2. Extract the whole ZIP to a folder and close the game.
3. Double-click **`instalar.cmd`**.

The installer finds the game in any Steam library, checks the version, looks for conflicts and backs up your saves before copying anything. If something fails halfway, it undoes everything.

| Script | What it does |
|---|---|
| `instalar.cmd` | Installs or updates, keeping your settings |
| `instalar.cmd -Simular` | Checks only, copies nothing |
| `instalar.cmd -Pasta "D:\...\MK10\Binaries\Retail"` | Uses this game folder |
| `restaurar.cmd` | Goes back to the previous version of the mod |
| `remover.cmd` | Removes everything |

### Uninstall
Close the game and run `remover.cmd`. By hand: delete `MKXTag*` and `dinput8.dll` from the `MK10.exe` folder. There is no game file to restore.

## Controls
| | P1 keyboard | P2 keyboard | Controller |
|---|---|---|---|
| Swap fighter | F6 | F7 | R3 |
| Call assist | F8 | F9 | L3 |
| Tag Cancel | F6 right after a hit | F7 right after a hit | R3 right after a hit |
| Reopen the team panel | F6 | F7 | R3 |

In the panel: D-pad to choose, A or R3 to confirm, B to cancel. Every key can be changed in `MKXTag.ini`.

## How Tag Team works
1. In **Single Player** or **Versus**, pick **Tag Team**.
2. Pick the lead fighter on the normal character screen. The panel for your partner opens by itself.
3. Fight. The top health bar belongs to the fighter on screen, the thin one below to the partner.

**Swap** on the ground, when you are not being hit. There is a short wait between swaps, and a defeated fighter does not return in the same round.

**Assist:** the partner appears, does one special move and leaves, while you keep control. It takes 8 seconds to recharge. An assist never lands the final blow, so Finish Him stays yours.

**Tag Cancel:** land a hit and swap within a third of a second. The move is cut, the opponent stays in hitstun for a moment and your partner keeps the combo going. One swap per combo, with the game's own damage scaling.

Going back to the menu clears the mode. The full guide, with the assist move of every character, is in the [manual](docs/MANUAL.md).

## What has been tested
| Feature | Bench tests | Seen in a real match |
|---|---|---|
| Swaps, 2 vs 2, individual health, partner entry | Yes | Yes |
| Tag Cancel and team combos | Yes | Yes |
| Finish Him and Fatality | Yes | Yes, in 1.0.0 RC1 |
| Round decided by time | Yes | Yes, in 1.0.0 RC1 |
| Rematch | Yes | In earlier versions; not repeated in 1.0.0 RC1 |
| Assists | Yes | Some characters only |
| Tag Team option, one player against the CPU | Yes | Yes, in 1.0.0 RC1 |
| Team panel opening by itself | Yes | Yes, in 1.0.0 RC1 |
| Two health bars and assist sign | Yes | Yes, in 1.0.0 RC1, at 1080p |
| X-Rays at 60 fps | Yes | Yes, in 1.0.0 RC1 |
| Tag Team option, two players | Yes | **Not yet** |
| Single Fight with the mod installed | Yes | **Not yet**, in 1.0.0 RC1 |

In the recorded 1.0.0 RC1 session (two matches, four rounds, one computer), the mod's log shows a median of 60 frames per second during fights, a lowest reading of 58.8 and a longest single hitch of 80 ms, next to a swap.

The bench runs the mod's code against an image of the real executable, outside the game. It cannot prove how things look or feel. The [manual test checklist](docs/MANUAL-TESTS.md) lists what is still open.

## Security
Files checked on VirusTotal on 2026-12-28 (UTC):

| File | Detections | SHA-256 |
|---|---|---|
| `MKXTag-v1.0.0-RC.zip` | [0 / 68](https://www.virustotal.com/gui/file/7237e9b849ed8e84070bf63630730440b4884f4428a0ba89ebbe09002d3fb347) | `7237e9b849ed8e84070bf63630730440b4884f4428a0ba89ebbe09002d3fb347` |
| `MKXTag.asi` | [1 / 70](https://www.virustotal.com/gui/file/870edc9afad6dad32c7b317d81c682fd2f95b5b3ceee0a85808ea2f4a13712d2) | `870edc9afad6dad32c7b317d81c682fd2f95b5b3ceee0a85808ea2f4a13712d2` |
| `dinput8.dll` | [0 / 70](https://www.virustotal.com/gui/file/badc560e509eb3dc416b9c0aa9d17541ab297fb38d2fdfae52d9699d8c8aed1b) | `badc560e509eb3dc416b9c0aa9d17541ab297fb38d2fdfae52d9699d8c8aed1b` |

**About the detection:** the ZIP came back clean, but Microsoft flags the plugin inside it, `MKXTag.asi`, as `Trojan:Win32/Wacatac.B!ml`. The `!ml` ending marks a machine learning verdict, not a signature of a known virus. The file is unsigned, new and places hooks in the memory of the game, which can look suspicious. The code audit found no network access, no new processes, no registry changes and no access to other programs. The VirusTotal sandboxes logged DNS lookups for Microsoft Office, DigiCert and Akamai; the plugin imports no network library, so we read them as background traffic from the test machine. We believe it is a false positive, but Microsoft has not reviewed the file yet.

Microsoft Defender may warn you or quarantine the file. No scan is a guarantee of safety: check the SHA-256, read the code or [build it yourself](#building-from-source). If you are not comfortable with that, do not install it.

## Known limitations
- When Ermac enters a fight, a green trail can stretch across the screen for about half a second.
- Only the Steam build listed above. Local and offline only.
- Not compatible with MKXHook, which changes the same spot of the game.
- HUD and team panel texts are in Portuguese in this version.
- Ferra/Torr has an assist only in the Lackey variation.
- Close-range assists can miss if the opponent is far away.
- Small hitches (under 0.1 s) were measured around some swaps.
- Moves pinned on screen from the pause menu may cover the partner's name.
- `MKXTag.asi` is not digitally signed and Microsoft Defender may flag it. See [Security](#security).

## FAQ
**Does it work online?** No, and it never will. Use it with Steam in offline mode.

**Does it unlock characters, skins or DLC?** No. The panel lists only what you own.

**Does it change my saves or achievements?** The mod never writes to your saves. The installer makes a backup anyway.

**Is Single Fight really the original?** Yes. In Single Fight the mod shows no panel, reads no keys, loads no partner and draws no HUD.

**The Tag Team option is not in the menu.** The mod leaves the menu alone if it is not exactly what it expects. Send the log. Meanwhile, `NativeMenu=0` in `MKXTag.ini` lets you pick the mode in the character screen panel.

**Can I play 2 vs 1?** Yes, with `Mode=2v1` in `MKXTag.ini`.

**Can I use it with other mods?** The installer stops when it finds one. `-PermitirOutrosMods` skips that check at your own risk.

## Reporting bugs
1. Close the game and copy `MKXTag.log` from the `MK10.exe` folder **before** starting it again. It is recreated every time.
2. Open an issue with the bug report template.
3. Say which mode and which four fighters you used, and whether you can repeat it.

Never attach game files or saves.

## Building from source
You need Visual Studio 2022 Build Tools (C++ x64). Run `src/build.bat`: it creates `dist/MKXTag.asi` and installs nothing. The tools in `tools/` read your own copy of the game and are not needed to build. See [CONTRIBUTING.md](CONTRIBUTING.md).

## Credits and dependencies
| Component | Author | License | Use |
|---|---|---|---|
| [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) x64 v10.1.4 | ThirteenAG | MIT | `dinput8.dll` in the release ZIP, unmodified |

The plugin itself uses only Windows libraries. Details in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## License
This project's own code is under the [MIT License](LICENSE). It does not cover Mortal Kombat names, logos or symbols, or any game file. Ultimate ASI Loader keeps its own MIT license.

## Unofficial project
MKX TAG is a fan project, not affiliated with, endorsed by or supported by Warner Bros. Games, NetherRealm Studios or Valve. Mortal Kombat and related names are trademarks of their owners and are used here only to say which game the mod is for. This repository contains no game files. You need your own copy of the game.
