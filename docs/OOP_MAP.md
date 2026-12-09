# Where each OOP concept lives

For the report and the viva. Updated as features land.

| Concept | Where | Notes |
|---|---|---|
| Classes and objects | everywhere | every hero, scheme and component is an object of our classes |
| Encapsulation | `UHealthComponent` (`CurrentHealth` private, changed only by `ApplyDamage` / `Heal`), `AHero` (`CurrentMana` via `TrySpendMana`, `Level` via `SetLevel`), `AMobaCharacter` (`Team` via `SetTeam`), `UStatusComponent` (effect list private; only `IsStunned()`, `GetShield()`... are public), `UAbility` (cooldown timer private), `AMobaPlayerState` (`Gold` only via `AddGold` / `SpendGold`, which refuses to go negative; XP only via `AddExperience`, which handles level-ups), `UInventoryComponent` (item list private; `AddItem` refuses when 6 slots are full), `AMobaGameState` (match phase and winner private, no public setter) | rules like "health never below 0" and "can't spend mana you don't have" are enforced in one place |
| Inheritance | `AMobaCharacter -> AHero -> ATank/AFighter/AMage/AAssassin`; `UAbility -> UProjectileAbility/UDashAbility/UAreaAbility/UStatusAbility`; `UControlScheme -> UTopDownControls/UThirdPersonControls` | |
| Abstraction | `UCLASS(Abstract)` on `AMobaCharacter`, `AHero`, `UAbility`, `UControlScheme`; `PURE_VIRTUAL` methods (`UAbility::Activate`) | Unreal can't have true `= 0` methods on UObject classes (it must construct a default object of every class), so `PURE_VIRTUAL` is its equivalent: it crashes with a clear message if a subclass forgets to override. `IDamageable` is not a UObject, so it uses real `= 0`. |
| Polymorphism | `Ability->TryActivate()` calls the right `Activate()` for each ability type; passives override `ModifyIncomingDamage` (Tank), `OnBasicAttackHit` (Fighter), `OnAbilityHit` (Mage), `ModifyOutgoingDamage` (Assassin); `GetGoldBounty` / `GetXPBounty` are overridden by `AHero` (worth more per level) so the game mode rewards any unit the same way; `DealDamage` is overridden by `AHero` and used by projectiles/DoT without knowing who fired; controller calls `ControlScheme->GetAimTarget()` without knowing the type | |
| Interfaces | `IDamageable` | heroes, minions and towers can all be hit by the same code |
| Composition | `AHero` has `TArray<UAbility*>`; `AMobaCharacter` has a `UHealthComponent` and `UStatusComponent`; `AHero` has camera components; controller has a `UControlScheme`; `AMobaPlayerState` has a `UInventoryComponent` | the inventory lives on the player state, not the hero, so items survive death |
| Constructors | each hero constructor sets `HeroClass`, `BaseStats`, `GrowthPerLevel` and builds its 3 abilities; `AHero()` creates components | |
| Operator overloading | `FStatBlock::operator+`, `operator*`, `operator+=` | `BaseStats + GrowthPerLevel * (Level - 1) + ItemStats` in `AHero::RecalculateStats`; `Total += Item.Bonus` in `UInventoryComponent::GetTotalBonus` adds up all owned items |
| Templates | `MobaQuery::FindNearestEnemy<T>()`, `FindEnemiesInRadius<T>()` (`Core/MobaQuery.h`); `AHero::AddAbility<T>()`; `UControlScheme::BindInput<UserClass, FuncType>` | |
| Enums / static members | `ETeam`, `EHeroClass`, `EShopResult` (why a buy/sell failed), `EMatchPhase`; `AHero::MaxLevel`, `IDamageable::GetTeamOf`, `AMobaGameMode::GetTeamForPlayerIndex` | static minion counter (Rayyan) |
| Friend class | `AMobaGameState` declares `friend class AMobaGameMode` | only the game mode can call the private `EndMatch()`, so nothing else can end the game by accident |
| Strategy pattern | `UControlScheme` + subclasses | |
| Template Method pattern | `UAbility::TryActivate` (checks, then virtual `Activate`, then mana + cooldown); `UControlScheme::Activate` calls virtual `CreateMappings` / `BindActions` / `ApplyInputMode` | bonus pattern |
| Observer pattern | `AMobaPlayerState::OnGoldChanged`, `OnExperienceChanged` (for the HUD); `UHealthComponent::OnHealthChanged`, `OnDeath`; `UStatusComponent::OnStatusesChanged` (character refreshes its speed); `UInventoryComponent::OnInventoryChanged` (player state pushes item stats to the hero); `AMobaGameState::OnMatchEnded` (UI, minions and towers can react to the win) | |
| State / Factory | minion AI, `AMinionSpawner` | Rayyan, week 3 |
