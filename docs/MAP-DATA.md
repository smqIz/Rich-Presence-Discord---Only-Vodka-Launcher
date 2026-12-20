# Données cartographiques

La base intégrée contient 3 059 points communautaires. Elle comprend des lieux et des établissements sélectionnés dans les données communautaires. Les coordonnées sont exprimées en mètres dans le monde du jeu, avec X vers l’est et Y vers le nord. Les coordonnées réelles latitude/longitude ne sont pas utilisées.

## Attribution

GTA VI Landmarks Data, [map.gtadb.org](https://map.gtadb.org), sous [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

GTA6Help, [données de carte](https://gta6help.com/map/data/), sous [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) pour ses propres champs.

Location data: [GTAVIMap by jeanropke](https://jeanropke.github.io/GTAVIMap/). Ses conditions permettent la réutilisation des données sous réserve des droits des propriétaires du jeu. Les points supplémentaires proviennent d’une sélection de commerces, services et lieux de transport. Les coordonnées et noms ont été intégrés au programme, les doublons écartés. Les images et descriptions de la carte ne sont pas incluses.

Instantané utilisé [gta6-leonida-data](https://github.com/clientswebynite-blip/gta6-leonida-data), version des données du 7 décembre 2026. Les lieux sans nom, certaines entrées non confirmées et des catégories sensibles ont été écartés. Les noms et zones ont été raccourcis ou normalisés. Les points sont triés par coordonnée X pour la recherche locale.

Les données communautaires peuvent être approximatives ou inexactes. La recherche affiche « Près de » dans un rayon de 60 mètres. Une proximité ne prouve pas une entrée dans un bâtiment. Les points ne contiennent pas de frontières de bâtiments ou d’étages.

## Noms d’intérieurs

Sur le build 1.0.2.1, le module vérifie un identifiant d’intérieur valide et demande son hash de nom et son origine lorsque la fonction native est disponible. Le gestionnaire télécharge séparément, hors jeu, un catalogue de référence public [vi-data](https://github.com/ragetools/vi-data/blob/83e3ab27f58fd6afef54bd1ba0d0a09052468b33/interiors.json) depuis une révision fixe, puis vérifie son SHA-256 et conserve uniquement les identifiants, les noms et les origines dans une petite table locale. Ce dépôt ne republie pas le catalogue ni ses données extraites. L’accès GitHub est facultatif pour le reste de la présence. Une origine d’intérieur peut confirmer un nom unique à deux mètres au maximum, lorsque le jeu retourne un identifiant différent. L’identifiant du Y Hotel a été confirmé en jeu. Les correspondances ambiguës restent génériques.

## Flux facultatif

Le programme recherche un fichier JSON récent indiqué par GTA6_POSITION_FILE, dans le dossier mods du lanceur détecté ou dans le dossier enregistré par le setup. Les fichiers de plus de cinq secondes sont considérés comme périmés.

Une position peut être fournie à la racine ou dans un objet position. Les champs facultatifs activity, character, vehicle, mission, clock et wanted sont lus lorsqu’ils existent. Un flux limité à X et Y ne fournit aucune activité supplémentaire.

Exemple de structure

    {
      "position": { "x": -1032, "y": 1225 },
      "activity": "driving",
      "character": "Jason",
      "vehicle": "Car",
      "wanted": 3
    }

Le module fourni produit ce flux pour le build pris en charge par ViceHook. La détection d’un exécutable seul ne révèle pas les interactions. Les données absentes ne peuvent pas être récupérées par la recherche cartographique.

## Additional community places

Nine additional named places are adapted from [Open GTA 6 Map](https://github.com/fbritoferreira/gta6) by fbritoferreira, licensed [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Map units are converted to game coordinates and rounded. These community points are approximate and do not establish interior boundaries.

592 points supplémentaires proviennent des données de lieux [Open GTA 6 Map](https://github.com/fbritoferreira/gta6), sous CC BY 4.0. Les catégories commerces, transports, bâtiments, services et loisirs ont été sélectionnées. Les points trop proches de doublons et les catégories sans lieu exploitable ont été écartés. Les coordonnées sont converties et arrondies. La couverture reste communautaire et ne comprend pas tous les intérieurs.

## Secteurs estimés

Les contours de 10 secteurs proviennent de [Open GTA 6 Map](https://github.com/fbritoferreira/gta6), sous CC BY 4.0. Ils sont estimés par ce projet à partir des points communautaires et découpés selon les terres. Le programme utilise un test géométrique pour afficher le secteur entre les lieux nommés. Les frontières restent approximatives et ne représentent pas les rues ou les intérieurs.
