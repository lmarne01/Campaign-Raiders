# Items

Design and undecided items are in [Description.md, section 5](Description.md#5-items-abilities-and-spells).

## Weapons

`UWeapon` (`Source/MyProject/Items/Weapon.h`) is a data asset. A weapon decides the whole attack value and the reach of the unit holding it. The class adds nothing.

| Setting | Meaning |
|---|---|
| `Attack` | Attack value, before the target's defense |
| `Element`, `ElementalDamage` | Extra damage of an [element](Battle.md#elements), added to every hit with the weapon. No weapon has any yet |
| `Reach` | How far it can hit, in hexes |
| `Skills` | Skills that come with the weapon. The unit holding it gets them, before the skills from the lineup |
| `HitDebuffs` | [Debuffs](Battle.md#debuffs) that a unit gets when an attack with it hurts it, each with its number of turns |
| `Buffs` | [Buffs](Battle.md#buffs) that the unit holding it has from the start of the battle. No weapon has any yet |
| `Visuals` | Its projectile and impact effect, such as the Longbow's arrow. See [Animation.md](Animation.md#projectiles-and-effects) |

A unit gets its weapon from its entry in the battle's lineup. See [Battle.md](Battle.md#setup).

| Weapon | Attack | Reach | Skills | Used by | Status |
|---|---|---|---|---|---|
| Greatsword | 8 | 1 | - | Warrior | Made: `Content/Weapons/DA_Weapon_Greatsword` |
| Staff | 5 | 1 | Firebolt | Wizard | Placeholder. Made: `Content/Weapons/DA_Weapon_Staff` |
| Longbow | 6 | 4 | - | Ranger | Placeholder. Made: `Content/Weapons/DA_Weapon_Longbow` |
| Mace | 7 | 1 | - | Paladin | Placeholder. Made: `Content/Weapons/DA_Weapon_Mace` |
| Goblin Sword | 5 | 1 | - | Goblin Warrior | Placeholder. Made: `Content/Weapons/DA_Weapon_GoblinSword` |
| Throwing Axes | 5 | 2 | - | Goblin Axe Thrower | Placeholder. Made: `Content/Weapons/DA_Weapon_ThrowingAxes` |
| Poison Flasks | 1 | 2 | - | Voodoo Goblin | Placeholder. [Poisons](Battle.md#poison) for 1 turn. Made: `Content/Weapons/DA_Weapon_PoisonFlasks` |

**Unarmed:** a unit without a weapon has a weak attack. Its numbers are **(open)**. As a placeholder it has 0 attack and 1 reach, so it always does the minimum damage of 1.

## Potions

The party shares its potions. A potion heals a character for 30% of its maximum health, rounded down, but not above the maximum. That is as much as a [rest](Campaign.md#rest-sites).

- **Finding one:** a victory in a battle from the campaign map has a 50% chance to give a potion or a [cleanse flask](#cleanse-flasks), each equally likely. What was found is shown below VICTORY. The last battle gives none, because the campaign is over.
- **In battle:** the potion button comes after the skills in the Skills list, and shows how many are left. The unit whose turn it is drinks it as its one action. It can only heal itself.
- **On the map:** the characters are at the bottom, with the number of potions. A small potion is next to each one that can drink, and clicking the character gives it one. A [fallen](Campaign.md#wounds) character can drink too, and takes part again.
- Nobody can drink at full health, or in battle while [poisoned](Battle.md#poison), so no potion is wasted.
- Enemies have no potions.

The settings are on the `ABattleManager`, under **Battle > Potions**: **Potions** (how many the party starts with, 0 for now), **Potion Heal Percent** and **Potion Visuals**. The picture is **Potion Icon**. The chance to find one is in the [config file](Events.md#changing-the-chances).

In code, `DrinkPotion` on the `ABattleManager` is the one in battle, `GivePotion` the one on the map, and `FindPotion` the reward, also for cleanse flasks.

## Cleanse flasks

The party shares its cleanse flasks too. One removes **every [debuff](Battle.md#debuffs)** from the character that drinks it: poison, bleed, silence, vulnerability and lowered numbers. Its buffs stay, and it is not healed.

- **Finding one:** it shares the chance of the potions. Half of what is found after a victory is a cleanse flask.
- **In battle:** its button is the last one in the Skills list, and shows how many are left. The unit whose turn it is drinks it as its one action, and only for itself. A silenced unit can drink it, because it is not a skill.
- It cannot be drunk without a debuff, so none are wasted.
- **Poison and bleed** do their damage at the start of a turn, before the unit can drink. So a flask only stops the damage of later turns. Against the 1 turn of poison from a Voodoo Goblin it comes too late, but the unit can be healed again before its turn ends.
- Lost steps do not come back in the same turn, because steps are refilled at the start of a turn.
- It has no use on the map, because debuffs end with the battle. The map only shows how many there are.
- Enemies have none.

The settings are on the `ABattleManager`: **Cleanse Flasks** (how many the party starts with, 0 for now) and **Cleanse Visuals** under **Battle > Potions**, and the picture **Cleanse Icon**. How many of the finds are flasks is `CleanseSharePercent` in the [config file](Events.md#changing-the-chances).

In code, `DrinkCleanseFlask` on the `ABattleManager` uses one, and the one on the `ABattleUnit` removes the debuffs.

## Attunements

Equipment besides the weapon. A character can wear up to 3. See [Attunements.md](Attunements.md).

## Not built yet

- Class restrictions: any unit can hold any weapon
- Finding attunements, and the attunements themselves
- Finding, changing or losing weapons
- Other equipment, abilities and spells
