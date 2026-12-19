<div align="center">

# Discord Presence pour GTA VI

**Une présence Discord pour suivre votre aventure à Leonida.**

[Télécharger la dernière version](https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases/latest) · [Aperçus](docs/DISCORD-PREVIEW.md) · [Carte](docs/MAP-DATA.md)

</div>

## Démarrage

1. Téléchargez et extrayez l’archive Windows de la dernière version.
2. Ouvrez Discord sur votre ordinateur et activez le partage de l’activité.
3. Lancez `DiscordPresence.exe`, puis le jeu.

Pour ajouter un raccourci au menu Démarrer, vous pouvez également lancer `Installer_Mise_A_Jour.ps1` depuis le dossier extrait. L’installation conserve une sauvegarde de la version précédente.

Aucune application développeur Discord n’est à créer. L’identifiant du projet est intégré.

## Présence

La carte utilise le symbole VI. Selon les données reçues, elle peut afficher le lieu, le personnage, les étoiles, le véhicule, la mission, l’heure et la météo. Les menus et la navigation sur la carte ont leurs propres libellés lorsque la source indique la page ouverte.

La détection du jeu est automatique. Les détails nécessitent une source compatible qui actualise les informations de jeu. Sans données récentes, la présence affiche un état général. Les 1 623 points communautaires intégrés permettent d’estimer les lieux proches lorsque des coordonnées sont disponibles.

## Compilation

Sous Windows, avec les outils C++ de Visual Studio, lancez `.\scripts\build-windows.ps1`. L’interface nécessite le runtime Microsoft Edge WebView2.

## Crédits

Les données cartographiques proviennent de [GTA VI Landmarks Data](https://map.gtadb.org) et [GTA6Help](https://gta6help.com/map/data/). Voir les [attributions](docs/MAP-DATA.md). Le [symbole VI](docs/LOGO.md) appartient à Rockstar Games.

Les projets [VI-Presence](https://github.com/IkBrian/VI-Presence) et [Leonida Presence](https://github.com/erdemcisse/leonida-presence) ont servi de références de présentation. Projet indépendant de Rockstar Games, Discord et VODKA.

Le code est distribué sous licence MIT. Voir [la licence](LICENSE-desktop.txt).
