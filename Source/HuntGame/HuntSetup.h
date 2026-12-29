#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class AHuntPlayerController;

/** The board on the waiting screen: a slider for each time limit, and the list of maps to play. Guests see it, the host changes it. */
class SHuntSetup : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SHuntSetup) {}
	SLATE_END_ARGS()
	void Construct(const FArguments& Args, AHuntPlayerController* InOwner, bool bInHost);
	virtual void Tick(const FGeometry& Geometry, const double Now, const float Dt) override;
private:
	class AHuntGameState* Game() const;
	class AHuntGameMode* Rules() const;
	void Refill();
	TWeakObjectPtr<AHuntPlayerController> Owner;
	bool bHost = false;
	int32 Shown = -1;
	FString Seen = TEXT("?");
	TSharedPtr<class SHorizontalBox> Row;
	TSharedPtr<class SScrollBox> Scroll;
};
