#pragma once
#include "CoreMinimal.h"

/** What this PC remembers between games: small choices, kept in the player's own settings file. */
namespace HuntPrefs
{
	float Get(const TCHAR* Name, float Usual);
	int32 GetInt(const TCHAR* Name, int32 Usual);
	void Set(const TCHAR* Name, float Value);
	void SetInt(const TCHAR* Name, int32 Value);
	/** Writes the file. Sliders call this when the mouse lets go, everything else at once. */
	void Save();
}
