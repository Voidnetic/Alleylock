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

## Exporting the game

Close the editor (cooking needs the memory), then run in PowerShell:

```powershell
& "C:\Users\rayya\Epic Games\UE_5.8\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=C:\Users\rayya\Desktop\Alley_lock\Alleylock.uproject" -platform=Win64 -clientconfig=Development -build -cook -stage -pak -package -archive "-archivedirectory=C:\Users\rayya\Desktop\Alley_lock\Build\Package" -prereqs -unattended -nop4
```

The game ends up in `Build/Package/Windows` (not in Git). Copy that **whole folder** to another PC and start `Alleylock.exe`. `-clientconfig=Shipping` makes the final version without logs.

The icon is `Build/Windows/Application.ico`, drawn by `Tools/Icon/make_icon.ps1` (run it again after changing colours or shapes, then export).

What goes in is set in `Config/DefaultGame.ini` under `[/Script/UnrealEd.ProjectPackagingSettings]`: only the `garden_lane` map and what it uses, plus all of `Content/Audio`, `Content/VFX` and `Content/UI`. **An asset outside those folders that C++ loads by path (`TSoftObjectPtr`, `LoadObject`) must have its folder added there**, or it works in the editor and is missing from the exported game. A second map goes under `MapsToCook`.

## Week 1: trying the two camera prototypes

The main map is `Content/Maps/garden_lane` (editor startup map and game default map, set in `Config/DefaultEngine.ini`). It started as the YunseondoGarden pack's overview map, so it needs `Content/YunseondoGarden/`. The arena is three flat planes at Z 4033: a Blue base square (`Plane3`, west, -X), a Red base square (`Plane`, east) and the lane strip (`Plane2`) between them, along Y 45905. Mid is X -21211. The whole level (planes, walls, houses, rocks, trees, towers, cores, nav volume) was shrunk to 1/3 around mid at floor height so heroes look 3x bigger against it; the pre-shrink copy is `Content/Maps/garden_lane_backup`. Positions from mid: Player Starts ±6309 (Blue X -27520, Red X -14902), cores about ±5976 (Blue X -27187, Red X -15235), base-gate towers ±3909, inner towers ±1955. The lane was widened on 2026-12-22: walls stand about 3100-3300 cm to each side of the centre line, while the base entrances are still about 2400-2900 cm wide. To fit it, the wave spawner's **Spawn Spacing** is 350 and `NavMeshBoundsVolume` reaches ±3600 across the lane. If the lane gets wider again, widen that volume too, or minions and click-to-move stop at its edge. Towers and cores in this map have **Attack Range** 800 and **Health Text Height** 300 set on each placed actor (class defaults are 1600 / 900). 800 is the smallest sensible range: it has to stay above the minions' 550 and the Mage's 600, or they can shoot towers from outside tower range. Each Player Start (where heroes spawn and respawn, and the centre of the base for healing) sits at its core, about 333 cm behind it on the side away from mid, just clear of the core's collision box. If you move a core, move its Player Start with it, and keep the two starts the same distance from mid, since mid is halfway between them. It has the Blue/Red Player Starts, `MinionWaveSpawner` and a `NavMeshBoundsVolume` over all three planes (Outliner folder `Gameplay`), 2 towers + a core per team (folder `Structures`), and World Settings > GameMode Override = `BP_MobaGameMode`. World Settings > **Enable Navigation System** must stay on, or minions stand still. Minions march to a walkable spot just outside an enemy tower when the tower centre is off the nav mesh (a "can't move to ... no path" warning in the Output Log means the nav mesh is missing or broken). After moving, scaling or adding walls, floors or the nav volume, rebuild the nav mesh (**Build > Build Paths**, or type `RebuildNavigation` in the console) and save, because the nav mesh is saved with the map. During play it also updates itself around things that move or disappear, like a destroyed tower (`RuntimeGeneration=Dynamic` in `Config/DefaultEngine.ini`). Press **P** in the viewport to see it as green. The planes use `Content/Maps/Materials/M_GrassGround`: the pack's grass textures tiled by world position, so they tile evenly however big a plane is (parameters **TileSize**, default 900 cm, and **Tint**). Stone walls line the lane and bases; there's nothing past the planes' edges, so anywhere a hero can get past a wall with WASD they fall. `Content/Maps/main_level` (from the pack's `Demo_Goksudang` scene) also has a working lane, centred at X 220600, Y 168000. **Lighting:** sun (`DirectionalLight`) Intensity 3.5 and Specular Scale 0.3, `SkyLight` Intensity 4, and an unbound `PostProcess_Garden` volume (Exposure Compensation 0.6, Bloom 0.3, Local Exposure highlights 0.75 / shadows 0.85). If the grass looks washed out again, lower Exposure Compensation first; if shadows get too dark, raise the sky light, not the sun. The original lane is still in `Content/Maps/Alley`, a grey-box ("white block") lane, Blue base at -X and Red base at +X:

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

**Tower rules** (`Source/Alleylock/Structures/`): every tower and core has a **Team** (Blue/Red, set on the placed actor in the Details panel), **Max Health** (towers 2000, cores 3000) and **Armor**. Only the other team can damage it. Only a team's front structure is **active**: the living one closest to mid (halfway between the two Player Starts). The others ignore all damage until the ones in front fall, so a team loses its towers from mid outward and the core last. Destroying a core ends the match (same as `DestroyCore`). (The old HP text above each structure is off by default; tick **Structure > Debug > Show Health Text** on a placed actor to bring it back.) **Towers shoot:** every second each tower (and core) fires a short laser at the nearest enemy hero or minion within 1600 cm, for 100 damage to heroes (**Hero Attack Damage**) and 60 to minions (**Attack Damage**), and keeps shooting the same target while it stays in range. The laser is **blue on the screen of a player on the tower's team and red for the other team**, decided per screen, so in split-screen each half sees its own colours. The laser leaves from a **glowing orb on top of the tower** (same blue/red per screen) that stays dim while no enemy is in range and lights up while one is. Tweak it on a placed tower under **Structure > Attack** (range, damage, interval, colours, laser thickness; orb size, brightness and **Orb Height Above Model**). The laser material is `Content/Structures/VFX/M_TowerLaser`. **Range ring:** a ring on the floor around every tower and core shows exactly where it starts shooting (centre of a unit inside the ring = in range). It uses the same per-screen blue/red as the laser, is faint normally and bright while an enemy is inside. Turn it off or change its width/opacity under **Structure > Attack > Range Ring**; the material is `Content/Structures/VFX/M_TowerRange`. **Health ring:** just inside the range ring, the **active** structure of each team draws its health as a solid circle that shrinks clockwise as it takes damage (the lost part is not drawn). It's **green on your screen for your own team's structure and red for the enemy's**, decided per screen like the laser. Invulnerable structures show none; when the front tower falls, the next one's ring appears. Tweak thickness, gap, colours and the lost-part opacity under **Structure > Health Ring**; the material is `Content/Structures/VFX/M_TowerHealthRing`. **Tower healing:** every living tower and core of your team, active or not, heals your hero while you stand inside its range ring (minions are never healed): 4% of max health per second. Where two friendly rings overlap only the nearer structure heals, so it doesn't stack. While you're being healed, small green plus signs float up from your hero (`Content/Structures/VFX/NS_TowerHeal`, sprite `T_HealPlus`, source PNG in `Assets/vfx/`); they stop at full health. Tweak it under **Structure > Healing** (on/off, percent per second, tick interval, effect). The tall model has no collision (so clicks behind a tower reach the floor); a short invisible box at its base (**Blocker Height**, default 300) blocks heroes and catches right-click attacks, so right-click near a tower's base to attack it. The box is as wide as the model, except on the final tower, whose top is much wider than its stem: there it covers only the stem (**Structure > Collision > Base Footprint Size / Centre**, in mesh units, set in the `ACore` constructor). That box cuts a hole in the nav mesh, so heroes and minions never path to a tower's centre: they walk to `AStructure::GetApproachPoint`, the nearest walkable spot just outside the box on their side (tweak with **Structure > Collision > Approach Padding / Approach Search Extent**). A right-click to move that lands on a tower, a friendly unit or other unwalkable ground walks to the nearest walkable spot instead of doing nothing (`UTopDownControls` **Click Snap Extent**).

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

