// Playing with friends over the internet, through Steam. Without Steam, a game on the same Wi-Fi still works.
#pragma once
#include "CoreMinimal.h"

namespace HuntSteam
{
	/** Steam is open and somebody is signed in. */
	bool Ready();
	/** This player's own join code, such as "K7QF-2MXA". It never changes. */
	FString MyCode();
	/** This player's name on Steam. */
	FString MyName();
	/** Turns a join code or a network address into something to travel to. Empty if it has a typing mistake. */
	FString Address(const FString& Typed);

	struct FHost { FString Name, Address, Map; };
	/** Steam friends who are hosting this game right now. */
	TArray<FHost> FriendsHosting();
	/** Tells friends that this player hosts on a map, or no longer does (empty). */
	void SetHosting(const FString& Map);

	/** Only for tests on one PC (-server -HuntSteamTest): gives a server its own Steam number, so that a game can join it through Steam. */
	void TestServer();

	/** Keeps the reason when a connection fails, so that the menu can show it. */
	void WatchForProblems();
	/** Why the last game ended, once. */
	FString TakeProblem();
}
