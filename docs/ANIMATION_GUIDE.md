# Hero models and animations (for Rayyan)

The gameplay code is ready for models and animations: they only need to be *plugged in* in the editor. No gameplay code has to change.

## 1. Where the models come from: Meshy, on the UE5 mannequin skeleton

Our heroes are made with **Meshy AI** and exported **rigged to the UE5 mannequin skeleton** (the export option "animated_ue5_mannequin"). That means:

- Every hero has the same bone names as Unreal's own mannequin (Manny/Quinn), so any animation made for the UE5 mannequin works on them: Meshy's library, Fab packs, Epic's samples.
- No Paragon packs and no retargeting are needed in the normal case.

| Our class | Model | Source files in the repo | Status |
|---|---|---|---|
| Fighter | Cyber Ninja, with a cyberblade | `Assets/fighter/model/` (`cyber_ninja.fbx` + 4 textures), `Assets/fighter/cyberblade/` (Sketchfab FBX, imported to `Content/Heros/Fighter/CyberBlade/`) | **done**: imported and animated (see section 7). Holds the cyberblade (`CyberBlade` component on the `weapon_r` socket) |
| Assassin | | | to do |
| Mage | Meshy female mage (section 9) | `Assets/mage/mage/` (one FBX with all animations + 4 textures) | **done**: imported and animated (see section 9) |
| Tank | | | to do |

The `Assets/<class>/` folders keep the original downloads (models, animations, weapons). What the game uses are the imported copies under `Content/Heroes/<Class>/`.

## 2. Import a model into Unreal (you do this in the editor)

1. **Get the UE5 mannequin skeleton** if the project doesn't have it yet: Content Browser > **+ Add** > **Add Feature or Content Pack** > **Third Person** > **Add to Project**. This adds `SK_Mannequin` plus walk/run animations we can reuse.
2. In the Content Browser make a folder `Content/Heroes/Fighter` (or `Assassin`, ...).
3. Drag the hero's `.fbx` from `Assets/<class>/...` into that folder. In the import dialog:
   - **Skeleton**: pick `SK_Mannequin`. This lets the hero share animations with the other heroes.
   - Tick **Import Animations** so the animations Meshy baked into the FBX come in too.
   - Click **Import All**.
   - If it fails with a bone/skeleton mismatch, import again with **Skeleton** left empty. The hero then gets its own skeleton and still has all of its own Meshy animations. Only animations from other sources would need retargeting.
4. Drag the 4 `.png` textures into the same folder. Then:
   - Open the `_normal` texture and check **Compression Settings** = `Normalmap`.
   - Open the `_metallic` and `_roughness` textures and **untick sRGB**.
5. Make a material: right-click > **Material**, name it `M_Fighter`, open it, drag the textures in and connect: colour texture > **Base Color**, `_normal` > **Normal**, `_metallic` > **Metallic**, `_roughness` > **Roughness**. Save. Open the skeletal mesh and set its material slot to `M_Fighter`.

> Git LFS quota is about 1 GB. Each hero is roughly 20 MB of source files plus its imported copies. Commit only `Content/Heroes/...` assets that are actually used, and delete unused imported animations before committing.

## 3. Animations needed per hero

| Animation | Type | Used for |
|---|---|---|
| Idle / Jog | Blend Space 1D on `Speed` | walking around |
| Basic attack | Anim **Montage** | `BasicAttackMontage` |
| Q, W, E, R (ultimate) | 4 Anim **Montages** | `AbilityMontages[0..3]` |
| Death | Anim **Montage** (optional) | `DeathMontage`: body stays down until respawn |
| Stunned | loop (optional) | when `IsStunned()` |

