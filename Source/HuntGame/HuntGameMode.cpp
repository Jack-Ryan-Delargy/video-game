#include "HuntGameMode.h"
#include "DeerCharacter.h"
#include "ForestWorld.h"
#include "HunterCharacter.h"
#include "HuntBot.h"
#include "HuntGame.h"
#include "HuntHUD.h"
#include "HuntItems.h"
#include "HuntPlayerController.h"
#include "EngineUtils.h"
#include "GameFramework/GameSession.h"
#include "IPAddress.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SocketSubsystem.h"

AHuntGameMode::AHuntGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	GameStateClass = AHuntGameState::StaticClass();
	PlayerStateClass = AHuntPlayerState::StaticClass();
	PlayerControllerClass = AHuntPlayerController::StaticClass();
	HUDClass = AHuntHUD::StaticClass();
	DefaultPawnClass = nullptr;
	SpectatorClass = nullptr;
}

void AHuntGameMode::BeginPlay()
{
	Super::BeginPlay();
	const TCHAR* Cmd = FCommandLine::Get();
	FParse::Value(Cmd, TEXT("HuntRound="), RoundSeconds);
	FParse::Value(Cmd, TEXT("HuntHide="), HideSeconds);
	FParse::Value(Cmd, TEXT("HuntFinal="), FinalPushSeconds);
	bWatchOnly = FParse::Param(Cmd, TEXT("HuntWatch"));
	bAutoStart = bWatchOnly || FParse::Param(Cmd, TEXT("HuntAuto"));

	bool bAnyInterface = false;
	if (ISocketSubsystem* Sockets = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
		if (GetNetMode() == NM_ListenServer) State()->HostAddress = Sockets->GetLocalHostAddr(*GLog, bAnyInterface)->ToString(false);
}

void AHuntGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	// Plain names for now, so nobody's PC name is shown. Steam names come with the Steam step.
	NewPlayer->PlayerState->SetPlayerName(FString::Printf(TEXT("Player %d"), ++PlayersJoined));
	if (!NewPlayer->IsLocalController()) State()->Announce(NewPlayer->PlayerState->GetPlayerName() + TEXT(" joined"), "S_Tick");
	FString WantedRole;
	if (NewPlayer->IsLocalController() && FParse::Value(FCommandLine::Get(), TEXT("HuntRole="), WantedRole))
		NewPlayer->GetPlayerState<AHuntPlayerState>()->Wish = WantedRole == TEXT("hunter") ? EHuntTeam::Hunters : EHuntTeam::Animals;
}

void AHuntGameMode::Logout(AController* Exiting)
{
	if (State() && Exiting->IsPlayerController() && Exiting->PlayerState) State()->Announce(Exiting->PlayerState->GetPlayerName() + TEXT(" left"), "S_Tick");
	Super::Logout(Exiting);
}

void AHuntGameMode::ToggleBots() { if (!State()->IsRoundRunning()) State()->bBots = !State()->bBots; }

void AHuntGameMode::SetPhase(EHuntPhase Phase, float Seconds)
{
	State()->Phase = Phase;
	State()->PhaseEnds = State()->GetServerWorldTimeSeconds() + Seconds;
	State()->ForceNetUpdate();
}

void AHuntGameMode::ClearPawns()
{
	TArray<AHuntCharacter*> All;
	for (TActorIterator<AHuntCharacter> It(GetWorld()); It; ++It) All.Add(*It);
	for (AHuntCharacter* C : All)
	{
		if (AController* Driver = C->GetController()) Driver->UnPossess();
		C->Destroy();
	}
	for (TActorIterator<ADroppedItem> It(GetWorld()); It; ++It) It->Destroy();
	for (TActorIterator<ANetTrap> It(GetWorld()); It; ++It) It->Destroy();
}

