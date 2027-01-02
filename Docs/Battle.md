# Battle

## Current state

The game starts on the [campaign map](Campaign.md). A battle on it makes a random battlefield with obstacles, and places the party and random enemies on it. Units take turns in order of initiative. The player can move, attack and use skills with their own units. Enemies move and attack on their own. A battle ends when one side is defeated.

## Setup

`ABattleManager` has these settings to fill in on the actor in the level:

- **Start On Campaign Map:** on in `TemplateBattle`. The game starts on the [campaign map](Campaign.md), and the battle is random. When it is off, the lineup below is placed as it is and the battle starts at once.
- **Random Battlefield** and **Random Enemies:** see [Random battles](#random-battles).
- **Grid:** the `AHexGridActor` to fight on.
- **Lineup:** the units to place. Each entry has a team, a class, a starting column and row, a weapon, its skills, and for an enemy whether it is [Smart](#enemy-turns). A unit with no weapon is unarmed.
- **Action Menu Class:** the widget to show while a unit is selected.
- **Class Parts:** the model of each class in parts, so that it can be animated. See [Animation.md](Animation.md#parts).
- **Move, Attack, Skills and End Turn Icon:** the pictures on the action menu's buttons. A button without one keeps its text.
- **Campaign Map Texture**, **Battle Icon**, **Rest Icon**, **Event Icon** and **Boss Icon:** the pictures of the campaign map and its places.
- **Potion Icon:** the picture of a potion, on its button and on the campaign map. The other potion settings are in [Items.md](Items.md#potions).
- **Cleanse Icon:** the picture of a [cleanse flask](Items.md#cleanse-flasks), on its button.
- **Events:** the events that can happen at a question mark on the map. See [Events.md](Events.md).
- **Rest Heal Percent:** how much a [rest](Campaign.md#rest-sites) heals.
- **Class Models:** a still model, for a class without parts. A class with neither is shown as a cylinder. See [Characters.md](Characters.md#visuals).

When the lineup is placed:

1. **Column** and **Row** choose the starting hex. Column 0 is the left edge and row 0 the top row.
2. Allies must start in the left half of the grid and enemies in the right half. On a grid 5 wide, that is columns 0 to 1 for allies and 3 to 4 for enemies. The middle column of a grid with an odd width belongs to neither side.
3. An entry is skipped, with a warning in the log, if its hex is outside the grid, on the wrong side, blocked by an obstacle, or already occupied.

The lineup does not enforce the party size of 3 or limit duplicate classes.

## Units

Each `ABattleUnit` stores its team, class, stats, current health, hex, steps left, and whether it has used its action and is alive. Its stats are filled in from its class when it is spawned, and are listed in [Characters.md](Characters.md). It starts at full health.

A green bar above each unit shows how much of its health is left, without numbers. It is hidden when the unit is defeated.

## Turns

1. In each round, every living unit gets one turn. The highest initiative acts first, whichever side it is on.
2. On a tie allies act before enemies. Units on the same side then follow the lineup order, which is a placeholder.
3. When a unit's turn starts, it gets all its steps and its action back. Its buffs have one turn less, and [poison and bleed](#debuffs) do their damage, and then have one turn less too. The player's unit is also selected automatically, and its hex is filled in gold to show whose turn it is. The gold hex follows the unit when it moves, and is cleared when the battle ends.
4. The End Turn button calls `EndTurn` on the `ABattleManager`, which starts the next unit's turn. Steps and actions that were not used are lost. The debuffs of the unit whose turn ends have one turn less.

Enemies act one after another, each when the animation of the one before has ended. A unit defeated before its turn is skipped. The order is worked out again at the start of each round. Each turn is announced on screen and in the log.

## Mouse input

`ABattleManager` shows the mouse cursor and listens for left clicks. The battlefield can only be clicked after choosing an action with the Move, Attack or a skill button. At any other time clicks on it do nothing. Pointing at an obstacle shows its [tooltip](#obstacles-and-shots) at any time during a battle.

The engine gives the player a body, a grey ball in the middle of the level. It is hidden when a random battle starts, because it looks like an obstacle.

## Selected unit

- The player's unit whose turn it is gets selected automatically, and stays selected until its turn ends. Units cannot be selected by clicking.
- While a unit is selected, the action menu is shown. It is the widget set in **Action Menu Class** on the `ABattleManager` in the level. The decided position for its buttons is the bottom centre of the screen.

The action menu is the widget `Content/WBP_ActionMenu`. Its Move button calls `StartMove` on the `ABattleManager`. Its Attack button calls `StartAttack`, and its End Turn button calls `EndTurn`.

The code finds the parts of the widget by name, and logs a warning if one is missing:

| Name | Part | Used for |
|---|---|---|
| `Move_Button` | Button | Disabled when the unit has nowhere to move |
| `MoveButtonText` | Text | Shows the steps left, on the icon |
| `Attack_Button` | Button | Disabled when there is nobody to attack, or the unit has used its action |
| `End_Turn_Button` | Button | Ends the turn. The code only checks that it exists |
| `Skills_Button` | Button | Opens the list of skills. Disabled when the unit has no skills and the party has no potions or cleanse flasks |
| `Skill_Box` | Vertical Box | The dropdown list, with a button for each skill. Hidden while closed. It grows upwards from just above the Skills button |

The buttons show icons. The code puts them over the text that is in `WBP_ActionMenu` when the battle starts, so the widget still shows text in the editor. The tooltips of these four are the ones set in the widget. The icons are 16 by 16 pixels, written to `Art/Icons/` by `Tools/MakeIcons.py` and imported into `Content/UI/Icons/`.

## Random battles

`SetupRandomBattle` makes a battle from a seed. The seed is written in the log, and the same seed gives the same battle.

- **Party:** the allies in the lineup, except those who have [fallen](Campaign.md#wounds). Their column and row are not used.
- **Enemies:** as many as there are allies in the lineup, [fallen](Campaign.md#wounds) ones included, which is a placeholder. Each is picked at random from **Random Enemies**: a Warrior, Ranger, Paladin or Wizard with its weapon. The same one can be picked more than once. In `TemplateBattle` they are all [smart](#enemy-turns), and the Warrior and Paladin have Second Wind. If that list is empty, the enemies in the lineup are used. The first 3 places of a campaign use **Early Enemies** instead, and the next 3 use both, see [Campaign.md](Campaign.md#early-battles). The last place has [the boss](#the-boss), alone.
- **Battlefield:** made by `BattlefieldGenerator` within the limits in **Random Battlefield**. The numbers are placeholders:

| Setting | Limits |
|---|---|
| Columns | 8 to 12 |
| Rows | 6 to 10 |
| Blocked hexes | 8 to 18% of the grid |
| Tall obstacles | Each obstacle has a 50% chance to be tall. The others are low |

Allies start on random hexes in the left half and enemies in the right half, never on an obstacle. An obstacle that would cut the battlefield in two is left out, so every unit can always be reached.

## Moving

1. The Move button calls `StartMove`, which highlights in green every hex the selected unit can reach.
2. Clicking a green hex moves the unit there, hopping from hex to hex. The unit stays selected. The buttons are disabled until it has arrived.
3. Clicking anywhere else cancels the move.

A unit starts with steps equal to its move range. Each hex walked uses one step, and the steps can be split over several moves. A unit cannot leave the grid, and cannot stop on or pass through a hex that is occupied by any other unit or blocked by an obstacle. It takes the shortest way around, which can cost more steps or put a hex out of reach.

The Move button's icon shows the steps left out of the steps per turn, such as `2/3`.

Steps are refilled when the unit's next turn starts.

## Attacking

1. The Attack button calls `StartAttack`, which highlights in red every enemy the selected unit can attack.
2. Clicking one of those enemies attacks it. The damage and the enemy's remaining health are shown on screen and in the log.
3. Clicking anywhere else cancels the attack.

- **Range:** the enemy must be within the reach of the unit's weapon. Units and low obstacles do not block the attack, but a tall obstacle does. See [Obstacles and shots](#obstacles-and-shots).
- **Damage:** the weapon's attack minus the target's defense, at least 1. Attacks always hit. Weapons are listed in [Items.md](Items.md).
- **One action:** a unit can attack once per turn, before or after moving. [Attack speed](#buffs-and-debuffs) gives more attacks.
- **Defeat:** at 0 health a unit falls over and disappears, and no longer blocks its hex.

## Poison

[Poison](#debuffs) comes from the Voodoo Goblin's Poison Flasks, and lasts 1 turn.

- The unit loses 5 health at the start of its turn. The poison then has one turn less at once, so the goblin's poison is gone right after its damage.
- Potions and healing skills cannot be used on a unit while it is poisoned, so none are wasted. Smart enemies do not try to heal themselves either. With the goblin's 1 turn, that is only until the unit's own turn starts: in that turn it can heal.
- If it is poisoned again before that, the turns are added to those left, but it is still 5 damage per turn.
- Poison and bleeding can defeat a unit. Its turn is then skipped, and the battle can end.

In code, `SufferDebuffs` on the `ABattleManager` does the damage of poison and bleed when a turn starts.

## Obstacles and shots

A shot goes in a straight line from the middle of one hex to the middle of the other. If the line crosses a hex with a **tall** obstacle, the target cannot be chosen. When the line runs exactly along the edge between two hexes, the shot is stopped only if both have a tall obstacle.

- This counts for attacks and for skills aimed at enemies, for both sides. Skills on allies are not shots.
- Units next to each other can always hit each other.
- A [cone](#cones) or [line](#lines) needs a clear way to each unit that it hits.
- Any other area skill needs a clear way to the chosen hex. From there it hits everyone in its radius, also behind an obstacle. This includes Fireball, although it is shown flying in an arc.
- Low obstacles never stop a shot.

The rule is `AHexGridActor::HasClearShot`.

**Arrow:** while a ranged attack or skill is aimed, an arrow on the ground points from the user to the hex or unit under the mouse. It is orange where the attack or skill can be used, and grey where it cannot: too far, behind a tall obstacle, or nobody to hit. Only the distance counts, not the kind of weapon: anything that reaches further than the next hex has an arrow, also a melee weapon with a reach of 2 or more.

**Tooltip:** with the mouse on an obstacle, a box next to the cursor shows its attributes, one per line: `Tall: blocks shots` or `Low: shots pass over`. The lines come from `GetObstacleAttributes` in `Grid/ObstacleType.h`, so a new attribute is added there.

## Enemy turns

**Smart** on an enemy's entry in the lineup or in **Random Enemies** decides how it plays. Off, the default, makes it a monster. On makes it a smart enemy, which is a non-monster.

### Monsters


1. **Get close:** it walks towards the player's unit that takes the fewest steps to get in reach of, going around other units. It stops as soon as it can hit someone, so it also walks around a tall obstacle to get a clear shot, and stays where it is if it already does. If every way is blocked, it gets as close as it can.
2. **Attack:** it attacks the nearest of the player's units that it can hit. Between equally near units, the first in the lineup is chosen, which is a placeholder.

A monster that has a damage skill around itself uses it instead of attacking, if at least 2 of the player's units are in its range once it has walked. Only the [boss](#the-boss) has one.

### The boss

The [Goblin King](Characters.md#goblin-king) is a monster with two extras:

- **Ground Slam:** hits everyone next to it for 75% of its weapon's attack and pushes them 1 hex away. It then has to wait 3 turns. With only one unit next to it, it attacks.
- **Anger:** at the start of its first turn with half its health or less, it gets +2 attack for the rest of the battle and calls 2 goblins, picked at random from **Early Enemies**. They appear on the nearest free hexes, away from the party if possible, and act from the next round on. This does not use its action, so it also attacks in that turn. It happens once.

The battle is only won when the goblins are defeated too. The settings are **Bosses**, **Boss Helpers** and **Boss Anger** on the `ABattleManager`, and the numbers are placeholders.

### Smart enemies

1. **Choose the attack:** if a ready skill of its weapon reaches further than the weapon itself, it uses that skill. So a Wizard with the Staff uses Firebolt. Only damage skills aimed at a single enemy count. Otherwise it attacks with the weapon.
2. **Defeat someone:** if that attack can defeat one of the player's units this turn, walking included, it does that, even if another unit is nearer. If it can defeat several, it takes the one that needs the fewest steps.
3. **Heal:** if it cannot defeat anyone, has half its health or less, and its attack only reaches 1 hex, it heals itself if it is able to. For now that means any single-target healing skill it has ready that can be used on itself, such as Second Wind. Enemies have no potions. If they get them later, they can be added in `HealItself`. It then stays where it is. If it has no way to heal, it goes on to attack.
4. **Get close and attack:** like a monster, but with the reach of the attack it chose.
5. **Back off:** if it hit someone with an attack that reaches further than 1 hex, it walks away with half of the steps it has left, rounded down: 1 step if it has 2 or 3 left, and none if it has 1. It goes to the hex furthest from the player's nearest unit, and stays if no hex is further away.

An enemy that attacks from 1 hex away, such as a Warrior or Paladin, does not back off. Of the skills from its entry in the lineup, it only uses healing ones on itself.

The same rules apply to every enemy as to the player: steps, reach, damage, cooldowns and one action.

## Skills

The action menu's Skills button (`Skills_Button`) calls `ToggleSkillList` on the `ABattleManager`, which opens or closes a dropdown list of the selected unit's skills. The list is `Skill_Box`, a Vertical Box in `WBP_ActionMenu`, and the code fills it with a button for each skill. The list closes when a skill is chosen, when Move or Attack is pressed, and when the turn changes. The Skills button is disabled when the unit has no skills and the party has no potions or cleanse flasks.

Each skill's button shows the skill's icon, with the turns left on it while it is cooling down. Its [tooltip](Tooltips.md) explains the skill, and says when it is ready again or that it is used up. A skill without an icon shows its name on the button, with `(ready in 2)` or `(used)`. It is disabled when the skill cannot be used: the action is used, it is cooling down or used up, or nobody can be hit from where the unit stands.

1. Pressing a skill button highlights its targets: red for enemies, green for allies. A skill that targets only the user is used at once.
2. Clicking a highlighted unit uses the skill on it. The result is shown on screen and in the log, one line for each unit hit.
3. Clicking anywhere else cancels the skill.

An area skill, such as Fireball, highlights hexes instead: every hex in range whose area would hit at least one target, even an empty hex. Clicking one hits every target within the skill's radius of it. An area skill only hits the side it targets, so Fireball never hurts allies. It uses the action and starts the cooldown once, however many units it hits.

### Cones

A cone, such as Frost Cone, starts at the user and goes in one of the 6 directions. It covers the 3 hexes in front of the user, the 5 behind those, then 7, and so on. Its length is the number of these rows.

- **Aiming:** first the enemies that can be hit are highlighted. With the mouse on the battlefield, the hexes of the cone are shown instead, and turn towards the mouse. They are red if the cone would hit someone, and grey if not. Clicking uses it. Only the direction counts, not how far away the mouse is.
- **Who is hit:** every enemy in it, but no allies.
- **Obstacles:** a tall obstacle protects a unit behind it, by the same rule as for [shots](#obstacles-and-shots). A low one does not. Hexes with an obstacle, or behind a tall one, are not shown as part of the cone.
- Enemies do not use cones yet.

### Lines

A line, such as Lightning Bolt, starts at the user and goes straight in one of the 6 directions, as many hexes as its length. It works like a [cone](#cones): aiming, who is hit, obstacles, and enemies that do not use it yet. An enemy that is not in one of the 6 directions cannot be hit from where the user stands.

### Around the user

Shockwave hits every enemy next to the user at once, but no allies. There is nothing to aim: its button highlights the hexes around the user, and clicking any of them uses it.

### Pushing

A damage skill can push every unit it hurts straight away from the user, like Shockwave, which pushes 1 hex.

- **Who:** only a unit that took damage and is still standing, the same rule as for debuffs. So an immune unit is not pushed.
- **Something in the way:** an obstacle, another unit or the edge of the grid stops the push. The unit takes the normal damage and stays where it is.
- **Several in a row:** the furthest is pushed first, so that it makes room for the others.
- It costs the pushed unit none of its own steps.

In code, `PushTargets` on the `ABattleManager` does it, for both sides.

### Jumps

Chain Lightning is aimed at one enemy, like Firebolt, and then jumps to up to 2 others. Each takes the same damage, minus its own defense.

- **Who:** the enemies nearest to the first one, within the skill's jump range. Of those equally near, the one with the least health. They can be out of the skill's own range.
- **Obstacles:** a tall obstacle between the first enemy and another stops that jump, by the same rule as for [shots](#obstacles-and-shots).
- **Aiming:** with the mouse on an enemy that can be chosen, everyone who would be hit is highlighted, and the arrow points at the first.
- Enemies have no skill that jumps. If one gets it, it only hits its first target for now.

### Spread

A unit with Spread, such as the holder of the Lightning Greatsword, also hurts the enemies around its target.

- **When:** its weapon attack, or a skill that uses the weapon on one target, such as Heavy Blow, hurts an enemy. So nothing spreads from an immune target. Spells and area skills do not spread.
- **Who:** every other unit of the target's team that is next to the target. Nobody else is hurt.
- **How much:** each loses its amount, as Lightning damage. Like thorns, it is not a hit: defense, Fortify and immunity do not count, and it gives no debuffs. Bonuses to Lightning damage are not added.
- It can defeat a unit, and a defeated target still spreads. It does not spread on from there.

In code, `SpreadHit` on the `ABattleManager` does it, for both sides.

### Using a skill

Using a skill takes the unit's action for the turn, so it cannot also attack. Cooldowns count down at the start of each of the unit's turns. The skills are listed in [Skills.md](Skills.md).

## Elements

Damage can be **Fire**, **Ice** or **Lightning**, or have no element. An element only matters for bonuses to it: there are no weaknesses or resistances.

- **Skills:** a damage skill can have an element. All its damage is of that element. Fireball and Firebolt do Fire damage.
- **Weapons:** a weapon can have extra damage of one element. It is added to every hit with the weapon, such as the 4 Fire damage of the Blazing Greatsword. A weapon can also have an element without extra damage.
- **Bonuses**, such as +2 Fire damage from an [attunement](Attunements.md), only count for a skill or weapon that already does that damage.
- **Defense** is taken off once, from everything together. A weapon with 8 attack and 2 Fire damage does 8 + 2 - 3 = 7 to a target with 3 defense.
- **Skills that use the weapon**, such as Heavy Blow, also do the weapon's elemental damage. It is added after the 150%, so it is not multiplied. When the skill and the weapon have the same element, a bonus counts once.

## Buffs and debuffs

A buff or debuff comes from a skill, such as Shield Wall, or from a weapon or an [attunement](Attunements.md). Weapons and attunements can give buffs to the unit that has them, also [for every skill of a kind](Attunements.md#synergies), and debuffs to whoever its weapon attacks hurt. A damage skill can give debuffs to whoever it hurts, like Frost Ray, which slows. It does not give those of the weapon and the attunements. For now the Voodoo Goblin, Mark Prey and Frost Ray give debuffs: the plan is that equipment gives the others.

### Buffs

| Buff | Rarity | Chip | What it does |
|---|---|---|---|
| Attack | Common | `ATK` | Added to the attack value |
| Defense | Common | `DEF` | Added to the defense |
| Move range | Common | `MOVE` | Added to the steps per turn |
| Temporary health | Common | `TEMP HP` | Lost before the unit's own health, also to poison, bleeding and thorns. Healing does not bring it back, and it is gone after the battle |
| Cooldown reduction | Uncommon | `COOLDOWN` | A skill's cooldown is this much shorter when it is used, but at least 1, so it is never ready every turn. A skill without a cooldown is not changed, and neither is one that is already cooling down |
| Thorns | Uncommon | `THORNS` | Whoever hits the unit with a melee attack loses this much health for each hit, whatever its defense. That can defeat it |
| Ice thorns | - | `ICE THORNS` | Like thorns, but it is [Ice damage](#elements): the unit's bonuses to Ice damage are added. From Frost Armour |
| Attack range | Uncommon | `REACH` | Added to the reach of the weapon. Skills keep their own range |
| Attack speed | Rare | `ATTACKS` | This many extra weapon attacks each turn, besides the one action. They are used first, so the action is still there for a skill or potion |
| Fire, Ice or Lightning damage | Common | `FIRE`, `ICE`, `LIGHTNING` | Added to the attack of skills and weapons that already do that [damage](#elements). Anything else is not changed |
| Spread | - | `SPREAD` | When the unit's weapon hurts an enemy, every enemy next to that one loses this much health. See [Spread](#spread) |
| Fortify | Uncommon | `FORTIFY` | Hits do 50% less damage, for a number of turns. From Shield Wall. The defense is taken off first, then the damage is halved and rounded down, but it is at least 1. Poison and thorns are not hits, so they are not reduced. Neither is bleeding. The chip shows only the turns left, `FORTIFY (2)` |
| Immunity | Rare | `IMMUNE` | This many hits do no damage. A hit is an attack or a damage skill, spells included. Poison, bleeding and thorns are not hits. A hit that does no damage gives no debuffs either, but thorns still hurt the attacker |

### Debuffs

| Debuff | Rarity | Chip | What it does |
|---|---|---|---|
| Attack | Common | `ATK` | Taken off the attack value |
| Defense | Common | `DEF` | Taken off the defense |
| Move range | Common | `MOVE` | Taken off the steps per turn |
| Attack range | Common | `REACH` | Taken off the reach of the weapon. Skills keep their own range |
| Poison | Uncommon | `POISON` | 5 damage at the start of each of the unit's turns, whatever its defense. The unit cannot be healed while it is poisoned |
| Vulnerability | Uncommon | `VULNERABLE` | Hits do 50% more damage, after the defense, rounded down. Together with Fortify it cancels out, so hits do their normal damage |
| Silence | Rare | `SILENCE` | The unit cannot use skills, not even those of its weapon. It can still move, attack, and drink a potion or a cleanse flask |
| Bleed | Rare | `BLEED` | At the start of each of its turns, the unit loses 2% of its maximum health for every turn that is left, whatever its defense. Rounded down, but at least 1. So it is worst at first: with 30 health, 10 turns of bleeding do 6 damage, then 5, then 4 |

The first four are the buffs above with a negative amount. The strength of the others is always the same.

### Rules

The rarity is only a design decision so far: nothing in the game uses it yet.

**Melee** is an attack with a weapon whose own reach is 1, or a damage skill with range 1 that is not a spell. A melee weapon stays one with an attack range buff.

- **Stacking:** each use adds its own buff or debuff, so the same one twice adds up. Of Fortify, Vulnerability, Poison, Silence and Bleed only the turns add up. More turns make a bleed stronger, but not the others.
- **Duration:** a buff or debuff lasts the whole battle, unless it has a number of turns. Turns are the unit's own turns.
  - A **buff** counts down at the start of the unit's turn. Shield Wall used on the Paladin's turn protects it through the enemies' turns, until the start of its 2nd turn after that.
  - A **debuff** counts down at the end of the unit's turn, so 1 turn of slowness or silence lasts for one whole turn of the unit. **Poison and bleed** are the exception: they count down at the start of the turn, right after their damage.
- **While temporary health lasts:** a buff can also end when the unit has no temporary health left, whichever gave it, like the ice thorns of Frost Armour. The hit that takes the last of it still gets the thorns.
- **Removing debuffs:** a [cleanse flask](Items.md#cleanse-flasks) removes all of them from the unit that drinks it.
- **Move range:** steps are refilled at the start of a turn, so a move buff counts from the unit's next turn.
- **Lowest values:** attack, defense and move range cannot go below 0, and reach not below 1.
- **On screen:** a row of chips below the unit, one for each, e.g. `DEF +3 (2)`: the stat, the amount, and the turns left. Without turns, `DEF +3`, it lasts the whole battle. Those with a fixed strength only show their turns, e.g. `BLEED (3)`. Green for a buff, red for a debuff, purple for poison. The chips are a placeholder: later they will become icons with tooltips, like the buttons.

## Winning and losing

- **Victory:** every enemy is defeated.
- **Defeat:** every one of the player's units is defeated.

This is checked after every action: a move, an attack, End Turn, and each enemy turn. It does not depend on attacks, so effects that defeat a unit in another way will count too. When the battle ends, the turns stop, the action menu disappears, and a large VICTORY or DEFEAT is shown on screen. That text is a placeholder.

- After a **victory** in a battle from the campaign map, the text goes away after 3 seconds and the [campaign map](Campaign.md) unfolds again, to choose the next place. If an event goes on after the battle, its [next page](Events.md#dialogues) opens first. The party [keeps its wounds](Campaign.md#wounds), and every skill is ready again. It has a 50% chance to find a [potion or a cleanse flask](Items.md#potions), and always finds a [weapon or an attunement](Attunements.md#finding-them).
- After a victory in the **last place**, CAMPAIGN COMPLETE is shown instead of VICTORY, and stays on screen.
- A **defeat** ends the campaign, and DEFEAT stays on screen. For now a new campaign is started by starting the game again.
- When **Start On Campaign Map** is off, nothing happens after the text.

## Decided, not built yet

- **Initiative from equipment and effects:** only the class counts now. The rest can be added in `GetInitiative()` on `ABattleUnit`.

## Not built yet

- Rewards after a victory

Undecided battle rules are marked **(open)** in [Description.md, section 8](Description.md#8-battles).

`Reference/CombatSystem/` holds an untested example of these features. It is not part of the game and is not compiled.
