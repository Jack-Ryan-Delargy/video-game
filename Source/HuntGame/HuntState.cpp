#include "HuntState.h"
#include "WildWorld.h"
#include "Herd.h"
#include "HuntArms.h"
#include "HuntGame.h"
#include "LowPoly.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

const FWare& Ware(bool bHunter, int32 Index)
{
	static const FWare Hunters[MostWares] = {
		{EIcon::Whistle, TEXT("Whistle"), 10, TEXT("Every animal nearby yelps, and you see where.")}, {EIcon::Net, TEXT("Extra trap"), 15, TEXT("One more, right where you stand.")}, {EIcon::Drone, TEXT("UAV"), 30, TEXT("A map of every animal for 7 seconds. The whole team sees it.")}, {EIcon::Reload, TEXT("Fast reload"), 20, TEXT("Reload in half the time for 40 seconds.")},
		{EIcon::Aim, TEXT("Net gun"), 45, TEXT("Three shots. Each one wraps up whoever it hits.")}, {EIcon::Flame, TEXT("RPG"), 135, TEXT("One rocket. Every animal near the bang falls asleep.")}, {EIcon::Star, TEXT("Dynamite"), 15, TEXT("Blows open caved-in tunnels and loose dirt.")}};
	static const FWare Animals[MostWares] = {
		{EIcon::Key, TEXT("One-pin lock"), 20, TEXT("The next lock you pick has one pin instead of three.")}, {EIcon::Decoy, TEXT("Decoy"), 15, TEXT("A copy of you runs off to fool the hunters.")}, {EIcon::Bolt, TEXT("Speed boost"), 10, TEXT("Run much faster for 5 seconds.")}, {EIcon::Smoke, TEXT("Smoke bomb"), 15, TEXT("A cloud that nobody can see through.")}};
	return (bHunter ? Hunters : Animals)[FMath::Clamp(Index, 0, WareCount(bHunter) - 1)];
}

int32 WareCount(bool bHunter) { return !bHunter ? 4 : AWildWorld::Kind == EWild::Burrow ? 7 : 6; }

int32 AHuntGameState::Price(bool bHunters, int32 Index) const
{
	if (bHunters && Index == int32(EHunterWare::Uav)) return FMath::RoundToInt32(HunterMost * .73f / 5.f) * 5;
	if (bHunters && Index == int32(EHunterWare::Rocket)) return FMath::RoundToInt32(HunterMost * .9f / 5.f) * 5;
	return Ware(bHunters, Index).Price;
}

int32 AHuntGameState::CoinsOf(const APlayerState* Who) const
{
	const AHuntPlayerState* P = Cast<AHuntPlayerState>(Who);
	return !P || P->Team == EHuntTeam::None ? 0 : bOwnCoins ? P->Coins : Purse(P->Team == EHuntTeam::Hunters);
}

bool AHuntGameState::IsFull(const APlayerState* Who) const
{
	const AHuntPlayerState* P = Cast<AHuntPlayerState>(Who);
	return P && CoinsOf(P) >= Most(P->Team == EHuntTeam::Hunters);
}

int32& AHuntGameState::PurseOf(AHuntPlayerState* Who) { return bOwnCoins ? Who->Coins : Purse(Who->Team == EHuntTeam::Hunters); }

bool AHuntGameState::HasRoom(bool bHunters) const
{
	if (!bOwnCoins) return Purse(bHunters) < Most(bHunters);
	for (const APlayerState* S : PlayerArray) if (const AHuntPlayerState* P = Cast<AHuntPlayerState>(S)) if (P->Team == (bHunters ? EHuntTeam::Hunters : EHuntTeam::Animals) && P->Coins < Most(bHunters)) return true;
	return false;
}

