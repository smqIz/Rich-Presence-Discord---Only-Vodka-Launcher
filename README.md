<div align="center">

# Discord Presence pour GTA VI

**Présence Windows autonome avec suivi automatique et carte intégrée**

[⬇ Télécharger DiscordPresence pour Windows x64](https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/raw/main/downloads/DiscordPresence-win64.zip)

![Aperçu illustré](docs/presence-preview.svg)

[Présentation](docs/PRESENTATION.md) · [Données cartographiques](docs/MAP-DATA.md) · [Licence](LICENSE-desktop.txt)

</div>

## Utilisation

1. Télécharge l’archive Windows avec le bouton ci-dessus et extrais-la.
2. Ouvre Discord de bureau et lance **DiscordPresence.exe**.
3. Lance le jeu. L’application reconnaît les exécutables compatibles et met à jour la présence.

L’identifiant public Discord du projet est intégré. Les utilisateurs n’ont pas à créer d’application Discord. Active le partage de l’activité dans les paramètres Discord.

## Fonctionnalités

- Interface Windows avec présentation HTML et CSS intégrée.
- Détection des exécutables GTA VI et de plusieurs lanceurs compatibles.
- Base intégrée de 1 623 lieux communautaires, avec coordonnées de jeu.
- Affichage du lieu proche lorsque des coordonnées récentes sont disponibles.
- Présentation des activités, personnages, véhicules, missions, heure et niveau de recherche transmis par une source compatible.
- Affichage des étoiles et sélection des images de personnage lorsque les données et les ressources Discord correspondantes existent.
- Effacement de la présence à la fermeture du jeu ou de l’application.

## Données automatiques

Le programme recherche un fichier de position récent auprès des installations compatibles, notamment dans le dossier `mods` de VODKA. Aucun fichier `gta6_zones.txt` n’est nécessaire à l’application autonome.

La détection de l’exécutable indique que le jeu est ouvert. Les lieux précis et les interactions nécessitent une source qui transmet ces informations. L’application ne déduit pas la position du seul nom de l’exécutable et ne couvre pas tous les bâtiments ou intérieurs.

## Compiler

Sur Windows, installe les outils Visual Studio C++ x64 et lance

    .\scripts\build-windows.ps1

La compilation télécharge le SDK officiel WebView2, vérifie son empreinte et exécute les tests. Le résultat se trouve dans `.build\DiscordPresence.exe`. Le runtime Microsoft Edge WebView2 est nécessaire pour l’interface.

Le workflow GitHub Actions produit une archive Windows. Les images facultatives des personnages peuvent être générées avec `scripts/make-assets.ps1`. Le propriétaire de l’application Discord peut les enregistrer dans Art Assets sous les clés `jason` et `lucia`.

## Crédits

Les idées de présentation ont été étudiées à partir de [VI-Presence](https://github.com/IkBrian/VI-Presence) et [Leonida Presence](https://github.com/erdemcisse/leonida-presence). Aucun code de ces projets n’a été repris.

Les données de lieux proviennent de [GTA VI Landmarks Data](https://map.gtadb.org) et [GTA6Help](https://gta6help.com/map/data/), sous CC BY 4.0. Voir [les attributions et limites](docs/MAP-DATA.md).

Le code de l’application autonome est sous licence MIT. Projet non officiel, sans affiliation avec Rockstar Games, Take-Two, Discord ou VODKA.
