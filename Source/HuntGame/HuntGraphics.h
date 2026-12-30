#pragma once
#include "CoreMinimal.h"

/** How nice the picture is. Plants and everything else to hide behind look the same on every level, so that nobody can see more by choosing a worse picture. */
namespace HuntGraphics
{
	static constexpr int32 Auto = -1, Levels = 4;
	const TCHAR* Name(int32 Level);
	/** What the player chose: a level, or Auto. */
	int32 Choice();
	void Choose(int32 Level);
	/** The level in use. */
	int32 Now();
	/** Once at the start. The first time, a short test finds the right level for this PC. */
	void Begin();
	/** Each frame of a game: on Auto it takes a level less when the PC cannot keep up. */
	void Watch(float RealSeconds, bool bCounts);
}
