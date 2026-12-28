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
	void Open(const FString& Url);
	TSharedPtr<class SWidget> Menu;
	TSharedPtr<class SWidget> JoinBoard;
	TSharedPtr<class SWidget> HelpBoard;
	TSharedPtr<class SEditableTextBox> Address;
	TSharedPtr<class STextBlock> Status;
};
