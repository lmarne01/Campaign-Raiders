# Project notes

| File | Contents |
|---|---|
| [Description.md](Description.md) | Game concept and design, including undecided items marked **(open)** |
| [Characters.md](Characters.md) | Classes, characters and enemies |
| [Items.md](Items.md) | Weapons, potions and other items |
| [Skills.md](Skills.md) | Skills and spells |
| [Campaign.md](Campaign.md) | The campaign map |
| [Events.md](Events.md) | The question marks on the map, and how to make an event |
| [Attunements.md](Attunements.md) | The equipment that characters wear: rules, the screen, and how to fill in the list |
| [Tooltips.md](Tooltips.md) | Tooltips and the keywords they explain |
| [Battle.md](Battle.md) | How a battle is set up, and which rules exist |
| [Grid.md](Grid.md) | Hex coordinates, grid layout and battle camera |
| [Environment.md](Environment.md) | Battlefield environments and maps |
| [Animation.md](Animation.md) | How the raiders, their projectiles and effects are animated |
| [Architecture.md](Architecture.md) | C++ classes and how they relate |

## Content

`Docs/Content/` has the lists to fill in and edit. They only hold the content itself: the rules and how to fill them in are in the files above. The game does not read them. After a change, the assets have to be updated from them.

| List | Explained in |
|---|---|
| [Skills.json](Content/Skills.json) | [Skills.md](Skills.md#filling-in-the-list) |
| [Attunements.json](Content/Attunements.json) | [Attunements.md](Attunements.md#filling-in-the-list) |
| [Events.json](Content/Events.json) | [Events.md](Events.md) |

`Description.md` says what the game should be. The other files say what exists in the project now.
