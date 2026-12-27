# Campaign

Design and undecided items are in [Description.md, section 7](Description.md#7-campaigns-runs).

## Campaign map

The game starts on the campaign map: an old, torn parchment that unfolds on a dark table. A button with two crossed swords marks a battle on it.

1. The map unfolds in stop-motion, 12 poses per second, like the raiders. Then the button pops up.
2. Pressing the button makes a random battle behind the map. See [Battle.md](Battle.md#random-battles).
3. The map folds up, and the first turn starts.
4. After a victory the map unfolds again, for another battle.

`UCampaignMapWidget` (`Source/MyProject/Campaign/`) is the whole screen. `ABattleManager` shows it when **Start On Campaign Map** is on. Its pictures are the manager's **Campaign Map Texture** and **Battle Icon** settings.

`Tools/MakeCampaignMap.py` draws the map to `Art/Campaign/`, and it is imported into `Content/UI/Campaign/`. The folds and the place of the battle are in that script and in `CampaignMapWidget.cpp`, so change them together. The drawing is always the same: only the battle is random.

## Wounds

- After a victory every character keeps the health it has left, and starts the next battle with it.
- A character with 0 health has fallen. It takes no part in battles until it gets health back.
- A defeat ends the campaign. A new one starts with everyone at full health.

After a victory `KeepWounds` on the `ABattleManager` writes the health in the party's entries in the lineup, and `SpawnLineup` reads it. The level's own settings are not changed, so the next time the game starts everyone is healthy.

## Not built yet

- Getting health back between battles. Until then only healing during a battle helps, and a fallen character stays out for the rest of the campaign
- Starting a new campaign after a defeat without starting the game again
- Progress: the map is the same after every victory. See [Battle.md](Battle.md#winning-and-losing)
- More than one place on the map, and moving between them
- Events
