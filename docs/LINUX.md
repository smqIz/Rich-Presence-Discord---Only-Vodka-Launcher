# Linux — Wine / Proton

The portable Windows executable uses the same presence engine on Wine or Proton and communicates directly with the native Discord desktop client or arRPC through a Unix domain socket. Wine automatically opens a lightweight Win32 preferences window, avoiding the WebView2 runtime requirement. This package is intended for compatible Windows game runners running through Wine. Native Linux launchers without a Windows game process are outside the current game detection path.

1. Download and extract `DiscordPresence-Linux-Wine.zip`.
2. With the game closed, place `DiscordPresenceData.asi` in the active runner's mods directory. A compatible ViceHook installation and loader are required. Preserve your existing mods and loader.
3. Open Discord desktop, or Vesktop with arRPC enabled. Run `WINEPREFIX=/path/to/your/prefix wine /path/to/DiscordPresence.exe`, using the same Wine prefix as the game. With Proton, start the executable through the same prefix and runner's Wine/Proton version.
4. Choose additional checkboxes if desired. The three new fields are off by default. Launch the game normally.

Remove the copied `DiscordPresenceData.asi` and extracted application files if you no longer want the project. Leave other mods and ViceHook in place if used by other software. Save files and game data are independent of this package.

## Validation and limitations

The automated Wine test exercises the Discord handshake against a local simulated socket. Compatibility with a real game session requires a supported game build, compatible loader and the same Wine prefix. Full gameplay and visual Discord verification on a Linux host is still required. The Windows MSI is the standard Windows installation path.

