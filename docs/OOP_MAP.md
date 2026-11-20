# Where each OOP concept lives

For the report and the viva. Updated as features land.

| Concept | Where | Notes |
|---|---|---|
| Classes and objects | everywhere | every hero, scheme and component is an object of our classes |
| Encapsulation | `UHealthComponent` (`CurrentHealth` private, changed only by `ApplyDamage` / `Heal`), `AHero` (`CurrentMana` via `TrySpendMana`, `Level` via `SetLevel`), `AMobaCharacter` (`Team` via `SetTeam`) | rules like "health never below 0" and "can't spend mana you don't have" are enforced in one place |
| Inheritance | `AMobaCharacter -> AHero -> ATank/AFighter/AMage/AAssassin`; `UControlScheme -> UTopDownControls/UThirdPersonControls` | |
| Abstraction | `UCLASS(Abstract)` on `AMobaCharacter`, `AHero`, `UControlScheme`; `PURE_VIRTUAL` methods | Unreal can't have true `= 0` methods on UObject classes (it must construct a default object of every class), so `PURE_VIRTUAL` is its equivalent: it crashes with a clear message if a subclass forgets to override. `IDamageable` is not a UObject, so it uses real `= 0`. |
| Polymorphism | `ModifyIncomingDamage`, `HandleDeath`, `OnTeamChanged` (virtual hooks); controller calls `ControlScheme->GetAimTarget()` without knowing the type | |
| Interfaces | `IDamageable` | heroes, minions and towers can all be hit by the same code |
| Composition | `AMobaCharacter` has a `UHealthComponent`; `AHero` has camera components; controller has a `UControlScheme` | |
| Constructors | each hero constructor sets `HeroClass`, `BaseStats`, `GrowthPerLevel`; `AHero()` creates components | |
| Operator overloading | `FStatBlock::operator+`, `operator*`, `operator+=` | `BaseStats + GrowthPerLevel * (Level - 1) + ItemStats` in `AHero::RecalculateStats` |
| Templates | `UControlScheme::BindInput<UserClass, FuncType>` | `FindNearest<T>()` planned for targeting |
| Enums / static members | `ETeam`, `EHeroClass`; `AHero::MaxLevel`, `IDamageable::GetTeamOf`, `AMobaGameMode::GetTeamForPlayerIndex` | static minion counter (Rayyan) |
| Strategy pattern | `UControlScheme` + subclasses | |
| Template Method pattern | `UControlScheme::Activate` calls virtual `CreateMappings` / `BindActions` / `ApplyInputMode` | bonus pattern |
| Observer pattern | `UHealthComponent::OnHealthChanged`, `OnDeath` delegates | |
| State / Factory | minion AI, `AMinionSpawner` | Rayyan, week 3 |
