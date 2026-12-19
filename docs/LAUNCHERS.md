# Launcher notes / Notes sur les lanceurs

The installer searches running processes and Windows shortcuts. Recognized launchers can have a missing `mods` folder created automatically. If discovery fails, select the launcher folder or its existing `mods` folder. When several candidates are found, choose the one used to start the game.

Some documented layouts differ. Nerr can use `runtime/mods`, SHADDER can use `engine/mods`, and Darner can use `DARNER_HOME/mods` or its local application data folder. The installer checks these locations when applicable. Custom layouts can require selecting the actual `mods` folder.

Le setup recherche les processus et raccourcis Windows. Il crée le dossier `mods` des lanceurs reconnus. En cas d’échec, sélectionnez le dossier du lanceur ou son dossier `mods`. Certains lanceurs utilisent un emplacement particulier, notamment Nerr, SHADDER et Darner.

The layout references come from [Kerosene installation documentation](https://kerosene.gg/docs/). These paths do not guarantee that a given loader or game build supports the included module. The bundled native module targets build 1.0.2.1 with a compatible ViceHook loader. Close the game before installing.
