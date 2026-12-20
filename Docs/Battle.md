# Battle

## Current state

A battle can be set up, but not played. Units are placed on the grid when the level starts, and the player can click hexes and select and move their own units. There are no turns or attacks yet.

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

Each `ABattleUnit` stores its team, class, stats, hex and whether it is alive. Its stats are filled in from its class when it is spawned, and are listed in [Characters.md](Characters.md). Only the move range is used so far.

## Mouse input

`ABattleManager` shows the mouse cursor and listens for left clicks. Clicking a hex shows its coordinates on screen and in the log. Clicks outside the grid show no coordinates.

## Selecting a unit

- Clicking one of the player's living units, on its body or its hex, selects it.
- Clicking anything else, including an enemy, clears the selection.
- While a unit is selected, the action menu is shown. It is the widget set in **Action Menu Class** on the `ABattleManager` in the level. The decided position for its buttons is the bottom centre of the screen.

The action menu is the widget `Content/WBP_ActionMenu`. Its Move button calls `StartMove` on the `ABattleManager`. The button must be named `Move_Button`, because the code finds it by that name to disable it when the unit has nowhere to move.

## Moving

1. The Move button calls `StartMove`, which highlights in green every hex the selected unit can reach.
2. Clicking a green hex moves the unit there at once, without animation. The unit stays selected.
3. Clicking anywhere else cancels the move and counts as a normal click.

A unit starts with steps equal to its move range. Each hex walked uses one step, and the steps can be split over several moves. A unit cannot leave the grid, and cannot stop on or pass through a hex occupied by any other unit. It takes the shortest way around, which can cost more steps or put a hex out of reach.

The Move button shows the steps left out of the steps per turn, such as `Move 2/3`. The code finds its text by the name `MoveButtonText`.

There are no turns yet. Steps are only filled when the unit is spawned, so a unit that has used them all cannot move again in that battle.

## Decided, not built yet

- **Turn order:** the whole party acts first, then all the enemies.
- **Actions:** each turn a unit can use its steps and do one action, such as an attack.
- **Damage:** attack minus the target's defense, at least 1. Attacks always hit.

## Not built yet

- Current health, and units being defeated
- Attacks
- Turns, including refilling steps
- Enemy AI
- Winning and losing

Undecided battle rules are marked **(open)** in [Description.md, section 8](Description.md#8-battles).

`Reference/CombatSystem/` holds an untested example of these features. It is not part of the game and is not compiled.
