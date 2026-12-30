#pragma once
#include "CoreMinimal.h"

/** What this PC remembers between games: small choices, kept in the player's own Windows folder so that a new version of the game still has them. */
namespace HuntPrefs
{
	/** The file they are in. */
	const FString& File();
	float Get(const TCHAR* Name, float Usual);
	int32 GetInt(const TCHAR* Name, int32 Usual);
	void Set(const TCHAR* Name, float Value);
	void SetInt(const TCHAR* Name, int32 Value);
	/** Writes the file. Sliders call this when the mouse lets go, everything else at once. */
	void Save();
}
