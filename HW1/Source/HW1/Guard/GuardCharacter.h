#pragma once

#include "GameFramework/Character.h"
#include "GuardCharacter.generated.h"

class UBehaviorTree;

UCLASS()
class HW1_API AGuardCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AGuardCharacter();

	UPROPERTY(EditAnywhere, Category = "Guard")
	TObjectPtr<UBehaviorTree> BehaviorTree;
};
