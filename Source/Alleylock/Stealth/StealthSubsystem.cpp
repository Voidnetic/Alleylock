#include "Stealth/StealthSubsystem.h"
#include "Camera/CameraFadeSubsystem.h"
#include "Characters/Hero.h"
#include "Characters/Minions/Minion.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Stealth/BushVolume.h"
#include "Structures/Structure.h"
#include "VFX/TeamVisibleEffect.h"

void UStealthSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (SeeThroughMaterial.IsNull())
	{
		SeeThroughMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/VFX/Stealth/M_HiddenHero.M_HiddenHero")));
	}
	LoadedMaterial = SeeThroughMaterial.LoadSynchronous();
	WhiteTexture = LoadObject<UTexture>(nullptr, TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
	if (!LoadedMaterial)
	{
		UE_LOG(LogTemp, Warning, TEXT("Stealth: material %s not found, your own hero won't turn see-through in bushes."), *SeeThroughMaterial.ToString());
	}
}

void UStealthSubsystem::Deinitialize()
{
	Heroes.Reset();
	Bushes.Reset();
	HiddenFromPlayers.Reset();
	Super::Deinitialize();
}

bool UStealthSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// Only while playing, never in the editor viewport.
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UStealthSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UStealthSubsystem, STATGROUP_Tickables);
}

void UStealthSubsystem::RegisterBush(ABushVolume* Bush)
{
	Bushes.AddUnique(Bush);
}

void UStealthSubsystem::UnregisterBush(ABushVolume* Bush)
{
	Bushes.Remove(Bush);
}

// ---------------------------------------------------------------- Questions other code asks

const FHeroStealth* UStealthSubsystem::FindHero(const AActor* Unit) const
{
	return Heroes.FindByPredicate([Unit](const FHeroStealth& Entry) { return Entry.Hero.Get() == Unit; });
}

bool UStealthSubsystem::IsHiddenFromTeam(const AActor* Unit, ETeam ViewerTeam)
{
	const AHero* Hero = Cast<AHero>(Unit);
	if (!Hero || !AreEnemyTeams(ViewerTeam, Hero->GetTeam()) || !Hero->GetWorld())
	{
		return false;
	}
	const UStealthSubsystem* Stealth = Hero->GetWorld()->GetSubsystem<UStealthSubsystem>();
	const FHeroStealth* Entry = Stealth ? Stealth->FindHero(Hero) : nullptr;
	return Entry && Entry->IsHidden();
}

bool UStealthSubsystem::CanTarget(const AActor* From, const AActor* Candidate)
{
	const AHero* Hero = Cast<AHero>(Candidate);
	if (!From || !Hero || !Hero->GetWorld() || IDamageable::GetTeamOf(From) == Hero->GetTeam())
	{
		return true;
	}
	const UStealthSubsystem* Stealth = Hero->GetWorld()->GetSubsystem<UStealthSubsystem>();
	const FHeroStealth* Entry = Stealth ? Stealth->FindHero(Hero) : nullptr;
	if (!Entry || !Entry->IsHidden())
	{
		return true;
	}
	if ((From->IsA<AStructure>() && !Stealth->bHiddenFromTowers) || (From->IsA<AMinion>() && !Stealth->bHiddenFromMinions))
	{
		return true;
	}

	// A person loses the hero the moment it leaves their screen; everything computer-controlled takes a little longer.
	const APawn* Pawn = Cast<APawn>(From);
	const float Delay = Pawn && Pawn->IsPlayerControlled() ? 0.f : Stealth->BotForgetDelay;
	return Hero->GetWorld()->GetTimeSeconds() - Entry->HiddenSince < Delay;
}

void UStealthSubsystem::OnHeroAttacked(const AHero& Hero, bool bAbility)
{
	if (RevealDuration <= 0.f || (bAbility && !bAbilitiesReveal))
	{
		return;
	}
	if (FHeroStealth* Entry = Heroes.FindByPredicate([&Hero](const FHeroStealth& Each) { return Each.Hero.Get() == &Hero; }))
	{
		Entry->RevealedUntil = GetWorld()->GetTimeSeconds() + RevealDuration;
		// Not hidden from this moment on; Tick then draws it again.
		Entry->HiddenSince = -1.0;
	}
}

