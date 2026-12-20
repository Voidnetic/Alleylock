# Class diagrams

UML class diagrams of Hassan's gameplay code, for the report and the viva. GitHub draws them automatically. To get an image, open this file on GitHub and screenshot it, or paste a diagram into [mermaid.live](https://mermaid.live) and export PNG/SVG.

Only the important members are shown. Unreal base classes (`ACharacter`, `UObject`, `UActorComponent`, ...) are drawn without members. Rayyan's classes (minions, structures, animation, final UI) will be added once they exist.

Legend: `<|--` inheritance, `..|>` implements an interface, `*--` composition (owns, created and destroyed with it), `o--` aggregation / holds a reference, `..>` uses. `+` public, `-` private, `#` protected. A `*` after a method means it's virtual, `$` means static.

## 1. Characters, combat and abilities

```mermaid
classDiagram
    direction TB

    class IDamageable {
        <<interface>>
        +ReceiveDamage(Amount, Attacker) float*
        +GetTeam() ETeam*
        +IsAlive() bool*
        +GetTeamOf(Actor)$ ETeam
        +AreEnemies(A, B)$ bool
    }

    class ACharacter {
        <<Unreal>>
    }

    class AMobaCharacter {
        <<abstract>>
        -ETeam Team
        #FStatBlock Stats
        #int GoldBounty
        #float XPBounty
        +ReceiveDamage(Amount, Attacker) float
        +DealDamage(Target, Amount, Kind) float*
        +ApplyStatus(Effect)
        +SetTeam(Team)
        +GetGoldBounty() int*
        +GetXPBounty() float*
        #ModifyIncomingDamage(Amount, Attacker) float*
        #HandleDeath(Killer)*
        #ApplyStats(Stats)
    }

    class AHero {
        <<abstract>>
        +MaxLevel$ int = 18
        #EHeroClass HeroClass
        #FStatBlock BaseStats
        #FStatBlock GrowthPerLevel
        #TArray~UAbility~ Abilities
        -int Level
        -float CurrentMana
        -FStatBlock ItemStats
        +SetLevel(Level)
        +SetItemStats(Stats)
        +TrySpendMana(Cost) bool
        +TryActivateAbility(Slot, Aim) bool
        +GetSkillPoints() int
        +TryRankUpAbility(Slot) bool
        +SetAttackTarget(Target)
        +Respawn(Location, Rotation)
        #ModifyOutgoingDamage(Amount, Target, Kind) float*
        #OnBasicAttackHit(Target, Damage)*
        #OnAbilityHit(Target, Damage)*
        #PerformBasicAttack(Target)*
        #AddAbility~T~(Name) T
        #AddUltimate~T~(Name) T
        #RecalculateStats()
    }

    class ATank {
        #ModifyIncomingDamage() float
    }
    class AFighter {
        #OnBasicAttackHit()
    }
    class AMage {
        #OnAbilityHit()
    }
    class AAssassin {
        #ModifyOutgoingDamage() float
    }

    class UHealthComponent {
        -float CurrentHealth
        -float MaxHealth
        +ApplyDamage(Amount, Attacker) float
        +Heal(Amount) float
        +SetMaxHealth(Max, bKeepRatio)
        +Revive()
        +OnHealthChanged
        +OnDeath
    }

    class UStatusComponent {
        -TArray~FActiveStatus~ Statuses
        +ApplyStatus(Effect, Source)
        +IsStunned() bool
        +GetMoveSpeedMultiplier() float
        +GetShield() float
        +AbsorbDamage(Amount) float
        +OnStatusesChanged
    }

    class UAbility {
        <<abstract>>
        +FText AbilityName
        +float Cooldown
        +float ManaCost
        +float Range
        +float BaseDamage
        +int MaxRank = 5
        +int FirstRankLevel = 1
        +int LevelsPerRank = 2
        +bool bIsUltimate
        +float DamageGrowthPerRank
        +float CooldownReductionPerRank
        -double CooldownEndTime
        -int Rank
        +TryActivate(Aim) bool
        +IsReady() bool
        +IsLearned() bool
        +CanRankUp(HeroLevel) bool
        +RankUp(HeroLevel) bool
        +GetCurrentCooldown() float
        +GetScaledStatus() FStatusEffect
        +GetEffectiveRange() float*
        +GetOwnerHero() AHero
        #Activate(Aim) bool*
        #CalculateDamage() float
        #HitTarget(Target)
    }
    class UProjectileAbility {
        #Activate(Aim) bool
    }
    class UDashAbility {
        +bool bTeleport
        #Activate(Aim) bool
    }
    class UAreaAbility {
        +float Radius
        +float Delay
        +GetEffectiveRange() float
        #Activate(Aim) bool
    }
    class UStatusAbility {
        +bool bTargetSelf
        #Activate(Aim) bool
    }

    class AProjectile {
        +Launch(Params)
        #HandleImpact(Target)*
    }

    class FStatBlock {
        <<struct>>
        +float MaxHealth
        +float MaxMana
        +float AttackDamage
        +float AbilityPower
        +float Armor
        +float AttackSpeed
        +float AttackRange
        +float MoveSpeed
        +operator+(Other) FStatBlock
        +operator*(Scale) FStatBlock
        +operator+=(Other) FStatBlock
    }

    class MobaQuery {
        <<namespace>>
        +FindNearestEnemy~T~(From, Origin, MaxDistance)$ T
        +FindEnemiesInRadius~T~(From, Center, Radius)$ TArray~T~
    }

    ACharacter <|-- AMobaCharacter
    AMobaCharacter ..|> IDamageable
    AMobaCharacter <|-- AHero
    AHero <|-- ATank
    AHero <|-- AFighter
    AHero <|-- AMage
    AHero <|-- AAssassin

    AMobaCharacter *-- UHealthComponent
    AMobaCharacter *-- UStatusComponent
    AMobaCharacter *-- FStatBlock
    AHero *-- "4" UAbility

    UAbility <|-- UProjectileAbility
    UAbility <|-- UDashAbility
    UAbility <|-- UAreaAbility
    UAbility <|-- UStatusAbility

    UProjectileAbility ..> AProjectile : spawns
    AHero ..> AProjectile : ranged basic attack
    AProjectile ..> IDamageable : damages
    UAbility ..> MobaQuery : finds targets
```