**Ultimate blackout:** when you cast any ultimate, your screen fades to black except for heroes, minions, towers, health arcs and effects, and your HUD is hidden. Meanwhile the camera glides 20% closer, centred on your hero (for the Tank it glides 35% further out instead, so all his rock rings are on screen: `TankZoomAmount` in `Config/DefaultGame.ini`; the Assassin 25% further out, `AssassinZoomAmount`). Then it all eases back to where it was. Only the caster's screen changes: in split-screen the other half stays normal, and a bot's ultimate darkens nothing. It ends early if you die or the match ends. How: `UAbility::TryActivate` tells `VFX/UltimateBlackoutSubsystem` about every ultimate; a camera modifier runs `Content/VFX/UltimateBlackout/M_UltimateBlackout` on that player's view, which darkens every pixel without a custom stencil number. Units get one from `EnemyOutlineSubsystem`. See-through materials (Niagara effects, slashes, arcs) are added after it, so they stay bright without doing anything; a **solid** effect mesh has to mark itself like `ARockEruption::Erupt` does. Tune it in `Config/DefaultGame.ini` under `[/Script/Alleylock.UltimateBlackoutSubsystem]`, then restart the editor: `FadeInTime`, `FadeOutTime`, `Darkness` (1 = fully black), `ZoomAmount` (0.2 = 20% closer, 0 = no camera move), `ZoomInTime`, `ZoomOutTime`, and per hero the seconds from the cast until it starts to fade back: `FighterDuration`, `MageDuration`, `TankDuration`, `AssassinDuration` (0 = no blackout). If you change an ultimate's **Duration** or **Delay**, change its number here too.

**Hits wait for the blade:** the Assassin's damage lands when the katana does. `Hit Delay` (status abilities) and `Arrival Montage` / `Arrival Hit Delay` / `Arrival Lock Duration` (dashes) do that; they are 0 or empty for the other heroes, who work as before. If she is stunned or killed during the wind-up, the hit doesn't land. `Hero > Basic Attack > Scale Swing With Attack Speed` (on for her) speeds the swing up once items make her attack faster than the animation. **To test:** play the Assassin and watch the enemy's red hit flash: it should come as the blade passes, for the attack, Q and W.

**To test Hellrend (Assassin R):** Play, lock in the Assassin, type `SetHeroLevel 6`, put a point in R (Ctrl + R), hold R to see the lane and release it at some minions. She raises the burning katana, slams it down after 0.8 s and the fire races along the lane: everyone on it takes the big hit and burns. Then let an enemy walk into the wall while it stands: they burn, but take no big hit. Dying during the charge cancels it. Damage and timing: `Characters/Heroes/Assassin.cpp` and `Abilities/HellrendAbility.cpp`; if you change **Delay**, change the strike time in `Tools/Hellrend/make_animation.py` as well.

**To test the ultimate blackout:** Play, lock in the Fighter, type `SetHeroLevel 6`, put a point in R and cast it near minions. The screen fades to black, the slashes, minions and their arcs stay, the HUD is gone and the camera glides closer. After the last slash it all eases back.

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

### Title screen

The game opens on a **title screen**: the camera drifts in front of the Red core at night, lightning strikes behind the houses, and a neon lock turns around the core above the name **ALLEYLOCK**. **Enter**, **Space**, a **left click** or gamepad **A** starts: the lock clicks open, the camera flies through the keyhole, and the hero cards slide in on the dark inside it. PLAY AGAIN skips the title and goes straight to hero select.

