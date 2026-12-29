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
	bool bAskLeave = false;   // the pause board is open
	/** How fast the view turns, on this PC. 1 is normal. Kept between games. */
	static float Sensitivity();
	static void SetSensitivity(float Value);
	static constexpr float MinSensitivity = .1f, MaxSensitivity = 3.f;
	float SensitivityShown = -10.f;   // when it last changed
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
	void Turning(float Step);
	void TurnFaster() { Turning(.05f); }
	void TurnSlower() { Turning(-.05f); }
	/** 1 to 6: a map while the pause board is open, otherwise the shop. */
	template <int32 N> void MapKey() { if (bAskLeave) PickMap(N); else if (N < 4) ServerBuy(N); }
	UFUNCTION(Server, Reliable) void ServerBuy(int32 Index);
	void PickMap(int32 Index);
	template <int32 N> void TimeKey() { TurnTime(N); }
	void TurnTime(int32 Index);
	/** What hunters watch while the animals hide. */
	UPROPERTY() TObjectPtr<class AHideShow> Show;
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
