#pragma once

#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "GuardBehaviorTasks.generated.h"

UCLASS()
class HW1_API UBTTask_GuardPatrolPoint : public UBTTask_BlackboardBase
{
	GENERATED_BODY()

public:
	UBTTask_GuardPatrolPoint();

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	UPROPERTY(EditAnywhere, Category = "Patrol", meta = (ClampMin = "100"))
	float PatrolRadius = 850.f;
};

UCLASS()
class HW1_API UBTTask_GuardSearchPoint : public UBTTask_BlackboardBase
{
	GENERATED_BODY()

public:
	UBTTask_GuardSearchPoint();

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	UPROPERTY(EditAnywhere, Category = "Search", meta = (ClampMin = "200"))
	float SearchRadius = 360.f;
};
