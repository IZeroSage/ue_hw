#include "GuardCharacter.h"

#include "Animation/AnimInstance.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GuardAIController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float TorchDamagePerSecond = 25.f;
	constexpr float DissolveDuration = 1.5f;
}

AGuardCharacter::AGuardCharacter()
{
	AIControllerClass = AGuardAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bUseControllerRotationYaw = false;
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	// ABP_Unarmed uses movement acceleration to enter its walk/run state.
	Movement->GetNavMovementProperties()->bUseAccelerationForPaths = true;
	Movement->RotationRate = FRotator(0.f, 480.f, 0.f);
	Movement->MaxWalkSpeed = 270.f;

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Mesh(
		TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	static ConstructorHelpers::FClassFinder<UAnimInstance> Animation(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
	GetMesh()->SetSkeletalMesh(Mesh.Object);
	GetMesh()->SetAnimInstanceClass(Animation.Class);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -96.f), FRotator(0.f, -90.f, 0.f));
}

void AGuardCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (GhostMaterial)
	{
		GhostMID = UMaterialInstanceDynamic::Create(GhostMaterial, this);
		GetMesh()->SetCastShadow(false);
		for (int32 Slot = 0; Slot < GetMesh()->GetNumMaterials(); ++Slot)
		{
			GetMesh()->SetMaterial(Slot, GhostMID);
		}
	}
}

void AGuardCharacter::SetTorchExposure(bool bExposed)
{
	bInTorchlight = bExposed;
	if (GhostMID && Health > 0.f)
	{
		GhostMID->SetScalarParameterValue(TEXT("Heat"), bExposed ? 1.f : 0.f);
	}
}

void AGuardCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Health <= 0.f)
	{
		// Once banishment starts, switching the torch off can no longer interrupt it.
		Dissolve = FMath::Min(1.f, Dissolve + DeltaSeconds / DissolveDuration);
		if (GhostMID)
		{
			GhostMID->SetScalarParameterValue(TEXT("Dissolve"), Dissolve);
		}
		if (Dissolve >= 1.f)
		{
			Destroy();
		}
		return;
	}

	if (!bInTorchlight)
	{
		return;
	}

	Health = FMath::Max(0.f, Health - TorchDamagePerSecond * DeltaSeconds);
	if (GhostMID)
	{
		GhostMID->SetScalarParameterValue(TEXT("Damage"), 1.f - Health / MaxHealth);
	}
	if (Health <= 0.f)
	{
		GetCharacterMovement()->DisableMovement();
		SetActorEnableCollision(false);
		if (const AAIController* AI = Cast<AAIController>(GetController()); AI && AI->GetBrainComponent())
		{
			AI->GetBrainComponent()->StopLogic(TEXT("Banished"));
		}
	}
}
