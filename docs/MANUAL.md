# MKX TAG 1.0.0 RC1

**2 vs 2 tag** for **local Versus** in Mortal Kombat XL (Steam), picked from the game's own menu:

- **Single Fight**: the original game, untouched by the mod.
- **Tag Team**: four fighters, two health bars per team, swaps, assists and Tag Cancel.

**This is a release candidate, not finally validated yet.** Seen in real matches with earlier versions: swaps, 2 vs 2, some assists, Tag Cancel, the partner entering after a knockout, Finish Him and rematch. In 1.0.0 RC1, Tag Team has been opened from the menu and played against the CPU. **Still to confirm in the game:** the two-player mode, Single Fight with the mod installed and most assists. Microsoft Defender may flag `MKXTag.asi`, which is not digitally signed; see the FAQ on the project page.

Free, unofficial fan mod. Not affiliated with Warner Bros. Games, NetherRealm Studios or Valve.

## Before installing
- Works only with the Steam `MK10.exe`, build 5780873. The installer refuses any other version and the mod turns itself off.
- Use Steam in **offline mode** and local modes only. Never go online with the mod installed.
- Do not use it with MKXHook: both change the same spot of the game.
- It does not unlock characters, skins or DLC, and it changes no game file.

## Install or update
1. Extract the whole ZIP, close the game and open **`MKX-TAG-Setup.exe`**.
2. Click **Install**.

It finds the game in any Steam library, checks the version, looks for conflicts, backs up your saves and the previous mod version, and only then installs. If something fails halfway, it undoes everything. Updates keep your INI changes and your saved team.

- Game not found: click **Game folder** and choose `MK10.exe`.
- Manual install: copy the three files in the `mod` folder to the `MK10.exe` folder.
- No write permission: run it as administrator.
- Backups go to `Documents\MKXTag` (`saves` and `versoes`). The mod never writes to your saves; the copy is just a safeguard.
- `dinput8.dll` is the unmodified **Ultimate ASI Loader x64 v10.1.4** by ThirteenAG (MIT license in `dinput8-LICENCA.txt`).
- The files are not digitally signed, so Windows or your antivirus may warn you. Check the hashes in `SHA256SUMS.txt`.

**Roll back to the previous version:** the **Previous version** button. **Remove everything:** the **Remove** button. By hand: delete `MKXTag*` and `dinput8.dll` from the `MK10.exe` folder. There is no game file to restore.

## Choosing the mode
| Game menu | New option | For |
|---|---|---|
| Single Player | **Tag Team**, right below Single Fight | Fighting the CPU |
| Versus | **Tag Team**, right below Single Fight | Two players on one PC |

- The team panel opens by itself on the character screen. No INI edit or special key is needed.
- A **rematch** keeps the mode and the teams. Going back to the menu clears everything.
- The option reads `LUTA EM DUPLAS` when the game is in Brazilian Portuguese and `TAG TEAM` in any other language.
- If the game's menu is not exactly what the mod expects, it is left alone: only Single Fight is there and the reason is in `MKXTag.log`. `NativeMenu=0` then brings back the 0.1.1 behavior, with the mode picked in the panel.

## Controls
| | Keyboard | Controller |
|---|---|---|
| Swap, P1 | F6 | R3 on P1's controller |
| Swap, P2 | F7 | R3 on P2's controller |
| Assist, P1 | F8 | L3 on P1's controller |
| Assist, P2 | F9 | L3 on P2's controller |

A swap needs a round in progress, your fighter on the ground, not being hit and not in an X-Ray. There is a 0.8 s delay between swaps. A defeated fighter does not return in the same round. An early press is kept for 2 s; if it cannot happen, the log says why.

## Team HUD
Each side has two health bars. The top one, the game's own, belongs to the fighter on screen. The thinner one below belongs to the partner. The partner's name and variation are shown under your fighter's name.

**Assist:** the small bar next to the stamina meter fills while the assist recharges. When it is ready, the bar flashes and `ASSIST PRONTA` (assist ready) pulses three times. `TAG CANCEL` and team hits (`ACERTOS EM DUPLA`) use the same spot.

**Knockout:** the defeated fighter's bar goes dark, shows `NOCAUTE` (knocked out) and loses its assist indicator until the next round.

The HUD is built from pieces of the game's own interface, and its texts are in Portuguese in this version. Others: `ATACANDO` attacking, `SEM ASSIST` no assist. In Tag Team the original icon, names and stamina meter move down slightly to make room. Single Fight is unchanged.

- `HudGap` in `MKXTag.ini` changes the space between the bars (0 to 9).
- `Hud=0` turns off only the HUD. If it fails, it turns itself off and tag keeps working; the reason is in `MKXTag.log`.
- Moves pinned on screen from the pause menu may cover the partner's name.

## Choosing teams
In Tag Team, each player's panel opens by itself on the character screen. To change it later, press **R3** (or F6 for P1, F7 for P2). Up and down pick the row (partner, skin, variation), left and right change it, A or R3 confirms, B cancels.

