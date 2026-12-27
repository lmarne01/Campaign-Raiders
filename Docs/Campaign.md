# Campaign

Design and undecided items are in [Description.md, section 7](Description.md#7-campaigns-runs).

## Campaign map

The game starts on the campaign map: an old, torn parchment that unfolds on a dark table. A button with two crossed swords marks a battle on it.

1. The map unfolds in stop-motion, 12 poses per second, like the raiders. Then the button pops up.
2. Pressing the button makes a random battle behind the map. See [Battle.md](Battle.md#random-battles).
3. The map folds up, and the first turn starts.

`UCampaignMapWidget` (`Source/MyProject/Campaign/`) is the whole screen. `ABattleManager` shows it when **Start On Campaign Map** is on. Its pictures are the manager's **Campaign Map Texture** and **Battle Icon** settings.

`Tools/MakeCampaignMap.py` draws the map to `Art/Campaign/`, and it is imported into `Content/UI/Campaign/`. The folds and the place of the battle are in that script and in `CampaignMapWidget.cpp`, so change them together. The drawing is always the same: only the battle is random.

## Not built yet

- Going back to the map after a battle: VICTORY or DEFEAT stays on screen
- More than one place on the map, and moving between them
- Events
