#pragma once
#include "CoreMinimal.h"

/** One line for every finished round, in a small file on the host's own PC. No names, and nothing is sent anywhere. */
namespace HuntRecord
{
	struct FRound
	{
		FString Map, Winner, Why;
		int32 Hunters = 0, Animals = 0, Bots = 0, Free = 0, HunterCoins = 0, AnimalCoins = 0, Lasted = 0, Limit = 0;
	};
	void Write(const FRound& R);
}
