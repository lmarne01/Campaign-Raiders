# Battle

## Current state

A battle can be set up, but not played. Units are placed on the grid when the level starts, and the player can click hexes, but units do not react yet.

## Setup

`ABattleManager` has two settings to fill in on the actor in the level:

- **Grid:** the `AHexGridActor` to fight on.
- **Lineup:** the units to place. Each entry has a team, a class and a slot.

At the start of play:

1. Allies go in the leftmost column and enemies in the rightmost.
2. **Slot** is the row within that column. 0 is the first row.
3. An entry is skipped, with a warning in the log, if its slot does not exist or its hex is already occupied.

The lineup does not enforce the party size of 3 or limit duplicate classes.

## Units

Each `ABattleUnit` stores its team, class, stats, hex and whether it is alive. Its stats are filled in from its class when it is spawned, and are listed in [Characters.md](Characters.md). Nothing uses the stats yet.

## Mouse input

`ABattleManager` shows the mouse cursor and listens for left clicks. Clicking a hex shows its coordinates on screen and in the log. Clicks outside the grid are ignored. Clicking does not control units yet.

## Decided, not built yet

- **Turn order:** the whole party acts first, then all the enemies.
- **Actions:** each turn a unit can move once and do one action, such as an attack.
- **Damage:** attack minus the target's defense, at least 1. Attacks always hit.

## Not built yet

- Current health, and units being defeated
- Movement and attacks
- Turns
- Player control
- Enemy AI
- Winning and losing

Undecided battle rules are marked **(open)** in [Description.md, section 8](Description.md#8-battles).

`Reference/CombatSystem/` holds an untested example of these features. It is not part of the game and is not compiled.
