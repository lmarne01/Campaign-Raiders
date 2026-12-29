# Attunements

Attunements are the first equipment besides weapons. They work like attuned items in D&D. The rules, the screen and the effects are built. The attunements are listed in [Attunements.json](Content/Attunements.json), and their assets are in `Content/Attunements/`. They are found after battles. To try one at once, add it to the **Attunement Bag**.

[Weapons](Items.md#weapons) are found in the same way and changed on the same screen. In code, both are `UEquipment`.

## Rules

- **Who has it:** an attunement belongs to one character, not to the whole party.
- **How many:** a character can have at most 3 at the same time.
- **Duplicates:** a character cannot have the same attunement twice.
- **Changing them:** any time on the [campaign map](Campaign.md), but not during a battle.
- **Spare ones** are in a bag that the whole party shares. It has no limit.
- Like everything found during a campaign, they are lost when it ends.
- **Finding them:** after a battle, see below.
- **(open)** Whether they are also found elsewhere, such as in events or at the start of a campaign.

## Finding them

A victory in a battle from the campaign map has a 30% chance to give an attunement or a [weapon](Items.md#the-players-weapons), on its own roll next to that of the [potions](Items.md#potions). The last battle gives none, because the campaign is over.

1. Chance decides the rarity, with the same chances as for [events](Events.md#question-marks): 60% common, 30% uncommon and 10% rare.
2. One weapon or attunement of that rarity is picked at random. If there is none left, any other is picked.
3. It goes in the bag, and its name and rarity are shown below VICTORY.

- Only something that a character in the party can use is found, also when its slots are full.
- Nothing is found that the party already has, worn or in the bag. When it has everything, nothing more is found.
- What can be found is the **Equipment Finds** list on the `ABattleManager`, under **Battle > Attunements**. A new weapon or attunement has to be added there.
- The chance is `EquipmentChancePercent` in the [config file](Events.md#changing-the-chances).

In code, `FindEquipment` on the `ABattleManager` does it. Other equipment is meant to join it later.

## The screen

The **Equipment** button in the top right corner of the campaign map opens it, on top of the map. It shows every character with its weapon and its 3 slots for attunements, and the bag below them.

- Clicking a character chooses it. Its name is gold. Clicking one of its empty slots does the same.
- Clicking an attunement in the bag puts it in the first free slot of the chosen character. What it cannot wear is faded.
- Clicking a weapon in the bag swaps it with the one that the chosen character holds.
- Clicking the weapon of a character only chooses that character.
- Clicking a filled slot puts the attunement back in the bag. Those after it move up one slot.
- Pointing at a weapon or an attunement shows its [tooltip](Tooltips.md): name, rarity, text and effects, and why the chosen character cannot use it.
- A fallen character can change its attunements too.

## In code

- `UAttunement` (`Source/MyProject/Items/Attunement.h`) is a data asset. `GetProblem` holds the rules for who can wear what.
- What a character wears is **Attunements** on its entry in the lineup, and the bag is **Attunement Bag** on the `ABattleManager`, under **Battle > Attunements**. Both can be filled in the editor, for example to try one out.
- `PutOnAttunement` and `TakeOffAttunement` on the `ABattleManager` change them, and `SwapWeapon` changes a weapon. Spare weapons are in the **Weapon Bag**. `UAttunementWidget` (`Source/MyProject/Campaign/`) is the screen, and only tells what was clicked.
- At the start of a battle the `ABattleUnit` gets them, and adds their buffs, hit debuffs and skills to those of its weapon. Attunements that do not follow the rules, such as a fourth one in the lineup, are left out with a warning in the log.

## Making one by hand

In the Content Browser: **Add > Miscellaneous > Data Asset > Attunement**. Its fields are the same as in the list below.

## Filling in the list

After a change, [run the script](README.md#content) that makes and updates the assets.

Copy an entry to add another, with a comma between entries. Leave anything undecided empty.

| Field | Meaning |
|---|---|
| `id` | A short name without spaces. It becomes the name of the asset, such as `DA_Attunement_IronRing` |
| `name` | The name that the player sees |
| `rarity` | `Common`, `Uncommon` or `Rare` |
| `classes` | Who can use it, such as `["Warrior", "Paladin"]`. Empty: every class |
| `text` | The description that the player reads. The effects are added below it, and skills and buffs in it become [keywords](Tooltips.md#keywords) |
| `effects` | What it does. There can be several, also a bad one next to a good one |
| `ownIdea` | An effect that is not in the table below, in your own words. It has to be built first |

### Effects

| Type | What it does | Example |
|---|---|---|
| `Buff` | Changes a number of the holder from the start of each battle. A negative amount makes it a debuff | `{ "type": "Buff", "stat": "Defense", "amount": 1, "turns": 0 }` |
| `HitDebuff` | An enemy hurt by the holder's weapon attack gets a debuff | `{ "type": "HitDebuff", "stat": "Bleed", "turns": 2 }` |
| `Skill` | The holder gets a skill | `{ "type": "Skill", "skill": "Second Wind" }` |

- `turns` is how many of the affected unit's own turns it lasts. 0 is the whole battle. A good `Buff` counts down at the start of a turn, so with 1 it is gone when the holder's first turn starts, and 3 covers its first two turns.
- `stat` is one of these. What each one does is in [Battle.md](Battle.md#buffs-and-debuffs).
  - With an `amount`: `Attack`, `Defense`, `MoveRange`, `Reach`, `TempHealth`, `CooldownReduction`, `Thorns`, `ExtraAttacks`, `Immunity`, `FireDamage`, `IceDamage`, `LightningDamage`. As a debuff, only the first four, with a negative amount.
  - Without an `amount`, only `turns`: `Fortify`, `Vulnerability`, `Poison`, `Bleed`, `Silence`. All but Fortify are debuffs.
