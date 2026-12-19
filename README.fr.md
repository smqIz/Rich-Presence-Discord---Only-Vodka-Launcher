<div align="center">

<img src="art/gta-vi.png" width="116" alt="GTA VI emblem">

# GTA VI Discord Rich Presence

**Leonida prend vie sur votre profil Discord.**

Activités, lieux, personnages et étoiles selon les données de jeu disponibles.

[![Windows](https://img.shields.io/badge/Windows-x64-5367CE?style=flat-square&logo=windows&logoColor=white)](https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases)
[![Languages](https://img.shields.io/badge/Langues-24-9B72CF?style=flat-square)](#fonctionnalités)
[![Build](https://img.shields.io/github/actions/workflow/status/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/build.yml?branch=gta-vi-presence-2.2-candidate&style=flat-square&label=Build)](https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/actions/workflows/build.yml?query=branch%3Agta-vi-presence-2.2-candidate)

[**Découvrir les releases**](https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases) · [Aperçu](#aperçu-de-présence) · [English](README.md) · [Français](README.fr.md)

</div>

## Aperçu de présence

| Jason | Lucia |
|:---:|:---:|
| <img src="art/jason.png" width="72" alt="Portrait de Jason"> | <img src="art/lucia.png" width="72" alt="Portrait de Lucia"> |
| Exploration à pied · Vice City | Conduite · Vice City |
| Incarne Jason | Incarne Lucia · ★★★ |

Exemples illustratifs. Les éléments réels dépendent des données du module et de l’affichage Discord.

## Démarrage

1. Téléchargez `DiscordPresence-Setup.exe` depuis la dernière release.
2. Fermez le jeu et lancez le setup. Choisissez la langue de présence ou laissez la détection Windows.
3. Ouvrez Discord sur ordinateur, activez le partage d’activité et lancez le jeu avec votre lanceur habituel.

Le setup installe l’application et propose d’ajouter le module de données au dossier `mods` du lanceur détecté. Si nécessaire, sélectionnez ce dossier. Vous pouvez aussi sélectionner des mods supplémentaires. Les fichiers existants sans rapport sont conservés. Aucun compte développeur Discord n’est requis.

L’application démarre en arrière-plan à l’ouverture de session Windows. Retrouvez-la dans le menu Démarrer.

## Fonctionnalités

- Détection automatique des exécutables reconnus et des titres de fenêtre, indépendamment du lanceur.
- 2 458 points cartographiques communautaires, recherche du lieu proche et coordonnées en secours.
- Portraits de Jason et Lucia, étoiles, activité, véhicule, mission et heure selon les données disponibles.
- Libellés de menu, carte, chargement et pause lorsque la source indique ces états.
- 24 langues de présence, détection Windows ou sélection au setup. La langue peut aussi être changée dans l’application et la présence se met à jour automatiquement.
- Préférences facultatives, lignes personnalisables et bouton de mise à jour GitHub.

## Compatibilité

La détection du processus ne fournit pas les données de jeu. Le module inclus utilise ViceHook 0.9 et a été validé pour le build Xbox Series **1.0.2.1** sur PC. Les autres builds nécessitent une source compatible. Aucun fournisseur universel n’a été validé. Le module inclus ne fournit pas tous les noms de missions, véhicules et onglets de menu. La proximité d’un point ne confirme pas une entrée dans un bâtiment.

Le module concerne le mode histoire hors ligne. Fermez le jeu avant de l’installer ou de le mettre à jour. Voir les [attributions](docs/MAP-DATA.md) et les [crédits des visuels](docs/ARTWORK.md).

## Mises à jour

L’application vérifie la dernière release publique GitHub au démarrage, au maximum toutes les six heures. Le bouton **Mise à jour** vérifie à nouveau et demande confirmation avant installation. Le fichier est vérifié avec le SHA-256 fourni par GitHub. Il ne s’agit pas d’une signature de l’éditeur.

## Crédits

[ViceHook](https://github.com/0x000NULL/vicehook), [VI-Presence](https://github.com/IkBrian/VI-Presence), [Leonida Presence](https://github.com/erdemcisse/leonida-presence) et les sources cartographiques citées dans les [attributions](docs/MAP-DATA.md). Projet communautaire indépendant de Rockstar Games et Discord. Code original sous [licence MIT](LICENSE-desktop.txt).
