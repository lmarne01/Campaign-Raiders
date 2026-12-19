# Environment

## Environment data

`UBattlefieldEnvironment` is a data asset that sets the look of a battlefield. It is assigned to the `AHexGridActor`.

| Setting | Default | Meaning |
|---|---|---|
| `FloorMaterial` | None | Floor material. Without one, the engine's default material is used. |
| `FloorColor` | Green (0.10, 0.35, 0.10) | Passed to the material's `FloorColor` parameter, if it has one |
| `FloorMargin` | 200 cm | Extra floor beyond the edge of the grid |

The floor covers the grid plus its margin, and is extended to fill what the battle camera sees.

## Environments

| Environment | Asset |
|---|---|
| Grassland | `Content/Environments/DA_Env_Grassland` |

## Materials

| Asset | Use |
|---|---|
| `Content/Materials/M_Ground` | Ground material |
| `Content/Materials/NewMaterial` | Purpose not recorded |

## Maps

| Map | Use |
|---|---|
| `Content/Maps/TemplateBattle` | Battle map. Opens by default in the editor and in the game. |

## Not built yet

- Props around the battlefield
- Choosing an environment at random
