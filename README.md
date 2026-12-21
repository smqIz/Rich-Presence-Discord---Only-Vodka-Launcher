<p align="center"><img src="art/gta-vi.png" width="100" alt="GTA VI"></p>
<h1 align="center">GTA VI Discord Rich Presence</h1>
<p align="center">Your game, your Discord profile. Fully customizable Rich Presence with 19 visibility preferences.</p>
<p align="center">
  <a href="https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases/latest/download/DiscordPresence-Setup.msi"><img alt="Download Windows x64" src="https://img.shields.io/badge/Download-Windows_x64-7154cd?style=for-the-badge"></a>
</p>
<p align="center"><a href="https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases/latest"><img alt="GitHub release" src="https://img.shields.io/github/v/release/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher?label=stable"></a> · <a href="README.fr.md">Français</a> · <a href="CHANGELOG.md">Changes</a> · <a href="https://ko-fi.com/smqked_">Ko-fi</a></p>
<p align="center"><img alt="25 presence languages" src="https://img.shields.io/badge/Presence_languages-25-7154cd"> <img alt="Windows x64" src="https://img.shields.io/badge/Platform-Windows_x64-3f536f"> <a href="https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/actions/workflows/build.yml"><img alt="Windows build and checks" src="https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/actions/workflows/build.yml/badge.svg"></a></p>

The download always points to the latest public MSI. You don't need a Discord developer account.

## On your profile

<p align="center"><img alt="19 configurable visibility options" src="https://img.shields.io/badge/Visibility_preferences-19-7154cd"> <img alt="SHA-256 and provenance" src="https://img.shields.io/badge/Downloads-SHA--256_verified-44846a"></p>

<table>
<tr><th>Free roam</th><th>Mission</th></tr>
<tr><td><img src="art/jason.png" width="58" alt="Jason"><br><b>Grand Theft Auto VI</b><br>Little Cuba, Vice City<br>🚶 On foot · ☀️ 10:56</td><td><img src="art/lucia.png" width="58" alt="Lucia"><br><b>Grand Theft Auto VI</b><br>🎯 South Leonida Real Estate<br>Vice City · ★★ · 🌙 22:14</td></tr>
</table>

Examples only. Discord controls wrapping and refresh timing. The corner portrait identifies Jason or Lucia.

## Installation

1. Close the game. Install the MSI on Windows x64 with WebView2 Runtime and .NET Framework 4.8.
2. Open Discord desktop and enable activity sharing. Start **GTA VI Discord Presence** from the desktop.
3. Choose a detected launcher or browse to its executable or folder. A single compatible launcher can be selected automatically. Then start the game normally.
4. To switch launchers later, use **Configure another launcher** in the app.

## Uninstall

Run **Uninstall Discord Presence** from the Start menu or use `DiscordPresence-Uninstall.exe` from the release. [Removal instructions](docs/UNINSTALL.md).

## What the game can report

| Signal | What appears |
|---|---|
| Position | Estimated district and city, indoors or outdoors. Street names and repeated city names are omitted where recognized. |
| Activity | Walking and recognized vehicle types have a compact icon and label, including car, motorcycle, bicycle, quad, helicopter, airplane and boat. Swimming is displayed as 🏊 Swimming. Unknown categories use a generic vehicle label. |
| Character | Jason or Lucia in the corner portrait when the supplied character is recognized. |
| Wanted level | Up to six wanted levels. Levels 5 and 6 use `5★` and `6★` in the automatic card. |
| Mission | A recognized title when the module reports an active mission. A nearby marker is insufficient. |
| Time | The game clock and the Discord session timer are separate. Sun and moon indicate time of day. |
| Pause | Loading or menu when reported. Some loaders only provide input events and can miss transitions. |
| Weather and session | Displayed when provided by a compatible source. |

The Windows app supports 25 presence languages, configurable fields, a system tray mode, and GitHub release notifications. Settings and compatible launcher choices are retained across updates.

The bundled module targets build 1.0.2.1 with a compatible ViceHook loader. Detection alone cannot supply detailed data. If details are missing, check the selected folder and feed status, then restart the game after installing the module.

[Launcher guide](docs/LAUNCHERS.md) · [Build & tests](.github/workflows/build.yml) · [Issues](https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/issues)

## Credits

[MIT](LICENSE-desktop.txt) · [ViceHook](docs/VICEHOOK-LICENSE.txt) · [VISE](docs/VISE-LICENSE.txt) via [VI-Presence](https://github.com/IkBrian/VI-Presence) · [Leonida Presence](https://github.com/erdemcisse/leonida-presence) · [GTA VI Landmarks Data](https://map.gtadb.org) · [GTA6Help](https://gta6help.com/map/data/) · [GTAVIMap](https://jeanropke.github.io/GTAVIMap/) · [Map data](docs/MAP-DATA.md) · [Vehicle recognition](docs/VEHICLES.md) · [Activity research and provider contract](docs/ACTIVITIES.md) · [© OpenGTAMap contributors](docs/OPENGTAMAP.md) · [Artwork](docs/ARTWORK.md) · [Third-party notices](docs/THIRD-PARTY.md)

Unofficial community project, independent of Rockstar Games and Discord.

## Make it yours

Choose exactly which game information your friends see. All choices save automatically with a restore-defaults button.

| Enabled by default | Optional, off by default |
|---|---|
| District and city, vehicle type, character portrait, missions, wanted stars, activity, game clock, weather and session timer | Place, character name, vehicle model, money (cash, bank and carried), saved completion and vehicle speed |

Use the separate checkbox for each item or arrange your own two lines. Windows sign-in does not start the app automatically. [Data sources and limitations](docs/OPTIONAL-DATA.md) · [Launcher compatibility](docs/LAUNCHERS.md) · [Security and antivirus reporting](SECURITY.md).
