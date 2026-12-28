#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "HuntState.h"
#include "HuntGameMode.generated.h"

class AHunterCharacter;
class ADeerCharacter;

/** Runs the rounds. Exists only on the host's PC. */
UCLASS(Config = Game)
class AHuntGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AHuntGameMode();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override {}
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

	void StartRound();
	void ToggleBots();
	void DartHit(AHunterCharacter* Hunter, ADeerCharacter* Deer);
	void Catch(AHunterCharacter* Hunter, ADeerCharacter* Deer);
	/** A headbutt, or a jump from above (bHeavy). Can knock down a hunter who is alone. */
	void HitHunter(ADeerCharacter* Deer, AHunterCharacter* Hunter, bool bHeavy);
	void Tangle(ADeerCharacter* Deer);
	bool IsAlone(const AHunterCharacter* Hunter) const;
	void Rescue(ADeerCharacter* Rescuer, ADeerCharacter* Deer);

	UPROPERTY(Config) float RoundSeconds = 480.f;
	UPROPERTY(Config) float HideSeconds = 60.f;
	UPROPERTY(Config) float FinalPushSeconds = 90.f;
	UPROPERTY(Config) int32 PlayersWithBots = 5;

private:
	AHuntGameState* State() const { return GetGameState<AHuntGameState>(); }
	void SetPhase(EHuntPhase Phase, float Seconds);
	void EndRound(EHuntTeam Winner, const FString& Why);
	void ClearPawns();
	void CountAnimals();
	void MatchBotCount();
	void SpawnFor(AController* C, EHuntTeam Team, int32 Index, int32 TeamSize);

	/** Computer players only, with this PC watching. Used for unattended tests. */
	bool bWatchOnly = false;
	bool bAutoStart = false;
	float NextSecond = 0.f;
	int32 PlayersJoined = 0;
	UPROPERTY() TArray<TObjectPtr<class AHuntBot>> Bots;
};
