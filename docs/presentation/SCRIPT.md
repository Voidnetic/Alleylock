# Alleylock presentation: roles and script

About **15 minutes**: roughly 5 on slides and 10 in the game. Open `docs/presentation/index.html` in Chrome or Edge and press **F** for fullscreen.

**Keys:**
- **→**, Space or a click on the right half: next slide.
- **←**: previous slide.
- **N**: show or hide the script for the current slide on screen. Use it to rehearse, and keep it hidden in front of the class.
- `#7` at the end of the address jumps straight to slide 7.

## Before you start

- Build, open the editor with `garden_lane`, and check the game mode Blueprint the map uses has **HUD Class = MobaMenuHUD**.
- Do one full practice run of the demo. The first cast after opening the editor can show nothing while shaders compile, so open the editor early and cast every ability once.
- Plug in the gamepad (Rayyan is Player 2).
- Keep the browser and Unreal both open and switch with **Alt+Tab**.
- **Backup:** record a 2-minute screen capture of a match today. If the build breaks tomorrow, play that video during the demo slides.
- Handy console commands (press `~` in game):
  - `SetHeroLevel 6`: skip to the ultimate.
  - `GiveXP 200`: show the level-up animation.
  - `slomo 0.3`: make the Fighter's ultimate easy to see.
  - `MainMenu`: back to the lobby.

## Who presents what

| # | Slide | Speaker | Time |
|---|---|---|---|
| 1 | Press Start (title) | Hassan | 0:20 |
| 2 | Mission Brief | Hassan | 0:40 |
| 3 | Squad Select (who built what) | Hassan, then Rayyan | 0:40 |
| 4 | Game Loop (state machine) | Hassan | 0:40 |
| 5 | **LIVE DEMO 1: Lobby & Pick** | Hassan drives, Rayyan on hero select | **3:00** |
| 6 | Class Tree | Hassan | 1:00 |
| 7 | Hero Roster (polymorphism) | Hassan | 0:40 |
| 8 | Ability System (template method) | Hassan | 0:50 |
| 9 | Under the Hood (encapsulation, composition, observer, operators) | Hassan | 0:50 |
| 10 | Controls & AI (strategy, templates, bot) | Hassan | 0:40 |
| 11 | The Arena (minions, towers) | Rayyan | 0:50 |
| 12 | Feel & Effects (VFX) | Rayyan | 0:40 |
| 13 | **LIVE DEMO 2: Fight!** | Both play | **6:00** |
| 14 | Achievements (OOP checklist) | Hassan, then Rayyan | 0:40 |
| 15 | GG / questions | Both | rest |

Hassan covers the gameplay code and most of the OOP explanation: heroes, abilities, combat, controls, match flow, shop, bot and lobby. Rayyan covers the world and feel: minions, towers, maps, animation, effects, in-match HUD and hero select.

If you're short on time, cut slides 9 and 10 and say: "the rest of the patterns are on the checklist at the end". Never cut demo time.

---

## Script

### 1 · Press Start (Hassan)

> Hi everyone, I'm Hassan and this is Rayyan. Our OOP final project is **Alleylock**: a one-versus-one MOBA, like a tiny League of Legends played in a single alley. We built it in Unreal Engine 5, with all the gameplay written in C++. We'll keep the slides short, because most of what we want to show is the game itself, running live.

### 2 · Mission Brief (Hassan)

> The goal is simple. Each side has towers and a core at the end of the alley. Minions walk down the lane in waves, and you fight the other hero to push forward. First core destroyed wins.
>
> There are four heroes with four abilities each, levels up to 18, an item shop, and two ways to play: against our AI bot, or two players in split-screen, one on keyboard and one on a gamepad.

### 3 · Squad Select (Hassan, then Rayyan)

**Hassan:**
> We split the work by area so we wouldn't overwrite each other's work. I built the gameplay underneath: the class hierarchy for characters and heroes, the ability system, combat, the controls, the match rules, the shop, the bot, and the lobby.

**Rayyan:**
> And I built the world and how it feels: the minions and their AI, the towers and cores, the maps, animation and models, all the visual effects, and the in-game HUD and hero select cards.

### 4 · Game Loop (Hassan)

> The whole match is a **state machine** with four phases: main menu, hero select, in progress and ended.
>
> The game state stores the phase privately, and only the game mode is allowed to change it. We did that with a C++ **friend class**, so nothing else in the code can accidentally end a match.
>
> And one key, Enter, does a different job depending on the phase: it presses a menu button, locks in a hero, or starts a rematch.

