<p align="center"><img src="docs/images/banner.png" alt="MKX TAG: Tag Team, local 2v2 combat. Unofficial fan mod" width="100%"></p>

<h1 align="center">MKX TAG</h1>
<p align="center"><b>Four fighters. Two teams. One fight.</b><br>Local tag team fights for Mortal Kombat XL on PC, picked from the game's own menu.</p>

<p align="center"><a href="../../releases"><img src="https://img.shields.io/badge/DOWNLOAD-INSTALLER-A92729?style=for-the-badge&labelColor=000000" alt="Download the installer" height="42"></a> <a href="https://github.com/yarlleyzin/MKX-TAG"><img src="https://img.shields.io/badge/LEAVE_A-STAR-555555?style=for-the-badge&logo=github&logoColor=white&labelColor=000000" alt="Leave a star on GitHub" height="42"></a></p>

<p align="center">
<a href="../../releases"><img src="https://img.shields.io/badge/version-1.0.0_RC1-A92729?style=flat-square&labelColor=000000" alt="Version 1.0.0 RC1"></a>
<a href="../../releases"><img src="https://img.shields.io/github/downloads/yarlleyzin/MKX-TAG/total?style=flat-square&labelColor=000000&color=555555&cacheSeconds=3600&label=downloads" alt="Downloads"></a>
<a href="https://github.com/yarlleyzin/MKX-TAG"><img src="https://img.shields.io/github/stars/yarlleyzin/MKX-TAG?style=flat-square&labelColor=000000&color=555555&cacheSeconds=3600&label=stars" alt="Stars"></a>
<a href="#requirements"><img src="https://img.shields.io/badge/platform-Windows_x64_%C2%B7_Steam-555555?style=flat-square&labelColor=000000" alt="Platform: Windows x64, Steam"></a>
<a href="#requirements"><img src="https://img.shields.io/badge/mode-offline_only-555555?style=flat-square&labelColor=000000" alt="Offline only"></a>
<a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-555555?style=flat-square&labelColor=000000" alt="MIT license"></a>
</p>

<p align="center">English | <a href="README.pt-BR.md">Português</a></p>

<p align="center"><a href="https://github.com/user-attachments/assets/87bac18b-e665-4762-abc5-6b6560991b4e"><img src="docs/images/trailer.png" alt="Watch the trailer" width="720"></a><br><sub>Click to watch the trailer: 54 seconds of real gameplay.</sub></p>

MKX TAG adds **Tag Team** right below **Single Fight** in the menu. Pick your team, swap fighters mid-fight, call your partner for an assist, or cut a hit with a Tag Cancel and let them finish the combo. In Single Fight you still play the original game.

It is a free fan mod. It changes no game file and uninstalls completely with one click.

