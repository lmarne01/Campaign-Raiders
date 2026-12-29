# Campaign Raiders

Turn-based tactical roguelike on a hex grid. Unreal Engine 5.9, C++ for core
systems, Blueprints for presentation. The Unreal project and C++ module are
named `MyProject`.

Setup, build and workflow instructions are in `Readme.md`.

## Working with the owner

The owner is building this game to learn, and writes code themselves.

- Keep their existing code. Change only what the request needs, and do not
  restructure or rewrite files.
- Work in small steps. Explain what each change does and why.
- For a new feature, explain the approach first and ask whether they want to
  write it themselves or have it written for them.
- `Reference/CombatSystem/` is an untested example, not part of the game. Do not
  copy it into `Source/` unless asked.

## Project notes

`Docs/` is the written record of the game's design and current state.
`Docs/README.md` lists every file.

- Before starting a task, read `Docs/README.md`, `Docs/Description.md` and the
  notes for the area being changed. Follow them.
- Update the notes in the same task as the change. A task is not finished until
  the notes match the project.
- If a request conflicts with the notes, point it out and ask which is right.
- Record only what exists or has been decided. Never invent stats, lore or
  behaviour to fill a gap.
- Items marked **(open)** are undecided. Do not settle one silently in code: ask
  first. Once decided, replace the marker with the decision.

## What to record

| Change | File |
|---|---|
| Design decision, or an **(open)** item settled | `Docs/Description.md` |
| Character, enemy or class added, changed or removed | `Docs/Characters.md` |
| Battle setup, turns, actions, damage | `Docs/Battle.md` |
| Hex grid, coordinates, movement, battle camera | `Docs/Grid.md` |
| Environments, floor, props, maps | `Docs/Environment.md` |
| New C++ class, or a change in how classes relate | `Docs/Architecture.md` |

Lists that the owner fills in (`.json`) go in `Docs/Content/`. The notes explain them.

For a topic that fits none of these (items, spells, progression), create a new
file when there is first something to record, and add it to `Docs/README.md`.

## Testing

- Test what you implement. Add or update an automated test in the same task, in
  `Source/MyProject/Tests/`.
- Do not ask the owner to run the tests after every change. Run them all once
  the battlefield is done. Until then, check that the code compiles.
- The owner keeps the Unreal Editor open. Do not ask them to close it for every
  build. Tell them when to recompile from the editor (Ctrl+Alt+F11). Results
  of play and tests are in `Saved/Logs/MyProject.log`.
- Unreal Build Tool cannot build the editor target while Live Coding is active,
  not even from a copy of the project.
- If something was not built or run, say so clearly. If it cannot be tested
  automatically, explain how to check it by hand.
- Name tests `MyProject.<Area>.<What>`, e.g. `MyProject.Grid.HexDistance`.

## Code rules

- Keep gameplay rules separate from visuals. Rules use `FHexCoord` and never
  depend on 3D positions.
- Group source files by feature under `Source/MyProject/` (`Battle/`, `Grid/`,
  `Environment/`). Includes start from that folder, e.g. `"Grid/HexCoord.h"`.
