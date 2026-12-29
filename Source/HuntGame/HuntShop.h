#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** The shop: what the whole team has in its purse, and four things to buy. The round goes on behind it. */
class SHuntShop : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SHuntShop) {}
	SLATE_END_ARGS()
	void Construct(const FArguments& Args, class AHuntPlayerController* InOwner, bool bInHunter);
private:
	class AHuntGameState* Game() const;
	TWeakObjectPtr<AHuntPlayerController> Owner;
	bool bHunter = false;
};
