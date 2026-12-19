# Présentation

![Exemples illustrés de présence](presence-preview.svg)

Discord Presence est une application Windows autonome. Elle reconnaît les exécutables compatibles, communique avec Discord de bureau et affiche les informations disponibles sur l’activité.

## Présentation des activités

| État transmis | Affichage privilégié |
| --- | --- |
| Menu ou chargement | Menu principal ou chargement |
| Exploration à pied | Lieu proche et exploration à pied |
| Conduite, vol ou navigation | Lieu proche et activité |
| Mission | Nom de mission et lieu disponible |
| Recherche | Étoiles lorsque le niveau est transmis |
| Personnage | Nom et image Discord si la ressource existe |

Les exemples illustrent le rendu prévu. Les données réellement affichées dépendent de la source disponible. Les images de personnage doivent être enregistrées dans les ressources de l’application Discord.

## Démarrage

Extrais l’archive, ouvre Discord de bureau, puis lance DiscordPresence.exe. La présence démarre lorsqu’un exécutable compatible est détecté. Le bouton Vérifier Discord teste la connexion locale sans publier d’activité.

## Confidentialité

L’application consulte les noms des processus pour reconnaître le jeu. Elle lit les fichiers de données de présence disponibles et communique avec Discord de bureau. Elle ne lit pas la mémoire du jeu. Elle efface la présence à sa fermeture.

## Limites

Le nom du processus indique que le jeu est ouvert. Les lieux précis, activités et personnages nécessitent un flux compatible. La base cartographique contient des points communautaires et ne garantit pas la couverture de chaque rue ou intérieur.
