# Alleylock

A local 1v1 single-alley MOBA (ARAM-style) built in **Unreal Engine 5** with gameplay in **C++**.
OOP final project by Syed Hassan Abbas and Rayyan Waqas Aman.

## First-time setup (Windows)

1. **Unreal Engine 5** from the Epic Games Launcher.
2. **Visual Studio 2022** (Community is fine), or JetBrains Rider. In the Visual Studio Installer tick:
   - Workload **Game development with C++**, and on the right make sure **Unreal Engine installer**, **IDE support for Unreal Engine** and a **Windows 10/11 SDK** are ticked
   - Workload **Desktop development with C++**
   - **.NET desktop development** (Unreal's build tool is written in C#)
3. **Git** and **Git LFS**, then run `git lfs install` once.
4. Clone this repo.
5. Right-click `Alleylock.uproject` and choose **Generate Visual Studio project files**.
   - If it asks which engine version, pick yours. If your version is not 5.8, also right-click and choose **Switch Unreal Engine version...**.
6. Open `Alleylock.sln`, set the configuration to **Development Editor** / **Win64**, and press **F5**. The first build takes a while. After that the editor opens.

> Whenever you add or rename a `.h`/`.cpp` file, close the editor, regenerate project files (step 5) and rebuild.
> For small changes inside existing functions you can use Live Coding (Ctrl+Alt+F11 in the editor).

## Week 1: trying the two camera prototypes

The main map is `Content/Maps/garden_lane` (editor startup map and game default map, set in `Config/DefaultEngine.ini`). It started as the YunseondoGarden pack's overview map, so it needs `Content/YunseondoGarden/`. The arena is three flat planes at Z 4033: a Blue base square (`Plane3`, west, -X), a Red base square (`Plane`, east) and the lane strip (`Plane2`) between them, along Y 45905. Mid is X -21211. The whole level (planes, walls, houses, rocks, trees, towers, cores, nav volume) was shrunk to 1/3 around mid at floor height so heroes look 3x bigger against it; the pre-shrink copy is `Content/Maps/garden_lane_backup`. Positions from mid: Player Starts ±6309 (Blue X -27520, Red X -14902), cores about ±5976 (Blue X -27187, Red X -15235), base-gate towers ±3909, inner towers ±1955. Towers and cores in this map have **Attack Range** 800 and **Health Text Height** 300 set on each placed actor (class defaults are 1600 / 900). 800 is the smallest sensible range: it has to stay above the minions' 550 and the Mage's 600, or they can shoot towers from outside tower range. Each Player Start (where heroes spawn and respawn, and the centre of the base for healing and the shop) sits at its core, about 333 cm behind it on the side away from mid, just clear of the core's collision box. If you move a core, move its Player Start with it, and keep the two starts the same distance from mid, since mid is halfway between them. It has the Blue/Red Player Starts, `MinionWaveSpawner` and a `NavMeshBoundsVolume` over all three planes (Outliner folder `Gameplay`), 2 towers + a core per team (folder `Structures`), and World Settings > GameMode Override = `BP_MobaGameMode`. World Settings > **Enable Navigation System** must stay on, or minions stand still. Minions march to a walkable spot just outside an enemy tower when the tower centre is off the nav mesh (a "can't move to ... no path" warning in the Output Log means the nav mesh is missing or broken). After moving, scaling or adding walls, floors or the nav volume, rebuild the nav mesh (**Build > Build Paths**, or type `RebuildNavigation` in the console) and save, because the nav mesh is saved with the map. During play it also updates itself around things that move or disappear, like a destroyed tower (`RuntimeGeneration=Dynamic` in `Config/DefaultEngine.ini`). Press **P** in the viewport to see it as green. The planes use `Content/Maps/Materials/M_GrassGround`: the pack's grass textures tiled by world position, so they tile evenly however big a plane is (parameters **TileSize**, default 900 cm, and **Tint**). Stone walls line the lane and bases; there's nothing past the planes' edges, so anywhere a hero can get past a wall with WASD they fall. `Content/Maps/main_level` (from the pack's `Demo_Goksudang` scene) also has a working lane, centred at X 220600, Y 168000. The original lane is still in `Content/Maps/Alley`, a grey-box ("white block") lane, Blue base at -X and Red base at +X:

| What | X position (cm) | Notes |
|---|---|---|
| Spawn / fountain (Player Start `Blue` / `Red`) | ±9100 | inside the base, 3600 cm wide |
| Final tower (`FinalTower`, on the core spot) | ±8400 | floating guardian model |
| Base gate tower (`Tower4_BaseGate`) | ±7000 | guards the base entrance, monolith |
| Inner tower (`Tower3_Inner`) | ±4400 | in the lane, monolith |
| Middle tower (`Tower2_Middle`) | ±2200 | in the lane, monolith |
| Outer tower (`Tower1_Outer`) | ±1100 | in the lane closest to mid, monolith |
| Mid lane | 0 | lane is 1800 cm wide, walls 400 cm high |

The towers are real gameplay actors now (Outliner folder `Structures`): each team has `ATower`s (`SM_Monolith`, from `Content/Structures/Monolith`) and an `ACore` on the core spot (`SM_FinalTower`, from `Content/Structures/FinalTower`). Blockout materials live in `Content/Maps/Blockout`. The older `Content/Maps/protoype` test map is still there. Press **P** in the viewport to check the nav mesh (floor turns green), then **Play**.

