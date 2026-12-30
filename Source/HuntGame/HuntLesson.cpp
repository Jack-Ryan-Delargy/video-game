#include "HuntLesson.h"
#include "AnimalCharacter.h"
#include "HuntBot.h"
#include "HuntGame.h"
#include "HuntGameMode.h"
#include "HuntItems.h"
#include "HuntLooks.h"
#include "HunterCharacter.h"
#include "HuntPlayerController.h"
#include "HuntPrefs.h"
#include "HuntState.h"
#include "LowPoly.h"
#include "WildWorld.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace LessonSteps { enum EStep { Walk, Run, Shoot, Catch, Buy, Use, Trap, Carry, Hide, Trick, Eat, Climb, Drop, Butt, Free, Over }; }

const TArray<AHuntLesson::FTask>& AHuntLesson::Tasks()
{
	static const TArray<FTask> All = {
		{TEXT("You are a hunter"), TEXT("Look around with the mouse, and walk to the marker with {Forward}, {Left}, {Back} and {Right}."), true},
		{TEXT("Run"), TEXT("Hold {Sprint} to run to the next marker. The yellow bar is your breath."), true},
		{TEXT("Shoot the deer"), TEXT("{Zoom} looks through the scope, {Fire} shoots a sleeping dart. The head takes one dart, the body two. A foot only makes it limp."), true},
		{TEXT("Catch it"), TEXT("It is asleep, but not for long. Walk up to it and hold {Interact}."), true},
		{TEXT("Go shopping"), TEXT("Caged animals and good shots earn coins. Open the shop with {Shop} and buy something."), true},
		{TEXT("Use what you bought"), TEXT("It waits in a slot until you need it. {Item1}, {Item2} and {Item3} use what is in the three slots."), true},
		{TEXT("Lay a trap"), TEXT("Look at the ground and press {Trick}. An animal that steps on the net gets stuck."), true},
		{TEXT("Soup time"), TEXT("Hold {Interact} at the cage to pick the animal up, carry it to the pot, and hold {Interact} again. What gets cooked is out for the round."), true},
		{TEXT("Now you are the deer"), TEXT("Go into the bush at the marker and lie low with {Sneak}. Stay there for a moment."), false},
		{TEXT("Your silly trick"), TEXT("Press {Trick}. Every animal has a trick of its own. A deer can pull out a bush, or bounce."), false},
		{TEXT("Find food"), TEXT("Animals earn coins with food. Walk over something with a food sign. The best food is close to the hunters' camp."), false},
		{TEXT("Up a tree"), TEXT("Yes, a deer. Go to the tree at the marker and press {Interact}."), false},
		{TEXT("And down again"), TEXT("Press {Jump} to leap out of the tree. Land on a hunter and it hurts a lot."), false},
		{TEXT("Fight back"), TEXT("Headbutt that hunter with {Fire}. Three hits in a row put a lone hunter on the ground. Two animals together are much faster."), false},
		{TEXT("Save a friend"), TEXT("Go to the cage at the marker and press {Interact}. Then press it again each time the marker is in the green."), false},
		{TEXT("That is all you need"), TEXT("Animals win if one is still free when time runs out, or if they fix the hunters' truck and drive off. Hunters win when they have caught them all. Wild herds are great to blend in with."), false}};
	return All;
}

AHunterCharacter* AHuntLesson::Me() const { const APlayerController* PC = GetWorld()->GetFirstPlayerController(); return PC ? Cast<AHunterCharacter>(PC->GetPawn()) : nullptr; }
AAnimalCharacter* AHuntLesson::Deer() const { const APlayerController* PC = GetWorld()->GetFirstPlayerController(); return PC ? Cast<AAnimalCharacter>(PC->GetPawn()) : nullptr; }

/** The player gets a body of this team, and all the others are gone. */
AHuntCharacter* AHuntLesson::Swap(bool bHunter)
{
	Rules->ClearPawns();
	Friend = nullptr;
	Dummy = nullptr;
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	Rules->State()->NewPurses(2, 3, 600.f);
	Rules->State()->bOwnCoins = false;
	Rules->State()->HunterMost = Rules->State()->AnimalMost = 400;
	PC->GetPlayerState<AHuntPlayerState>()->Team = bHunter ? EHuntTeam::Hunters : EHuntTeam::Animals;
	Rules->SpawnFor(PC, bHunter ? EHuntTeam::Hunters : EHuntTeam::Animals, 0, 1);
	return Cast<AHuntCharacter>(PC->GetPawn());
}

