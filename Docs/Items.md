# Items

Design and undecided items are in [Description.md, section 5](Description.md#5-items-abilities-and-spells).

## Weapons

`UWeapon` (`Source/MyProject/Items/Weapon.h`) is a data asset. A weapon decides the whole attack value and the reach of the unit holding it. The class adds nothing.

| Setting | Meaning |
|---|---|
| `DisplayName`, `Text`, `Icon` | What the player sees on the [equipment screen](Attunements.md#the-screen) |
| `Rarity` | Common, Uncommon or Rare: how often it is [found](Attunements.md#finding-them). Basic: a starting weapon, which cannot be found |
| `AllowedClasses` | The classes that can use it. Empty: every class. In a battle, a weapon of another class is left out with a warning in the log |
| `Attack` | Attack value, before the target's defense |
| `Element`, `ElementalDamage` | Its [element](Battle.md#elements), and extra damage of it, added to every hit with the weapon. With an element and 0 extra damage, bonuses to that element still count |
| `Reach` | How far it can hit, in hexes |
| `Skills` | Skills that come with the weapon. The unit holding it gets them, before the skills from the lineup |
| `HitDebuffs` | [Debuffs](Battle.md#debuffs) that a unit gets when an attack with it hurts it, each with its number of turns |
| `Buffs` | [Buffs](Battle.md#buffs) that the unit holding it has from the start of the battle |
| `AttunementBuffs` | Buffs for every attunement of an element that the unit wears. The weapon [counts itself too](Attunements.md#counting-attunements) |
| `Visuals` | Its projectile and impact effect, such as the Longbow's arrow. See [Animation.md](Animation.md#projectiles-and-effects) |

A unit gets its weapon from its entry in the battle's lineup. See [Battle.md](Battle.md#setup).

### The player's weapons

[Weapons.json](Content/Weapons.json) holds them. All numbers but the Greatsword's are placeholders. The assets are `Content/Weapons/DA_Weapon_<id>`.

| Weapon | Rarity | Classes | Attack | Reach | Also |
|---|---|---|---|---|---|
| Greatsword | Basic | Warrior, Paladin | 8 | 1 | The Warrior starts with it |
| Mace | Basic | Warrior, Paladin | 7 | 1 | The Paladin starts with it |
| Longbow | Basic | Ranger | 6 | 4 | The Ranger starts with it |
| Staff | Basic | Wizard | 5 | 1 | Firebolt. The Wizard starts with it |
| Battle Axe | Common | Warrior, Paladin | 9 | 1 | - |
| Serrated Sword | Uncommon | Warrior, Paladin | 8 | 1 | Hits give [Bleed](Battle.md#debuffs) for 3 turns |
| Guardian Hammer | Uncommon | Warrior, Paladin | 7 | 1 | +1 defense |
| Blazing Greatsword | Rare | Warrior, Paladin | 8 | 1 | +4 Fire damage |
| Lightning Greatsword | Rare | Warrior, Paladin | 8 | 1 | 1 [Spread](Battle.md#spread) for every Lightning equipment: itself and the Lightning attunements. So 3 at most for now, because the Lightning Wand is only for the Wizard. Its element is Lightning, without extra damage |
| Frost Greatsword | Rare | Warrior, Paladin | 8 | 1 | +3 Ice damage, and 1 more for every Ice equipment, itself included. Hits slow by 1 hex for 1 turn. +1 defense |
| Storm Hammer | Uncommon | Warrior, Paladin | 7 | 1 | +3 Lightning damage |
| Hunting Bow | Common | Ranger | 7 | 4 | - |
| Farsight Bow | Uncommon | Ranger | 6 | 6 | - |
| Venom Bow | Rare | Ranger | 5 | 4 | Hits give [Poison](Battle.md#poison) for 1 turn |
| Ember Staff | Common | Wizard | 5 | 1 | Firebolt, and +1 to Fire damage |
| Crystal Staff | Uncommon | Wizard | 5 | 1 | Firebolt, and cooldowns are 1 shorter |
| Dragon Staff | Rare | Wizard | 5 | 1 | Firebolt, Flame Cone, and +2 to Fire damage |

- **No duplicates:** two weapons for the same classes cannot have the same attack, reach, element and effects. The test `MyProject.Content.Weapons` checks it.
- **Finding them:** after a victory, together with the attunements. See [Attunements.md](Attunements.md#finding-them). The four starting weapons cannot be found.
- **Swapping them:** on the [equipment screen](Attunements.md#the-screen) of the campaign map, not during a battle. The weapon that was held goes in the bag, so a character is never left without one.
- **Look:** a character shows the weapon it holds, set as **Held Model** on the weapon. A weapon without one, such as the goblins', shows the weapon of the character's own model. See [Animation.md](Animation.md#weapons).

### Filling in the list

The fields of [Weapons.json](Content/Weapons.json) are those of the [attunements](Attunements.md#filling-in-the-list), and these. After a change, [run the script](README.md#content) that updates the assets.

| Field | Meaning |
|---|---|
| `attack`, `reach` | As in the settings above |
| `element` | `Fire`, `Ice` or `Lightning` for a weapon with that element. Empty: none |
| `image` | Optional. Its picture: the name of a file in `Art/Icons/`, such as `"MyRing.png"`. Without it: `T_Icon_<id>.png`. See [the pictures](README.md#pictures) |
| `elementalDamage` | How much extra damage. 0 without an element |

A new weapon that shoots also needs its **Visuals**, for example copied from the Longbow. To be found, it has to be added to **Equipment Finds**.

### Goblin weapons

They have no class, and the player cannot get them.

| Weapon | Attack | Reach | Skills | Used by | Status |
|---|---|---|---|---|---|
| Goblin Sword | 5 | 1 | - | Goblin Warrior | Placeholder. Made: `Content/Weapons/DA_Weapon_GoblinSword` |
| Throwing Axes | 5 | 2 | - | Goblin Axe Thrower | Placeholder. Made: `Content/Weapons/DA_Weapon_ThrowingAxes` |
| Poison Flasks | 1 | 2 | - | Voodoo Goblin | Placeholder. [Poisons](Battle.md#poison) for 1 turn. Made: `Content/Weapons/DA_Weapon_PoisonFlasks` |
| King's Club | 10 | 1 | [Ground Slam](Skills.md#skills) | [Goblin King](Characters.md#goblin-king) | Placeholder. Made: `Content/Weapons/DA_Weapon_KingsClub` |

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
- **Poison and bleed** do their damage at the start of a turn, before the unit can drink. So a flask only stops the damage of later turns. The 1 turn of poison from a Voodoo Goblin is already gone by then.
- Lost steps do not come back in the same turn, because steps are refilled at the start of a turn.
- It has no use on the map, because debuffs end with the battle. The map only shows how many there are.
- Enemies have none.

The settings are on the `ABattleManager`: **Cleanse Flasks** (how many the party starts with, 0 for now) and **Cleanse Visuals** under **Battle > Potions**, and the picture **Cleanse Icon**. How many of the finds are flasks is `CleanseSharePercent` in the [config file](Events.md#changing-the-chances).

In code, `DrinkCleanseFlask` on the `ABattleManager` uses one, and the one on the `ABattleUnit` removes the debuffs.

## Attunements

Equipment besides the weapon. A character can wear up to 3, or more with the [Artificer's Bag](Attunements.md#the-artificers-bag). A victory can give one. See [Attunements.md](Attunements.md).

## Not built yet

- Losing weapons
- Other equipment, abilities and spells