Make a montage from an animation: right-click the animation > **Create > Create AnimMontage**. Montages must use the **DefaultSlot** (that's the default).

Animation sources, best first:
1. **Meshy's animation library**: when exporting a rigged model from Meshy you can add animations from its library (idle, run, attacks, spell casts, death). Same skeleton, no extra work.
2. **The Third Person pack** from step 2.1: idle, walk, run, jump on `SK_Mannequin`.
3. **Fab / free packs made for the UE5 mannequin** (see section 6 for spell-casting ones).
4. **Mixamo**: free but uses a different skeleton, so it needs the IK Retargeter. Only use it if nothing above has what you need.

## 4. The C++ animation base class (`UHeroAnimInstance`, yours)

**Done:** `Source/Alleylock/Animation/HeroAnimInstance.h/.cpp`. Each frame, `NativeUpdateAnimation` reads from the hero:

```cpp
const AHero* Hero = Cast<AHero>(TryGetPawnOwner());
Speed      = Hero->GetVelocity().Size2D();
bIsDead    = !Hero->IsAlive();
bIsStunned = Hero->IsStunned();
```

It exposes `Speed`, `bIsMoving`, `bIsDead`, `bIsStunned` as `BlueprintReadOnly`. Each hero's Animation Blueprint uses `HeroAnimInstance` as its parent class. Its AnimGraph is: idle/run locomotion (see section 7) -> **Slot 'DefaultSlot'** -> Output Pose. The Slot node is what lets montages play.

**No running lean:** there used to be a C++ forward tilt of the whole mesh while running. It was removed for all heroes because it made the runs look tilted, so any lean now comes from the run animation itself.

**Idle tilt:** if a hero's idle animation hunches too far forward, open its `ABP_` > **Class Defaults** and set **Idle Tilt Back** (degrees, positive leans back). It only applies while standing still and fades out when the hero moves or plays an attack/ability montage, so runs and abilities look as authored. The Assassin uses 5. For an idle that stands crooked sideways, use **Idle Tilt Side** the same way (degrees, positive leans the model to its own right, negative to its left). Judge it from the top-down camera (60° down, from behind), not in third person: from up there you mostly see the head, shoulders and torso, and any side lean looks about twice as strong, so balance the torso (pelvis to head) against the whole body (feet to head) on screen: with a wide stance, a straight torso still makes the hero look tipped over. **Idle Turn** turns the model about the vertical axis instead (positive = to its right), for an idle that stands turned sideways. Tilt Back and Tilt Side go up to ±60, Turn to ±90. Don't rotate the Mesh component in `BP_` instead: that tilts every animation, not just the idle. Current values: Assassin Tilt Back 5; Tank none (it used 45 to hide a Force Root Lock problem, see section 10). The Mage uses none: her idle is now the upright `Idle/Idle_Mage` (see section 9); Meshy's `storm_mageIdle_6` needed Tilt Back 4 and Tilt Side -1, and still looked tipped over because its feet stand about 13 cm to one side of the body.

If all heroes share `SK_Mannequin`, one Animation Blueprint can be reused; only the montages differ per hero.

## 5. Hook it up (Blueprint child per hero)

1. Content Browser > right-click > **Blueprint Class** > pick `Fighter` (etc.). Name it `BP_Fighter`.
2. Select the **Mesh** component: set the Skeletal Mesh and the Anim Class (the hero's Animation Blueprint).
   The mesh is already offset -96 down and rotated -90 to fit the capsule (right for UE5-mannequin rigs). If a Meshy model floats, sinks or faces sideways, fix **Location Z** / **Rotation Z** on the Mesh component in the Blueprint.
3. In Class Defaults, under **Hero > Animation**, set `BasicAttackMontage`, add 4 entries to `AbilityMontages` (Q, W, E, R), and optionally `DeathMontage` and `AltBasicAttackMontage` (basic attacks then alternate between the two, as the Mage does).
4. In the game mode Blueprint, set **Player 1 Hero / Player 2 Hero** to the `BP_` classes.

The grey placeholder cylinder hides itself automatically once a skeletal mesh is set.

## 6. The Mage

### Look

**Decided: Storm Technomancer.** A long dark hooded coat with glowing cyan circuit lines and metal gauntlets crackling with electricity.

Why: the Mage's kit is electric (**Arc Bolt** lightning skillshot, **Static Field** delayed shock area, **Blink** teleport), and the cyber look matches the Fighter (Cyber Ninja). Cyan also stands apart from the Assassin's crimson, so the two are easy to tell apart from the top-down camera.

Meshy prompt to use (text-to-image, then image-to-3D, as for the Fighter):

> Full body stylized game character, cyberpunk storm mage, long dark hooded coat with glowing cyan circuit patterns, armored gauntlets with blue electric energy, slim build, T-pose, front view, plain background, no weapon

Tips:
- **T-pose, front view, plain background**: the same setup the Fighter was made with, so Meshy's auto-rig works.
- **No staff in the model**: a staff fused into the hand bends badly when rigged. If we want one, make it a separate static mesh and attach it to the `hand_r` socket later.
- Keep blue/cyan for the glow: it reads well from the top-down camera and matches the lightning effects.

### Animations

The Mage is the ranged hero: every attack is a cast, not a swing.

**Decided:** use Meshy's own spell casts (same skeleton, no extra work). Add them in Meshy when exporting the rigged Mage, together with an idle, a run and a death.

| Slot | Ability | Meshy animation (library > Fighting > Casting Spell) |
|---|---|---|
| Basic attack | ranged bolt | a short one-hand **Mage Spell Cast** (under 1 s) |
| Q | Arc Bolt | a forward one-hand thrust cast (another **Mage Spell Cast** variant) |
| W | Static Field | **Charged Spell Cast**: a two-hand charge-up fits the 0.6 s delay before the field hits |
| E | Blink | a very short gesture, or no montage at all (the teleport is instant) |
| R | Thunderstorm (ultimate) | the biggest cast: both arms raised, about 1 s (the strike lands after 1 s) |
| Death | | any death from Meshy's library |
| Idle / Jog | | Meshy's locomotion or the Third Person pack |

Only if Meshy's casts look wrong, try these packs made for the UE5 mannequin:
- **RapaMotion "Mage Samples"**: free on itch.io, about 10 mage/spell-casting animations, UE5 mannequin compatible.
- **Rokoko free magic animations**: free spell-casting mocap with Unreal skeleton exports.
- Paid, if we ever need more: "Spell/Magic Combat Animation V1" on Fab (227 UE5-mannequin spell animations).

## 7. The Fighter (done, use it as the template)

Everything is in `Content/Heros/Fighter/` (note the folder is spelled `Heros`).

| Asset | What it is |
|---|---|
| `cyber_ninja` | skeletal mesh, own skeleton `cyber_ninja_Skeleton` (not `SK_Mannequin`) |
| `BS_Fighter_Move` | Blend Space 1D on `Speed` (idle / walk / sprint). **Not used**: in game it gave a T-pose (see below) |
| `ABP_Fighter` | parent `HeroAnimInstance`. AnimGraph: **Blend Poses by bool** on `Is Moving` (True = Play `Run/Run_Forward_Fighter`, False = Play `Idle_8`, both looping, 0.2 s blend) -> Slot 'DefaultSlot' -> Output Pose |
| `BP_Fighter` | child of `Fighter`; Mesh = `cyber_ninja`, Anim Class = `ABP_Fighter` |

Montages (all on DefaultSlot, set in `BP_Fighter` > Class Defaults > Hero > Animation):

| Slot | Ability | Montage | Animation | Play rate |
|---|---|---|---|---|
| Basic attack | | `AM_Fighter_Attack` | Left_Slash | 2.5x |
| Q | Lunge | `AM_Fighter_Q` | Left_Slash | 2.5x |
| W | Cleave | `AM_Fighter_W` | Sweeping_Kick | 2x (the kick lands at 0.62 s = Cleave's **Delay**; the hero stands still for 0.75 s) |
| E | Battle Cry | `AM_Fighter_E` | Idle_03 | 2x |
| R | Decimate | `AM_Fighter_Dash` | `Dash_Forward_Fighter` (Epic's dash, retargeted) | 2.5x |
| Death | | `AM_Fighter_Death` | Dead | 1x, **Enable Auto Blend Out** off so the body stays down |

(`AM_Fighter_R`, the old Basic_Jump version of R, is still in the folder if you want it back.)

Dashes: `Content/Heros/Fighter/Dash/` has `MM_Dash_Forward/Backward/Left/Right` and a `_Montage` for each, copied from Epic's **MoverExamples** engine plugin (enabled in `Alleylock.uproject`; it also turns on Mover, ChaosMover and CableComponent). They stay on the plugin's `SK_Mannequin` skeleton. **Don't play these `MM_` montages on the Fighter directly.** `cyber_ninja_Skeleton` lists `SK_Mannequin` under **Compatible Skeletons**, but the Meshy rig is built differently: its pelvis is scaled x100, bone offsets are in metres, and the bone axes differ. That makes the mesh stretch into a huge blade mid-animation.

Use a retargeted copy instead. `Content/Heros/Fighter/Retarget/` has IK Rigs for the mannequin (`IK_Mannequin`, from `SKM_Manny_Simple`) and the Fighter (`IK_Fighter`), plus the retargeter `RTG_Mannequin_to_Fighter`. To bring over another mannequin anim:

1. Right-click the anim > **Retarget Animations**.
2. Pick `RTG_Mannequin_to_Fighter` and export into `Dash/`.
3. The retargeter still writes the mannequin's pelvis offset and scale, and the thigh offsets, into the copy. Open the new anim and reset the translation and scale tracks of `pelvis`, `spine_01`, `thigh_l` and `thigh_r` to the bind pose. `Dash_Forward_Fighter` was fixed this way with a Python script: every bone's translation and scale set to `cyber_ninja_Skeleton`'s reference pose, rotations kept.
4. Right-click the anim > **Create > Create AnimMontage** (only for abilities; a looping run goes straight into the ABP's Play node).

Run: `Content/Heros/Fighter/Run/` has `MM_Run_Fwd` (Epic's mannequin run, copied from MoverExamples) and `Run_Forward_Fighter`, its retargeted and fixed copy, made the same way as the dash. `ABP_Fighter` plays it while moving, in place of Meshy's `Lean_Forward_Sprint_inplace` (still in the folder if you want it back: open `ABP_Fighter`, click the run Play node, change **Sequence**). Because the bone translations are reset, the run is in place and has no pelvis bob. If the feet look like they slide, change the Play node's **Play Rate**.

`BP_MobaGameMode` uses `BP_Fighter` for Fighter (Hero Classes) and as Player 1 Hero. The game mode is only used on maps that pick it in **World Settings > GameMode Override** (`protoype` does). On a new or untitled level the plain C++ Fighter spawns with no model.

For the next hero: copy this setup. With a different skeleton you need its own blend space and ABP. The ABP is quick to rebuild: open it, right-click the AnimGraph, add **Blend Poses by bool**, a Play node for the idle and one for the run, a **Get Is Moving** and **Slot 'DefaultSlot'**, and connect them to Output Pose. Use in-place run animations (`_inplace`), or the hero slides.

Why no blend space: the Fighter T-posed while idle and moving even though each clip played fine on its own, which means `BS_Fighter_Move` was outputting the reference pose. If you want walk/run blending later, make a fresh Blend Space 1D in the editor (right-click > Animation > Blend Space 1D), drag the clips onto it by hand, and check its preview animates before using it.

## 8. The Assassin (done, same setup as the Fighter)

Everything is in `Content/Heros/Assassin/`. Source files: `Assets/assasin/` (Meshy "Crimson Shadow Sentinel", one FBX with all animations).

| Asset | What it is |
|---|---|
| `crimson_sentinel` | skeletal mesh, own skeleton `crimson_sentinel_Skeleton`. Material `M_Assassin` (a copy of `M_fighter` using this model's `texture_0*` textures) |
| `ABP_Assassin` | parent `HeroAnimInstance`. Same graph as `ABP_Fighter`: **Blend Poses by bool** on `Is Moving` (True = `Clean/Run_Assassin`, False = `Clean/Idle_Assassin`, 0.2 s blend) -> Slot 'DefaultSlot' -> Output Pose |
| `BP_Assassin` | child of `Assassin`; Mesh = `crimson_sentinel` (Z -96, yaw -90), Anim Class = `ABP_Assassin` |

`BP_MobaGameMode` > **Hero Classes** > Assassin = `BP_Assassin`, so picking the Assassin at hero select (or `PickHero Assassin`) spawns the model.

| Slot | Ability | Montage (in `Clean/`) | Animation | Hit lands |
|---|---|---|---|---|
| Basic attack | | `AM_Assassin_Attack_Spin` and `AM_Assassin_Attack_Slash`, taking turns | Axe_Spin_Attack / Charged_Slash, 0.85 s | 0.34 s (`Melee Hit Point` 0.4) |
| Q | Shadow Strike | `AM_Assassin_Q_Dash`, then `AM_Assassin_Q_Strike` when the dash ends | Epic's dash, then an overhead chop from Charged_Ground_Slam | 0.08 s after arriving (`Arrival Hit Delay`) |
| W | Venom | `AM_Assassin_W_Flip` | rising slash into the backflip, 0.9 s | 0.18 s (`Hit Delay`) |
| E | Smoke Veil | `AM_Assassin_E_Smoke` | drops a smoke bomb, 0.6 s | smoke and speed boost at 0.20 s (`Hit Delay`) |
| R | Hellrend | `Hellrend/AM_Assassin_Hellrend` | `Hellrend/Hellrend_Assassin`: Charged_Ground_Slam retimed (strike at 0.8 s), wrist turned so the katana points up while charging and into the ground on the strike. Made by `Tools/Hellrend/make_animation.py` | 0.8 s (`Delay`) |
| Death | | none | the pack has no death animation, so the body vanishes on death like before | |

**How the clips are made:** the Meshy clips were made for empty hands, so the katana cut through her chest and face. `Tools/AssassinAnims/clips.py` describes each clean clip with numbers: how the source clip is retimed (`keys`) and where the blade points at each moment (`blade`). To change one: close the editor, edit `clips.py`, run `bake.py`, then `setup.py` (each with `UnrealEditor-Cmd.exe Alleylock.uproject -run=pythonscript -script=<full path>`). Hellrend's clip is in there as well. **The grip:** `grip.py` sets where the `Katana` component of `BP_Assassin` sits: in the palm, turned 25 degrees across the hand. If you move or turn it by hand, the blade no longer points where `clips.py` says (`LEAN` in `animlib.py` is that angle). Keep `blade` directions within reach of the forearm: the wrist bends at most 38 degrees towards them, more looks like the sword is floating. The model has no finger bones, so the fingers stay open around the handle. If you move a hit in a clip, change its time in `Assassin.cpp` too, and the effect times in `setup.py`. Idle and run (`Clean/Idle_Assassin`, `Clean/Run_Assassin`) are made the same way and sit in `ABP_Assassin`. The old `AM_Assassin_Attack` / `_Q` / `_W` / `_E` / `_R` are no longer used.

Run: `Run/Run_Forward_Assassin` is Epic's mannequin run (`Fighter/Run/MM_Run_Fwd`), retargeted with `Retarget/RTG_Mannequin_to_Assassin` (IK rigs `Fighter/Retarget/IK_Mannequin` -> `Retarget/IK_Assassin`) and fixed the same way as the Fighter's (bone translation and scale reset to the bind pose, rotations kept). Meshy's own `crimson_sentinelRunning` and `Walking` are still in the folder.

VFX: none yet. `BP_Assassin` has **Hero > Basic Attack > Sword Wave > Sword Wave** turned off (that wave is the Fighter's effect), and its abilities have no Cast/Impact Effect. The Assassin's own effects are still to be made: set them in `BP_Assassin` > Class Defaults > **Hero > Abilities** (Cast Effect / Impact Effect per ability).

If the basic attack's damage feels early or late compared to the spin, change **Hero > Basic Attack > Melee Hit Point** in `BP_Assassin` (0.4 now, same as the Fighter).

## 9. The Mage (done, same setup as the Fighter and Assassin)

Everything is in `Content/Heros/Mage/`. Source files: `Assets/mage/mage/` (Meshy "female warrior", one FBX with all animations, plus its 4 textures).

| Asset | What it is |
|---|---|
| `storm_mage` | skeletal mesh, own skeleton `storm_mage_Skeleton`. Material `M_Mage` (a copy of `M_fighter` using this model's `texture_0*` textures) |
| `ABP_Mage` | parent `HeroAnimInstance`. Same graph as `ABP_Fighter`: **Blend Poses by bool** on `Is Moving` (True = `Float/Float_Move_Mage_60fps`, False = `Float/Float_Idle_Mage_60fps`, 0.3 s blend) -> Slot 'DefaultSlot' -> Output Pose |
| `BP_Mage` | child of `Mage`; Mesh = `storm_mage` (Z -96, yaw -90, **scale 0.9**: the model is 190 cm, the others about 170), Anim Class = `ABP_Mage` |

`BP_MobaGameMode` > **Hero Classes** > Mage = `BP_Mage`, and **Player 2 Hero** (the bot) is `BP_Mage` too.

FBX takes (Meshy spells "spell" as "soell"): `Dead`, `Idle_6`, `Running`, `Walking`, `mage_soell_cast_3`, `mage_soell_cast_4`, `mage_soell_cast_7`, `Angry_Ground_Stomp_2`, `Charged_Ground_Slam`. `Idle_6`, `Running` and `Walking` have **Force Root Lock** on so she stays on the capsule.

| Slot | Ability | Montage | Animation | Play rate |
|---|---|---|---|---|
| Basic attack (1st, 3rd...) | | `Float/AM_Mage_Attack_Float` | Float_Cast4_Mage (from mage_soell_cast_4) | 2.5x (0.88 s) |
| Basic attack (2nd, 4th...) | | `Float/AM_Mage_Attack2_Float` | Float_Cast7_Mage (from mage_soell_cast_7) | 2.5x (1.07 s) |

The Mage's bolt leaves as her hand comes forward (29% of the way through cast 4, 35% through cast 7): `BP_Mage` > **Hero > Basic Attack > Ranged Release Point** (0.31, one value for both; 0 fires the moment the attack starts). She stands still until then.
| Q | Arc Bolt | `Float/AM_Mage_Q_Float` | Float_Cast3_Mage (from mage_soell_cast_3) | 3x (1.1 s); the bolt leaves as both hands thrust out: `BP_Mage` > Abilities > Arc Bolt > **Release Point** 0.3 (`UProjectileAbility`; 0 fires the moment she casts). She stands still until it has left |
| W | Static Field | `Float/AM_Mage_W_Slam` | Charged_Ground_Slam, the same as R | 3x (her hand hits the ground at 0.6 s, with the hit) |
| E | Blink | `Float/AM_Mage_E_Float_60fps` | `Float/Float_Blink_Mage_60fps`, from `Blink/Blink_Mage` (Epic's `MM_Dash_Forward`, retargeted with `Retarget/RTG_Mannequin_to_Mage`, bone translation and scale taken from `Run_Mage`) | 2.5x (0.39 s, 0.2 s blend back to the run); she keeps running during it |
| R | Thunderstorm | `AM_Mage_R` | Charged_Ground_Slam | 1.8x (her hand hits the ground at 1 s, with the lightning) |
| Death | | `AM_Mage_Death` | Dead | 1x, **Enable Auto Blend Out** off so the body stays down |

**Floating:** the Mage hovers about 20 cm off the ground instead of walking. The hover, bob and lean are in the clips in `Content/Heros/Mage/Float/`, not in code, so her capsule, speed and range are unchanged. `Float_Idle_Mage_60fps` and `Float_Move_Mage_60fps` are `Idle_Mage` with new leg poses, at 60 fps; she leans 30° forward while moving and 6° while still (`lean` in the script below). The `Float_Cast*` and `Float_Blink` clips keep the original upper body and hips, with floating legs that turn with the hips. W, R and death use ordinary full-body clips, so she drops to the ground for them.

To change the hover height or pose, edit `Tools/MageFloat/floatlib.py` and, with the editor closed, run `bake_loops.py` and `bake_casts.py` with `UnrealEditor-Cmd.exe Alleylock.uproject -run=pythonscript -script="<full path>"`. To go back to running, point the two Play nodes in `ABP_Mage` at `Run/Run_Mage_Grounded` and `Idle/Idle_Mage`, and set the `AM_Mage_*` montages without `_Float`, `_Slam` or `_60fps` in `BP_Mage`. Those older assets are all still there.

Run: `Run/Run_Mage` is `M_Relaxed_Run_Loop_F` from Epic's **Game Animation Sample** project (UEFN mannequin), retargeted with `Retarget/RTG_UEFN_to_Mage` (IK rigs `/Game/Characters/UEFN_Mannequin/Rigs/IK_UEFN_Mannequin` -> `Retarget/IK_Mage`, a copy of `IK_Assassin` on `storm_mage`) and made to play in place: every bone's translation and scale is reset to the bind pose and rotations are kept, like the Fighter's run, except the pelvis height. That follows the source run (scaled by 1.19, her height over the mannequin's) and is shifted so her feet touch the floor; resetting it to the bind pose like the Fighter's left her running about 7 cm in the air. Root motion is off. Idle: `Idle/Idle_Mage` is the Sample's `M_Relaxed_Stand_Idle_Loop`, done the same way (feet on the floor, upright, centred under her body). How `RTG_UEFN_to_Mage` is set up, and why:
- It started as a copy of `RTG_Mannequin_to_Assassin`, whose target retarget pose had offsets tuned for the Assassin's body (about 35° on each calf, 19° on each thigh, plus spine and forearms). On the mage those made the legs swing nearly straight, so they were all cleared.
- The **Run IK Rig** op is off. With the Meshy rig (pelvis scaled x100) the raw retarget puts the pelvis on the floor, so the leg IK straightened the knees to reach the feet. With only the FK chains, her knee bend follows the source run within a few degrees.
- The only pose offsets left widen the arms: `upperarm_l` +15° and `upperarm_r` -18° (pitch). Her body is wider than the mannequin's, and without them her forearms swing through her torso. With them her hands stay about as far from her body as in Meshy's own run. To change them, use the retargeter's **Edit Pose** mode, then retarget again and redo the in-place fix.

`/Game/Characters/UEFN_Mannequin/` holds only what the retarget needs (the source run and idle, `SK_`/`SKM_UEFN_Mannequin`, `IK_UEFN_Mannequin`); its materials were left behind, so the mannequin shows the default material. To bring over another Sample anim, copy its `.uasset` into the same path under `Content/Characters/UEFN_Mannequin/` and retarget it with `RTG_UEFN_to_Mage`. Meshy's `storm_mageRunning` and `storm_mageIdle_6` are still in the folder: to get one back, open `ABP_Mage`, click the run or idle Play node, change **Sequence** (Meshy's idle also needs the Idle Tilt values from above). If the feet slide, change that node's **Play Rate**.

Alternating basic attack: `AHero` has an optional **Hero > Animation > Alt Basic Attack Montage**. When it is set, basic attacks take turns between `BasicAttackMontage` and it (`AHero::PlayBasicAttackSwing`). `BP_Mage` sets it to `AM_Mage_Attack2`; the Fighter and Assassin leave it empty and are unchanged.

Timing: W and R spawn their effect together with the damage, **Delay** seconds after the cast (W 0.6, R 1.0), so the montage **Rate Scale** is set to make the pose land at that moment. If you change one, change the other. **Cast Lock Duration** (Q 0.55, W 0.8, R 1.2) keeps her planted until the pose is over, and each montage's **Blend Out Trigger Time** starts the blend back to idle or running at about that point.

VFX: `Content/Heros/Mage/VFX/` (orb, Arc Bolt, Static Field); Thunderstorm's lightning is C++ (`VFX/LightningStrike`). No notifies.

## 10. The Tank (done, Mixamo model instead of Meshy)

Everything is in `Content/Heros/Tank/`. Source files: `Assets/tank/` (Mixamo "Mutant", one FBX per animation, each with the mesh and its two textures embedded).

| Asset | What it is |
|---|---|
| `mutant` | skeletal mesh (imported from `Run.fbx`), own skeleton `mutant_Skeleton` (Mixamo bones, no root bone). Material `mutant_M` is the importer's instance with `Mutant_diffuse` / `Mutant_normal` |
| `Tank_Run`, `Tank_Taunt`, `Tank_SwordShieldJump`, `Tank_Flex`, `Tank_GreatSwordSlash`, `Tank_Dying` | one take per FBX, imported as animation only onto `mutant_Skeleton` |
| `ABP_Tank` | parent `HeroAnimInstance`. Same graph as `ABP_Mage`: **Blend Poses by bool** on `Is Moving` (True = `Tank_Run`, False = `Tank_Taunt`, 0.2 s blend) -> Slot 'DefaultSlot' -> Output Pose |
| `BP_Tank` | child of `Tank`; Mesh = `mutant` (Z -96, yaw -90, **scale 1.3**: the model is about 130 cm and hunched, this makes it the bulkiest hero), Anim Class = `ABP_Tank` |

`BP_MobaGameMode` > **Hero Classes** > Tank = `BP_Tank`.

Mixamo takes move the Hips forward (there is no root bone to lock). `Tank_Run` and `Tank_SwordShieldJump` had their Hips X/Y pinned to the reference pose so the Tank stays on its capsule; the jump keeps its height. **Keep Force Root Lock off on every Tank animation.** With no root bone it locks the *Hips*, and this skeleton's reference pose is a crouched mid-run frame, so it bends the whole body forward and lifts the feet off the ground.

| Slot | Ability | Montage | Animation | Play rate |
|---|---|---|---|---|
| Idle | | (AnimBP) | Taunt | 1x, loops |
| Run | | (AnimBP) | Run | 0.88x, loops (feet match 480 move speed) |
| Basic attack | | `AM_Tank_Attack` | Great Sword Slash | 1.5x (0.85 s); `BP_Tank` > **Melee Hit Point** 0.52, when the fists come down |
| Q | Seismic Slam | `AM_Tank_Q` | Sword And Shield Jump | 1x (0.83 s) |
| W | Iron Skin | `AM_Tank_W` | Mutant Flexing Muscles | 3x, **Blend Out Trigger Time** 0.49 so it starts blending out after about 1.1 s |
| E | Grapple Bolt | none yet (`AbilityMontages[2]` left empty) | | |
| R | Earthshatter | `AM_Tank_R` | Sword And Shield Jump | 0.75x (1.1 s, slower and heavier than Q) |
| Death | | `AM_Tank_Death` | Dying | 1.5x (2.9 s), **Enable Auto Blend Out** off so the body stays down |

Ability timing follows the animations. It is set in `BP_Tank` on the ability components, not in `Tank.cpp` (so the C++ defaults are different): Q **Delay** 0.75 s and **Cast Lock Duration** 0.8 s; R 1.0 s and 1.1 s (damage lands with the feet); W lock 1.2 s. If you change a montage's play rate, change these too.

To give E an animation later: download one more Mixamo take for the Mutant, import it as animation only with Skeleton = `mutant_Skeleton`, make a montage from it, and set `BP_Tank` > **Ability Montages** [2].

VFX: rocks burst out of the ground on Q and R. `BP_TankRock` (`Content/Heros/Tank/Rock/`, child of `ARockEruption`) sets the mesh, height, lean and rise / hold / sink times. On the ability components in `BP_Tank`: Q has **Line** on (**Line Length** 700, **Line Width** 200, **Line Steps** 6 = six rocks, **Line Step Interval** 0.05 s), and each rock hits the enemies around it; turn **Line** off to get the old circle back. R (`UEarthshatterAbility`) raises three rings at **Ring Distances** 250 / 450 / 650, **Ring Interval** 0.4 s apart, with rocks growing from **First Ring Rock Size** to **Last Ring Rock Size** x **Rock Scale** 1.3 and **Rock Spacing** setting how many; it ignores **Ring Rock Count** and **Ring Radius Share**. The mesh is only the stone from `Assets/tank/crystal-stone-rock` (its ground plane is left out) with the textures shrunk from 4K to 1K. `BP_Tank` has **Hero > Basic Attack > Sword Wave > Sword Wave** turned off (it punches, and the wave is the Fighter's effect), so its basic attack only hits the target in melee range.

## Notes

- Melee swings land at **Melee Hit Point** and ranged shots leave at **Ranged Release Point** (both fractions of the basic attack montage).
- Ability effects (Niagara) can be added later the same way: a property per ability. Ask Hassan when you get there.
