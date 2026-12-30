#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Screen shake, graphics, and what the player wears. In the menu's settings, and behind Esc in a game. */
class SHuntOptions : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SHuntOptions) {}
	SLATE_END_ARGS()
	void Construct(const FArguments& Args, class UHuntArt* Art, class AHuntPlayerController* InGame);
};

/** The menu's wardrobe: two stands that turn slowly, and buttons for every look. */
class SHuntWardrobe : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SHuntWardrobe) {}
	SLATE_END_ARGS()
	void Construct(const FArguments& Args, class UHuntArt* Art);
	/** Which animal is on the stand. */
	static int32 Animal;
private:
	void Fill();
	class UHuntArt* Pictures = nullptr;
	TSharedPtr<class SVerticalBox> Coats, Pelts;
};
