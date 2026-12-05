# Hero models and animations (for Rayyan)

The gameplay code is finished enough that animations only need to be *plugged in*: no gameplay code has to change.

## 1. Pick 4 Paragon heroes (Fab, free)

One per class, chosen for looks and the animations they come with. Suggestions:

| Our class | Paragon hero | Why |
|---|---|---|
| Tank | **Grux** or **Steel** | big, heavy melee |
| Fighter | **Kwang** or **Greystone** | sword duelist |
| Mage | **Gideon** or **Lt. Belica** | casters with ranged attacks |
| Assassin | **Shinbi** or **Kallari** | fast melee |

Each pack is several GB. Add each pack to a **separate throwaway project**, then use **right-click > Asset Actions > Migrate** to copy *only* the skeletal mesh, its materials and the animations we use into `Content/Heroes/<Class>/`. Don't commit whole packs: GitHub's free Git LFS quota is about 1 GB.

## 2. Animations needed per hero

| Animation | Type | Used for |
|---|---|---|
| Idle / Jog | Blend Space 1D on `Speed` | walking around |
| Basic attack | Anim **Montage** | `BasicAttackMontage` |
| Q, W, E | 3 Anim **Montages** | `AbilityMontages[0..2]` |
| Death | Anim **Montage** (optional) | `DeathMontage`: body stays down until respawn |
| Stunned | loop (optional) | when `IsStunned()` |

Make a montage from an animation: right-click the animation > **Create > Create AnimMontage**. Montages must use the **DefaultSlot** (that's the default).

## 3. The C++ animation base class (`UHeroAnimInstance`, yours)

Create it as a C++ class deriving from `UAnimInstance` in `Source/Alleylock/Animation/`. In `NativeUpdateAnimation` read from the hero:

```cpp
const AHero* Hero = Cast<AHero>(TryGetPawnOwner());
Speed      = Hero->GetVelocity().Size2D();
bIsDead    = !Hero->IsAlive();
bIsStunned = Hero->IsStunned();
```

Expose `Speed`, `bIsDead`, `bIsStunned` as `UPROPERTY(BlueprintReadOnly)`. Then each hero's Animation Blueprint uses `UHeroAnimInstance` as its parent class. Its AnimGraph is: State machine (Idle/Jog blend space) -> **Slot 'DefaultSlot'** -> Output Pose. The Slot node is what lets montages play.

## 4. Hook it up (Blueprint child per hero)

1. Content Browser > right-click > **Blueprint Class** > pick `Fighter` (etc.). Name it `BP_Fighter`.
2. Select the **Mesh** component: set the Skeletal Mesh and the Anim Class (the hero's Animation Blueprint).
   The mesh is already offset -96 down and rotated -90 to fit the capsule; adjust if a model floats or faces sideways.
3. In Class Defaults, under **Hero > Animation**, set `BasicAttackMontage`, add 3 entries to `AbilityMontages`, and optionally `DeathMontage`.
4. In the game mode Blueprint, set **Player 1 Hero / Player 2 Hero** to the `BP_` classes.

The grey placeholder cylinder hides itself automatically once a skeletal mesh is set.

## Notes

- Damage currently lands when the attack starts, not on the animation's hit frame. Fine for the demo; if it looks off, shorten the wind-up of the montage.
- Ability effects (Niagara) can be added later the same way: a property per ability. Ask Hassan when you get there.
