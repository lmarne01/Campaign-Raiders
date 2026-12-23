# Skills

Design decisions are in [Description.md, section 5](Description.md#5-items-abilities-and-spells). Spells are skills too.

## How a skill is set up

`USkill` (`Source/MyProject/Skills/Skill.h`) is a data asset. Skill assets go in `Content/Skills/`.

| Setting | Meaning |
|---|---|
| `DisplayName` | Shown on the skill's button |
| `AllowedClasses` | The classes that can use it. Empty: every class |
| `Target` | Enemy, Ally (the user included) or Self |
| `Effect` | Damage or Heal |
| `DamagePercent` | Damage skills only, 150 by default. The skill's attack, in percent of the unit's weapon attack, rounded down. The damage is that attack minus the target's defense, at least 1, like an attack. For example, 150 with the Greatsword (8) gives 12. Unarmed, the attack is 0, so the damage is 1 |
| `Power` | Heal skills only. The health given back, up to the maximum |
| `Range` | How far away the target can be, in hexes. Not used for Self |
| `Cooldown` | How many of the unit's own turns it must wait before using it again. 0: every turn |
| `UsesPerBattle` | How many times it can be used in one battle. 0: no limit |

A unit gets its skills from its entry in the battle's lineup. A skill its class cannot use is left out, with a warning in the log. See [Battle.md](Battle.md#skills).

## Skills

| Skill | Classes | Target | Effect | Power or damage | Range | Cooldown | Uses per battle | Status |
|---|---|---|---|---|---|---|---|---|
| Second Wind | All | Self | Heal | 6 health | - | - | 1 | Built: `Content/Skills/DA_Skill_SecondWind` |
| Heavy Blow | Warrior | Enemy | Damage | 150% of the weapon (12 with the Greatsword) | 1 | 2 | No limit | Built: `Content/Skills/DA_Skill_HeavyBlow` |
| Aimed Shot | Ranger | Enemy | Damage | 150% of the weapon (9 with the Longbow) | 6 | 2 | No limit | Built: `Content/Skills/DA_Skill_AimedShot` |
| Fireball | Wizard | Enemy | Damage to every enemy within 1 hex of the chosen hex | 150% of the weapon (10 with the Staff) | 4 | 3 | No limit | Proposed. Needs area damage |
| Shield Wall | Paladin | Self | +3 defense for 2 of its own turns | - | - | 4 | No limit | Proposed. Needs buffs |

## Not built yet

- Area damage
- Buffs and debuffs. Buffs will stack: the same buff twice adds up.
- Enemies using skills: monsters only move and attack
- Finding skills during a campaign
