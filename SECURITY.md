# Security and antivirus reports

## How to verify a download

- Download from this repository's [official release](https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases/latest).
- Compare the attached SHA-256 with `Get-FileHash .\DiscordPresence-Setup.msi -Algorithm SHA256` or the uninstaller's corresponding file.
- GitHub Actions builds and tests the source, checks pinned dependency hashes, and generates provenance attestations for the installer and uninstaller. Verify with `gh attestation verify DiscordPresence-Setup.msi --repo smqIz/Rich-Presence-Discord---Only-Vodka-Launcher`.

The Windows binaries are not currently Authenticode-signed. An attestation establishes build provenance and integrity; it is not an antivirus verdict.

## Why a security product might report it

The installer contains a native ASI plugin and a ViceHook DLL/loader. The plugin runs inside a compatible game process, reads its local game state, and writes a local status document. The desktop app uses Discord's local IPC connection. Game modules, the loader and unsigned installers can resemble behavior that security products classify heuristically. An individual detection must still be investigated with the exact file hash and detection name. A flag is not assumed to be a false positive, and this project makes no guarantee of zero detections.

The automatic updater checks GitHub's published release, validates the HTTPS download location and GitHub's SHA-256 digest, and only installs after the user accepts. Automatic launch on Windows sign-in is disabled in this release. Money, vehicle model, speed, story progress, character name and place are opt-in presentation fields. The desktop app requires no Discord credentials or developer account.

If the file is blocked, keep your security protection enabled and report its SHA-256, engine and detection name in an issue. Suspected incorrect detections can be submitted to the vendor, such as [Microsoft Security Intelligence](https://www.microsoft.com/en-us/wdsi/filesubmission). VirusTotal's public hash lookup may not contain a result for a new build. We publish the exact hashes so reports can be associated with the correct release.

## Français

Télécharge uniquement depuis la release officielle et compare le SHA-256 fourni. Les exécutables ne disposent pas encore de signature Authenticode; l’attestation GitHub permet de vérifier leur provenance. Le module ASI et son chargeur ViceHook fonctionnent dans le processus du jeu, ce qui peut déclencher certaines détections heuristiques. Chaque signalement doit être examiné avec son empreinte et le nom de la détection. Conserve tes protections actives et signale tout résultat suspect. Les mises à jour sont téléchargées depuis GitHub et leur empreinte est vérifiée avant installation.

