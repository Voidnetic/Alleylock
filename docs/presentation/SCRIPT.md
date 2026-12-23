# Alleylock presentation: script

This is the script for the **final deck**: Rayyan's presentation with the night-garden background and the team and OOP slides added (12 slides, `Alleylock_presentation.html`, sent separately because it's 23 MB). Each slide's speaker notes hold a shorter version of these lines.

About **15 minutes**: about 7 on slides, about 8 in the game. Open the deck in Chrome or Edge and press **F11** for fullscreen.

**Moving through it:** **→**, Space or the arrow buttons at the bottom go forward; **←** goes back. Slides 2 and 8 build up one click at a time, so press → until the next slide appears.

## Before you start

- Use the laptop with the **latest packaged build** (Rayyan's `Alleylock.exe`), or the editor with `garden_lane` already played once so the effects' shaders are ready.
- Plug in the gamepad (Rayyan is Player 2). For a PS5 controller, start the game through Steam or run DS4Windows.
- Keep the deck and the game both open and switch with **Alt+Tab**. Have the game waiting on the title screen.
- **Backup:** record a 2-minute video of a match and play it if the build breaks.
- Console commands (`~` in game; only in editor or development builds):
  - `SetHeroLevel 6`: jump to the ultimate.
  - `SetHeroLevel 18`: enough skill points for everything.
  - `slomo 0.3`: slow motion, good for the Fighter's ultimate.

## Who says what

| # | Slide | Speaker | Time |
|---|---|---|---|
| 1 | Alleylock (title) | Rayyan | 0:20 |
| 2 | What is Alleylock? | Rayyan | 0:40 |
| 3 | MOBA matches take too long | Hassan | 0:30 |
| 4 | Our solution | Hassan | 0:25 |
| 5 | Tools we used | Rayyan, then Hassan | 0:35 |
| 6 | Who built what | Hassan, then Rayyan | 0:35 |
| 7 | Two people, one codebase | Rayyan, then Hassan | 0:45 |
| 8 | Meet the characters | Hassan | 0:45 |
| 9 | The class tree | Hassan, then Rayyan | 1:10 |
| 10 | Same rules, different behaviour | Hassan, then Rayyan | 1:00 |
| 11 | Every OOP concept, in our code | Hassan, then Rayyan | 0:40 |
| 12 | **LIVE DEMO** | Both | **8:00** + questions |

If you're short on time, shorten slides 7 and 11. Never cut the class tree (slide 9): it's the core of the OOP marks. Never cut demo time.

---

## Script

### 1 · Alleylock (Rayyan)

> Hello everyone. We're Rayyan and Hassan, and this is **Alleylock**, a game we built in Unreal Engine 5 with C++. We'll spend a few minutes on the idea and how we built it, especially the object-oriented design, and then we'll play it live.

### 2 · What is Alleylock? (Rayyan)

> Alleylock is a MOBA, a multiplayer online battle arena. There are two sides, one lane, and a line of towers on each side.
>
> *[Click]* **Defend:** minions and the enemy hero keep pushing towards your towers, and you have to hold them back.
>
> *[Click]* **Destroy:** at the same time you push forward and break the enemy towers one by one. When the last one falls, you win. The whole game is balancing those two jobs.

### 3 · MOBA matches take too long (Hassan)

> This is League of Legends, the best-known MOBA. The problem is time: if neither side can break through, one match can go on for hours. The longest professional Dota 2 match lasted 3 hours and 20 minutes. You can't fit that into a short break, and you can't leave halfway without letting your team down.

### 4 · Our solution (Hassan)

> Our answer is Alleylock. It keeps the parts that make a MOBA fun, heroes, abilities, minions, towers and items, and fits them into about 10 minutes. It's one against one on a single lane, so you're in the fight almost straight away. You can play against our AI bot, or two players on one PC in split-screen.

### 5 · Tools we used (Rayyan, then Hassan)

**Rayyan:**
> Unreal Engine 5.8 runs the game, the map, the lighting and the effects. Blender was for our 3D work, and Sketchfab gave us some ready-made models.

**Hassan:**
> And all the gameplay is written in **C++**. That's where the object-oriented design lives, and it's what the next few slides are about.

### 6 · Who built what (Hassan, then Rayyan)

**Hassan:**
> I built the gameplay: the heroes and their abilities, combat, levels, gold and the shop, the controls, split-screen and the AI bot, plus the lobby and the victory screen.

**Rayyan:**
> I built the world and how it looks: the minions, towers and cores, the map, the models and animation, all the visual effects, the in-match HUD and the hero select screen.

### 7 · Two people, one codebase (Rayyan, then Hassan)

**Rayyan:**
> All the rules are in C++ classes. Blueprints only plug in the models, animations and effects. We each own our own folders, and the shared base classes are the contract between us. My minions and towers plug into Hassan's combat through the same interface, so neither of us had to change the other's code.

**Hassan:**
> We used Git with a branch per feature, and Git LFS for the big models and maps. We drew UML class diagrams before writing code and kept an OOP map document up to date. And we tested every feature in the editor, with cheat commands like `SetHeroLevel`, so we didn't have to play ten minutes to test an ultimate.

### 8 · Meet the characters (Hassan)

> There are four heroes. *[Click for each one.]*
>
> **Tank:** the most health and armor. His ultimate, Earthshatter, slams the ground and stuns everyone around him.
>
> **Fighter:** heals from his basic attacks. His ultimate, Decimate, makes him vanish and land 20 slashes in two seconds.
>
> **Mage:** our ranged hero. Low health, high damage from range, and Thunderstorm calls down a lightning strike.
>
> **Assassin:** hits harder on weakened targets, and his ultimate finishes them off.
>
> In the code, each of these is its own class, and that's where the OOP starts.

### 9 · The class tree (Hassan, then Rayyan)

This is the most important slide for the OOP marks. Point at the tree as you talk.

**Hassan:**
> Everything in the game that can be hit, heroes, minions, towers and the core, implements one **interface**: `IDamageable`. It has a single pure virtual function, `ReceiveDamage`. Combat code never asks "is this a hero or a tower?": it just calls `ReceiveDamage` on whatever it hit.
>
> Heroes and minions share an **abstract** base class, `AMobaCharacter`, which holds health, team and status effects. It's abstract, so you can never place a plain "MOBA character" in the game, only a real hero or minion.
>
> Below that, `AHero` is also abstract. It holds the stats, mana, levels and the abilities. Our four heroes **inherit** from it, so `ATank`, `AFighter`, `AMage` and `AAssassin` only describe what's different about them.
>
> On the right is **polymorphism**. When any hero takes damage, the code calls one virtual function, and each hero overrides it with its passive. The Tank's override takes 10% less damage, the Fighter heals on hit, the Mage gets mana back, and the Assassin executes low-health enemies. It's one call with four different behaviours.

**Rayyan:**
> My side of the tree works the same way. Minions inherit from the abstract `AMinion`, with a small and a big minion. Towers and the core inherit from the abstract `AStructure`, which also implements `IDamageable`. That's why Hassan's abilities can hit my towers without knowing anything about them.

### 10 · Same rules, different behaviour (Hassan, then Rayyan)

**Hassan:**
> We also used design patterns.
>
> **Template Method:** every ability goes through one function, `TryActivate`. It checks mana, cooldown and stuns in the same way for every ability, then calls the virtual `Activate`, which each ability fills in. The rules are written once, and the behaviour is different for each ability.
>
> **Strategy:** the controls. Top-down and third-person are two control-scheme objects, and switching between them just swaps one object at runtime.
>
> **State machine:** the match moves from the main menu to hero select, the match and the end screen. The AI bot switches between pushing, fighting and retreating.
>
> **Encapsulation:** health and gold are private. They only change through functions like `ApplyDamage` and `SpendGold`, which check the rules first.

**Rayyan:**
> The minion spawner is a **Factory**: it builds each wave from a list of minion classes, so adding a new minion type means adding it to the list, not rewriting the spawner. The minions run their own **state machine**: march, chase and attack.
>
> The core shows **polymorphism** too: it overrides `HandleDestroyed` so that destroying it ends the match. And my effects use the same **Template Method** idea as the abilities: the base class runs the timing, and each effect only overrides `UpdateEffect`.

### 11 · Every OOP concept, in our code (Hassan, then Rayyan)

**Hassan:**
> Here's everything in one place. All four pillars: **encapsulation**, **inheritance**, **polymorphism** and **abstraction**. An **interface**, `IDamageable`. **Composition**: a hero *has* a health component and a list of abilities, and the towers reuse the same health component. **Templates**: `AddAbility<T>` builds any ability type, and `FindNearestEnemy<T>` finds the nearest enemy of any type. And **operator overloading**: hero stats are added and multiplied with `+` and `*` on `FStatBlock`.

**Rayyan:**
> And the four design patterns: **Strategy**, **Template Method**, **Observer**, where the HUD listens to `OnHealthChanged` and updates itself, and **Factory**. Every one of these is mapped to its exact class in our OOP map document. Now let's play it.

### 12 · LIVE DEMO (both)

*Alt+Tab to the game. It should be waiting on the title screen: press Enter.*

As you play, **point out the OOP you just talked about** (the lines in *[OOP]*). That links the code to what everyone is seeing.

**Hassan: the lobby**
> This is the lobby. The hero isn't a picture: it's the real 3D model, filmed by its own camera on a small stage.
>
> *[Open the Heroes page.]* Every hero's stats, passive and abilities come straight from the C++ hero classes.
>
> *[OOP] Each hero is a subclass of `AHero`; this page just asks each one for its data.*
>
> *[Controls toggle.]* Top-down like League, or third-person with WASD.
>
> *[OOP] That's the Strategy pattern: switching swaps one control-scheme object.*
>
> *[Play → Two Players.]* Two players on one PC: me on the keyboard, Rayyan on the gamepad.

**Rayyan: hero select**
> This is the hero select. Each card shows the hero and its abilities, and you can use the mouse, keys or the gamepad. Tab switches between the bot and split-screen. *[Both lock in.]*

**Hassan: fighting**
> Right-click to move, left-click to attack. Holding an ability key shows on the floor exactly where it will hit, and letting go casts it.
>
> *[OOP] Every cast goes through `TryActivate`: the Template Method from slide 10. If I'm out of mana, the same check stops every ability.*
>
> Abilities start locked. Each level gives a skill point, and Ctrl plus the key spends it. The ultimate unlocks at level 6. *[`SetHeroLevel 6`, Ctrl+R, cast the ultimate.]*
>
> *[Back in base, press B.]* The shop: buy an item and the stats go up straight away.
>
> *[OOP] The new stats are worked out with the overloaded `+` and `*` on `FStatBlock`.*

**Rayyan: the lane**
> Here's a minion wave. *[OOP] The Factory built it from a list of minion classes, and each minion runs its own state machine.* They fight each other first. Enemies have a red outline and a health arc under them.
>
> *[Walk to the enemy tower.]* Only the front tower can be hit; the ones behind are protected until it falls. Towers shoot a laser in their team's colour.
>
> *[OOP] The tower takes damage through the same `IDamageable` interface as the heroes.*
>
> *[Cast an ultimate.]* During an ultimate, the screen goes dark around the fight.

**Both: the win**
> *[Push to the core and destroy it. To save time, one of you can let the other win.]*
>
> **Rayyan:** *[OOP] The core overrides `HandleDestroyed`, which ends the match...*
>
> **Hassan:** ...and that's the victory screen. Thank you! Any questions?

---

## Every feature in the game

> **Check with Rayyan:** his characters slide calls the Assassin's ultimate **Hellrend** (a wall of fire), but the table below, from the code on `hassan/main-menu`, still has **Death Mark**. Use whatever his build has.


Use this to know what you can show, and to answer "can it do X?". ★ marks the ones worth showing in the demo.

### Match
- ★ 1v1 in a single lane. Each team has 2 towers and a core, and destroying the enemy core wins.
- ★ **Vs bot** or **split-screen** (Player 2 on a gamepad).
- ★ Phases: lobby → hero select → match → victory/defeat → play again or back to the lobby.
- A 10-minute match clock in the top bar.

### Heroes

| Hero | Passive | Q | W | E | R (ultimate) |
|---|---|---|---|---|---|
| Tank | takes 10% less damage | Seismic Slam: a line of rocks and a slow | Iron Skin: a shield | Grapple Bolt: skillshot, 1 s stun | Earthshatter: big slam around him, ring of rocks, 1.25 s stun |
| Fighter | basic attacks heal 12% | Lunge: dash and hit | Cleave: hits all around | Battle Cry: +30 attack damage | Decimate: vanishes, 20 slashes in 2 s, finishing slash |
| Mage (ranged) | +15 mana per ability hit | Arc Bolt: skillshot | Static Field: delayed area and slow | Blink: teleport | Thunderstorm: huge delayed lightning strike and slow |
| Assassin | +25% damage to enemies under 40% HP | Shadow Strike: dash and hit | Venom: poison | Smoke Veil: speed boost and a healing smoke cloud | Death Mark: big hit and heavy poison |

- The Fighter's sword swings also send out a sword wave.

### Combat
- ★ **Hold to aim:** holding a key shows the ability's shape on the floor; releasing casts it.
- ★ **Warning before delayed hits:** the Mage's W and R and the Tank's Q and R show where they'll land, to everyone, so they can be dodged.
- Status effects: stuns, slows, shields, poison and buffs.
- Basic attacks hit the nearest enemy, or swing toward the cursor.

### Progression
- ★ Levels 1 to 18, with stats growing every level.
- ★ **Skill points:** every ability starts locked, and each level gives one point to learn or upgrade an ability (Ctrl + key). Q, W and E have 5 ranks; the ultimate unlocks at 6 and has 3.
- **Level advantage:** a higher-level hero does more damage to a lower-level one.
- **Gold:** you start with 500 and earn 3 per second, plus gold for last hits and kills (300 for a hero). XP comes from kills nearby.
- ★ **Shop** (B in base, or while dead), 6 slots:
  - Iron Blade: +15 attack damage
  - Spark Tome: +30 ability power
  - Vital Gem: +180 max health
  - Plated Vest: +20 armor
  - Quick Glove: +0.2 attacks per second
  - Swift Boots: +60 move speed

  Selling refunds half, and items are kept when you die.
- Bases heal 10% health and mana per second once you're out of combat for 8 s.
- Dead heroes respawn after a timer that grows with level.

### Minions and towers
- ★ A minion wave at 0:15, then every 25 s. Waves alternate between 3 small minions and 2 small + 1 big.
- Minions target enemy minions first, then heroes, then the tower.
- ★ **Towers:** only the front one can be damaged, so they fall from mid outward and the core last. They shoot a laser at enemies, and their health shows as a ring.

### Controls
- ★ Top-down (right-click to move, like League) or third-person (WASD and mouse look), switchable.
- Full gamepad support for Player 2. Mouse-wheel zoom.

### AI bot
- ★ Plays a random hero as a real opponent: pushes, fights, retreats to heal below 20% health, learns abilities and buys items.

### Look and feel
- ★ The lobby with a 3D hero showcase and the Heroes page (Hassan); the hero select cards (Rayyan).
- ★ Red outline on enemies, and health arcs under enemy units.
- ★ **Ultimate blackout:** the caster's screen goes dark around the fight during an ultimate.
- Walls fade when they hide your hero. Each split-screen half handles this separately.
- In-match HUD: health, mana and XP bars, ability icons with cooldowns and ranks, a level and gold panel, and a level-up animation.
- Ability effects for every hero.

---

## Likely questions

**Why C++ and not Blueprints?**
The project is graded on OOP, and C++ lets us use real classes, virtual functions, templates and operator overloading. Blueprints only plug in the art.

**Interface or abstract class: what's the difference here?**
`IDamageable` has no data and only says "can take damage"; two separate families, characters and structures, both implement it. `AMobaCharacter` is an abstract class with real shared data and code.

**Why is health a component and not part of the base class?**
Towers need health too, but a tower isn't a character. The same `UHealthComponent` is added to both.

**How does the bot work?**
`AHeroBotController` controls a normal hero, just like a player does. A state machine picks Pushing, Fighting, Retreating or Dead from its health and nearby enemies. It earns gold and buys items like a player.

**How do the two of you not break each other's code?**
We each own separate folders, and shared base classes like `AMobaCharacter` and `IDamageable` are the contract between them. Rayyan's minions and towers plug into Hassan's combat through the same interface, without either side changing the other's code.

**Did you use a friend class?**
Yes. `AMobaGameState` declares `friend class AMobaGameMode`, so only the game mode can call the private functions that change the match phase (`StartMatch`, `EndMatch` and so on). Nothing else can change the phase by accident.

**Where exactly is polymorphism happening at runtime?**
Two places you saw in the demo. Every ability cast calls `TryActivate()` on a `UAbility*`, and the right subclass's `Activate()` runs. When something is hit, combat calls `ReceiveDamage()` on an `IDamageable`, and a hero, minion or tower each handles it its own way.