- The lead fighter, skin and variation stay on the game's normal screen. Only fighters and skins you own are listed.
- For 2 vs 1, use `Mode=2v1` in the INI.
- Against the **CPU**, P1's panel gets a team row to build the CPU's team too.
- The last confirmed team is remembered in `MKXTag_duplas.ini`. `RememberTeams=0` turns that off.

## Assists
Press F8, F9 or L3: the partner appears behind your fighter, does one special move and leaves. You keep control of your fighter.

- Each team has its own 8 s cooldown (`AssistCooldownTicks`). A defeated partner cannot help.
- **An assist never lands the final blow** on the last opponent, so Finish Him stays yours.
- `Assists=0` turns off assists only.

| Character | INI name | Move (the second is used if the first is missing) |
|---|---|---|
| Scorpion | `Scorpion` | Teleport; with variation 2 (`Scorpion2`), Fireball |
| Sub-Zero | `SubZero` | IceBall, Slide |
| Reptile | `Reptile` | Acidspit, Slide |
| Raiden | `Raiden` | ShockProjectile |
| Liu Kang | `LiuKang` | LKFireball, FlyingSidekick |
| Kung Lao | `KungLao` | HatToss, Spin |
| Johnny Cage | `JohnnyCage` | HighProjectile, ShadowKick |
| Cassie Cage | `CageJr` | GunShot |
| Sonya | `Sonya` | Projectile |
| Jax | `Jax` | Projectile, DashPunch |
| Kano | `Kano` | BladeThrow |
| Mileena | `Mileena` | SaiShot |
| Kitana | `Kitana` | FanToss |
| Ermac | `Ermac` | BurstShot |
| Quan Chi | `QuanChi` | SkullThrow |
| Tremor | `Tremor` | Projectile |
| Jason | `Jason` | Closeline |
| Alien | `Alien` | TailFlip |
| Kotal Kahn | `Aztec` | SunStone |
| Bo' Rai Cho | `BoRaiChoDLC` | GasBlast, TumbleKicks |
| Goro | `Goro` | FistBall |
| Jacqui | `JaxJr` | ChargeCutter, LeapAttack |
| Takeda | `KenshiJr` | TornadoKick |
| Kenshi | `Kenshi` | SpinningTornado |
| Kung Jin | `KungLaoJr` | StraightShot, FlyKick |
| D'Vorah | `LadyBug` | BugShot, OvipositorRush |
| Leatherface | `LeatherFace` | ChainSpin, LowSweep |
| Erron Black | `Nomad` | Grenade, Slide |
| Predator | `Predator` | DiscThrow |
| Shinnok | `Shinnok` | AmuletProjectile |
| Tanya | `TanyaDLC` | LowDrill, OverheadFlip |
| Triborg | `Triborg` | IceBall, Slide; Sektor (`Triborg1`) Missile, Cyrax (`Triborg2`) Bomb, Smoke (`Triborg3`) SmokeBomb |
| Ferra/Torr | `MasterMale3` | Lackey variation only: BowlGirlTrait, GirlTossTrait |

In the other two variations Ferra/Torr has no assist: their ground specials all involve Ferra, who is tied to the lead fighter. To change a move, write it in `[AssistMoves]` in the INI, for example `SubZero=Slide`. `SubZero=0` removes that assist.

## Tag Cancel
Land a hit and press swap: the move is cut, the partner comes in right behind and you continue the combo.

- Needs a **real hit**, up to 20 ticks (0.33 s) earlier. It does not work on block, on a miss, in the air, in throws or in X-Rays.
- One swap per combo (`ComboSwapLimit`). Damage and scaling are the game's own.
- `TagCancel=0` turns it off.

## CPU
The CPU uses the same tools with the same limits as you, and follows the game's difficulty setting. `CpuSwap`, `CpuAssist` and `CpuTagCancel` turn each part off.

## If something goes wrong
Change **one** option at a time in `MKXTag.ini`, with the game closed:

| Problem | Option |
|---|---|
| Menu option, or an error in the menu | `NativeMenu=0` |
| Odd HUD or an error when a match starts | `Hud=0` |
| Team panel | `TeamSelect=0` |
| Combo or mid-move swap | `TagCancel=0` |
| Assists | `Assists=0` |
| CPU | `CpuSwap=0`, `CpuAssist=0`, `CpuTagCancel=0` |
| 2 vs 2 does not load | `MirrorPrimaryAssets=0`, then `Mode=2v1` |
| Stutter in cinematics | `XRay60=0` |
| Everything | `Enabled=0` |

`XRay60=1` (default) draws X-Rays and Fatalities at a real 60 fps in Tag Team only; `2` does it in every offline mode.

## Reporting a problem
1. Close the game and copy `MKXTag.log` from the `MK10.exe` folder **before** starting it again: it is recreated every time.
2. Say what happened, in which mode, who the four fighters were and whether you can repeat it.
3. List your INI changes and any other mods. A screenshot or video helps.

Do not send saves or game files.
