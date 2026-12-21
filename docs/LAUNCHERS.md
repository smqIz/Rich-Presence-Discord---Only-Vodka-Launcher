# Launcher notes / Notes sur les lanceurs

The installer searches running processes, Windows shortcuts, installed application locations, and a bounded set of common portable launcher folders. The selection window shows launcher names, compatibility and full paths. Select a compatible launcher, browse to its executable or folder, or refresh the detected list. Updates preserve the selected and previously installed folders. An unknown launcher requires a compatible ViceHook installation or a documented loader layout.

The desktop app runs independently of the launcher. It checks the registered folders for a fresh game feed and selects the most recently written one. Presence is cleared when the game is no longer detected.

Some documented layouts differ. Nerr can use `runtime/mods`, SHADDER can use `engine/mods`, and Darner can use `DARNER_HOME/mods` or its local application data folder. The installer checks these locations when applicable. Custom layouts can require selecting the actual `mods` folder.

Tequila loads native mods from `mods` beside its engine executable. The installer recognizes both `tequila.exe` and `tequila-launcher.exe`, and can resolve a separate engine path from the launcher's `paths.larpExe` configuration. Ocean Drive and MiniXS use their documented local application data layouts. If mods are disabled in a launcher, enable them there and restart the game.

Le setup recherche les processus, raccourcis Windows, applications installées et dossiers habituels de lanceurs portables. La fenêtre indique les noms, la compatibilité et le chemin complet. Choisissez un lanceur compatible, son exécutable ou son dossier, ou actualisez la détection. Le choix précédent et les installations déjà configurées sont conservés. Un lanceur inconnu nécessite un ViceHook compatible ou une disposition de chargement documentée. Certains lanceurs utilisent un emplacement particulier, notamment Nerr, SHADDER et Darner.

L’application sélectionne le flux le plus récent parmi les dossiers enregistrés. La présence est effacée lorsque le jeu n’est plus détecté.

The layout references come from [Kerosene installation documentation](https://kerosene.gg/docs/). [ViceHook compatibility](https://github.com/0x000NULL/vicehook/blob/main/docs/COMPAT.md) lists layers that run Xbox Series build 1.0.2.1. The bundled native module targets that build with a compatible ViceHook loader. Other builds or mod loaders require their own compatible provider. Executable recognition alone cannot supply game data. Close the game before installing.

Le [tableau de compatibilité ViceHook](https://github.com/0x000NULL/vicehook/blob/main/docs/COMPAT.md) décrit les couches compatibles avec le build Xbox Series 1.0.2.1. Les autres builds et chargeurs nécessitent un fournisseur compatible. La détection du processus ne suffit pas à lire les données du jeu.

## Included dependencies / Dépendances incluses

The setup includes ViceHook 0.19.0 and checks standard local application data
folders and DARNER_HOME, VICTORY_HOME and LARP_MODS_DIR. For a detected
GIMZZY larp installation with larp.exe, it adds the official optional loader
beside the executable if that file is absent. Existing loaders and unknown
ViceHook binaries are preserved. Other documented layers load their mods
themselves. See the [ViceHook installation guide](https://github.com/0x000NULL/vicehook/blob/main/docs/INSTALL.md)
and [loader documentation](https://github.com/0x000NULL/vicehook/blob/main/loader/LOADER.md).

Le setup inclut ViceHook 0.19.0 et vérifie les dossiers habituels ainsi que les
variables d’environnement des lanceurs. Pour GIMZZY détecté avec larp.exe,
il ajoute le chargeur officiel si aucun fichier ne prend sa place.
Les chargeurs existants et les versions inconnues sont conservés. Tequila est détecté via son exécutable ou la configuration de son lanceur, y compris avec un dossier moteur personnalisé. Ocean Drive, MiniXS et SHADDER utilisent leurs chemins de mods documentés. Les mods doivent être activés dans le lanceur.

[Tequila mod loading documentation](https://github.com/recompdev/tequila/blob/v0.5.0/docs/mods.md)

## Extended discovery

The [PortWatch VI public project index](https://portwatch-vi.xyz/) was reviewed for additional Windows runner names. The discovery list now also recognizes Tequesta, NVIctory, Port Gellhorn, Sixth Star, VictoryX, MiniVI, VIvidia and VIctibard. A matching executable or shortcut is a discovery candidate. Native game-data support still requires a compatible loader and game build.

[Ravana documents](https://github.com/iamsandakelum/ravana#mods) native ASI/DLL loading beside its executable or in its user-local mods folder; these layouts are supported by the selector. [Tequesta](https://github.com/0v3rr/Tequesta), [Port Gellhorn](https://github.com/luannzin/port-gellhorn) and [NVIctory](https://github.com/n-romanovich/NVIctory) were reviewed for detection names. The installer will only configure unknown layouts if a compatible loader is present. No launcher or game download is bundled or installed by this project.