// ---------------------------------------------------------------- Who is hidden

void UStealthSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	Heroes.RemoveAll([](const FHeroStealth& Entry) { return !Entry.Hero.IsValid(); });
	for (TActorIterator<AHero> It(GetWorld()); It; ++It)
	{
		if (!FindHero(*It))
		{
			Heroes.AddDefaulted_GetRef().Hero = *It;
		}
	}

	const double Now = GetWorld()->GetTimeSeconds();
	for (FHeroStealth& Entry : Heroes)
	{
		if (!ShouldBeHidden(Entry))
		{
			Entry.HiddenSince = -1.0;
		}
		else if (!Entry.IsHidden())
		{
			Entry.HiddenSince = Now;
		}

		// The materials follow the state, also when OnHeroAttacked changed it between ticks.
		if (Entry.IsHidden() && Entry.SeeThroughMeshes.IsEmpty())
		{
			MakeSeeThrough(Entry);
		}
		else if (!Entry.IsHidden() && !Entry.SeeThroughMeshes.IsEmpty())
		{
			MakeSolid(Entry);
		}
	}

	UpdatePlayerViews();
}

bool UStealthSubsystem::ShouldBeHidden(const FHeroStealth& Entry) const
{
	const AHero* Hero = Entry.Hero.Get();
	if (!bEnabled || !Hero || !Hero->IsAlive() || Hero->GetTeam() == ETeam::Neutral
		|| GetWorld()->GetTimeSeconds() < Entry.RevealedUntil)
	{
		return false;
	}

	bool bInBush = false;
	for (const TWeakObjectPtr<ABushVolume>& Bush : Bushes)
	{
		if (Bush.IsValid() && Bush->Contains(Hero->GetActorLocation()))
		{
			if (IsWatched(*Bush, Hero->GetTeam()))
			{
				return false;
			}
			bInBush = true;
		}
	}
	return bInBush;
}