void AHuntGameState::BeastGone()
{
	const float Now = GetServerWorldTimeSeconds();
	BeastWho = nullptr;
	BeastStage = BeastCount < MostBeasts && RoundEnds - Now > BeastPause ? EBeast::Filling : EBeast::Done;
	if (BeastStage == EBeast::Filling)
	{
		BeastMeter = 0.f;
		BeastFrom = Now + BeastPause;
		for (APlayerState* S : PlayerArray) if (AHuntPlayerState* P = Cast<AHuntPlayerState>(S)) { P->BeastFill = 0.f; P->bBeastPass = false; }
	}
	ForceNetUpdate();
}

void AHuntPlayerState::AddCoins(float N) { if (AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>()) if (Team != EHuntTeam::None) GS->Earn(Team == EHuntTeam::Hunters, N, this); }

/**
 * Both teams have purses with the same buying power, however many people share them: 150 against 120, because the hunters' shop costs
 * a quarter more. What is spent can be earned again, all round long. About two to four animals for each hunter is a fair fight. Outside that, the outnumbered side gets up to half more.
 */
void AHuntGameState::NewPurses(int32 Hunters, int32 Animals, float Seconds)
{
	HuntersAtStart = FMath::Max(1, Hunters);
	AnimalsAtStart = FMath::Max(1, Animals);
	const float Ratio = float(AnimalsAtStart) / HuntersAtStart, Long = Seconds / 480.f;
	const float AnimalHelp = FMath::Clamp(1.f + .3f * (2.f - Ratio), 1.f, 1.5f);
	HunterRate = FMath::Clamp(Ratio / 4.f, 1.f, 1.5f);
	DigRest = FMath::Clamp(.3f + .35f * Ratio, .4f, 1.2f);
	DartHold = FMath::Clamp(Ratio / 2.f, .6f, 1.f);
	// Open land and big bodies make the savanna and the volcano easy for hunters when there are about as many of them as animals, or more.
	// With two animals or more for each hunter those maps are fair already, and nothing changes.
	if (AWildWorld::Kind == EWild::Savanna || AWildWorld::Kind == EWild::Ruins)
		DartHold = FMath::Clamp(Ratio / 2.f, .45f, 1.f) * FMath::GetMappedRangeValueClamped(FVector2f(1.34f, 2.f), FVector2f(.8f, 1.f), Ratio);
	SmokeRest = 45.f * FMath::Clamp(1.f / Ratio, 1.f, 2.5f);
	// A small group finds less food, so each piece is worth more to it.
	// More, because the hiding time has nothing to find and the best food is beside the camp.
	FoodRate = 1.6f * AnimalHelp * FMath::Max(1.f, FMath::Sqrt(4.f / AnimalsAtStart));
	HunterMost = FMath::Max(50, FMath::RoundToInt32(15.f * HunterRate * Long) * 10);
	AnimalMost = FMath::Max(40, FMath::RoundToInt32(12.f * AnimalHelp * Long) * 10);
	HunterRate *= FMath::Clamp(3.2f / AnimalsAtStart, .3f, .8f);   // many animals mean many hits and catches
	HunterCoins = AnimalCoins = HunterEarned = AnimalEarned = 0;
	Part[0] = Part[1] = 0.f;
	bOwnCoins = bOwnCoinsNext;
	for (APlayerState* S : PlayerArray) if (AHuntPlayerState* P = Cast<AHuntPlayerState>(S)) { P->Coins = 0; P->CoinPart = 0.f; P->Bag.Init(-1, AHuntPlayerState::BagSlots); }
	UE_LOG(LogHunt, Log, TEXT("Coins: %d hunters can earn %d (rate %.2f), %d animals can earn %d (food %.2f)"), Hunters, HunterMost, HunterRate, Animals, AnimalMost, FoodRate);
}

