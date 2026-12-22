#include "VFX/AimPreviewSubsystem.h"
#include "Abilities/Ability.h"
#include "Characters/Hero.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Controls/ControlScheme.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/MobaPlayerController.h"

void UAimPreviewSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (PreviewMaterial.IsNull())
	{
		PreviewMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/VFX/AimPreview/M_AimPreview.M_AimPreview")));
	}
	LoadedMaterial = PreviewMaterial.LoadSynchronous();
	PlaneMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (!LoadedMaterial || !PlaneMesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("AimPreview: material %s or the engine plane not found, no ability previews."), *PreviewMaterial.ToString());
	}
}

void UAimPreviewSubsystem::Deinitialize()
{
	Previews.Reset();
	Warnings.Reset();
	Super::Deinitialize();
}

bool UAimPreviewSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// Only while playing, never in the editor viewport.
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UAimPreviewSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UAimPreviewSubsystem, STATGROUP_Tickables);
}

void UAimPreviewSubsystem::Tick(float DeltaTime)
{
	if (!bEnabled || !LoadedMaterial || !PlaneMesh)
	{
		return;
	}

	UpdateWarnings(DeltaTime);

	// Forget players who left (their plane goes with them).
	Previews.RemoveAll([](const FPlayerPreview& Preview)
	{
		if (Preview.Player.IsValid())
		{
			return false;
		}
		if (AActor* Actor = Preview.Actor.Get())
		{
			Actor->Destroy();
		}
		return true;
	});

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AMobaPlayerController* Player = Cast<AMobaPlayerController>(It->Get());
		if (Player && Player->IsLocalController())
		{
			if (FPlayerPreview* Preview = FindOrAddPreview(Player))
			{
				UpdatePreview(*Preview, DeltaTime);
			}
		}
	}
}

void UAimPreviewSubsystem::ShowWarning(AHero& Hero, const UAbility& Ability, FAbilityAimPreview Shapes, float Duration, bool bFollowHero)
{
	if (!bEnabled || !LoadedMaterial || !PlaneMesh)
	{
		return;
	}
	UStaticMeshComponent* Plane = SpawnPlane();
	UMaterialInstanceDynamic* Material = Plane ? Cast<UMaterialInstanceDynamic>(Plane->GetMaterial(0)) : nullptr;
	if (!Material)
	{
		return;
	}

	Shapes.RangeRadius = 0.f; // it has been cast: only what gets hit matters now
	UpdateMaterial(*Plane->GetOwner(), *Material, Hero, Ability, Shapes, /*bCanCast=*/true);
	Material->SetScalarParameterValue(TEXT("Alpha"), 0.f);
	Plane->SetVisibility(true);
	if (bFollowHero)
	{
		Plane->GetOwner()->AttachToActor(&Hero, FAttachmentTransformRules::KeepWorldTransform);
	}

	FWarning& Warning = Warnings.AddDefaulted_GetRef();
	Warning.Actor = Plane->GetOwner();
	Warning.Material = Material;
	Warning.TimeLeft = Duration;
}

void UAimPreviewSubsystem::UpdateWarnings(float DeltaTime)
{
	const float Step = FadeTime > 0.f ? DeltaTime / FadeTime : 1.f;
	for (int32 Index = Warnings.Num() - 1; Index >= 0; --Index)
	{
		FWarning& Warning = Warnings[Index];
		AActor* Actor = Warning.Actor.Get();
		UMaterialInstanceDynamic* Material = Warning.Material.Get();

		Warning.Age += DeltaTime;
		Warning.TimeLeft -= DeltaTime;
		const bool bFadingOut = Warning.TimeLeft <= 0.f;
		Warning.Opacity = FMath::Clamp(Warning.Opacity + (bFadingOut ? -Step : Step), 0.f, 1.f);
		if (!Actor || !Material || (bFadingOut && Warning.Opacity <= 0.f))
		{
			if (Actor)
			{
				Actor->Destroy();
			}
			Warnings.RemoveAt(Index);
			continue;
		}
		Material->SetScalarParameterValue(TEXT("AimTime"), Warning.Age);
		Material->SetScalarParameterValue(TEXT("Alpha"), Warning.Opacity);
	}
}

