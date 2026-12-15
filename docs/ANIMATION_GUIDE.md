# Hero models and animations (for Rayyan)

The gameplay code is ready for models and animations: they only need to be *plugged in* in the editor. No gameplay code has to change.

## 1. Where the models come from: Meshy, on the UE5 mannequin skeleton

Our heroes are made with **Meshy AI** and exported **rigged to the UE5 mannequin skeleton** (the export option "animated_ue5_mannequin"). That means:

- Every hero has the same bone names as Unreal's own mannequin (Manny/Quinn), so any animation made for the UE5 mannequin works on them: Meshy's library, Fab packs, Epic's samples.
- No Paragon packs and no retargeting are needed in the normal case.

| Our class | Model | Source files in the repo | Status |
|---|---|---|---|
| Fighter | Cyber Ninja, with a katana | `Assets/fighter/model/` (`cyber_ninja.fbx` + 4 textures), `Assets/fighter/katana/` (`Katana D.fbx` + 4 textures) | **done**: imported and animated (see section 7). Katana not attached yet |
| Assassin | | | to do |
| Mage | Storm Technomancer (see section 6) | | to do |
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

**Running lean:** the class also tilts the whole mesh forward while the hero runs (up to `Max Lean Angle`, default 8 degrees) and slightly back when backpedalling in third-person. It eases in and out, and turns off while dead or stunned. It's done in C++ by rotating the mesh, so there's nothing to add to the AnimGraph. To tune it per hero, open that hero's `ABP_`, click **Class Defaults** in the toolbar, and change **Hero > Animation > Lean > Max Lean Angle** (0 turns it off) or **Lean Interp Speed**. The current angle is also readable as `Lean Angle`. The Fighter has it off (`ABP_Fighter` Max Lean Angle = 0): its retargeted run already reads as a sprint.

If all heroes share `SK_Mannequin`, one Animation Blueprint can be reused; only the montages differ per hero.

## 5. Hook it up (Blueprint child per hero)

1. Content Browser > right-click > **Blueprint Class** > pick `Fighter` (etc.). Name it `BP_Fighter`.
2. Select the **Mesh** component: set the Skeletal Mesh and the Anim Class (the hero's Animation Blueprint).
   The mesh is already offset -96 down and rotated -90 to fit the capsule (right for UE5-mannequin rigs). If a Meshy model floats, sinks or faces sideways, fix **Location Z** / **Rotation Z** on the Mesh component in the Blueprint.
3. In Class Defaults, under **Hero > Animation**, set `BasicAttackMontage`, add 4 entries to `AbilityMontages` (Q, W, E, R), and optionally `DeathMontage`.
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
| W | Cleave | `AM_Fighter_W` | Sweeping_Kick | 2x |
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
| `ABP_Assassin` | parent `HeroAnimInstance`. Same graph as `ABP_Fighter`: **Blend Poses by bool** on `Is Moving` (True = `Run/Run_Forward_Assassin`, False = `crimson_sentinelAlert`, 0.2 s blend) -> Slot 'DefaultSlot' -> Output Pose |
| `BP_Assassin` | child of `Assassin`; Mesh = `crimson_sentinel` (Z -96, yaw -90), Anim Class = `ABP_Assassin` |

`BP_MobaGameMode` > **Hero Classes** > Assassin = `BP_Assassin`, so picking the Assassin at hero select (or `PickHero Assassin`) spawns the model.

| Slot | Ability | Montage | Animation | Play rate |
|---|---|---|---|---|
| Basic attack | | `AM_Assassin_Attack` | Axe_Spin_Attack | 2.5x (1 s) |
| Q | Shadow Strike | `AM_Assassin_Q` | `Dash/Dash_Forward_Assassin` (Epic's dash, retargeted) | 2.5x |
| W | Venom | `AM_Assassin_W` | Backflip_inplace | 2x |
| E | Smoke Veil | `AM_Assassin_E` | Charged_Ground_Slam | 2.5x |
| R | Death Mark | `AM_Assassin_R` | Charged_Slash | 2x |
| Death | | none | the pack has no death animation, so the body vanishes on death like before |

Run: `Run/Run_Forward_Assassin` is Epic's mannequin run (`Fighter/Run/MM_Run_Fwd`), retargeted with `Retarget/RTG_Mannequin_to_Assassin` (IK rigs `Fighter/Retarget/IK_Mannequin` -> `Retarget/IK_Assassin`) and fixed the same way as the Fighter's (bone translation and scale reset to the bind pose, rotations kept). Meshy's own `crimson_sentinelRunning` and `Walking` are still in the folder.

VFX: none yet. `BP_Assassin` has **Hero > Basic Attack > Sword Wave > Sword Wave** turned off (that wave is the Fighter's effect), and its abilities have no Cast/Impact Effect. The Assassin's own effects are still to be made: set them in `BP_Assassin` > Class Defaults > **Hero > Abilities** (Cast Effect / Impact Effect per ability).

If the basic attack's damage feels early or late compared to the spin, change **Hero > Basic Attack > Melee Hit Point** in `BP_Assassin` (0.4 now, same as the Fighter).

## Notes

- Damage currently lands when the attack starts, not on the animation's hit frame. Fine for the demo; if it looks off, shorten the wind-up of the montage.
- Ability effects (Niagara) can be added later the same way: a property per ability. Ask Hassan when you get there.
