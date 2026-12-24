#include "Characters/Minions/MinionProjectile.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Structures/Structure.h"
#include "UObject/ConstructorHelpers.h"

AMinionProjectile::AMinionProjectile()
{
	Mesh->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> LaserMat(TEXT("/Game/Structures/VFX/M_TowerLaser.M_TowerLaser"));
	if (LaserMat.Succeeded())
	{
		GlowMaterial = LaserMat.Object;
	}
}

void AMinionProjectile::LaunchAt(AActor* Shooter, AActor* Target, float Damage, float Speed, ETeam Team)
{
	if (GlowMaterial)
	{
		UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0, GlowMaterial);
		Material->SetVectorParameterValue(TEXT("Colour"), Team == ETeam::Camp ? CampColour : Team == ETeam::Red ? RedColour : BlueColour);
		Material->SetScalarParameterValue(TEXT("Glow"), Glow);
	}

	FProjectileLaunchParams Params;
	Params.Attacker = Shooter;
	Params.HomingTarget = Target;
	Params.Damage = Damage;
	Params.Speed = Speed;
	Params.Kind = EDamageKind::BasicAttack;
	Params.HitSound = ESfx::MinionHit;
	Params.Direction = Target ? Target->GetActorLocation() - GetActorLocation() : GetActorForwardVector();

	// A structure's origin can float far above the box that takes hits: aim at the box.
	if (const AStructure* Structure = Cast<AStructure>(Target))
	{
		if (UBoxComponent* HitBox = Structure->GetHitBox())
		{
			Params.Direction = HitBox->GetComponentLocation() - GetActorLocation();
			Launch(Params);
			Movement->HomingTargetComponent = HitBox;
			return;
		}
	}
	Launch(Params);
}