### 5 · LIVE DEMO 1: Lobby & Pick (Hassan drives, ~3 min)

*Alt+Tab to Unreal, press Play.*

**Hassan:**
> This is the lobby. The hero on the right isn't a picture: it's the real 3D model, filmed by its own camera, which is a class that inherits from Unreal's camera actor.
>
> *[Click HEROES.]* Here you can browse every hero: its role, how its stats compare to the others, its passive and all four abilities. All this text comes straight from the C++ hero classes.
>
> *[Click CONTROLS.]* We have two control schemes. Top-down, like League, where you right-click to move, and third-person with WASD. Switching is one object swap. I'll explain that in a minute.
>
> *[Click PLAY, choose TWO PLAYERS, CONFIRM.]*

**Rayyan** *(on the gamepad, or the mouse for Player 1)*:
> This is the hero select I made. Each card shows the hero's portrait and abilities. The chosen one pops out with an animation, and you can pick with the mouse, the keyboard or the gamepad. Tab switches between playing the bot and split-screen.
>
> *[Both lock in. When the match starts, Alt+Tab back to the slides.]*

> **Hassan:** We'll come back to the match in a moment. First, how it's built.

### 6 · Class Tree (Hassan)

> This is the core of our OOP design.
>
> Everything that can be damaged implements one **interface**, `IDamageable`, which has a pure virtual `ReceiveDamage` function.
>
> Heroes and minions get it through `AMobaCharacter`, an **abstract** class that holds health, team and status effects. `AHero` is abstract too. The four heroes **inherit** from it and only set their own stats, abilities and passive.
>
> Rayyan's towers and cores implement the same interface through their own base class, `AStructure`.
>
> So a projectile, a sword swing or a tower laser all call the same function on whatever they hit, without knowing whether it's a hero, a minion or a tower.

*If asked why it says PURE_VIRTUAL instead of `= 0`:*
> Unreal has to build a default object of every class, so it can't have true pure virtual functions on its own classes. `PURE_VIRTUAL` is Unreal's equivalent: it crashes with a clear message if a subclass forgets to override. `IDamageable` isn't an Unreal object, so it uses a real `= 0`.

### 7 · Hero Roster (Hassan)

> All four heroes share `AHero`, but each one plays differently. The passive is just one **overridden virtual function**:
> - the Tank overrides `ModifyIncomingDamage` to take 10% less damage;
> - the Fighter overrides `OnBasicAttackHit` to heal;
> - the Mage overrides `OnAbilityHit` to get mana back;
> - the Assassin overrides `ModifyOutgoingDamage` to finish off low-health enemies.
>
> The combat code calls these hooks on any hero, and the right version runs. That's **polymorphism**.
>
> Each hero's **constructor** sets its stats and builds its kit with a **templated** `AddAbility` function.

### 8 · Ability System (Hassan)

> Every ability in the game goes through one function, `TryActivate`, in the abstract `UAbility` class.
>
> It checks the rules once: is the ability learned, is the hero stunned, is it on cooldown, is there enough mana. Then it calls the virtual `Activate`, and finally spends the mana and starts the cooldown. That's the **Template Method** pattern: the base class fixes the steps, and subclasses fill in one step.
>
> Projectiles, dashes, areas and status abilities each only override `Activate`. They also override their aim preview and their range, which is how our bot can use any ability without special code.

### 9 · Under the Hood (Hassan)

> A few more concepts.
>
> **Encapsulation:** health is private and only changes through `ApplyDamage` or `Heal`, so it can never go below zero by mistake. Gold can only be spent through a function that refuses to go negative.
>
> **Composition:** a character *has* a health component and a status component instead of inheriting them, and the inventory lives on the player state, so you keep your items when you die. Towers reuse the exact same health component.
>
> **Observer:** components broadcast events like `OnHealthChanged`, and whoever cares, like the HUD, listens.
>
> And we **overloaded the plus and times operators** on our stat block, so a hero's stats are one readable line of maths.

### 10 · Controls & AI (Hassan)

> Controls use the **Strategy** pattern. The player controller holds a control scheme object, and switching between top-down and third-person just swaps that object, even mid-game.
>
> We used **templates** for queries like `FindNearestEnemy`, which works for any type of actor. Towers call it with characters only, so they never shoot buildings.
>
> And the bot is a separate AI controller that drives the exact same hero class a player uses, with a **state machine**: push the lane, fight when it's winning, retreat to heal when it's low. The hero doesn't know or care who is controlling it.

### 11 · The Arena (Rayyan)

