<div align="center">

<img src="art/gta-vi.png" width="116" alt="GTA VI emblem">

# GTA VI Discord Rich Presence

**Leonida prend vie sur votre profil Discord.**

Activités, lieux, personnages et étoiles selon les données de jeu disponibles.

[![Windows](https://img.shields.io/badge/Windows-x64-5367CE?style=flat-square&logo=windows&logoColor=white)](https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases)
[![Languages](https://img.shields.io/badge/Langues-25-9B72CF?style=flat-square)](#fonctionnalités)
[![Build](https://img.shields.io/github/actions/workflow/status/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/build.yml?branch=main&style=flat-square&label=Build)](https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/actions/workflows/build.yml?query=branch%3Amain)

[**Découvrir les releases**](https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases) · [Aperçu](#aperçu-de-présence) · [English](README.md) · [Français](README.fr.md)

[☕ Soutenir le projet sur Ko-fi](https://ko-fi.com/smqked_) · Les dons sont facultatifs.

</div>

## Aperçu de présence

| Jason | Lucia |
|:---:|:---:|
| <img src="art/jason.png" width="112" alt="Portrait de Jason"> | <img src="art/lucia.png" width="112" alt="Portrait de Lucia"> |
| Vice City · À pied | Vice City · En voiture |
| ★★★ · 12:12 | ★★ · 17:49 |

Jason et Lucia apparaissent en petit portrait à côté du logo VI. Leurs noms sont retirés du texte pour gagner de la place. Exemples illustratifs. Les éléments réels dépendent des données du module et de l’affichage Discord.

## Démarrage

1. Téléchargez `DiscordPresence-Setup.msi` depuis la dernière release.
2. Fermez le jeu et lancez le setup. Choisissez la langue de présence ou laissez la détection Windows.
3. Ouvrez Discord sur ordinateur, activez le partage d’activité et lancez le jeu avec votre lanceur habituel.

Le setup recherche les lanceurs reconnus parmi les applications actives et les raccourcis Windows. Choisissez un lanceur détecté ou indiquez son dossier si nécessaire. Le dossier `mods` est créé au besoin et les fichiers sans rapport sont conservés. Le bouton de configuration de l’application permet d’ajouter un autre lanceur plus tard. Aucun compte développeur Discord n’est requis.

Le setup crée un raccourci sur le bureau vers l’application installée. L’application démarre en arrière-plan à l’ouverture de session Windows. Retrouvez-la dans le menu Démarrer.

## Fonctionnalités

| Inclus | Couverture |
|---|---|
| Langues | 25 langues pour l’interface et la présence |
| Localisations | 3 059 points communautaires et 10 secteurs estimés |
| Rues nommées | 908 éléments routiers communautaires, 2 925 segments |
| Aperçus | 8 scénarios illustrés |
| Personnalisation | 12 interrupteurs, jusqu’à 4 096 combinaisons théoriques |

Certaines combinaisons dépendent des données du jeu. Les frontières sont approximatives et la base ne couvre pas toutes les rues et tous les intérieurs.

- Détection automatique des exécutables reconnus et des titres de fenêtre, indépendamment du lanceur.
- 3 059 points cartographiques communautaires, noms de rues proches estimés via OpenGTAMap et coordonnées en secours.
- Portraits de Jason et Lucia, étoiles, activité, véhicule, mission et heure selon les données disponibles.
- Libellés de menu, carte, chargement et pause lorsque la source indique ces états.
- 25 choix de langue, détection du jeu avec repli Windows ou sélection au setup. La langue peut aussi être changée dans l’application et la présence se met à jour automatiquement.
- Préférences facultatives, lignes personnalisables et bouton de mise à jour GitHub.

## Compatibilité

GTA VI Discord Rich Presence fonctionne indépendamment du lanceur. L’application reconnaît plusieurs noms d’exécutables et les métadonnées GTA VI. Les chargeurs ViceHook compatibles peuvent inclure LARP, Darner et VIctory. Le module fourni cible le build Xbox Series **1.0.2.1** sur PC. Les autres builds nécessitent une source compatible. Aucun fournisseur universel n’a été validé. Le module reconnaît les missions répertoriées pour le build 1.0.2.1. Les missions inconnues affichent « En mission » si cet état est détecté. La couverture des véhicules et onglets de menu reste partielle. La proximité d’un point ne confirme pas une entrée dans un bâtiment.

Le module concerne le mode histoire hors ligne. Fermez le jeu avant de l’installer ou de le mettre à jour. Voir les [attributions](docs/MAP-DATA.md), les [données de rues sous ODbL](docs/OPENGTAMAP.md) et les [crédits des visuels](docs/ARTWORK.md).

La table des missions et les références de recherche proviennent de [VISE](https://github.com/letilav0/VISE), sous [licence MIT](docs/VISE-LICENSE.txt), via VI-Presence. Leur fonctionnement doit être validé en jeu sur le build ciblé.

## Mises à jour

L’application vérifie la dernière release publique GitHub au démarrage, au maximum toutes les six heures. Le bouton **Mise à jour** vérifie à nouveau et demande confirmation avant installation. Le fichier est vérifié avec le SHA-256 fourni par GitHub. Il ne s’agit pas d’une signature de l’éditeur.

## Crédits

[ViceHook](https://github.com/0x000NULL/vicehook), [VI-Presence](https://github.com/IkBrian/VI-Presence), [Leonida Presence](https://github.com/erdemcisse/leonida-presence) et les sources cartographiques citées dans les [attributions](docs/MAP-DATA.md). Projet communautaire indépendant de Rockstar Games et Discord. Code original sous [licence MIT](LICENSE-desktop.txt).

## Langue et lanceurs

Le mode automatique utilise la langue rapportée par un module de jeu compatible et récent, puis Windows en secours. Le choix manuel est prioritaire. La correspondance des identifiants suit l’ordre documenté pour GTA et doit encore être validée en jeu pour chaque langue. Le réglage du lanceur doit être effectivement transmis au jeu.
Le setup recherche les lanceurs reconnus et crée leur dossier `mods` si nécessaire. Si la détection échoue, choisissez le dossier du lanceur ou directement son dossier `mods`. Voir les [notes sur les lanceurs](docs/LAUNCHERS.md).
