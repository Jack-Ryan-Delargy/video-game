#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HuntLesson.generated.h"

class AHuntGameMode;
class AHuntBot;
class AHuntCharacter;
class AHunterCharacter;
class AAnimalCharacter;

/** The playable tutorial: one person, first as a hunter and then as a deer, with computer players who stand still. */
UCLASS()
class AHuntLesson : public AActor
{
	GENERATED_BODY()
public:
	/** Runs instead of the rules of a round. */
	void Step(AHuntGameMode* GM, float Dt);
	/** Enter: on to the next thing. */
	void Skip();
	struct FTask { const TCHAR* Title; const TCHAR* Text; bool bHunter; };
	static const TArray<FTask>& Tasks();
	int32 At = -1;
	bool IsOver() const { return At >= Tasks().Num() - 1; }
	const FTask& Now() const { return Tasks()[FMath::Clamp(At, 0, Tasks().Num() - 1)]; }
	/** Where to go for it. False if it can be done anywhere. */
	bool Spot(FVector& Where) const;
	/** Seconds since the last thing was done, for the check mark. */
	float SinceDone() const { return GetWorld()->GetTimeSeconds() - DoneAt; }
private:
	void Begin(int32 Index);
	bool IsDone() const;
	void Drive(float Dt);
	AHuntCharacter* Swap(bool bHunter);
	AAnimalCharacter* Puppet(const FVector& Where);
	AHunterCharacter* Me() const;
	AAnimalCharacter* Deer() const;
	UPROPERTY() TObjectPtr<AHuntGameMode> Rules;
	UPROPERTY() TObjectPtr<AAnimalCharacter> Friend;
	UPROPERTY() TObjectPtr<AHunterCharacter> Dummy;
	FVector Goal = FVector::ZeroVector;
	float StepAt = 0.f, DoneAt = -10.f, Held = 0.f;
	int32 Before = 0;
	bool bDone = false;
};
