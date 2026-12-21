# Optional game information

Money, story progress and vehicle speed are independent preferences and default to off. Existing configuration files retain their saved settings. The previous location switch is migrated to both District and City; an explicit custom character template retains its selected name. The automatic and essential presets preserve optional fields. Restore defaults is an explicit reset. Checkboxes save automatically.

| Field | Source | When the value is omitted |
|---|---|---|
| Money | Cash, bank and carried bag totals in the game HUD object (build 1.0.2.1). Based on the MIT-licensed VI-Presence research. | No validated HUD object, ambiguous object, unsupported build or invalid data. |
| Progress | The finite completion percentage from the newest save header in the active supported launcher's data root. | Unknown save root, no valid ASAV header or unsupported game build. The value comes from a saved game and can change on saving. |
| Speed | ViceHook's `GET_ENTITY_SPEED` on the player's actual vehicle, converted to km/h. | Player is not in a vehicle, native unavailable, invalid result or unsupported build. |
| Weather | Recognized current weather identifier, mapped through the 168-entry weather catalogue. | Unknown weather preserves the original time-of-day icon. |

Money is read only after opt-in. The HUD scan is read-only and incremental; the scan is stopped when the preference is turned off. Speed is a game-native value, not inferred from position. The card preserves existing activity, mission and location priorities. Whole optional fields are added while space allows; the logo tooltip also includes the enabled available values. Custom lines support `{money}`, `{progress}` and `{speed}`.

The saved completion field is the latest compatible save's completion percentage. The current save reader requires a known launcher data root or its `LARP_DATA_DIR` / `VODKA_DATA_DIR` environment variable. It does not merge unrelated launchers' saves. Windows tests cover preference migration and persistence, invalid values, individual opt-in rendering, and weather icon fallback. During a live Tequila session on build 1.0.2.1, the three money totals, saved completion, weather identifier, and varying vehicle speed were observed in the game feed. The user confirmed the new information appeared on the Discord profile. Other launchers and game builds require separate live verification.

Research and weather table: [IkBrian/VI-Presence](https://github.com/IkBrian/VI-Presence) ([MIT license](VI-PRESENCE-LICENSE.txt)).

