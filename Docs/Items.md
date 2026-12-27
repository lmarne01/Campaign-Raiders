# Items

Design and undecided items are in [Description.md, section 5](Description.md#5-items-abilities-and-spells).

## Weapons

`UWeapon` (`Source/MyProject/Items/Weapon.h`) is a data asset. A weapon decides the whole attack value and the reach of the unit holding it. The class adds nothing.

| Setting | Meaning |
|---|---|
| `Attack` | Attack value, before the target's defense |
| `Reach` | How far it can hit, in hexes |
| `Skills` | Skills that come with the weapon. The unit holding it gets them, before the skills from the lineup |
| `Visuals` | Its projectile and impact effect, such as the Longbow's arrow. See [Animation.md](Animation.md#projectiles-and-effects) |

A unit gets its weapon from its entry in the battle's lineup. See [Battle.md](Battle.md#setup).

| Weapon | Attack | Reach | Skills | Used by | Status |
|---|---|---|---|---|---|
| Greatsword | 8 | 1 | - | Warrior | Made: `Content/Weapons/DA_Weapon_Greatsword` |
| Staff | 5 | 1 | Firebolt | Wizard | Placeholder. Made: `Content/Weapons/DA_Weapon_Staff` |
| Longbow | 6 | 4 | - | Ranger | Placeholder. Made: `Content/Weapons/DA_Weapon_Longbow` |
| Mace | 7 | 1 | - | Paladin | Placeholder. Made: `Content/Weapons/DA_Weapon_Mace` |

**Unarmed:** a unit without a weapon has a weak attack. Its numbers are **(open)**. As a placeholder it has 0 attack and 1 reach, so it always does the minimum damage of 1.

## Not built yet

- Class restrictions: any unit can hold any weapon
- Finding, changing or losing weapons
- Other equipment, abilities and spells
