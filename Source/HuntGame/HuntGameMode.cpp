#include "HuntGameMode.h"
#include "AnimalCharacter.h"
#include "WildWorld.h"
#include "HunterCharacter.h"
#include "HuntBot.h"
#include "HuntGame.h"
#include "HuntHUD.h"
#include "HuntItems.h"
#include "HuntPlayerController.h"
#include "EngineUtils.h"
#include "GameFramework/GameSession.h"
#include "IPAddress.h"
#include "HuntSteam.h"
#include "Kismet/GameplayStatics.h"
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

	State()->PlayersWithBots = PlayersWithBots;
	const bool bOnline = GetNetMode() == NM_ListenServer && HuntSteam::Ready() && !UGameplayStatics::HasOption(OptionsString, TEXT("bIsLanMatch"));
	HuntSteam::SetHosting(bOnline ? WildRig::Species(AWildWorld::Kind).MapTitle : TEXT(""));
	bool bAnyInterface = false;
	if (bOnline) State()->HostAddress = HuntSteam::MyCode();
	else if (ISocketSubsystem* Sockets = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
		if (GetNetMode() == NM_ListenServer) State()->HostAddress = Sockets->GetLocalHostAddr(*GLog, bAnyInterface)->ToString(false);
}

void AHuntGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	// Everyone who comes in through Steam brings their Steam name. Others get a plain one, so nobody's PC name is shown.
	++PlayersJoined;
	const FString Known = NewPlayer->IsLocalController() ? HuntSteam::MyName() : NewPlayer->PlayerState->GetUniqueId().GetType() == FName("Steam") ? NewPlayer->PlayerState->GetPlayerName() : FString();
	NewPlayer->PlayerState->SetPlayerName(Known.IsEmpty() ? FString::Printf(TEXT("Player %d"), PlayersJoined) : Known.Left(18));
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
	const int32 Hunters = State()->HuntersFor(Everyone.Num());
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
	if (bHunter) Where = AWildWorld::Ground(AWildWorld::Camp.X - 90.f + 180.f * Index, AWildWorld::Camp.Y + 250.f, 100.f);
	else
	{
		// Spread along an arc in the southern half: near enough to camp that hiding well matters.
		const float A = FMath::DegreesToRadians(35.f + 110.f * (Index + .5f) / FMath::Max(1, TeamSize));
		Where = AWildWorld::Ground(AWildWorld::Camp.X + FMath::Cos(A) * 3600.f, AWildWorld::Camp.Y + FMath::Sin(A) * 3600.f, 110.f);
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	UClass* Class = bHunter ? AHunterCharacter::StaticClass() : AAnimalCharacter::ClassFor(AWildWorld::Kind);
	APawn* Pawn = GetWorld()->SpawnActor<APawn>(Class, Where, FRotator(0, 90, 0), P);
	if (AAnimalCharacter* Deer = Cast<AAnimalCharacter>(Pawn)) if (Deer->Kind == EWild::Forest) {
		const AHuntPlayerState* P2 = C->GetPlayerState<AHuntPlayerState>();
		Deer->Trick = C->IsPlayerController() && P2 ? P2->DeerTrick : ETrick(FMath::RandRange(0, 1));
	}
	C->SetControlRotation(FRotator(-5, 90, 0));
	C->Possess(Pawn);
	if (APlayerController* PC = Cast<APlayerController>(C)) PC->ClientSetRotation(FRotator(-5, 90, 0));
}

void AHuntGameMode::CountAnimals()
{
	int32 Free = 0;
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) if (It->State != EAnimalState::Caged && It->GetController()) ++Free;
	State()->AnimalsFree = Free;
}

void AHuntGameMode::DartHit(AHuntCharacter* Hunter, AAnimalCharacter* Deer)
{
	if (!Hunter || !State()->IsRoundRunning() || Deer->State != EAnimalState::Free) return;
	if (Cast<AAnimalCharacter>(Hunter)) State()->Announce(Hunter == Deer ? Deer->PlayerLabel() + TEXT(" shot itself!") : Hunter->PlayerLabel() + TEXT(" shot its own friend!"), NAME_None);
	const float Now = Deer->ServerNow();
	Deer->bBush = false;
	if (Deer->bInTree) Deer->LeaveTree(FVector(0, 0, 80));
	if (Now < Deer->SecondDartUntil)
	{
		Deer->State = EAnimalState::Asleep;
		Deer->WakeAt = Now + 20.f;
		Deer->SlowUntil = 0.f;
		Deer->DropGun();
		State()->Announce(Deer->PlayerLabel() + TEXT(" is asleep. Get there before it wakes up!"), "S_Hit");
	}
	else
	{
		Deer->SecondDartUntil = Now + 15.f;
		Deer->SlowUntil = Now + 5.f;
		State()->Announce(Deer->PlayerLabel() + TEXT(" was hit by a dart"), "S_Hit");
	}
}

