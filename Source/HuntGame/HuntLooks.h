#pragma once
#include "CoreMinimal.h"
#include "WildRig.h"

struct FLowPoly;

/** What people wear. Looks never change how anybody moves or what a dart must touch, and a fur is never brighter or darker than the usual one. */
namespace HuntLooks
{
	enum class EHat : uint8 { Ranger, Beanie, Pith, Chef, Swim, Tricorn, Bucket, Banana, Crown };
	enum class EPrint : uint8 { None, Plaid, Stripes, Buttons };
	struct FOutfit { const TCHAR* Name; EHat Hat; EPrint Print; FColor Coat, Yoke, Band, Pants, Boots, Hair, Robe; bool bPack, bShorts, bBeard; };
	static constexpr int32 Outfits = 9, Furs = 5;
	const FOutfit& Outfit(int32 Index);

	/** A fur keeps the light and dark of the usual one and only turns its colour. */
	enum class EMark : uint8 { None, Patches, Stripes, Spots };
	struct FFur { const TCHAR* Name; float Keep, Red, Yellow; EMark Mark; };
	const FFur& Fur(EWild Kind, int32 Index);

	/** "DeerBody" in fur 2 is "DeerBody~2". Parts that have no looks stay as they are. */
	FName Dressed(FName Part, int32 Look);
	/** Colours a finished animal part, or the robe of a wizard. */
	void Paint(FLowPoly& M, const FString& Part, int32 Look);
	/** The five parts of a hunter. False if it is something else. */
	bool BuildHunter(const FString& Part, FLowPoly& M, int32 Look);

	// ---- Unlocked by playing, and kept on this PC
	int32 Fame();
	/** Adds fame, and says what is new. */
	TArray<FString> Earn(int32 More);
	/** How much fame a look takes. The first of each is free. */
	int32 OutfitNeeds(int32 Index);
	int32 FurNeeds(int32 Index);
	/** The fame of the next look that is still locked, or 0 when there is none. */
	int32 NextNeeds();
	inline bool HasOutfit(int32 i) { return Fame() >= OutfitNeeds(i); }
	inline bool HasFur(int32 i) { return Fame() >= FurNeeds(i); }
	int32 MyOutfit();
	int32 MyFur(EWild Kind);
	void SetOutfit(int32 Index);
	void SetFur(EWild Kind, int32 Index);
	/** The next one this player has, after the one they wear. */
	void NextOutfit();
	void NextFur(EWild Kind);
}
