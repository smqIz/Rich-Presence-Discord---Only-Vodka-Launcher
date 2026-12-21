<p align="center"><img src="art/gta-vi.png" width="100" alt="GTA VI"></p>
<h1 align="center">GTA VI Discord Rich Presence</h1>
<p align="center">Ta partie, ton profil Discord. Une présence entièrement personnalisable avec 20 options d’affichage.</p>
<p align="center">
  <a href="https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases/latest/download/DiscordPresence-Setup.msi"><img alt="Télécharger Windows x64" src="https://img.shields.io/badge/Télécharger-Windows_x64-7154cd?style=for-the-badge"></a>
</p>
<p align="center"><a href="https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases/latest"><img alt="GitHub release" src="https://img.shields.io/github/v/release/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher?label=stable"></a> · <a href="README.md">English</a> · <a href="CHANGELOG.md">Nouveautés</a> · <a href="https://ko-fi.com/smqked_">Ko-fi</a></p>
<p align="center"><img alt="25 langues de présence" src="https://img.shields.io/badge/Langues-25-7154cd"> <img alt="Windows x64" src="https://img.shields.io/badge/Plateforme-Windows_x64-3f536f"> <a href="https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/actions/workflows/build.yml"><img alt="Compilation et tests Windows" src="https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/actions/workflows/build.yml/badge.svg"></a></p>

Le bouton télécharge le dernier MSI public. Aucun compte développeur Discord à créer.

## Sur ton profil

<table>
<tr><th>Exploration</th><th>Mission</th></tr>
<tr><td><img src="art/jason.png" width="58" alt="Jason"><br><b>Grand Theft Auto VI</b><br>Little Cuba, Vice City<br>🚶 À pied · ☀️ 10:56</td><td><img src="art/lucia.png" width="58" alt="Lucia"><br><b>Grand Theft Auto VI</b><br>🎯 South Leonida Real Estate<br>Vice City · ★★ · 🌙 22:14</td></tr>
</table>

Exemples illustratifs. Discord gère les retours à la ligne et le délai d’affichage. Le portrait identifie Jason ou Lucia.

## Personnalise ton affichage

Choisis les informations visibles sur ton profil. Les cases sont enregistrées automatiquement et un bouton rétablit les paramètres d’origine.

| Activé par défaut | Facultatif, décoché par défaut |
|---|---|
| Quartier et ville, type de véhicule, portrait, missions, étoiles, statut à pied, activité, heure, météo et chronomètre | Endroit, nom du personnage, modèle du véhicule, argent (liquide, banque et transporté), progression sauvegardée et vitesse |

Chaque information peut être choisie séparément et les deux lignes peuvent être personnalisées. Le logiciel ne se lance plus automatiquement au démarrage de Windows. [Sources des données et limites](docs/OPTIONAL-DATA.md) · [Compatibilité des lanceurs](docs/LAUNCHERS.md) · [Sécurité et signalements antivirus](SECURITY.md).

## Installation

1. Ferme le jeu. Installe le MSI sous Windows x64 avec WebView2 Runtime et .NET Framework 4.8.
2. Active le partage d’activité dans Discord sur ordinateur. Ouvre **GTA VI Discord Presence** depuis le Bureau.
3. Choisis un lanceur détecté ou sélectionne son exécutable ou son dossier. Un seul lanceur compatible peut être sélectionné automatiquement. Démarre le jeu normalement.
4. Pour changer de lanceur, utilise **Configurer un autre lanceur** dans l’application.

## Launchers et builds compatibles

**Windows x64 · Données détaillées sur le build 1.0.2.1 avec un chargeur ViceHook compatible.**

| Lanceur | État de la compatibilité |
|---|---|
| Tequila | Rich Presence testé en jeu durant la préparation de la 3.1.0, notamment argent, progression et vitesse. |
| VODKA, LARP (dont GIMZZY / GIMMZY) | Testés en jeu sur les versions stables précédentes. Les configurations compatibles sont conservées. |
| Nerr, SHADDER, Darner, VIctory, FoxHound, Ocean Drive, MiniXS, Ravana | Dossiers mods documentés pris en charge par le setup. Les données détaillées exigent un build et un chargeur compatibles. Tests en jeu individuels à compléter. |
| Americas Launcher, Project ReVIve, Tequesta, NVIctory, Port Gellhorn, Sixth Star, VictoryX, MiniVI, VIvidia, VIctibard, Kestrel, Linkoarts, Sixmoon, Vesper, Jaxe et autres | Détectables ou sélectionnables manuellement. Le chargeur de mods doit être reconnu avant l’installation du module. |

Les chemins personnalisés sont acceptés. Les autres builds détectés peuvent afficher une présence générale. Consulte le [guide des lanceurs](docs/LAUNCHERS.md).

## Désinstallation

Ouvre **Uninstall Discord Presence** dans le menu Démarrer ou utilise `DiscordPresence-Uninstall.exe` fourni dans la release. [Instructions de désinstallation](docs/UNINSTALL.md).

## Données disponibles

| Signal | Affichage |
|---|---|
| Position | Quartier et ville estimés, en intérieur et en extérieur. Les rues et les répétitions de villes reconnues sont écartées. |
| Activité | Pictogramme et libellé courts pour la marche et les véhicules reconnus, dont voiture, moto, vélo, quad, hélicoptère, avion et bateau. La nage s’affiche avec 🏊. Les catégories inconnues affichent « En véhicule ». |
| Personnage | Portrait de Jason ou Lucia lorsque le personnage transmis est reconnu. |
| Recherche | Jusqu’à six niveaux de recherche. Les niveaux 5 et 6 utilisent `5★` et `6★` dans la carte automatique. |
| Mission | Titre reconnu quand le module confirme une mission active. Un marqueur proche ne suffit pas. |
| Heure | L’heure du jeu et la durée de session Discord sont distinctes. Soleil et lune indiquent le cycle jour/nuit. |
| Pause | Chargement ou menu selon le signal reçu. Certains chargeurs transmettent uniquement les touches et peuvent manquer une transition. |
| Météo et session | Affichées lorsqu’une source compatible les transmet. |

L’application Windows propose 25 langues de présence, des champs personnalisables, un fonctionnement en arrière-plan et des notifications de releases GitHub. Les préférences et les choix de lanceur compatibles sont conservés lors des mises à jour.

Le module fourni cible le build 1.0.2.1 avec un chargeur ViceHook compatible. La détection du jeu seule ne fournit aucun détail. Si les informations manquent, vérifie le dossier du lanceur et l’état de la source, puis relance le jeu après installation du module.

[Guide des lanceurs](docs/LAUNCHERS.md) · [Build & tests](.github/workflows/build.yml) · [Issues](https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/issues)

## Crédits

[MIT](LICENSE-desktop.txt) · [ViceHook](docs/VICEHOOK-LICENSE.txt) · [VISE](docs/VISE-LICENSE.txt) via [VI-Presence](https://github.com/IkBrian/VI-Presence) · [Leonida Presence](https://github.com/erdemcisse/leonida-presence) · [GTA VI Landmarks Data](https://map.gtadb.org) · [GTA6Help](https://gta6help.com/map/data/) · [GTAVIMap](https://jeanropke.github.io/GTAVIMap/) · [Map data](docs/MAP-DATA.md) · [Détection des véhicules](docs/VEHICLES.md) · [Recherche sur les activités](docs/ACTIVITIES.md) · [© OpenGTAMap contributors](docs/OPENGTAMAP.md) · [Artwork](docs/ARTWORK.md) · [Third-party notices](docs/THIRD-PARTY.md)

Projet communautaire indépendant de Rockstar Games et Discord.