## 2. Players, controls, shop and match rules

```mermaid
classDiagram
    direction TB

    class APlayerController {
        <<Unreal>>
    }
    class APlayerState {
        <<Unreal>>
    }
    class AGameModeBase {
        <<Unreal>>
    }
    class AGameStateBase {
        <<Unreal>>
    }

    class AMobaPlayerController {
        -UControlScheme ControlScheme
        -bool bShopOpen
        +SetControlScheme(Class)
        +RequestBasicAttack(Target)
        +RequestAbility(Slot)
        +ToggleShop()
        +BuyItem(Index)
        +SellItem(Index)
        +OnMatchEnded(Winner)
        -EMenuPage MenuPage
        -EMatchMode SelectedMode
        -AHeroShowcaseCamera ShowcaseCamera
        +PressMenuButton(Button)
        +SelectHero(Index)
        +SetShowcaseScreenPosition(Pos)
        -RunPendingMenuButton()
    }
    class AHeroShowcaseCamera {
        +Frame(Hero, ScreenPosition, Aspect, bOrbit, Delta)
    }
    class AMobaPrototypeHUD {
        +GetHoveredMenuButton()
        #DrawMainMenu(PC)*
        #DrawHeroSelect(PC)*
        #DrawMatchResult(PC, Winner)*
        #AddMenuButton(X, Y, W, H, Button)
    }
    class AMobaMenuHUD {
        #DrawMainMenu(PC)
        #DrawHeroSelect(PC)
        #DrawMatchResult(PC, Winner)
    }
    ACameraActor <|-- AHeroShowcaseCamera
    AHUD <|-- AMobaPrototypeHUD
    AMobaPrototypeHUD <|-- AMobaMenuHUD
    AMobaPlayerController --> AHeroShowcaseCamera : films hero in menus

    class UControlScheme {
        <<abstract>>
        +Activate(Controller, Input)
        +Deactivate()
        +ConfigureHero(Hero)*
        +GetAimTarget() FVector*
        +HandleMove(Value)*
        #CreateMappings()*
        #BindActions()*
        #ApplyInputMode()*
        #BindInput~UserClass, FuncType~(Action, Event, Object, Func)
    }
    class UTopDownControls {
        +ConfigureHero(Hero)
        +GetAimTarget() FVector
    }
    class UThirdPersonControls {
        +ConfigureHero(Hero)
        +GetAimTarget() FVector
    }

    class AMobaPlayerState {
        -int Gold
        -float TotalXP
        -int HeroLevel
        -int Kills
        -int Deaths
        +AddGold(Amount)
        +SpendGold(Amount) bool
        +AddExperience(Amount)
        +GetTotalXPForLevel(Level)$ float
        +ApplyItemsToHero()
        +OnGoldChanged
        +OnExperienceChanged
    }

    class UInventoryComponent {
        #int MaxSlots = 6
        -TArray~FShopItem~ Items
        +AddItem(Item) bool
        +RemoveItem(Id, OutItem) bool
        +GetTotalBonus() FStatBlock
        +OnInventoryChanged
    }

    class FShopItem {
        <<struct>>
        +FName Id
        +FText DisplayName
        +int Cost
        +FStatBlock Bonus
    }

    class AMobaGameMode {
        #TArray~FShopItem~ ShopItems
        #float RestartDelay
        +OnUnitKilled(Victim, Killer)
        +CanUseShop(Hero) bool
        +TryBuyItem(Buyer, Index) EShopResult
        +TrySellItem(Seller, Index) EShopResult
        -EMatchMode MatchMode
        +StartFromMainMenu(Mode)
        +RestartMatch()
        +ReturnToMainMenu()
        +LockInHero(Player, HeroClass)
        +SwapHero(Player, HeroClass) AHero
        +IsInOwnBase(Hero) bool
        -SpawnBotOpponent()
        -HealHeroesInBase()
        +OnCoreDestroyed(Team, DestroyedBy)
        +EndMatch(Winner)
        +GetTeamForPlayerIndex(Index)$ ETeam
    }

    class AMobaGameState {
        -EMatchPhase MatchPhase
        -ETeam WinningTeam
        +IsMainMenu() bool
        +IsHeroSelect() bool
        +IsMatchInProgress() bool
        +IsMatchOver() bool
        +GetWinningTeam() ETeam
        +GetMatchTime() float
        -BeginMainMenu()
        -BeginHeroSelect()
        -StartMatch()
        -EndMatch(Winner, RestartDelay)
        +OnMatchStarted
        +OnMatchEnded
    }

    class AAIController {
        <<Unreal>>
    }

    class AHeroBotController {
        #float AggroRange
        #float MinTimeBetweenCasts
        #float RetreatHealthRatio
        #TArray~FName~ MageBuild
        -EBotState BotState
        +GetBotState() EBotState
        #OnPossess(Pawn)
        -Think()
        -UpdatePushing(Hero, GameMode)
        -UpdateFighting(Hero, Target)
        -UpdateRetreating(Hero, GameMode)
        -TryCastAbility(Hero, Target)
        -TryBuyItems(Hero, GameMode)
        -SpendSkillPoints(Hero)
    }

    APlayerController <|-- AMobaPlayerController
    AAIController <|-- AHeroBotController
    AHeroBotController ..> AHero : drives like a player
    AHeroBotController ..> AMobaGameMode : bases, shop
    APlayerState <|-- AMobaPlayerState
    AGameModeBase <|-- AMobaGameMode
    AGameStateBase <|-- AMobaGameState

    AMobaPlayerController o-- UControlScheme : strategy
    UControlScheme <|-- UTopDownControls
    UControlScheme <|-- UThirdPersonControls

    AMobaPlayerState *-- UInventoryComponent
    UInventoryComponent o-- "0..6" FShopItem
    AMobaGameMode *-- "6" FShopItem : catalogue

    AMobaGameMode ..> AMobaGameState : friend, ends match
    AMobaGameMode ..> AMobaPlayerState : gold, XP, items
    AMobaPlayerController ..> AMobaGameMode : buy, sell, PickHero
    AMobaPlayerState ..> AHero : pushes level and item stats
    AMobaPlayerController ..> AHero : possesses
    AMobaPrototypeHUD ..> AMobaPlayerController : reads
    AMobaPrototypeHUD ..> AMobaGameState : reads
```

