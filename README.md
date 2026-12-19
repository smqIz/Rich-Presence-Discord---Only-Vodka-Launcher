# Discord Rich Presence pour VODKA

Présence Discord communautaire pour GTA VI avec affichage de lieux personnalisable.

## Installation

1. Ferme le jeu et le lanceur.
2. Place **gta6_rpc.dll** dans le dossier `mods` de VODKA.
3. Lance le jeu avec Discord de bureau ouvert. Le mod crée `gta6_rpc.ini` si nécessaire.
4. Renseigne ton Application ID Discord dans `[discord]` puis enregistre le fichier.

La DLL est le seul fichier exécutable de ce mod de présence. Le fichier INI est créé automatiquement. Les images et textes sont configurables dans ce fichier.

## Lieux et carte

Les textes acceptent `{zone}`, `{location}`, `{region}`, `{city}`, `{district}`, `{street}`, `{venue}` et `{interior}`. La valeur de `{location}` correspond au nom le plus précis renseigné pour la zone reconnue. Sans données supplémentaires, elle reprend le nom de zone.

Les informations de rue et d’établissement doivent être renseignées dans `[location.Nom de zone]`. Les données fournies ne couvrent pas toute la carte. La reconnaissance automatique de position dépend des données disponibles dans `position.json`. Sans ces données, les raccourcis configurés permettent de choisir une zone.

Voir [LIRE-MOI.md](LIRE-MOI.md) pour les profils et les exemples.

## Compilation

Depuis une invite développeur Visual Studio x64

    cl /LD /O2 src\gta6_rpc.c /link user32.lib /OUT:gta6_rpc.dll

Le workflow Build Discord presence produit une archive dans les artefacts GitHub Actions.

## Crédits

Les idées de présentation ont été étudiées à partir de [VI-Presence](https://github.com/IkBrian/VI-Presence) et [Leonida Presence](https://github.com/erdemcisse/leonida-presence). Aucun code tiers de ces projets n’a été repris dans cette mise à jour.

Projet non officiel, sans affiliation avec Rockstar Games, Take-Two, Discord ou VODKA.