UAimPreviewSubsystem::FPlayerPreview* UAimPreviewSubsystem::FindOrAddPreview(AMobaPlayerController* Player)
{
	FPlayerPreview* Preview = Previews.FindByPredicate([Player](const FPlayerPreview& Other) { return Other.Player.Get() == Player; });
	if (!Preview)
	{
		Preview = &Previews.AddDefaulted_GetRef();
		Preview->Player = Player;
	}
	if (Preview->Actor.IsValid() && Preview->Plane.IsValid() && Preview->Material.IsValid())
	{
		return Preview;
	}

	UStaticMeshComponent* Plane = SpawnPlane();
	if (!Plane)
	{
		return nullptr;
	}
	Plane->SetOnlyOwnerSee(true); // the owner is the hero the player looks through, see UpdatePreview
	Preview->Actor = Plane->GetOwner();
	Preview->Plane = Plane;
	Preview->Material = Cast<UMaterialInstanceDynamic>(Plane->GetMaterial(0));
	return Preview->Material.IsValid() ? Preview : nullptr;
}

UStaticMeshComponent* UAimPreviewSubsystem::SpawnPlane() const
{
	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	AActor* Actor = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Params);
	if (!Actor)
	{
		return nullptr;
	}

	UStaticMeshComponent* Plane = NewObject<UStaticMeshComponent>(Actor, TEXT("AimPreviewPlane"));
	Plane->SetStaticMesh(PlaneMesh);
	Plane->SetCollisionEnabled(ECollisionEnabled::NoCollision); // the cursor must hit the floor, not this
	Plane->SetCastShadow(false);
	Plane->SetCanEverAffectNavigation(false);
	Plane->SetTranslucentSortPriority(-10); // under health arcs and ability effects
	Plane->SetVisibility(false);
	Actor->SetRootComponent(Plane);
	Plane->RegisterComponent();
	Plane->CreateDynamicMaterialInstance(0, LoadedMaterial);
	return Plane;
}

void UAimPreviewSubsystem::UpdatePreview(FPlayerPreview& Preview, float DeltaTime)
{
	AMobaPlayerController* Player = Preview.Player.Get();
	AHero* Hero = Player->GetHero();
	const UControlScheme* Scheme = Player->GetControlScheme();
	const int32 Slot = Player->GetAimingSlot();
	const UAbility* Ability = Hero && Slot != INDEX_NONE ? Hero->GetAbility(Slot) : nullptr;
	const bool bAiming = Ability && Scheme && Hero->IsAlive() && !Hero->IsHidden();

	if (bAiming)
	{
		if (Slot != Preview.Slot)
		{
			Preview.TimeAiming = 0.f; // another ability: start its animation from the beginning
		}
		if (Preview.Actor->GetOwner() != Hero)
		{
			Preview.Actor->SetOwner(Hero);
		}
		Preview.TimeAiming += DeltaTime;
		const bool bCanCast = Ability->IsReady() && Hero->GetMana() >= Ability->ManaCost && Hero->CanAct();
		UpdateMaterial(*Preview.Actor, *Preview.Material, *Hero, *Ability,
			Ability->GetAimPreview(Scheme->GetAimTarget()), bCanCast); // virtual: each ability type has its own shapes
		Preview.Material->SetScalarParameterValue(TEXT("AimTime"), Preview.TimeAiming);
	}
	Preview.Slot = bAiming ? Slot : INDEX_NONE;

	// Once the key is up it stays where it was and fades.
	const float Step = FadeTime > 0.f ? DeltaTime / FadeTime : 1.f;
	Preview.Opacity = FMath::Clamp(Preview.Opacity + (bAiming ? Step : -Step), 0.f, 1.f);
	Preview.Material->SetScalarParameterValue(TEXT("Alpha"), Preview.Opacity);
	Preview.Plane->SetVisibility(Preview.Opacity > 0.f);
}

