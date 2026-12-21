# Activity detection and validation

The activity card distinguishes the player's movement mode, story mission and a confirmed standalone activity. Missions retain priority. A compatible provider can report a recognized `activity_id` and a JSON boolean `activity_active: true` in its `activity` object. The desktop app validates both fields and composes the first line from the localized activity label. Missing, false or unknown activity data never produces an activity title. The previous movement display returns with the next fresh ordinary sample.

The following identifiers have localized display support and automated feed and card tests. Their detection in the game is a separate requirement.

| Identifier | Example | Source under investigation |
|---|---|---|
| `workout` | 🏋️ Fait de la musculation | Interactive gym scripts and exercise scenarios |
| `car_race` | 🏎️ Course automobile | Race script and active race state |
| `drone_race` | 🚁 Course de drones | `dronerace` script |
| `fishing` | 🎣 Pêche | Player fishing interaction |
| `golf` | ⛳ Golf | `minigolf` and related game systems |
| `billiards` | 🎱 Billard | `pool` script and interaction state |
| `shooting_range` | 🔫 Stand de tir | `shootingrange` script and playing state |
| `basketball` | 🏀 Basket-ball | Basketball challenge and interaction state |
| `combat` | 🥊 Combat | Player melee combat native, and fight challenge script |

The program names are research leads, because a world event or minigame script can exist before a player starts playing. Exact activation evidence is required before a detector is enabled in the bundled game module. The display tests use synthetic structured feeds and establish the presentation contract, not game-side validation.

References: [ViceHook SDK](https://github.com/0x000NULL/vicehook), [VI-Presence](https://github.com/IkBrian/VI-Presence), [vi-data script index](https://github.com/ragetools/vi-data/blob/83e3ab27f58fd6afef54bd1ba0d0a09052468b33/scripts.json), [LeonidaPedia program index](https://leonidapedia.wiki/code/programs/?kind=minigame), [gym activity catalogue](https://gtadb.gg/activities/game-files/), [Kerosene training research](https://github.com/ACDevkit/Kerosene/blob/main/research/training/NOTES.md).
