# Project notes

| File | Contents |
|---|---|
| [Description.md](Description.md) | Game concept and design, including undecided items marked **(open)** |
| [Characters.md](Characters.md) | Classes, characters and enemies |
| [Items.md](Items.md) | Weapons, potions and other items |
| [Skills.md](Skills.md) | Skills and spells |
| [Campaign.md](Campaign.md) | The campaign map |
| [Events.md](Events.md) | The question marks on the map, and how to make an event |
| [Attunements.md](Attunements.md) | The equipment that characters wear: rules, finding it, the equipment screen, and how to fill in the list |
| [Tooltips.md](Tooltips.md) | Tooltips and the keywords they explain |
| [Battle.md](Battle.md) | How a battle is set up, and which rules exist |
| [Grid.md](Grid.md) | Hex coordinates, grid layout and battle camera |
| [Environment.md](Environment.md) | Battlefield environments and maps |
| [Animation.md](Animation.md) | How the raiders, their projectiles and effects are animated |
| [Architecture.md](Architecture.md) | C++ classes and how they relate |

## Content

`Docs/Content/` has the lists to fill in and edit. They only hold the content itself: the rules and how to fill them in are in the files above. The game does not read them: after a change, the assets have to be updated from them.

For the skills, attunements and weapons, `Tools/UpdateContent.py` does that. Save the list, then choose **Tools > Execute Python Script...** in the Unreal Editor. The lines with `Content:` in the Output Log say what changed. For the events it is `Tools/UpdateEvents.py`, see [Events.md](Events.md#events-so-far).

- The lists decide. A number that was only changed in the editor is put back.
- An entry with an `ownIdea` is left out, because it needs code first. So is equipment that gives such a skill.
- It never deletes an asset, and leaves models and visuals alone once they are set. For pictures, see below.

### Pictures

The picture of a skill, attunement or weapon comes from `Art/Icons/`.

- To choose one, put the file there and its name in `image`, such as `"image": "MyRing.png"`. The script imports it, and does that again when the file has changed.
- Without an `image`, a new entry gets `T_Icon_<id>.png`, if there is one. After that its picture is left alone, so it can also be chosen by hand in the editor.
- Emptying `image` later does not bring the old picture back. Name the old file instead.
- A square picture fits best. Up to 64 pixels it is treated as pixel art and stays sharp. The existing ones are 16x16.
- Do not draw over the `T_Icon_` files: most are made by `Tools/MakeIcons.py`, which writes them again when it runs. Use a new name.

### The lists

| List | Explained in |
|---|---|
| [Skills.json](Content/Skills.json) | [Skills.md](Skills.md#filling-in-the-list) |
| [Attunements.json](Content/Attunements.json) | [Attunements.md](Attunements.md#filling-in-the-list) |
| [Weapons.json](Content/Weapons.json) | [Items.md](Items.md#filling-in-the-list) |
| [Events.json](Content/Events.json) | [Events.md](Events.md) |

`Description.md` says what the game should be. The other files say what exists in the project now.