**Tower rules** (`Source/Alleylock/Structures/`): every tower and core has a **Team** (Blue/Red, set on the placed actor in the Details panel), **Max Health** and **Armor**. Only the other team can damage it. Only a team's front structure is **active**: the living one closest to mid (halfway between the two Player Starts). The others ignore all damage until the ones in front fall, so a team loses its towers from mid outward and the core last. Destroying a core ends the match (same as `DestroyCore`). (The old HP text above each structure is off by default; tick **Structure > Debug > Show Health Text** on a placed actor to bring it back.) **Towers shoot:** every second each tower (and core) fires a short laser at the nearest enemy hero or minion within 1600 cm, for 60 damage, and keeps shooting the same target while it stays in range. The laser is **blue on the screen of a player on the tower's team and red for the other team**, decided per screen, so in split-screen each half sees its own colours. The laser leaves from a **glowing orb on top of the tower** (same blue/red per screen) that stays dim while no enemy is in range and lights up while one is. Tweak it on a placed tower under **Structure > Attack** (range, damage, interval, colours, laser thickness; orb size, brightness and **Orb Height Above Model**). The laser material is `Content/Structures/VFX/M_TowerLaser`. **Range ring:** a ring on the floor around every tower and core shows exactly where it starts shooting (centre of a unit inside the ring = in range). It uses the same per-screen blue/red as the laser, is faint normally and bright while an enemy is inside. Turn it off or change its width/opacity under **Structure > Attack > Range Ring**; the material is `Content/Structures/VFX/M_TowerRange`. **Health ring:** just inside the range ring, the **active** structure of each team draws its health as a solid circle that shrinks clockwise as it takes damage (the lost part is not drawn). It's **green on your screen for your own team's structure and red for the enemy's**, decided per screen like the laser. Invulnerable structures show none; when the front tower falls, the next one's ring appears. Tweak thickness, gap, colours and the lost-part opacity under **Structure > Health Ring**; the material is `Content/Structures/VFX/M_TowerHealthRing`. **Tower healing:** every living tower and core of your team, active or not, heals your hero while you stand inside its range ring (minions are never healed): 4% of max health per second. Where two friendly rings overlap only the nearer structure heals, so it doesn't stack. While you're being healed, small green plus signs float up from your hero (`Content/Structures/VFX/NS_TowerHeal`, sprite `T_HealPlus`, source PNG in `Assets/vfx/`); they stop at full health. Tweak it under **Structure > Healing** (on/off, percent per second, tick interval, effect). The tall model has no collision (so clicks behind a tower reach the floor); a short invisible box at its base (**Blocker Height**, default 300) blocks heroes and catches right-click attacks, so right-click near a tower's base to attack it. The box is as wide as the model, except on the final tower, whose top is much wider than its stem: there it covers only the stem (**Structure > Collision > Base Footprint Size / Centre**, in mesh units, set in the `ACore` constructor). That box cuts a hole in the nav mesh, so heroes and minions never path to a tower's centre: they walk to `AStructure::GetApproachPoint`, the nearest walkable spot just outside the box on their side (tweak with **Structure > Collision > Approach Padding / Approach Search Extent**). A right-click to move that lands on a tower, a friendly unit or other unwalkable ground walks to the nearest walkable spot instead of doing nothing (`UTopDownControls` **Click Snap Extent**).

