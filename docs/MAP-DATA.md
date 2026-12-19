# Données cartographiques

La base intégrée contient 1 623 points nommés sélectionnés dans GTA VI Landmarks Data. Les coordonnées sont exprimées en mètres dans le monde du jeu, avec X vers l’est et Y vers le nord. Les coordonnées réelles latitude/longitude ne sont pas utilisées.

## Attribution

GTA VI Landmarks Data, [map.gtadb.org](https://map.gtadb.org), sous [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

GTA6Help, [données de carte](https://gta6help.com/map/data/), sous [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) pour ses propres champs.

Instantané utilisé [gta6-leonida-data](https://github.com/clientswebynite-blip/gta6-leonida-data), version des données du 7 décembre 2026. Les lieux sans nom, certaines entrées non confirmées et des catégories sensibles ont été écartés. Les noms et zones ont été raccourcis ou normalisés. Les points sont triés par coordonnée X pour la recherche locale.

Les données communautaires peuvent être approximatives ou inexactes. La recherche affiche « Près de » dans un rayon de 60 mètres. Une proximité ne prouve pas une entrée dans un bâtiment. Les points ne contiennent pas de frontières de bâtiments ou d’étages.

## Flux facultatif

Le programme recherche un fichier JSON récent indiqué par GTA6_POSITION_FILE, près de l’exécutable, dans son dossier mods, ou dans le dossier mods de VODKA lorsque le lanceur est détecté. Les fichiers de plus de 120 secondes sont ignorés.

Une position peut être fournie à la racine ou dans un objet position. Les champs facultatifs activity, character, vehicle, mission, clock et wanted sont lus lorsqu’ils existent. Un flux limité à X et Y ne fournit aucune activité supplémentaire.

Exemple de structure

    {
      "position": { "x": -1032, "y": 1225 },
      "activity": "driving",
      "character": "Jason",
      "vehicle": "Car",
      "wanted": 3
    }

Cette application ne crée pas de flux de jeu et ne déduit pas les interactions à partir du nom de l’exécutable. Les données absentes ne peuvent pas être récupérées par la recherche cartographique.