> **Release candidate (RC1).** Played in full matches against the CPU. The two-player mode and Single Fight with the mod installed still need testing. [See what has been tested](#what-has-been-tested).

## See it in action
| | |
|:---:|:---:|
| <img src="docs/media/swap.gif" width="400" alt="Swap"><br>**Swap.** Bring in the other fighter mid-fight. | <img src="docs/media/assist.gif" width="400" alt="Assist"><br>**Assist.** Your partner comes in, strikes and leaves. |
| <img src="docs/media/tag-cancel.gif" width="400" alt="Tag Cancel"><br>**Tag Cancel.** Cut the hit and let your partner carry on the combo. | <img src="docs/media/xray-60fps.gif" width="400" alt="Bonus: X-Rays at 60 fps"><br>**Bonus: X-Rays at 60 fps.** This GIF runs at 18 fps; see the real thing in the trailer. |
| <img src="docs/images/menu.jpg" width="400" alt="Tag Team in the game menu"><br>Tag Team ("Luta em Duplas") in the game menu | <img src="docs/images/team-panel.jpg" width="400" alt="Picking the partner, skin and variation"><br>Picking the partner, skin and variation |
| <img src="docs/images/hud.jpg" width="400" alt="Two health bars and the assist-ready sign"><br>Two health bars and the assist-ready sign | <img src="docs/images/three-fighters.jpg" width="400" alt="Three fighters on screen during an assist"><br>Three fighters on screen during an assist |

<p align="center"><sub>All recorded in 1.0.0 RC1, against the CPU. The game is running in Portuguese.</sub></p>

## Features
| | |
|---|---|
| **In the game menu** | Tag Team for one player against the CPU and for two players on the same PC |
| **Four fighters** | Each with their own skin, variation and health bar |
| **Swap** | Change fighters mid-fight. When one falls, the partner comes in |
| **Assist** | Your partner comes in, strikes and leaves. 33 characters |
| **Tag Cancel** | Cut the hit and carry on the combo with your partner |
| **CPU teams** | The CPU also swaps, calls assists and follows the game difficulty |
| **Native HUD** | Two bars per team, built from the game's own interface |
| **Bonus: 60 fps** | X-Rays and Fatalities at [60 real frames](#bonus-x-rays-at-60-fps) |

## Requirements
- Mortal Kombat XL on **Steam**, `MK10.exe` build **5780873**
- 64-bit Windows 10 or 11
- Steam in **offline mode**. The mod is for local play only

On any other game version the installer refuses to continue and the mod turns itself off.

## Install
<p align="center"><img src="docs/images/setup.png" alt="MKX TAG installer window" width="640"></p>

1. Download the ZIP from the [Releases](../../releases) page, extract it and close the game.
2. Open **`MKX-TAG-Setup.exe`** and click **Install**.
3. Set Steam to offline mode, start the game and pick **Tag Team**.

> [!IMPORTANT]
> **Antivirus notice: likely false positive.** Microsoft Defender and a few other antivirus tools may flag the installer or `MKXTag.asi`. The files are not digitally signed and the mod hooks into the memory of the game, which tends to trigger automatic detection. The vendors have not confirmed the false positive yet. All the code is here for you to check. Download only from this page, compare the SHA-256 in the Release and, if in doubt, do not install it.

The installer finds the game in any Steam library, checks the version, looks for conflicts and backs up your saves before it touches anything. If something fails halfway, it undoes everything.

**Uninstall:** open the same program and click **Remove**. To go back to an earlier version of the mod, use **Previous version**.

<details><summary>Manual install</summary>

Copy `MKXTag.asi`, `MKXTag.ini` and `dinput8.dll` from the `mod` folder of the ZIP to the `MK10.exe` folder (`steamapps/common/MK10/Binaries/Retail`). To remove, delete `MKXTag*` and `dinput8.dll`.

The command line options of the installer are in [COMMANDS](docs/COMMANDS.md).

</details>

## Controls
| | P1 keyboard | P2 keyboard | Controller |
|---|---|---|---|
| Swap fighter | F6 | F7 | R3 |
| Call assist | F8 | F9 | L3 |
| Tag Cancel | F6 right after a hit | F7 right after a hit | R3 right after a hit |
| Reopen the team panel | F6 | F7 | R3 |

In the panel: D-pad to choose, A or R3 to confirm, B to cancel. Every key can be changed in `MKXTag.ini`.

## How it works
1. In **Single Player** or **Versus**, pick **Tag Team**.
2. Pick the lead fighter on the normal character screen. The panel for your partner opens by itself.
3. Fight. The top health bar belongs to the fighter on screen, the thin one below to the partner.

**Swap** on the ground, when you are not being hit. There is a short wait between swaps, and a defeated fighter does not return in the same round.

**Assist:** the partner appears, does one special move and leaves, while you keep control. It takes 8 seconds to recharge. An assist never lands the final blow, so Finish Him stays yours.

**Tag Cancel:** land a hit and swap within a third of a second. The move is cut, the opponent stays in hitstun for a moment and your partner keeps the combo going. One swap per combo, with the game's own damage scaling.

Going back to the menu clears the mode. The full guide, with the assist move of every character, is in the [manual](docs/MANUAL.md).

## Bonus: X-Rays at 60 fps
In the original game, X-Rays and Fatalities run at 30 frames per second. In Tag Team, the mod draws them at **60 real frames**, at the same speed and with no frame generation. In an X-Ray recorded in 1.0.0 RC1, all 360 frames checked over 6 seconds were different.

It is an extra, not a requirement. You control it with the `XRay60` line in `MKXTag.ini`:

| Value | Effect |
|---|---|
| `0` | Off, as in the original |
| `1` | Tag Team only (default) |
| `2` | Every offline mode |

## What has been tested
Played against the CPU in 1.0.0 RC1: menu, team panel, HUD, swaps, assists, Tag Cancel, partner entry, Finish Him, Fatality and X-Rays at 60 fps. **Still to test:** two players, Single Fight with the mod installed, rematch and most assists.

<details><summary>Full table and performance</summary>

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

</details>

## Known limitations
- When Ermac enters a fight, a green trail can stretch across the screen for about half a second.
- Only the Steam build listed above. Local and offline only.
- Not compatible with MKXHook, which changes the same spot of the game.
- HUD and team panel texts are in Portuguese in this version.
- Ferra/Torr has an assist only in the Lackey variation.
- Close-range assists can miss if the opponent is far away.
- Small hitches (under 0.1 s) were measured around some swaps.
- Moves pinned on screen from the pause menu may cover the partner's name.

## FAQ
**Does it work online?** No, and it never will. Use it with Steam in offline mode.

**Does it unlock characters, skins or DLC?** No. The panel lists only what you own.

**Does it change my saves or achievements?** The mod never writes to your saves. The installer makes a backup anyway.

**Is Single Fight really the original?** Yes. In Single Fight the mod shows no panel, reads no keys, loads no partner and draws no HUD.

**The Tag Team option is not in the menu.** The mod leaves the menu alone if it is not exactly what it expects. Send the log. Meanwhile, `NativeMenu=0` in `MKXTag.ini` lets you pick the mode in the character screen panel.

**Can I play 2 vs 1?** Yes, with `Mode=2v1` in `MKXTag.ini`.

**Can I use it with other mods?** The installer tells you when it finds one and asks if you want to continue. MKX TAG was not tested with other mods and does not work with MKXHook.

**Windows or my antivirus warned me. What now?** See the [antivirus notice](#install). SmartScreen may also say the app is not recognized, because it has no digital signature. The mod does not use the internet, change the registry or access other programs. If you prefer, [build it yourself](#building-from-source).

## Enjoying the mod?
Leave a star: click the button and then **Star**, at the top of the page. It helps other players find the project.

<p align="center"><a href="https://github.com/yarlleyzin/MKX-TAG"><img src="https://img.shields.io/badge/LEAVE_A-STAR-555555?style=for-the-badge&logo=github&logoColor=white&labelColor=000000" alt="Leave a star on GitHub" height="42"></a></p>

## Reporting bugs
1. Close the game and copy `MKXTag.log` from the `MK10.exe` folder **before** starting it again. It is recreated every time.
2. Open an issue with the bug report template.
3. Say which mode and which four fighters you used, and whether you can repeat it.

Never attach game files or saves.

## Building from source
You need Visual Studio 2022 Build Tools (C++ x64). Run `src/build.bat`: it creates `dist/MKXTag.asi` and installs nothing. `instalador/build.ps1` then builds `MKX-TAG-Setup.exe`. The tools in `tools/` read your own copy of the game and are not needed to build. See [CONTRIBUTING.md](CONTRIBUTING.md).

## Credits and dependencies
| Component | Author | License | Use |
|---|---|---|---|
| [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) x64 v10.1.4 | ThirteenAG | MIT | `dinput8.dll`, unmodified |

The plugin itself uses only Windows libraries. Details in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## License
This project's own code is under the [MIT License](LICENSE). It does not cover Mortal Kombat names, logos or symbols, or any game file. Ultimate ASI Loader keeps its own MIT license.

## Unofficial project
MKX TAG is a fan project, not affiliated with, endorsed by or supported by Warner Bros. Games, NetherRealm Studios or Valve. Mortal Kombat and related names are trademarks of their owners and are used here only to say which game the mod is for. This repository contains no game files. You need your own copy of the game.
