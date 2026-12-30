#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "MenuGameMode.generated.h"

UCLASS()
class AMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AMenuGameMode();
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override {}
};

UCLASS()
class AMenuPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
	void Join(const FString& Typed);
	void Open(const FString& Url);
	void PickMap(bool bHost, TFunction<void(TSharedPtr<class SWidget>&)> Toggle);
	TSharedPtr<class SWidget> Menu;
	TSharedPtr<class SWidget> JoinBoard;
	TSharedPtr<class SWidget> HelpBoard;
	TSharedPtr<class SWidget> MapBoard;
	TSharedPtr<class SWidget> SettingsBoard;
	TSharedPtr<class SWidget> CreditsBoard;
	TSharedPtr<class SWidget> Wardrobe;
	/** The logo and the buttons. They make room for the two stands of the wardrobe. */
	TSharedPtr<class SWidget> Buttons;
	void DressStands();
	UPROPERTY() TObjectPtr<class AHuntCharacter> Stands[2];
	int32 StandShows = -1;
	/** Chosen "Host a game": the map opens for friends. */
	bool bHosting = false;
	TSharedPtr<class STextBlock> MapTitle;
	TSharedPtr<class SEditableTextBox> Address;
	TSharedPtr<class STextBlock> Status;
	/** Steam friends who are hosting, each with a button to join them. */
	TSharedPtr<class SVerticalBox> Hosts;
	void ListHosts();
	FString ShownHosts = TEXT("?");
	float NextList = 0.f;
	/** Host for the same Wi-Fi only, without Steam. */
	bool bLan = false;
};
