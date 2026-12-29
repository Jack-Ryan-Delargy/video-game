#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "AnimalCharacter.h"
#include "LowPoly.h"
#include "HuntState.generated.h"

UENUM()
enum class EHuntPhase : uint8 { Lobby, Hide, Hunt, FinalPush, Results };

UENUM()
enum class EHuntTeam : uint8 { None, Hunters, Animals };

enum class ETimes : uint8 { Hide, Round, Final, Cook };
/** What coins buy in the shop. */
struct FWare { EIcon Icon; const TCHAR* Name; int32 Price; const TCHAR* Tip; };
static constexpr int32 WareCount = 4;
enum class EHunterWare : uint8 { Whistle, Trap, Uav, Reload };
enum class EAnimalWare : uint8 { Key, Decoy, Boost, Smoke };
const FWare& Ware(bool bHunter, int32 Index);

UCLASS()
class AHuntPlayerState : public APlayerState
{
	GENERATED_BODY()
public:
	AHuntPlayerState() { NetUpdateFrequency = 10.f; }
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	void AddPoints(int32 N) { Points += N; }
	/** Into the purse of this player's team. */
	void AddCoins(int32 N);

	UPROPERTY(Replicated) EHuntTeam Team = EHuntTeam::None;
	UPROPERTY(Replicated) EHuntTeam Wish = EHuntTeam::None;
	/** What Q does when this player is a deer: the bush or the bounce. */
	UPROPERTY(Replicated) ETrick DeerTrick = ETrick::Bush;
	UPROPERTY(Replicated) int32 Points = 0;
	UPROPERTY(Replicated) int32 Catches = 0;
	UPROPERTY(Replicated) int32 Rescues = 0;
	UPROPERTY(Replicated) bool bOut = false;
	/** Out because nobody came to the pot in time. */
	UPROPERTY(Replicated) bool bSoup = false;
	// Server only
	int32 TimesCaught = 0;
	int32 LastHunterRound = 0;
	float NextBuy = 0.f;
};

UCLASS()
class AHuntGameState : public AGameStateBase
{
	GENERATED_BODY()
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	bool IsRoundRunning() const { return Phase == EHuntPhase::Hide || Phase == EHuntPhase::Hunt || Phase == EHuntPhase::FinalPush; }
	/** How many hunters the next round has: whoever asked to hunt, always leaving one player on each side. */
	int32 HuntersFor(int32 Players) const;
	/** Everyone in the next round, with the computer players. */
	int32 NextPlayers() const;
	float SecondsLeft() const { return FMath::Max(0.f, PhaseEnds - float(GetServerWorldTimeSeconds())); }

	/** Shows a line of text on every player's screen, with a sound. */
	UFUNCTION(NetMulticast, Reliable) void Announce(const FString& Text, FName Sound);
	UFUNCTION(NetMulticast, Reliable) void NewRound();
	/** Someone shot a wild kangaroo. */
	UFUNCTION(NetMulticast, Reliable) void WildDown(int32 Index, float Until);

	/** Coins belong to the whole team, and stay from round to round. */
	UPROPERTY(Replicated) int32 HunterCoins = 0;
	UPROPERTY(Replicated) int32 AnimalCoins = 0;
	int32 Purse(bool bHunters) const { return bHunters ? HunterCoins : AnimalCoins; }
	int32& Purse(bool bHunters) { return bHunters ? HunterCoins : AnimalCoins; }
	UPROPERTY(Replicated) EHuntPhase Phase = EHuntPhase::Lobby;
	UPROPERTY(Replicated) float PhaseEnds = 0.f;
	/** When the whole round ends. During Hunt this is later than PhaseEnds. */
	UPROPERTY(Replicated) float RoundEnds = 0.f;
	UPROPERTY(Replicated) int32 Round = 0;
	UPROPERTY(Replicated) int32 AnimalsFree = 0;
	UPROPERTY(Replicated) int32 AnimalsTotal = 0;
	/** The hunters' map shows every animal until this time. */
	UPROPERTY(Replicated) float UavUntil = 0.f;
	static constexpr float UavSeconds = 7.f;
	/** Time limits in seconds, in the order of ETimes. The host changes them, and they count from the next round. */
	UPROPERTY(Replicated) TArray<int32> Times;
	int32 TimeOf(ETimes Which) const { return Times.IsValidIndex(int32(Which)) ? Times[int32(Which)] : 60; }
	/** The maps to play, one round each, in this order. Empty: every round is on the same map. */
	UPROPERTY(Replicated) TArray<uint8> Playlist;
	/** The round of the list that is on now, or that comes next while everybody waits. */
	UPROPERTY(Replicated) int32 PlayPos = 0;
	/** Going through the list by itself. */
	UPROPERTY(Replicated) bool bPlaying = false;
	UPROPERTY(Replicated) bool bLoop = false;
	/** On a new map the round starts by itself at this time. 0: the host starts it. Below 0: friends are still loading. */
	UPROPERTY(Replicated) float StartsAt = 0.f;
	/** What comes after this round: a map, or one of these. */
	static constexpr int32 SameMap = -2, WaitingScreen = -1;
	int32 NextUp() const;
	UPROPERTY(Replicated) EHuntTeam Winner = EHuntTeam::None;
	UPROPERTY(Replicated) bool bBots = true;
	UPROPERTY(Replicated) int32 PlayersWithBots = 5;
	UPROPERTY(Replicated) FString HostAddress;

	struct FLine { FString Text; float Time; };
	TArray<FLine> Feed;
};