- `Camera/TitleScene` is the 3D part (camera path, night colours, lightning). The game mode spawns it, nothing is placed in the map; it finds the Red core by itself. A level without two cores shows the title over the normal view.
- `UI/TitleScreen` draws the lock, name and prompt on the HUD canvas (**HUD > Title**: colours, texts, sparks).
- Skip it while testing: untick **Title Screen** in `BP_MobaGameMode` (**Match > Title**), or type `PressPlay`.
- **Music:** `Content/Audio/Music/BackgroundMusic` loops all the time: title, hero select, match and end screen, and it carries on through PLAY AGAIN (`Audio/MusicSubsystem`, started by the game mode). The asset is `Assets/bgm.mp3` from 1:30 to the end, without the silence after the last note, with **Looping** ticked. Volume: `Volume` in `Config/DefaultGame.ini` under `[/Script/Alleylock.MusicSubsystem]` (restart the editor after changing it). Another track: import it already cut to the part that should loop, tick **Looping**, and set `Music` there. Don't push copyrighted music to the repo.
- **Sound effects:** see [Sound effects](#sound-effects).
- `Tools/TitleScreen/preview.py` renders pictures of it into `Saved/TitlePreview` without playing (how to run it is at the top of the file).

### Hero select

Every match starts with a **hero select screen**: four leaning cards with cut corners, each showing the hero's portrait (head sticking out of a coloured circle), its name in bold, and its four abilities with icon and name. Every hero has its own colour (Tank teal, Fighter blue, Mage violet, Assassin red). The chosen card grows with a springy bounce, a light sweep and a ring burst around the portrait, glows in the hero's colour and tints the background; the others shrink and dim. Locking in flashes the card and stamps **LOCKED IN** on it. Text uses the **Oxanium Bold** font (`Content/UI/Fonts/F_HeroSelect`, free OFL font, source and licence in `Assets/UI/fonts/`); portraits are `Content/UI/HeroIcons/T_Hero_*` (from `Assets/icons/`). All four heroes have ability icons (Tank's in `Content/Heros/Tank/Icons`, from `Assets/tank/skill icons/`); an ability with no icon shows a diamond with its first letter; long ability names shrink to fit beside the icon. Under the cards Player 1 has the **VS BOT / SPLIT SCREEN** switch (`DrawSplitScreenSwitch`). Tweak colours, sizes (ability icon size: **Hero Ability Icon Width**), lean, corner cut and animation length under **HUD > Hero Select** (`AMobaPrototypeHUD::DrawHeroSelect` / `DrawHeroCard`). **Mouse:** move the cursor over a card to choose it (it pops out) and **left-click** to lock it in (`AMobaPrototypeHUD::HandleHeroSelectMouse`; a cursor that isn't moving doesn't override the keys). Or press **1-4** or **Up/Down** to choose and **Enter** or **Space** to lock in (gamepad: **D-pad up/down** and **A**). Nobody can move, the clock stays at 00:00 and no gold comes in until every player has locked in. The bot then picks a random hero and the match starts. To skip the screen while testing, untick **Hero Select** in a Blueprint child of `MobaGameMode`.

### Bot opponent

Without split-screen (the default, see **Split-screen or bot** below), a **bot** plays Player 2: a Red hero that spawns on the Red Player Start and plays the **Tank** unless you choose another hero with the `EnemyHero` command (or **Bot Hero Class** / **Bot Picks Random Hero** on the game mode). It plays by your rules: same gold, XP, cooldowns and shop, and it can't see you in tall grass.

Four times a second it looks around and picks the goal that matters most right now:

| Goal | When | What it does |
|---|---|---|
| Retreat | below 30% health, or below 50% in a fight it is losing | heals at one of its own towers or its base, whichever gets it healthy soonest and isn't where you are. When chased it uses its dash, speed or shield and cuts through tall grass. Comes back at 85%, or at 60% while you are dead |
| Leave tower | in range of your tower with no minions to take the shots, or when the tower shoots at it | steps out of the ring. Exceptions: you are nearly dead next to it, or the tower is |
| Fight | you are within 13 m and it doesn't expect to lose (health, level, minions, towers, cooldowns) | casts, attacks and chases, but doesn't follow you under your tower unless you are nearly dead. If you vanish into grass it looks where it last saw you |
| Siege | one of its minions stands in your front tower's range (also while you defend it, unless it is losing); or alone while you are dead, as long as it would survive the tower's shots for 5 more seconds. Once there it also stays without minions while you are out of sight | hits the tower and casts at you if you are there. Alone it walks out again with 3.5 seconds left to live; towers don't heal, so every hit counts |
| Shop | enough gold for its next item and the lane is quiet (not while you are dead and its wave is out) | walks to its final tower and buys |
| Camp | between two waves, at most every 60 s: healthy, lane quiet, you are alive, and the camp costs it less than 45% of its health (so not at level 1) | clears the camp, its own side first |
| Ambush | no wave out and it saw you less than 8 s ago, at most every 60 s | waits up to 5 s in tall grass and attacks when you come within 6.5 m |
| Lane | otherwise; comes before camps and ambushes while its wave is out | catches up with its wave wherever it is and pushes with it to your tower, takes last hits, throws abilities at you; without a wave it walks up and down at its front tower |

**Walking:** paths follow the nav mesh. Tower rings and camp circles are marked on it at the start of the match (`Navigation/DangerArea`), and the bot counts every metre in an enemy ring as 6 and in a camp as 5, so it goes round them if there is room. Players and minions walk as before. If it gets stuck for a second it takes a side step and looks for a new path.

**What it is thinking:** Output Log (**Window > Output Log**), search `Bot:`. Every change of goal is a line like `Bot: Lane -> Fight (health 82%, advantage 0.15)`.

- Choose the bot's hero with `EnemyHero Mage` (or Tank, Fighter, Assassin, Random). On the title or hero select screen the bot takes it when the match starts; during a match it swaps at once, keeping level, gold and items. PLAY AGAIN and `RestartMatch` keep your choice; closing the game goes back to the Tank.
- To turn the bot off, untick **Spawn Bot Opponent** in `Content/Game/BP_MobaGameMode` (Class Defaults > Match > Bot). In split-screen there is no bot either.
- To make it easier or harder, make a Blueprint child of `HeroBotController`, change the values under **Bot > Difficulty**, and set it as **Bot Controller Class** in the game mode Blueprint (Class Defaults > Match > Bot). Easier: **Think Interval** 0.25 -> 0.5, **Min Time Between Casts** 1.5 -> 3, **Aim Error** 70 -> 200, **Courage** 0 -> -0.2. Harder: the other way.
- Each goal's own limits (retreat health, fight range...) are under **Bot > Goals**; the items it buys and the skills it levels for each hero under **Bot > Heroes**.
- **Test without playing:** the automation tests `Alleylock.Bot.Decisions` and `Alleylock.Bot.Paths` (`Source/Alleylock/Tests/BotTest.cpp`) check its choices, abilities and shopping, and its paths on garden_lane. How to run them is at the top of the file.

**Healing out of battle:** 4 seconds after the last damage it took, every hero (the bot too) regains 2% of max health per second, anywhere on the map. That is half of what a tower gives (4%), and it adds to tower, base and item healing. Any damage stops it. Change it with **Out Of Combat Heal Percent** and **Out Of Combat Delay** under **Hero > Stats**.

**Bases heal:** standing near your own Player Start (12 m) heals 10% of max health and mana per second, but only once you haven't taken damage for 8 seconds (no healing mid-fight). If you chase the bot into its base it fights back.

### Tall grass (bushes)

Eight patches of tall grass in the lane hide heroes, like the brush in League of Legends. Stand in one and the enemy can't see you. Your own hero turns slightly see-through on your screen, so you know you are hidden.

- **Who can't see you:** the other player (hero, weapon, attached effects, health arc and shadow all disappear, only on their half in split-screen), the bot, towers and minions. Right-clicks go through you to the floor, and the cursor doesn't turn red over you.
- **The bot, towers and minions** keep targeting you for a moment after you disappear (**BotForgetDelay**, 0.5 s), then give up. A player loses you at once; a hero that was chasing you walks to where you were last seen.
- **What gives you away:** an enemy hero or minion in the same patch, and attacking or casting from it (you are visible for **RevealDuration**, 1.5 s). It works the same for the bot when it walks through a patch.
- **Hidden is not invulnerable:** area abilities, skill shots and shots already in the air still hit.
- **Minions** are never hidden themselves, only heroes.

All of these can be changed or turned off in `Config/DefaultGame.ini` under `[/Script/Alleylock.StealthSubsystem]`. The file is read when the editor starts, so restart the editor after changing it.

**Where the patches are** (Outliner folder `Bushes`; distances from mid, X -21211 / Y 45905, mirrored left-right and up-down):

| Patches | X from mid | Y from mid | Size (cm) |
|---|---|---|---|
| `Bush_Mid_North` / `_South` | 0 | ±1150 | 900 x 400 |
| `Bush_Wall_North` / `_South` | 0 | ±2750 (along the walls) | 1200 x 450 |
| `Bush_Blue_North` / `_South` | -2800 (between the two Blue towers) | ±1150 | 1000 x 400 |
| `Bush_Red_North` / `_South` | +2800 (between the two Red towers) | ±1150 | 1000 x 400 |

**Kept free for the [neutral camps](#neutral-camps)** (circles of 400 cm radius, no grass in them): corners at X -24211 and X -18211, each at Y 48505 and Y 43305; nearer mid at (X -22111, Y 47505) and (X -20311, Y 44305).

**To change or add a patch:** select one in the Outliner and change **Bush > Patch Size**, or move it; copy one with Alt + drag. The grass and the hiding area are one actor (`ABushVolume`), so they always match. **Bush > Grass** has the height, spacing and lean of the plants. The grass has no collision. Its material is `Content/VFX/Stealth/M_BushGrass` (**Tint**, **TipBrightness**, **WindStrength**); the see-through hero uses `M_HiddenHero` in the same folder.

Code: `Stealth/BushVolume` (the patch), `Stealth/StealthSubsystem` (who sees whom). Code that picks a target should use `MobaQuery::CanTarget` (or `FindNearestEnemy`, which already does); `IsValidEnemy` is for dealing damage and ignores bushes.

**To test:**

1. Play against the bot and let it chase you into a patch: your hero turns see-through, and after half a second the bot stops attacking and walks on.
2. Attack from inside the patch while it is near: you turn solid for 1.5 s and it comes back for you.
3. Turn on split-screen and walk Player 2 into a patch while Player 1 watches from outside: Player 2 vanishes on Player 1's half only. Then walk Player 1 into the same patch: they see each other.

### Neutral camps

Six camps stand in the wide part of the lane, away from the towers. Their minions are nobody's: they fight both teams, and killing them pays extra. A camp is a peach circle on the floor, half as wide as a tower's range ring.

| Camp (Outliner folder `Camps`) | Minions | Respawn | X from mid | Y from the centre line |
|---|---|---|---|---|
| `Camp_Blue_Corner_Small` / `Camp_Red_Corner_Small` | 3 small | 15 s | -3000 / +3000 | +2600 / -2600 |
| `Camp_Blue_Corner_Medium` / `Camp_Red_Corner_Medium` | 1 big | 20 s | -3000 / +3000 | -2600 / +2600 |
| `Camp_Blue_Middle_Large` / `Camp_Red_Middle_Large` | 1 big + 2 small | 30 s | -900 / +900 | +1600 / -1600 |

Each half of the map has one of each. The layout is the same for both sides turned half a circle around mid.

- **Attack:** step into the circle (radius 400 cm) and the whole camp attacks you, hero or lane minion, Blue or Red. They have the normal small and big minion's health, damage and range; their shots are peach.
- **Hitting them from outside** the circle also makes them come after you (**Retaliates**).
- **Chase:** they follow until you are more than 1000 cm from the middle of the circle (**Chase Range**), die, or hide in tall grass.
- **Go home and heal:** then they walk back to their spots. Once nobody has hit the camp for 4 s, minions inside the circle heal 15% of their max health per second.
- **Respawn:** when the last one dies, a ring inside the circle fills up like a clock. When it is full the whole camp comes back. Camps are there from the start of the match, and the timer only runs during the match.
- **Reward:** 1.5x a lane minion's gold and XP: small 30 gold / 45 XP, big 60 / 90 (before the global XP multiplier). As always the gold goes to the hero with the last hit.
- **Lane waves** ignore camps and stay in the lane, unless a camp minion is attacking someone on their team near them.
- **The bot** walks round camps, and takes one when it is healthy, strong enough and the lane is quiet (see [Bot opponent](#bot-opponent)).
- **Look:** both players see the orange health arc under camp minions. They have no red outline, so you can tell them from the enemy's minions. Towers of both teams shoot them if they come in range.

**To change a camp:** click it in the Outliner and look under **Camp** in the Details panel (minions, respawn time, bounty multiplier, circle radius, chase range, healing, colours). That changes only that camp; the values for every camp of a type are in the `ASmallCamp` / `AMediumCamp` / `ALargeCamp` constructors, and the shared ones in `NeutralCamp.h`. To move one, drag it; keep the other side's camp mirrored. To add one, search for `SmallCamp`, `MediumCamp` or `LargeCamp` in **Window > Place Actors** and drag it onto walkable floor.

Code: `Characters/Minions/Camps/`. Camp minions are on their own team, `ETeam::Camp`, which is hostile to Blue and Red; `ETeam::Neutral` still means "belongs to nobody, can't be attacked".

**To test:**

1. Play, lock in a hero and walk to a peach circle. Outside it nothing happens; one step in and the camp shoots.
2. Hit one a few times, then run away. They turn round, walk home, and their orange arcs refill about 4 s after your last hit.
3. Kill the whole camp: your gold goes up, the ring starts filling, and the camp comes back after 15, 20 or 30 s.
4. Hit a camp from outside its circle with the Mage: it comes after you.
5. Watch a few waves pass the middle camps: they should stay in the lane.

### Fighter ultimate (Decimate)

Press **R** (third-person: **F**; gamepad **RB**) as the Fighter. The Fighter **vanishes** where it stands: hidden, no collision, can't be targeted (towers, minions, abilities and homing shots all skip hidden units), can't move, attack or cast (it puts a stun on itself for the duration). Over **2 s**, **20 slashes** go off; each one hits **every enemy inside 450 cm of the cast point** and shows three glowing streaks (white core, blue edge, slightly curved) at random spots and angles in the circle, plus one through every enemy it hit. The streaks grow bigger toward the end and each slash gives the caster's camera a small kick. A faint pulsing ring on the floor shows the area. After 2 s the Fighter **reappears at the same spot** with one gigantic slash that **tears the caster's screen in two**: a blade of light crosses the picture, the halves rip apart with glowing jagged edges, hold a moment and snap shut (about 0.9 s, with a strong camera kick). Other players see the slash itself, not the tear. It hits everyone still inside, and the Fighter can act again.

Damage (rank 1, before armor): each slash = **Base Damage 10 + 0.1 x attack damage** (about 18.5 at level 6), the finish = **120 + 1.0 x attack damage** (about 205), so about 575 in total if the enemy stays in the circle; walking out of the ring dodges the rest. Ranks scale both like every ability (+20% per rank). Cooldown 45 s, 100 mana.

Code: `Abilities/BladeFlurryAbility` (the ability), `VFX/FadingMeshEffect` (base class), `VFX/FlurrySlashEffect` and `VFX/FlurryRingEffect` (the streak and the ring; materials `Content/VFX/Flurry/M_FlurrySlash` and `M_FlurryRing`, plain planes with an additive glow, no Niagara), `VFX/ScreenTearCameraModifier` (the tear; material `Content/VFX/UltimateBlackout/M_ScreenTear`). Tweak it in `BP_Fighter` > Class Defaults > **Hero > Abilities > Decimate**: **Ability|Flurry** (Slash Count, Duration, Radius, Final Hit on/off, Final Hit Base Damage / Attack Damage Ratio), **Ability|Damage** (Base Damage / Attack Damage Ratio = per slash), **Ability|Flurry|Look** (streaks per slash, how much they grow, the streak on hit enemies, slash spread, length, width, height, tilt, how long each streak lasts, finishing slash size, **Screen Tear** angle / gap / timing, camera shake, ring on/off) and **Effect Colour**. The streak's own animation (flash, thinning, slide) is under **Effect|Slash** on `FlurrySlashEffect`, the ring's opacity/pulse under **Effect|Ring** on `FlurryRingEffect`. The R slot in **Ability Montages** is empty on purpose (the hero is invisible).

To test: `SetHeroLevel 6`, then Ctrl+R to learn it, stand next to the bot or enemy minions and press R. `slomo 0.2` in the console makes the 20 slashes easy to see.

### Testing abilities against a dummy

You need an enemy to hit. Either:
- **Dummy:** in the Content Browser open **C++ Classes > Alleylock > Characters > Heroes**, drag **Mage** (or any hero) into the level, and in Details set **Team** to `Red`. It stands still and can be attacked, stunned and killed, and it respawns.
- **Second player:** split-screen (below). Player 2 is on the Red team.

Right-click the enemy to walk up and basic-attack it. Abilities are hold-to-aim: **hold** Q/W/E (or R for the ultimate) to see where it will go, and **release** to cast toward the cursor. While held, the floor shows how far it reaches and what it will hit, in the hero's colours (see **Aim preview** below). After a cast the hero stands still for a moment: **Cast Lock Duration**, 0.35 s by default, set per ability under **Hero > Abilities**. Dashes lock for the whole dash; they stop at walls and enemies but pass through your own minions. A move or attack order isn't cancelled, only paused: the hero carries on once the lock ends. Set it to 0 to cast on the move (it also cuts short the stand-still of a basic attack swing). The Mage's Blink is 0: she keeps her speed and her move order through the teleport, unless she blinks onto or past the spot she was walking to. The HUD shows no text in the top-left and no health labels over units (cleaned up for the final UI); the engine's on-screen debug messages are hidden too, tick **HUD > Debug > Show Debug Messages** on the HUD class to bring them back. **Player bars:** bottom-left of your screen are three blade-shaped bars with a gold border (slanted outer end, pointed end facing the middle of the screen, filling toward the point): **mana** (blue, thin) on top, **health** (big) in the middle and **XP** to the next level (gold, thin) underneath, each with its current value in bold Roboto to its right. Health shifts from bright green through yellow to red as it drops, a pale trail shows health just lost before draining away, a white segment after the fill shows your shield, thin ticks mark every 100 HP (taller every 1000), and the border pulses red below 25%. Tweak sizes, margin, shape, colours, fonts and tick spacing under **HUD > Player Bars** (`AMobaPrototypeHUD::DrawPlayerBars`). The ability bar at the bottom shows Q/W/E/R as 112 px icons with no box behind them (size and gap under **HUD > Ability Bar**), each with its key letter in bold in the corner: the icon is grey until the ability is learned and blue-ish when you lack the mana. While on cooldown the whole icon goes dark and a round dial sits on it: a white ring that empties as the cooldown runs out, with the seconds left in the middle. When it ends the icon lights up again with a small pop and a ring that spreads out (colours and sizes: the **Cooldown** settings under **HUD > Ability Bar**). A cyan **+** means a skill point can go into it, and the diamonds underneath show its rank (one bright diamond per rank, faint ones for ranks still to learn).

**Aim preview** (`VFX/AimPreviewSubsystem`, material `Content/VFX/AimPreview/M_AimPreview`): drawn flat on the floor under the units, so minions stand on top of it and are never painted over. In split-screen only the player who is aiming sees it. The outer edge of each shape is exactly the area that gets hit (an enemy counts when its centre is inside; a projectile also hits when it touches the body); decoration is only ever inside it. The thin range circle is bright only on the side you aim at. **Red with stripes = can't cast** (cooldown, mana or stunned). Ultimates get a second inner ring.

**Warning before a delayed hit:** Mage W and R and Tank Q and R hit a moment after the cast (**Delay**). Until then the same shape stays on the floor in the caster's colours, and *everybody* sees it, so it can be dodged. The Tank's Iron Skin shows its hexagon at his feet for half a second in the same way (`UAimPreviewSubsystem::ShowWarning`).

| Hero | Look | Q | W | E | R |
|---|---|---|---|---|---|
| Fighter | blue, red edges, sweeping blade arcs | arrow path + landing circle | circle round self | turning ring at the feet | big circle round self |
| Assassin | green fangs, purple smoke | arrow path + landing circle | range + ring locked on the enemy it will hit | size of the smoke cloud | lane as wide as the wall of fire |
| Mage | gold with pink lightning | lane as wide as the bolt | range + circle at the cursor | sparks to a landing spot (no damage) | range + big circle at the cursor |
| Tank | teal stone blocks, sandy cracks | wide lane (the rock line) | hexagon shield at the feet | lane of chain links | big circle round self |

If a target ability (Venom) shows only the range circle, no enemy is close enough and the cast won't go off. The smoke cloud drops where the Assassin stands, 0.2 s after the cast. Change colours, pattern, line width, fill and brightness in `Config/DefaultGame.ini` under `[/Script/Alleylock.AimPreviewSubsystem]`, then restart the editor. A new ability type only has to override `UAbility::GetAimPreview`.

Ability icons: import the PNG into `Content/Heros/<Class>/Icons/` (Fighter's came from `Assets/fighter/ability/`, Mage's from `Assets/UI/mage icons/`), set **Compression Settings** = `UserInterface2D` and **Texture Group** = `UI`, then open the hero Blueprint (e.g. `BP_Fighter`) > **Class Defaults** > **Hero > Abilities**, expand each entry and set its **Icon**. An ability without an icon shows its name in a plain box.

Ability effects (Niagara): every ability has three settings under **Hero > Abilities > (ability) > Ability|Effects**:
- **Cast Effect**: plays at the hero's feet when the ability goes off and follows the hero (a dash trail or an aura).
- **Impact Effect**: plays where the ability lands (dash arrival, area centre, status target).
- **Effect Colour**: handed to both effects.

The game passes each effect two user parameters: `User.Colour` (the Effect Colour) and `User.Radius` (the ability's hit radius). That way one effect asset can be reused at different sizes and colours. The Fighter's effects are in `Content/Heros/Fighter/VFX/`:

| Ability | Cast Effect | Impact Effect | Effect Colour |
|---|---|---|---|
| Q Lunge | `NS_Fighter_DashTrail` (glowing ribbon with a hot core, shedding spark streaks) | `NS_Fighter_SlashBurst` (flash, spark streaks and a ring sized to the hit area) | deep blue |
| W Cleave | | `NS_Fighter_Cleave` (three blade arcs that swing a full circle at the hit radius, plus a flash and sparks). Played by a "Hero Effect" notify halfway through `AM_Fighter_W`, not by the ability (Cleave has **Effects In Montage** ticked). The damage lands 0.62 s after the cast, when the foot sweeps round (**Ability|Area > Delay**); if you change the montage's speed, change Delay too | deep blue |
| E Battle Cry | `NS_Fighter_BattleCry` (flash, ember streaks and a shockwave ring) | | deep blue |
| R Decimate (ult) | none (it draws its own slash streaks, see **Fighter ultimate** below; `NS_Fighter_UltTrail` / `NS_Fighter_UltImpact` are no longer used) | none (ends with the screen tear) | deep blue (also the slash colour) |

All the Fighter effects are blue with a red outline, like the Assassin's green with purple. They use `M_VFX_FighterSprite` and `M_VFX_FighterRibbon` (same folder): unlit and translucent, a bright blue core fading to a red edge. To change the outline colour, open one of them and change the **OutlineColour** parameter. The white-hot centre ribbons (the **Core** and **Inner** emitters) keep the plain glow materials `M_VFX_GlowSprite` / `M_VFX_GlowRibbon`, which the sword wave and some Assassin effects also use. To make an effect brighter or paler, raise the number in the **Color** line of an emitter's **Initialize Particle**. To make it deeper, lower that number.

**Assassin effects** (all in `/Game/Heros/Assassin/VFX/`, poison green with a purple outline):

| Ability | Effect | Where it's set |
|---|---|---|
| Q Shadow Strike | `NS_Assassin_DashTrail` + `NS_Assassin_DashImpact` (green copies of the Fighter's dash) | `BP_Assassin` > Shadow Strike > Cast/Impact Effect |
| W Venom | `NS_Assassin_VenomStrike`, an upward slash just before the damage lands (0.18 s after the cast) | "Hero Effect" notify in `Clean/AM_Assassin_W_Flip` |
| E Smoke Veil | `NS_Assassin_SmokeFriendly` / `NS_Assassin_SmokeEnemy`, dropped 0.2 s after the cast: 350 cm radius, lasts 6 s, and heals her team's heroes standing in it by 4% of max health a second (24% if they stay the whole time) | "Team Effect" notify in `Clean/AM_Assassin_E_Smoke`: **Lifetime**, **Override Radius** / **Radius**, **Heal Per Second** |
| R Hellrend | `AFireWall` (`VFX/FireWall`, material `Content/VFX/FireWall/M_FireWall`): a glowing crack and a burning blade while she charges, then the wall of green fire with purple edges | `BP_Assassin` > Hellrend > **Fire** (height, flame width, spacing, burn time, edge colour, light) and **Effect Colour** |

**Mage effects** (all in `/Game/Heros/Mage/VFX/`, gold with pink accents; Effect Colour gold `(1.0, 0.62, 0.12)`):

| Ability | Effect | Where it's set |
|---|---|---|
| Basic attack | `BP_Mage_Orb`: a projectile carrying `NS_Mage_Orb` (glowing gold ball, pink and gold lightning arcs crackling around it, a short trail) | `BP_Mage` > Class Defaults > **Basic Attack Projectile Class** |
| Q Arc Bolt | `BP_Mage_ArcBolt`: a projectile carrying `NS_Mage_ArcBolt` (long gold beam with a pink edge and a white-hot core, a bright head wrapped in pink arcs) | `BP_Mage` > Arc Bolt > **Projectile Class** |
| W Static Field | `NS_Mage_StaticField`: a see-through gold half-sphere that pops up to the hit radius and fades over 1.3 s, three pink arcs hopping along its edge, plus flash, sparks and ring | `BP_Mage` > Static Field > **Impact Effect** |
| E Blink | `NS_Mage_BlinkTrail`: a faint, solid gold streak from where she was to where she landed, with a few sparkles, fading over 0.7 s. Plus three glowing gold copies of her along the path (`AAfterimageEffect`, material `/Game/VFX/Blink/M_Afterimage`; **Afterimage Count** / **Afterimage Duration** on Blink) | `BP_Mage` > Blink > **Teleport Trail Effect** (new on `UDashAbility`, teleports only; the effect gets `User.Radius` = blink distance and draws along +X) |
| R Thunderstorm | `ALightningStrike` (C++, no Niagara): solid 3D lightning bolts with a white-hot core, a gold shell, pink forks and sparks that crawl over the floor. Each flash jumps to a new jagged path and lights up what is around it. Six small bolts strike in a circle around her, then the grand bolt at the aim point. Material `/Game/VFX/Lightning/M_Lightning` | `BP_Mage` > Thunderstorm > **Ability\|Thunderstorm\|Look** (**Ring Bolt Look**, **Grand Bolt Look**). **Impact Effect** is now empty; `NS_Mage_Thunderbolt` (the old blurry bolt) is unused, set it there to add it back on top |

The pink outline is the **OutlineColour** parameter of `M_VFX_MageSprite`, `M_VFX_MageRibbon` and `M_VFX_MageDome` (the dome's fresnel material). The lightning is Niagara's Dynamic Beam emitter with a **Jitter Position** module, so it crackles every frame; raise **Jitter Amount** for a wilder bolt.

- **Effects timed to an animation:** open the montage, right-click a Notifies track > **Add Notify** > **Hero Effect** (one Niagara system, plus offset, rotation and colour) or **Team Effect** (one system for your team, one for the enemy). Drag the notify to move its timing.
- **Team visibility:** "Team Effect" and the death-mark skull use `ATeamVisibleEffect` (`VFX/`). It spawns both versions and hides the wrong one on each player's screen, so in split-screen each player sees their own version. Your team sees the smoke faint and see-through; the enemy sees it dark. Only the caster's team sees the skull.
- **No debug shapes:** abilities whose effects come from the montage have **Effects In Montage** ticked (status and area abilities). A "Hero Effect" notify can also pass **Radius** (tick **Override Radius**) for effects sized to the ability, like the Fighter's Cleave.

An ability with no effect set still draws the old debug circles and lines. The first cast after opening the project can show nothing while "Preparing Shaders" is on screen; after that the effects appear. Dead heroes respawn at their team's Player Start after 5 seconds, plus 0.5 for every earlier death, 10 at most.

**Swords:** the Fighter holds the cyberblade (`BP_Fighter` > `CyberBlade` component, mesh `Content/Heros/Fighter/CyberBlade/SM_CyberBlade`, on the `weapon_r` socket). The Assassin holds the Fighter's old katana (`BP_Assassin` > `Katana`, a **Held Weapon** component, `Source/Alleylock/Animation/HeldWeaponComponent`). To give any hero a weapon: open its Blueprint, **Add** > **Held Weapon**, set its **Static Mesh** and **Hand Socket** (a bone such as `hand_r`), then move/turn it in the viewport so the grip sits in the hand. It attaches itself to that bone, so it follows every animation.

To play a different hero, make a Blueprint child of `MobaGameMode` and change **Player 1 Hero** / **Player 2 Hero**.

| Hero | HP (level 1, +per level) | Passive | Q | W | E | R (ultimate) |
|---|---|---|---|---|---|---|
| Tank | 700 (+150) | takes 10% less damage | Seismic Slam: line of rocks toward the cursor + slow, starts on landing (0.75 s) | Iron Skin: shield | Grapple Bolt: skillshot + 1s stun | Earthshatter: slam around self on landing (1 s, 3 m): full damage + 1.25s stun, and throws enemies out through three growing rings of rocks (2.5 / 4.5 / 6.5 m, 0.4 s apart), each +25% damage + 0.5s stun |
| Fighter | 600 (+140) | basic attacks heal 12% | Lunge: dash + hit on landing | Cleave: area around self | Battle Cry: +30 attack damage | Decimate: vanish, 20 slashes around you in 2 s, reappear with a finishing slash |
| Mage (ranged) | 420 (+95) | +15 mana per ability hit | Arc Bolt: skillshot | Static Field: delayed area + slow | Blink: teleport | Thunderstorm: 6 small bolts around her (0.25 to 0.75 s after the cast, 20% damage each, no slow), then a huge strike at the cursor (1 s) + slow |
| Assassin | 450 (+105) | +25% damage to targets under 40% HP | Shadow Strike: dash + hit | Venom: poison nearest enemy | Smoke Veil: +40% move speed, smoke cloud that heals her inside it | Hellrend: 0.8 s charge, then a 1400 long, thin wall of fire: 220 (+140% AD) and a burn of 50 a second for 4 s. The wall stays 2.5 s; walking into it burns too, without the big hit |

**Learning abilities:** every ability starts **locked**. You get **1 skill point per level** (18 in total). Hold **Ctrl** and press an ability key (gamepad: hold **LB** and press X/Y/B) to learn it or raise its rank. Q, W and E have **5 ranks** (rank N needs level 1, 3, 5, 7, 9). The **ultimate (R)** unlocks at **level 6** and has **3 ranks** (levels 6, 11, 16). That's 5 + 5 + 5 + 3 = 18 points, exactly one per level. Every rank above 1 adds 20% damage, makes its effect 15% stronger (shield, slow, buffs, poison; stuns last 0.1 s longer) and cuts the cooldown by 8%. The HUD shows each ability's rank, `[+]` where a point can go, and your unspent points. The bot spends its points by itself. Tip: at the start you have 1 point, so learn your first ability before fighting (`SetHeroLevel 18` gives enough points to try everything, ultimate included).

**Level advantage:** when heroes fight each other, the higher-level one deals **25% more damage per level ahead** (up to 4 levels, so +100%), and the lower-level one's damage is divided by the same amount. It applies to basic attacks, abilities and poison, but not to minions or structures. Together with the normal stat growth, a level 4 hero beats a level 3 of the same class with basic attacks alone and about half its health left. Tweak it per hero under **Hero > Stats > Level Advantage Per Level** / **Max Level Advantage**. To test: `SetHeroLevel 4` against a level 3 enemy.

**Gold and XP:** you start with 500 gold and earn 3 per second. Killing a unit gives its gold to whoever landed the last hit, and its XP to every hero on that team within 16 m. A hero kill is worth 300 gold and 100 + 30 x level XP. All XP from kills is then multiplied by **XP Gain Multiplier** (3 by default, on the game mode under **Match > Rewards**). **Destroying a tower** gives every hero on the other team 2.5 levels' worth of XP, wherever they are and whoever landed the last hit (even minions). The multiplier doesn't apply to it. Change **Structure > Rewards > XP Bounty Levels** on a placed tower, or in `Tower.cpp` for all of them; the core gives none because it ends the match. Levels go up to 18; level 2 needs 200 XP, and each level after costs 100 more. The **bottom-right panel** shows your level (the ring around it is progress to the next level), gold and unspent skill points. On a level up the badge bounces with a ring and a "LEVEL UP!" caption, and the skill point icon glows until you spend the point. Tweak it under **HUD > Progress Panel**; the icons are in `Content/UI/HudIcons` (source PNGs in `Assets/UI/hud icons`). To see the animation quickly, type `GiveXP 200` in the console.

**Item shop:** stand inside the ring on the floor around **your own final tower** (the core) and the prompt **B - OPEN ITEM SHOP** appears (Player 2: **View/Back**). It opens the shop: 25 items, one row per rarity, the details of the chosen one, and **your loadout** below it. You spawn inside the ring, so you can shop at the start and after every respawn. The game keeps running; the shop closes by itself when you leave the ring or die. While it is open the hero doesn't attack or cast.

- A hero has **5 loadout slots**, and only equipped items work. Each item can be owned once.
- **Buying** equips the item straight away if a slot is free. With a full loadout you can still buy: the item is **OWNED** and waits until you unequip another one. Equipping and unequipping is free.
- **Selling** gives half the price back. Items are kept when you die.

| | Choose | Buy / equip / unequip | Sell | Close |
|---|---|---|---|---|
| Keyboard | arrows, **1-5** = loadout slot | **Enter** / **Space** | **Backspace** | **B** / **Escape** |
| Mouse | click an item or slot | double-click, or the button | the button | |
| Gamepad | D-pad | **A** | **X** | **B** / **View** |

| Rarity | Item | Cost | Effects |
|---|---|---|---|
| Common | Spark Cell | 1,000 | +6% cooldown reduction |
| Common | Alley Runners | 1,100 | +35 move speed |
| Common | Scrap Plating | 1,200 | +18 armor |
| Common | Vital Stim | 1,300 | +200 max health |
| Common | Honed Shard | 1,400 | +7% damage |
| Uncommon | Mender Coil | 1,700 | +7 health/s, +3 mana/s |
| Uncommon | Quickdraw Grips | 1,800 | +0.2 attacks/s, +15 move speed |
| Uncommon | Mana Battery | 1,900 | +6% cooldown reduction, +200 max mana, +4 mana/s |
| Uncommon | Leech Fang | 2,000 | +7% life steal, +100 max health |
| Uncommon | Riot Vest | 2,100 | +22 armor, +120 max health |
| Rare | Phase Boots | 2,400 | +50 move speed, +7% cooldown reduction |
| Rare | Heart Reactor | 2,550 | +300 max health, +5 health/s |
| Rare | Overclock Chip | 2,700 | +14% cooldown reduction, +5 mana/s |
| Rare | Razor Fan | 2,850 | +12% damage, +0.2 attacks/s, **-8 armor** |
| Rare | Bulwark Shield | 3,000 | +36 armor, +220 max health, **-12 move speed** |
| Epic | Vampire Signet | 3,300 | +10% life steal, +7% damage, +110 max health |
| Epic | Storm Gauntlets | 3,450 | +0.4 attacks/s, +11% damage, **-8 armor** |
| Epic | Chrono Lens | 3,600 | +19% cooldown reduction, +200 max mana, +6 mana/s |
| Epic | Titan Core | 3,750 | +500 max health, +32 armor, **-22 move speed** |
| Epic | Ghost Cloak | 3,900 | +80 move speed, +10% damage, +8% cooldown reduction, **-150 max health** |
| Legendary | Phoenix Heart | 4,200 | +500 max health, +10 health/s, +10 armor |
| Legendary | Alley Aegis | 4,400 | +65 armor, +350 max health, +5 health/s, **-7% damage** |
| Legendary | Infinity Key | 4,600 | +22% cooldown reduction, +300 max mana, +8 mana/s, +5% damage |
| Legendary | Crimson Reaver | 4,800 | +18% damage, +14% life steal, +0.25 attacks/s, **-18 armor** |
| Legendary | Alley Crown | 5,000 | +11% damage, +250 max health, +15 armor, +8% cooldown reduction, +25 move speed |

- Damage means everything the hero deals: attacks, abilities and poison. Life steal heals from units, not from towers. Items can take at most 40% off cooldowns and give at most 30% life steal (**Hero > Stats > Limits**).
- **Change items or prices:** `Shop/ItemCatalogue.cpp` (how the numbers were balanced is written there), or **Shop Items** in `BP_MobaGameMode` > Class Defaults > **Shop**. The effect texts in the shop are made from the numbers.
- **Icons:** `Assets/UI/item icons`, drawn by `node Tools/Shop/make_icons.js` and imported by `Tools/Shop/import_icons.py` into `Content/UI/ItemIcons`.
- **Look of the menu:** `UI/ShopMenu` (**HUD > Shop**). `Tools/Shop/preview.py` renders pictures of it into `Saved/ShopPreview` without playing.
- **Test without playing:** the automation test `Alleylock.Shop` (`Source/Alleylock/Tests/ShopTest.cpp`) buys, equips, unequips and sells and checks the hero's stats. How to run it is at the top of the file.
- To try it in a match: `GiveGold 20000` in the console.

**Countdown:** once the map shows, **3 - 2 - 1 - FIGHT!** counts down in neon rings (cyan to violet, the lock's outer ring clicks on with every number). Everyone is frozen and the clock, gold and minions wait until FIGHT!. Length: **Match > Countdown** on the game mode (**Countdown Seconds**, 0 = none; **Countdown Delay** = pause before the 3). Texts, colours and height: **HUD > Countdown** (`UI/MatchCountdown`). It has its own match phase, `EMatchPhase::Countdown`. `UI/NeonPainter` holds the drawing tools it shares with the title screen.

**Escape menu:** during a match (countdown included, not on the title, hero select or result screens) **Escape** or gamepad **Start** pauses the game, darkens the screen and opens a menu: **Resume**, **Volume** (the whole game), **Mute**, **Debugging**, **Restart Match** (asks once more, then goes to hero select) and **Exit Game** (asks once more, then closes the game; in the editor it stops Play-In-Editor). Mouse, arrows / WASD + Enter, or D-pad + A all work. In split-screen the player who opened it gets the menu and the other half shows PAUSED.
- A **menu icon** in the top-left corner opens it too: click it in top-down. In third person (no cursor) and for the gamepad player it only shows the key, ESC or START. It hides during an ultimate's blackout. Size and distance from the corner: **Button Size** / **Button Margin** under **HUD > Escape Menu**.
- Volume and mute are remembered between launches (`Saved/Config/.../GameUserSettings.ini`); debugging survives a restart but starts off each launch.
- **Debugging** slides in the **debugging console**, a translucent box on the left of the screen (`UI/DebugConsole`), during a match and on the result screen. Press **/** or click the box to type, **Enter** to run. It takes the same commands as Unreal's console (listed under **Console commands** below); `help` lists ours, **Up/Down** bring back earlier ones. While you type, the hero gets no keys: **Escape**, Enter on an empty line or a click on the game gives them back. You can't type while the escape menu is open. Keyboard player only (in split-screen, Player 1). Size, font and colours are at the top of `DebugConsole.cpp`.
- In the editor, Escape normally stops playing. During a match that shortcut becomes **Shift + Escape**, and it is put back when the match or the play session ends.
- Darkness, fade, colours and volume step: **HUD > Escape Menu** (`UI/EscapeMenu`). Pictures without playing: `Tools/TitleScreen/preview.py` with the environment variable `PREVIEW_ONLY=escape`.

**Mouse cursor:** a dark blade with a cyan-to-violet neon edge and a glowing keyhole, used in the menus and in top-down play. In top-down it turns **red** over an enemy hero, minion or structure you can attack right now (not over a tower that is still protected by one in front of it): `UTopDownControls::IsCursorOnEnemy`. `Tools/Cursor/make_cursor.py` draws it (size, shape and colours are at the top; a picture lands in `Saved/CursorPreview.png`) into `Content/Slate/Cursors`, a folder Unreal always packages. `Config/DefaultEngine.ini` > `[/Script/Engine.UserInterfaceSettings]` assigns it; restart the editor after changing it.

**Night lighting:** garden_lane is lit by a blue moon with a fixed exposure. `Tools/NightLane/relight.py` holds the values (`night`, and `day` = how it was before), renders them to `Saved/NightLane` and can write either into the map (see the top of the file).

**Tower popup:** when a tower falls, its diamond slams in under the top bar and breaks in two: **YOUR TOWER HAS FALLEN** in blue for your own, **ENEMY TOWER DESTROYED** in red for the enemy's, with how many towers that team has left (CORE EXPOSED after the last). In split-screen each half shows its own colour. Several at once play one after another. Texts, colours, length and height: **HUD > Tower Popup** (`UI/TowerAnnouncement`). Any code can listen to `AStructure::OnStructureDestroyed`. Test it with `DestroyTower Red` / `DestroyTower Blue`.

**Respawn screen:** while your hero is dead your screen darkens and a band shows the hero's portrait, **YOU DIED** and the seconds until you respawn (5 s the first time, 0.5 s more with every death, 10 s at most: **Min Respawn Time** / **Respawn Time Per Death** / **Max Respawn Time** on the game mode). It uses the same colour per hero as the hero select cards (**Hero Accent Colours**), and the ring around the portrait fills until you are back. In split-screen only the dead player's half shows it. Sizes, position and darkness: **HUD > Respawn Screen** (`AMobaPrototypeHUD::DrawRespawnScreen`).

**Winning:** destroy the enemy team's core. When a core dies the match ends: everyone freezes, gold and respawns stop, and each player's screen shows **VICTORY** (gold) or **DEFEAT** (red) with their hero, kills, deaths, level and the match time. **PLAY AGAIN** (click it, Enter / Space, or A on the gamepad; either player) starts a new match with hero select; otherwise the level reloads by itself after 15 seconds (change **Restart Delay** in a Blueprint child of `MobaGameMode`; 0 = wait for PLAY AGAIN). Colours, darkness and sparks: **HUD > Match Result** (`AMobaPrototypeHUD::DrawMatchResult`). **Top bar:** a big bold countdown from 10:00 (HUD **Match Duration**; it turns red in the last minute and stops at 0:00 without ending the match), "Next wave: N" seconds under it (read from the level's `MinionWaveSpawner`), and a diamond per structure on each side: your team on the left in blue, the enemy on the right in red, small diamonds for towers (front tower nearest the clock) and a big outlined diamond for the core, faded once destroyed. Tweak under **HUD > Top Bar**. The cores are in now (see Tower rules above); `DestroyCore Red` still works as a shortcut.

**Console commands** (press `` ` `` in game, or use the debugging console from the escape menu):

- `SwitchControls`: swap between top-down and third-person live, to compare them
- `DamageSelf 200`: test health and armor (at 0 HP the hero dies and disappears)
- `SetHeroLevel 10`: jump to a level (hero, XP and the HUD's level badge), e.g. to test stat growth
- `GiveGold 1000`, `GiveXP 500`: test the economy
- `PickHero Tank` (or `Fighter`, `Mage`, `Assassin`): swap your hero on the spot, keeping level, gold and items. `PickHeroP2 Mage` swaps Player 2's hero. Handy for showing every hero in the demo. `BP_MobaGameMode` > **Hero Classes** points every hero (Tank, Fighter, Mage, Assassin) at its animated `BP_` hero.
- `EnemyHero Mage` (or `Tank`, `Fighter`, `Assassin`, `Random`): choose the bot's hero, before or during a match
- `DestroyCore Red` (or `Blue`): end the match as if that team's core died
- `DestroyTower Red` / `DestroyTower Blue`: destroy that team's front tower
- `WinMatch` / `LoseMatch`: end the match right away to see the VICTORY / DEFEAT screen (works at any moment, hero select included)
- `RestartMatch`: reload the level for a new match
- `PressPlay`: leave the title screen (same as Enter)
- `SkipHeroSelect`: lock in the highlighted hero and start the match (same as Enter on the hero select screen). Typed into the editor's **Cmd** box while playing, it lets Claude/MCP start a match without a keyboard in the game window
- `ToggleSplitScreen`: on the hero select screen, switch between the bot and split-screen (same as **Tab**)

**Split-screen or bot:** on the hero select screen, Player 1 picks **VS BOT** or **SPLIT SCREEN** with the switch under the cards (click it, or press **Tab**). It starts on the bot, and `RestartMatch` keeps the last choice.
- Split-screen needs a gamepad for Player 2 (keyboard + mouse is always Player 1). Both players must lock in before the match starts; if Player 1 is stuck waiting, switching back to **VS BOT** starts the match.
- To start in split-screen every time, tick **Spawn Second Local Player** in `Content/Game/BP_MobaGameMode` > **Class Defaults** > **Match**. In code: `AMobaGameMode::SetSplitScreen`.
- Player 2 starts at the Red base, and their ability icons show the gamepad buttons (X, Y, B, RB). On a narrow half screen the health bars and the gold panel move above the ability bar.

Unreal only reads Xbox-style controllers. For a **PS4/PS5 controller**, run **DS4Windows** (Ryochan7 version, installs the ViGEmBus driver) or launch the editor through Steam with PlayStation Controller Support on. PS5 buttons: ✕ = A (attack / lock in), ■ ▲ ● = X Y B (abilities), R1 = ultimate, R2 = attack, hold L1 + ability button = learn, Create = shop (in it: ✕ buy / equip, ■ sell, ● close), D-pad = shop / hero select.

To change the default scheme, make a Blueprint child of `MobaPlayerController` and change **Default Control Scheme**, or change it in the constructor in `MobaPlayerController.cpp`.

## Sound effects

Every ability, basic attack, hit, death, tower shot, menu action and popup has a sound: 83 moments, 111 short files in `Content/Audio/SFX/Waves`.

**Change one:** open `Content/Audio/SFX/DA_SfxBank`, expand **Entries** and find the moment. **Volume** is how loud it is, **Sounds** is which file(s) play; there are also **Variation**, **Min Gap** (skips repeats), **Max Voices**, **Reach** and **Music Level / Music Hold** (how far and how long the music drops for a big moment). Save; it works on the next Play.

**Change all:** `Config/DefaultGame.ini`: `Volume` under `[/Script/Alleylock.SfxSubsystem]`, against `Volume` under `[/Script/Alleylock.MusicSubsystem]` (0.45 since the effects came in; it was 0.7). Restart the editor afterwards. The escape menu's volume and mute cover both.

**Distance:** `ATT_Sfx_Near` (full level up to 9 m from a player's hero, silent at 28 m) and `ATT_Sfx_Far` (18 m / 63 m). It is measured from the hero, not the camera. In split-screen a sound plays once, for the closer player. Two results at once would clash on one pair of speakers, so split-screen always plays the good-news version (Victory, tower destroyed, hero slain).

**In code:** `USfxSubsystem::Play(this, ESfx::X)` for menus, `Play(this, ESfx::X, Location)` for the world. A new moment = a name in `ESfx` (`Audio/SfxBank.h`) plus an entry in the bank. Which sound an ability uses is on the ability: **Ability > Sounds** in the hero Blueprint.

**Timing:** hits sound from the code that deals the damage, so attack speed and cancelled swings are covered. A melee swing starts **Swing Sound Lead** (0.08 s) before its hit. These files are made to fit a duration; if you change the number, change the sound too:

| Sound | Fits |
|---|---|
| CleaveWindup, StaticCharge, SlamWindup, HellrendCharge, StormCharge, QuakeWindup | the ability's **Delay**: 0.62, 0.6, 0.75, 0.8, 1, 1 s |
| ArcBoltCharge | the bolt leaving at 0.33 s (**Release Point** 0.3 of `AM_Mage_Q_Float`) |
| HellrendBurn | the fire wall: 0.28 s race + **Burn Time** 2.5 s + 0.5 s fade |
| TitleEnter / LogoSlam / TowerFallen, TowerLost | the lock's click at 0.55 s / the logo's hit at 0.12 s / the crack at 0.28 s |

**Source and licence:** all of them are synthesised by our own script, `Tools/Sfx/make_sounds.js`. No recordings or sound libraries are used, so there is no licence to follow. Notes are from E minor, the key of the music. The set is meant to be **heavy and dark** (low notes, iron, stone and sub; no bells or glass sparkle): `boom()` is the weight behind a hit, `clunk()` the menu knocks (noise, so no notes: menus should not sound like a piano), `slash()` a sharp blade cut (the Fighter's ultimate), and `beef()` in `dsp.js` is the last step on every sound (`low`/`gain` = deep part, `knock` = mid punch, `top` = brightness, `sat` = thickness). To make them again (editor closed; **this overwrites changes made by hand in the bank**):

```powershell
node Tools/Sfx/make_sounds.js C:/Temp/sfx
```
```powershell
& "C:/Users/rayya/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/Alleylock.uproject" -run=pythonscript -script="$PWD/Tools/Sfx/import_sounds.py C:/Temp/sfx" -unattended
```

## Source layout

```
Source/Alleylock/
  Core/          MobaTypes.h (enums, FStatusEffect), StatBlock.h (FStatBlock), MobaQuery.h (targeting templates)
  Combat/        Damageable (IDamageable, shared), HealthComponent, StatusComponent, Projectile
  Abilities/     Ability (abstract), ProjectileAbility, DashAbility, AreaAbility, StatusAbility, BladeFlurryAbility (Fighter R), ThunderstormAbility (Mage R), HellrendAbility (Assassin R) and EarthshatterAbility (Tank R), both extending AreaAbility
  Characters/    MobaCharacter (abstract), Hero (abstract)
    Heroes/      Tank, Fighter, Mage, Assassin
    Minions/     (Rayyan) AMinion (abstract), ASmallMinion, ABigMinion, AMinionAIController, AMinionWaveSpawner, AMinionProjectile
      Camps/     ANeutralCamp (abstract), ASmallCamp, AMediumCamp, ALargeCamp, ACampMinionAIController
  Structures/    (Rayyan) AStructure, ATower, ACore
  Audio/         MusicSubsystem (background music), SfxSubsystem (plays sound effects), SfxBank (the list of them)
  Stealth/       BushVolume (a patch of tall grass), StealthSubsystem (who can see whom)
  Controls/      ControlScheme (abstract), TopDownControls, ThirdPersonControls
  Player/        MobaPlayerController (also opens the shop), MobaPlayerState (gold, XP, level, K/D, inventory), HeroBotController (bot opponent)
    Bot/         BotGoal (abstract), BotGoals (what the bot can be busy with), BotSituation (what it sees)
  Navigation/    DangerArea (marks tower rings and camps on the nav mesh; the bot's path filter)
  Shop/          ShopItem (FShopItem, EItemRarity, EShopResult), ItemCatalogue (the 25 items), InventoryComponent (5 loadout slots + owned items)
  Tests/         ShopTest and BotTest (automation tests of the item shop and the bot)
  Game/          MobaGameMode (rules), MobaGameState (match phase, winner, clock), GameSettingsSubsystem (volume, mute, debugging)
  UI/            MobaPrototypeHUD (temporary, replaced by Rayyan's widgets), NeonPainter (abstract) -> TitleScreen, MatchCountdown, TowerAnnouncement, EscapeMenu, ShopMenu; DebugConsole (Slate widget)
  Animation/     (Rayyan) HeroAnimInstance, AnimNotify_HeroEffect, AnimNotify_TeamEffect (effects timed to montages)
  VFX/           (Rayyan) TeamVisibleEffect (an effect that looks different to each team), FadingMeshEffect (abstract) -> FlurrySlashEffect / FlurryRingEffect (Fighter R), RockEruption (Tank Q and R), LightningStrike (Mage R: lightning bolts built as real geometry), AimPreviewSubsystem (hold-to-aim preview on the floor), UltimateBlackoutSubsystem + UltimateBlackoutCameraModifier (the caster's screen goes black around their ultimate), ScreenTearCameraModifier (the Fighter's finishing slash tears the caster's screen), HitFlashSubsystem (heroes and minions glow red when they take damage; colour, length and strength under `[/Script/Alleylock.HitFlashSubsystem]` in `Config/DefaultGame.ini`, material `Content/VFX/HitFlash/M_HitFlash`)
```

**Credits:** the skull of the old Assassin ultimate Death Mark (no longer used in the game) (`Assets/assasin/vfx/T_DeathMark_Skull.png`) is "Skull and crossbones" by Lorc, from [game-icons.net](https://game-icons.net), under [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/).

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
