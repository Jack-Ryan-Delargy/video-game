#include "HuntState.h"
#include "WildWorld.h"
#include "Herd.h"
#include "HuntGame.h"
#include "LowPoly.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

const FWare& Ware(bool bHunter, int32 Index)
{
	static const FWare Hunters[WareCount] = {
		{EIcon::Whistle, TEXT("Whistle"), 10, TEXT("Every animal nearby yelps, and you see where.")}, {EIcon::Net, TEXT("Extra trap"), 15, TEXT("One more to use, up to five.")}, {EIcon::Drone, TEXT("UAV"), 30, TEXT("A map of every animal for 7 seconds. The whole team sees it.")}, {EIcon::Reload, TEXT("Fast reload"), 20, TEXT("Reload in half the time for 40 seconds.")}};
	static const FWare Animals[WareCount] = {
		{EIcon::Key, TEXT("One-pin lock"), 20, TEXT("The next lock you pick has one pin instead of three.")}, {EIcon::Decoy, TEXT("Decoy"), 15, TEXT("A copy of you runs off to fool the hunters.")}, {EIcon::Bolt, TEXT("Speed boost"), 10, TEXT("Run much faster for 5 seconds.")}, {EIcon::Smoke, TEXT("Smoke bomb"), 15, TEXT("A cloud that nobody can see through.")}};
	return (bHunter ? Hunters : Animals)[FMath::Clamp(Index, 0, WareCount - 1)];
}

void AHuntPlayerState::AddCoins(int32 N) { if (AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>()) if (Team != EHuntTeam::None) GS->Purse(Team == EHuntTeam::Hunters) += N; }

void AHuntPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHuntPlayerState, Team);
	DOREPLIFETIME(AHuntPlayerState, Wish);
	DOREPLIFETIME(AHuntPlayerState, DeerTrick);
	DOREPLIFETIME(AHuntPlayerState, Points);
	DOREPLIFETIME(AHuntPlayerState, Catches);
	DOREPLIFETIME(AHuntPlayerState, Rescues);
	DOREPLIFETIME(AHuntPlayerState, bOut);
	DOREPLIFETIME(AHuntPlayerState, bSoup);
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
	DOREPLIFETIME(AHuntGameState, Times);
	DOREPLIFETIME(AHuntGameState, Playlist);
	DOREPLIFETIME(AHuntGameState, HunterCoins);
	DOREPLIFETIME(AHuntGameState, AnimalCoins);
	DOREPLIFETIME(AHuntGameState, PlayPos);
	DOREPLIFETIME(AHuntGameState, bPlaying);
	DOREPLIFETIME(AHuntGameState, bLoop);
	DOREPLIFETIME(AHuntGameState, StartsAt);
	DOREPLIFETIME(AHuntGameState, Winner);
	DOREPLIFETIME(AHuntGameState, bBots);
	DOREPLIFETIME(AHuntGameState, PlayersWithBots);
	DOREPLIFETIME(AHuntGameState, HostAddress);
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

int32 AHuntGameState::HuntersFor(int32 Players) const
{
	int32 Hunt = 0, Hide = 0;
	for (const APlayerState* P : PlayerArray)
		if (const AHuntPlayerState* H = Cast<AHuntPlayerState>(P)) { Hunt += H->Wish == EHuntTeam::Hunters; Hide += H->Wish == EHuntTeam::Animals; }
	const int32 Usual = Players >= 6 ? 2 : 1;   // for people who do not mind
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
