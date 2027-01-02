# Skills

Design decisions are in [Description.md, section 5](Description.md#5-items-abilities-and-spells). Spells are skills too.

## How a skill is set up

`USkill` (`Source/MyProject/Skills/Skill.h`) is a data asset. Skill assets go in `Content/Skills/`.

| Setting | Meaning |
|---|---|
| `DisplayName` | The name, also in its [tooltip](Tooltips.md) |
| `Text` | The description in its tooltip. The numbers below it are added by themselves. No skill has one yet |
| `Icon` | The picture on the skill's button. Empty: the button shows the name |
| `Visuals` | Its projectile and impact effect. See [Animation.md](Animation.md#projectiles-and-effects) |
| `AllowedClasses` | The classes that can use it. Empty: every class |
| `Target` | Enemy, Ally (the user included) or Self |
| `Effect` | Damage, Heal or Buff |
| `bIsSpell` | Marks a spell. A damage spell does not use the weapon: its attack is its `Power`. The target's defense is still taken off, at least 1 |
| `Element` | Damage skills: the [element](Battle.md#elements) of the damage: None, Fire, Ice or Lightning |
| `DamagePercent` | Damage skills that are not spells, 150 by default. The skill's attack, in percent of the unit's weapon attack, rounded down. The damage is that attack minus the target's defense, at least 1, like an attack. For example, 150 with the Greatsword (8) gives 12. Unarmed, the attack is 0, so the damage is 1 |
| `Power` | Heal skills: the health given back, up to the maximum. Damage spells: the spell's attack |
| `BuffStat` | Buff skills: which [buff or debuff](Battle.md#buffs-and-debuffs) it gives |
| `BuffAmount` | Buff skills: how much. Negative for a debuff. Not used for those with a fixed strength, such as Fortify and Poison |
| `BuffTurns` | Buff skills: how many of the target's own turns it lasts. 0: the whole battle. See [Battle.md](Battle.md#buffs-and-debuffs) |
| `ExtraBuffs` | Buff skills: other buffs or debuffs that the target gets as well, each with its own number of turns |
| `HitDebuffs` | Damage skills: the [debuffs](Battle.md#debuffs) that every unit it hurts gets, each with its number of turns. A hit without damage gives none |
| `Push` | Damage skills: how many hexes every unit it hurts is [pushed](Battle.md#pushing) away from the user |
| `Range` | How far away the target can be, in hexes. Not used for Self |
| `Radius` | 0: the skill hits one unit. 1 or more: an area skill. It is aimed at a hex in range, and hits every enemy (or ally, for an Ally skill) within this many hexes of it. Not used for Self |
| `bCone` | The skill hits every enemy (or ally, for an Ally skill) in a [cone](Battle.md#cones) in front of the user. `Range` is its length, and `Radius` is not used. Not used for Self |
| `bLine` | The skill hits every enemy (or ally, for an Ally skill) in a straight [line](Battle.md#lines) from the user. `Range` is its length, and `Radius` is not used. Not used for Self or a cone |
| `bAroundUser` | The skill hits every enemy (or other ally, for an Ally skill) within `Range` of the user. See [Battle.md](Battle.md#around-the-user). `Radius` is not used. Not used for Self, a cone or a line |
| `Jumps`, `JumpRange` | After the chosen unit, the skill [jumps](Battle.md#jumps) to this many others, at most this many hexes from it. Not used for Self or an area skill |
| `Cooldown` | How many of the unit's own turns it must wait before using it again. 0: every turn |
| `UsesPerBattle` | How many times it can be used in one battle. 0: no limit |

A unit gets its weapon's skills first, then the skills from its entry in the battle's lineup. A skill listed twice is given once. A skill its class cannot use is left out, with a warning in the log. See [Battle.md](Battle.md#skills).

## Skills

| Skill | Classes | Target | Effect | Power or damage | Range | Cooldown | Uses per battle | Status |
|---|---|---|---|---|---|---|---|---|
| Second Wind | All | Self | Heal | 6 health | - | - | 1 | Built: `Content/Skills/DA_Skill_SecondWind` |
| Heavy Blow | Warrior | Enemy | Damage | 150% of the weapon (12 with the Greatsword) | 1 | 2 | No limit | Built: `Content/Skills/DA_Skill_HeavyBlow` |
| Aimed Shot | Ranger | Enemy | Damage | 150% of the weapon (9 with the Longbow) | 6 | 2 | No limit | Built: `Content/Skills/DA_Skill_AimedShot` |
| Firebolt | Wizard | Enemy | Spell. Comes with the Staff | 7 Fire, whatever the weapon | 3 | - | No limit | Built: `Content/Skills/DA_Skill_Firebolt` |
| Fireball | Wizard | Enemy, radius 1 | Spell. Damage to every enemy within 1 hex of the chosen hex. Allies are not hurt | 8 Fire, whatever the weapon | 4 | 3 | No limit | Built: `Content/Skills/DA_Skill_Fireball` |
| Shield Wall | Paladin | Self | Buff: [Fortify](Battle.md#buffs-and-debuffs), 50% less damage from hits, for 2 of its own turns | - | - | 4 | No limit | Built: `Content/Skills/DA_Skill_ShieldWall` |
| Flame Cone | Wizard | Enemies in a small cone | Spell. Hits the 3 hexes in front. Comes with the Flame Wand | 6 Fire | 1 | 2 | No limit | Built: `Content/Skills/DA_Skill_FlameCone` |
| Frost Cone | Wizard | Enemies in a large cone | Spell. Hits the 3 hexes in front and the 5 behind those. Comes with the Frost Wand | 6 Ice | 2 | 4 | No limit | Built: `Content/Skills/DA_Skill_FrostCone` |
| Chain Lightning | Wizard | Enemy | Spell. Also hits up to 2 other enemies within 2 hexes of the first. Comes with the Lightning Wand | 6 Lightning each | 3 | 3 | No limit | Built: `Content/Skills/DA_Skill_ChainLightning` |
| Faithful Shield | Paladin | Ally | Spell. Buff: +2 defense for 3 turns | - | 3 | 4 | No limit | Built: `Content/Skills/DA_Skill_FaithfulShield` |
| Healing Touch | Paladin, Cleric | Ally | Spell. Heal | 6 health | 1 | 3 | No limit | Built: `Content/Skills/DA_Skill_HealingTouch` |
| Mark Prey | Ranger | Enemy | Debuff: [Vulnerability](Battle.md#debuffs) for 2 turns | - | 5 | 4 | No limit | Built: `Content/Skills/DA_Skill_MarkPrey` |
| Frost Ray | Wizard | Enemy | Spell. Also -1 move range for 1 turn. Comes with the Frost Pendant | 5 Ice | 4 | 1 | No limit | Built: `Content/Skills/DA_Skill_FrostRay` |
| Lightning Bolt | Wizard | Enemies in a line | Spell. Hits a straight line of 5 hexes. Comes with the Lightning Wand | 8 Lightning | 5 | 3 | No limit | Built: `Content/Skills/DA_Skill_LightningBolt` |
| Lightning Barrier | All | Self | Spell. Buff: 8 [temporary health](Battle.md#buffs) and 2 thorns, for 2 of its own turns. Comes with the Lightning Ring | - | - | 3 | No limit | Built: `Content/Skills/DA_Skill_LightningBarrier` |
| Frost Armour | All | Self | Spell. Buff: 10 [temporary health](Battle.md#buffs) and 5 ice thorns for 1 turn, until its next turn starts. The thorns end earlier if the temporary health runs out. Comes with the Frost Ring | - | - | 6 | No limit | Built: `Content/Skills/DA_Skill_FrostArmour` |
| Shockwave | Wizard | Enemies next to it | Spell. Pushes each 1 hex away. Learned in an [event](Events.md#events-so-far) | 4 | 1 | 3 | No limit | Built: `Content/Skills/DA_Skill_Shockwave` |
| Ground Slam | [Goblin King](Characters.md#goblin-king) | Enemies next to it | Damage. Pushes each 1 hex away. Comes with the King's Club | 75% of the weapon (7 with the King's Club) | 1 | 3 | No limit | Built: `Content/Skills/DA_Skill_GroundSlam` |

All numbers from Flame Cone on are placeholders. Like Fireball, those skills do not hurt allies. No character has Faithful Shield, Healing Touch or Mark Prey yet: add them to its **Skills** in the lineup to try them. Mark Prey has no effect to look at yet, only its `VULNERABLE` chip.

## Filling in the list

[Skills.json](Content/Skills.json) holds the skills to edit them outside Unreal. The game does not read it: after a change, [run the script](README.md#content) that updates the assets. Copy an entry to add another, with a comma between entries.

| Field | Meaning |
|---|---|
| `id` | A short name without spaces. It becomes the name of the asset, such as `DA_Skill_HeavyBlow` |
| `name` | The name that the player sees |
| `text` | The description in the [tooltip](Tooltips.md). Names of skills and buffs in it become bold and are explained |
| `image` | Optional. Its picture: the name of a file in `Art/Icons/`, such as `"MyRing.png"`. Without it: `T_Icon_<id>.png`. See [the pictures](README.md#pictures) |
| `classes` | Who can use it, such as `["Wizard"]`. Empty: every class |
| `spell` | `true` for a spell |
| `target` | `Enemy`, `Ally` or `Self` |
| `effect` | One of the effects below |
| `range`, `radius`, `cooldown`, `usesPerBattle` | As in the settings above. `range` and `radius` are not used for `Self` |
| `cone` | `true` for a cone with the length of `range`. Can be left out for other skills |
| `line` | `true` for a line with the length of `range`. Can be left out for other skills |
| `aroundUser` | `true` to hit everyone within `range` of the user. Can be left out for other skills |
| `push` | Damage skills: how many hexes the units it hurts are pushed away. Can be left out for other skills |
| `jumps`, `jumpRange` | How many others it jumps to, and how far. Can be left out for other skills |
| `hitDebuffs` | Damage skills: what the units it hurts get, such as `[{ "stat": "MoveRange", "amount": -1, "turns": 1 }]`. Can be left out for other skills |
| `extraBuffs` | Buff skills: what the target gets as well, such as `[{ "stat": "Thorns", "amount": 2, "turns": 2 }]`. With `"whileTempHealth": true` it also ends when the temporary health is gone. Can be left out for other skills |
| `ownIdea` | Anything the other fields cannot say, in your own words. It has to be built first |

| Effect | Example |
|---|---|
| Damage of a spell | `{ "type": "Damage", "power": 8, "element": "Fire" }`. Without an element, leave `element` out |
| Damage of any other skill | `{ "type": "Damage", "weaponPercent": 150 }`. It can have an `element` too |
| Healing | `{ "type": "Heal", "power": 6 }` |
| A buff or debuff | `{ "type": "Buff", "stat": "Fortify", "amount": 0, "turns": 2 }`. The stats are the same as for [attunements](Attunements.md#effects) |

## Not built yet

- Skills that give the other newer buffs, such as immunity. The rules are built, but no skill uses them yet
- Enemies using every skill. [Smart enemies](Battle.md#smart-enemies) only use their weapon's ranged damage skills and heals on themselves, and monsters only skills around themselves
- Finding skills during a campaign in other ways than an event
