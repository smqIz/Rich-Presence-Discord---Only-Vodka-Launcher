# Workout detection

The module queries the player's active scenario using the ViceHook SDK's scenario-point native. An exact match to the 37 entries classified as Workout in the [public 1.0.2.1 scenario listing](https://github.com/ragetools/vi-data/blob/83e3ab27f58fd6afef54bd1ba0d0a09052468b33/scenarios.json) produces the localized strength-training activity. Unknown scenarios keep the ordinary gameplay state. Entering a gym alone does not activate this label. Live verification is required to establish which exercise interactions expose the scenario.
