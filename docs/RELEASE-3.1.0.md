# GTA VI Discord Rich Presence 3.1.0

## Personalize your Discord presence

- 19 configurable visibility options, with automatic saving and a single restore-defaults button.
- District and city are independently selectable and both enabled by default. Place, character name, vehicle model, money, saved story completion and vehicle speed are optional and off by default.
- Keep the character portrait and vehicle type in the normal compact layout. Choose extra details only when you want them.
- Distinguish trucks, buses, kick scooters, motor scooters, jet skis and other recognized special vehicles using their exact model keys.
- Existing preferences migrate automatically. Default layout, mission names, wanted levels, menu detection, the game clock and the session timer continue to use the established presence logic.
- The unused demonstration gallery has been removed. The live preview and customization controls are still available.
- Weather recognizes 168 identifiers and uses compact emojis. Swimming now includes 🏊.

## Installation and trust

- Windows x64 MSI, with a dedicated uninstaller and desktop shortcut. Automatic startup at Windows sign-in has been removed.
- Additional launcher name discovery based on the PortWatch index. Ravana's documented mod directories are supported. Detailed game data requires a compatible ViceHook installation and game build 1.0.2.1.
- Check the attached SHA-256 files and GitHub build attestations. See [Security](https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/blob/main/SECURITY.md) for antivirus reporting and verification details.

## Verification

Money, saved completion, weather and speed were observed during a Tequila game session, and Discord rendering was confirmed. Windows automated tests cover preference migration, the independent location options, vehicle model lookups, rendering, installation and clean removal. The optional place field uses the same proximity catalogue as the app and cannot infer entry into a building. Unknown data is omitted. New standalone activity identifiers are supported for compatible providers, but their game-side detection is still under investigation.

## Français

Personnalise ta présence Discord à ton goût grâce à 19 options indépendantes. Le quartier et la ville restent cochés par défaut. L’endroit, le nom du personnage, le modèle du véhicule, l’argent, la progression sauvegardée et la vitesse restent facultatifs. Les réglages sont conservés et enregistrés automatiquement. La météo utilise des emojis compacts, la natation possède son emoji, le démarrage automatique de Windows est supprimé et le désinstallateur dédié est inclus.

Télécharge `DiscordPresence-Setup.msi`, ferme le jeu, puis installe la mise à jour. Pour retirer l’application, utilise `DiscordPresence-Uninstall.exe`. Les fichiers SHA-256 sont fournis pour la vérification des téléchargements.