AAnimalCharacter* AHuntLesson::Puppet(const FVector& Where)
{
	if (!IsValid(Friend))
	{
		AHuntPlayerState* P = Rules->Bots[0]->GetPlayerState<AHuntPlayerState>();
		P->Team = EHuntTeam::Animals;
		P->TimesCaught = 0;
		P->bOut = P->bSoup = false;
		Rules->SpawnFor(Rules->Bots[0], EHuntTeam::Animals, 0, 1);
		Friend = Cast<AAnimalCharacter>(Rules->Bots[0]->GetPawn());
		if (Friend) Friend->TeleportTo(Where + FVector(0, 0, Friend->Species().Half + 10.f), FRotator(0, 200.f, 0), false, true);
	}
	return Friend;
}

void AHuntLesson::Begin(int32 Index)
{
	using namespace LessonSteps;
	At = Index;
	StepAt = GetWorld()->GetTimeSeconds();
	Held = 0.f;
	bDone = false;
	Goal = FVector::ZeroVector;
	AHuntGameState* GS = Rules->State();
	AWildWorld* World = AWildWorld::Get(this);
	const FVector2D Camp = AWildWorld::Camp;
	UE_LOG(LogHunt, Log, TEXT("Tutorial: %d of %d, %s"), At + 1, Tasks().Num(), Now().Title);
	switch (At)
	{
	case Walk: Swap(true); Goal = AWildWorld::Ground(Camp.X, Camp.Y + 1150.f); break;
	case Run: Goal = AWildWorld::Ground(Camp.X + 500.f, Camp.Y + 2700.f); break;
	case Shoot: Puppet(AWildWorld::Ground(Camp.X + 300.f, Camp.Y + 4300.f)); break;
	case Catch:
		if (AAnimalCharacter* A = Puppet(AWildWorld::Ground(Camp.X + 300.f, Camp.Y + 4300.f)); A && A->State == EAnimalState::Free) A->State = EAnimalState::Asleep;
		break;
	case Buy: GS->HunterCoins = FMath::Max(GS->HunterCoins, 150); break;
	case Use:
		if (AHuntPlayerState* P = GetWorld()->GetFirstPlayerController()->GetPlayerState<AHuntPlayerState>()) if (P->FreeSlot() == 0 && P->InBag(1) < 0 && P->InBag(2) < 0) P->PutInBag(0, int32(EHunterWare::Whistle));
		break;
	case Trap: if (Me()) { Me()->Traps = FMath::Max(1, Me()->Traps); Before = Me()->Traps; } break;
	case Carry:
		if (AAnimalCharacter* A = Puppet(AWildWorld::Ground(Camp.X, Camp.Y + 900.f)); A && Me() && !A->IsHeld()) { A->State = EAnimalState::Asleep; Rules->Catch(Me(), A); }
		break;
	case Hide:
		Swap(false);
		World->FindBush(Deer() ? Deer()->GetActorLocation() : FVector::ZeroVector, 5000.f, Goal);
		break;
	case Trick: if (Deer()) Deer()->TrickReady = 0.f; break;
	case Eat: Before = GS->AnimalCoins; Rules->GrowFood(true); break;
	case Climb:
	{
		FVector Trunk, Perch;
		if (Deer() && World->FindTree(Deer()->GetActorLocation(), 6000.f, Trunk, Perch)) Goal = Trunk;
		break;
	}
	case Butt:
	{
		if (Deer() && Deer()->bInTree) Deer()->LeaveTree(FVector(0, 0, 80));
		Rules->Bots[1]->GetPlayerState<AHuntPlayerState>()->Team = EHuntTeam::Hunters;
		Rules->SpawnFor(Rules->Bots[1], EHuntTeam::Hunters, 0, 1);
		Dummy = Cast<AHunterCharacter>(Rules->Bots[1]->GetPawn());
		const FVector Near = Deer() ? Deer()->GetActorLocation() : AWildWorld::Ground(Camp.X, Camp.Y + 3600.f);
		FVector Where = AWildWorld::Ground(Camp.X + 300.f, Camp.Y + 2700.f);
		for (int32 i = 0; i < 40; ++i)   // some open ground near the player, but not in the camp
		{
			const FVector P = AWildWorld::Ground(Near.X, Near.Y) + FRotator(0, i * 47.f, 0).Vector() * (900.f + i * 40.f);
			bool bFree = FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) < AWildWorld::PlayHalfSize - 900.f && FVector2D::Distance(FVector2D(P), Camp) > 1900.f;
			for (const FVector& O : World->Obstacles) bFree &= FVector2D::Distance(FVector2D(P), FVector2D(O.X, O.Y)) > O.Z + 260.f;
			if (bFree) { Where = AWildWorld::Ground(P.X, P.Y); break; }
		}
		if (Dummy) Dummy->TeleportTo(Where + FVector(0, 0, 100), FRotator::ZeroRotator, false, true);
		break;
	}
	case Free:
		if (AAnimalCharacter* A = Puppet(AWildWorld::Ground(Camp.X, Camp.Y + 900.f)))
		{
			A->CageIndex = 3;
			A->State = EAnimalState::Caged;
			A->TeleportTo(World->CageSpot(3) + FVector(0, 0, 80), FRotator(0, 90, 0), false, true);
		}
		break;
	case Over:
		if (!HuntPrefs::GetInt(TEXT("Learned"), 0) && !FParse::Param(FCommandLine::Get(), TEXT("HuntLessonDrive")))
		{
			HuntPrefs::SetInt(TEXT("Learned"), 1);
			for (const FString& New : HuntLooks::Earn(200)) GS->Announce(New, "S_Free");
			GS->Announce(TEXT("+200 fame for finishing the tutorial"), "S_Free");
		}
		break;
	default: break;
	}
}

