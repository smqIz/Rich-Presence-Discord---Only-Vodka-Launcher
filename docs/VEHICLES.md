# Vehicle recognition

The module follows the full 64-bit model-key lookup used by [VI-Presence](https://github.com/IkBrian/VI-Presence), licensed under MIT. Its model-key and display-name source is [oakboat/gta6master](https://github.com/oakboat/gta6master/blob/main/data/vehicles.tsv) (MIT). The model type is matched by model identifier to the factual vehicle-category listing in [vi-data](https://github.com/ragetools/vi-data/blob/83e3ab27f58fd6afef54bd1ba0d0a09052468b33/vehicles.json). No raw game asset or full game-data dump is included in the lookup.

The compact lookup contains 329 model keys, 327 known categories and 325 display names. Two damaged bus identifiers are intentionally omitted from the model display. The vehicle type is enabled by default; the separate model check box is off. Unknown keys fall back to available native classification, and unknown display names are omitted. No additional scan or network request is needed for the name lookup.

Model-specific exceptions refine the game's broad classes. The Shift-E FAN-E uses 🛴 kick scooter; the Nimbe and Ragno use 🛵 motor scooter; the Boomazoom uses 🦼 mobility scooter. Seashark Azure, Sedna and Hydroblast use 🌊 jet ski. Known trucks, buses, ambulances, fire engines, golf carts, tractors, construction vehicles, wheelchairs, kayaks, inflatables, airboats and armored vehicles also have distinct localized labels. The class audit checked all 327 identified models against the underlying game type catalogue, then applied the 45 identified model-specific refinements. The 25-language rendering and selected exact keys are tested automatically.

Vehicle references for the exceptions include [Shift-E FAN-E](https://www.oghub.fr/en/game/gta/6/vehicles/motorcycles/electric-scooter), [Nagasaki Nimbe](https://gta.tech4gamers.com/gta-6/vehicles/nagasaki-nimbe/), [Boomazoom](https://mygta.gg/vehicles/maibatsu-boomazoom/), [Seashark Hydroblast](https://www.gtabase.com/gta-6/vehicles/seashark), and the underlying model catalogue above.

See [gta6master's license](GTA6MASTER-LICENSE.txt) and [VI-Presence's license](VI-PRESENCE-LICENSE.txt). Live verification with the supported 1.0.2.1 build is required to confirm the native's full model key.

