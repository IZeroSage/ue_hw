#include "GuardAIController.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GuardCharacter.h"
#include "NavigationSystem.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Hearing.h"
#include "Perception/AISense_Sight.h"
#include "TimerManager.h"

namespace
{
	constexpr float PatrolSpeed = 270.f;
	constexpr float ChaseSpeed = 610.f;
	constexpr float InvestigationTimeout = 16.f;
}

AGuardAIController::AGuardAIController()
{
	auto* Perception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("GuardPerception"));
	auto* Sight = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("Sight"));
	Sight->SightRadius = 1250.f;
	Sight->LoseSightRadius = 1600.f;
	Sight->PeripheralVisionAngleDegrees = 65.f;
	Sight->DetectionByAffiliation.bDetectNeutrals = true;
	Sight->SetMaxAge(2.f);

	auto* Hearing = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("Hearing"));
	Hearing->HearingRange = 1500.f;
	// Hearing compares team IDs, so the unteamed guard and player count as friendly.
	Hearing->DetectionByAffiliation = FAISenseAffiliationFilter(true, true, true);
	Hearing->SetMaxAge(1.f);

	Perception->ConfigureSense(*Sight);
	Perception->ConfigureSense(*Hearing);
	Perception->SetDominantSense(Sight->GetSenseImplementation());
	Perception->OnTargetPerceptionUpdated.AddDynamic(this, &AGuardAIController::OnPerceptionUpdated);
	SetPerceptionComponent(*Perception);
}

void AGuardAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	const AGuardCharacter* Guard = Cast<AGuardCharacter>(InPawn);
	if (!Guard || !Guard->BehaviorTree)
	{
		return;
	}

	UBlackboardComponent* Board = nullptr;
	if (UseBlackboard(Guard->BehaviorTree->BlackboardAsset, Board))
	{
		Board->SetValueAsVector(GuardBlackboard::HomeLocation, Guard->GetNavAgentLocation());
		RunBehaviorTree(Guard->BehaviorTree);
	}
}

void AGuardAIController::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(NoiseExpiry);
	Super::OnUnPossess();
}

void AGuardAIController::OnPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	UBlackboardComponent* Board = GetBlackboardComponent();
	AGuardCharacter* Guard = Cast<AGuardCharacter>(GetPawn());
	const APawn* Player = Cast<APawn>(Actor);
	if (!Board || !Guard || !Player || !Player->IsPlayerControlled())
	{
		return;
	}

	if (Stimulus.Type == UAISense::GetSenseID<UAISense_Sight>())
	{
		if (Stimulus.WasSuccessfullySensed())
		{
			Board->SetValueAsObject(GuardBlackboard::TargetActor, Actor);
			Guard->GetCharacterMovement()->MaxWalkSpeed = ChaseSpeed;
			GetWorldTimerManager().ClearTimer(NoiseExpiry);
			ExpireNoise();
		}
		else if (Board->GetValueAsObject(GuardBlackboard::TargetActor) == Actor)
		{
			Board->ClearValue(GuardBlackboard::TargetActor);
			Guard->GetCharacterMovement()->MaxWalkSpeed = PatrolSpeed;
		}
		return;
	}

	if (Stimulus.Type != UAISense::GetSenseID<UAISense_Hearing>() || !Stimulus.WasSuccessfullySensed()
		|| Stimulus.Tag != TEXT("Sprint") || Board->GetValueAsObject(GuardBlackboard::TargetActor)
		|| Board->GetValueAsBool(GuardBlackboard::HeardNoise))
	{
		return;
	}

	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation Location;
	if (Nav && Nav->ProjectPointToNavigation(Stimulus.StimulusLocation, Location, FVector(140.f, 140.f, 250.f)))
	{
		Board->SetValueAsVector(GuardBlackboard::NoiseLocation, Location.Location);
		Board->ClearValue(GuardBlackboard::SearchLocation);
		Board->SetValueAsBool(GuardBlackboard::HeardNoise, true);
		GetWorldTimerManager().SetTimer(NoiseExpiry, this, &AGuardAIController::ExpireNoise, InvestigationTimeout);
	}
}

void AGuardAIController::ExpireNoise()
{
	if (UBlackboardComponent* Board = GetBlackboardComponent())
	{
		Board->SetValueAsBool(GuardBlackboard::HeardNoise, false);
	}
}
