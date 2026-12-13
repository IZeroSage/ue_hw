#pragma once

#include "GameFramework/Character.h"
#include "GuardCharacter.generated.h"

class UBehaviorTree;
class UMaterialInstanceDynamic;
class UMaterialInterface;

UCLASS()
class HW1_API AGuardCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AGuardCharacter();
	virtual void Tick(float DeltaSeconds) override;
	void SetTorchExposure(bool bExposed);

	static constexpr float MaxHealth = 100.f;

	UPROPERTY(EditAnywhere, Category = "Guard")
	TObjectPtr<UBehaviorTree> BehaviorTree;

	UPROPERTY(EditAnywhere, Category = "Guard")
	TObjectPtr<UMaterialInterface> GhostMaterial;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Guard")
	float Health = MaxHealth;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Guard")
	float Dissolve = 0.f;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GhostMID;

	bool bInTorchlight = false;
};
