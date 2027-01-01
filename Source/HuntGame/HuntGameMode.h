#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "HuntState.h"
#include "HuntGameMode.generated.h"

class AHunterCharacter;
class AAnimalCharacter;
enum class EHit : uint8;

/** Runs the rounds. Exists only on the host's PC. */
UCLASS(Config = Game)
class AHuntGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AHuntGameMode();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override {}
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

	void StartRound();
	void ToggleBots();
	/** An animal hit a hunter with a stolen dart. */
	void Drug(class AHuntCharacter* Shooter, AHunterCharacter* Hunter);
	/** A thrown dart gun hit a hunter on the head. */
	void Clonk(AAnimalCharacter* Animal, AHunterCharacter* Hunter);
	void DartHit(class AHuntCharacter* Shooter, AAnimalCharacter* Deer, EZone Zone);
	/** Pays for something in the shop and puts it into a free slot of the player. */
	bool Buy(class AHuntCharacter* Who, int32 Index);
	/** Uses what is in one of the player's slots. It stays there if it cannot be used now. */
	bool UseBag(class AHuntCharacter* Who, int32 Slot);
	/** An animal found food. */
	void Eat(AAnimalCharacter* Animal, int32 Worth, bool bRisky);
	/** Part of the beast meter, from 0 to 1. */
	void FillBeast(AAnimalCharacter* Who, float Part);
	/** The player who may become the beast says yes, or leaves it to a friend. */
	void AnswerBeast(APlayerState* Who, bool bYes);
	/** Time is up: back into the usual animal. */
	void EndBeast(AAnimalCharacter* Beast);
	/** The same player in another body, in the same place. */
	AAnimalCharacter* ChangeBody(AAnimalCharacter* Old, EWild Kind);
	void SmashCage(AAnimalCharacter* Beast);
	/** The alligator got a hunter into the water. */
	void Dunk(AAnimalCharacter* Beast, AHunterCharacter* Hunter);
	void DropGunOf(AHunterCharacter* Hunter);
	void Catch(AHunterCharacter* Hunter, AAnimalCharacter* Deer);
	/** An animal ran into, kicked, slapped or landed on a hunter. Can knock down a hunter who is alone. */
	void HitHunter(AAnimalCharacter* Animal, AHunterCharacter* Hunter, EHit Hit);
	/** Flat on the ground, and everything they carry flies off. */
	void KnockDown(AAnimalCharacter* Animal, AHunterCharacter* Hunter, const FString& News);
	/** A hunter who was just shoved hit the ground far below. */
	void Fell(AHunterCharacter* Hunter);
	/** The volcano: a wizard touched the lava, a dragon stayed in it for too long, and a spell turned some of it to rock. */
	void Burn(AHunterCharacter* Hunter);
	void Overheat(AAnimalCharacter* Dragon);
	void Freeze(AHunterCharacter* Hunter, const FVector& Where);
	/** Mud in the eyes, more or less. */
	void Splat(AAnimalCharacter* Animal, AHunterCharacter* Hunter);
	/** Opens the next map for everyone, between rounds. */
	void NextMap();
	/** Opens a map for everyone at any time. Friends stay connected. */
	void GoToMap(EWild Kind);
	void Tangle(AAnimalCharacter* Deer);
	bool IsAlone(const AHunterCharacter* Hunter) const;
	/** One more hit on a hunter. True when that was enough to go down. */
	bool Bruise(AHunterCharacter* Hunter, float Hard);
	static constexpr float BruisesDown = 3.f, BruiseSeconds = 12.f;
	/** A net from a net gun, and the bang of a rocket or of dynamite. */
	void NetHit(AHunterCharacter* Hunter, AAnimalCharacter* Animal);
	void Explode(AHunterCharacter* Hunter, const FVector& Where, bool bRocket);
	/** A dart or a bang hit one of the wild animals. Five within a minute, and the herd comes for that hunter, once. */
	void ShotWild(AHuntCharacter* Shooter, int32 Index);
	static constexpr int32 WildLimit = 5;
	static constexpr float WildSeconds = 60.f;
	/** The herd reached that hunter. */
	void Trample(AHunterCharacter* Hunter);
	/** A hunter put the cooking pot back up. */
	void FixPot(AHunterCharacter* Hunter);
	/** The host decides who owns the coins, from the next round on. */
	void SetOwnCoins(bool bOwn);
	void Rescue(AAnimalCharacter* Rescuer, AAnimalCharacter* Deer);
	/** The only animal of the round got out of the cage by itself. */
	void BreakOut(AAnimalCharacter* Animal);
	/** An animal got away with the hunters' lunch, or broke their cooking pot. */
	void EatLunch(AAnimalCharacter* Thief);
	void BreakPot(AAnimalCharacter* Animal);
	/** Out of the cage and onto a hunter's shoulders. */
	void Lift(AHunterCharacter* Hunter, AAnimalCharacter* Animal);
	/** Into the pot. Its friends have a little time to get it out. */
	void Cook(AHunterCharacter* Hunter, AAnimalCharacter* Animal);
	/** A carried animal gets away. */
	void LetGo(AAnimalCharacter* Animal, const TCHAR* News);
	/** The host moved a slider. Saved for the next game when the mouse lets go. */
	void SetTime(ETimes Which, float Seconds, bool bSave);
	static float TimeLow(ETimes Which);
	static float TimeHigh(ETimes Which);

	// ---- The list of maps to play
	static constexpr int32 LongestList = 40;
	void ListAdd(EWild Kind);
	void ListRemove(int32 Index);
	void ListMove(int32 Index, int32 Step);
	void ListClear();
	void ListRepeat();
	/** Back to the waiting screen after this round. */
	void ListStop();
	/** The host pressed Enter: starts the round or the list, or skips the rest of the results. */
	void Go();
	/** Everybody is back in the main menu: scores and the place in the list start again. */
	static void Forget();

	/** Out for the rest of this round. */
	void Remove(AAnimalCharacter* Animal, const FString& News, FName Sound);
	UPROPERTY(Config) float CookSeconds = 45.f;
	UPROPERTY(Config) float RoundSeconds = 480.f;
	UPROPERTY(Config) float HideSeconds = 60.f;
	UPROPERTY(Config) float FinalPushSeconds = 90.f;
	UPROPERTY(Config) int32 PlayersWithBots = 5;

