<div align="center">

<img src="art/gta-vi.png" width="116" alt="GTA VI emblem">

# GTA VI Discord Rich Presence

**Bring your Leonida adventures to your Discord profile.**

Activities, locations, characters and wanted stars from available game data.

[![Windows](https://img.shields.io/badge/Windows-x64-5367CE?style=flat-square&logo=windows&logoColor=white)](https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases)
[![Languages](https://img.shields.io/badge/Languages-25-9B72CF?style=flat-square)](#features)
[![Build](https://img.shields.io/github/actions/workflow/status/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/build.yml?branch=main&style=flat-square&label=Build)](https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/actions/workflows/build.yml?query=branch%3Amain)

[**Explore releases**](https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases) · [Preview](#presence-preview) · [English](README.md) · [Français](README.fr.md)

[☕ Support the project on Ko-fi](https://ko-fi.com/smqked_) · Donations are optional.

</div>

## Presence preview

| Jason | Lucia |
|:---:|:---:|
| <img src="art/jason.png" width="112" alt="Jason portrait"> | <img src="art/lucia.png" width="112" alt="Lucia portrait"> |
| Vice City · On foot | Vice City · In car |
| ★★★ · 12:12 | ★★ · 17:49 |

Jason and Lucia appear as small portraits beside the VI logo. Their names are omitted from the activity text to save space. Illustrative layouts. Actual fields depend on the data supplied by the game module and Discord’s display.

Mission titles for build 1.0.2.1 use the [VISE](https://github.com/letilav0/VISE) research and table, via VI-Presence. See the [MIT license](docs/VISE-LICENSE.txt). Live in-game validation is still required.

## Get started

1. Download `DiscordPresence-Setup.msi` from the latest release.
2. Close the game and run the setup. Choose your presence language or leave it on automatic.
3. Keep Discord desktop running with activity sharing enabled. Start the game using your usual launcher.

Setup searches running applications and Windows shortcuts for recognized launchers. Choose a detected launcher or locate its folder if needed. The setup creates the `mods` folder when needed and preserves unrelated files. Use the launcher configuration button in the app to add another launcher later. No Discord developer account or personal application ID is required.

The installer accounts for documented layouts such as Nerr's `runtime\mods`, SHADDER's `engine\mods` and Darner's `DARNER_HOME` when available. A compatible loader and game build are still required for detailed activity. See [launcher notes](docs/LAUNCHERS.md).

Setup creates a desktop shortcut to the installed app. The app starts in the background at Windows sign-in. Open **Discord Presence** from the Start menu to view its status or change preferences.

## Features

| Included | Coverage |
|---|---|
| Languages | 25 interface and presence languages |
| Location index | 3,059 community points and 10 estimated districts |
| Named roads | 908 community road features, 2,925 line segments |
| Preview scenarios | 8 illustrated activities and menu states |
| Presence settings | 12 visibility switches, up to 4,096 theoretical combinations |

Some combinations depend on available game data. District boundaries are approximate and the index does not cover every interior or street.

- Automatic detection of recognized game executables and Windows game titles, independent of the launcher.
- Nearby places and sectors from 3,059 community map points. Estimated nearby road names are available from OpenGTAMap. Coordinates appear when no nearby place is known.
- Character portraits for Jason and Lucia, wanted stars, activity, vehicle, mission and clock when supplied by a compatible game-data source.
- Menu, map, loading and pause labels when the source reports those states.
- 25 language options, with automatic game-language detection with Windows fallback and a selection in setup or the desktop app. Changes are applied automatically to the next presence update.
- Optional card settings and custom text templates, plus an automatic GitHub release check and an update button.

## Compatibility

GTA VI Discord Rich Presence is launcher-independent. The desktop app recognizes multiple executable names and GTA VI product metadata. Compatible ViceHook loaders can include LARP, Darner and VIctory. The included game-data module targets Xbox Series build **1.0.2.1** running on PC. Other builds need a compatible data provider, and universal support has not been verified. Map-tab detection, mission names, vehicle names and other details depend on the provider; the included module does not supply all of them.

The map uses proximity estimates, not building boundaries. A point nearby does not prove the player entered a building. The included hook is for offline story mode. Close the game before installing or updating its module. Compatibility and live behaviour can vary with the game and launcher.

## Updates

The app checks the latest public GitHub release on startup, at most once every six hours. **Update** checks again and asks before installing. The downloaded setup is checked against the SHA-256 digest provided by GitHub. This is a checksum, not a publisher signature. A release must have a version tag such as `v2.2.0` and an asset named `DiscordPresence-Setup.msi`.

## Customization

The default card is automatic. In the app, choose the complete or essential profile and optionally edit the two text lines. Available placeholders are `{activity}`, `{location}`, `{coordinates}`, `{character}`, `{stars}`, `{vehicle}`, `{mission}`, `{time}`, `{weather}`, `{session}`, `{details}` and `{state}`.

## Build from source

Install Visual Studio C++ x64 Build Tools and .NET Framework 4.8. The desktop build downloads and verifies the WebView2 SDK. WebView2 Runtime is required to run the interface.

```powershell
.\scripts\build-windows.ps1
.\scripts\build-game-module.ps1 -Sdk <path-to-ViceHook-0.9.0-SDK>
# Copy DiscordPresenceData.asi from .build into your desktop build directory
.\scripts\build-setup.ps1 -ViceHookRelease <path-to-extracted-ViceHook-release> -ViceHookLoader <path-to-extracted-ViceHook-loader>
```

See [data and attribution](docs/MAP-DATA.md), [OpenGTAMap road data and ODbL](docs/OPENGTAMAP.md), [artwork](docs/ARTWORK.md) and [third-party notices](docs/THIRD-PARTY.md).

## Credits

Map data comes from [GTA VI Landmarks Data](https://map.gtadb.org), [GTA6Help](https://gta6help.com/map/data/) and [GTAVIMap](https://jeanropke.github.io/GTAVIMap/). [ViceHook](https://github.com/0x000NULL/vicehook) provides the game scripting SDK. [VI-Presence](https://github.com/IkBrian/VI-Presence) and [Leonida Presence](https://github.com/erdemcisse/leonida-presence) informed the feature review. See notices for attribution and rights.

Community project, independent of Rockstar Games and Discord. GTA and associated artwork belong to their respective owners. Original project code is provided under the [MIT license](LICENSE-desktop.txt).

## Language and launcher compatibility

Auto uses the language reported by a fresh compatible game module, then Windows if unavailable. A manual selection overrides both. The game language ID mapping is based on the documented GTA language order and needs live validation for each language. The included module targets Xbox Series build 1.0.2.1 under compatible ViceHook loaders, including LARP. Other game builds require a compatible provider. Launcher settings only affect presence if the game actually reports that language.
