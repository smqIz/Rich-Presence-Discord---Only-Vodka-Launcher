## GTA VI Discord Rich Presence 3.0.1

### What’s new

- Compact vehicle-type detection based on a 64-bit model identity, with 329 known keys and generic fallback for unidentified vehicles. Model names are omitted.
- Cleaner district and city names, including removal of duplicate trailing city names and recognized street suffixes.
- A single location layout indoors and outdoors.
- Improved launcher discovery and manual selection, including Tequila's configured engine path and the documented Ocean Drive, MiniXS and SHADDER layouts.
- Migration of recognized older presence modules while preserving unrelated mods and unknown files.
- Existing portraits, wanted stars, mission titles, menu/loading states, session timer, language settings and GitHub update notifications are retained.

### Installation

Download `DiscordPresence-Setup.msi`, close GTA VI, run the installer, choose your launcher and restart the game with Discord desktop open. No Discord developer account is required.

The bundled module targets Xbox Series game build 1.0.2.1 with a compatible loader. Detailed activity depends on the game data available. Workout and additional minigame detection are still under investigation.

Verify the installer using the attached SHA-256 file. See [the full changelog](CHANGELOG.md) for context.