void AHuntGameState::Earn(bool bHunters, float Coins, AHuntPlayerState* Who)
{
	int32& Sum = bHunters ? HunterEarned : AnimalEarned;
	Coins *= bHunters ? HunterRate : 1.f;   // food already grows with its rate
	auto Put = [&](float& Rest, int32& Into, float N)
	{
		Rest += N;
		const int32 Whole = FMath::FloorToInt32(Rest + .001f), Get = FMath::Min(Whole, Most(bHunters) - Into);
		Rest -= Whole;
		if (Get <= 0) return;
		Sum += Get;
		Into += Get;
	};
	if (!bOwnCoins) { Put(Part[bHunters], Purse(bHunters), Coins); return; }
	// Everybody for themselves: nobody can put coins together, so each one gets some more.
	TArray<AHuntPlayerState*> Team;
	for (APlayerState* S : PlayerArray) if (AHuntPlayerState* P = Cast<AHuntPlayerState>(S)) if (P->Team == (bHunters ? EHuntTeam::Hunters : EHuntTeam::Animals)) Team.Add(P);
	const float More = FMath::Sqrt(float(FMath::Max(1, Team.Num())));
	if (Who) Put(Who->CoinPart, Who->Coins, Coins * More);
	else for (AHuntPlayerState* P : Team) Put(P->CoinPart, P->Coins, Coins * More / Team.Num());
}

void AHuntPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHuntPlayerState, Team);
	DOREPLIFETIME(AHuntPlayerState, Wish);
	DOREPLIFETIME(AHuntPlayerState, DeerTrick);
	DOREPLIFETIME(AHuntPlayerState, Outfit);
	DOREPLIFETIME(AHuntPlayerState, Fur);
	DOREPLIFETIME(AHuntPlayerState, Points);
	DOREPLIFETIME(AHuntPlayerState, Catches);
	DOREPLIFETIME(AHuntPlayerState, Rescues);
	DOREPLIFETIME(AHuntPlayerState, bOut);
	DOREPLIFETIME(AHuntPlayerState, bSoup);
	DOREPLIFETIME(AHuntPlayerState, Coins);
	DOREPLIFETIME(AHuntPlayerState, Bag);
	DOREPLIFETIME(AHuntPlayerState, Anger);
}

void AHuntGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHuntGameState, Phase);
	DOREPLIFETIME(AHuntGameState, PhaseEnds);
	DOREPLIFETIME(AHuntGameState, RoundEnds);
	DOREPLIFETIME(AHuntGameState, Round);
	DOREPLIFETIME(AHuntGameState, AnimalsFree);
	DOREPLIFETIME(AHuntGameState, AnimalsTotal);
	DOREPLIFETIME(AHuntGameState, UavUntil);
	DOREPLIFETIME(AHuntGameState, WallsUntil);
	DOREPLIFETIME(AHuntGameState, DigRest);
	DOREPLIFETIME(AHuntGameState, DartHold);
	DOREPLIFETIME(AHuntGameState, SmokeRest);
	DOREPLIFETIME(AHuntGameState, PlugsUntil);
	DOREPLIFETIME(AHuntGameState, Times);
	DOREPLIFETIME(AHuntGameState, Playlist);
	DOREPLIFETIME(AHuntGameState, HunterCoins);
	DOREPLIFETIME(AHuntGameState, AnimalCoins);
	DOREPLIFETIME(AHuntGameState, FoodRate);
	DOREPLIFETIME(AHuntGameState, PotFixedAt);
	DOREPLIFETIME(AHuntGameState, Awards);
	DOREPLIFETIME(AHuntGameState, Podium);
	DOREPLIFETIME(AHuntGameState, HunterEarned);
	DOREPLIFETIME(AHuntGameState, AnimalEarned);
	DOREPLIFETIME(AHuntGameState, HunterMost);
	DOREPLIFETIME(AHuntGameState, AnimalMost);
	DOREPLIFETIME(AHuntGameState, PlayPos);
	DOREPLIFETIME(AHuntGameState, bPlaying);
	DOREPLIFETIME(AHuntGameState, bLoop);
	DOREPLIFETIME(AHuntGameState, StartsAt);
	DOREPLIFETIME(AHuntGameState, Winner);
	DOREPLIFETIME(AHuntGameState, bBots);
	DOREPLIFETIME(AHuntGameState, PlayersWithBots);
	DOREPLIFETIME(AHuntGameState, HostAddress);
	DOREPLIFETIME(AHuntGameState, BeastMeter);
	DOREPLIFETIME(AHuntGameState, BeastStage);
	DOREPLIFETIME(AHuntGameState, BeastWho);
	DOREPLIFETIME(AHuntGameState, BeastChoiceEnds);
	DOREPLIFETIME(AHuntGameState, BeastFrom);
	DOREPLIFETIME(AHuntGameState, BeastCount);
	DOREPLIFETIME(AHuntGameState, bOwnCoins);
	DOREPLIFETIME(AHuntGameState, bOwnCoinsNext);
	DOREPLIFETIME(AHuntGameState, Escape);
	DOREPLIFETIME(AHuntGameState, EscapeOpens);
	DOREPLIFETIME(AHuntGameState, PartsIn);
	DOREPLIFETIME(AHuntGameState, EscapeHeld);
	DOREPLIFETIME(AHuntGameState, Holders);
	DOREPLIFETIME(AHuntGameState, ExitSpot);
}

