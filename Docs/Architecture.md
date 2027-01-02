# Architecture

All C++ code is in one module, `MyProject`, under `Source/MyProject/`.

## Classes

| Type | Folder | Kind | Responsibility |
|---|---|---|---|
| `FHexCoord` | `Grid/` | Struct | Hex coordinate, neighbours and distance |
| `AHexGridActor` | `Grid/` | Actor | Builds the grid, converts between hexes and world positions, draws the floor and hexes, fills one hex, knows which hexes are blocked, shows their obstacles and tells what stops a shot, frames the camera |
| `EObstacleType` | `Grid/` | Enum | Low or Tall |
| `UBattlefieldEnvironment` | `Environment/` | Data asset | Look of a battlefield |
| `ABattleManager` | `Battle/` | Actor | Spawns the lineup, tracks the units, handles mouse clicks and the selected unit, shows the action menu, runs the turns in order of initiative, decides what enemies do, ends the battle, and checks and carries out moves, attacks and skills |
| `ABattleUnit` | `Battle/` | Actor | One unit: team, class, stats, health, hex, steps left, action used, alive or not, its model or rig, team marker and health bar. Without a model it shows a cylinder. Holds its skills and their cooldowns, uses them, and heals. Holds its buffs, and adds them to its stats. Calculates damage. Also sets each class's stats |
| `BattlefieldGenerator`, `FBattlefieldSettings`, `FBattlefield` | `Battle/` | Functions, structs | Makes a random battlefield: size, blocked hexes and starting hexes. Rules only |
| `FCampaign`, `FCampaignPlace`, `ECampaignPlace` | `Campaign/` | Structs, enum | The places and paths of a campaign, and where the party is. Rules only |
| `UCampaignMapWidget`, `UCampaignPlaceButton`, `UCampaignCharacterButton` | `Campaign/` | Widgets | The old map that unfolds, with the places, paths, the party's health and its potions. Made entirely in C++ |
| `FMapCharacter` | `Campaign/` | Struct | What the map shows of one character |
| `UCampaignEvent`, `FEventChoice` | `Campaign/` | Data asset, struct | An event: title, text, picture, the effects it starts with, and choices, each with its own effects. See [Events.md](Events.md) |
| `UEventEffect`, `UEventHealthEffect`, `UEventDamageEffect`, `UEventHealMostDamagedEffect`, `UEventLearnSkillEffect`, `UEventBattleEffect` | `Campaign/` | Objects | What a choice does. `UEventEffect` is the base class, with one class for each kind of effect |
| `UCampaignSettings`, `FEventRarityChance` | `Campaign/` | Settings, struct | The chances of the campaign: potions and cleanse flasks, equipment, question marks, the limits of the map, and the rarities of events and equipment. From `Config/DefaultGame.ini` |
| `UCampaignEventWidget`, `UEventChoiceButton` | `Campaign/` | Widgets | The screen of an event, on top of the map. Made entirely in C++ |
| `UBattleAnimator` | `Battle/` | Component | On the `ABattleManager`. Plays moves, attacks and skills one after another, 12 frames per second, with their projectiles and effects |
| `FActionVisuals`, `EImpactMotion` | `Battle/` | Struct, enum | The projectile and impact model of a `UWeapon` or `USkill`. The rules do not use it |
| `ButtonIcon` | `Battle/` | Function | Puts an icon and a small number on a button |
| `URaiderRig` | `Battle/` | Component | On each `ABattleUnit`. Holds the parts of its model and puts them in a pose |
| `RaiderPose`, `FRaiderPose`, `ERaiderClip` | `Battle/` | Functions, struct, enum | The pose of every clip in every frame. Only numbers |
| `URaiderParts` | `Battle/` | Data asset | The parts of one class's model |
| `UHealthBarWidget` | `Battle/` | Widget | The health bar above a unit. Made entirely in C++, without a widget Blueprint |
| `UStatusChipsWidget` | `Battle/` | Widget | The row of buff chips below a unit. Made entirely in C++ |
| `EBattleTeam` | `Battle/` | Enum | Ally or Enemy |
| `EBattleResult` | `Battle/` | Enum | Ongoing, Victory or Defeat |
| `EUnitClass` | `Battle/` | Enum | Wizard, Ranger, Warrior, Paladin, Cleric, and the goblins: Goblin Warrior, Goblin Axe Thrower, Voodoo Goblin |
| `FUnitStats` | `Battle/` | Struct | Health, defense, move range and initiative of a class |
| `UWeapon` | `Items/` | Data asset | Attack value, reach, skills and buffs of a weapon, and the debuffs of its hits |
| `UEquipment` | `Items/` | Data asset, abstract | The parent of `UWeapon` and `UAttunement`: name, rarity, classes, text, icon, buffs, buffs per skill and per attunement, hit debuffs, skills and tooltip |
| `UAttunement` | `Items/` | Data asset | Equipment in one of a character's slots, who can wear it, and how many slots there are |
| `UAttunementWidget`, `UAttunementButton`, `FAttunementCharacter` | `Campaign/` | Widgets, struct | The equipment screen, on top of the map. Made entirely in C++ |
| `USkill` | `Skills/` | Data asset | One skill or spell: classes, target, effect, damage percent or power, buff, range, radius, cooldown, uses per battle |
| `ESkillTarget`, `ESkillEffect` | `Skills/` | Enums | Who a skill targets, and what it does |
| `FUnitSkill` | `Battle/` | Struct | A skill a unit has, with its cooldown and uses left |
| `FUnitBuff`, `EUnitStat` | `Battle/` | Struct, enum | A buff or debuff on a unit, and the kinds there are |
| `FStatBonus` | `Battle/` | Struct | A buff or debuff that a weapon or attunement gives |
| `FSkillBonus`, `ESkillGroup` | `Items/`, `Skills/` | Struct, enum | A buff for every skill of a kind that the user has, and the kinds there are. See [Attunements.md](Attunements.md#synergies) |
| `FAttunementBonus` | `Items/` | Struct | A buff for every attunement of an element that the user wears. A weapon with it counts itself too |
| `EElement` | `Battle/` | Enum | The type of damage: None, Fire, Ice or Lightning |
| `UTooltipWidget`, `FTooltipText` | `Tooltips/` | Widget, struct | The game's tooltip, with a box for each keyword beside it. Made entirely in C++. See [Tooltips.md](Tooltips.md) |
| `Keywords`, `FKeyword` | `Tooltips/` | Functions, struct | Finds the keywords in a text |
| `UKeywordSettings`, `FKeywordText` | `Tooltips/` | Settings, struct | The explanations of buffs and debuffs. From `Config/DefaultGame.ini` |
| `UObstacleTooltipWidget` | `Battle/` | Widget | The attributes of the obstacle under the mouse. Made entirely in C++ |
| `USkillButtonWidget` | `Battle/` | Widget | One skill's button in the action menu, or the button of the potions or cleanse flasks. Made in C++, without a widget Blueprint |
| `FBattleUnitSpawn` | `Battle/` | Struct | One lineup entry: team, class, starting column and row, weapon, skills, attunements |

## How they relate

- `ABattleManager` refers to one `AHexGridActor` and owns the `ABattleUnit` actors it spawns.
- `AHexGridActor` refers to one `UBattlefieldEnvironment` and one camera.
- `ABattleManager` creates the action menu from the widget class it is given. This uses Unreal's UI modules, `UMG` and `SlateCore`.
- `ABattleUnit` refers to the `UWeapon` it holds, if any. Several units can share one weapon asset, so it must not be changed during a battle.
- `ABattleManager` changes the rules first, then tells its `UBattleAnimator` what to show. The rules never wait for an animation, but the next turn does. See [Animation.md](Animation.md).
- `ABattleManager` shows the `UCampaignMapWidget`, which only tells it which place or character was chosen and that the map is gone.
- `ABattleManager` keeps the bags of `UAttunement`s and `UWeapon`s, and shows the `UAttunementWidget`, which only tells it what was clicked. What a character wears is in the lineup, and each `ABattleUnit` gets it when it is spawned.
- `ABattleManager` picks a `UCampaignEvent` at a question mark and shows its `UCampaignEventWidget`, which only tells it what was chosen. The event applies its `UEventEffect`s, some when it appears and some with the choice, and these call the manager to change the party.
- `Grid/` does not depend on `Battle/`.

## Art

`Tools/MakeRaiderModels.py` builds the raider models from code and writes them to `Art/Raiders/`. They are imported into `Content/Characters/`, and `ABattleManager`'s **Class Parts** setting points to them, through a `URaiderParts` asset for each class. The whole models are used by **Class Models**, for classes without parts. The cylinder stays on each unit, hidden, because the models have no collision and the mouse must still find the unit.

`Tools/MakeGoblinModels.py` does the same for the goblins (`Art/Goblins/`), `Tools/MakeWeaponModels.py` for the weapons that raiders can find (`Art/Weapons/`, `Content/Characters/`), `Tools/MakeEffectModels.py` for projectiles and effects (`Art/Effects/`, `Content/Effects/`), `Tools/MakePropModels.py` for obstacles (`Art/Props/`, `Content/Environments/Props/`), `Tools/MakeCampaignMap.py` for the campaign map (`Art/Campaign/`, `Content/UI/Campaign/`), `Tools/MakeEventPicture.py` for the placeholder picture of the events (`Art/Events/`, `Content/UI/Events/`), and `Tools/MakeIcons.py` for the icons of buttons and equipment (`Art/Icons/`, `Content/UI/Icons/`).

`Tools/UpdateContent.py` makes the skill, attunement and weapon assets from the [lists](README.md#content), and `Tools/UpdateEvents.py` the events.

## Startup order

Actors' `BeginPlay` can run in any order, so `ABattleManager` calls `Grid->BuildGrid()` before placing units. `BuildGrid()` must stay safe to call more than once.

## Tests

Tests use Unreal's Automation system and live in `Source/MyProject/Tests/`. Run them in the editor from **Tools → Session Frontend → Automation**.

| Test | Checks |
|---|---|
| `MyProject.Grid.HexDistance` | `FHexCoord::Distance` and `Neighbor` |
| `MyProject.Grid.HexCone` | `FHexCoord::GetDirection`, `GetLine` and `GetCone`, in all 6 directions |
| `MyProject.Grid.WorldToHex` | `AHexGridActor::WorldToHex`, `HexToWorld` and `Contains` |
| `MyProject.Battle.SelectUnit` | `ABattleManager::SelectUnit`: only the ally whose turn it is can be selected, and clicks without an action do nothing |
| `MyProject.Battle.MoveUnit` | `ABattleManager::MoveSelectedUnit` and `GetReachableHexes`: which moves are allowed, and the steps they use |
| `MyProject.Battle.AttackUnit` | `ABattleManager::AttackWithSelectedUnit`, damage, weapons, unarmed attacks, defeat, the health bar, and the red enemy colour |
| `MyProject.Battle.UnitModel` | `ABattleUnit::SetModel`: the model replaces the cylinder, the cylinder still catches clicks, units face their side, and the team marker is coloured |
| `MyProject.Battle.Animation` | `UBattleAnimator`: the rules change at once but are shown step by step, paths go through every hex, a defeat shows when the swing lands, a shot lands when its projectile arrives, projectiles and effects are cleaned up, nothing can be done meanwhile, and enemy turns wait |
| `MyProject.Battle.ButtonIcon` | `USkillButtonWidget`: icon and turns left, or the label without an icon |
| `MyProject.Battle.RaiderRig` | `URaiderRig` and `RaiderPose`: parts and hands, the model of the held weapon, the smear, hit-stop and flash, and every clip ends standing still |
| `MyProject.Battle.TurnOrder` | `ABattleManager::GetTurnOrder` and `EndTurn`: initiative, ties, refilling steps and actions, skipping defeated units |
| `MyProject.Battle.MonsterTurn` | `ABattleManager::TakeMonsterTurn`: getting close, walking around units, stopping in reach, attacking, and defeat when the last ally falls |
| `MyProject.Battle.SmartTurn` | `ABattleManager::TakeSmartTurn`: a kill first, then healing at half health, hit and run with half of the steps left, Firebolt, no way back, melee enemies, and the difference from a monster |
| `MyProject.Battle.ClassStats` | The numbers of each class match `Characters.md` |
| `MyProject.Battle.Lineup` | `ABattleManager::SpawnLineup`: starting hexes from column and row, each side's half, and skipped entries |
| `MyProject.Battle.RandomBattlefield` | `BattlefieldGenerator` with 200 seeds: limits, starting hexes, a way everywhere, and the same result for the same seed |
| `MyProject.Battle.RandomBattle` | `ABattleManager::SetupRandomBattle`: the party and random enemies. The map comes back after a victory but not after a defeat, and the next battle has new enemies but keeps the party's wounds, without fallen characters. Resting, goblins in the first 3 places and mixed enemies in the next 3, and the end of a campaign. Obstacles: nobody starts on them or walks through them |
| `MyProject.Battle.Obstacles` | Low and tall obstacles: clear shots, attacks, skills, area skills, heals, monsters looking for a clear shot, and the tooltip |
| `MyProject.Battle.Boss` | The last battle: the boss alone, its slam on 2 or more units, the anger and helpers at half health, once, and the end of the battle |
| `MyProject.Campaign.Map` | `UCampaignMapWidget`: unfolding, which places can be chosen, staying open, and folding up |
| `MyProject.Campaign.Paths` | `FCampaign` with 200 seeds: 10 steps, 3 battles to start with, 3 paths that go straight on, the rests and question marks of each path, no rest straight after another, the share of question marks and side paths, paths that do not cross, every place can be reached, and the same result for the same seed |
| `MyProject.Campaign.Events` | Question marks: the chances of each rarity, picking an event of that rarity, choices and their effects, 5 damage to everyone, healing the most damaged, a book that teaches a skill once, dialogues with a next page, a page that waits for a victory, no going on during an event, an encounter that starts when it is confirmed, and the buttons on the screen |
| `MyProject.Campaign.Attunements` | Attunements: class, no doubles, 3 at most, extra slots, the bag, not during an event or battle, what the screen's buttons do, and their effects in battle |
| `MyProject.Content.Attunements` | Every attunement asset: a name, an effect, a picture, and its buffs in battle |
| `MyProject.Content.Skills` | The assets of Faithful Shield, Healing Touch and Mark Prey, used on an ally or enemy |
| `MyProject.Battle.Skills` | Skills: class restriction, range, damage from the weapon, healing, cooldowns, uses per battle, and the action they take |
| `MyProject.Campaign.Weapons` | Weapons: class, swapping them with the bag, the screen, finding one, and in battle |
| `MyProject.Content.Weapons` | Every weapon for the player: a name, a picture, a model, damage, and a projectile if it shoots |
| `MyProject.Campaign.EquipmentFinds` | Finding equipment after a victory: the chance, the rarity, only what the party can wear and does not have, and nothing when it has everything |
| `MyProject.Battle.Potions` | Potions: drinking one in battle as the action, none at full health, finding one after a victory, and giving one on the map, also to a fallen character. Cleanse flasks: removing every debuff but no buffs, none without a debuff, and sharing the chance of the potions |
| `MyProject.Battle.SpecialBuffs` | Temporary health, buffs for the whole battle, cooldown reduction, thorns, ice thorns that end with the temporary health, immunity, extra attacks, buffs from a weapon, and a unit defeated by thorns in its own turn |
| `MyProject.Battle.Debuffs` | Lower numbers, vulnerability with and without Fortify, poison, no healing, bleed, silence, how long debuffs last, their chips, and a goblin that poisons and defeats a unit |
| `MyProject.Battle.WeaponSkills` | Skills that come with a weapon: given first, not twice, class restriction, Firebolt's damage and no cooldown |
| `MyProject.Battle.Buffs` | Shield Wall, how long buffs last, stacking, debuffs and lowest values, attack and move buffs, a skill with two buffs, and the status chips |
| `MyProject.Battle.AimArrow` | The arrow while aiming ranged attacks and skills, but not close ones: where it points, its colour, and when it goes away |
| `MyProject.Battle.AreaSkill` | Area skills: which hexes can be chosen, who is hit, no harm to allies, and one action and cooldown |
| `MyProject.Battle.ConeSkill` | Cones: who is hit, low and tall obstacles, the hexes shown while aiming, damage and cooldown |
| `MyProject.Battle.LineSkill` | Lines: who is hit and who is not in line, low and tall obstacles, the hexes shown while aiming, damage and cooldown |
| `MyProject.Battle.JumpSkill` | Jumping skills: who is hit next, low and tall obstacles, who is shown while aiming, damage and cooldown |
| `MyProject.Battle.SkillDebuff` | A damage skill that also gives a debuff, like Frost Ray: damage, slowness for one turn, cooldown, and no debuff on an immune or defeated unit |
| `MyProject.Battle.PushSkill` | A skill around the user that pushes, like Shockwave: aiming, who is hit and pushed, what stops a push, and several units in a row |
| `MyProject.Battle.Synergies` | Buffs per skill: which skills count, the maximum, skills from attunements, no buff without a matching skill, buffs per attunement, and the tooltips |
| `MyProject.Battle.Spread` | A weapon that counts itself and the attunements, and its spread: who is hurt and how much, skills and spells, an immune or defeated target, and an enemy with it |
| `MyProject.Battle.Elements` | Elemental damage of weapons and skills, and bonuses that only count for the same element |
| `MyProject.Tooltips.Keywords` | Finding keywords in a text, keywords of keywords, and that every buff and debuff is explained with the right number |
| `MyProject.Tooltips.Widget` | What a skill says about itself, and a tooltip on a button with a box beside it |
| `MyProject.Battle.Victory` | `ABattleManager::CheckBattleEnd`: the battle goes on while an enemy lives, and stops when the last one falls, whether by an attack or not |

## Principles

- Gameplay rules are separate from visuals. Rules use `FHexCoord`, and only presentation code uses 3D positions.
- Core systems are in C++. Blueprints are for presentation and iteration.
