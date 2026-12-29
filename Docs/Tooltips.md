# Tooltips

Pointing at something with a tooltip shows a dark box next to the mouse: a title, a small line under it, and a text. Every **keyword** in the text is bold, and most have a box of their own beside the first one that explains them.

For example, the tooltip of an attunement that mentions Shield Wall has a box for Shield Wall beside it. Shield Wall gives Fortify, so there is a box for Fortify too. Each keyword with an explanation has one box, and a tooltip does not explain itself.

## Where they are

| On | Title and small line | Text |
|---|---|---|
| A skill's button in battle | Name, and e.g. `Wizard spell` | The skill's own text, its numbers, and why it is not ready |
| The potion and cleanse flask buttons | Name, and how many are left | What it does |
| A weapon or an attunement, in use or in the bag | Name, and its rarity | Its own text, its effects, and why the chosen character cannot use it |

The numbers come from the settings of the skill or attunement, so they do not have to be in its text.

Obstacles still have their [own tooltip](Battle.md#obstacles-and-shots). The Move, Attack, Skills and End Turn buttons and the campaign map have Unreal's plain ones.

## Keywords

- **Skills:** every skill in `Content/Skills/` is a keyword by itself. Its box is the same as its own tooltip.
- **Buffs, debuffs and elements:** the explanations are in `Config/DefaultGame.ini`, and in the editor under **Project Settings > Game > Keywords**. Other words of the rules can be added there too.

| Setting | Meaning |
|---|---|
| `Name` | The keyword, and the title of its box |
| `Words` | Other words that mean the same, such as `Bleeding` for Bleed |
| `Kind` | The small line, such as `Debuff` |
| `Text` | The explanation. It can have keywords too. Empty: the keyword is bold, but has no box. Fire, Ice and Lightning damage have none |

- Only whole words count, and the longest keyword wins.
- A keyword in capitals, such as `DEF` or `MOVE`, only counts in capitals. Otherwise every "move" in a text would be bold. The others count however they are written: Bleed, bleed and BLEED.
- The strengths, such as 5 damage for Poison, are written in the text. The rules take theirs from `GetFixedAmount`. A test checks that they are the same.

## In code

Everything is in `Source/MyProject/Tooltips/`. To give any widget a tooltip:

```cpp
UTooltipWidget::SetOn(*Button, { TEXT("Title"), TEXT("Small line"), TEXT("Text with Bleed in it") });
```

Unreal shows it while the mouse is on that widget, and keeps it inside the screen. `USkill` and `UEquipment` make their own text with `GetTooltip()`.
