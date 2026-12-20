#include "Structures/Structure.h"
#include "Alleylock.h"
#include "Combat/HealthComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Game/MobaGameMode.h"

AStructure::AStructure()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Mesh->SetCanEverAffectNavigation(true);

	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));

	HealthText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HealthText"));
	HealthText->SetupAttachment(Mesh);
	HealthText->SetHorizontalAlignment(EHTA_Center);
	HealthText->SetVerticalAlignment(EVRTA_TextCenter);
	HealthText->SetWorldSize(80.f);
	HealthText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HealthText->SetUsingAbsoluteLocation(true);
	HealthText->SetUsingAbsoluteScale(true);
	HealthText->SetUsingAbsoluteRotation(true);
	HealthText->SetWorldRotation(FRotator(60.f, 180.f, 0.f)); // tilted up toward the top-down camera
}

void AStructure::BeginPlay()
{
	Super::BeginPlay();

	HealthComponent->SetMaxHealth(MaxHealth, /*bKeepRatio=*/true); // starts full
	HealthComponent->OnDeath.AddDynamic(this, &AStructure::OnHealthDepleted);
	HealthComponent->OnHealthChanged.AddDynamic(this, &AStructure::OnHealthChanged);

	PlaceHealthText();
	HealthText->SetVisibility(bShowHealthText);
	UpdateHealthText();
}

void AStructure::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	PlaceHealthText();
	UpdateHealthText();
}

void AStructure::PlaceHealthText()
{
	HealthText->SetWorldLocation(GetActorLocation() + FVector(0.f, 0.f, HealthTextHeight));
	HealthText->SetVisibility(bShowHealthText);
}

float AStructure::ReceiveDamage(float Amount, AActor* Attacker)
{
	if (!IsAlive() || Amount <= 0.f)
	{
		return 0.f;
	}

	// Only the opposing team can hurt a structure (this also blocks neutral attackers).
	if (!IDamageable::AreEnemies(Attacker, this))
	{
		return 0.f;
	}

	// Structures behind the front one are invulnerable.
	if (!IsActive())
	{
		return 0.f;
	}

	const float Damage = Amount * 100.f / (100.f + FMath::Max(0.f, Armor));
	return HealthComponent->ApplyDamage(Damage, Attacker);
}

bool AStructure::IsAlive() const
{
	return HealthComponent && !HealthComponent->IsDead();
}

bool AStructure::IsActive() const
{
	if (!IsAlive())
	{
		return false;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const FVector Centre = GetLaneCentre();
	const float MyDistSq = FVector::DistSquared2D(Centre, GetActorLocation());

	for (TActorIterator<AStructure> It(World); It; ++It)
	{
		const AStructure* Other = *It;
		if (Other != this && Other->Team == Team && Other->IsAlive()
			&& FVector::DistSquared2D(Centre, Other->GetActorLocation()) < MyDistSq)
		{
			return false; // a teammate structure stands in front of this one
		}
	}
	return true;
}

FVector AStructure::GetLaneCentre() const
{
	if (const UWorld* World = GetWorld())
	{
		if (const AMobaGameMode* GameMode = World->GetAuthGameMode<AMobaGameMode>())
		{
			FVector BlueBase, RedBase;
			if (GameMode->GetBaseLocation(ETeam::Blue, BlueBase) && GameMode->GetBaseLocation(ETeam::Red, RedBase))
			{
				return (BlueBase + RedBase) * 0.5f;
			}
		}
	}
	return FVector::ZeroVector;
}

void AStructure::OnHealthDepleted(AActor* Killer)
{
	HandleDestroyed(Killer);
	RefreshAllStructures();
}

void AStructure::OnHealthChanged(float NewHealth, float NewMaxHealth)
{
	UpdateHealthText();
}

void AStructure::HandleDestroyed(AActor* Killer)
{
	UE_LOG(LogAlleylock, Log, TEXT("%s (%s) was destroyed by %s"), *GetName(), *UEnum::GetValueAsString(Team), *GetNameSafe(Killer));

	// Hidden actors are skipped by MobaQuery, so heroes stop targeting it straight away.
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
}

void AStructure::UpdateHealthText()
{
	if (!HealthText)
	{
		return;
	}

	// In the editor (not playing) just show the starting health.
	const bool bPlaying = GetWorld() && GetWorld()->IsGameWorld();
	const bool bActive = bPlaying ? IsActive() : true;
	const float Current = bPlaying ? HealthComponent->GetHealth() : MaxHealth;
	const float Max = bPlaying ? HealthComponent->GetMaxHealth() : MaxHealth;
	HealthText->SetText(FText::FromString(FString::Printf(TEXT("%.0f / %.0f%s"),
		Current, Max, bActive ? TEXT("") : TEXT("  (invulnerable)"))));

	FColor Colour = Team == ETeam::Blue ? FColor(80, 150, 255) : Team == ETeam::Red ? FColor(255, 80, 80) : FColor::White;
	if (!bActive)
	{
		Colour = FColor(140, 140, 140);
	}
	HealthText->SetTextRenderColor(Colour);
}

void AStructure::RefreshAllStructures() const
{
	for (TActorIterator<AStructure> It(GetWorld()); It; ++It)
	{
		It->UpdateHealthText();
	}
}
