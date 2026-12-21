# Vehicle recognition

The module follows the full 64-bit model-key lookup used by [VI-Presence](https://github.com/IkBrian/VI-Presence), licensed under MIT. Its model-key source is [oakboat/gta6master](https://github.com/oakboat/gta6master/blob/main/data/vehicles.tsv) (MIT). The model type is matched by model identifier to the factual vehicle-category listing in [vi-data](https://github.com/ragetools/vi-data/blob/83e3ab27f58fd6afef54bd1ba0d0a09052468b33/vehicles.json). No model name, raw game asset or full game-data dump is included in the lookup.

The compact lookup contains 329 model keys and 327 known categories. Discord displays the vehicle type only. Unknown keys fall back to available native vehicle classification or a generic vehicle label. No extra scan, network request, or file access takes place in the game tick.

See [gta6master's license](GTA6MASTER-LICENSE.txt) and [VI-Presence's license](VI-PRESENCE-LICENSE.txt). Live verification with the supported 1.0.2.1 build is required to confirm the native's full model key.
