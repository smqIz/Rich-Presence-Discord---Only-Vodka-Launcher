# Discord Presence 2.1.0

## Présence Discord

- Carte avec le symbole VI de Rockstar Games et portraits stylisés de Jason et Lucia lorsque le personnage est fourni.
- Activité, lieu, mission, véhicule, personnage, étoiles, heure et météo affichés selon les données disponibles.
- Libellés distincts pour le menu principal, le menu pause et la navigation sur la carte lorsque la page est fournie.
- Indication de déplacement ou de position stable à partir de deux positions récentes, si aucune activité explicite n’est fournie.
- Bouton de téléchargement visible par les autres utilisateurs du profil.
- Identifiant Discord intégré, sans création d’application ni configuration développeur pour les utilisateurs.
- Détection de plusieurs exécutables et recherche du fichier de position à proximité.

## Localisation

Les lieux nommés transmis par la source ont priorité. À défaut, l’application indique un lieu proche ou un secteur estimé à partir de la base communautaire de 1 623 points.

## Utilisation

Extrais l’archive, ouvre Discord de bureau et lance DiscordPresence.exe. Lance ensuite le jeu. Le partage d’activité doit être activé dans Discord.

Le script Installer_Mise_A_Jour.ps1 est facultatif. Il installe l’exécutable pour la session Windows et crée un raccourci.

La détection du jeu ne fournit pas à elle seule les informations de jeu. Un fichier de données récent et compatible est nécessaire pour les détails. Les images externes sont hébergées dans le dépôt et peuvent dépendre du service média de Discord. La visibilité publique reste à vérifier depuis un autre compte.

## Vérification

Le fichier SHA256SUMS.txt contient l’empreinte de l’archive. Les sources et attributions sont dans le dépôt.
