#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "HuntHUD.generated.h"

enum class EIcon : uint8;

/** On the dragon map every text speaks of wizards and spells. */
FString HuntWords(const UObject* Context, const FString& Str);

UCLASS()
class AHuntHUD : public AHUD
{
	GENERATED_BODY()
public:
	AHuntHUD();
	virtual void DrawHUD() override;

private:
	float Wide(const FString& Str, float Size, bool bBold) const;
	void Text(const FString& Str, float X, float Y, float Size, FLinearColor Color, bool bCenter = false, bool bBold = true, bool bOutline = true);
	void Shade(float X, float Y, float W1, float H1, FLinearColor Color);
	void Picture(FName Name, float X, float Y, float W1, float H1, FLinearColor Color = FLinearColor::White, FVector2D UV0 = FVector2D(0, 0), FVector2D UV1 = FVector2D(1, 1));
	/** A picture stretched without spoiling its corners. Corner is their size on screen, Border their share of the picture. */
	void Box(FName Name, float X, float Y, float W1, float H1, float Corner, float Border, FLinearColor Color = FLinearColor::White);
	void Board(float X, float Y, float W1, float H1);
	void Pill(float X, float Y, float W1, float H1, float Alpha);
	void Icon(EIcon Which, float X, float Y, float Size, FLinearColor Color);
	void Bar(float X, float Y, float W1, float H1, float Fraction, FLinearColor Color);
	float Key(const FString& Label, float X, float Y, float Size);
	void Prompt(const FString& KeyName, const FString& Str, float Y, FLinearColor Color = FLinearColor(1.f, .87f, .66f));
	void Banner(const FString& Str, float Y, float Size, FLinearColor Color, EIcon Which);
	void Slot(float X, float Y, EIcon Which, const FString& KeyName, const FString& Label, float Ready, FLinearColor Color, int32 Count = -1);
	void DrawAim(const class AHunterCharacter* Hunter);
	/** The cross on the crosshair when something of ours hit, and red at the side a hit came from. */
	void DrawFeel(const class AHuntCharacter* Me);
	void DrawLobby();
	void DrawPause();
	void DrawLesson(const class AHuntLesson* Lesson);
	void DrawFame(bool bPodium);
	/** What to do right now, top left, for both teams. */
	void DrawObjective(const class AHuntCharacter* Me);
	FString Words(const FString& Str) const { return HuntWords(this, Str); }
	/** For a player who is caged or out: who is where, and whom they are watching. */
	void DrawBeast(const class AHuntCharacter* Me, const class AAnimalCharacter* Deer);
	void DrawWatch(const class AAnimalCharacter* Mine);
	/** The team's coins, the key of the shop, and what is working right now. */
	void DrawShop(const class AHuntCharacter* Me);
	/** The whole map from above, while a UAV is in the air. */
	void DrawUav(const class AHunterCharacter* Hunter);
	/** The strip at the very top: where north is, the camp for hunters, trapped friends for animals. */
	void DrawCompass(const class AHuntCharacter* Me);
	int32 CoinsSeen = -1, CoinsMore = 0;
	float CoinsAt = -10.f;
	void DrawTurning(float Y);
	/** An icon and a distance over a place. It stays at the edge of the screen when the place is out of view. */
	void Marker(const FVector& Where, EIcon Which, const FString& Name, FLinearColor Color);
	void DrawRound();
	void DrawScores(float Y);
	void DrawSplat(const class AHunterCharacter* Hunter);
	void DrawCage(const AAnimalCharacter* Deer);
	void DrawAwards();
	void DrawLock(const class AAnimalCharacter* Deer);
	UPROPERTY() TObjectPtr<class UFont> BaseFont;
	float S = 1.f;   // scale compared with a 1080p screen
	float W = 0.f, H = 0.f;
};
