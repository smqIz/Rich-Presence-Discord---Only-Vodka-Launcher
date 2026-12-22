# Changelog

## 3.1.1 · Independent activity and weather preferences

- Add default-on, independent Walking and Swimming controls. Existing activity visibility is migrated; the original Discord labels and icons are retained.
- Fix native WebView preference validation to accept the shared supported bitmask, including both new controls.
- Separate the clock and weather preferences in the automatic card and custom lines. The default combined emoji and clock presentation is retained.
- Test all eight activity preference combinations, all four time/weather combinations, repeated persistence, and invalid flags.

## 3.1.0 · Fully customizable presence

- Separate district, city, place, character name, vehicle type and vehicle model choices. District and city remain enabled by default; place, character name and vehicle model start off. Existing settings migrate automatically.
- Recognize 325 vehicle display labels from checked 64-bit model keys, with unknown names omitted. Refine 45 exact model classifications, including trucks, kick scooters, buses, motor scooters, jet skis and other special vehicle types.
- Remove automatic Windows startup and the owned legacy Startup shortcut.
- Extend launcher discovery and recognize documented Ravana mod paths. Preserve existing loaders and unknown files.
- Add security documentation, SHA-256 verification and GitHub build provenance attestations.
- Remove the demonstration gallery while keeping the live preview.

- Add independent, opt-in money, saved progression and speed fields with preference migration and automatic saving.
- Recognize 168 weather identifiers using the existing compact clock emoji display. Live Tequila testing confirmed the money, saved progression, and vehicle-speed feed and the user confirmed Discord rendering.

- Add a dedicated Windows Installer uninstaller, shipped both inside the MSI and as a separate download. Remove owned module files and app-generated settings and cache while preserving unrelated files and shared loaders.
- Restore 🏊 on the existing swimming label, with unchanged native detection and layout.
- Support a validated standalone activity field and localized first-line rendering for nine activity identifiers. The game-side detectors remain under investigation until backed by runtime evidence. See [activity validation](docs/ACTIVITIES.md).
- Add Windows installer removal checks and simulated activity transitions, including rejection of unconfirmed states.

## 3.0.2 · Compact activity icons

- Restore the walking icon and vehicle-type icons in the localized Discord card.
- Show high wanted levels as `5★` and `6★` in the automatic card to leave more room for the clock. Levels 1–4 retain individual stars.
- Preserve the vehicle-only labels, launcher support and location corrections introduced in 3.0.1.
- Recognize the exact 3.0.1 game module during upgrades.

## 3.0.1 · Vehicle types and launcher compatibility

- Recognize 329 full-width vehicle keys and 327 known vehicle categories. Use compact localized category labels, with generic fallback and no model names.
- Keep district and city indoors and outdoors. Resolve hierarchical map descriptions from the last non-duplicate non-street area and remove duplicate city names, including Washington Beach and Little Cuba cases.
- Recognize Tequila's portable and custom configured engine paths and detect more launcher families. Improve selection of custom folders and documented loader locations.
- Migrate recognized legacy presence modules and preserve unknown files.
- Preserve the existing menu, mission, portrait, wanted, clock, session, language and update handling. Gym exercises were investigated live but the signal was not reliable and is deferred.
- Verify the packaged Windows installer, native and desktop tests, and launcher selection fixtures through the Windows workflow.

## 3.0.0 · Major update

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

- Launcher selection now displays the name, compatibility and full path in a single-choice list. Browse to an executable or folder, refresh detection, or continue with general presence. Detection covers saved paths, shortcuts, installed applications and bounded searches for portable launchers.
- The Windows workflow installs the MSI, verifies the desktop shortcut and installed executables, synchronizes a test provider, checks the local interior catalogue and confirms removal preserves unrelated files.

Use Windows x64, WebView2 Runtime, .NET Framework 4.8 and Discord desktop. Close the game before updating. Detailed telemetry requires a compatible provider. The included module targets build 1.0.2.1. No universal launcher or mission coverage is claimed.

### Verification

Automated checks cover card composition, repeated pause/resume, mission fallback, invalid feed data, coordinates, language selection, vehicle labels, wanted stars, packaging and updater simulation. See [the Windows workflow](.github/workflows/build.yml) for pinned dependencies, build steps and checksums.

The release MSI passed a clean installation, provider synchronization and removal on Windows CI. The same MSI was installed on the developer's Windows PC, verified against the package hash and tested with the game running. Repeated menu transitions, background suspension, Y Hotel and returning to the district were confirmed on Discord.

The precise public refresh interval, all mission names, all interiors, other game builds and performance under other hardware configurations remain dependent on the environment. The user confirmed improved response time during gameplay; Discord's delivery timing can still vary. One startup sample exceeded five milliseconds in the module, so universal FPS or VRAM improvements are not claimed.