void AHuntGameMode::MatchBotCount()
{
	int32 Humans = 0;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It) ++Humans;
	if (bWatchOnly) Humans = 0;
	// One person cannot play alone, so computer players always fill in then.
	const int32 Want = State()->bBots || Humans < 2 ? FMath::Max(0, PlayersWithBots - Humans) : 0;
	Bots.RemoveAll([](const AHuntBot* B) { return !IsValid(B); });
	while (Bots.Num() > Want) Bots.Pop()->Destroy();
	static const TCHAR* Names[] = {TEXT("Acorn"), TEXT("Bramble"), TEXT("Clover"), TEXT("Hazel"), TEXT("Thistle"), TEXT("Rowan"), TEXT("Moss"), TEXT("Sorrel")};
	while (Bots.Num() < Want)
	{
		AHuntBot* B = GetWorld()->SpawnActor<AHuntBot>();
		B->PlayerState->SetPlayerName(FString::Printf(TEXT("%s (computer)"), Names[Bots.Num() % 8]));
		Bots.Add(B);
	}
}

void AHuntGameMode::StartRound()
{
	if (State()->IsRoundRunning()) return;
	ClearPawns();
	MatchBotCount();
	TArray<AController*> Everyone;
	if (!bWatchOnly) for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It) if (It->Get()->PlayerState) Everyone.Add(It->Get());
	for (AHuntBot* B : Bots) Everyone.Add(B);
	if (Everyone.Num() < 2) return;

	const int32 Round = ++State()->Round;
	auto Priority = [](const AController* C)
	{
		const AHuntPlayerState* P = C->GetPlayerState<AHuntPlayerState>();
		return P->LastHunterRound * 10 + (P->Wish == EHuntTeam::Hunters ? -10000 : P->Wish == EHuntTeam::Animals ? 10000 : 0) + (C->IsPlayerController() ? 0 : 5);
	};
	for (int32 i = Everyone.Num() - 1; i > 0; --i) Everyone.Swap(i, FMath::RandRange(0, i));
	Everyone.StableSort([&](const AController& A, const AController& B) { return Priority(&A) < Priority(&B); });
	const int32 Hunters = Everyone.Num() >= 6 ? 2 : 1;
	for (int32 i = 0; i < Everyone.Num(); ++i)
	{
		const bool bHunter = i < Hunters;
		AHuntPlayerState* P = Everyone[i]->GetPlayerState<AHuntPlayerState>();
		P->Team = bHunter ? EHuntTeam::Hunters : EHuntTeam::Animals;
		P->bOut = false;
		P->TimesCaught = 0;
		if (bHunter) P->LastHunterRound = Round;
		SpawnFor(Everyone[i], P->Team, bHunter ? i : i - Hunters, bHunter ? Hunters : Everyone.Num() - Hunters);
	}
	State()->Winner = EHuntTeam::None;
	State()->AnimalsTotal = Everyone.Num() - Hunters;
	State()->RoundEnds = State()->GetServerWorldTimeSeconds() + RoundSeconds;
	State()->NewRound();
	SetPhase(EHuntPhase::Hide, HideSeconds);
	CountAnimals();
	State()->Announce(FString::Printf(TEXT("Round %d: animals, find a place to hide!"), Round), "S_Horn");
}

