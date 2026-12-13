#include "GuardBehaviorTasks.h"

#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Brazier.h"
#include "GuardAIController.h"
#include "GuardCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "TorchComponent.h"

UBTService_GuardLight::UBTService_GuardLight()
{
	NodeName = TEXT("Check torch and brazier light");
	Interval = 0.05f;
	RandomDeviation = 0.f;
	bCallTickOnSearchStart = true;
}

void UBTService_GuardLight::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
	UBlackboardComponent* Board = OwnerComp.GetBlackboardComponent();
	const APawn* Guard = OwnerComp.GetAIOwner() ? OwnerComp.GetAIOwner()->GetPawn() : nullptr;
	if (!Board || !Guard)
	{
		return;
	}

	// Light can reach the ghost from behind, outside its field of view.
	const APawn* Player = UGameplayStatics::GetPlayerPawn(Guard, 0);
	const UTorchComponent* Torch = Player ? Player->FindComponentByClass<UTorchComponent>() : nullptr;
	Board->SetValueAsBool(GuardBlackboard::InTorchlight, Torch && Torch->Illuminates(*Guard));

	// Turning back towards home breaks sight. Finish retreating while the player stays in the light.
	const bool bPursuingOrRetreating = Board->GetValueAsObject(GuardBlackboard::TargetActor) == Player
		|| Board->GetValueAsBool(GuardBlackboard::PlayerSheltered);
	Board->SetValueAsBool(GuardBlackboard::PlayerSheltered, Player && bPursuingOrRetreating && ABrazier::FindShelter(*Player));
}

UBTTask_GuardBurn::UBTTask_GuardBurn()
{
	NodeName = TEXT("Freeze and burn in torchlight");
	bNotifyTaskFinished = true;
}

EBTNodeResult::Type UBTTask_GuardBurn::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* Controller = OwnerComp.GetAIOwner();
	AGuardCharacter* Guard = Controller ? Cast<AGuardCharacter>(Controller->GetPawn()) : nullptr;
	if (!Guard)
	{
		return EBTNodeResult::Failed;
	}

	Controller->StopMovement();
	Guard->SetTorchExposure(true);
	return EBTNodeResult::InProgress; // The InTorchlight decorator aborts this task.
}

void UBTTask_GuardBurn::OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult)
{
	AAIController* Controller = OwnerComp.GetAIOwner();
	if (AGuardCharacter* Guard = Controller ? Cast<AGuardCharacter>(Controller->GetPawn()) : nullptr)
	{
		Guard->SetTorchExposure(false);
	}
	Super::OnTaskFinished(OwnerComp, NodeMemory, TaskResult);
}

UBTTask_GuardPatrolPoint::UBTTask_GuardPatrolPoint()
{
	NodeName = TEXT("Pick a patrol point");
	BlackboardKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_GuardPatrolPoint, BlackboardKey));
}

EBTNodeResult::Type UBTTask_GuardPatrolPoint::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	UBlackboardComponent* Board = OwnerComp.GetBlackboardComponent();
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(OwnerComp.GetWorld());
	FNavLocation Location;
	if (!Board || !Nav || !Nav->GetRandomReachablePointInRadius(
		Board->GetValueAsVector(GuardBlackboard::HomeLocation), PatrolRadius, Location))
	{
		return EBTNodeResult::Failed;
	}

	Board->SetValueAsVector(GetSelectedBlackboardKey(), Location.Location);
	return EBTNodeResult::Succeeded;
}

UBTTask_GuardSearchPoint::UBTTask_GuardSearchPoint()
{
	NodeName = TEXT("Pick a reachable search point");
	BlackboardKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_GuardSearchPoint, BlackboardKey));
}

EBTNodeResult::Type UBTTask_GuardSearchPoint::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	UBlackboardComponent* Board = OwnerComp.GetBlackboardComponent();
	AAIController* Controller = OwnerComp.GetAIOwner();
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(OwnerComp.GetWorld());
	if (!Board || !Controller || !Controller->GetPawn() || !Nav)
	{
		return EBTNodeResult::Failed;
	}

	const FVector Origin = Board->GetValueAsVector(GuardBlackboard::NoiseLocation);
	const FVector Current = Controller->GetPawn()->GetNavAgentLocation();
	const FVector Previous = Board->GetValueAsVector(GetSelectedBlackboardKey());
	FVector Direction = FAISystem::IsValidLocation(Previous)
		? (Previous - Origin).GetSafeNormal2D().RotateAngleAxis(120.f, FVector::UpVector)
		: Controller->GetPawn()->GetActorForwardVector().GetSafeNormal2D();

	// Try the next sector first. Reject points across walls if the detour leaves the search area.
	for (int32 Attempt = 0; Attempt < 6; ++Attempt)
	{
		const FVector Candidate = Origin + Direction * SearchRadius;
		Direction = Direction.RotateAngleAxis(60.f, FVector::UpVector);

		FNavLocation Projected;
		if (!Nav->ProjectPointToNavigation(Candidate, Projected, FVector(120.f, 120.f, 160.f))
			|| FVector::DistSquared2D(Current, Projected.Location) < FMath::Square(180.f))
		{
			continue;
		}

		const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(
			Controller, Current, Projected.Location, Controller);
		if (Path && Path->IsValid() && !Path->IsPartial() && Path->GetPathLength() <= SearchRadius * 3.f)
		{
			Board->SetValueAsVector(GetSelectedBlackboardKey(), Projected.Location);
			return EBTNodeResult::Succeeded;
		}
	}
	return EBTNodeResult::Failed;
}
