#include "GuardBehaviorTasks.h"

#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GuardAIController.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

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
