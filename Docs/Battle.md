# Battle

## Current state

A battle can be set up, but not played. Units are placed on the grid when the level starts, and the player can click hexes and select their own units, but selected units cannot do anything yet.

## Setup

`ABattleManager` has three settings to fill in on the actor in the level:

- **Grid:** the `AHexGridActor` to fight on.
- **Lineup:** the units to place. Each entry has a team, a class and a slot.
- **Action Menu Class:** the widget to show while a unit is selected.

At the start of play:

1. Allies go in the leftmost column and enemies in the rightmost.
2. **Slot** is the row within that column. 0 is the first row.
3. An entry is skipped, with a warning in the log, if its slot does not exist or its hex is already occupied.

The lineup does not enforce the party size of 3 or limit duplicate classes.

## Units

Each `ABattleUnit` stores its team, class, stats, hex and whether it is alive. Its stats are filled in from its class when it is spawned, and are listed in [Characters.md](Characters.md). Nothing uses the stats yet.

## Mouse input

`ABattleManager` shows the mouse cursor and listens for left clicks. Clicking a hex shows its coordinates on screen and in the log. Clicks outside the grid show no coordinates.

## Selecting a unit

- Clicking one of the player's living units, on its body or its hex, selects it.
- Clicking anything else, including an enemy, clears the selection.
- While a unit is selected, the action menu is shown. It is the widget set in **Action Menu Class** on the `ABattleManager` in the level. The decided position for its buttons is the bottom centre of the screen.

The action menu is the widget `Content/WBP_ActionMenu`. It has a Move button, which does not do anything yet.

## Decided, not built yet

- **Turn order:** the whole party acts first, then all the enemies.
- **Actions:** each turn a unit can move once and do one action, such as an attack.
- **Damage:** attack minus the target's defense, at least 1. Attacks always hit.

## Not built yet

- Current health, and units being defeated
- Movement and attacks
- Turns
- Player control, apart from selecting a unit
- Enemy AI
- Winning and losing

Undecided battle rules are marked **(open)** in [Description.md, section 8](Description.md#8-battles).

`Reference/CombatSystem/` holds an untested example of these features. It is not part of the game and is not compiled.
