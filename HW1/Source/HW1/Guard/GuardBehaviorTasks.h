#pragma once

#include "BehaviorTree/BTService.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "GuardBehaviorTasks.generated.h"

UCLASS()
class HW1_API UBTService_GuardLight : public UBTService
{
	GENERATED_BODY()

public:
	UBTService_GuardLight();

protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};

UCLASS()
class HW1_API UBTTask_GuardBurn : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_GuardBurn();

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult) override;
};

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
