# Launcher notes / Notes sur les lanceurs

The installer searches running processes and Windows shortcuts. It installs into all detected compatible launcher folders and creates missing `mods` folders. If discovery fails, select the launcher folder or its existing `mods` folder. Run the setup again to add a launcher installed later. Updates preserve the list of previously installed folders.

The desktop app runs independently of the launcher. It checks the registered folders for a fresh game feed and selects the most recently written one. Presence is cleared when the game is no longer detected.

Some documented layouts differ. Nerr can use `runtime/mods`, SHADDER can use `engine/mods`, and Darner can use `DARNER_HOME/mods` or its local application data folder. The installer checks these locations when applicable. Custom layouts can require selecting the actual `mods` folder.

Le setup recherche les processus et raccourcis Windows. Il installe le module dans les dossiers compatibles détectés et crée les dossiers `mods` manquants. En cas d’échec, sélectionnez le dossier du lanceur ou son dossier `mods`. Relancez le setup pour ajouter un lanceur installé plus tard. Certains lanceurs utilisent un emplacement particulier, notamment Nerr, SHADDER et Darner.

L’application sélectionne le flux récent le plus récent parmi les dossiers enregistrés. La présence est effacée lorsque le jeu n’est plus détecté.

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
Les chargeurs existants et les versions inconnues sont conservés.