GTA VI Rich Presence pour VODKA

Affiche sur ton profil Discord que tu joues à Grand Theft Auto VI, avec la zone de la carte où se trouve ton personnage (Vice City, Leonida Keys, Port Gellhorn, Grassrivers, Ambrosia, Mount Kalaga).

Projet non officiel, non affilié à Rockstar Games, Take-Two Interactive, Discord ou VODKA.

Sommaire
Fonctionnalités
Prérequis
Installation rapide
Créer ton application Discord
Ajouter les images
Installer le mod
Zones et calibrage
Personnalisation
Dépannage
Compiler depuis les sources
Structure du dépôt
Crédits et licences
Fonctionnalités
Affichage de la zone de jeu sur ton profil Discord, mise à jour automatiquement.
Détection de la zone grâce à la position du personnage (avec ViceHook).
Repli possible au clavier : Alt + 1 à 6 pour choisir la zone à la main.
Calibrage en jeu : Alt + 1 à 6 pour apprendre une zone, Ctrl + Alt + P pour afficher les coordonnées.
Textes, images et délais personnalisables dans gta6_rpc.ini.
Installation guidée par Installer_Mod.bat.
Prérequis
Windows 10 ou 11, 64 bits.
Le lanceur VODKA (vodka.exe et vodka-launcher.exe).
Discord de bureau ouvert pendant que tu joues. La version web ne fonctionne pas.
Un compte Discord.
ViceHook pour la détection automatique (facultatif, voir Installer le mod).
Installation rapide
Télécharge la dernière version dans Releases et extrais tout le ZIP.
Crée ton application Discord et copie son Application ID.
Ajoute les images gta6 et vodka.
Lance Installer_Mod.bat et colle ton Application ID.
Lance le jeu avec vodka-launcher.exe, Discord ouvert.
Créer ton application Discord

Chaque personne doit créer sa propre application. Le mod a besoin de l'Application ID pour savoir quelle application afficher sur ton profil. Tu n'as rien à coder : pas de bot, pas de token, pas d'invitation sur un serveur.

Ouvre le portail développeur Discord et connecte-toi.
Clique sur New Application.
Donne un nom, par exemple Grand Theft Auto VI. Ce nom s'affichera sur ton profil : « Joue à Grand Theft Auto VI ».
Sur la page General Information, copie l'APPLICATION ID (une suite de chiffres).

L'Application ID n'est pas secret, mais ne partage jamais un token ou un Client Secret : ce mod n'en utilise aucun.

Ajouter les images

Sans images, la présence s'affiche quand même, mais sans icône.

Dans ton application, ouvre Rich Presence, puis Art Assets. Si le menu a changé, cherche « Art Assets » dans la page.
Ajoute deux images carrées, 512 × 512 px minimum :
la grande image, nommée exactement gta6 ;
la petite image, nommée exactement vodka.
Clique sur Save Changes.

Les noms doivent être en minuscules, sans espace. Ils correspondent à large_image et small_image dans gta6_rpc.ini. Les images peuvent mettre quelques minutes à apparaître.

Dans Discord, vérifie aussi Paramètres utilisateur → Activité → Statut d'activité : l'option Afficher le statut d'activité en cours doit être activée.

Installer le mod
Extrais tout le ZIP. Le script doit se trouver à côté des fichiers .dll, .ini et .asi. Évite les dossiers protégés (Program Files, dossiers synchronisés avec OneDrive).
Ferme le jeu s'il est ouvert.
Lance Installer_Mod.bat. Si Windows affiche « Windows a protégé votre PC », clique sur Informations complémentaires, puis Exécuter quand même.
Si vodka.exe n'est pas à côté du script, colle le chemin du dossier VODKA quand on te le demande.
Colle ton Application ID (chiffres uniquement).

Le script crée le dossier mods dans VODKA et y copie les fichiers.

