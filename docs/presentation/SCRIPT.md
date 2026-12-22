# Alleylock presentation: roles and script

About **12 minutes**: under 4 on slides, about 8 in the game. Open `Alleylock.html` (in this folder) in Chrome or Edge.

**Keys:**
- **F**: fullscreen.
- **→**, Space or a click on the right half: next slide.
- **←** or a click on the left half: back a slide.

## Before you start

- Use the laptop with the **latest full build** (Rayyan's). Open the editor with `garden_lane` and press Play once beforehand, so the effects' shaders are ready.
- Plug in the gamepad (Rayyan is Player 2).
- Keep the browser and Unreal both open and switch between them with **Alt+Tab**.
- **Backup:** record a 2-minute video of a match, and play it if the build breaks.
- Console commands (`~` in game):
  - `SetHeroLevel 6`: jump to the ultimate.
  - `SetHeroLevel 18`: enough skill points for everything.
  - `GiveXP 200`: show the level-up animation.
  - `slomo 0.3`: slow motion, good for the Fighter's ultimate.

## Who presents what

**Hassan built the gameplay:**
- heroes and the hero class hierarchy;
- the ability system and combat (damage, shields, stuns, slows, poison);
- levels, skill points, gold, XP and the shop;
- the two control schemes, split-screen and gamepad input;
- the match flow, the win condition and the AI bot;
- the lobby, the 3D hero showcase, the Heroes page and the victory screen.

**Rayyan built the world and how it looks:**
- minions, minion AI and the wave spawner;
- towers and cores;
- the map, models and animation;
- all the visual effects;
- the hero select cards and the in-match HUD.

| # | Slide | Speaker | Time |
|---|---|---|---|
| 1 | Title | Hassan | 0:20 |
| 2 | The game and the team | Hassan, then Rayyan | 0:50 |
| 3 | **LIVE DEMO 1: Champion Select** | Hassan, then Rayyan | **2:30** |
| 4 | How it's built (class tree and passives) | Hassan | 1:00 |
| 5 | Design patterns | Hassan, then Rayyan | 1:10 |
| 6 | **LIVE DEMO 2: Fight!** | Both | **5:30** |
| 7 | OOP checklist, GG, questions | Hassan, then Rayyan | 0:30 + questions |

If you're short on time, skip slide 5 and say "the patterns are on the checklist at the end". Never cut demo time.

---

## Script

### 1 · Title (Hassan)

> Hi, I'm Hassan, this is Rayyan, and this is **Alleylock**: a one-versus-one MOBA in a single lane, made in Unreal Engine 5 with C++. These are our four heroes. We'll keep the slides short, because we'd rather show you the game.

### 2 · The game and the team (Hassan, then Rayyan)

**Hassan:**
> Each side has towers and a core. Minions push down the lane, and you fight the other hero to break through. First core destroyed wins. You can play against our AI bot, or two players in split-screen.
>
> I built the gameplay: the heroes and their abilities, combat, levelling, gold and the shop, the controls and split-screen, the match rules and the AI bot, plus the lobby and the victory screen.

**Rayyan:**
> I built the world and how it looks: minions, towers and cores, the map, models and animation, all the effects, the hero select screen and the in-game HUD.

### 3 · LIVE DEMO 1: Champion Select

*Alt+Tab to Unreal, press Play.*

**Hassan:**
> This is the lobby. The hero isn't a picture: it's the real 3D model, filmed by its own camera on a little stage. That camera is a class that inherits from Unreal's camera actor.
>
> *[Open the Heroes page.]* Here you can look at every hero's stats, passive and abilities. All of this comes straight from the C++ hero classes.
>
> *[Controls toggle.]* There are two control schemes: top-down like League, where you right-click to move, or third-person with WASD. Switching swaps one object in the code; I'll show that in a minute.
>
> *[Play → Two Players.]* We can play against the bot or two players in split-screen, me on the keyboard and Rayyan on the gamepad.

**Rayyan:**
> This is the hero select I made. Each card shows the hero and their abilities, and the one you pick pops out. You can use the mouse, keys or the gamepad, and Tab switches between the bot and split-screen. *[Both lock in.]*

*Alt+Tab back to the slides and leave the match running.*

### 4 · How it's built (Hassan)

> Everything that can be hit implements one **interface**, `IDamageable`.
>
> Heroes and minions get it through `AMobaCharacter`, an **abstract** class with health, team and status effects. Towers and cores get it through `AStructure`. Our four heroes **inherit** from the abstract `AHero`.
>
> On the right is **polymorphism**: when a hero takes damage, the code calls one virtual function, and each hero's override is its passive. The Tank takes less damage, the Fighter heals, the Mage gets mana back, and the Assassin finishes off low-health enemies.

### 5 · Design patterns (Hassan, then Rayyan)

**Hassan:**
> Every ability goes through one function that checks mana, cooldown and stuns, then calls a virtual `Activate`. That's the **Template Method** pattern.
>
> Controls are a **Strategy**: swapping top-down for third-person is swapping one object.
>
> The match and the bot are **state machines**. Health and gold are **encapsulated**: they're private and only change through functions that check the rules.

**Rayyan:**
> The minion spawner is a **Factory**: it builds each wave from a list of classes. Minions run their own state machine.
>
> The core **overrides** one function to end the match, and the effects use the same Template Method idea as the abilities.

### 6 · LIVE DEMO 2: Fight!

*Alt+Tab to Unreal.*

**Hassan:**
> Right-click to move, left-click to attack. Holding an ability key shows on the floor exactly where it will hit; letting go casts it.
>
> Every ability starts locked. Each level gives a skill point, and Ctrl plus a key spends it. The ultimate unlocks at level 6. *[`SetHeroLevel 6`, Ctrl+R, cast the ultimate.]*
>
> *[Back in base, press B.]* The shop: buy an item, and the stats go up straight away. The base also heals you once you're out of combat.

**Rayyan:**
> Here's the minion wave, 15 seconds in. They fight each other first. The red outline shows enemies, and the arcs under them are their health.
>
> *[Walk to the enemy tower.]* Only the front tower can be hit; the ones behind it are protected until it falls. *[Cast an ultimate.]* When you cast an ultimate, the screen goes dark around the fight.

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

## Every feature in the game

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