**To test:** Play, lock in a hero, walk to the nearest Red tower and attack it: its health ring shrinks. Walk past it to the next one and attack: nothing happens (it has no ring, so it can't be damaged yet). Kill the front tower and the next one gets a health ring and can be hit. Then attack your own Blue tower: no damage.

**Minions** (`Source/Alleylock/Characters/Minions/`, models in `Content/Minions/`): a `MinionWaveSpawner` actor is placed in the Alley map (Outliner, near the middle). Once the match starts (after hero select) it sends the first wave after 15 seconds, then one every 25 seconds. Each team's wave appears in a row 450 cm in front of that team's **active** tower (the one that can be damaged, so the spawn point moves back as towers fall) and walks toward the enemy's active tower, stopping just inside its attack range. Waves alternate: **3 small**, then **2 small + 1 big** (big in the middle). Small minion: 200 HP, 30 damage, 0.8 shots/s. Big minion: 350 HP, 60 damage, 0.4 shots/s (slow, heavy hitter). Both 550 range, 325 walk speed, so a wave stays together. A minion rises and grows to full size over 0.6 s when it spawns, the reverse of its death shrink (**Minion > Spawn**: **Spawn Grow Time**, **Spawn Rise Depth**). Both models hover and bob slightly; the big one loops `SK_BigMinion_Anim`. **Fighting:** a minion notices enemies within 900 cm (Aggro Range) and goes after them in this order: **enemy minions, then enemy heroes, then the enemy's active tower/core**. It sticks to a minion or hero until it dies or gets away, but leaves a tower the moment an enemy unit comes near. Once in range it stops and fires a homing glowing ball (blue for Blue minions, red for Red) at its attack speed; the big minion's ball is bigger and slower. Inactive (invulnerable) towers are never targeted. Attack tweaks per minion type are under **Minion > Attack** (aggro range, shot speed and size). Tweak timing, the wave line-ups and spacing on the placed spawner (Details > **Minions**); untick **Spawn Waves** to test without minions. Minion stats are in the `ASmallMinion` / `ABigMinion` constructors (`BaseStats`).

**To test minions:** Play, lock in a hero, wait 15 s: three small minions appear in front of each team's front tower and walk toward each other's tower. 25 s later a 2 small + 1 big wave follows. The waves meet in mid and shoot each other (blue and red balls); the survivors push on and shoot the enemy front tower (its health ring shrinks). Stand near an enemy wave with no enemy minions around: they shoot you.

| | Top-down (default) | Third-person |
|---|---|---|
| Move | Right-click / hold right mouse | W A S D |
| Look | fixed camera | Mouse |
| Zoom camera in / out | Mouse wheel | Mouse wheel |
| Basic attack | Right-click an enemy, or Left mouse / A: hits the nearest enemy close by, otherwise swings toward the cursor (ranged heroes fire a straight shot). Gamepad A/RT works the same way. The Fighter also launches a short sword wave each swing (same damage, passes through enemies and your own minions; off for the Assassin and Tank). Melee damage and the wave land when the blade does (`MeleeHitPoint`, 0.4 of the way through the attack animation), not when the swing starts. You can't walk mid-swing | Left mouse (nobody in range: swings toward the crosshair, ranged heroes fire a straight shot) |
| Abilities | hold Q W E to aim at cursor, release to cast | hold Q E R to aim at crosshair, release to cast |
| Ultimate | R | F |
| Learn / upgrade ability | Ctrl + Q/W/E/R | Ctrl + Q/E/R/F |
| Gamepad (Player 2) | L-stick move, R-stick aim, A/RT attack, X/Y/B abilities, RB ultimate, LB + button learn | L-stick move, R-stick look, A/RT attack, X/Y/B abilities, RB ultimate, LB + button learn |

Zoom keeps its level after the hero respawns. To change how close or far it can go, make a Blueprint child of `TopDownControls` / `ThirdPersonControls` and change **Camera > Zoom > Min Zoom Distance**, **Max Zoom Distance** or **Zoom Step** (defaults: top-down 800-2500, third-person 150-800). The camera starts fully zoomed in, at 800 (top-down) / 150 (third-person): change **Camera > Camera Distance** in the same Blueprint child to move it.

**Enemy outline:** enemy minions, towers and the core get a thin red outline on your screen, so you can tell them apart from your own side at a glance (your own units get none). It's decided per screen, so in split-screen each half outlines its own enemies; nothing shows during hero select. The outline also shows through walls. How: `VFX/EnemyOutlineSubsystem` marks every minion and structure model with a custom-depth stencil number per team (Blue 1, Red 2), and a camera modifier runs the post-process material `Content/VFX/Outline/M_EnemyOutline` on each player's view for the other team's number. Needs `r.CustomDepth=3` (already in `Config/DefaultEngine.ini`). Nothing to place. To tune it, add to `Config/DefaultGame.ini`:

```ini
[/Script/Alleylock.EnemyOutlineSubsystem]
OutlineColour=(R=0.14,G=0.02,B=0.0,A=1.0)
OutlineThickness=2.0
OutlineOpacity=1.0
bOutlineHeroes=False
```

`OutlineThickness` is in screen pixels. `bOutlineHeroes=True` also outlines the enemy hero; `bOutlineMinions=False` / `bOutlineStructures=False` turn those off, `bEnabled=False` turns the whole thing off.

**Enemy health arcs:** every enemy minion and the enemy hero have a red-orange half-octagon on the floor around the south side of their feet (the side toward the bottom of your screen). It works like the tower health ring: the arc gets shorter as they lose health, draining from the right end. A darker orange outline always shows the full length, so you can see how much is missing. It is drawn like the health bars in Limbus Company: straight facets, sharp cuts, a thin ink outline and a painted fill with dark burnt patches and hot highlights (each unit gets its own blotches). **Your own team's minions have the same arc in green**; your own hero has none (its health is on the HUD), except while your ultimate's blackout hides the HUD (see below); `bShowOnOwnHeroInBlackout=False` turns that off. It's decided per screen like the outline, so in split-screen the same minion is green in one half and red-orange in the other. It's on as soon as a unit spawns (`VFX/EnemyHealthArcSubsystem`, material `Content/VFX/M_UnitHealthArc`), nothing to place. To tune it, add to `Config/DefaultGame.ini`:

```ini
[/Script/Alleylock.EnemyHealthArcSubsystem]
ArcColour=(R=0.95,G=0.13,B=0.01,A=1.0)
OutlineColour=(R=0.14,G=0.02,B=0.0,A=1.0)
FriendlyArcColour=(R=0.0,G=0.35,B=0.04,A=1.0)
FriendlyOutlineColour=(R=0.0,G=0.05,B=0.01,A=1.0)
OutlineThickness=3.5
HandDrawnAmount=1.0
ArcThickness=19.0
ArcGap=15.0
ArcSpan=0.5
EmptyAlpha=0.0
```

`ArcThickness` and `ArcGap` (space between the unit's collision capsule and the arc) are in cm; `OutlineThickness` is cm too and is part of `ArcThickness`. `HandDrawnAmount` 0 gives a flat colour and ruler-straight lines, higher is blotchier. `ArcSpan` is the share of a full circle at full health (0.5 = half). `EmptyAlpha` above 0 draws the lost part faintly. `bShowOnMinions=False` / `bShowOnHeroes=False` / `bShowOnFriendlyMinions=False` turn those off, `bEnabled=False` turns the whole thing off.

**Ultimate blackout:** when you cast the Fighter's, Mage's or Tank's ultimate, your screen fades to black except for heroes, minions, towers, health arcs and effects, and your HUD is hidden. Then it fades back. Only the caster's screen changes: in split-screen the other half stays normal, and a bot's ultimate darkens nothing. It ends early if you die or the match ends. The Assassin's Death Mark has none for now. How: `UAbility::TryActivate` tells `VFX/UltimateBlackoutSubsystem` about every ultimate; a camera modifier runs `Content/VFX/UltimateBlackout/M_UltimateBlackout` on that player's view, which darkens every pixel without a custom stencil number. Units get one from `EnemyOutlineSubsystem`. See-through materials (Niagara effects, slashes, arcs) are added after it, so they stay bright without doing anything; a **solid** effect mesh has to mark itself like `ARockEruption::Erupt` does. Tune it in `Config/DefaultGame.ini` under `[/Script/Alleylock.UltimateBlackoutSubsystem]`, then restart the editor: `FadeInTime`, `FadeOutTime`, `Darkness` (1 = fully black), and per hero the seconds from the cast until it starts to fade back: `FighterDuration`, `MageDuration`, `TankDuration`, `AssassinDuration` (0 = no blackout, so give the Assassin a number to turn hers on). If you change an ultimate's **Duration** or **Delay**, change its number here too.

**To test the ultimate blackout:** Play, lock in the Fighter, type `SetHeroLevel 6`, put a point in R and cast it near minions. The screen fades to black, the slashes, minions and their arcs stay, the HUD is gone, and it all fades back after the last slash.

**To test enemy health arcs:** Play, lock in a hero, wait for the first wave. Enemy (Red) minions have a red-orange half-octagon under them, curving toward the bottom of the screen; your Blue minions have a green one. Shoot one: the fill shrinks from its right end while the dark outline stays whole.

**Camera fade:** a wall or prop only fades while it actually hides part of your hero from the camera, and it fades in step with how much of the hero it hides: walk behind it and it fades as you go, walk out and it comes back. Standing next to something doesn't fade it, and floors never fade (`Camera/CameraFadeSubsystem`). It runs by itself in every game world and for both split-screen players, with nothing to place or set up. To tune it, add to `Config/DefaultGame.ini`:

```ini
[/Script/Alleylock.CameraFadeSubsystem]
FadedOpacity=0.3
FadeTime=0.4
FullFadeCoverage=0.5
```

`FadedOpacity`: how see-through at full fade (0 = invisible). `FadeTime`: seconds to go from solid to fully faded; it smooths the follow. `FullFadeCoverage`: how much of the hero must be hidden for the full fade (0.5 = half).

Only static meshes with collision fade (a mesh set to No Collision can't be detected). Towers and cores fade too, even though their models don't block anything. While faded a mesh is unlit, shows its main texture and drops its shadow. Both players see the fade, since the two halves of the screen share the same meshes.

### Lobby (start screen)

Pressing **Play** opens a League-style **lobby** (`AMobaMenuHUD`): a navy and gold top bar with the ALLEYLOCK logo, a big **PLAY** button, the tabs **HOME / HEROES / HOW TO PLAY**, a **CONTROLS** toggle and **QUIT**. Your real hero model stands on the right, filmed by a showcase camera (`AHeroShowcaseCamera`) that slowly swings around it.

| Page | What's on it |
|---|---|
| Home | title, **PLAY NOW**, a hero spotlight that cycles through the four heroes every 9 s, **VIEW HEROES**, and who is playing |
| Play | two mode cards: **VS BOT** and **TWO PLAYERS (split-screen, Player 2 on the first gamepad)**, then **CONFIRM** or **CANCEL** |
| Heroes | the four heroes with role, title, lore, stat bars, passive and every ability (key, cooldown, mana, description). The 3D model swaps to the chosen hero |
| How to Play | the goal and every control |

Use the mouse (hover + left click), or the keyboard: **Up/Down** or **1-5** to choose, **Enter/Space** to press, **Backspace** to go back. Only Player 1 uses the lobby.

The text on the lobby's **Heroes** page comes from the heroes themselves: **Hero Title**, **Hero Lore** and **Theme Colour** on each hero (Class Defaults > Hero > Select Screen) and **Description** on each ability. Edit them there instead of in the HUD.

**The stage behind the hero.** In the lobby the level behind your hero is hidden by a small stage that the showcase camera carries: a dark backdrop wall, a dark floor, a ring round the hero's feet and a light behind the hero, both in the hero's **Theme Colour**, plus a soft light from the front. It uses Unreal's basic shapes, so no art is needed. Its colours, distances and light strengths are on `AHeroShowcaseCamera` (Showcase > Stage); **Stage Material** can be swapped for a nicer material later if it has a colour parameter called `Color`.

**Text** uses Unreal's Roboto font with real Bold / Italic typefaces. To restyle every label at once, import a font, set its Font Cache Type to Runtime, and set it as **Text Font** on `MobaMenuHUD`.

**Split-screen:** each half of the screen is tall and narrow, so every lobby page switches to a stacked layout there: shorter top bar, hero tiles in a row on top, the hero on the left and details on the right. Each player's camera hides the other player's hero.

**Check once in the editor:** `BP_MobaGameMode` > **HUD Class** must be `MobaMenuHUD` (or None, which uses the C++ default). If it still says `MobaPrototypeHUD` you get the plain screens. Its **Hero Classes** list should point at the hero Blueprints so the ability icons show up on the Heroes page.

**After the match**, a gold-winged VICTORY / DEFEAT banner shows the match time, your K/D, level and gold, with **PLAY AGAIN** (click, Enter, gamepad A: same mode and controls, straight to hero select) and **MAIN MENU** (click, Backspace, gamepad B). These work after 2 seconds, so a button you were still mashing in the fight doesn't skip the result. Without input, a new match in the same mode starts after **Restart Delay** (15 s). The console command `MainMenu` also goes back to the menu.

To skip the menu while testing, untick **Show Main Menu** in `BP_MobaGameMode` (Class Defaults > Match > Main Menu). Then **Spawn Second Local Player** decides between the bot and split-screen, as before.

### Hero select

Every match starts with a **hero select screen**: four leaning cards with cut corners, each showing the hero's portrait (head sticking out of a coloured circle), its name in bold, and its four abilities with icon and name. Every hero has its own colour (Tank teal, Fighter blue, Mage violet, Assassin red). The chosen card grows with a springy bounce, a light sweep and a ring burst around the portrait, glows in the hero's colour and tints the background; the others shrink and dim. Locking in flashes the card and stamps **LOCKED IN** on it. Text uses the **Oxanium Bold** font (`Content/UI/Fonts/F_HeroSelect`, free OFL font, source and licence in `Assets/UI/fonts/`); portraits are `Content/UI/HeroIcons/T_Hero_*` (from `Assets/icons/`). All four heroes have ability icons (Tank's in `Content/Heros/Tank/Icons`, from `Assets/tank/skill icons/`); an ability with no icon shows a diamond with its first letter; long ability names shrink to fit beside the icon. Under the cards Player 1 has the **VS BOT / SPLIT SCREEN** switch (`DrawSplitScreenSwitch`). Tweak colours, sizes (ability icon size: **Hero Ability Icon Width**), lean, corner cut and animation length under **HUD > Hero Select** (`AMobaPrototypeHUD::DrawHeroSelect` / `DrawHeroCard`). **Mouse:** move the cursor over a card to choose it (it pops out) and **left-click** to lock it in (`AMobaPrototypeHUD::HandleHeroSelectMouse`; a cursor that isn't moving doesn't override the keys). Or press **1-4** or **Up/Down** to choose and **Enter** or **Space** to lock in (gamepad: **D-pad up/down** and **A**). Nobody can move, the clock stays at 00:00 and no gold comes in until every player has locked in. The bot then picks a random hero and the match starts. To skip the screen while testing, untick **Hero Select** in a Blueprint child of `MobaGameMode`.

### Bot opponent

Without split-screen (the default, see **Split-screen or bot** below), a **bot** plays Player 2: a Red hero that spawns on the Red Player Start and picks a random hero when the match starts (untick **Bot Picks Random Hero** to keep the game mode's **Player 2 Hero**). Its label shows what it's doing: `[bot: Pushing]` (walking toward your base), `Fighting` (attacking and casting abilities), `Retreating` (below 20% health it walks home to heal and shop) or `Dead` (shopping while it waits to respawn). It earns gold and XP and buys items like a player.

- Change the bot's hero mid-game with `PickHeroP2 Tank` (or Fighter, Mage, Assassin).
- To turn the bot off, untick **Spawn Bot Opponent** in `Content/Game/BP_MobaGameMode` (Class Defaults > Match > Bot). Choosing **Two Players** in the lobby, or **SPLIT SCREEN** (Tab) on hero select, means no bot either.
- To make it easier or harder, make a Blueprint child of `HeroBotController` and change **Min Time Between Casts**, **Aggro Range** or **Retreat Health Ratio**, then set it as **Bot Controller Class** in the game mode Blueprint.

**Bases heal:** standing near your own Player Start (12 m) heals 10% of max health and mana per second, but only once you haven't taken damage for 8 seconds (no healing mid-fight). If you chase the bot into its base it fights back.

### Fighter ultimate (Decimate)

Press **R** (third-person: **F**; gamepad **RB**) as the Fighter. The Fighter **vanishes** where it stands: hidden, no collision, can't be targeted (towers, minions, abilities and homing shots all skip hidden units), can't move, attack or cast (it puts a stun on itself for the duration). Over **2 s**, **20 slashes** go off; each one hits **every enemy inside 450 cm of the cast point** and shows a thin glowing streak (white core, blue edge, slightly curved) at a random spot and angle in the circle. A faint pulsing ring on the floor shows the area. After 2 s the Fighter **reappears at the same spot** with two big crossing slashes that deal a finishing hit to everyone still inside, and can act again.

Damage (rank 1, before armor): each slash = **Base Damage 6 + 0.06 x attack damage** (about 11 at level 6), the finish = **60 + 0.6 x attack damage** (about 110), so about 330 in total if the enemy stays in the circle; walking out of the ring dodges the rest. Ranks scale both like every ability (+20% per rank). Cooldown 45 s, 100 mana.

Code: `Abilities/BladeFlurryAbility` (the ability), `VFX/FadingMeshEffect` (base class), `VFX/FlurrySlashEffect` and `VFX/FlurryRingEffect` (the streak and the ring; materials `Content/VFX/Flurry/M_FlurrySlash` and `M_FlurryRing`, plain planes with an additive glow, no Niagara). Tweak it in `BP_Fighter` > Class Defaults > **Hero > Abilities > Decimate**: **Ability|Flurry** (Slash Count, Duration, Radius, Final Hit on/off, Final Hit Base Damage / Attack Damage Ratio), **Ability|Damage** (Base Damage / Attack Damage Ratio = per slash), **Ability|Flurry|Look** (slash spread, length, width, height, tilt, how long each streak lasts, finishing slash size, ring on/off) and **Effect Colour**. The streak's own animation (flash, thinning, slide) is under **Effect|Slash** on `FlurrySlashEffect`, the ring's opacity/pulse under **Effect|Ring** on `FlurryRingEffect`. The R slot in **Ability Montages** is empty on purpose (the hero is invisible).

To test: `SetHeroLevel 6`, then Ctrl+R to learn it, stand next to the bot or enemy minions and press R. `slomo 0.2` in the console makes the 20 slashes easy to see.

### Testing abilities against a dummy

You need an enemy to hit. Either:
- **Dummy:** in the Content Browser open **C++ Classes > Alleylock > Characters > Heroes**, drag **Mage** (or any hero) into the level, and in Details set **Team** to `Red`. It stands still and can be attacked, stunned and killed, and it respawns.
- **Second player:** split-screen (below). Player 2 is on the Red team.

Right-click the enemy to walk up and basic-attack it. Abilities are hold-to-aim: **hold** Q/W/E (or R for the ultimate) to see where it will go, and **release** to cast toward the cursor. While held, the floor shows how far it reaches and what it will hit, in the hero's colours (see **Aim preview** below). After a cast the hero stands still for a moment: **Cast Lock Duration**, 0.35 s by default, set per ability under **Hero > Abilities**. Dashes lock for the whole dash; they stop at walls and enemies but pass through your own minions. A move or attack order isn't cancelled, only paused: the hero carries on once the lock ends. Set it to 0 to cast on the move (it also cuts short the stand-still of a basic attack swing). The Mage's Blink is 0: she keeps her speed and her move order through the teleport, unless she blinks onto or past the spot she was walking to. The HUD shows no text in the top-left and no health labels over units (cleaned up for the final UI); the engine's on-screen debug messages are hidden too, tick **HUD > Debug > Show Debug Messages** on the HUD class to bring them back. **Player bars:** bottom-left of your screen are three blade-shaped bars with a gold border (slanted outer end, pointed end facing the middle of the screen, filling toward the point): **mana** (blue, thin) on top, **health** (big) in the middle and **XP** to the next level (gold, thin) underneath, each with its current value in bold Roboto to its right. Health shifts from bright green through yellow to red as it drops, a pale trail shows health just lost before draining away, a white segment after the fill shows your shield, thin ticks mark every 100 HP (taller every 1000), and the border pulses red below 25%. Tweak sizes, margin, shape, colours, fonts and tick spacing under **HUD > Player Bars** (`AMobaPrototypeHUD::DrawPlayerBars`). The ability bar at the bottom shows Q/W/E/R as 112 px icons with no box behind them (size and gap under **HUD > Ability Bar**), each with its key letter in bold in the corner: the icon is grey until the ability is learned and blue-ish when you lack the mana. While on cooldown a dark shade drains downward with the seconds left on top. A cyan **+** means a skill point can go into it, and the diamonds underneath show its rank (one bright diamond per rank, faint ones for ranks still to learn).

**Aim preview** (`VFX/AimPreviewSubsystem`, material `Content/VFX/AimPreview/M_AimPreview`): drawn flat on the floor under the units, so minions stand on top of it and are never painted over. In split-screen only the player who is aiming sees it. The outer edge of each shape is exactly the area that gets hit (an enemy counts when its centre is inside; a projectile also hits when it touches the body); decoration is only ever inside it. The thin range circle is bright only on the side you aim at. **Red with stripes = can't cast** (cooldown, mana or stunned). Ultimates get a second inner ring.

**Warning before a delayed hit:** Mage W and R and Tank Q and R hit a moment after the cast (**Delay**). Until then the same shape stays on the floor in the caster's colours, and *everybody* sees it, so it can be dodged. The Tank's Iron Skin shows its hexagon at his feet for half a second in the same way (`UAimPreviewSubsystem::ShowWarning`).

| Hero | Look | Q | W | E | R |
|---|---|---|---|---|---|
| Fighter | blue, red edges, sweeping blade arcs | arrow path + landing circle | circle round self | turning ring at the feet | big circle round self |
| Assassin | green fangs, purple smoke | arrow path + landing circle | range + ring locked on the enemy it will hit | size of the smoke cloud | range + ring locked on the enemy it will hit |
| Mage | gold with pink lightning | lane as wide as the bolt | range + circle at the cursor | sparks to a landing spot (no damage) | range + big circle at the cursor |
| Tank | teal stone blocks, sandy cracks | wide lane (the rock line) | hexagon shield at the feet | lane of chain links | big circle round self |

If a target ability (Venom, Death Mark) shows only the range circle, no enemy is close enough and the cast won't go off. The smoke cloud drops where the Assassin stands when the animation ends. Change colours, pattern, line width, fill and brightness in `Config/DefaultGame.ini` under `[/Script/Alleylock.AimPreviewSubsystem]`, then restart the editor. A new ability type only has to override `UAbility::GetAimPreview`.

Ability icons: import the PNG into `Content/Heros/<Class>/Icons/` (Fighter's came from `Assets/fighter/ability/`, Mage's from `Assets/UI/mage icons/`), set **Compression Settings** = `UserInterface2D` and **Texture Group** = `UI`, then open the hero Blueprint (e.g. `BP_Fighter`) > **Class Defaults** > **Hero > Abilities**, expand each entry and set its **Icon**. An ability without an icon shows its name in a plain box.

Ability effects (Niagara): every ability has three settings under **Hero > Abilities > (ability) > Ability|Effects**:
- **Cast Effect**: plays at the hero's feet when the ability goes off and follows the hero (a dash trail or an aura).
- **Impact Effect**: plays where the ability lands (dash arrival, area centre, status target).
- **Effect Colour**: handed to both effects.

The game passes each effect two user parameters: `User.Colour` (the Effect Colour) and `User.Radius` (the ability's hit radius). That way one effect asset can be reused at different sizes and colours. The Fighter's effects are in `Content/Heros/Fighter/VFX/`:

| Ability | Cast Effect | Impact Effect | Effect Colour |
|---|---|---|---|
| Q Lunge | `NS_Fighter_DashTrail` (glowing ribbon with a hot core, shedding spark streaks) | `NS_Fighter_SlashBurst` (flash, spark streaks and a ring sized to the hit area) | deep blue |
| W Cleave | | `NS_Fighter_Cleave` (three blade arcs that swing a full circle at the hit radius, plus a flash and sparks). Played by a "Hero Effect" notify halfway through `AM_Fighter_W`, not by the ability (Cleave has **Effects In Montage** ticked) | deep blue |
| E Battle Cry | `NS_Fighter_BattleCry` (flash, ember streaks and a shockwave ring) | | deep blue |
| R Decimate (ult) | none (it draws its own slash streaks, see **Fighter ultimate** below; `NS_Fighter_UltTrail` / `NS_Fighter_UltImpact` are no longer used) | none | deep blue (also the slash colour) |

All the Fighter effects are blue with a red outline, like the Assassin's green with purple. They use `M_VFX_FighterSprite` and `M_VFX_FighterRibbon` (same folder): unlit and translucent, a bright blue core fading to a red edge. To change the outline colour, open one of them and change the **OutlineColour** parameter. The white-hot centre ribbons (the **Core** and **Inner** emitters) keep the plain glow materials `M_VFX_GlowSprite` / `M_VFX_GlowRibbon`, which the sword wave and some Assassin effects also use. To make an effect brighter or paler, raise the number in the **Color** line of an emitter's **Initialize Particle**. To make it deeper, lower that number.

**Assassin effects** (all in `/Game/Heros/Assassin/VFX/`, poison green with a purple outline):

| Ability | Effect | Where it's set |
|---|---|---|
| Q Shadow Strike | `NS_Assassin_DashTrail` + `NS_Assassin_DashImpact` (green copies of the Fighter's dash) | `BP_Assassin` > Shadow Strike > Cast/Impact Effect |
| W Venom | `NS_Assassin_VenomStrike`, an upward slash at 0.45 s into the backflip | "Hero Effect" notify in `AM_Assassin_W` |
| E Smoke Veil | `NS_Assassin_SmokeFriendly` / `NS_Assassin_SmokeEnemy`, left behind as the animation ends: 350 cm radius, lasts 6 s, and heals her team's heroes standing in it by 4% of max health a second (24% if they stay the whole time) | "Team Effect" notify in `AM_Assassin_E`: **Lifetime**, **Override Radius** / **Radius**, **Heal Per Second** |
| R Death Mark | `NS_Assassin_DeathSlash`, a sideways slash at 25% of the animation, then `NS_Assassin_DeathMarkSkull` floating above the target's head (20% of its height) for as long as the poison lasts | "Hero Effect" notify in `AM_Assassin_R`; the skull is `BP_Assassin` > Death Mark > **Target Mark Effect** / **Target Mark Delay** / **Target Mark Size Ratio** / **Target Mark Head Gap** |

**Mage effects** (all in `/Game/Heros/Mage/VFX/`, gold with pink accents; Effect Colour gold `(1.0, 0.62, 0.12)`):

| Ability | Effect | Where it's set |
|---|---|---|
| Basic attack | `BP_Mage_Orb`: a projectile carrying `NS_Mage_Orb` (glowing gold ball, pink and gold lightning arcs crackling around it, a short trail) | `BP_Mage` > Class Defaults > **Basic Attack Projectile Class** |
| Q Arc Bolt | `BP_Mage_ArcBolt`: a projectile carrying `NS_Mage_ArcBolt` (long gold beam with a pink edge and a white-hot core, a bright head wrapped in pink arcs) | `BP_Mage` > Arc Bolt > **Projectile Class** |
| W Static Field | `NS_Mage_StaticField`: a see-through gold half-sphere that pops up to the hit radius and fades over 1.3 s, three pink arcs hopping along its edge, plus flash, sparks and ring | `BP_Mage` > Static Field > **Impact Effect** |
| E Blink | `NS_Mage_BlinkTrail`: a faint, solid gold streak from where she was to where she landed, with a few sparkles, fading over 0.7 s. Plus three glowing gold copies of her along the path (`AAfterimageEffect`, material `/Game/VFX/Blink/M_Afterimage`; **Afterimage Count** / **Afterimage Duration** on Blink) | `BP_Mage` > Blink > **Teleport Trail Effect** (new on `UDashAbility`, teleports only; the effect gets `User.Radius` = blink distance and draws along +X) |
| R Thunderstorm | `NS_Mage_Thunderbolt`: a giant gold lightning bolt from 24 m up that strikes three times, two pink branches forking into the area, plus the Fighter-style flashes, pillar, shockwave rings and embers recoloured gold | `BP_Mage` > Thunderstorm > **Impact Effect** |

The pink outline is the **OutlineColour** parameter of `M_VFX_MageSprite`, `M_VFX_MageRibbon` and `M_VFX_MageDome` (the dome's fresnel material). The lightning is Niagara's Dynamic Beam emitter with a **Jitter Position** module, so it crackles every frame; raise **Jitter Amount** for a wilder bolt.

- **Effects timed to an animation:** open the montage, right-click a Notifies track > **Add Notify** > **Hero Effect** (one Niagara system, plus offset, rotation and colour) or **Team Effect** (one system for your team, one for the enemy). Drag the notify to move its timing.
- **Team visibility:** "Team Effect" and the death-mark skull use `ATeamVisibleEffect` (`VFX/`). It spawns both versions and hides the wrong one on each player's screen, so in split-screen each player sees their own version. Your team sees the smoke faint and see-through; the enemy sees it dark. Only the caster's team sees the skull.
- **No debug shapes:** abilities whose effects come from the montage have **Effects In Montage** ticked (status and area abilities). A "Hero Effect" notify can also pass **Radius** (tick **Override Radius**) for effects sized to the ability, like the Fighter's Cleave.

An ability with no effect set still draws the old debug circles and lines. The first cast after opening the project can show nothing while "Preparing Shaders" is on screen; after that the effects appear. Dead heroes respawn at their team's Player Start after `4 + 1.5 x level` seconds.

**Swords:** the Fighter holds the cyberblade (`BP_Fighter` > `CyberBlade` component, mesh `Content/Heros/Fighter/CyberBlade/SM_CyberBlade`, on the `weapon_r` socket). The Assassin holds the Fighter's old katana (`BP_Assassin` > `Katana`, a **Held Weapon** component, `Source/Alleylock/Animation/HeldWeaponComponent`). To give any hero a weapon: open its Blueprint, **Add** > **Held Weapon**, set its **Static Mesh** and **Hand Socket** (a bone such as `hand_r`), then move/turn it in the viewport so the grip sits in the hand. It attaches itself to that bone, so it follows every animation.

To play a different hero, make a Blueprint child of `MobaGameMode` and change **Player 1 Hero** / **Player 2 Hero**.

| Hero | HP (level 1, +per level) | Passive | Q | W | E | R (ultimate) |
|---|---|---|---|---|---|---|
| Tank | 700 (+150) | takes 10% less damage | Seismic Slam: line of rocks toward the cursor + slow, starts on landing (0.75 s) | Iron Skin: shield | Grapple Bolt: skillshot + 1s stun | Earthshatter: big slam around self with a ring of rocks, 1.25s stun, hits on landing (1 s) |
| Fighter | 600 (+140) | basic attacks heal 12% | Lunge: dash + hit on landing | Cleave: area around self | Battle Cry: +30 attack damage | Decimate: vanish, 20 slashes around you in 2 s, reappear with a finishing slash |
| Mage (ranged) | 420 (+95) | +15 mana per ability hit | Arc Bolt: skillshot | Static Field: delayed area + slow | Blink: teleport | Thunderstorm: huge delayed strike at the cursor + slow |
| Assassin | 450 (+105) | +25% damage to targets under 40% HP | Shadow Strike: dash + hit | Venom: poison nearest enemy | Smoke Veil: +40% move speed, smoke cloud that heals her inside it | Death Mark: big hit + heavy poison on one enemy |

**Learning abilities:** every ability starts **locked**. You get **1 skill point per level** (18 in total). Hold **Ctrl** and press an ability key (gamepad: hold **LB** and press X/Y/B) to learn it or raise its rank. Q, W and E have **5 ranks** (rank N needs level 1, 3, 5, 7, 9). The **ultimate (R)** unlocks at **level 6** and has **3 ranks** (levels 6, 11, 16). That's 5 + 5 + 5 + 3 = 18 points, exactly one per level. Every rank above 1 adds 20% damage, makes its effect 15% stronger (shield, slow, buffs, poison; stuns last 0.1 s longer) and cuts the cooldown by 8%. The HUD shows each ability's rank, `[+]` where a point can go, and your unspent points. The bot spends its points by itself. Tip: at the start you have 1 point, so learn your first ability before fighting (`SetHeroLevel 18` gives enough points to try everything, ultimate included).

**Level advantage:** when heroes fight each other, the higher-level one deals **25% more damage per level ahead** (up to 4 levels, so +100%), and the lower-level one's damage is divided by the same amount. It applies to basic attacks, abilities and poison, but not to minions or structures. Together with the normal stat growth, a level 4 hero beats a level 3 of the same class with basic attacks alone and about half its health left. Tweak it per hero under **Hero > Stats > Level Advantage Per Level** / **Max Level Advantage**. To test: `SetHeroLevel 4` against a level 3 enemy.

**Gold and XP:** you start with 500 gold and earn 3 per second. Killing a unit gives its gold to whoever landed the last hit, and its XP to every hero on that team within 16 m. A hero kill is worth 300 gold and 100 + 30 x level XP. All XP from kills is then multiplied by **XP Gain Multiplier** (3 by default, on the game mode under **Match > Rewards**). Levels go up to 18; level 2 needs 200 XP, and each level after costs 100 more. The **bottom-right panel** shows your level (the ring around it is progress to the next level), gold and unspent skill points. On a level up the badge bounces with a ring and a "LEVEL UP!" caption, and the skill point icon glows until you spend the point. Tweak it under **HUD > Progress Panel**; the icons are in `Content/UI/HudIcons` (source PNGs in `Assets/UI/hud icons`). To see the animation quickly, type `GiveXP 200` in the console.

**Shop:** press **B** (Player 2: the gamepad's **View/Back** button) to open the shop on the right of your screen. You can buy or sell while standing near your team's Player Start (within 12 m) or while dead. You can hold up to 6 items, and the same item can be bought more than once. Selling refunds half the price. Item stats are added to your hero straight away and are kept when you die.

| Key | Item | Cost | Gives |
|---|---|---|---|
| 1 | Iron Blade | 350 | +15 attack damage |
| 2 | Spark Tome | 400 | +30 ability power |
| 3 | Vital Gem | 400 | +180 max health |
| 4 | Plated Vest | 450 | +20 armor |
| 5 | Quick Glove | 450 | +0.2 attacks per second |
| 6 | Swift Boots | 300 | +60 move speed |

With the shop open: **1-6** buys that item, **Up/Down** chooses one, **Enter** buys it, **Backspace** sells one. On a gamepad: **D-pad up/down** chooses, **right** buys, **left** sells. The orange line on the HUD lists what you own. To change the items or prices, make a Blueprint child of `MobaGameMode` and edit **Shop Items** in its Details panel (Class Defaults).

**Winning:** destroy the enemy team's core. When a core dies the match ends: everyone freezes, gold and respawns stop, and each player's screen shows **VICTORY** or **DEFEAT**. After 15 seconds the level reloads for a new match (change **Restart Delay** in a Blueprint child of `MobaGameMode`; 0 = never). **Top bar:** a big bold countdown from 10:00 (HUD **Match Duration**; it turns red in the last minute and stops at 0:00 without ending the match), "Next wave: N" seconds under it (read from the level's `MinionWaveSpawner`), and a diamond per structure on each side: your team on the left in blue, the enemy on the right in red, small diamonds for towers (front tower nearest the clock) and a big outlined diamond for the core, faded once destroyed. Tweak under **HUD > Top Bar**. The cores are in now (see Tower rules above); `DestroyCore Red` still works as a shortcut.

**Console commands** (press `` ` `` in game):

- `SwitchControls`: swap between top-down and third-person live, to compare them
- `DamageSelf 200`: test health and armor (at 0 HP the hero dies and disappears)
- `SetHeroLevel 10`: jump to a level (hero, XP and the HUD's level badge), e.g. to test stat growth
- `GiveGold 1000`, `GiveXP 500`: test the economy
- `PickHero Tank` (or `Fighter`, `Mage`, `Assassin`): swap your hero on the spot, keeping level, gold and items. `PickHeroP2 Mage` swaps Player 2's hero. Handy for showing every hero in the demo. `BP_MobaGameMode` > **Hero Classes** points every hero (Tank, Fighter, Mage, Assassin) at its animated `BP_` hero.
- `DestroyCore Red` (or `Blue`): end the match as if that team's core died
- `RestartMatch`: reload the level for a new match
- `SkipHeroSelect`: lock in the highlighted hero and start the match (same as Enter on the hero select screen). Typed into the editor's **Cmd** box while playing, it lets Claude/MCP start a match without a keyboard in the game window
- `ToggleSplitScreen`: on the hero select screen, switch between the bot and split-screen (same as **Tab**)

**Split-screen or bot:** on the hero select screen, Player 1 picks **VS BOT** or **SPLIT SCREEN** with the switch under the cards (click it, or press **Tab**). It starts on the bot, and `RestartMatch` keeps the last choice.
- Split-screen needs a gamepad for Player 2 (keyboard + mouse is always Player 1). Both players must lock in before the match starts; if Player 1 is stuck waiting, switching back to **VS BOT** starts the match.
- To start in split-screen every time, tick **Spawn Second Local Player** in `Content/Game/BP_MobaGameMode` > **Class Defaults** > **Match**. In code: `AMobaGameMode::SetSplitScreen`.
- Player 2 starts at the Red base, and their ability icons show the gamepad buttons (X, Y, B, RB). On a narrow half screen the health bars and the gold panel move above the ability bar.

Unreal only reads Xbox-style controllers. For a **PS4/PS5 controller**, run **DS4Windows** (Ryochan7 version, installs the ViGEmBus driver) or launch the editor through Steam with PlayStation Controller Support on. PS5 buttons: ✕ = A (attack / lock in), ■ ▲ ● = X Y B (abilities), R1 = ultimate, R2 = attack, hold L1 + ability button = learn, Create = shop, D-pad = shop / hero select.

To change the default scheme, make a Blueprint child of `MobaPlayerController` and change **Default Control Scheme**, or change it in the constructor in `MobaPlayerController.cpp`.

## Source layout

```
Source/Alleylock/
  Core/          MobaTypes.h (enums, FStatusEffect), StatBlock.h (FStatBlock), MobaQuery.h (targeting templates)
  Combat/        Damageable (IDamageable, shared), HealthComponent, StatusComponent, Projectile
  Abilities/     Ability (abstract), ProjectileAbility, DashAbility, AreaAbility, StatusAbility, BladeFlurryAbility (Fighter R)
  Characters/    MobaCharacter (abstract), Hero (abstract)
    Heroes/      Tank, Fighter, Mage, Assassin
    Minions/     (Rayyan) AMinion (abstract), ASmallMinion, ABigMinion, AMinionAIController, AMinionWaveSpawner, AMinionProjectile
  Structures/    (Rayyan) AStructure, ATower, ACore
  Controls/      ControlScheme (abstract), TopDownControls, ThirdPersonControls
  Player/        MobaPlayerController (also shop keys), MobaPlayerState (gold, XP, level, K/D, inventory), HeroBotController (bot opponent)
  Shop/          ShopItem (FShopItem, EShopResult), InventoryComponent (up to 6 owned items)
  Game/          MobaGameMode (rules), MobaGameState (match phase, winner, clock)
  UI/            MobaPrototypeHUD (temporary, replaced by Rayyan's widgets)
  Animation/     (Rayyan) HeroAnimInstance, AnimNotify_HeroEffect, AnimNotify_TeamEffect (effects timed to montages)
  VFX/           (Rayyan) TeamVisibleEffect (an effect that looks different to each team), FadingMeshEffect (abstract) -> FlurrySlashEffect / FlurryRingEffect (Fighter R), RockEruption (Tank Q and R), AimPreviewSubsystem (hold-to-aim preview on the floor), UltimateBlackoutSubsystem + UltimateBlackoutCameraModifier (the caster's screen goes black around their ultimate), HitFlashSubsystem (heroes and minions glow red when they take damage; colour, length and strength under `[/Script/Alleylock.HitFlashSubsystem]` in `Config/DefaultGame.ini`, material `Content/VFX/HitFlash/M_HitFlash`)
```

**Credits:** the Death Mark skull (`Assets/assasin/vfx/T_DeathMark_Skull.png`) is "Skull and crossbones" by Lorc, from [game-icons.net](https://game-icons.net), under [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/).

Include paths start at `Source/Alleylock/`, e.g. `#include "Characters/Hero.h"`.

**For Rayyan:** minions should inherit `AMobaCharacter` (you get team, health, armor, status effects, `DealDamage` and `IDamageable` for free; override `HandleDeath` to `Destroy()`). When a minion dies, the game mode hands out its `GoldBounty` / `XPBounty` (set them in the minion constructor). Structures inherit `AStructure` (`AActor` + `IDamageable` + a `UHealthComponent`); override `HandleDestroyed` for what happens on death, like `ACore` does. For targeting use `MobaQuery::FindNearestEnemy<T>()` / `FindEnemiesInRadius<T>()`. Ranged minions and towers can fire `AProjectile` (spawn it, then call `Launch()`).

**Cores and the win condition:** when an `ACore` dies, call this once (e.g. in its death handler) and the game mode does the rest:

```cpp
if (AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>())
{
	GameMode->OnCoreDestroyed(GetTeam(), Killer); // GetTeam() = the core's own team; the other team wins
}
```

Minions and towers should stop attacking once the match is over: check `GetWorld()->GetGameState<AMobaGameState>()->IsMatchOver()` (include `Game/MobaGameState.h`), or bind to its `OnMatchEnded` event.

## Git rules

- Large binary files (`.uasset`, `.umap`, `.fbx`, textures, audio) go through **Git LFS** automatically (see `.gitattributes`).
- Binary files can't be merged. Lock before you edit:
  `git lfs lock Content/Maps/garden_lane.umap` ... `git lfs unlock Content/Maps/garden_lane.umap`.
  Only Rayyan edits the main map.
- GitHub's free LFS quota is small (about 1 GB). **Don't commit whole Fab or animation packs.** Commit only the models and animations we actually use.
- Pull before you start, commit small and often.

Models and animations: see [docs/ANIMATION_GUIDE.md](docs/ANIMATION_GUIDE.md).

See [docs/OOP_MAP.md](docs/OOP_MAP.md) for where each OOP concept is in the code, and [docs/CLASS_DIAGRAM.md](docs/CLASS_DIAGRAM.md) for UML class diagrams (for the report).