void AHuntGameMode::Catch(AHunterCharacter* Hunter, AAnimalCharacter* Deer)
{
	if (!Deer || (Deer->State != EAnimalState::Asleep && !Deer->IsTangled())) return;
	Deer->TangledUntil = Deer->SlowUntil = 0.f;
	Deer->bBush = false;
	Deer->DropGun();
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
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) if (It->State == EAnimalState::Caged) Used.Add(It->CageIndex);
		Deer->CageIndex = 0;
		for (int32 i : {3, 2, 4, 1, 5, 0, 6}) if (!Used.Contains(i)) { Deer->CageIndex = i; break; }
		Deer->State = EAnimalState::Caged;
		if (AWildWorld* F = AWildWorld::Get(this)) Deer->TeleportTo(F->CageSpot(Deer->CageIndex) + FVector(0, 0, 80), FRotator(0, 90, 0), false, true);
		State()->Announce(Deer->PlayerLabel() + TEXT(" was caught and caged"), "S_Cage");
	}
	CountAnimals();
}

bool AHuntGameMode::IsAlone(const AHunterCharacter* Hunter) const
{
	if (FVector2D::Distance(FVector2D(Hunter->GetActorLocation()), AWildWorld::Camp) < 2000.f) return false;   // camp is safe
	for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
		if (*It != Hunter && !It->IsDazed() && FVector::Dist2D(It->GetActorLocation(), Hunter->GetActorLocation()) < 2500.f) return false;
	return true;
}

void AHuntGameMode::HitHunter(AAnimalCharacter* Animal, AHunterCharacter* Hunter, EHit Hit)
{
	const float Now = Hunter->ServerNow();
	if (Now < Hunter->SafeUntil || Hunter->IsDazed()) return;
	// One animal cannot keep a hunter busy with shoves: it has to wait, or bring a friend.
	const float* Last = Hunter->RecentHits.Find(Animal);
	if (Last && Now - *Last < 6.f && Hit == EHit::Shove) return;
	struct FBlow { float Out, Up; bool bHeavy; const TCHAR* News; const TCHAR* Flat; };
	static const FBlow Blows[] = {
		{650, 260, false, TEXT(" headbutted "), nullptr},
		{650, 260, true, TEXT(" landed on "), TEXT(" was flattened from above by ")},
		{1250, 470, true, TEXT(" drop kicked "), TEXT(" was drop kicked flat by ")},
		{1650, 420, false, TEXT(" rammed "), nullptr},
		{620, 330, true, TEXT(" slapped a fish in the face of "), TEXT(" was slapped silly with a fish by ")}};
	const FBlow& B = Blows[int32(Hit)];
	const float Strong = Animal->Kind == EWild::Mountain && Hit == EHit::Shove ? 1.4f : 1.f;
	const FVector Away = (Hunter->GetActorLocation() - Animal->GetActorLocation()).GetSafeNormal2D();
	Hunter->LaunchCharacter(Away * B.Out * Strong + FVector(0, 0, B.Up), true, true);
	Hunter->MulticastShoved();
	Hunter->ShovedBy = Animal;
	Hunter->ShovedAt = Now;
	if (Hit == EHit::Fish) Hunter->SpinUntil = Now + .9f;
	if (AHuntPlayerState* P = Animal->GetPlayerState<AHuntPlayerState>()) P->AddPoints(5);
	Hunter->RecentHits.Add(Animal, Now);
	int32 Pack = 0;
	for (const auto& H : Hunter->RecentHits) if (H.Key.IsValid() && Now - H.Value < 9.f) ++Pack;
	if (!IsAlone(Hunter) || (Pack < 2 && !B.bHeavy))
	{
		const FString Verb = Hit == EHit::Shove ? FString::Printf(TEXT(" %s "), Animal->Species().Shoved) : FString(B.News);
		State()->Announce(Animal->PlayerLabel() + Verb + Hunter->PlayerLabel(), NAME_None);
		return;
	}
	KnockDown(Animal, Hunter, B.bHeavy ? B.Flat + Animal->PlayerLabel() : FString(TEXT(" was knocked down by the pack")));
}

void AHuntGameMode::Fell(AHunterCharacter* Hunter)
{
	AAnimalCharacter* Animal = Hunter->ShovedBy.Get();
	const float Now = Hunter->ServerNow();
	if (!Animal || Now - Hunter->ShovedAt > 5.f || Now < Hunter->SafeUntil || Hunter->IsDazed()) return;
	KnockDown(Animal, Hunter, TEXT(" was sent flying off a ledge by ") + Animal->PlayerLabel());
}

void AHuntGameMode::Splat(AAnimalCharacter* Animal, AHunterCharacter* Hunter)
{
	if (Hunter->ServerNow() < Hunter->SplatUntil - 2.f) return;
	Hunter->SplatUntil = Hunter->ServerNow() + AHunterCharacter::SplatSeconds;
	if (AHuntPlayerState* P = Animal->GetPlayerState<AHuntPlayerState>()) P->AddPoints(5);
	State()->Announce(Animal->PlayerLabel() + TEXT(" got ") + Hunter->PlayerLabel() + TEXT(" right in the face"), "S_Splat");
}

