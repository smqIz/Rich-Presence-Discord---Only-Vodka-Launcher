<div align="center">

# Discord Presence pour GTA VI

**Présence Discord autonome pour Windows**

![Aperçu illustré](docs/presence-preview.svg)

[Présentation](docs/PRESENTATION.md) · [Guide des profils VODKA](LIRE-MOI.md) · [Licence de l’application](LICENSE-desktop.txt)

</div>

## Démarrage rapide

1. Télécharge et extrais l’archive Windows produite par GitHub Actions.
2. Ouvre Discord de bureau, puis `DiscordPresence.exe`.
3. Saisis ton Application ID Discord et le titre de la fenêtre du jeu. Crée une application sur [Discord Developer Portal](https://discord.com/developers/applications).
4. Clique sur **Enregistrer**. **Tester Discord** affiche un aperçu de 60 secondes.
5. **Modifier les détails** ouvre l’éditeur des lieux et activités.

Active le partage de l’activité dans les paramètres Discord. Les fichiers de configuration sont créés à côté de l’exécutable. Choisis un dossier où tu peux écrire.

## Fonctionnalités

- Présence active lorsque la fenêtre configurée est visible et effacée à la fermeture.
- Éditeur de région, ville, quartier, rue, établissement et intérieur.
- Champs d’activité, personnage, véhicule, mission, heure et niveau de recherche.
- Mise à jour des données sans redémarrage, avec limitation de fréquence des envois.
- Interface Windows autonome et sources compilables.

## Données disponibles

Les détails viennent de l’éditeur ou d’une source externe compatible avec `presence-data.ini`. L’application ne récupère pas les états internes du jeu. Elle ne contient pas de carte exhaustive. Le titre de fenêtre indique seulement que le jeu est ouvert. Aucun `gta6_zones.txt` n’est nécessaire pour l’application autonome.

## Compiler

Depuis une invite développeur Visual Studio x64

    cl /MT /O2 /utf-8 src\presence_desktop.c /link user32.lib gdi32.lib shell32.lib /SUBSYSTEM:WINDOWS /OUT:DiscordPresence.exe

L’autotest local se lance avec `DiscordPresence.exe --self-test`. Le workflow GitHub Actions compile et teste l’application, puis produit une archive Windows.

## Mod VODKA historique

La DLL est compilable depuis `src/gta6_rpc.c`. Consulte [LIRE-MOI.md](LIRE-MOI.md) pour sa configuration. Utilise une seule solution de présence à la fois.

## Crédits et licence

Les idées de présentation ont été étudiées à partir de [VI-Presence](https://github.com/IkBrian/VI-Presence) et [Leonida Presence](https://github.com/erdemcisse/leonida-presence). Aucun code de ces projets n’a été repris.

Le code de l’application autonome, y compris src/details_editor.h, est sous licence MIT. Les fichiers historiques conservent leurs conditions propres. Projet non officiel, sans affiliation avec Rockstar Games, Take-Two, Discord ou VODKA.
