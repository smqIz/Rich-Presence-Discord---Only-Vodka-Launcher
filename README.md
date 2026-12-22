<p align="center"><img src="art/gta-vi.png" width="100" alt="GTA VI"></p>
<h1 align="center">GTA VI Discord Rich Presence</h1>
<p align="center">Your game, your Discord profile. Fully customizable Rich Presence with 21 visibility preferences.</p>
<p align="center">
  <a href="https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases/latest/download/DiscordPresence-Setup.msi"><img alt="Download Windows x64" src="https://img.shields.io/badge/Download-Windows_x64-7154cd?style=for-the-badge"></a>
</p>
<p align="center"><a href="https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases/latest"><img alt="GitHub release" src="https://img.shields.io/github/v/release/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher?label=stable"></a> · <a href="README.fr.md">Français</a> · <a href="CHANGELOG.md">Changes</a> · <a href="https://ko-fi.com/smqked_">Ko-fi</a></p>
<p align="center"><img alt="25 presence languages" src="https://img.shields.io/badge/Presence_languages-25-7154cd"> <img alt="Windows x64" src="https://img.shields.io/badge/Platform-Windows_x64-3f536f"> <a href="https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/actions/workflows/build.yml"><img alt="Windows build and checks" src="https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/actions/workflows/build.yml/badge.svg"></a></p>

The download always points to the latest public MSI. You don't need a Discord developer account.

## On your profile

<p align="center"><img alt="21 configurable visibility options" src="https://img.shields.io/badge/Visibility_preferences-21-7154cd"> <img alt="SHA-256 and provenance" src="https://img.shields.io/badge/Downloads-SHA--256_verified-44846a"></p>

<table>
<tr><th>Free roam</th><th>Mission</th></tr>
<tr><td><img src="art/jason.png" width="58" alt="Jason"><br><b>Grand Theft Auto VI</b><br>Little Cuba, Vice City<br>🚶 On foot · ☀️ 10:56</td><td><img src="art/lucia.png" width="58" alt="Lucia"><br><b>Grand Theft Auto VI</b><br>🎯 South Leonida Real Estate<br>Vice City · ★★ · 🌙 22:14</td></tr>
</table>

Examples only. Discord controls wrapping and refresh timing. The corner portrait identifies Jason or Lucia.

## Make it yours

Choose exactly which game information your friends see. All choices save automatically with a restore-defaults button.

| Enabled by default | Optional, off by default |
|---|---|
| District and city, vehicle type, character portrait, missions, wanted stars, walking, swimming, activity, game clock, weather and session timer | Place, character name, vehicle model, money (cash, bank and carried), saved completion and vehicle speed |

Use the separate checkbox for each item or arrange your own two lines. Windows sign-in does not start the app automatically. [Data sources and limitations](docs/OPTIONAL-DATA.md) · [Launcher compatibility](docs/LAUNCHERS.md) · [Security and antivirus reporting](SECURITY.md).

## Installation

1. Close the game. Install the MSI on Windows x64 with WebView2 Runtime and .NET Framework 4.8.
2. Open Discord desktop and enable activity sharing. Start **GTA VI Discord Presence** from the desktop.
3. Choose a detected launcher or browse to its executable or folder. A single compatible launcher can be selected automatically. Then start the game normally.
4. To switch launchers later, use **Configure another launcher** in the app.

## Launchers and builds

**Windows x64 · Detailed telemetry on the 1.0.2.1 game build with a compatible ViceHook loader.**

| Launcher / layer | Compatibility status |
|---|---|
| Tequila | Live-tested Rich Presence in 3.1.0 development, including money, saved progression and vehicle speed. |
| VODKA, LARP (including GIMZZY / GIMMZY) | Live-tested with earlier stable versions; existing compatible configuration retained. |
| Nerr, SHADDER, Darner, VIctory, FoxHound, Ocean Drive, MiniXS, Ravana | Documented mod-loading layouts supported by the installer. Detailed game data requires the supported build and loader; individual live checks are pending. |
| Americas Launcher, Project ReVIve, Tequesta, NVIctory, Port Gellhorn, Sixth Star, VictoryX, MiniVI, VIvidia, VIctibard, Kestrel, Linkoarts, Sixmoon, Vesper, Jaxe and other discovered runners | Discoverable or manually selectable; compatible mod loading must be verified before installing the game module. |

Custom installation paths are supported. Other game builds can use basic presence when detected. See the [launcher guide](docs/LAUNCHERS.md) for layouts and prerequisites.

## Uninstall

Run **Uninstall Discord Presence** from the Start menu or use `DiscordPresence-Uninstall.exe` from the release. [Removal instructions](docs/UNINSTALL.md).

## What the game can report

| Signal | What appears |
|---|---|
| Position | Estimated district and city, indoors or outdoors. District and city are separate default options. The optional Place field uses the same named-location lookup as the app. |
| Activity | Walking and recognized vehicle types have a compact icon and label, including cars, trucks, buses, kick scooters, motorcycles, bicycles, quads, helicopters, airplanes, jet skis and boats. Swimming is displayed as 🏊 Swimming. Unknown categories use a generic vehicle label. |
| Character | Jason or Lucia in the corner portrait when the supplied character is recognized. |
| Wanted level | Up to six wanted levels. Levels 5 and 6 use `5★` and `6★` in the automatic card. |
| Mission | A recognized title when the module reports an active mission. A nearby marker is insufficient. |
| Time | The game clock and the Discord session timer are separate. Compact icons represent recognized weather, with the original time-of-day fallback. |
| Pause | Loading or menu when reported. Some loaders only provide input events and can miss transitions. |
| Weather and session | Displayed when provided by a compatible source. |

The Windows app supports 25 presence languages, configurable fields, a system tray mode, and GitHub release notifications. Settings and compatible launcher choices are retained across updates.

The bundled module targets build 1.0.2.1 with a compatible ViceHook loader. Detection alone cannot supply detailed data. If details are missing, check the selected folder and feed status, then restart the game after installing the module.

[Launcher guide](docs/LAUNCHERS.md) · [Build & tests](.github/workflows/build.yml) · [Issues](https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/issues)

## Credits

[MIT](LICENSE-desktop.txt) · [ViceHook](docs/VICEHOOK-LICENSE.txt) · [VISE](docs/VISE-LICENSE.txt) via [VI-Presence](https://github.com/IkBrian/VI-Presence) · [Leonida Presence](https://github.com/erdemcisse/leonida-presence) · [GTA VI Landmarks Data](https://map.gtadb.org) · [GTA6Help](https://gta6help.com/map/data/) · [GTAVIMap](https://jeanropke.github.io/GTAVIMap/) · [Map data](docs/MAP-DATA.md) · [Vehicle recognition](docs/VEHICLES.md) · [Activity research and provider contract](docs/ACTIVITIES.md) · [© OpenGTAMap contributors](docs/OPENGTAMAP.md) · [Artwork](docs/ARTWORK.md) · [Third-party notices](docs/THIRD-PARTY.md)

Unofficial community project, independent of Rockstar Games and Discord.