void AHuntGameMode::Drug(AHuntCharacter* Shooter, AHunterCharacter* Hunter)
{
	if (!State()->IsRoundRunning() || Hunter->IsDazed()) return;
	Hunter->WoozyUntil = Hunter->ServerNow() + AHunterCharacter::WoozySeconds;
	if (AHuntPlayerState* P = Shooter->GetPlayerState<AHuntPlayerState>()) P->AddPoints(10);
	State()->Announce(Shooter->PlayerLabel() + TEXT(" shot ") + Hunter->PlayerLabel() + TEXT(" with their own dart gun!"), "S_Hit");
}

void AHuntGameMode::Clonk(AAnimalCharacter* Animal, AHunterCharacter* Hunter)
{
	if (!State()->IsRoundRunning() || Hunter->IsDazed()) return;
	KnockDown(Animal, Hunter, TEXT(" was hit on the head with a dart gun by ") + Animal->PlayerLabel());
	Hunter->DazedUntil = Hunter->ServerNow() + 3.f;
}

void AHuntGameMode::KnockDown(AAnimalCharacter* Animal, AHunterCharacter* Hunter, const FString& News)
{
	const float Now = Hunter->ServerNow();
	Hunter->RecentHits.Empty();
	Hunter->DazedUntil = Now + 5.f;
	Hunter->SafeUntil = Now + 15.f;
	auto Drop = [&](EHuntItem Item)
	{
		const FVector P = Hunter->GetActorLocation() + FRotator(0, FMath::FRandRange(0.f, 360.f), 0).Vector() * FMath::FRandRange(350.f, 600.f);
		ADroppedItem::Drop(GetWorld(), P, Item, true);
	};
	if (Hunter->bArmed) Drop(EHuntItem::Rifle);
	for (int32 i = 0; i < Hunter->Traps; ++i) Drop(EHuntItem::Trap);
	Hunter->bArmed = false;
	Hunter->Traps = 0;
	if (AHuntPlayerState* P = Animal->GetPlayerState<AHuntPlayerState>()) P->AddPoints(20);
	State()->Announce(Hunter->PlayerLabel() + News + TEXT("!"), "S_Bonk");
}

void AHuntGameMode::NextMap()
{
	if (State()->Phase != EHuntPhase::Lobby && State()->Phase != EHuntPhase::Results) return;
	GoToMap(EWild((int32(AWildWorld::Kind) + 1) % WildCount));
}

void AHuntGameMode::GoToMap(EWild Kind)
{
	if (!GetWorld()->NextURL.IsEmpty()) return;   // already on the way
	const FString Next = WildRig::Species(Kind).Map;
	GetWorld()->ServerTravel(TEXT("/Game/Maps/") + Next + (GetNetMode() == NM_ListenServer ? TEXT("?listen") : TEXT("")) + (UGameplayStatics::HasOption(OptionsString, TEXT("bIsLanMatch")) ? TEXT("?bIsLanMatch=1") : TEXT("")), true);
}

void AHuntGameMode::Tangle(AAnimalCharacter* Deer)
{
	Deer->TangledUntil = Deer->ServerNow() + 8.f;
	Deer->bBush = false;
	State()->Announce(Deer->PlayerLabel() + TEXT(" is tangled in a net!"), "S_Hit");
}

void AHuntGameMode::Rescue(AAnimalCharacter* Rescuer, AAnimalCharacter* Deer)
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
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		if (It->State != EAnimalState::Caged) if (AHuntPlayerState* P = It->GetPlayerState<AHuntPlayerState>()) P->AddPoints(40);
	SetPhase(EHuntPhase::Results, 15.f);
	State()->Announce(FString(Winner == EHuntTeam::Hunters ? TEXT("Hunters win: ") : TEXT("Animals win: ")) + Why, "S_Horn");
}

void AHuntGameMode::Tick(float Dt)
{
	Super::Tick(Dt);
	static const bool bSteamTest = FParse::Param(FCommandLine::Get(), TEXT("HuntSteamTest"));
	if (bSteamTest) HuntSteam::TestServer();
	AHuntGameState* GS = State();
	if (!GS) return;
	const float Now = GS->GetServerWorldTimeSeconds();
	const bool bDone = Now >= GS->PhaseEnds;
	static const bool bHop = FParse::Param(FCommandLine::Get(), TEXT("HuntHop"));   // tests changing the map after every round
	if (bHop && GS->Phase == EHuntPhase::Results && Now > GS->PhaseEnds - 3.f && GetWorld()->NextURL.IsEmpty()) NextMap();

	if (AWildWorld::Kind == EWild::Mountain && GS->IsRoundRunning())
	{
		const bool bNow = AWildWorld::Get(this)->Blizzard() > .1f;
		if (bNow && !bStorm) GS->Announce(TEXT("A blizzard! It covers every footprint"), "S_Wind");
		bStorm = bNow;
	}
	if (GS->IsRoundRunning())
	{
		int32 Hunters = 0;
		for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It) if (It->GetController()) ++Hunters;
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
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
				for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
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
				for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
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
