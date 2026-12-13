#pragma once

#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "GuardAIController.generated.h"

namespace GuardBlackboard
{
	inline const FName HomeLocation(TEXT("HomeLocation"));
	inline const FName TargetActor(TEXT("TargetActor"));
	inline const FName PatrolLocation(TEXT("PatrolLocation"));
	inline const FName HeardNoise(TEXT("HeardNoise"));
	inline const FName NoiseLocation(TEXT("NoiseLocation"));
	inline const FName SearchLocation(TEXT("SearchLocation"));
	inline const FName InTorchlight(TEXT("InTorchlight"));
	inline const FName PlayerSheltered(TEXT("PlayerSheltered"));
}

UCLASS()
class HW1_API AGuardAIController : public AAIController
{
	GENERATED_BODY()

public:
	AGuardAIController();

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

private:
	UFUNCTION()
	void OnPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	void ExpireNoise();

	FTimerHandle NoiseExpiry;
};
