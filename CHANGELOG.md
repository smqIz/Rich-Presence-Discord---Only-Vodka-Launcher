# Changelog

## 3.0.0 · Candidate

The stable download stays on the latest published MSI until gameplay validation is complete.

### Discord activity

- A single game sample supplies language, location, character, mission, activity and time for each outgoing card. This prevents a card from combining states captured on different ticks.
- Recognize loading, pause, paused, pause_menu, menu and main_menu. Hide the portrait, location and custom templates while the corresponding menu is reported. Keep the specific map label when explicitly supplied.
- Allow menu and activity changes 500 ms after the last acknowledgement. Keep a rolling budget of five outgoing activity attempts per 20 seconds, reserving three slots for gameplay changes. Clock-only updates are coalesced for at least five seconds. Unchanged cards refresh after 60 seconds. Generic loading and pause pages displaying the same card no longer cause an extra send. These are scheduling thresholds. Discord and the game can add latency.
- Keep the reported movement when an active mission has no recognized title. A confirmed title takes the first line. Keep the city during indoor missions and avoid repeating it as a district.
- Reject invalid wanted counts on automatic cards. Continue to show up to six stars when supplied.
- Receive short controller Menu presses through the ViceHook keyboard callback. Poll the controller when that callback is unavailable. Recover from an inferred pause when the player starts moving again. Input-based detection can still lose synchronization.
- Preserve the last activity for the same running game process while the game is in the background and its provider stops writing. This prevents a false loading screen while viewing Discord. Fresh telemetry overrides the retained sample.
- Resolve a confirmed interior's name hash against an independently downloaded, checksum-pinned reference catalogue containing 1,225 named identifiers for build 1.0.2.1. When the game reports a different proxy hash, match an unambiguous catalogue origin within two metres of the interior's native origin. Y Hotel's proxy identifier was verified in game. The installer manager obtains the catalogue while the game is closed. No catalogue or game assets are bundled in the MSI. Unavailable names use the generic interior label, and leaving restores the district and city. Other interior proxy matches require in-game verification.

### Reliability and resource use

- Recover a saved compatible mods folder even when the launcher is closed. Run the staged manager self-test in CI and report synchronization failures.
- Optional PRESENCE_TIMING diagnostics record send and acknowledgement timing only in the temporary folder, capped at 500 events per session.

- Size JSON input buffers to the file, with a 64 KiB limit. Reject embedded NULs, partial reads and oversized input.
- Cache area lookups at unchanged coordinates. Share telemetry between UI fields and suppress identical periodic WebView messages.
- Respect retry delays before reconnecting. Check for throttling on a fallback response and reset backoff on game exit.
- Check for the installed launcher manager before invoking module cleanup during MSI removal. A missing helper can leave a module requiring separate removal.

### Installation and support

Use Windows x64, WebView2 Runtime, .NET Framework 4.8 and Discord desktop. Close the game before updating. Detailed telemetry requires a compatible provider. The included module targets build 1.0.2.1. No universal launcher or mission coverage is claimed.

### Verification

Automated checks cover card composition, repeated pause/resume, mission fallback, invalid feed data, coordinates, language selection, vehicle labels, wanted stars, packaging and updater simulation. See [the Windows workflow](.github/workflows/build.yml) for pinned dependencies, build steps and checksums.

Release checks still required on Windows with the game running:

1. Install on a clean profile, upgrade an existing installation, then uninstall with and without the helper. Confirm shortcuts and unrelated mods survive as appropriate.
2. Check keyboard and controller pause/resume repeatedly, including submenus. Compare timestamps from game feed, Discord acknowledgement and the visible profile.
3. Enter and leave a mission, pass a marker without starting it, enter a building, change vehicle and lose wanted stars. Check both character portraits.
4. Switch languages repeatedly. Restart Discord and exit the game with the launcher open.
5. Record RAM, CPU, frame times and VRAM under identical gameplay conditions with and without the module.
