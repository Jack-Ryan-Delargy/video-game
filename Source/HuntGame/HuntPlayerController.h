#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "HuntPlayerController.generated.h"

UCLASS()
class AHuntPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	bool MayBeBeast() const;
	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaSeconds) override;
	virtual void SetupInputComponent() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	bool bShowScores = false;
	bool bAskLeave = false;   // the pause board is open
	bool bShop = false;
	bool bKeys = false;       // choosing keys
	void BuyWare(int32 Index) { ServerBuy(Index); }
	/** Is there anything this player could buy for right now? */
	bool CanShop() const;
	/** How fast the view turns, on this PC. 1 is normal. Kept between games. */
	static float Sensitivity();
	static void SetSensitivity(float Value);
	static constexpr float MinSensitivity = .1f, MaxSensitivity = 3.f;
	float SensitivityShown = -10.f;   // when it last changed
	/** Caged or in the pot, and watching the others for now. */
	bool bSpectate = false;
	/** Somebody else is on the screen: a caged player chose to look, or this player is out. */
	bool CanSpectate() const;
	/** Who this player is watching while they are caged or out. */
	UPROPERTY() TObjectPtr<AActor> Watching;

private:
	void Start();
	void SwitchTeam();
	/** Before the hunt it swaps a deer's trick. A wizard freezes lava with the same key. */
	void SwitchTrick();
	UFUNCTION(Server, Reliable) void ServerBeast(bool bYes);
	void ToggleBots();
	void NextMap();
	/** Esc closes whatever is on top, or opens the pause board. */
	void Leave() { if (bKeys) bKeys = false; else if (bShop) bShop = false; else bAskLeave = !bAskLeave; }
	void ToggleShop() { bShop = !bShop && CanShop(); }
	void OpenKeys() { if (bAskLeave) bKeys = true; }
	void ConfirmLeave();
	void Turning(float Step);
	void TurnFaster() { Turning(.05f); }
	void TurnSlower() { Turning(-.05f); }
	/** 1 to 6: a map while the pause board is open. 1 to 4: something from the open shop. */
	template <int32 N> void MapKey() { if (bShop) { if (N < 4) ServerBuy(N); } else if (bAskLeave && !bKeys) PickMap(N); }
	UFUNCTION(Server, Reliable) void ServerBuy(int32 Index);
	void PickMap(int32 Index);
	/** Boards that need the mouse. The sliders and the map list: on the waiting screen, and for the host also behind Esc. */
	void TickBoards();
	void ShowBoard(TSharedPtr<class SWidget>& Board, bool bShow, TFunctionRef<TSharedRef<class SWidget>()> Make);
	TSharedPtr<class SWidget> Setup, ShopBoard, KeysBoard;
	bool bMouse = false;
	/** What hunters watch while the animals hide. */
	UPROPERTY() TObjectPtr<class AHideShow> Show;
public:
	/** The three best players, after a round. */
	UPROPERTY() TObjectPtr<class APodium> Podium;
private:
	void NextWatched() { if (Watching) ++WatchIndex; }
	void LastWatched() { if (Watching) --WatchIndex; }
	void ToggleSpectate();
	/** With no animal or hunter of our own, the mouse still turns the view. */
	void WatchTurn(float V);
	void WatchLook(float V);
	UPROPERTY() TObjectPtr<class AWatchCam> WatchCam;
	FRotator CageLook = FRotator::ZeroRotator;
	void ScoresOn() { bShowScores = true; }
	void ScoresOff() { bShowScores = false; }
	UFUNCTION(Server, Reliable) void ServerSwitchTeam();
	UFUNCTION(Server, Reliable) void ServerSwitchTrick();
	/** Moves the player automatically, for unattended network tests (-HuntDrive). */
	void TestDrive(float Dt);
	float NextDriveLog = 0.f;
	int32 WatchIndex = 0;
};
