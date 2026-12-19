# Discord Presence pour GTA VI

Application Windows autonome de présence Discord et mod VODKA historique.

## Application Windows

1. Télécharge l’archive de l’artefact ou compile les sources.
2. Ouvre Discord de bureau et lance `DiscordPresence.exe`.
3. Saisis l’Application ID de ton application Discord. Tu peux la créer sur https://discord.com/developers/applications .
4. Vérifie le titre de la fenêtre du jeu, puis clique sur Enregistrer. Le bouton Tester Discord affiche un aperçu pendant 60 secondes.

L’application attend une fenêtre dont le titre contient le texte configuré. Elle efface la présence quand cette fenêtre disparaît ou à la fermeture de l’application. Active le partage de l’activité dans Discord. Le fichier `presence-desktop.ini` est enregistré à côté de l’exécutable.

## Lieux et activités

Le bouton Modifier les détails ouvre le fichier de données dans le Bloc-notes. Pour le créer manuellement, copie `presence-data.example.ini` en `presence-data.ini` à côté de l’exécutable. Les sections acceptent région, ville, quartier, rue, établissement et intérieur, ainsi que mode, personnage, véhicule, mission, heure et niveau de recherche. Les clés exactes figurent dans le fichier exemple. Les valeurs sont relues pendant l’exécution. Une source externe compatible peut écrire ce fichier. Pour les accents, enregistre-le en UTF-16 LE avec marque d’ordre des octets.

Le programme choisit le lieu renseigné le plus précis et compose les deux lignes Discord. Le lieu saisi dans la fenêtre sert de repli. Aucun fichier gta6_zones.txt n’est nécessaire pour cette application.

L’application ne lit pas la mémoire du jeu et ne reçoit pas automatiquement ses missions, véhicules, coordonnées ou noms de lieux. Le titre de fenêtre indique seulement que le jeu est ouvert. Une carte exhaustive et une source de données compatible sont nécessaires pour fournir ces informations automatiquement.

## Sources et compilation

Les sources de l’application se trouvent dans `src/presence_desktop.c`. Depuis une invite développeur Visual Studio x64

    cl /MT /O2 /utf-8 src\presence_desktop.c /link user32.lib gdi32.lib shell32.lib /SUBSYSTEM:WINDOWS /OUT:DiscordPresence.exe

L’autotest local se lance avec `DiscordPresence.exe --self-test`. Le workflow GitHub Actions compile l’application et produit une archive.

Le code de l’application autonome est sous licence MIT, voir `LICENSE-desktop.txt`. Cette licence couvre `src/presence_desktop.c`. Les autres fichiers historiques conservent leurs conditions propres.

## Mod VODKA

La DLL historique reste disponible à la compilation depuis `src/gta6_rpc.c`. Voir [LIRE-MOI.md](LIRE-MOI.md) pour ses profils et sa configuration. Utilise une seule des deux solutions de présence à la fois.

## Crédits

Les idées de présentation ont été étudiées à partir de [VI-Presence](https://github.com/IkBrian/VI-Presence) et [Leonida Presence](https://github.com/erdemcisse/leonida-presence). Aucun code de ces projets n’a été repris.

Projet non officiel, sans affiliation avec Rockstar Games, Take-Two, Discord ou VODKA.