void AHuntGameMode::SpawnFor(AController* C, EHuntTeam Team, int32 Index, int32 TeamSize)
{
	const bool bHunter = Team == EHuntTeam::Hunters;
	FVector Where;
	if (bHunter) Where = AForestWorld::Ground(AForestWorld::Camp.X - 90.f + 180.f * Index, AForestWorld::Camp.Y + 250.f, 100.f);
	else
	{
		// Spread along an arc in the southern half: near enough to camp that hiding well matters.
		const float A = FMath::DegreesToRadians(35.f + 110.f * (Index + .5f) / FMath::Max(1, TeamSize));
		Where = AForestWorld::Ground(AForestWorld::Camp.X + FMath::Cos(A) * 3600.f, AForestWorld::Camp.Y + FMath::Sin(A) * 3600.f, 90.f);
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	UClass* Class = bHunter ? AHunterCharacter::StaticClass() : ADeerCharacter::StaticClass();
	APawn* Pawn = GetWorld()->SpawnActor<APawn>(Class, Where, FRotator(0, 90, 0), P);
	if (ADeerCharacter* Deer = Cast<ADeerCharacter>(Pawn)) Deer->Trick = EDeerTrick(FMath::RandRange(0, 2));
	C->SetControlRotation(FRotator(-5, 90, 0));
	C->Possess(Pawn);
	if (APlayerController* PC = Cast<APlayerController>(C)) PC->ClientSetRotation(FRotator(-5, 90, 0));
}

void AHuntGameMode::CountAnimals()
{
	int32 Free = 0;
	for (TActorIterator<ADeerCharacter> It(GetWorld()); It; ++It) if (It->State != EAnimalState::Caged && It->GetController()) ++Free;
	State()->AnimalsFree = Free;
}

void AHuntGameMode::DartHit(AHunterCharacter* Hunter, ADeerCharacter* Deer)
{
	if (!Hunter || !State()->IsRoundRunning() || Deer->State != EAnimalState::Free) return;
	if (Deer->bDecoy)
	{
		State()->Announce(Hunter->PlayerLabel() + TEXT(" shot a fake deer!"), "S_Boing");
		Deer->Destroy();
		return;
	}
	const float Now = Deer->ServerNow();
	Deer->bBush = false;
	if (Deer->bInTree) Deer->LeaveTree(FVector(0, 0, 80));
	if (Now < Deer->SecondDartUntil)
	{
		Deer->State = EAnimalState::Asleep;
		Deer->WakeAt = Now + 20.f;
		Deer->SlowUntil = 0.f;
		State()->Announce(Deer->PlayerLabel() + TEXT(" is asleep. Get there before it wakes up!"), "S_Hit");
	}
	else
	{
		Deer->SecondDartUntil = Now + 15.f;
		Deer->SlowUntil = Now + 5.f;
		State()->Announce(Deer->PlayerLabel() + TEXT(" was hit by a dart"), "S_Hit");
	}
}

void AHuntGameMode::Catch(AHunterCharacter* Hunter, ADeerCharacter* Deer)
{
	if (!Deer || Deer->bDecoy || (Deer->State != EAnimalState::Asleep && !Deer->IsTangled())) return;
	Deer->TangledUntil = Deer->SlowUntil = 0.f;
	Deer->bBush = false;
	AHuntPlayerState* H = Hunter->GetPlayerState<AHuntPlayerState>();
	AHuntPlayerState* D = Deer->GetPlayerState<AHuntPlayerState>();
	if (H) { ++H->Catches; H->AddPoints(50); }
	if (D && ++D->TimesCaught >= 2)
	{
		State()->Announce(Deer->PlayerLabel() + TEXT(" was caught again and is out this round"), "S_Cage");
		D->bOut = true;
		if (AController* C = Deer->GetController()) C->UnPossess();
		Deer->Destroy();
	}
	else
	{
		TSet<int32> Used;
		for (TActorIterator<ADeerCharacter> It(GetWorld()); It; ++It) if (It->State == EAnimalState::Caged) Used.Add(It->CageIndex);
		Deer->CageIndex = 0;
		for (int32 i : {3, 2, 4, 1, 5, 0, 6}) if (!Used.Contains(i)) { Deer->CageIndex = i; break; }
		Deer->State = EAnimalState::Caged;
		if (AForestWorld* F = AForestWorld::Get(this)) Deer->TeleportTo(F->CageSpot(Deer->CageIndex) + FVector(0, 0, 80), FRotator(0, 90, 0), false, true);
		State()->Announce(Deer->PlayerLabel() + TEXT(" was caught and caged"), "S_Cage");
	}
	CountAnimals();
}

bool AHuntGameMode::IsAlone(const AHunterCharacter* Hunter) const
{
	if (FVector2D::Distance(FVector2D(Hunter->GetActorLocation()), AForestWorld::Camp) < 2000.f) return false;   // camp is safe
	for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
		if (*It != Hunter && !It->IsDazed() && FVector::Dist2D(It->GetActorLocation(), Hunter->GetActorLocation()) < 2500.f) return false;
	return true;
}

void AHuntGameMode::HitHunter(ADeerCharacter* Deer, AHunterCharacter* Hunter, bool bHeavy)
{
	const float Now = Hunter->ServerNow();
	if (Now < Hunter->SafeUntil || Hunter->IsDazed()) return;
	// One deer cannot keep a hunter busy alone: it has to wait, or bring a friend.
	const float* Last = Hunter->RecentHits.Find(Deer);
	if (Last && Now - *Last < 6.f && !bHeavy) return;
	const FVector Away = (Hunter->GetActorLocation() - Deer->GetActorLocation()).GetSafeNormal2D();
	Hunter->LaunchCharacter(Away * 650.f + FVector(0, 0, 260), true, true);
	Hunter->MulticastShoved();
	if (AHuntPlayerState* P = Deer->GetPlayerState<AHuntPlayerState>()) P->AddPoints(5);
	Hunter->RecentHits.Add(Deer, Now);
	int32 Pack = 0;
	for (const auto& H : Hunter->RecentHits) if (H.Key.IsValid() && Now - H.Value < 9.f) ++Pack;
	if (!IsAlone(Hunter) || (Pack < 2 && !bHeavy))
	{
		State()->Announce(Deer->PlayerLabel() + TEXT(" headbutted ") + Hunter->PlayerLabel(), NAME_None);
		return;
	}

	// Down they go, and everything they carry flies off.
	Hunter->RecentHits.Empty();
	Hunter->DazedUntil = Now + 5.f;
	Hunter->SafeUntil = Now + 15.f;
	auto Drop = [&](EHuntItem Item)
	{
		const float Limit = AForestWorld::PlayHalfSize - 300.f;
		const FVector P = Hunter->GetActorLocation() + FRotator(0, FMath::FRandRange(0.f, 360.f), 0).Vector() * FMath::FRandRange(350.f, 600.f);
		if (ADroppedItem* D = GetWorld()->SpawnActor<ADroppedItem>(AForestWorld::Ground(FMath::Clamp(P.X, -Limit, Limit), FMath::Clamp(P.Y, -Limit, Limit)), FRotator::ZeroRotator)) D->Item = Item;
	};
	if (Hunter->bArmed) Drop(EHuntItem::Rifle);
	for (int32 i = 0; i < Hunter->Traps; ++i) Drop(EHuntItem::Trap);
	Hunter->bArmed = false;
	Hunter->Traps = 0;
	if (AHuntPlayerState* P = Deer->GetPlayerState<AHuntPlayerState>()) P->AddPoints(20);
	State()->Announce(Hunter->PlayerLabel() + (bHeavy ? TEXT(" was flattened from above by ") + Deer->PlayerLabel() : FString(TEXT(" was knocked down by the pack"))) + TEXT("!"), "S_Bonk");
}

void AHuntGameMode::Tangle(ADeerCharacter* Deer)
{
	if (Deer->bDecoy) { Deer->Destroy(); return; }
	Deer->TangledUntil = Deer->ServerNow() + 8.f;
	Deer->bBush = false;
	State()->Announce(Deer->PlayerLabel() + TEXT(" is tangled in a net!"), "S_Hit");
}

void AHuntGameMode::Rescue(ADeerCharacter* Rescuer, ADeerCharacter* Deer)
{
	if (!Deer || Deer->State != EAnimalState::Caged) return;
	Deer->State = EAnimalState::Free;
	Deer->SecondDartUntil = 0.f;
	Deer->TeleportTo(Deer->GetActorLocation() + FVector(0, 260, 20), FRotator(0, 90, 0), false, true);
	if (AHuntPlayerState* P = Rescuer->GetPlayerState<AHuntPlayerState>()) { ++P->Rescues; P->AddPoints(30); }
	State()->Announce(Rescuer->PlayerLabel() + TEXT(" freed ") + Deer->PlayerLabel(), "S_Free");
	CountAnimals();
}

void AHuntGameMode::EndRound(EHuntTeam Winner, const FString& Why)
{
	State()->Winner = Winner;
	for (TActorIterator<ADeerCharacter> It(GetWorld()); It; ++It)
		if (It->State != EAnimalState::Caged) if (AHuntPlayerState* P = It->GetPlayerState<AHuntPlayerState>()) P->AddPoints(40);
	SetPhase(EHuntPhase::Results, 15.f);
	State()->Announce(FString(Winner == EHuntTeam::Hunters ? TEXT("Hunters win: ") : TEXT("Animals win: ")) + Why, "S_Horn");
}

void AHuntGameMode::Tick(float Dt)
{
	Super::Tick(Dt);
	AHuntGameState* GS = State();
	if (!GS) return;
	const float Now = GS->GetServerWorldTimeSeconds();
	const bool bDone = Now >= GS->PhaseEnds;

	if (GS->IsRoundRunning())
	{
		int32 Hunters = 0;
		for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It) if (It->GetController()) ++Hunters;
		for (TActorIterator<ADeerCharacter> It(GetWorld()); It; ++It)
			if (It->State == EAnimalState::Asleep && Now > It->WakeAt)
			{
				It->State = EAnimalState::Free;
				It->SecondDartUntil = 0.f;
				GS->Announce(It->PlayerLabel() + TEXT(" woke up"), "S_Tick");
			}
		if (Now > NextSecond)
		{
			// A point for every five seconds spent free.
			NextSecond = Now + 5.f;
			if (GS->Phase != EHuntPhase::Hide)
				for (TActorIterator<ADeerCharacter> It(GetWorld()); It; ++It)
					if (It->State == EAnimalState::Free) if (AHuntPlayerState* P = It->GetPlayerState<AHuntPlayerState>()) P->AddPoints(1);
		}
		CountAnimals();
		if (Hunters == 0) { EndRound(EHuntTeam::Animals, TEXT("no hunters are left")); return; }
		if (GS->AnimalsFree == 0) { EndRound(EHuntTeam::Hunters, TEXT("every animal was caught")); return; }
	}
	switch (GS->Phase)
	{
	case EHuntPhase::Lobby:
		if (bAutoStart && Now > 3.f) StartRound();
		break;
	case EHuntPhase::Hide:
		if (bDone)
		{
			SetPhase(EHuntPhase::Hunt, FMath::Max(1.f, GS->RoundEnds - FinalPushSeconds - Now));
			GS->Announce(TEXT("The hunt is on!"), "S_Horn");
			// For testing lock picking (-HuntCaged): start with one computer deer already caged.
			if (FParse::Param(FCommandLine::Get(), TEXT("HuntCaged")))
				for (TActorIterator<ADeerCharacter> It(GetWorld()); It; ++It)
					if (Bots.Contains(Cast<AHuntBot>(It->GetController())))
					{
						It->State = EAnimalState::Asleep;
						for (TActorIterator<AHunterCharacter> H(GetWorld()); H; ++H) { Catch(*H, *It); break; }
						break;
					}
		}
		break;
	case EHuntPhase::Hunt:
		if (bDone)
		{
			SetPhase(EHuntPhase::FinalPush, GS->RoundEnds - Now);
			GS->Announce(TEXT("Final push: the cages are locked for good"), "S_Horn");
		}
		break;
	case EHuntPhase::FinalPush:
		if (bDone)
		{
			const bool bAnimals = GS->AnimalsFree * 2 >= GS->AnimalsTotal;
			EndRound(bAnimals ? EHuntTeam::Animals : EHuntTeam::Hunters, FString::Printf(TEXT("%d of %d still free"), GS->AnimalsFree, GS->AnimalsTotal));
		}
		break;
	case EHuntPhase::Results:
		if (bDone)
		{
			ClearPawns();
			SetPhase(EHuntPhase::Lobby, 0.f);
			StartRound();
		}
		break;
	}
}
