# Environment

## Environment data

`UBattlefieldEnvironment` is a data asset that sets the look of a battlefield. It is assigned to the `AHexGridActor`.

| Setting | Default | Meaning |
|---|---|---|
| `FloorMaterial` | None | Floor material. Without one, the engine's default material is used. |
| `FloorColor` | Green (0.10, 0.35, 0.10) | Passed to the material's `FloorColor` parameter, if it has one |
| `FloorMargin` | 200 cm | Extra floor beyond the edge of the grid |
| `LowObstacleMeshes` | None | Models for blocked hexes that shots go over |
| `TallObstacleMeshes` | None | Models for blocked hexes that stop shots |

The floor covers the grid plus its margin, and is extended to fill what the battle camera sees.

## Environments

| Environment | Asset |
|---|---|
| Grassland | `Content/Environments/DA_Env_Grassland` |

## Obstacles

Each blocked hex shows one model of its type.

| Type | Models in Grassland | Height |
|---|---|---|
| Low | Rock, group of rocks, stump | Under 75 cm, so that arrows, which fly at 78 cm, pass over them |
| Tall | Pine, tree, standing stone | 120 to 130 cm |

They are in `Content/Environments/Props/`. `Tools/MakePropModels.py` builds them and writes `Art/Props/SM_Grassland_Props.glb`. They fit in one hex, and the tall ones are still low enough not to hide the unit behind them. They have no collision, so the mouse finds the hexes and units behind them.

## Materials

| Asset | Use |
|---|---|
| `Content/Materials/M_Ground` | Ground material |

## Maps

| Map | Use |
|---|---|
| `Content/Maps/TemplateBattle` | Campaign map and battle. Opens by default in the editor and in the game. |

## Not built yet

- Props around the battlefield
- Choosing an environment at random
