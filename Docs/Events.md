# Events

What the question marks on the [campaign map](Campaign.md) do. Design and undecided items are in [Description.md, section 7](Description.md#7-campaigns-runs).

## Question marks

When the party goes to a question mark, chance decides what it is:

| Chance | Result |
|---|---|
| 10% | A random battle, like any other |
| 30% | A bad event |
| 60% | A good event |

- An event fills the screen with a picture, a text and one or more choices. The party goes on after a choice, back on the map.
- An event without choices has only a **Continue** button, which does nothing.
- One event is picked at random from the good or the bad ones. The same one can come again.
- **How many question marks there are** is a placeholder: every place that is not a rest site has a 30% chance, except the first and the last. It is `EventPercent` in `Source/MyProject/Campaign/Campaign.h`.

The chances are **Event Battle Percent** and **Event Bad Percent** on the `ABattleManager`. What is left is good.

## Events so far

Both are placeholders in `Content/Events/`, with a placeholder picture. Their choices do nothing.

| Asset | Kind | Choices |
|---|---|---|
| `DA_Event_PlaceholderGood` | Good | First choice, Second choice |
| `DA_Event_PlaceholderBad` | Bad | None, only Continue |

## Making an event

1. In the Content Browser: **Add → Miscellaneous → Data Asset → CampaignEvent**.
2. Fill in **Title**, **Text** and **Background**.
3. Add an entry to **Choices** for each button, and write its **Label**.
4. Add **Effects** to a choice, and pick what each one does. A choice can have several, or none.
5. Add the event to **Good Events** or **Bad Events** on the `ABattleManager` in the level.

## Effects

| Effect | What it does |
|---|---|
| **Change Health** (`UEventHealthEffect`) | Heals or hurts the whole party, in percent of each character's maximum health, rounded down |

Healing works like a [rest](Campaign.md#rest-sites), also on fallen characters. Hurting leaves everyone at least 1 health, so that the next battle has someone in it, and does nothing to fallen characters. The limit of 1 is a placeholder.

**To add a kind of effect in code:** make a class that inherits from `UEventEffect`, in `CampaignEvent.h`, and write its `Apply`. It gets the `ABattleManager`, which holds the party. The editor then lists it in every event.

## Not built yet

- Effects: coins, a piece of equipment, positive and negative effects on characters, and access to a shady shop. The game has no coins, inventory or shop yet, and buffs only last during a battle.
- Real events, with their own texts and pictures
