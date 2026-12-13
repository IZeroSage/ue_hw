#pragma once

#include "Components/StaticMeshComponent.h"
#include "TorchComponent.generated.h"

class UPointLightComponent;
class UMaterialInstanceDynamic;

UCLASS()
class HW1_API UTorchComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	UTorchComponent();

	void Toggle();
	void Burn(float DeltaSeconds);
	bool Illuminates(const AActor& Target) const;
	bool IsLit() const { return bLit; }
	float GetFuelFraction() const { return Fuel / BurnTime; }

	UFUNCTION()
	void TryRefill();

protected:
	virtual void BeginPlay() override;

private:
	void UpdateLight();

	UPROPERTY(EditDefaultsOnly, Category = "Torch", meta = (ClampMin = "1", Units = "s"))
	float BurnTime = 30.f;

	UPROPERTY(VisibleInstanceOnly, Category = "Torch")
	float Fuel = 0.f;

	UPROPERTY()
	TObjectPtr<UStaticMesh> FlameMesh;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Flame;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> FlameMaterial;

	bool bLit = false;
};
