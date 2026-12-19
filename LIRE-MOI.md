# Mise à jour Discord Rich Presence pour VODKA

Cette mise à jour concerne uniquement le mod de présence Discord. Elle ne modifie pas le lanceur VODKA, les composants de position ou les calibrations.

## Installation

Ferme le jeu et le lanceur. Extrais cette archive. Sauvegarde tes fichiers avant installation. Exécute Installer_Mise_A_Jour.ps1 depuis PowerShell et indique le dossier mods existant de VODKA. Le script sauvegarde la DLL précédente et conserve le fichier INI existant. Si la stratégie PowerShell de ton ordinateur interdit le script, copie manuellement gta6_rpc.dll après sauvegarde de la précédente. Pour une nouvelle configuration, copie aussi gta6_rpc.ini et renseigne client_id.

## Profils de zone

Ajoute par exemple ces lignes à ton gta6_rpc.ini existant.

```ini
[presence.Vice City]
details={pin} {zone}
state=Exploration de Vice City
large_text=Grand Theft Auto VI - {zone}

[presence.Leonida Keys]
state=Exploration des îles
small_text=VODKA
```

Le nom après presence. doit correspondre à la zone affichée. Les champs disponibles sont details, state, large_image, large_text, small_image et small_text. Les champs absents héritent de la section presence. Une valeur vide omet le champ. Les variables {zone} et {pin} restent disponibles. Les profils sont relus avec la configuration.

## Vérification

La DLL a été compilée avec Visual Studio 2022 en 64 bits. Un test local a vérifié la surcharge, la valeur par défaut et la valeur vide. Aucun essai en jeu ni avec un compte Discord réel n'a été effectué. La détection et les calibrations existantes sont inchangées.

## Compilation

Depuis une invite développeur x64 Visual Studio, lance cl /LD /O2 src\gta6_rpc.c /link user32.lib /OUT:gta6_rpc.dll.

## Affichage des lieux

Les modèles acceptent {location}, {region}, {city}, {district}, {street}, {venue} et {interior}. Le premier choisit le niveau renseigné le plus précis, puis revient au nom de zone si aucun niveau n’est disponible. Les autres sont vides lorsqu’ils ne sont pas renseignés.

Exemple de configuration pour une zone déjà reconnue

    [location.Vice City]
    region=Leonida
    city=Vice City

    [presence]
    details={pin} {location}
    state={region}

Les noms de rue, établissement et intérieur doivent provenir de données vérifiées. Cette version ne dispose pas d’une carte exhaustive et ne distingue pas automatiquement deux lieux qui portent le même nom de zone. La configuration existante est conservée pendant la mise à jour. Pour utiliser le nouveau modèle, remplacer {zone} par {location} dans details.

Les exemples de présentation s’inspirent de VI-Presence et de Leonida Presence. Aucun code de ces projets n’a été repris. Les informations de mission, véhicule et personnage ne sont pas fournies par cette mise à jour.
