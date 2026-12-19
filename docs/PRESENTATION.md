# Discord Presence pour GTA VI

![Aperçu illustré de deux présences](presence-preview.svg)

Une application Windows autonome pour présenter ton activité GTA VI sur Discord. Elle propose un éditeur de lieux et d’activités, un aperçu et un suivi de la fenêtre du jeu.

## Ce que tu peux afficher

| Lieu | Activité |
| --- | --- |
| Région, ville, quartier | Mode et personnage |
| Rue, établissement, intérieur | Véhicule et mission |
| Le nom le plus précis renseigné est privilégié | Heure et niveau de recherche |

Ces informations sont fournies par l’éditeur ou par une source compatible qui écrit le fichier de données. Le programme ne les extrait pas du jeu. Les illustrations présentent des exemples de texte.

## Démarrage

1. Extrais l’archive Windows et ouvre Discord de bureau.
2. Lance DiscordPresence.exe et renseigne l’Application ID de ton application Discord.
3. Vérifie le titre de la fenêtre du jeu, puis enregistre.
4. Utilise Tester Discord pour vérifier la présence pendant 60 secondes.
5. Ouvre Modifier les détails pour renseigner les lieux et activités.

Le partage de l’activité doit être activé dans Discord. L’application efface la présence quand la fenêtre du jeu disparaît ou à sa fermeture.

## Données et confidentialité

L’application consulte les titres des fenêtres visibles et communique avec Discord sur le PC. Les réglages sont enregistrés à côté de l’exécutable. Le fichier presence-data.ini est facultatif et peut être alimenté par un outil compatible. Aucune carte exhaustive n’est incluse.

## Projet

Le code de l’application autonome, y compris src/details_editor.h, est sous licence MIT. La DLL historique VODKA reste disponible dans les sources. Les idées de présentation ont été étudiées à partir de VI-Presence et Leonida Presence.
