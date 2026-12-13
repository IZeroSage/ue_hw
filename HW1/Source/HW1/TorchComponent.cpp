#include "TorchComponent.h"

#include "Brazier.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

UTorchComponent::UTorchComponent()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Handle(TEXT("/Game/HW3/SM_Torch"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Fire(TEXT("/Game/HW3/SM_Flame"));
	SetStaticMesh(Handle.Object);
	FlameMesh = Fire.Object;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCanEverAffectNavigation(false);
	SetCastShadow(false);
	// Follow the hand, but keep the fire upright through the running animation.
	SetUsingAbsoluteRotation(true);
}

void UTorchComponent::BeginPlay()
{
	Super::BeginPlay();
	Flame = NewObject<UStaticMeshComponent>(GetOwner(), TEXT("TorchFlame"));
	Flame->SetupAttachment(this);
	Flame->SetRelativeLocation(FVector(0, 0, 44));
	Flame->SetRelativeScale3D(FVector(0.32f));
	Flame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Flame->SetCanEverAffectNavigation(false);
	Flame->SetCastShadow(false);
	Flame->SetStaticMesh(FlameMesh);
	Flame->RegisterComponent();
	FlameMaterial = Flame->CreateDynamicMaterialInstance(0);

	Light = NewObject<UPointLightComponent>(GetOwner(), TEXT("TorchLight"));
	Light->SetupAttachment(this);
	Light->SetRelativeLocation(FVector(0, 0, 55));
	Light->SetIntensityUnits(ELightUnits::Lumens);
	Light->SetLightColor(FLinearColor(1.f, .38f, .09f));
	Light->SetSourceRadius(9.f);
	Light->RegisterComponent();

	Fuel = BurnTime;
	UpdateLight();
}

void UTorchComponent::Toggle()
{
	bLit = !bLit && Fuel > 0.f;
	UpdateLight();
}

void UTorchComponent::Burn(float DeltaSeconds)
{
	if (!bLit) return;

	Fuel = FMath::Max(0.f, Fuel - DeltaSeconds);
	bLit = Fuel > 0.f;
	UpdateLight();
}

void UTorchComponent::TryRefill()
{
	if (ABrazier::FindShelter(*GetOwner()))
	{
		Fuel = BurnTime;
		UpdateLight();
	}
}

void UTorchComponent::UpdateLight()
{
	const float Fraction = GetFuelFraction();
	Light->SetVisibility(bLit);
	Light->SetAttenuationRadius(FMath::Lerp(360.f, 760.f, Fraction));
	Light->SetIntensity(bLit ? FMath::Lerp(32.f, 210.f, Fraction) : 0.f);
	Flame->SetVisibility(bLit);
	if (FlameMaterial)
	{
		FlameMaterial->SetScalarParameterValue(TEXT("Glow"), bLit ? FMath::Lerp(.25f, 1.f, Fraction) : 0.f);
	}
}

bool UTorchComponent::Illuminates(const AActor& Target) const
{
	// Use the inner, brighter part of the light. The hand swings while running,
	// so measure range from the player but trace shadows from the actual flame.
	if (!bLit || GetOwner()->GetDistanceTo(&Target) > Light->AttenuationRadius * .6f)
	{
		return false;
	}

	FCollisionQueryParams Query(SCENE_QUERY_STAT(TorchShadow), false, GetOwner());
	Query.AddIgnoredActor(&Target);
	return !GetWorld()->LineTraceTestByChannel(Light->GetComponentLocation(), Target.GetActorLocation(),
		ECC_Visibility, Query);
}
