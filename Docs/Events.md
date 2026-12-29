# Events

What the question marks on the [campaign map](Campaign.md) do. Design and undecided items are in [Description.md, section 7](Description.md#7-campaigns-runs).

## Question marks

A question mark is always an event. Chance first decides how rare it is, and then one of the events of that rarity is picked at random:

| Rarity | Chance |
|---|---|
| Common | 60% |
| Uncommon | 30% |
| Rare | 10% |

- Within a rarity every event is equally likely, and the same one can come again.
- If there is no event of the rarity, any other event is picked instead.
- An event fills the screen with a picture, a text and one or more choices. The party goes on after a choice, back on the map.
- An event that would do nothing is not picked, such as one that teaches a skill the Wizard already knows.
- An event can also do something as soon as it appears, before a button is pressed.
- An event without choices has only a **Continue** button, which closes it.
- An encounter is an event too. Its choice starts a battle.
- **How many question marks there are** is a placeholder: every place that is not a rest site has a 30% chance, except the first and the last. It is `QuestionMarkPercent` in the [config file](#changing-the-chances).

### Changing the chances

The chances are in `Config/DefaultGame.ini`, under `[/Script/MyProject.CampaignSettings]`:

```ini
PotionChancePercent=50
CleanseSharePercent=50
EquipmentChancePercent=30
QuestionMarkPercent=30
+EventRarities=(Name="Common",Chance=60)
+EventRarities=(Name="Uncommon",Chance=30)
+EventRarities=(Name="Rare",Chance=10)
```

- `PotionChancePercent` is the chance to find a [potion or a cleanse flask](Items.md#potions) after a victory. `CleanseSharePercent` is how many of those finds are a cleanse flask: 0 is only potions, 100 only flasks. `EquipmentChancePercent` is the chance to find a [weapon or an attunement](Attunements.md#finding-them) after a victory. `QuestionMarkPercent` is the chance that a place is a question mark. Each is from 0 to 100, on its own.
- The rarities count for both events and the equipment that is found.
- **To change the chance of a rarity,** change its number. All rarities together should be 100. If they are not, each number is a share of the total.
- **To add a rarity,** such as an epic one, add a line with its name and chance. It needs no code. The name can then be picked as the **Rarity** of an event.
- The file is read when the editor or the game starts. In the editor, **Project Settings > Game > Campaign** shows the same settings, and writes it to the file.

## Events so far

| Rarity | Event | Effect | Asset |
|---|---|---|---|
| Common | A Quiet Spring | The character that has lost the most health is healed to full | `DA_Event_HealMostDamaged` |
| Uncommon | Watch Your Step | Every character takes 5 damage | `DA_Event_DamageEveryone` |
| Uncommon | A Good Book | The Wizard learns [Shockwave](Skills.md#skills) for the rest of the campaign. It does not come if the party has no Wizard, or the Wizard knows it already | `DA_Event_LearnShockwave` |
| Rare | Wrong Turn | An encounter: a random battle, like any other | `DA_Event_Encounter` |

The spring, the stairs and the book take effect as soon as their text appears, and **Continue** only closes them. The encounter waits for the player: the battle starts with its **Fight** button. The picture is still a placeholder. The bad ones have a funny text and the good ones a kind text, and each ends with a line that says exactly what it does:

- **Wrong Turn** (`DA_Event_Encounter`): "Trust me, it is a shortcut," said someone who will not be reading the map again. The shortcut is full of enemies, and they look just as surprised as you are. *Prepare for battle.*
- **Watch Your Step** (`DA_Event_DamageEveryone`): The sign says "Beware of the stairs". Everyone stops to read it, and everyone falls down the stairs. *Every character takes 5 damage.*
- **A Quiet Spring** (`DA_Event_HealMostDamaged`): Clear water runs between the stones, and the air is still. The one who has suffered the most drinks first, and the pain fades away. *The most damaged character is healed to full.*
- **A Good Book** (`DA_Event_LearnShockwave`): An old book lies open on a stone, as if someone had just stepped away. The Wizard reads one page, and then another, and the ground begins to hum along. *The Wizard learns Shockwave.*

[Events.json](Content/Events.json) holds these events, their rarities and their effects, to edit them outside Unreal. The game does not read it: after a change, the assets and the level have to be updated from it.

## Making an event

1. In the Content Browser: **Add → Miscellaneous → Data Asset → CampaignEvent**.
2. Choose its **Rarity**, and fill in **Title**, **Text** and **Background**.
3. Add an entry to **Choices** for each button, and write its **Label**.
4. Add **Start Effects** for what happens as soon as the event appears. Not **Start Battle**: that belongs to a choice.
5. Add **Effects** to a choice, and pick what each one does. A choice can have several, or none.
6. Add the event to **Events** on the `ABattleManager` in the level.

## Effects

| Effect | What it does |
|---|---|
| **Change Health** (`UEventHealthEffect`) | Heals or hurts the whole party, in percent of each character's maximum health, rounded down |
| **Damage Everyone** (`UEventDamageEffect`) | Every character loses the same amount of health, 5 unless the event says otherwise |
| **Heal Most Damaged** (`UEventHealMostDamagedEffect`) | Heals the character that has lost the most health to full. On a tie, the first in the lineup. Nothing happens if everyone is healthy |
| **Learn Skill** (`UEventLearnSkillEffect`) | The first character in the lineup that can use the skill and does not have it yet learns it for the rest of the campaign, also a fallen one. If there is none, the event does not come |
| **Start Battle** (`UEventBattleEffect`) | Folds up the map and starts a random battle |

Healing works like a [rest](Campaign.md#rest-sites), also on fallen characters. Hurting leaves everyone at least 1 health, so that the next battle has someone in it, and does nothing to fallen characters. The limit of 1 is a placeholder.

**To add a kind of effect in code:** make a class that inherits from `UEventEffect`, in `CampaignEvent.h`, and write its `Apply`. It gets the `ABattleManager`, which holds the party. If it can be useless at times, also write its `CanApply`: the event is then not picked. The editor then lists it in every event.

## Not built yet

- Effects: coins, a piece of equipment, positive and negative effects on characters, and access to a shady shop. The game has no coins, inventory or shop yet, and buffs only last during a battle.
- Pictures for the events
