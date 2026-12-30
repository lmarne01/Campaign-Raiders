# Characters

## Classes

Defined in `EUnitClass` (`Source/MyProject/Battle/BattleTypes.h`). Planned roles and item types are in [Description.md, section 4](Description.md#4-classes).

| Class | Status | Health | Defense | Move | Initiative | Weapon |
|---|---|---|---|---|---|---|
| Warrior | In progress | 30 | 3 | 3 | 10 | Greatsword |
| Wizard | In progress | 20 | 1 | 3 | 8 | Staff |
| Ranger | In progress | 24 | 2 | 3 | 12 | Longbow |
| Paladin | In progress | 34 | 4 | 3 | 9 | Mace |
| Cleric | Planned | | | 3 | | |

Move is in hexes, and is the same for every class. The highest initiative acts first. Attack and reach come from the weapon, see [Items.md](Items.md). The weapon is chosen in the lineup, not set by the class. Stats are set in `ABattleUnit::GetClassStats` (`Source/MyProject/Battle/BattleUnit.cpp`). The Wizard, Ranger and Paladin numbers are placeholders chosen to start testing, not final decisions. The Cleric can be placed in a battle, but only its move is set, and its other numbers are default values.

### Warrior

- **Role:** front-line melee
- **Abilities:** none yet
- **History:** originally named Fighter. A redirect in `Config/DefaultEngine.ini` keeps older saved levels working.

### Wizard

- **Role:** ranged magic damage
- **Abilities:** none yet. Spells are not built, so it attacks with its staff.
- **History:** originally named Mage. The same redirect in `Config/DefaultEngine.ini` keeps older saved levels working.

### Ranger

- **Role:** ranged physical damage. It has the highest initiative, so it acts first.
- **Abilities:** none yet

### Paladin

- **Role:** melee with protection. It has the most health and defense, and acts after the Warrior.
- **Abilities:** none yet

## Visuals

Each class has a low-poly 3D model with a retro look, made of simple blocks with flat colours. Allies and enemies of a class use the same model. A disc under each unit shows its team: blue for allies, red for enemies.

| Class | Model | Look |
|---|---|---|
| Warrior | `SM_Warrior` | Steel helmet and breastplate, leather, a greatsword held upright |
| Wizard | `SM_Wizard` | Purple robe and pointed hat, white beard, a staff with a blue gem |
| Ranger | `SM_Ranger` | Green hood and sleeves, leather, a bow and a quiver |
| Paladin | `SM_Paladin` | White plate and full helm with gold crosses, a kite shield and a mace |
| Cleric | None | Shown as a cylinder in its team's colour |

The models are built by `Tools/MakeRaiderModels.py`, which writes them to `Art/Raiders/` as `.glb` files. To change a model, edit the script, run it with `python Tools/MakeRaiderModels.py`, and import the file again. All models share one palette of 16 colours, set at the top of the script.

The script also writes each model cut into parts, which the game moves to animate it. See [Animation.md](Animation.md). While nothing happens, each unit is turned 45 degrees towards the battle camera.

## Characters

No individual characters yet.

## Enemies

Later in the campaign, enemies use the same classes and stats as allies. The first enemies of their own are the goblins.

### Goblins

They are the enemies of the first 3 places of a [campaign](Campaign.md#early-battles), and half of those in the next 3. They are classes in `EUnitClass` too, but only meant for enemies. They are [monsters](Battle.md#monsters): they only get close and attack. Each is weaker than the raider it resembles. All numbers are placeholders.

| Goblin | Resembles | Health | Defense | Move | Initiative | Weapon | Attack | Reach |
|---|---|---|---|---|---|---|---|---|
| Goblin Warrior | Warrior | 14 | 2 | 3 | 7 | Goblin Sword | 5 | 1 |
| Goblin Axe Thrower | Ranger | 12 | 1 | 3 | 11 | Throwing Axes | 5 | 2 |
| Voodoo Goblin | Wizard | 10 | 0 | 3 | 6 | Poison Flasks | 1, and [poison](Battle.md#poison) | 2 |

- **Look:** green skin, a big head with long ears and a long nose, and 80% of a raider's size. The Warrior has an iron helmet, a round wooden shield and a short sword. The Axe Thrower has a red headband and spare axes on its back. The Voodoo Goblin has a bone mask, feathers and a flask in its hand.
- **The shield** is only part of the look and of the Warrior's higher defense. It has no skill.
- **Models:** `Tools/MakeGoblinModels.py` writes them to `Art/Goblins/`. They are built at a raider's size, and **Scale** in their `DA_Parts_` asset makes them smaller.

### Goblin King

- **Type:** enemy, the boss in the last place of a [campaign](Campaign.md#the-boss)
- **Class:** `GoblinKing` in `EUnitClass`, only meant for enemies
- **Status:** done. All numbers are placeholders
- **Description:** a big goblin with a gold crown, tusks, a red cape and a huge spiked club. 130% of a raider's size
- **Stats:** 70 health, 3 defense, 3 move, 5 initiative
- **Weapon:** King's Club, 10 attack, reach 1. It gives [Ground Slam](Skills.md#skills)
- **Behaviour:** a [monster](Battle.md#monsters) that uses Ground Slam when at least 2 of the player's units are next to it, and gets angry at half health. See [Battle.md](Battle.md#the-boss)
- **Code and assets:** `Content/Characters/DA_Parts_GoblinKing`, `Content/Weapons/DA_Weapon_KingsClub`, and `Tools/MakeGoblinModels.py`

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
