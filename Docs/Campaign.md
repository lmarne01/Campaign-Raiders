# Campaign

Design and undecided items are in [Description.md, section 7](Description.md#7-campaigns-runs).

## Campaign map

The game starts on the campaign map: an old, torn parchment that unfolds on a dark table. It shows the places of the campaign and the paths between them. Two crossed swords mark a battle, a campfire a rest site, and a question mark something [unknown](Events.md).

1. The map unfolds in stop-motion, 12 poses per second, like the raiders. Then the places pop up.
2. The party can go to any place that a path leads to from where it is. The campaign starts with the first place on the left.
3. **Battle:** a random battle is made behind the map. See [Battle.md](Battle.md#random-battles). The map folds up, and the first turn starts. After a victory the map unfolds again.
4. **Rest site:** the party [rests](#rest-sites), and the map stays open.
5. **Question mark:** a random event, which can be a battle. See [Events.md](Events.md).
6. Winning the last battle completes the campaign.

A red ring shows where the party is. The paths it took are red, and the paths it can take now are dark. Places that cannot be chosen are faded. The health of each character is written at the bottom, with the number of [potions](Items.md#potions) and [cleanse flasks](Items.md#cleanse-flasks). Clicking a hurt character there gives it a potion. The **Attunements** button in the top right corner opens the [attunement screen](Attunements.md#the-screen).

## Paths

Every campaign has new paths, made by `FCampaign::Generate` from a seed that is written in the log. The rules are in `Source/MyProject/Campaign/Campaign.h`:

- The party goes through **10 places**, from left to right. It cannot go back.
- The first and the last are a single battle. The last will be a boss later.
- In between there are 2 or 3 places to choose from at each step. This is a placeholder.
- There are **3 rest sites** on the map: one at step 3 or 4, one at step 6 or 7, and one at step 9, just before the last battle. The steps are a placeholder. A route may miss some or all of them.
- Some of the other places are question marks. How many is a placeholder, see [Events.md](Events.md#question-marks).
- Paths never cross, and every place can be reached and leads to the end.

## Early battles

Every battle in the first **3 places** has only [goblins](Characters.md#goblins), also when a question mark turns out to be a battle. There are as many as in any other battle, each picked at random from the 3 kinds. In places **4 to 6** they are mixed: half of the enemies, rounded down, are normal random enemies, and the others are goblins. So 2 enemies are one of each, and of 3 enemies 2 are goblins. From place 7 on there are only normal enemies. The numbers of places are placeholders.

The settings are **Early Enemies**, **Early Steps** and **Mixed Steps** on the `ABattleManager`.

## Rest sites

A rest heals every character for 30% of their maximum health, rounded down, but not above the maximum. A [fallen](#wounds) character is healed too, and takes part again. The amount is the **Rest Heal Percent** setting on the `ABattleManager`.

| Class | A rest heals |
|---|---|
| Warrior | 9 |
| Wizard | 6 |
| Ranger | 7 |
| Paladin | 10 |

## In code

`UCampaignMapWidget` (`Source/MyProject/Campaign/`) is the whole screen. `ABattleManager` shows it when **Start On Campaign Map** is on. Its pictures are the manager's **Campaign Map Texture**, **Battle Icon**, **Rest Icon**, **Event Icon** and **Potion Icon** settings. The manager holds the `FCampaign`, and carries out what is chosen in `GoToPlace`.

`Tools/MakeCampaignMap.py` draws the map to `Art/Campaign/`, and it is imported into `Content/UI/Campaign/`. The folds are in that script and in `CampaignMapWidget.cpp`, so change them together. The drawing is always the same: the widget draws the places and paths on top.

## Wounds

- After a victory every character keeps the health it has left, and starts the next battle with it.
- A character with 0 health has fallen. It takes no part in battles until it gets health back, from a rest, a [potion](Items.md#potions) or an event.
- A defeat ends the campaign. A new one starts with everyone at full health.

After a victory `KeepWounds` on the `ABattleManager` writes the health in the party's entries in the lineup, and `SpawnLineup` reads it. The level's own settings are not changed, so the next time the game starts everyone is healthy.

## Not built yet

- Starting a new campaign after a defeat or a completed campaign without starting the game again
- The boss at the end
- More events, and pictures for [those there are](Events.md#events-so-far)
