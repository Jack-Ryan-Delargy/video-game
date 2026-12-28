#include "HuntState.h"
#include "WildWorld.h"
#include "Herd.h"
#include "HuntGame.h"
#include "LowPoly.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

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
	DOREPLIFETIME(AHuntGameState, Winner);
	DOREPLIFETIME(AHuntGameState, bBots);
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