## 3. Enums and small types

```mermaid
classDiagram
    class ETeam {
        <<enumeration>>
        Neutral
        Blue
        Red
    }
    class EHeroClass {
        <<enumeration>>
        Tank
        Fighter
        Mage
        Assassin
    }
    class EDamageKind {
        <<enumeration>>
        BasicAttack
        Ability
        DamageOverTime
    }
    class EStatusType {
        <<enumeration>>
        Stun
        Slow
        Shield
        DamageOverTime
        AttackBuff
        SpeedBuff
    }
    class EShopResult {
        <<enumeration>>
        Success
        InvalidItem
        NotInShopRange
        NotEnoughGold
        InventoryFull
        NotOwned
    }
    class EBotState {
        <<enumeration>>
        Pushing
        Fighting
        Retreating
        Dead
    }
    class EMatchMode {
        <<enumeration>>
        VsBot
        TwoPlayers
    }
    class EMainMenuOption {
        <<enumeration>>
        PlayVsBot
        TwoPlayers
        Controls
        HowToPlay
        Quit
    }
    class EMatchPhase {
        <<enumeration>>
        MainMenu
        HeroSelect
        InProgress
        Ended
    }
    class FStatusEffect {
        <<struct>>
        +EStatusType Type
        +float Magnitude
        +float Duration
    }
    FStatusEffect --> EStatusType
```
