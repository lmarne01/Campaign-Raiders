# Campaign Raiders — Game Description

> Working title, taken from the repository name. Status: early concept. Items marked **(open)** are still to be decided.

## 1. Concept

Campaign Raiders is a **turn-based tactical roguelike**. The player leads a **party of 3 characters** through a **campaign**, one complete run. During a campaign the party finds equipment, abilities and spells that make it stronger, but those finds **last only for that campaign**. When the campaign ends, the run's loot is gone, and each character keeps only the **experience** they earned. That experience unlocks new options for future campaigns.

The main inspiration is **Spiral Knights**, with a different combat system: a raider party enters a dungeon, such as a forest or a cave, and meets battles and events along the way.

Battles take place on a **hex grid**, shown as retro, low-poly 3D characters in a 3D environment and viewed from an elevated, isometric-style camera.

## 2. Core loop

1. **Prepare:** pick 3 characters for the party and their starting items (from what has been unlocked).
2. **Campaign:** progress through the run, fighting battles and collecting equipment, abilities and spells.
3. **End of campaign:** the run ends (completed or failed). Run-only items are lost.
4. **Progress:** each character gains experience from the campaign, and that experience unlocks new starting items and/or items that can be found in future campaigns.
5. Start a new campaign.

## 3. The party

- A party always has **3 characters**.
- Characters are chosen from **5 classes**: Wizard, Ranger, Warrior, Paladin, Cleric.
- Each character progresses separately and keeps their experience across campaigns.
- **(open)** Can the party contain two characters of the same class?
- **(open)** Is a character a fixed person (a named Wizard), or can the player recruit multiple characters of a class?
- **Falling in battle:** a character who falls cannot take part in another battle of the campaign unless they regain health.
- **Wounds last:** after a victory each character keeps the health they have left for the next battle.
- **Regaining health between battles:** at rest sites, with potions, and in some events.

## 4. Classes

Each class can use **only specific types of items and skills**. That restriction makes party composition matter, and it decides which loot is useful to whom.

| Class | Role (initial idea) | Usable item / skill types **(open)** |
|---|---|---|
| Wizard | Ranged magic damage, area effects | e.g. staves, wands, spellbooks, arcane spells |
| Ranger | Ranged physical damage | e.g. bows, light armour, traps |
| Warrior | Front-line melee, durability | e.g. swords, axes, shields, heavy armour |
| Paladin | Melee with protection or support | e.g. maces, shields, heavy armour, holy abilities |
| Cleric | Healing and support magic | e.g. maces, light armour, divine spells |

The roles and item types above are a starting point for discussion, not final decisions.

## 5. Items, abilities and spells

