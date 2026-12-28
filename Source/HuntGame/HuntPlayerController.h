#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "HuntPlayerController.generated.h"

UCLASS()
class AHuntPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaSeconds) override;
	virtual void SetupInputComponent() override;
	bool bShowScores = false;
	bool bAskLeave = false;
	/** Who this player is watching while they have no animal or hunter of their own. */
	UPROPERTY() TObjectPtr<AActor> Watching;

private:
	void Start();
	void SwitchTeam();
	void SwitchTrick() { ServerSwitchTrick(); }
	void ToggleBots();
	void NextMap();
	void Leave() { bAskLeave = !bAskLeave; }
	void ConfirmLeave();
	void NextWatched() { ++WatchIndex; }
	void ScoresOn() { bShowScores = true; }
	void ScoresOff() { bShowScores = false; }
	UFUNCTION(Server, Reliable) void ServerSwitchTeam();
	UFUNCTION(Server, Reliable) void ServerSwitchTrick();
	/** Moves the player automatically, for unattended network tests (-HuntDrive). */
	void TestDrive(float Dt);
	float NextDriveLog = 0.f;
	int32 WatchIndex = 0;
};