bool UStealthSubsystem::IsWatched(const ABushVolume& Bush, ETeam Team) const
{
	for (TActorIterator<AMobaCharacter> It(GetWorld()); It; ++It)
	{
		const bool bGivesAway = It->IsA<AHero>() ? bHeroesInSameBushSee : bMinionsInSameBushSee;
		if (bGivesAway && It->IsAlive() && AreEnemyTeams(It->GetTeam(), Team) && Bush.Contains(It->GetActorLocation()))
		{
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------- What each player sees

void UStealthSubsystem::GetVisuals(const AHero& Hero, TArray<UPrimitiveComponent*>& OutVisuals)
{
	// Everything attached to the hero, including the components of attached actors (marks, auras).
	TArray<USceneComponent*> Children;
	Hero.GetRootComponent()->GetChildrenComponents(/*bIncludeAllDescendants=*/true, Children);
	for (USceneComponent* Child : Children)
	{
		UPrimitiveComponent* Visual = Cast<UPrimitiveComponent>(Child);
		// UEnemyHealthArcSubsystem adds and removes its own planes on the same lists: leave those to it.
		if (Visual && !Visual->GetName().StartsWith(TEXT("EnemyHealthArc")))
		{
			OutVisuals.Add(Visual);
		}
	}
}

void UStealthSubsystem::UpdatePlayerViews()
{
	HiddenFromPlayers.RemoveAll([](const FHiddenFromPlayer& Entry) { return !Entry.Player.IsValid(); });

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Player = It->Get();
		if (!Player || !Player->IsLocalController())
		{
			continue;
		}

		const ETeam ViewerTeam = ATeamVisibleEffect::GetViewerTeam(Player);
		TSet<TWeakObjectPtr<UPrimitiveComponent>> Wanted;
		for (const FHeroStealth& Entry : Heroes)
		{
			const AHero* Hero = Entry.Hero.Get();
			if (Hero && Entry.IsHidden() && AreEnemyTeams(ViewerTeam, Hero->GetTeam()))
			{
				TArray<UPrimitiveComponent*> Visuals;
				GetVisuals(*Hero, Visuals);
				for (UPrimitiveComponent* Visual : Visuals)
				{
					Wanted.Add(Visual);
				}
			}
		}

		FHiddenFromPlayer* Hidden = HiddenFromPlayers.FindByPredicate(
			[Player](const FHiddenFromPlayer& Entry) { return Entry.Player.Get() == Player; });
		if (!Hidden)
		{
			if (Wanted.IsEmpty())
			{
				continue;
			}
			Hidden = &HiddenFromPlayers.AddDefaulted_GetRef();
			Hidden->Player = Player;
		}

		// Show again what we hid ourselves and no longer need to.
		for (auto Component = Hidden->Components.CreateIterator(); Component; ++Component)
		{
			if (!Wanted.Contains(*Component))
			{
				Player->HiddenPrimitiveComponents.Remove(*Component);
				Component.RemoveCurrent();
			}
		}
		// Hide what is new. Already on the list = another system hid it, so it is not ours to show later.
		for (const TWeakObjectPtr<UPrimitiveComponent>& Component : Wanted)
		{
			if (!Player->HiddenPrimitiveComponents.Contains(Component))
			{
				Player->HiddenPrimitiveComponents.Add(Component);
				Hidden->Components.Add(Component);
			}
		}
	}
}

// ---------------------------------------------------------------- Your own hero

void UStealthSubsystem::MakeSeeThrough(FHeroStealth& Entry)
{
	AHero* Hero = Entry.Hero.Get();
	USkeletalMeshComponent* Body = Hero ? Hero->GetMesh() : nullptr;
	if (!Body)
	{
		return;
	}

	// The body and the meshes it carries (weapons).
	TArray<USceneComponent*> Parts;
	Body->GetChildrenComponents(/*bIncludeAllDescendants=*/true, Parts);
	Parts.Add(Body);
	for (USceneComponent* Part : Parts)
	{
		UMeshComponent* Mesh = Cast<UMeshComponent>(Part);
		if (!Mesh || Mesh->GetOwner() != Hero)
		{
			continue;
		}

		FSeeThroughMesh& SeeThrough = Entry.SeeThroughMeshes.AddDefaulted_GetRef();
		SeeThrough.Mesh = Mesh;
		SeeThrough.bCastShadow = Mesh->CastShadow;
		Mesh->SetCastShadow(false); // a shadow with nobody above it would give the hero away

		for (int32 Slot = 0; LoadedMaterial && Slot < Mesh->GetNumMaterials(); ++Slot)
		{
			UMaterialInterface* Original = Mesh->GetMaterial(Slot);
			UTexture* Texture = UCameraFadeSubsystem::FindColorTexture(Original);

			UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(LoadedMaterial, this);
			Material->SetTextureParameterValue(TEXT("BaseColor"), Texture ? Texture : WhiteTexture.Get());
			Material->SetScalarParameterValue(TEXT("Opacity"), OwnHeroOpacity);

			SeeThrough.OriginalMaterials.Add(Original);
			SeeThrough.SeeThroughMaterials.Add(Material);
			Mesh->SetMaterial(Slot, Material);
		}
	}
}

void UStealthSubsystem::MakeSolid(FHeroStealth& Entry)
{
	for (const FSeeThroughMesh& SeeThrough : Entry.SeeThroughMeshes)
	{
		UMeshComponent* Mesh = SeeThrough.Mesh.Get();
		if (!Mesh)
		{
			continue;
		}
		Mesh->SetCastShadow(SeeThrough.bCastShadow);
		for (int32 Slot = 0; Slot < SeeThrough.OriginalMaterials.Num(); ++Slot)
		{
			// Only if it is still ours: something else may have changed the material meanwhile.
			if (Mesh->GetMaterial(Slot) == SeeThrough.SeeThroughMaterials[Slot])
			{
				Mesh->SetMaterial(Slot, SeeThrough.OriginalMaterials[Slot]);
			}
		}
	}
	Entry.SeeThroughMeshes.Reset();
}