- Found during a campaign: **equipment**, **abilities** and **spells**.
- Every item or skill has a **class restriction** (which classes can use it).
- **Run-scoped:** everything found during a campaign is lost when the campaign ends.
- **Weapons:** a character's weapon sets its whole attack value and its reach. The Warrior's first weapon is a **Greatsword**.
- **More weapons:** each is common, uncommon or rare, and is for certain classes. The Warrior and the Paladin share swords, axes, maces and hammers, the Ranger has bows, and the Wizard staves. They can be swapped on the campaign map, but not during a battle. See [Items.md](Items.md#the-players-weapons).
- **Weapons can grant skills:** the unit holding the weapon gets them. The **Staff** is a weak close weapon (5 attack, reach 1) and grants **Firebolt**, the Wizard's main ranged damage.
- **Unarmed:** a character without a weapon can still attack, but weakly. **(open)** The numbers of the unarmed attack.
- **Buffs and debuffs:** change what a unit can do. They come from skills and items, and last the whole battle unless they have a number of turns. **Fortify** halves the damage of every hit for a few turns. A buff counts down at the start of the unit's turn, and a debuff at the end.
- **Display:** buffs show as chips below the unit for now. Buttons are icons with tooltips. Later, statuses become icons with tooltips too.
- **Tooltips:** they explain what is under the mouse. Every keyword in them, such as a skill or a debuff, is bold and gets a box of its own beside the tooltip. See [Tooltips.md](Tooltips.md).
- **Elements:** skills and weapons can do **Fire**, **Ice** or **Lightning** damage. Elements only matter for bonuses: +2 Fire damage counts for skills and weapons that already do Fire damage. See [Battle.md](Battle.md#elements).
- **Themes of the elements:** new equipment and skills of an element follow its theme. **Fire** is straight damage. **Ice** slows enemies and protects its user. **Lightning** spreads to other enemies and scales with the Lightning equipment its holder has.
- **Skills:** every character has skills. Spells are skills too, used by the magic classes, and follow the same rules.
  - A skill is either for **specific classes** or for **all classes**.
  - Using a skill takes the unit's **one action** for the turn, instead of attacking. Afterwards the skill has a **cooldown**: it cannot be used again for a number of turns, set per skill. A skill can also be limited to a number of **uses per battle**.
  - **Second Wind** is for all classes, and can be used once per battle.
  - **Damage skills scale with the weapon:** a skill's attack is a percentage of the weapon's attack. For now every damage skill uses 150%, so Heavy Blow with the Greatsword (8) has 12 attack. The target's defense is then taken off, as for attacks.
  - **Spells have their own damage:** a damage spell does not scale with the weapon. Its attack is a fixed number set on the spell, and the target's defense is still taken off. Fireball's is 8.
  - Skill effects: **damage one target**, **damage an area**, **heal**, and **buff or debuff**. A damage skill can also give a debuff to whoever it hurts, or push them away (see [Battle.md](Battle.md#buffs-and-debuffs)).
  - For now, a character's skills are chosen in the battle's lineup, like its weapon.
- **Firebolt** (Wizard, from the Staff) is a spell with 7 attack, range 3 and no cooldown.
- **Silence:** a silenced unit cannot use skills. A Wizard can then only attack with its Staff.
- **Fireball** (Wizard) is a spell with 8 attack. It hits every enemy within 1 hex of a chosen hex, up to 4 hexes away. Allies are not hurt.
- **Shield Wall** (Paladin) gives itself the Fortify buff: 50% less damage for 2 turns, with a cooldown of 4.
- **Poison:** 5 damage at the start of each turn, whatever the defense, and no healing while it lasts. Its turns count down right after the damage, like those of bleed. A new poison adds its turns. The Voodoo Goblin's lasts 1 turn. See [Battle.md](Battle.md#poison).
- **Bleed:** at the start of each turn, 2% of the maximum health for every turn left. A new bleed adds its turns, so it also gets stronger.
- **Vulnerability:** hits do 50% more damage. Together with Fortify it cancels out.
- **Buffs and debuffs stack:** the same one twice adds up. Of Fortify, Vulnerability, Poison, Silence and Bleed only the turns add up.
- **Which buffs exist:** common: attack, defense, movement and temporary health. Uncommon: cooldown reduction, thorns, attack range and Fortify. Rare: attack speed and immunity to a number of hits.
- **Ice thorns:** thorns that do Ice damage, so bonuses to Ice damage are added. Frost Armour gives them together with 10 temporary health, both for 1 turn, and they end earlier when the temporary health runs out. Its cooldown is 6 turns. **(open)** The rarity of ice thorns.
- **Where they come from:** equipment will give the buffs and debuffs that nothing gives yet, once it is designed.
- **(open)** Which equipment gives which, how strong they are, and how long they last.
- **Rarity of weapons and attunements:** it decides how often they are found. The four starting weapons are **Basic**, which is never found.
- **(open)** What the rarity of a buff changes.
- **Which debuffs exist:** common: attack, defense, movement and attack range. Uncommon: poison and vulnerability. Rare: silence and bleed.
- **Potions:** a victory has a 50% chance to give a potion or a cleanse flask, each equally likely. A potion heals 30% of a character's maximum health. It can be drunk in battle, as the character's action, or used on the map on any character, also a fallen one. The party shares them. See [Items.md](Items.md#potions).
- **Cleanse flasks:** one removes every debuff from the character that drinks it, as its action in battle. It can only be used on itself. The party shares them. See [Items.md](Items.md#cleanse-flasks).
- **Attunements:** the first equipment besides weapons, with rules like in D&D. A character can have up to 3, and never the same one twice. The Artificer's Bag gives 2 more slots and takes one itself. They can be changed any time on the campaign map, but not during a battle. Spare ones are in a bag that the party shares, without a limit. Every victory gives a weapon or an attunement that someone in the party can use and that the party does not have yet: 65% common, 30% uncommon and 5% rare. **(open)** Whether they are found elsewhere too. See [Attunements.md](Attunements.md).
- **Synergies:** equipment can get stronger with the skills its holder has, for example more defense for every spell. It can count every skill, spells, one element, or one kind (damage, heal or buff), with a maximum for each item. Skills from weapons and attunements count too. An attunement can also count the attunements of an element that its holder wears, itself included, like the Lightning Necklace. A weapon can do that too, and counts itself, like the Lightning and the Frost Greatsword. **(open)** Which other equipment has one. See [Attunements.md](Attunements.md#synergies).
- **(open)** Categories and slots (weapon, armour, accessory, consumables, ...).
- **Learning skills:** an event can teach a character a skill for the rest of the campaign. The Wizard learns Shockwave from a book. Such an event does not come again once the skill is known.
- **(open)** How else abilities and spells are gained (loot, level-ups within the run, shops).
- **(open)** Rarity tiers besides basic, common, uncommon and rare.

## 6. Meta-progression (between campaigns)

- Each character earns **experience (XP)** per campaign.
- XP unlocks:
  - **starting items:** items the character can begin a campaign with, and/or
  - **findable items:** new items added to the pool that can drop during campaigns.
- **(open)** Exactly what XP unlocks, and how (levels, unlock tree, per-class unlock list). To be designed later.
- **(open)** Whether failed campaigns give reduced XP.

## 7. Campaigns (runs)

- Each campaign is a new run with **randomly generated battlefields**.
- The party explores **dungeons**. A dungeon can be any kind of place, such as a forest or a cave.
- Inside, the party meets **battles** and **events**.
- Depending on luck, the party can find equipment or **lose power**.
- **(open)** Is a campaign one dungeon or several?
- **(open)** What losing power means (lost items, lower stats, ...).
- **Campaign map:** an old map that unfolds, with places joined by paths that the player chooses between. Two crossed swords mark a random battle, a campfire a rest site, and a question mark something unknown. There are 3 paths, joined by random side paths. See [Campaign.md](Campaign.md).
- **Length:** the party goes through 10 places. The first is a choice between 3 battles, then 8 more follow along the 3 paths, and the last one is the boss. Winning it completes the campaign.
- **The boss:** the Goblin King. He starts alone. At half health he gets angry, which makes him stronger for the rest of the battle, and calls 2 goblins, once. When 2 or more of the player's units are next to him, he hits them all and pushes them away. See [Characters.md](Characters.md#goblin-king).
- **An easy start:** battles in the first 3 places only have goblins, and the next 3 mix goblins and normal enemies.
- **Rest sites:** 1 to 3 on each of the 3 paths. A rest heals every character for 30% of their maximum health, fallen ones too.
- **Question marks:** 1 to 5 on each of the 3 paths. Each is an event. 60% are common, 30% uncommon and 10% rare. One of the events of that rarity is then picked at random. An encounter is one of the events. More rarities may come later, such as epic. See [Events.md](Events.md).
- **Events:** a picture with a text and one or more choices. A choice can give a positive or negative effect, a piece of equipment, gold coins, access to a shady shop, and so on. A change of health and learning a skill are built so far.
- **The first events:** a common one heals the character that has lost the most health to full, an uncommon one does 5 damage to every character, another uncommon one teaches the Wizard Shockwave, and a rare one is an encounter.
- **When events take effect:** a good or bad event does its effect as soon as its text appears, and the player then goes on. An encounter waits until the player confirms it.
- **Dialogues:** a choice can open another page of the event, so a dialogue can go on or split. After a choice that starts a battle, it goes on once the battle is won. See [Events.md](Events.md#dialogues).
- **Tone of the events:** funny texts for the bad ones, and a kind text for the good ones.
- **(open)** Which other events there are, the pictures of all of them, what coins buy, and what the shady shop sells.
- **(open)** Whether an event can make a character fall. For now everyone keeps at least 1 health.
- **(open)** Whether there are also shops on the map.
- **A defeat ends the campaign:** a battle is lost when everyone who takes part has fallen.

## 8. Battles

- **Turn-based** tactical combat on a **hex grid** (axial coordinates).
- Battlefields are **randomly generated**: grid size, obstacles, enemies, starting hexes and environment vary per battle. The environment is not random yet.
- Each battlefield uses an **environment** (e.g. Grassland) that sets the look of the floor and the obstacles, and later the props around it.
- The camera frames the battlefield automatically, whatever its size.
- **Starting positions:** at the start of a battle, the party is placed in the left half of the grid and the enemies in the right half, on random hexes.
- **(open)** How many enemies there are. For now, as many as the party has characters, except in the boss battle.
- **Turn order:** allies and enemies are mixed in one order. The unit with the highest initiative acts first, and units act one at a time. Allies win ties against enemies.
- **Initiative:** a fixed value, not a roll. It comes from the unit's class, equipment and effects.
- **(open)** The initiative of the classes other than the Warrior (10), and who goes first when two units on the same side tie.
- **Movement:** every class moves the same distance, 3 hexes per turn.
- **Actions:** each turn a unit has steps equal to its move range, and can do one action such as an attack. Every hex moved uses one step, and the steps can be split over several moves.
- **Units block movement:** a unit cannot stop on or pass through a hex occupied by another unit, ally or enemy. It has to go around.
- **Damage:** attack minus the target's defense, at least 1. Attacks always hit.
- **Enemy behaviour:** there are two kinds of enemy. A **monster** only tries to get close and attack. A **non-monster** plays smarter.
- **Non-monsters** first try to defeat one of the player's units. If they cannot, melee ones with half their health or less heal themselves if they are able to, by any means they have. Only skills can heal so far; enemies may get potions later.
- **Ranged non-monsters** hit and run: they attack from a distance, then back off with half of the steps they have left, rounded down. A Wizard uses Firebolt for this.
- **Goblins** are monsters, and weaker than the raiders they resemble. There is a Goblin Warrior, a Goblin Axe Thrower and a Voodoo Goblin. See [Characters.md](Characters.md#goblins).
- **(open)** Which other enemies are monsters. For the demo every other random enemy is a non-monster.
- **End of a battle:** the player wins when every enemy is defeated, and loses when their whole party is.
- **Obstacles:** some hexes are blocked, and units cannot stop on them or pass through them. There are two types:
  - **Low**, such as rocks and stumps: attacks and skills go over them.
  - **Tall**, such as trees and standing stones: they also stop every projectile: ranged attacks and skills aimed at enemies, Fireball included. Heals and buffs are not stopped. An explosion is not stopped either: only the way to its hex has to be clear.
  - There is always a way between any two free hexes.
- **Aiming arrow:** while a ranged attack or skill is aimed, an arrow points from the unit to the hex or unit under the mouse, and shows whether it can be hit. It depends only on the reach, so a melee weapon that reaches further than 1 hex has it too.
- **Obstacle tooltips:** pointing at an obstacle shows its attributes. For now that is only its height.
- **(open)** Other attributes, such as flammable obstacles. Only an idea so far.
- **(open)** Other terrain effects (cover, elevation).

## 9. Presentation

- Low-poly 3D characters with a retro, PS1-like look: blocky shapes and flat colours. This replaced the earlier plan of 2D sprites.
- **Stop-motion animation:** poses are held and change 12 times per second, with a short freeze, a white flash, a smear and a small screen shake on hits. See [Animation.md](Animation.md).
- **(open)** Rendering style: clean, or low resolution with sharp pixels.
- 3D terrain and props.
- Elevated, isometric-style perspective camera.

## 10. Technical foundation (current state)

- Engine: Unreal Engine 5.9, C++ for core systems, Blueprints for presentation and iteration.
- Gameplay rules are kept separate from visuals: grid logic uses hex coordinates and never depends on 3D positions.
- Built so far:
  - `FHexCoord`: axial hex coordinate with neighbours and distance.
  - `AHexGridActor`: builds the grid, creates a floor, draws debug hex outlines and auto-frames the camera. It knows which hexes are blocked, and what stops a shot.
  - `UBattlefieldEnvironment`: data asset for a battlefield's look (floor material, colour, border margin, obstacle models).
  - `BattlefieldGenerator`: makes a random battlefield from a seed.
  - `FCampaign`: makes a campaign's places and paths from a seed, and keeps track of where the party is.
  - `UCampaignEvent`: data asset for an event behind a question mark, with its picture, text, choices and their effects.
  - `UCampaignMapWidget`: the old map that unfolds, with the places and paths.
  - `ABattleManager` and `ABattleUnit`: place a lineup of allies and enemies on the grid. Each unit gets the stats of its class, and the Warrior, Wizard, Ranger and Paladin have stats so far. Attack and reach come from its weapon (`UWeapon`). Units take turns in order of initiative. The player can move, attack and use skills with their unit whose turn it is. Enemies are monsters or smart (non-monsters).