private:
	bool UseWare(class AHuntCharacter* Who, int32 Index);
	AHuntGameState* State() const { return GetGameState<AHuntGameState>(); }
	void ListChanged();
	void ShowList();
	void PlayFromList();
	void AfterRound();
	void Travel(EWild Kind);
	int32 People() const;
	/** Scores and coins survive a change of map. */
	void Keep();
	void GiveBack(APlayerState* Who);
	friend class AHuntLesson;
public:
	/** Set while somebody plays the tutorial. */
	UPROPERTY() TObjectPtr<class AHuntLesson> Lesson;
	/** Who began this round. Animals that are cooked are gone before it ends. */
	int32 BeganHunters = 0, BeganAnimals = 0, BeganBots = 0;
private:
	static FString KeepKey(const APlayerState* Who);
	bool bArrived = false;   // on a map of the list, and nobody has pressed Enter

	void SetPhase(EHuntPhase Phase, float Seconds);
	void EndRound(EHuntTeam Winner, const FString& Why);
	void ClearPawns();
	void CountAnimals();
	void MatchBotCount();
	void GrowFood(bool bAll);
	void TickBeast(float Now);
	void TickEscape(float Now, float Dt);
	void TickCaves(float Now);
	void HurtBeast(AAnimalCharacter* Beast, int32 Much);
	float NextCave = 0.f, NextAlarm = 0.f;
	void OfferBeast(float Now);
	AAnimalCharacter* BodyOf(const APlayerState* Who) const;
	/** Dresses a new body the way its player wants. Computer players pick something for the round. */
	void Dress(class AHuntCharacter* Body, AController* C);
	void SpawnFor(AController* C, EHuntTeam Team, int32 Index, int32 TeamSize);

	/** Computer players only, with this PC watching. Used for unattended tests. */
	bool bWatchOnly = false;
	bool bAutoStart = false;
	float NextSecond = 0.f, NextFood = 0.f;
	bool bStorm = false;
	int32 PlayersJoined = 0;
	UPROPERTY() TArray<TObjectPtr<class AHuntBot>> Bots;
};