void UAimPreviewSubsystem::UpdateMaterial(AActor& PlaneActor, UMaterialInstanceDynamic& Material, const AHero& Hero, const UAbility& Ability,
	const FAbilityAimPreview& Shapes, bool bCanCast) const
{
	const FVector HeroLocation = Hero.GetActorLocation();

	float TargetRadius = Shapes.TargetStyle == EAimTargetStyle::None ? 0.f : Shapes.TargetRadius;
	if (Shapes.TargetStyle == EAimTargetStyle::LockOn)
	{
		TargetRadius += LockOnGap;
	}
	else if (Shapes.TargetStyle == EAimTargetStyle::Aura && TargetRadius <= 0.f)
	{
		TargetRadius = SelfBuffRadius;
	}

	// The material works in cm from the hero.
	const bool bHasPath = Shapes.PathStyle != EAimPathStyle::None;
	const FVector PathEnd = bHasPath ? Shapes.PathEnd - HeroLocation : FVector::ZeroVector;
	const FVector Target = Shapes.TargetStyle != EAimTargetStyle::None ? Shapes.TargetCentre - HeroLocation : FVector::ZeroVector;

	// The range circle lights up toward the aim point; a locked-on enemy can be anywhere, so there it is even.
	const bool bAimed = Shapes.TargetStyle != EAimTargetStyle::LockOn && Shapes.TargetStyle != EAimTargetStyle::None;
	const FVector AimDirection = bAimed ? Target.GetSafeNormal2D() : FVector::ZeroVector;

	// Plane: on the floor under the hero, never turned, just big enough for every shape.
	const float HalfSize = 40.f + FMath::Max3(Shapes.RangeRadius,
		bHasPath ? static_cast<float>(PathEnd.Size2D()) + Shapes.PathHalfWidth : 0.f,
		static_cast<float>(Target.Size2D()) + TargetRadius);
	const float HalfHeight = Hero.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	FVector Floor = HeroLocation - FVector(0.f, 0.f, HalfHeight);
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(AimPreviewFloor), false, &Hero);
	if (GetWorld()->LineTraceSingleByObjectType(Hit, HeroLocation, HeroLocation - FVector(0.f, 0.f, HalfHeight * 5.f),
		FCollisionObjectQueryParams(ECC_WorldStatic), Params) && !Hit.bStartPenetrating)
	{
		Floor.Z = Hit.ImpactPoint.Z; // stays on the floor while the hero jumps
	}
	PlaneActor.SetActorTransform(FTransform(FQuat::Identity, Floor + FVector(0.f, 0.f, HeightAboveFloor),
		FVector(HalfSize * 2.f / 100.f, HalfSize * 2.f / 100.f, 1.f))); // the engine plane is 100 cm across

	const FAimPreviewStyle& Style = GetStyle(Hero.GetHeroClass());

	Material.SetVectorParameterValue(TEXT("Colour"), Style.Colour);
	Material.SetVectorParameterValue(TEXT("Accent"), Style.Accent);
	Material.SetVectorParameterValue(TEXT("BlockedColour"), BlockedColour);
	Material.SetVectorParameterValue(TEXT("AimDir"), FLinearColor(AimDirection.X, AimDirection.Y, 0.f));
	Material.SetVectorParameterValue(TEXT("PathEnd"), FLinearColor(PathEnd.X, PathEnd.Y, 0.f));
	Material.SetVectorParameterValue(TEXT("Target"), FLinearColor(Target.X, Target.Y, 0.f));
	Material.SetScalarParameterValue(TEXT("HalfSize"), HalfSize);
	Material.SetScalarParameterValue(TEXT("Blocked"), bCanCast ? 0.f : 1.f);
	Material.SetScalarParameterValue(TEXT("Theme"), static_cast<float>(Style.Pattern));
	Material.SetScalarParameterValue(TEXT("Ultimate"), Ability.bIsUltimate ? 1.f : 0.f);
	Material.SetScalarParameterValue(TEXT("Range"), Shapes.RangeRadius);
	Material.SetScalarParameterValue(TEXT("PathStyle"), static_cast<float>(Shapes.PathStyle));
	Material.SetScalarParameterValue(TEXT("PathWidth"), Shapes.PathHalfWidth);
	Material.SetScalarParameterValue(TEXT("PathStart"), PathStartGap);
	Material.SetScalarParameterValue(TEXT("TargetStyle"), static_cast<float>(Shapes.TargetStyle));
	Material.SetScalarParameterValue(TEXT("TargetRadius"), TargetRadius);
	Material.SetScalarParameterValue(TEXT("LineWidth"), LineWidth);
	Material.SetScalarParameterValue(TEXT("FillOpacity"), FillOpacity);
	Material.SetScalarParameterValue(TEXT("RangeOpacity"), RangeOpacity);
	Material.SetScalarParameterValue(TEXT("Shadow"), ShadowOpacity);
	Material.SetScalarParameterValue(TEXT("Brightness"), Brightness);
}

const FAimPreviewStyle& UAimPreviewSubsystem::GetStyle(EHeroClass HeroClass) const
{
	switch (HeroClass)
	{
	case EHeroClass::Assassin: return AssassinStyle;
	case EHeroClass::Mage:     return MageStyle;
	case EHeroClass::Tank:     return TankStyle;
	default:                   return FighterStyle;
	}
}
