# Items

Design and undecided items are in [Description.md, section 5](Description.md#5-items-abilities-and-spells).

## Weapons

`UWeapon` (`Source/MyProject/Items/Weapon.h`) is a data asset. A weapon decides the whole attack value and the reach of the unit holding it. The class adds nothing.

| Setting | Meaning |
|---|---|
| `Attack` | Attack value, before the target's defense |
| `Reach` | How far it can hit, in hexes |
| `Skills` | Skills that come with the weapon. The unit holding it gets them, before the skills from the lineup |
| `PoisonDamage`, `PoisonTurns` | Whoever is hit by an attack with it is [poisoned](Battle.md#poison). 0: no poison |
| `Visuals` | Its projectile and impact effect, such as the Longbow's arrow. See [Animation.md](Animation.md#projectiles-and-effects) |

A unit gets its weapon from its entry in the battle's lineup. See [Battle.md](Battle.md#setup).

| Weapon | Attack | Reach | Skills | Used by | Status |
|---|---|---|---|---|---|
| Greatsword | 8 | 1 | - | Warrior | Made: `Content/Weapons/DA_Weapon_Greatsword` |
| Staff | 5 | 1 | Firebolt | Wizard | Placeholder. Made: `Content/Weapons/DA_Weapon_Staff` |
| Longbow | 6 | 4 | - | Ranger | Placeholder. Made: `Content/Weapons/DA_Weapon_Longbow` |
| Mace | 7 | 1 | - | Paladin | Placeholder. Made: `Content/Weapons/DA_Weapon_Mace` |
| Goblin Sword | 5 | 1 | - | Goblin Warrior | Placeholder. Made: `Content/Weapons/DA_Weapon_GoblinSword` |
| Throwing Axes | 5 | 3 | - | Goblin Axe Thrower | Placeholder. Made: `Content/Weapons/DA_Weapon_ThrowingAxes` |
| Poison Flasks | 1 | 3 | - | Voodoo Goblin | Placeholder. Poisons for 2 damage, 2 turns. Made: `Content/Weapons/DA_Weapon_PoisonFlasks` |

**Unarmed:** a unit without a weapon has a weak attack. Its numbers are **(open)**. As a placeholder it has 0 attack and 1 reach, so it always does the minimum damage of 1.

## Potions

The party shares its potions. A potion heals a character for 30% of its maximum health, rounded down, but not above the maximum. That is as much as a [rest](Campaign.md#rest-sites).

- **Finding one:** a victory in a battle from the campaign map has a 50% chance to give one. "Found a potion" is shown below VICTORY. The last battle gives none, because the campaign is over.
- **In battle:** the potion button is the last one in the Skills list, and shows how many are left. The unit whose turn it is drinks it as its one action. It can only heal itself.
- **On the map:** the characters are at the bottom, with the number of potions. A small potion is next to each one that can drink, and clicking the character gives it one. A [fallen](Campaign.md#wounds) character can drink too, and takes part again.
- Nobody can drink at full health, so no potion is wasted.
- Enemies have no potions.

The settings are on the `ABattleManager`, under **Battle > Potions**: **Potions** (how many the party starts with, 0 for now), **Potion Heal Percent**, **Potion Chance Percent** and **Potion Visuals**. The picture is **Potion Icon**.

In code, `DrinkPotion` on the `ABattleManager` is the one in battle, `GivePotion` the one on the map, and `FindPotion` the reward.

## Not built yet

- Class restrictions: any unit can hold any weapon
- Finding, changing or losing weapons
- Other equipment, abilities and spells
