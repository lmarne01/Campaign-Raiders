# Architecture

All C++ code is in one module, `MyProject`, under `Source/MyProject/`.

## Classes

| Type | Folder | Kind | Responsibility |
|---|---|---|---|
| `FHexCoord` | `Grid/` | Struct | Hex coordinate, neighbours and distance |
| `AHexGridActor` | `Grid/` | Actor | Builds the grid, converts between hexes and world positions, draws the floor and hexes, frames the camera |
| `UBattlefieldEnvironment` | `Environment/` | Data asset | Look of a battlefield |
| `ABattleManager` | `Battle/` | Actor | Spawns the lineup, tracks the units and handles mouse clicks |
| `ABattleUnit` | `Battle/` | Actor | One unit: team, class, stats, hex, alive or not, and its placeholder body. Also sets each class's stats |
| `EBattleTeam` | `Battle/` | Enum | Ally or Enemy |
| `EUnitClass` | `Battle/` | Enum | Mage, Ranger, Warrior, Paladin, Cleric |
| `FUnitStats` | `Battle/` | Struct | Health, attack, defense, move range, attack range |
| `FBattleUnitSpawn` | `Battle/` | Struct | One lineup entry: team, class, slot |

## How they relate

- `ABattleManager` refers to one `AHexGridActor` and owns the `ABattleUnit` actors it spawns.
- `AHexGridActor` refers to one `UBattlefieldEnvironment` and one camera.
- `Grid/` does not depend on `Battle/`.

## Startup order

Actors' `BeginPlay` can run in any order, so `ABattleManager` calls `Grid->BuildGrid()` before placing units. `BuildGrid()` must stay safe to call more than once.

## Tests

Tests use Unreal's Automation system and live in `Source/MyProject/Tests/`. Run them in the editor from **Tools → Session Frontend → Automation**.

| Test | Checks |
|---|---|
| `MyProject.Grid.HexDistance` | `FHexCoord::Distance` and `Neighbor` |
| `MyProject.Grid.WorldToHex` | `AHexGridActor::WorldToHex`, `HexToWorld` and `Contains` |

## Principles

- Gameplay rules are separate from visuals. Rules use `FHexCoord`, and only presentation code uses 3D positions.
- Core systems are in C++. Blueprints are for presentation and iteration.
