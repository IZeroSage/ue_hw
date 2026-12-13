#include "Brazier.h"

#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "NavAreas/NavArea_Null.h"
#include "UObject/ConstructorHelpers.h"

ABrazier::ABrazier()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));

	auto* Pedestal = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Pedestal"));
	Pedestal->SetupAttachment(RootComponent);
	Pedestal->InitCapsuleSize(40.f, 55.f);
	Pedestal->SetRelativeLocation(FVector(0, 0, 50));
	Pedestal->SetCollisionProfileName(TEXT("BlockAll"));
	Pedestal->CanCharacterStepUpOn = ECB_No;

	// Leave room for the guard capsule along the edge of a path.
	auto* Zone = CreateDefaultSubobject<USphereComponent>(TEXT("SafeZone"));
	Zone->SetupAttachment(RootComponent);
	Zone->InitSphereRadius(WardRadius + 65.f);
	Zone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Zone->SetCollisionResponseToAllChannels(ECR_Ignore);
	Zone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Zone->bDynamicObstacle = true;
	Zone->SetAreaClassOverride(UNavArea_Null::StaticClass());
	Zone->SetCanEverAffectNavigation(true);

	auto AddMesh = [this](const TCHAR* Name, const TCHAR* Asset, float Z)
	{
		auto* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Mesh->SetupAttachment(RootComponent);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->SetStaticMesh(ConstructorHelpers::FObjectFinder<UStaticMesh>(Asset).Object);
		Mesh->SetRelativeLocation(FVector(0, 0, Z));
		Mesh->SetCastShadow(false);
		return Mesh;
	};

	AddMesh(TEXT("Bowl"), TEXT("/Game/HW3/SM_Brazier"), 0.f);
	AddMesh(TEXT("Ward"), TEXT("/Game/HW3/SM_Ward"), 1.8f);
	auto* Fire = AddMesh(TEXT("Fire"), TEXT("/Game/HW3/SM_Flame"), 100.f);
	Fire->SetRelativeScale3D(FVector(1.05f, 1.05f, .72f));

	auto* Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Firelight"));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(0, 0, 130));
	Light->SetLightColor(FLinearColor(1.f, .32f, .065f));
	Light->SetIntensityUnits(ELightUnits::Lumens);
	Light->SetIntensity(510.f);
	Light->SetAttenuationRadius(650.f);
	Light->SetSourceRadius(18.f);
}

ABrazier* ABrazier::FindShelter(const AActor& Actor)
{
	TArray<AActor*> Nearby;
	Actor.GetOverlappingActors(Nearby, StaticClass());
	for (AActor* Fire : Nearby)
	{
		if (Actor.GetHorizontalDistanceTo(Fire) <= WardRadius)
		{
			return CastChecked<ABrazier>(Fire);
		}
	}
	return nullptr;
}