ViceHook (détection automatique) : si ViceHook.dll n'est pas dans mods, le script t'indique où le télécharger. Copie uniquement bin\ViceHook.dll du zip, pas ViceMenu.asi. Sans ViceHook, la zone se choisit avec Alt + 1 à 6.

Au bout d'une trentaine de secondes de jeu, gta6_rpc.log et position.json doivent apparaître dans mods.

position.json contient ta position dans le jeu. Ne le partage jamais.

Zones et calibrage

Le fichier gta6_zones.txt contient les repères de la carte (4 116 points). Le mod prend le repère le plus proche de ta position et affiche sa zone. Les frontières sont approximatives.

Pour améliorer la précision, tu peux apprendre des zones en jeu :

Touche	Zone
Alt + 1	Vice City
Alt + 2	Leonida Keys
Alt + 3	Port Gellhorn
Alt + 4	Ambrosia
Alt + 5	Grassrivers
Alt + 6	Mount Kalaga

Place-toi au centre d'une zone, puis appuie sur la touche. Un message confirme l'apprentissage et le point est ajouté à gta6_zones.txt. Ctrl + Alt + P affiche tes coordonnées à l'écran.

Les raccourcis ne fonctionnent que si la fenêtre du jeu est au premier plan (require_game_focus=1).

Pour repartir de zéro, supprime gta6_zones.txt dans mods.

Personnalisation

Tout se règle dans gta6_rpc.ini. Les modifications sont prises en compte sans relancer le jeu.

Réglage	Effet
details	Première ligne. {pin} ajoute un repère, {zone} la zone actuelle.
state	Deuxième ligne.
large_text / small_text	Texte au survol des images.
update_seconds	Délai entre deux mises à jour (15 s minimum).
default_zone	Zone affichée sans position ni choix au clavier.
modifier	Touche à maintenir : ALT, CTRL, SHIFT, CTRL+ALT ou NONE.
Dépannage

Commence toujours par gta6_rpc.log, dans le dossier mods.

Message	Solution
client_id invalide ou vide	Relance Installer_Mod.bat, ou mets l'Application ID dans client_id= (chiffres uniquement).
Discord introuvable	Ouvre Discord de bureau, pas la version web.
Discord a refusé la connexion	L'Application ID est fausse. Vérifie-la sur le portail développeur.
position indisponible	Vérifie que ViceHook.dll et gta6_pos.asi sont dans mods. Le mod reste utilisable avec Alt + chiffre.
Discord a renvoyé une erreur	Vérifie les noms des images gta6 et vodka.

Autres cas :

Rien ne s'affiche sur Discord : vérifie le statut d'activité dans les paramètres Discord.
Le mod ne se charge pas : vérifie que les fichiers sont bien dans VODKA\mods\, et qu'ils ne sont pas bloqués (clic droit → Propriétés → Débloquer).
La zone est fausse : recalibre les zones concernées avec Alt + chiffre.
Compiler depuis les sources
gta6_rpc.dll (src/gta6_rpc.c)

Aucune bibliothèque externe n'est nécessaire, seulement l'API Windows. Exemple avec MinGW-w64 (64 bits) :

x86_64-w64-mingw32-gcc -shared -O2 -o gta6_rpc.dll src/gta6_rpc.c

Le DLL de la version 1.0.0 a été compilé avec Zig (-target x86_64-windows-gnu). MAX_ANCHORS vaut 8192 dans cette version.

gta6_pos.asi (src/gta6_pos.cpp)

Ce plugin utilise le SDK ViceHook (natives.h, main.h, types.h, nativecaller.h). Ces fichiers ne sont pas inclus : récupère-les dans le dépôt officiel de ViceHook et suis sa documentation.

Structure du dépôt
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
Crédits et licences
ViceHook : projet de 0x000NULL, sous licence MIT. Le plugin gta6_pos.asi est construit avec son SDK.
Données de carte : gtadb.org, sous licence CC BY 4.0.
Discord Rich Presence : API officielle de Discord.

Le code du mod est fourni sans garantie. Vérifie-le avant de l'utiliser.
