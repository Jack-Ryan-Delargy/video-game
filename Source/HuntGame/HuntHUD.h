#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "HuntHUD.generated.h"

UCLASS()
class AHuntHUD : public AHUD
{
	GENERATED_BODY()
public:
	AHuntHUD();
	virtual void DrawHUD() override;

private:
	void Text(const FString& S, float X, float Y, float Size, FLinearColor Color, bool bCenter = false, bool bBold = true);
	void Panel(float X, float Y, float W, float H, float Alpha = .55f);
	void Bar(float X, float Y, float W, float H, float Fraction, FLinearColor Color);
	void DrawLobby();
	void DrawRound();
	void DrawScores(float Y);
	void DrawLock(const class ADeerCharacter* Deer);
	UPROPERTY() TObjectPtr<class UFont> BaseFont;
	float S = 1.f;   // scale compared with a 1080p screen
	float W = 0.f, H = 0.f;
};
