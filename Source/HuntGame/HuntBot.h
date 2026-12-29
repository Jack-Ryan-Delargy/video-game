#pragma once
#include "CoreMinimal.h"
#include "AIController.h"
#include "HuntBot.generated.h"

class AHuntCharacter;
class AHunterCharacter;
class AAnimalCharacter;

/** A simple computer player that can take either side. Runs only on the host's PC. */
UCLASS()
class AHuntBot : public AAIController
{
	GENERATED_BODY()
public:
	AHuntBot();
	virtual void Tick(float DeltaSeconds) override;

private:
	void PlayHunter(AHunterCharacter* Me, float Dt);
	void PlayDeer(AAnimalCharacter* Me, float Dt);
	void PlayBeast(AAnimalCharacter* Me, float Dt);
	float HeldSince = 0.f, CageUntil = 0.f;
	/** Walks towards a point, stepping around trees and rocks. */
	void Steer(ACharacter* Me, const FVector& Goal, float Dt);
	/** In the groundhogs' hill: finds the way through the tunnels. */
	void Tunnel(ACharacter* Me, const FVector& Goal, float Dt);
	TArray<FVector> Way;
	int32 WayAt = 0;
	FVector WayTo = FVector::ZeroVector;
	float NextWay = 0.f;
	bool Trick(AAnimalCharacter* Me, const AHunterCharacter* Target, float Away);
	float DiveUntil = 0.f, NextDive = 0.f;
	/** Spends coins now and then on something that helps right now. */
	bool Shop(AHuntCharacter* Me, int32 Index);
	float NextShop = 0.f;
	float NextErrand = 0.f, SmokeUntil = 0.f, NextSmoke = 0.f;
	int32 Errand = 9;   // 0: the lunch, 1: the pot
	bool CanSee(const APawn* Me, const APawn* Them) const;
	FVector RandomSpot(const FVector& Near, float Radius) const;

	FVector Goal = FVector::ZeroVector;
	float GoalUntil = 0.f;
	float PauseUntil = 0.f;
	float AlertUntil = 0.f;
	float BraveUntil = 0.f;
	float NextMood = 0.f;
	float NextTrick = 0.f;
	bool bWantsTree = false;
	float AimSince = 0.f;
	float NextShot = 0.f;
	float StuckTime = 0.f;
	float DodgeUntil = 0.f;
	float DodgeYaw = 0.f;
	float SideBias = 1.f;
	FVector LastSeen = FVector::ZeroVector;
	float LastSeenTime = -100.f;
	TWeakObjectPtr<AAnimalCharacter> Prey;
};
