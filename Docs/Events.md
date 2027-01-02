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
- A choice can open another page instead of closing the event, see [Dialogues](#dialogues).
- **How many question marks there are:** 1 to 5 on each of the [3 paths](Campaign.md#paths). Every place that is not a rest site has a 30% chance, except in the first step and the last. That chance is a placeholder. All three numbers are in the [config file](#changing-the-chances).

### Changing the chances

The chances are in `Config/DefaultGame.ini`, under `[/Script/MyProject.CampaignSettings]`:

```ini
PotionChancePercent=50
CleanseSharePercent=50
EquipmentChancePercent=100
+EquipmentRarities=(Name="Basic",Chance=0)
+EquipmentRarities=(Name="Common",Chance=65)
+EquipmentRarities=(Name="Uncommon",Chance=30)
+EquipmentRarities=(Name="Rare",Chance=5)
QuestionMarkPercent=30
SidePathPercent=50
MinRestsPerPath=1
MaxRestsPerPath=3
MinQuestionMarksPerPath=1
MaxQuestionMarksPerPath=5
+EventRarities=(Name="Common",Chance=60)
+EventRarities=(Name="Uncommon",Chance=30)
+EventRarities=(Name="Rare",Chance=10)
```

- `PotionChancePercent` is the chance to find a [potion or a cleanse flask](Items.md#potions) after a victory. `CleanseSharePercent` is how many of those finds are a cleanse flask: 0 is only potions, 100 only flasks. `EquipmentChancePercent` is the chance to find a [weapon or an attunement](Attunements.md#finding-them) after a victory. `QuestionMarkPercent` is the chance that a place is a question mark. `SidePathPercent` is the chance of a [side path](Campaign.md#paths) on the map. Each is from 0 to 100, on its own.
- `MinRestsPerPath` and `MaxRestsPerPath` are how many [rest sites](Campaign.md#paths) each of the 3 paths has, 3 at most. `MinQuestionMarksPerPath` and `MaxQuestionMarksPerPath` are the same for question marks, 5 at most, whatever `QuestionMarkPercent` gives.
- `EventRarities` are the chances of events, and `EquipmentRarities` those of the equipment that is found after a battle. Events can only have a rarity of the first list, and equipment only one of the second. `Basic` is for the starting weapons. Its chance is 0, so it is never rolled.
- **To change the chance of a rarity,** change its number. All rarities together should be 100. If they are not, each number is a share of the total.
- **To add a rarity,** such as an epic one, add a line with its name and chance to the list of the events, the equipment, or both. It needs no code. The name can then be picked as the **Rarity** of an event, a weapon or an attunement.
- The file is read when the editor or the game starts. In the editor, **Project Settings > Game > Campaign** shows the same settings, and writes it to the file.

## Events so far

| Rarity | Event | Effect | Asset |
|---|---|---|---|
| Common | A Quiet Spring | The character that has lost the most health is healed to full | `DA_Event_HealMostDamaged` |
| Uncommon | Watch Your Step | Every character takes 5 damage | `DA_Event_DamageEveryone` |
| Uncommon | A Good Book | A [dialogue](#dialogues) with 3 pages. Reading to the end costs every character 5 health, and the Wizard learns [Shockwave](Skills.md#skills) for the rest of the campaign. It does not come if the party has no Wizard, or the Wizard knows it already | `DA_Event_LearnShockwave` |
| Rare | Wrong Turn | An encounter: a random battle, like any other | `DA_Event_Encounter` |

The spring and the stairs take effect as soon as their text appears, and **Continue** only closes them. The book can be left on each of its first two pages, without any effect. The encounter waits for the player: the battle starts with its **Fight** button. The picture is still a placeholder. The bad ones have a funny text and the good ones a kind text, and each ends with a line that says exactly what it does:

- **Wrong Turn** (`DA_Event_Encounter`): "Trust me, it is a shortcut," said someone who will not be reading the map again. The shortcut is full of enemies, and they look just as surprised as you are. *Prepare for battle.*
- **Watch Your Step** (`DA_Event_DamageEveryone`): The sign says "Beware of the stairs". Everyone stops to read it, and everyone falls down the stairs. *Every character takes 5 damage.*
- **A Quiet Spring** (`DA_Event_HealMostDamaged`): Clear water runs between the stones, and the air is still. The one who has suffered the most drinks first, and the pain fades away. *The most damaged character is healed to full.*
- **A Good Book** (`DA_Event_LearnShockwave`): An old book lies open on a stone, as if someone had just stepped away.
  - **Read it** opens the page `Reading`: The Wizard reads one page. The ground begins to hum. *Turning the page costs every character 5 health.*
  - **Turn the page** does the damage and opens the page `LastPage`: The humming stops. Now the Wizard knows how to start it again. *The Wizard learns Shockwave.*
  - **Leave it** and **Close the book** end the event.

[Events.json](Content/Events.json) holds these events, their rarities and their effects, to edit them outside Unreal. The game does not read it. After a change, choose **Tools > Execute Python Script...** in the Unreal Editor and pick `Tools/UpdateEvents.py`. It updates the assets and adds new events to the open level, which then has to be saved. The lines with `Events:` in the Output Log say what changed. If there is a mistake in the list, they say what it is, and nothing is changed. Stop the game first: the script does nothing while it plays.

## Dialogues

An event can have several pages. A choice first does what it always does, and then opens its next page, if it has one. Its button can say anything.

- Each page has its own text, start effects and choices. So a dialogue can be a chain, or split into different ways.
- A page without choices has the **Continue** button, which closes the event.
- If something on any page would do nothing, such as teaching a skill that is already known, the event does not come.
- **After a battle:** the next page of a choice that starts a battle opens once the battle is won, as soon as the campaign map is back. After a defeat it never opens, because the campaign is over.
- Pages cannot lead back to an earlier one. Checking whether the event can happen would never end.

In [Events.json](Content/Events.json) the pages are in the event's `pages`, and a choice names one in `next`:

```json
"choices": [
  { "label": "...", "effects": [ { "type": "DamageEveryone", "damage": 5 } ], "next": "Second" },
  { "label": "...", "effects": [] }
],
"pages": [
  { "id": "Second", "text": "...", "effectText": "", "startEffects": [], "choices": [] }
]
```

In code a page is a `UCampaignEvent` too, in **Next** of the choice. Its asset is `DA_Event_<event>_<page>`. It is not in **Events** on the `ABattleManager`, so it never comes on its own. A page that waits for a battle is in the manager's `PageAfterBattle`, and `ReturnToMap` opens it. The first event with pages is [A Good Book](#events-so-far).

## Making an event

1. In the Content Browser: **Add → Miscellaneous → Data Asset → CampaignEvent**.
2. Choose its **Rarity**, and fill in **Title**, **Text** and **Background**.
3. Add an entry to **Choices** for each button, and write its **Label**.
4. Add **Start Effects** for what happens as soon as the event appears. Not **Start Battle**: that belongs to a choice.
5. Add **Effects** to a choice, and pick what each one does. A choice can have several, or none. Pick a **Next** page if the event goes on.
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
