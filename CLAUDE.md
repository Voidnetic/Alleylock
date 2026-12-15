# Alleylock: notes for Claude

Read this at the start of every session. Two people build this project, **Hassan** and **Rayyan**, each with their own Claude Code. Neither Claude can see the other's conversations or memory, so anything both sides need to know goes in this repo (this file, `README.md`, `docs/`), not only in chat.

Both developers are new to Unreal Engine.

**Assume the person is away from the screen and do every step yourself.** Don't hand them editor or terminal steps:
- Use the Unreal MCP (`unreal-mcp` tools) by default for anything in the editor: placing/inspecting actors, setting properties, saving assets, starting/stopping Play-In-Editor, screenshots to check your work.
- Build from the terminal yourself (`Build.bat AlleylockEditor Win64 Development -Project=<path>\Alleylock.uproject`). The editor must be closed for that: save everything through the MCP first (`save_assets` with an empty list), then close it, build, and reopen it.
- Test changes in Play-In-Editor through the MCP before calling them done.
- Only if something truly can't be done that way, give exact menu paths and what to click, and say plainly that the person has to do it.

## Project

- Local 1v1 single-alley MOBA (ARAM-style). OOP university final project, graded on OOP concepts.
- **Unreal Engine 5.8**, gameplay in **C++**. Don't change `EngineAssociation` or "switch engine version" without both people agreeing: assets saved in a newer engine can't be opened in an older one.
- Setup, controls and how to test: `README.md`. Animation plan: `docs/ANIMATION_GUIDE.md`.

## Who owns what

Stay inside your own area. If a task needs a change in the other person's files, say so and let the person tell their teammate first, or keep the change as small as possible and call it out in the commit message.

| Area | Owner |
|---|---|
| `Core/`, `Combat/`, `Abilities/`, `Characters/` (MobaCharacter, Hero, `Heroes/`), `Controls/`, `Player/`, `Game/`, `Shop/` | Hassan |
| `Characters/Minions/`, `Structures/`, `Animation/`, `Camera/` (camera fade), `VFX/` (team-visible effects), final UI widgets (replacing `UI/MobaPrototypeHUD`), the main map | Rayyan |
| `README.md`, `docs/`, `CLAUDE.md`, `Config/` | shared (edit carefully, pull first) |

Shared base classes (`AMobaCharacter`, `AHero`, `IDamageable`, `AMobaGameMode`) are used by both sides. Changing their public functions can break the other person's code.

## Code style

Match the existing code:
- Paths under `Source/Alleylock/`, includes start there: `#include "Characters/Hero.h"`.
- Unreal naming (`A` actors, `U` objects/components, `F` structs, `E` enums, `I` interfaces, `b` bools), tabs for indentation.
- A header comment on every class saying what it is for, and an `OOP: <CONCEPT>.` note where it shows one (inheritance, polymorphism, templates...).
- Keep values tweakable with `UPROPERTY(EditDefaultsOnly/EditAnywhere, Category = ...)` instead of hard-coding them.
- After adding or renaming a `.h`/`.cpp`, the person must close the editor, right-click `Alleylock.uproject` > **Generate Visual Studio project files**, and rebuild. Remind them.

## Keep the docs current

- When code shows an OOP concept, add or update its row in `docs/OOP_MAP.md` (it's used for the report and viva).
- When you add something the other person needs to use or test, add it to `README.md`.

## Git

- `git pull` before starting work. Commit small and often with clear messages.
- Large binaries (`.uasset`, `.umap`, `.fbx`, textures, audio) go through Git LFS automatically (`.gitattributes`). Free LFS quota is about 1 GB: never commit whole Paragon/Fab packs, only migrated assets that are actually used.
- Binary assets can't be merged. Lock before editing: `git lfs lock <path>`, then `git lfs unlock <path>` when done. Only Rayyan edits the main map.
- Never commit `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/` or `.sln` files (already in `.gitignore`).
