#include "HuntState.h"
#include "HuntGame.h"
#include "WildWorld.h"

/** The silly prizes and the three best players of the round that just ended. Runs on the host, and everybody gets the result. */
void AHuntGameState::GiveAwards()
{
	Awards.Reset();
	Podium.Reset();
	TArray<AHuntPlayerState*> All;
	for (APlayerState* P : PlayerArray) if (AHuntPlayerState* H = Cast<AHuntPlayerState>(P)) if (H->Team != EHuntTeam::None && !H->IsInactive()) All.Add(H);
	const bool bButts = AWildWorld::Kind == EWild::Forest || AWildWorld::Kind == EWild::Mountain;
	struct FPrize { const TCHAR* Title; const TCHAR* What; int32 Least; TFunction<int32(const AHuntPlayerState&)> Count; };
	TArray<FPrize> Prizes = {
		{bButts ? TEXT("Most headbutts") : TEXT("Biggest bully"), TEXT("Hunters hit"), 2, [](const AHuntPlayerState& P) { return P.Tally.Shoves; }},
		{TEXT("Worst shot"), TEXT("Shots that hit nothing"), 5, [](const AHuntPlayerState& P) { return P.Tally.Shots - P.Tally.Hits; }},
		{TEXT("Sharpest eye"), TEXT("Darts on target"), 3, [](const AHuntPlayerState& P) { return P.Tally.Hits; }},
		{TEXT("Bottomless stomach"), TEXT("Snacks eaten"), 5, [](const AHuntPlayerState& P) { return P.Tally.Food; }},
		{TEXT("Lunch thief"), TEXT("Lunches stolen"), 1, [](const AHuntPlayerState& P) { return P.Tally.Lunches; }},
		{TEXT("Kitchen nightmare"), TEXT("Pots broken"), 1, [](const AHuntPlayerState& P) { return P.Tally.Pots; }},
		{TEXT("Biggest mouth"), TEXT("Taunts"), 3, [](const AHuntPlayerState& P) { return P.Tally.Taunts; }},
		{TEXT("Frequent guest of the cage"), TEXT("Times caught"), 2, [](const AHuntPlayerState& P) { return P.Tally.Caught; }},
		{TEXT("Lying down on the job"), TEXT("Times knocked down"), 1, [](const AHuntPlayerState& P) { return P.Tally.Downs; }},
		{TEXT("Best friend"), TEXT("Friends saved"), 1, [](const AHuntPlayerState& P) { return P.Rescues - P.Tally.RescuesBefore; }},
		{TEXT("Escape artist"), TEXT("Cages broken out of"), 1, [](const AHuntPlayerState& P) { return P.Tally.Breakouts; }},
		{TEXT("Big spender"), TEXT("Coins spent"), 40, [](const AHuntPlayerState& P) { return P.Tally.Spent; }},
		{TEXT("Fell for it"), TEXT("Decoys shot"), 1, [](const AHuntPlayerState& P) { return P.Tally.Fooled; }}};
	for (int32 i = Prizes.Num() - 1; i > 0; --i) Prizes.Swap(i, FMath::RandRange(0, i));
	// First one for as many different people as possible, then whatever is left.
	TSet<const AHuntPlayerState*> Happy;
	for (int32 Pass = 0; Pass < 2; ++Pass)
		for (int32 i = 0; i < Prizes.Num() && Awards.Num() < 4; ++i)
		{
			if (Prizes[i].Least < 0) continue;   // given already
			const AHuntPlayerState* Best = nullptr;
			for (const AHuntPlayerState* P : All) if (Prizes[i].Count(*P) >= Prizes[i].Least && (!Best || Prizes[i].Count(*P) > Prizes[i].Count(*Best))) Best = P;
			if (!Best || (Pass == 0 && Happy.Contains(Best))) continue;
			Happy.Add(Best);
			FHuntAward& A = Awards.AddDefaulted_GetRef();
			A.Title = Prizes[i].Title;
			A.Who = Best->GetPlayerName();
			A.Detail = FString::Printf(TEXT("%s: %d"), Prizes[i].What, Prizes[i].Count(*Best));
			A.bHunter = Best->Team == EHuntTeam::Hunters;
			Prizes[i].Least = -1;
			UE_LOG(LogHunt, Log, TEXT("Award: %s, %s, %s"), *A.Title, *A.Who, *A.Detail);
		}
	All.Sort([](const AHuntPlayerState& A, const AHuntPlayerState& B) { return A.Points - A.Tally.PointsBefore > B.Points - B.Tally.PointsBefore; });
	for (int32 i = 0; i < FMath::Min(3, All.Num()); ++i)
	{
		FHuntAward& A = Podium.AddDefaulted_GetRef();
		A.Who = All[i]->GetPlayerName();
		A.bHunter = All[i]->Team == EHuntTeam::Hunters;
		A.Look = A.bHunter ? All[i]->Outfit : All[i]->Fur;
		A.Detail = FString::Printf(TEXT("%d points"), All[i]->Points - All[i]->Tally.PointsBefore);
	}
	ForceNetUpdate();
}