bool AHuntLesson::Spot(FVector& Where) const
{
	using namespace LessonSteps;
	const AWildWorld* World = AWildWorld::Get(this);
	if (!World) return false;
	switch (At)
	{
	case Walk: case Run: case Hide: case Climb: Where = Goal + FVector(0, 0, 120); return !Goal.IsZero();
	case Shoot: case Catch: if (!IsValid(Friend)) return false; Where = Friend->GetActorLocation() + FVector(0, 0, 150); return true;
	case Carry:
		if (!IsValid(Friend)) return false;
		Where = (Friend->State == EAnimalState::Carried ? World->PotSpot() : Friend->GetActorLocation()) + FVector(0, 0, 220);
		return true;
	case Butt: if (!IsValid(Dummy)) return false; Where = Dummy->GetActorLocation() + FVector(0, 0, 150); return true;
	case Free: if (!IsValid(Friend)) return false; Where = Friend->GetActorLocation() + FVector(0, 0, 250); return true;
	default: return false;
	}
}

bool AHuntLesson::IsDone() const
{
	using namespace LessonSteps;
	const AHuntPlayerState* P = GetWorld()->GetFirstPlayerController()->GetPlayerState<AHuntPlayerState>();
	AHunterCharacter* H = Me();
	AAnimalCharacter* D = Deer();
	auto Bought = [P] { for (int32 i = 0; i < AHuntPlayerState::BagSlots; ++i) if (P->InBag(i) >= 0) return true; return false; };
	switch (At)
	{
	case Walk: case Run: return H && FVector::Dist2D(H->GetActorLocation(), Goal) < 260.f;
	case Shoot: return IsValid(Friend) && (Friend->State != EAnimalState::Free || Friend->IsTangled());
	case Catch: return IsValid(Friend) && Friend->IsHeld();
	case Buy: return Bought();
	case Use: return !Bought();
	case Trap: return H && H->Traps < Before;
	case Carry: return IsValid(Friend) && Friend->State == EAnimalState::Cooking;
	case Hide: return Held > 1.5f;
	case Trick: return D && (D->bBush || D->TrickFraction() < .8f);
	case Eat: return Rules->State()->AnimalCoins > Before;
	case Climb: return D && D->bInTree;
	case Drop: return D && !D->bInTree && !D->GetCharacterMovement()->IsFalling();
	case Butt: return IsValid(Dummy) && Dummy->IsDazed();
	case Free: return IsValid(Friend) && Friend->State == EAnimalState::Free;
	default: return false;
	}
}

void AHuntLesson::Skip()
{
	if (At < 0) return;
	if (IsOver()) { UGameplayStatics::OpenLevel(this, "/Game/Maps/MainMenu"); return; }
	Begin(At + 1);
}

