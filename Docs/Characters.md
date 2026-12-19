# Characters

## Classes

Defined in `EUnitClass` (`Source/MyProject/Battle/BattleTypes.h`). Planned roles and item types are in [Description.md, section 4](Description.md#4-classes).

| Class | Status | Health | Attack | Defense | Move | Range |
|---|---|---|---|---|---|---|
| Warrior | In progress | 30 | 8 | 3 | 3 | 1 |
| Mage | Planned | | | | | |
| Ranger | Planned | | | | | |
| Paladin | Planned | | | | | |
| Cleric | Planned | | | | | |

Move and range are in hexes. Stats are set in `ABattleUnit::GetClassStats` (`Source/MyProject/Battle/BattleUnit.cpp`). Planned classes can be placed in a battle, but only have default values.

### Warrior

- **Role:** front-line melee
- **Abilities:** none yet
- **History:** originally named Fighter. A redirect in `Config/DefaultEngine.ini` keeps older saved levels working.

## Visuals

All classes share one placeholder. It is a cylinder, blue for allies and red for enemies.

## Characters

No individual characters yet.

## Enemies

No enemy types yet. Enemy units use the same classes and stats as allies.

## Entry template

Copy this for each new character or enemy. Leave out anything not decided yet.

```markdown
### Name

- **Type:** character or enemy
- **Class:**
- **Status:** planned, in progress or done
- **Description:**
- **Stats:**
- **Abilities:**
- **Usable items:**
- **Code and assets:**
```
