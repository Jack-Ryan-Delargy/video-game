#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Widgets/SCompoundWidget.h"

/** Everything a player can put on another key. */
enum class EAct : uint8 { Forward, Back, Left, Right, Jump, Sprint, Sneak, Interact, Fire, Zoom, Trick, Special, Taunt, Spectate, Shop, Scores, Team, Swap, Item1, Item2, Item3, Count };

/** The keys this player picked, kept on this PC. */
namespace HuntKeys
{
	/** Puts the saved keys to work. Safe to call often. */
	void Load();
	FKey Get(EAct Act);
	/** If another action had this key, the two swap. */
	void Set(EAct Act, FKey Key);
	void Reset();
	bool Allowed(FKey Key);
	/** Short enough for a key picture: "Space", "Click", "Caps". */
	FString Name(EAct Act);
	const TCHAR* What(EAct Act);
	/** Puts the player's own keys into a text: "Press {Jump}". */
	/** For tests: -HuntClicks=5_c_.2_.6+7_d_.1_.5_.2_.5+9_k_F clicks, drags and presses keys at those seconds (places are parts of the screen). */
	void TestClicks(UWorld* World);
	FString Fill(const FString& Text);
}

/** The list of keys. Click one, then press the new key. */
class SHuntKeys : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SHuntKeys) {}
	SLATE_END_ARGS()
	void Construct(const FArguments& Args, class UHuntArt* Art, bool bInGame);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	bool IsWaiting() const { return Waiting != EAct::Count; }
private:
	FReply Take(FKey Key);
	EAct Waiting = EAct::Count;
	bool bGame = false;
};