> On my side, the alley itself.
>
> Minions come from a wave spawner that uses the **Factory** pattern: each wave is a list of minion classes, so adding a new kind of minion means adding it to the list, not changing the spawner.
>
> Each minion runs a small **state machine** (idle, marching, chasing, attacking), and it picks targets by priority: enemy minions first, then heroes, then the tower.
>
> Towers and cores share a base class, `AStructure`, with health, team, the damage rules and the laser. The front tower has to fall before the next one can be hit, and towers heal heroes of their own team. The core **overrides** one function, `HandleDestroyed`, to end the match; everything else is reused.

### 12 · Feel & Effects (Rayyan)

> I also worked on how the game feels. These are Unreal **subsystems**:
> - a red outline on enemies;
> - aim previews that show exactly what an ability will hit;
> - a blackout when someone casts an ultimate;
> - walls that fade out when they block your view.
>
> They all work per player, so in split-screen each half is correct.
>
> Effects use **inheritance** too. An abstract fading effect handles the timing and clean-up, and each effect only overrides `UpdateEffect` to animate itself. The Fighter's ultimate is built from those.

### 13 · LIVE DEMO 2: Fight! (both, ~6 min)

*Alt+Tab to Unreal. If the match from demo 1 is still running, carry on. Otherwise Play → Two Players → lock in.*

**Hassan** (keyboard):
> Right-click to move, left-click attacks. If I *hold* an ability key, the floor shows the aim preview, and releasing casts it.
>
> Holding Ctrl plus a key learns or upgrades an ability with a skill point, and the ultimate unlocks at level 6.
> *[If you're below 6: `~`, then `SetHeroLevel 6`, then Ctrl+R.]*
>
> *[Walk back to base, press B.]* In base I can open the shop and buy an item, and my stats go up straight away.

**Rayyan** (gamepad):
> Here comes the first minion wave, 15 seconds in. They walk the lane and fight each other first.
>
> *[Walk under the enemy tower.]* If I walk under the enemy tower it fires its laser at me. The ring around it is its health. My own tower heals me when I go back.
>
> You can see the outline on enemies and the health arcs under the minions.
>
> *[Cast an ultimate.]* And that's the ultimate blackout.

**Both:**
> *[Push together and destroy the core. To save time, one player can let the other win.]*
>
> **Hassan:** And that's the victory screen, with the stats from the match. From here you can play again or go back to the lobby.

*If there's time: PLAY AGAIN against the bot for 30 seconds, to show the AI fighting and retreating.*

### 14 · Achievements (Hassan, then Rayyan)

**Hassan:**
> To sum up the OOP side: all four pillars, encapsulation, inheritance, polymorphism and abstraction, run through the whole game. On top of that we used an interface, composition, templates, operator overloading, a friend class, constructors and enums.

**Rayyan:**
> And five design patterns: Strategy for the controls, Template Method for abilities and effects, Observer for events, state machines for the match, the bot and the minions, and Factory for the minion waves. Every one is listed with its exact class in our OOP map document in the repository.

### 15 · GG (both)

> That's Alleylock. Thanks for watching. We're happy to take questions, and if anyone wants to try a round, the controller's right here.

---

## Likely questions

**Why C++ and not Blueprints?**
The project is graded on OOP, and C++ lets us show real classes, inheritance, virtual functions, templates and operator overloading. Blueprints are only used to plug in assets like meshes and effects.

**What's the difference between your interface and your abstract classes?**
`IDamageable` only says *what* can be done (receive damage) and has no data. Two unrelated hierarchies, characters and structures, both implement it. `AMobaCharacter` is an abstract class with real data and shared code (health, team, status) that its children inherit.

**Where's polymorphism happening at runtime?**
For example, `Ability->TryActivate()` calls the right `Activate()` for each ability type. Another is `Hero->ModifyIncomingDamage()`, where only the Tank's version reduces damage.

**Why composition for health instead of putting it in the base class?**
Towers also need health, but a tower isn't a character. A `UHealthComponent` can be added to anything, so both hierarchies share it without sharing a parent.

**How does the bot work?**
`AHeroBotController` possesses a normal hero. On a short timer, `Think()` picks a state from its health and nearby enemies (Pushing, Fighting, Retreating, Dead) and runs that state's update. It earns gold and XP and buys items like a player.

**What was hardest?**
- **Hassan:** making every ability work for the player, the bot and the aim preview without special cases. That's what the virtual functions on `UAbility` solved.
- **Rayyan:** pick your own, for example minion targeting or making the effects show correctly in split-screen.
