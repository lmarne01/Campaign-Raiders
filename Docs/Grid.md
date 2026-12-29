# Grid

## Coordinates

`FHexCoord` is an axial coordinate (`Q`, `R`) with a derived third value, `S = -Q - R`. It provides:

- `Neighbor(Direction)`: the adjacent hex in direction 0 to 5. Other values wrap around.
- `Distance(A, B)`: the number of steps between two hexes.
- `GetDirection(From, To)`: the direction, 0 to 5, that points best from one hex to another.
- `GetLine(From, Direction, Length)`: the hexes of a [line](Battle.md#lines), the nearest first.
- `GetCone(From, Direction, Length)`: the hexes of a [cone](Battle.md#cones).

It can be used as a `TMap` or `TSet` key. It knows nothing about world positions. It also does not know the grid's bounds, so a neighbour may be outside the grid.

## Layout

`AHexGridActor` builds a rectangular grid of pointy-top hexes, centred on the actor.

- A column and row convert to a hex with `Q = Col - Row / 2` (integer division) and `R = Row`.
- Columns run along local X and rows along local Y.

| Setting | Default | Meaning |
|---|---|---|
| `Width` | 5 | Number of columns |
| `Height` | 5 | Number of rows |
| `HexSize` | 100 cm | Centre to corner |

These are the C++ defaults. A level can override them, and `SetLayout` changes the size during play, for a random battle.

`SetLayout` also sets which hexes are blocked. A blocked hex is part of the grid (`Contains`), but no unit can be on it (`IsBlocked`). Each has an `EObstacleType`: Low or Tall. `HasClearShot` tells whether a tall one stops a shot between two hexes. See [Battle.md](Battle.md#obstacles-and-shots). A blocked hex shows one of the environment's models for its type. See [Environment.md](Environment.md#obstacles).

Hexes are drawn as debug lines: white, with hex (0, 0) in yellow. `DrawGrid` can be given a list of hexes to highlight: green shows where a unit can move, and red shows who it can attack. `SetFilledHex` fills one hex with a colour: gold shows whose turn it is. `SetAimArrow` adds an arrow from one hex to another, for aiming ranged attacks and skills. Like the outlines, the fill and the arrow are debug drawings, so they cast no shadow, and they are not drawn in a Shipping build.

## Finding hexes

- `HexToWorld`: the world position of a hex's centre.
- `WorldToHex`: the hex at a world position. It may be outside the grid.
- `Contains`: whether a hex is part of the grid.

The hexes a unit can reach depend on the other units, so `ABattleManager` works them out. See [Battle.md](Battle.md#moving).

## Camera

When `bAutoFrameCamera` is on and `BattleCamera` is assigned, the camera moves so the whole grid fits on screen.

| Setting | Default |
|---|---|
| `CameraPitch` | -50° |
| `CameraYaw` | -90° |
| `CameraPadding` | 100 cm |

With a yaw of -90°, the first column (allies) is on the left of the screen, the last column (enemies) is on the right, and the first row is at the top.

## Not built yet

- Cover and elevation
