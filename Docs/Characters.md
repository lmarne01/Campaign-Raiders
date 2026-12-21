# Characters

## Classes

Defined in `EUnitClass` (`Source/MyProject/Battle/BattleTypes.h`). Planned roles and item types are in [Description.md, section 4](Description.md#4-classes).

| Class | Status | Health | Defense | Move | Initiative | Weapon |
|---|---|---|---|---|---|---|
| Warrior | In progress | 30 | 3 | 3 | 10 | Greatsword |
| Wizard | In progress | 20 | 1 | 3 | 8 | Staff |
| Ranger | In progress | 24 | 2 | 4 | 12 | Longbow |
| Paladin | In progress | 34 | 4 | 3 | 9 | Mace |
| Cleric | Planned | | | | | |

Move is in hexes. The highest initiative acts first. Attack and reach come from the weapon, see [Items.md](Items.md). The weapon is chosen in the lineup, not set by the class. Stats are set in `ABattleUnit::GetClassStats` (`Source/MyProject/Battle/BattleUnit.cpp`). The Wizard, Ranger and Paladin numbers are placeholders chosen to start testing, not final decisions. The Cleric can be placed in a battle, but only has default values.

### Warrior

- **Role:** front-line melee
- **Abilities:** none yet
- **History:** originally named Fighter. A redirect in `Config/DefaultEngine.ini` keeps older saved levels working.

### Wizard

- **Role:** ranged magic damage
- **Abilities:** none yet. Spells are not built, so it attacks with its staff.
- **History:** originally named Mage. The same redirect in `Config/DefaultEngine.ini` keeps older saved levels working.

### Ranger

- **Role:** ranged physical damage, mobility. It is the fastest class and moves furthest.
- **Abilities:** none yet

### Paladin

- **Role:** melee with protection. It has the most health and defense, and acts after the Warrior.
- **Abilities:** none yet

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
