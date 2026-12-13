#pragma once

#include "GameFramework/Actor.h"
#include "Brazier.generated.h"

UCLASS()
class HW1_API ABrazier : public AActor
{
	GENERATED_BODY()

public:
	ABrazier();
	static ABrazier* FindShelter(const AActor& Actor);

private:
	static constexpr float WardRadius = 285.f;
};
