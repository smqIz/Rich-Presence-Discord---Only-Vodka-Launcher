<div align="center">

# GTA VI Rich Presence pour VODKA

Affiche sur ton profil Discord que tu joues à **Grand Theft Auto VI**, avec la zone de la carte où se trouve ton personnage.

![Windows](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D6?logo=windows&logoColor=white)
![Arch](https://img.shields.io/badge/arch-x64-555)
![Launcher](https://img.shields.io/badge/lanceur-VODKA-8A2BE2)
![Version](https://img.shields.io/badge/version-1.0.0-success)

</div>

> Projet non officiel, non affilié à Rockstar Games, Take-Two Interactive, Discord ou VODKA.

---

## Aperçu

Le mod suit la position du personnage et met à jour ta présence Discord dès que tu changes de zone :

```
Vice City  ·  Leonida Keys  ·  Port Gellhorn  ·  Grassrivers  ·  Ambrosia  ·  Mount Kalaga
```

```mermaid
flowchart LR
    A[gta6_pos.asi<br/>position du joueur] -->|position.json| B[gta6_rpc.dll]
    C[gta6_zones.txt<br/>repères de la carte] --> B
    B -->|Rich Presence| D[Discord]
```

## Fonctionnalités

- **Zone automatique** : la zone suit ton personnage grâce à [ViceHook](https://github.com/0x000NULL/vicehook).
- **Repli au clavier** : Alt + 1 à 6 pour choisir la zone à la main, si ViceHook n'est pas installé.
- **Calibrage en jeu** : apprends de nouvelles zones et affiche tes coordonnées.
- **Personnalisable** : textes, images, délais et touches dans `gta6_rpc.ini`.
- **Installation guidée** : un script configure tout, y compris ton identifiant Discord.

## Prérequis

| Élément | Détail |
|---|---|
| Système | Windows 10 ou 11, 64 bits |
| Lanceur | VODKA (`vodka.exe` et `vodka-launcher.exe`) |
| Discord | Application de bureau ouverte pendant le jeu (la version web ne fonctionne pas) |
| Compte | Un compte Discord, pour créer une application gratuite |
| Facultatif | ViceHook, pour la détection automatique |

## Installation rapide

1. Télécharge la dernière version dans **Releases** et extrais tout le ZIP.
2. Crée ton application Discord et copie son **Application ID** (section suivante).
3. Ajoute les images `gta6` et `vodka` dans Discord.
4. Lance `Installer_Mod.bat` et colle ton Application ID.
5. Lance le jeu avec `vodka-launcher.exe`, Discord ouvert.

---

## 1. Créer ton application Discord

Chaque personne crée **sa propre application**. Le mod a besoin de son *Application ID* pour savoir quelle application afficher sur ton profil.

Tu n'as rien à coder : pas de bot, pas de token, pas d'invitation sur un serveur.

1. Ouvre le [portail développeur Discord](https://discord.com/developers/applications) et connecte-toi.
2. Clique sur **New Application**.
3. Donne un nom, par exemple **Grand Theft Auto VI**. C'est ce nom qui s'affiche sur ton profil : *Joue à Grand Theft Auto VI*.
4. Sur la page **General Information**, copie l'**APPLICATION ID**.

> L'Application ID n'est pas secret. En revanche, ne partage jamais un **token** ou un **Client Secret** : ce mod n'en utilise aucun.

## 2. Ajouter les images

Sans images, la présence s'affiche quand même, mais sans icône.

1. Dans ton application, ouvre **Rich Presence → Art Assets**.
2. Ajoute deux images carrées, de 512 × 512 px minimum :

   | Image | Nom à donner exactement |
   |---|---|
   | Grande image | `gta6` |
   | Petite image | `vodka` |

3. Clique sur **Save Changes**.

Les noms sont en minuscules, sans espace. Ils correspondent à `large_image` et `small_image` dans `gta6_rpc.ini`. Les images peuvent mettre quelques minutes à apparaître.

Vérifie aussi, dans Discord, **Paramètres utilisateur → Activité → Statut d'activité** : l'option *Afficher le statut d'activité en cours* doit être activée.

## 3. Installer le mod

1. Extrais tout le ZIP. Le script doit se trouver à côté des fichiers `.dll`, `.ini` et `.asi`. Évite les dossiers protégés (Program Files, dossiers synchronisés avec OneDrive).
2. Ferme le jeu s'il est ouvert.
3. Lance `Installer_Mod.bat`. Si Windows affiche « Windows a protégé votre PC », clique sur *Informations complémentaires*, puis *Exécuter quand même*.
4. Si `vodka.exe` n'est pas à côté du script, colle le chemin du dossier VODKA quand on te le demande.
5. Colle ton Application ID (chiffres uniquement).

Le script crée le dossier `mods` dans VODKA et y copie les fichiers. Après une trentaine de secondes de jeu, `gta6_rpc.log` et `position.json` doivent apparaître dans `mods`.

**ViceHook** : si `ViceHook.dll` n'est pas dans `mods`, le script t'indique où le télécharger. Copie uniquement `bin\ViceHook.dll` du zip, pas `ViceMenu.asi`.

> `position.json` contient ta position dans le jeu. Ne le partage jamais.

## 4. Zones et calibrage

Le fichier `gta6_zones.txt` contient 4 116 repères de la carte. Le mod prend le repère le plus proche de ta position et affiche sa zone. Les frontières sont approximatives.

Pour améliorer la précision, apprends une zone en jeu :

| Touche | Zone |
|---|---|
| Alt + 1 | Vice City |
| Alt + 2 | Leonida Keys |
| Alt + 3 | Port Gellhorn |
| Alt + 4 | Ambrosia |
| Alt + 5 | Grassrivers |
| Alt + 6 | Mount Kalaga |

Place-toi au centre de la zone, puis appuie sur la touche. Un message confirme l'apprentissage, et le point est ajouté à `gta6_zones.txt`.

| Raccourci | Effet |
|---|---|
| Ctrl + Alt + P | Affiche ou cache tes coordonnées |

Les raccourcis ne fonctionnent que si la fenêtre du jeu est au premier plan (`require_game_focus=1`). Pour repartir de zéro, supprime `gta6_zones.txt` dans `mods`.

## 5. Personnalisation

Tout se règle dans `gta6_rpc.ini`. Les changements sont pris en compte sans relancer le jeu.

| Réglage | Effet |
|---|---|
| `details` | Première ligne. `{pin}` ajoute un repère, `{zone}` la zone actuelle. |
| `state` | Deuxième ligne. |
| `large_text` / `small_text` | Texte affiché au survol des images. |
| `update_seconds` | Délai entre deux mises à jour (15 s minimum). |
| `default_zone` | Zone affichée sans position ni choix au clavier. |
| `modifier` | Touche à maintenir avec les chiffres : `ALT`, `CTRL`, `SHIFT`, `CTRL+ALT` ou `NONE`. |

## 6. Dépannage

Commence toujours par `gta6_rpc.log`, dans le dossier `mods`.

| Message dans le journal | Solution |
|---|---|
| `client_id invalide ou vide` | Relance `Installer_Mod.bat`, ou mets l'Application ID dans `client_id=` (chiffres uniquement). |
| `Discord introuvable` | Ouvre Discord de bureau, pas la version web. |
| `Discord a refusé la connexion` | L'Application ID est fausse. Vérifie-la sur le portail développeur. |
| `position indisponible` | Vérifie que `ViceHook.dll` et `gta6_pos.asi` sont dans `mods`. Le mod reste utilisable avec Alt + chiffre. |
| `Discord a renvoyé une erreur` | Vérifie les noms des images `gta6` et `vodka`. |

Autres cas fréquents :

- **Rien ne s'affiche sur Discord** : vérifie le statut d'activité dans les paramètres.
- **Le mod ne se charge pas** : vérifie que les fichiers sont dans `VODKA\mods\` et ne sont pas bloqués (clic droit → Propriétés → Débloquer).
- **La zone est fausse** : recalibre les zones concernées avec Alt + chiffre.

## 7. Compiler depuis les sources

**`gta6_rpc.dll`** (`src/gta6_rpc.c`) n'a besoin que de l'API Windows. Exemple avec MinGW-w64 (64 bits) :

```bash
x86_64-w64-mingw32-gcc -shared -O2 -o gta6_rpc.dll src/gta6_rpc.c
```

Le DLL de la version 1.0.0 a été compilé avec Zig (`-target x86_64-windows-gnu`), avec `MAX_ANCHORS` à 8192.

**`gta6_pos.asi`** (`src/gta6_pos.cpp`) utilise le SDK ViceHook (`natives.h`, `main.h`, `types.h`, `nativecaller.h`). Ces fichiers ne sont pas inclus : récupère-les dans le dépôt officiel de ViceHook.

## Structure du dépôt

```
.
├── Installer_Mod.bat     Script d'installation
├── gta6_rpc.dll          Mod principal
├── gta6_rpc.ini          Réglages
├── gta6_pos.asi          Plugin de position (nécessite ViceHook)
├── gta6_zones.txt        Repères de la carte
├── README.md
└── src/
    ├── gta6_rpc.c
    └── gta6_pos.cpp
```

## Crédits

- **[ViceHook](https://github.com/0x000NULL/vicehook)** par 0x000NULL, sous licence MIT. Le plugin `gta6_pos.asi` est construit avec son SDK.
- **[gtadb.org](https://map.gtadb.org)** pour les données de carte, sous licence [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- **Discord Rich Presence**, via l'API officielle de Discord.

---

<div align="center">

Le code est fourni sans garantie. Vérifie-le avant de l'utiliser.

</div>
