# Alleylock presentation: roles and script

About **12 minutes**: under 4 on slides, about 8 in the game. Open `docs/presentation/index.html` in Chrome or Edge.

**Keys:**
- **F**: fullscreen.
- **→**, Space or a click on the right half: next slide.
- **←**: back a slide.

## Before you start

- Build, open the editor with `garden_lane`, and press Play once so the shaders are ready.
- Check that the game mode Blueprint the map uses has **HUD Class = MobaMenuHUD**.
- Plug in the gamepad (Rayyan is Player 2).
- Keep the browser and Unreal both open and switch between them with **Alt+Tab**.
- **Backup:** record a 2-minute video of a match today, and play it if the build breaks tomorrow.
- **Screenshots:** while playing, press **Win+Shift+S** (or type `HighResShot 1` in the console; it saves to `Saved/Screenshots/`). Save them in `docs/presentation/img/shots/` as `lobby`, `hero-select`, `fight` and `victory` (.png or .jpg). A "From the alley" slide then shows them after slide 2. With none, that slide is skipped.
- Console commands (`~` in game):
  - `SetHeroLevel 6`: jump to the ultimate.
  - `MainMenu`: back to the lobby.

## Who presents what

| # | Slide | Speaker | Time |
|---|---|---|---|
| 1 | Title | Hassan | 0:20 |
| 2 | The game and the team | Hassan, then Rayyan | 0:50 |
| (2b) | From the alley (screenshots, only if you added them) | Hassan | 0:20 |
| 3 | **LIVE DEMO 1: Champion Select** | Hassan, then Rayyan | **2:30** |
| 4 | How it's built (class tree and passives) | Hassan | 1:00 |
| 5 | Design patterns | Hassan, then Rayyan | 1:10 |
| 6 | **LIVE DEMO 2: Fight!** | Both | **5:30** |
| 7 | OOP checklist, GG, questions | Both | 0:30 + questions |

If you're short on time, skip slide 5 and say "the patterns are on the checklist at the end". Never cut demo time.

---

## Script

### 1 · Title (Hassan)

> Hi, I'm Hassan, this is Rayyan, and this is **Alleylock**: a one-versus-one MOBA in a single lane, made in Unreal Engine 5 with C++. These are our four heroes. We'll keep the slides short, because we'd rather show you the game.

### 2 · The game and the team (Hassan, then Rayyan)

**Hassan:**
> Each side has towers and a core. Minions push down the lane, and you fight the other hero to break through. First core destroyed wins. You can play against our AI bot, or two players in split-screen.
>
> I built the gameplay: heroes, abilities, combat, controls, the match flow, the shop, the bot and the lobby.

**Rayyan:**
> I built the world and how it feels: minions, towers and cores, the map, models and animation, the effects, the in-match HUD and the hero select.

### 2b · From the alley (only if you added screenshots, Hassan)

> A few shots of the game, and the map is a night-time garden. But it's better live, so let's play.

### 3 · LIVE DEMO 1: Champion Select

*Alt+Tab to Unreal, press Play.*

**Hassan:**
> This is the lobby. The hero is the real 3D model, filmed by its own camera.
>
> *[Click HEROES.]* Every hero's stats, passive and abilities, read straight from the C++ classes.
>
> *[Click CONTROLS.]* Two control schemes: top-down like League, or third-person.
>
> *[PLAY → TWO PLAYERS → CONFIRM.]*

**Rayyan:**
> This is the hero select. Hover a card to pick a hero, and it pops out. Tab switches between the bot and split-screen. *[Both lock in.]*

*Alt+Tab back to the slides and leave the match running.*

### 4 · How it's built (Hassan)

> Everything that can be hit implements one **interface**, `IDamageable`.
>
> Heroes and minions get it through `AMobaCharacter`, an **abstract** class with health, team and status. Towers and cores get it through `AStructure`. Our four heroes **inherit** from the abstract `AHero`.
>
> On the right is **polymorphism**: when a hero takes damage, the code calls one virtual function, and each hero's override gives it its passive. The Tank takes less damage, the Fighter heals, the Mage gets mana back, and the Assassin finishes off low-health enemies.

### 5 · Design patterns (Hassan, then Rayyan)

**Hassan:**
> Every ability goes through one function that checks mana, cooldown and stuns, then calls a virtual `Activate`. That's the **Template Method** pattern.
>
> Controls are a **Strategy**: swapping top-down for third-person is swapping one object.
>
> The match and the bot are **state machines**. Health and gold are **encapsulated**: private, and changed only through functions that check the rules.

**Rayyan:**
> The minion spawner is a **Factory**: it builds each wave from a list of classes. Minions run their own state machine.
>
> The core **overrides** one function to end the match, and the effects use the same Template Method idea as the abilities.

### 6 · LIVE DEMO 2: Fight!

*Alt+Tab to Unreal.*

**Hassan:**
> Right-click to move, left-click to attack. Holding an ability key shows where it will hit; letting go casts it. Ctrl plus a key learns an ability. *[`SetHeroLevel 6`, Ctrl+R, cast the ultimate.]*
>
> *[In base, press B.]* The shop: buy an item, and the stats go up straight away.

**Rayyan:**
> Here's the minion wave. They fight each other first. *[Walk under the enemy tower.]* The tower fires its laser, and my own tower heals me. *[Cast an ultimate.]* And that's the ultimate effect.

**Both:**
> *[Push to the core and destroy it. To save time, one of you can let the other win.]*
>
> **Hassan:** And that's the victory screen.

### 7 · OOP checklist, GG (Hassan, then Rayyan)

**Hassan:**
> Here's every OOP concept in the project: all four pillars, an interface, composition, templates, operator overloading and a friend class.

**Rayyan:**
> And five design patterns. Each one is mapped to its exact class in our OOP map document. Thanks for watching. Any questions?

---

## Likely questions

**Why C++ and not Blueprints?**
The project is graded on OOP, and C++ lets us use real classes, virtual functions, templates and operator overloading. Blueprints only plug in the art.

**Interface or abstract class: what's the difference here?**
`IDamageable` has no data and only says "can take damage"; two separate families, characters and structures, both implement it. `AMobaCharacter` is an abstract class with real shared data and code.

**Why is health a component and not part of the base class?**
Towers need health too, but a tower isn't a character. The same `UHealthComponent` is added to both.

**How does the bot work?**
`AHeroBotController` controls a normal hero, just like a player would. A state machine picks Pushing, Fighting, Retreating or Dead from its health and nearby enemies. It earns gold and buys items like a player.