void AHuntLesson::Step(AHuntGameMode* GM, float Dt)
{
	using namespace LessonSteps;
	Rules = GM;
	AHuntGameState* GS = GM->State();
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !PC->PlayerState || !AWildWorld::Get(this)) return;
	const float T = GS->GetServerWorldTimeSeconds();
	GS->Phase = EHuntPhase::Hunt;   // everything works, and nothing ever ends
	GS->PhaseEnds = GS->RoundEnds = GS->EscapeOpens = T + 600.f;
	GS->AnimalsTotal = 0;
	if (At < 0) { GM->PlayersWithBots = 3; GM->MatchBotCount(); if (GM->Bots.Num() < 2) return; Begin(Walk); return; }
	if (IsValid(Friend)) Friend->WakeAt = T + 60.f;
	if (AAnimalCharacter* D = Deer())
	{
		FVector Bush;
		Held = At == Hide && D->bIsCrouched && AWildWorld::Get(this)->FindBush(D->GetActorLocation(), 190.f, Bush) ? Held + Dt : 0.f;
	}
	if (!bDone && IsDone())
	{
		bDone = true;
		DoneAt = GetWorld()->GetTimeSeconds();
		if (UHuntArt* Art = UHuntArt::Get(this)) Art->Play2D(this, "S_Coin", .8f);
	}
	if (bDone && SinceDone() > 1.1f) { Begin(At + 1); return; }
	static const bool bDrive = FParse::Param(FCommandLine::Get(), TEXT("HuntLessonDrive"));
	if (bDrive && !bDone && GetWorld()->GetTimeSeconds() - StepAt > 1.5f) Drive(Dt);
}

/** For tests: does each thing the way a player would, apart from the walking. */
void AHuntLesson::Drive(float Dt)
{
	using namespace LessonSteps;
	const float T = GetWorld()->GetTimeSeconds() - StepAt;
	if (T > 14.f && FMath::Fmod(T, 5.f) < Dt) UE_LOG(LogHunt, Error, TEXT("Tutorial test: stuck at %s"), Now().Title);
	if (FMath::Fmod(T, .7f) >= Dt) return;
	AHuntPlayerController* PC = Cast<AHuntPlayerController>(GetWorld()->GetFirstPlayerController());
	AHunterCharacter* H = Me();
	AAnimalCharacter* D = Deer();
	AHuntCharacter* Body = H ? static_cast<AHuntCharacter*>(H) : D;
	FVector Where;
	auto Go = [&](const FVector& P, float Beside) { Body->TeleportTo(AWildWorld::Ground(P.X + Beside, P.Y, 110.f), Body->GetActorRotation(), false, true); };
	if (!Body) return;
	switch (At)
	{
	case Walk: case Run: Go(Goal, 0.f); break;
	case Shoot: PC->SetControlRotation((Friend->GetActorLocation() + FVector(0, 0, 10) - H->GetPawnViewLocation()).Rotation()); H->Fire(); break;
	case Catch: if (FVector::Dist2D(H->GetActorLocation(), Friend->GetActorLocation()) > 170.f) Go(Friend->GetActorLocation(), 120.f); else H->SetInteracting(true); break;
	case Buy: PC->BuyWare(0); break;
	case Use: Rules->UseBag(H, 0); break;
	case Trap: H->SetInteracting(false); PC->SetControlRotation(FRotator(-40, 90, 0)); H->PlaceTrap(); break;
	case Carry: if (Spot(Where)) { if (FVector::Dist2D(H->GetActorLocation(), Where) > 260.f) Go(Where, 0.f + 200.f); else { if (AHuntCharacter* What = H->FindInteractTarget()) H->FinishInteract(What); } } break;
	case Hide: if (FVector::Dist2D(D->GetActorLocation(), Goal) > 150.f) Go(Goal, 0.f); else D->Crouch(); break;
	case Trick: D->UnCrouch(); D->DoTrick(); break;
	case Eat: for (TActorIterator<AFood> It(GetWorld()); It; ++It) { Go(It->GetActorLocation(), 0.f); break; } break;
	case Climb: D->bBush = false; if (FVector::Dist2D(D->GetActorLocation(), Goal) > 180.f) Go(Goal, 130.f); else D->Climb(); break;
	case Drop: D->Jump(); break;
	case Butt: if (FVector::Dist2D(D->GetActorLocation(), Dummy->GetActorLocation()) > 190.f) Go(Dummy->GetActorLocation(), 150.f); PC->SetControlRotation((Dummy->GetActorLocation() - D->GetActorLocation()).Rotation()); D->SetActorRotation(FRotator(0, PC->GetControlRotation().Yaw, 0)); D->Headbutt(); break;
	case Free: if (AHuntCharacter* What = D->FindInteractTarget()) D->FinishInteract(What); else Go(Friend->GetActorLocation() + FVector(0, 200, 0), 0.f); break;
	default: break;
	}
}
