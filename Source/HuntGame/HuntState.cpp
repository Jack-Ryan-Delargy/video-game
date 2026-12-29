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
		{EIcon::Whistle, TEXT("Whistle"), 10}, {EIcon::Net, TEXT("Extra trap"), 15}, {EIcon::Drone, TEXT("UAV"), 30}, {EIcon::Reload, TEXT("Fast reload"), 20}};
	static const FWare Animals[WareCount] = {
		{EIcon::Key, TEXT("One-pin lock"), 20}, {EIcon::Decoy, TEXT("Decoy"), 15}, {EIcon::Bolt, TEXT("Speed boost"), 10}, {EIcon::Smoke, TEXT("Smoke bomb"), 15}};
	return (bHunter ? Hunters : Animals)[FMath::Clamp(Index, 0, WareCount - 1)];
}

void AHuntPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHuntPlayerState, Team);
	DOREPLIFETIME(AHuntPlayerState, Wish);
	DOREPLIFETIME(AHuntPlayerState, DeerTrick);
	DOREPLIFETIME(AHuntPlayerState, Points);
	DOREPLIFETIME(AHuntPlayerState, Coins);
	DOREPLIFETIME(AHuntPlayerState, Catches);
	DOREPLIFETIME(AHuntPlayerState, Rescues);
	DOREPLIFETIME(AHuntPlayerState, bOut);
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

int32 AHuntGameState::NextPlayers() const
{
	int32 People = 0;
	for (const APlayerState* P : PlayerArray) if (!P->IsABot() && !P->IsInactive()) ++People;
	return bBots || People < 2 ? FMath::Max(People, PlayersWithBots) : People;
}
