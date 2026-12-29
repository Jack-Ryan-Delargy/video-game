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

/** Once a round the animals can fill a meter, and one of them turns into the beast of the map. */
UENUM()
enum class EBeast : uint8 { Filling, Choosing, Loose, Done };

enum class ETimes : uint8 { Hide, Round, Final, Cook };
/** What coins buy in the shop. */
struct FWare { EIcon Icon; const TCHAR* Name; int32 Price; const TCHAR* Tip; };
static constexpr int32 WareCount = 4;
enum class EHunterWare : uint8 { Whistle, Trap, Uav, Reload };
enum class EAnimalWare : uint8 { Key, Decoy, Boost, Smoke };
const FWare& Ware(bool bHunter, int32 Index);

/** What a player did this round, for the silly awards. Only the host counts. */
struct FHuntTally { int32 Shots = 0, Hits = 0, Shoves = 0, Food = 0, Lunches = 0, Pots = 0, Taunts = 0, Caught = 0, Downs = 0, Breakouts = 0, Spent = 0, Fooled = 0, PointsBefore = 0, RescuesBefore = 0; };

USTRUCT()
struct FHuntAward
{
	GENERATED_BODY()
	UPROPERTY() FString Title;
	UPROPERTY() FString Who;
	UPROPERTY() FString Detail;
	UPROPERTY() bool bHunter = false;
};

UCLASS()
class AHuntPlayerState : public APlayerState
{
	GENERATED_BODY()
public:
	AHuntPlayerState() { NetUpdateFrequency = 10.f; }
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	void AddPoints(int32 N) { Points += N; }
	/** Into the purse of this player's team. */
	void AddCoins(float N);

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
	int32 LastHunterRound = 0, LastBeastRound = -9;
	/** How much of the beast meter this player filled, and whether they let somebody else have it. */
	float BeastFill = 0.f;
	bool bBeastPass = false;
	float NextBuy = 0.f;
	FHuntTally Tally;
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

	UPROPERTY(Replicated) float BeastMeter = 0.f;
	UPROPERTY(Replicated) EBeast BeastStage = EBeast::Filling;
	/** Who may become it now, or is it. */
	UPROPERTY(Replicated) TObjectPtr<APlayerState> BeastWho;
	UPROPERTY(Replicated) float BeastChoiceEnds = 0.f;
	/** Not before this time. */
	UPROPERTY(Replicated) float BeastFrom = 0.f;
	static constexpr float BeastChoice = 9.f, BeastWait = 120.f;

	/** Coins belong to the whole team. Both start every round with nothing. */
	UPROPERTY(Replicated) int32 HunterCoins = 0;
	UPROPERTY(Replicated) int32 AnimalCoins = 0;
	int32 Purse(bool bHunters) const { return bHunters ? HunterCoins : AnimalCoins; }
	int32& Purse(bool bHunters) { return bHunters ? HunterCoins : AnimalCoins; }
	/** What each team earned this round, spent or not, and the most it can earn. */
	UPROPERTY(Replicated) int32 HunterEarned = 0;
	UPROPERTY(Replicated) int32 AnimalEarned = 0;
	UPROPERTY(Replicated) int32 HunterMost = 150;
	UPROPERTY(Replicated) int32 AnimalMost = 120;
	/** What food, lunch and the pot are worth, compared with a round of four animals. */
	UPROPERTY(Replicated) float FoodRate = 1.f;
	static constexpr int32 LunchPays = 15, PotPays = 15;
	/** An animal broke the cooking pot, and it works again at this time. It cannot break again until a while after that. */
	UPROPERTY(Replicated) float PotFixedAt = -100.f;
	static constexpr float PotBreak = 40.f, PotRest = 50.f;
	bool IsPotBroken() const { return float(GetServerWorldTimeSeconds()) < PotFixedAt; }
	/** For the end of the round: up to four silly prizes, and the three best players. */
	UPROPERTY(Replicated) TArray<FHuntAward> Awards;
	UPROPERTY(Replicated) TArray<FHuntAward> Podium;
	void GiveAwards();
	bool ShowsPodium() const { return Phase == EHuntPhase::Results && Podium.Num() > 0 && SecondsLeft() > 9.f; }
	int32 Earned(bool bHunters) const { return bHunters ? HunterEarned : AnimalEarned; }
	int32 Most(bool bHunters) const { return bHunters ? HunterMost : AnimalMost; }
	/** What something costs now. The UAV takes about three quarters of all that the hunters can earn in a round, so they get it once at most. */
	int32 Price(bool bHunters, int32 Index) const { return bHunters && Index == int32(EHunterWare::Uav) ? FMath::RoundToInt(HunterMost * .73f / 5.f) * 5 : Ware(bHunters, Index).Price; }
	/** Host: empties both purses and works out the limits and rates that keep these team sizes even. */
	void NewPurses(int32 Hunters, int32 Animals, float Seconds);
	/** Host: into the purse, up to the limit. Parts of a coin are kept until they make a whole one. */
	void Earn(bool bHunters, float Coins);
	// Host only
	float HunterRate = 1.f;
	int32 HuntersAtStart = 1, AnimalsAtStart = 4;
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
	/** The groundhogs' hill: when each wall of loose dirt closes again, and when each plugged hole opens. */
	/** Groundhogs with many hunters after them rest less between two digs and two holes, and a big team of them rests more. */
	UPROPERTY(Replicated) float DigRest = 1.f;
	/** Seconds between two smoke bombs of one hunter. Longer when many hunters share few groundhogs. */
	UPROPERTY(Replicated) float SmokeRest = 45.f;
	UPROPERTY(Replicated) TArray<float> WallsUntil;
	UPROPERTY(Replicated) TArray<float> PlugsUntil;
	static constexpr float WallSeconds = 22.f, PlugSeconds = 25.f;
	bool IsWallOpen(int32 Wall, float Margin = 0.f) const { return WallsUntil.IsValidIndex(Wall) && float(GetServerWorldTimeSeconds()) < WallsUntil[Wall] - Margin; }
	bool IsPlugged(int32 Hole) const { return PlugsUntil.IsValidIndex(Hole) && float(GetServerWorldTimeSeconds()) < PlugsUntil[Hole]; }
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
private:
	float Part[2] = {0.f, 0.f};
};