void AHuntGameState::Announce_Implementation(const FString& Text, FName Sound)
{
	UE_LOG(LogHunt, Log, TEXT("[%s] %s"), HasAuthority() ? TEXT("host") : TEXT("guest"), *Text);
	Feed.Add({Text, float(GetWorld()->GetTimeSeconds())});
	if (Feed.Num() > 5) Feed.RemoveAt(0);
	UHuntArt* Art = UHuntArt::Get(this);
	if (Art && !Sound.IsNone()) Art->Play2D(this, Sound, .7f);
}

void AHuntGameState::NewRound_Implementation()
{
	if (AWildWorld* F = AWildWorld::Get(this)) F->ClearTracks();
}

void AHuntGameState::WildDown_Implementation(int32 Index, float Until)
{
	if (AWildWorld* W = AWildWorld::Get(this)) if (W->Herd) W->Herd->Down(Index, Until);
}

void AHuntGameState::WildCharge_Implementation(int32 Herd, AActor* Who, float From)
{
	if (AWildWorld* W = AWildWorld::Get(this)) if (W->Herd) W->Herd->Charge(Herd, Who, From);
}

void AHuntGameState::Boom_Implementation(FVector_NetQuantize Where, float Size)
{
	if (ABoom* B = GetWorld()->SpawnActor<ABoom>(Where, FRotator::ZeroRotator)) B->Size = Size;
}

int32 AHuntGameState::HuntersFor(int32 Players) const
{
	int32 Hunt = 0, Hide = 0;
	for (const APlayerState* P : PlayerArray)
		if (const AHuntPlayerState* H = Cast<AHuntPlayerState>(P)) { Hunt += H->Wish == EHuntTeam::Hunters; Hide += H->Wish == EHuntTeam::Animals; }
	static FString Test;   // -HuntTeams=3-1, for tests
	if (Test.IsEmpty() && FParse::Value(FCommandLine::Get(), TEXT("HuntTeams="), Test)) {}
	if (!Test.IsEmpty()) return FMath::Clamp(FCString::Atoi(*Test), 1, FMath::Max(1, Players - 1));
	const int32 Usual = Players >= 9 ? 3 : Players >= 6 ? 2 : 1;   // for people who do not mind
	return FMath::Clamp(FMath::Max(Hunt, FMath::Min(Usual, Players - Hide)), 1, FMath::Max(1, Players - 1));
}

int32 AHuntGameState::NextUp() const
{
	if (!Playlist.Num()) return SameMap;
	if (!bPlaying) return WaitingScreen;
	return Playlist.IsValidIndex(PlayPos + 1) ? Playlist[PlayPos + 1] : bLoop ? Playlist[0] : WaitingScreen;
}

int32 AHuntGameState::NextPlayers() const
{
	int32 People = 0;
	for (const APlayerState* P : PlayerArray) if (!P->IsABot() && !P->IsInactive()) ++People;
	return bBots || People < 2 ? FMath::Max(People, PlayersWithBots) : People;
}
