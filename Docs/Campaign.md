# Campaign

Design and undecided items are in [Description.md, section 7](Description.md#7-campaigns-runs).

## Campaign map

The game starts on the campaign map: an old, torn parchment that unfolds on a dark table. It shows the places of the campaign and the paths between them. Two crossed swords mark a battle, a campfire a rest site, a question mark something [unknown](Events.md), and a crown [the boss](#the-boss).

1. The map unfolds in stop-motion, 12 poses per second, like the raiders. Then the places pop up.
2. The party can go to any place that a path leads to from where it is. The campaign starts with a choice between the 3 battles on the left.
3. **Battle:** a random battle is made behind the map. See [Battle.md](Battle.md#random-battles). The map folds up, and the first turn starts. After a victory the map unfolds again.
4. **Rest site:** the party [rests](#rest-sites), and the map stays open.
5. **Question mark:** a random event, which can be a battle. See [Events.md](Events.md).
6. Winning the last battle completes the campaign.

A red ring shows where the party is. The paths it took are red, and the paths it can take now are dark. Places that cannot be chosen are faded. The health of each character is written at the bottom, with the number of [potions](Items.md#potions) and [cleanse flasks](Items.md#cleanse-flasks). Clicking a hurt character there gives it a potion. The **Equipment** button in the top right corner opens the [equipment screen](Attunements.md#the-screen).

## Paths

Every campaign has new paths, made by `FCampaign::Generate` from a seed that is written in the log. The rules are in `Source/MyProject/Campaign/Campaign.h`:

- The party goes through **10 places**, from left to right. It cannot go back.
- **Step 1** is a choice between 3 places, which are always battles.
- **Steps 2 to 9** follow the 3 paths that start there. Each has 3 places, one on each path.
- **Step 10** is [the boss](#the-boss). All 3 paths lead to it.
- **Side paths** let the party move to the path next to it on the way to the next step. Between two neighbouring paths there is a 50% chance of one at each step, up or down. The chance is a placeholder, `SidePathPercent` in the [config file](Events.md#changing-the-chances).
- **Rest sites:** each of the 3 paths has 1 to 3 of them, each number equally likely. They are at random steps from step 3 on, and never one straight after another, also not over a side path.
- **Question marks:** each of the 3 paths has 1 to 5 of them, in steps 2 to 9. Every place that is not a rest site has a 30% chance, and if that gives a path too few or too many, it gets the minimum or the maximum. See [Events.md](Events.md#question-marks).
- These numbers count for a path that goes straight on. A party that takes side paths can meet more, fewer or none.
- All of them are in the [config file](Events.md#changing-the-chances).
- Paths never cross, and every place can be reached and leads to the end.

## Early battles

Every battle in the first **3 places** has only [goblins](Characters.md#goblins), also when a question mark turns out to be a battle. There are as many as in any other battle, each picked at random from the 3 kinds. In places **4 to 6** they are mixed: half of the enemies, rounded down, are normal random enemies, and the others are goblins. So 2 enemies are one of each, and of 3 enemies 2 are goblins. From place 7 on there are only normal enemies. The numbers of places are placeholders.

The settings are **Early Enemies**, **Early Steps** and **Mixed Steps** on the `ABattleManager`.

## The boss

The last place is a battle against the [Goblin King](Characters.md#goblin-king), shown as a crown on the map. He starts alone and calls 2 goblins at half health, see [Battle.md](Battle.md#the-boss). Winning completes the campaign. Without an entry in **Bosses** on the `ABattleManager`, the last battle is like the others.

## Rest sites

A rest heals every character for 30% of their maximum health, rounded down, but not above the maximum. A [fallen](#wounds) character is healed too, and takes part again. The amount is the **Rest Heal Percent** setting on the `ABattleManager`.

| Class | A rest heals |
|---|---|
| Warrior | 9 |
| Wizard | 6 |
| Ranger | 7 |
| Paladin | 10 |

## In code

`UCampaignMapWidget` (`Source/MyProject/Campaign/`) is the whole screen. `ABattleManager` shows it when **Start On Campaign Map** is on. Its pictures are the manager's **Campaign Map Texture**, **Battle Icon**, **Rest Icon**, **Event Icon**, **Boss Icon** and **Potion Icon** settings. The manager holds the `FCampaign`, and carries out what is chosen in `GoToPlace`.

`Tools/MakeCampaignMap.py` draws the map to `Art/Campaign/`, and it is imported into `Content/UI/Campaign/`. The folds are in that script and in `CampaignMapWidget.cpp`, so change them together. The drawing is always the same: the widget draws the places and paths on top.

## Wounds

- After a victory every character keeps the health it has left, and starts the next battle with it.
- A character with 0 health has fallen. It takes no part in battles until it gets health back, from a rest, a [potion](Items.md#potions) or an event.
- A defeat ends the campaign. A new one starts with everyone at full health.

After a victory `KeepWounds` on the `ABattleManager` writes the health in the party's entries in the lineup, and `SpawnLineup` reads it. The level's own settings are not changed, so the next time the game starts everyone is healthy.

## Not built yet

- Starting a new campaign after a defeat or a completed campaign without starting the game again
- More events, and pictures for [those there are](Events.md#events-so-far)
