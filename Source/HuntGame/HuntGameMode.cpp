#include "HuntGameMode.h"
#include "HuntRecord.h"
#include "HuntLesson.h"
#include "HuntLooks.h"
#include "AnimalCharacter.h"
#include "WildWorld.h"
#include "WildBurrow.h"
#include "HunterCharacter.h"
#include "HuntBot.h"
#include "HuntGame.h"
#include "HuntPrefs.h"
#include "HuntHUD.h"
#include "HuntCamp.h"
#include "HuntItems.h"
#include "HuntArms.h"
#include "HuntEscape.h"
#include "Herd.h"
#include "LowPoly.h"
#include "HuntPlayerController.h"
#include "EngineUtils.h"
#include "GameFramework/GameSession.h"
#include "IPAddress.h"
#include "HuntSteam.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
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

static const TCHAR* TimeNames[] = {TEXT("HideTime"), TEXT("RoundTime"), TEXT("FinalTime"), TEXT("CookTime")};

float AHuntGameMode::TimeLow(ETimes Which) { return Which == ETimes::Round ? 120.f : 10.f; }
float AHuntGameMode::TimeHigh(ETimes Which) { return Which == ETimes::Round ? 1800.f : 180.f; }

void AHuntGameMode::SetTime(ETimes Which, float Seconds, bool bSave)
{
	TArray<int32>& All = State()->Times;
	const int32 Step = Which == ETimes::Round ? 30 : 5;
	All[int32(Which)] = FMath::Clamp(FMath::RoundToInt32(Seconds / Step) * Step, int32(TimeLow(Which)), int32(TimeHigh(Which)));
	// The round has to hold the hiding, some hunting and the final push.
	const int32 Least = FMath::DivideAndRoundUp(State()->TimeOf(ETimes::Hide) + State()->TimeOf(ETimes::Final) + 30, 30) * 30;
	All[int32(ETimes::Round)] = FMath::Max(All[int32(ETimes::Round)], Least);
	State()->ForceNetUpdate();
	if (State()->StartsAt > 0.f) State()->StartsAt = FMath::Max(State()->StartsAt, float(State()->GetServerWorldTimeSeconds()) + 8.f);
	if (!bSave) return;
	for (int32 i = 0; i < 4; ++i) GConfig->SetInt(TEXT("HuntGame"), TimeNames[i], All[i], HuntPrefs::File());   // for the next game too
	HuntPrefs::Save();
}

// ---- The list of maps. Changing the map makes a new game mode, so all of this lives outside it.

struct FKeptScore { FString Name; int32 Points, Catches, Rescues, LastHunterRound, LastBeastRound; EHuntTeam Wish; ETrick DeerTrick; };
static TMap<FString, FKeptScore> KeptScores;
static TArray<uint8> MapList;
static int32 ListPos = 0, ListPeople = 0, KeptRound = 0;
static bool bListOn = false, bListLoop = false, bListRead = false;

void AHuntGameMode::Forget()
{
	KeptScores.Empty();
	ListPos = KeptRound = 0;
	bListOn = false;
}

int32 AHuntGameMode::People() const
{
	int32 N = 0;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It) ++N;
	return N;
}

FString AHuntGameMode::KeepKey(const APlayerState* Who)
{
	const APlayerController* PC = Cast<APlayerController>(Who->GetOwner());
	if (Who->IsABot()) return Who->GetPlayerName();
	if (PC && PC->IsLocalController()) return TEXT("host");
	return Who->GetUniqueId().IsValid() ? Who->GetUniqueId().ToString() : FString();
}

void AHuntGameMode::Keep()
{
	KeptRound = State()->Round;
	for (const APlayerState* P : State()->PlayerArray)
	{
		const AHuntPlayerState* H = Cast<AHuntPlayerState>(P);
		const FString Key = H ? KeepKey(H) : FString();
		if (!Key.IsEmpty()) KeptScores.Add(Key, {H->GetPlayerName(), H->Points, H->Catches, H->Rescues, H->LastHunterRound, H->LastBeastRound, H->Wish, H->DeerTrick});
	}
}

void AHuntGameMode::GiveBack(APlayerState* Who)
{
	AHuntPlayerState* H = Cast<AHuntPlayerState>(Who);
	const FKeptScore* K = H ? KeptScores.Find(KeepKey(H)) : nullptr;
	if (!K) return;
	H->SetPlayerName(K->Name);
	H->Points = K->Points; H->Catches = K->Catches; H->Rescues = K->Rescues; H->LastHunterRound = K->LastHunterRound; H->LastBeastRound = K->LastBeastRound; H->Wish = K->Wish; H->DeerTrick = K->DeerTrick;
	UE_LOG(LogHunt, Log, TEXT("Kept the score of %s: %d points"), *K->Name, K->Points);
}

void AHuntGameMode::ShowList()
{
	State()->Playlist = MapList;
	State()->PlayPos = ListPos;
	State()->bPlaying = bListOn;
	State()->bLoop = bListLoop;
	State()->ForceNetUpdate();
}

void AHuntGameMode::ListChanged()
{
	if (!MapList.Num()) { bListOn = false; ListPos = 0; }
	if (State()->Phase == EHuntPhase::Lobby) ListPos = MapList.Num() ? FMath::Clamp(ListPos, 0, MapList.Num() - 1) : 0;
	if (!bListOn) State()->StartsAt = 0.f;
	else if (State()->StartsAt > 0.f) State()->StartsAt = FMath::Max(State()->StartsAt, float(State()->GetServerWorldTimeSeconds()) + 8.f);
	FString Line;
	for (const uint8 M : MapList) Line += FString::Printf(TEXT("%d "), M);
	GConfig->SetString(TEXT("HuntGame"), TEXT("Playlist"), *Line, HuntPrefs::File());
	GConfig->SetBool(TEXT("HuntGame"), TEXT("PlaylistRepeats"), bListLoop, HuntPrefs::File());
	HuntPrefs::Save();
	ShowList();
}

void AHuntGameMode::ListAdd(EWild Kind)
{
	if (MapList.Num() >= LongestList) return;
	// The first map picked in the middle of a round: the list takes over when that round is done.
	if (!MapList.Num() && State()->Phase != EHuntPhase::Lobby) { bListOn = true; ListPos = -1; }
	MapList.Add(uint8(Kind));
	ListChanged();
}

void AHuntGameMode::ListRemove(int32 i)
{
	if (!MapList.IsValidIndex(i)) return;
	MapList.RemoveAt(i);
	if (i < ListPos || (i == ListPos && State()->Phase != EHuntPhase::Lobby)) --ListPos;   // what comes next stays the same
	ListChanged();
}

void AHuntGameMode::ListMove(int32 i, int32 Step)
{
	const int32 j = i + Step;
	if (!MapList.IsValidIndex(i) || !MapList.IsValidIndex(j)) return;
	MapList.Swap(i, j);
	if (State()->Phase != EHuntPhase::Lobby) { if (ListPos == i) ListPos = j; else if (ListPos == j) ListPos = i; }
	ListChanged();
}

void AHuntGameMode::ListClear() { MapList.Empty(); ListChanged(); }
void AHuntGameMode::ListRepeat() { bListLoop = !bListLoop; ListChanged(); }
void AHuntGameMode::ListStop() { bListOn = false; ListChanged(); }

void AHuntGameMode::PlayFromList()
{
	ListPos = FMath::Clamp(ListPos, 0, MapList.Num() - 1);
	bListOn = true;
	ShowList();
	const EWild Kind = EWild(MapList[ListPos]);
	UE_LOG(LogHunt, Log, TEXT("Playlist: round %d of %d is on %s"), ListPos + 1, MapList.Num(), WildRig::Species(Kind).Map);
	if (Kind == AWildWorld::Kind) StartRound(); else Travel(Kind);
}

void AHuntGameMode::AfterRound()
{
	ClearPawns();
	SetPhase(EHuntPhase::Lobby, 0.f);
	if (!MapList.Num()) { StartRound(); return; }
	if (++ListPos >= MapList.Num()) { ListPos = 0; bListOn &= bListLoop; }
	if (bListOn) PlayFromList();
	else { ShowList(); UE_LOG(LogHunt, Log, TEXT("Playlist: back to the waiting screen")); }
}

void AHuntGameMode::Go()
{
	if (Lesson) { Lesson->Skip(); return; }
	if (State()->Phase == EHuntPhase::Results) AfterRound();
	else if (State()->Phase == EHuntPhase::Lobby && GetWorld()->NextURL.IsEmpty()) { if (MapList.Num()) PlayFromList(); else StartRound(); }
}

void AHuntGameMode::BeginPlay()
{
	Super::BeginPlay();
	const TCHAR* Cmd = FCommandLine::Get();
	float* Limits[] = {&HideSeconds, &RoundSeconds, &FinalPushSeconds, &CookSeconds};
	static const TCHAR* Switches[] = {TEXT("HuntHide="), TEXT("HuntRound="), TEXT("HuntFinal="), TEXT("HuntCook=")};
	State()->Times.Empty();
	for (int32 i = 0; i < 4; ++i)
	{
		int32 Saved = 0;
		if (GConfig->GetInt(TEXT("HuntGame"), TimeNames[i], Saved, HuntPrefs::File()) && Saved > 0) *Limits[i] = FMath::Clamp(Saved, 10, 1800);
		FParse::Value(Cmd, Switches[i], *Limits[i]);
		State()->Times.Add(FMath::RoundToInt32(*Limits[i]));
	}
	GConfig->GetBool(TEXT("HuntGame"), TEXT("OwnCoins"), State()->bOwnCoinsNext, HuntPrefs::File());
	State()->bOwnCoinsNext |= FParse::Param(Cmd, TEXT("HuntOwnCoins"));
	if (GetNetMode() == NM_Standalone && AWildWorld::Kind == EWild::Forest && (UGameplayStatics::HasOption(OptionsString, TEXT("Lesson")) || FParse::Param(Cmd, TEXT("HuntLessonDrive")))) Lesson = GetWorld()->SpawnActor<AHuntLesson>();
	bWatchOnly = FParse::Param(Cmd, TEXT("HuntWatch"));
	bAutoStart = bWatchOnly || FParse::Param(Cmd, TEXT("HuntAuto"));

	FString Teams, TestHunters, TestAnimals;
	if (FParse::Value(Cmd, TEXT("HuntTeams="), Teams) && Teams.Split(TEXT("-"), &TestHunters, &TestAnimals)) PlayersWithBots = FMath::Clamp(FCString::Atoi(*TestHunters) + FCString::Atoi(*TestAnimals), 2, 12);
	State()->PlayersWithBots = PlayersWithBots;
	State()->Round = KeptRound;
	if (!bListRead)
	{
		bListRead = true;
		FString Line;
		GConfig->GetString(TEXT("HuntGame"), TEXT("Playlist"), Line, HuntPrefs::File());
		GConfig->GetBool(TEXT("HuntGame"), TEXT("PlaylistRepeats"), bListLoop, HuntPrefs::File());
		if (FParse::Value(Cmd, TEXT("HuntList="), Line)) Line.ReplaceInline(TEXT("-"), TEXT(" "));   // for tests: 0-0-5
		TArray<FString> Words;
		Line.ParseIntoArrayWS(Words);
		for (const FString& One : Words) if (MapList.Num() < LongestList) MapList.Add(uint8(FMath::Clamp(FCString::Atoi(*One), 0, WildCount - 1)));
	}
	bArrived = bListOn && MapList.IsValidIndex(ListPos) && EWild(MapList[ListPos]) == AWildWorld::Kind;
	if (!bArrived) bListOn = false;
	State()->StartsAt = bArrived ? -1.f : 0.f;
	ShowList();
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
	GiveBack(NewPlayer->PlayerState);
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
	for (TActorIterator<AFood> It(GetWorld()); It; ++It) It->Destroy();
	for (TActorIterator<ASmoke> It(GetWorld()); It; ++It) It->Destroy();
	for (TActorIterator<AGunShot> It(GetWorld()); It; ++It) It->Destroy();
	for (TActorIterator<AEscapePart> It(GetWorld()); It; ++It) It->Destroy();
	for (TActorIterator<AGetaway> It(GetWorld()); It; ++It) It->Destroy();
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
	static const TCHAR* Names[] = {TEXT("Acorn"), TEXT("Bramble"), TEXT("Clover"), TEXT("Hazel"), TEXT("Thistle"), TEXT("Rowan"), TEXT("Moss"), TEXT("Sorrel"), TEXT("Juniper"), TEXT("Nettle"), TEXT("Fern"), TEXT("Barley")};
	while (Bots.Num() < Want)
	{
		AHuntBot* B = GetWorld()->SpawnActor<AHuntBot>();
		B->PlayerState->SetPlayerName(FString::Printf(TEXT("%s (computer)"), Names[Bots.Num() % 12]));
		GiveBack(B->PlayerState);
		Bots.Add(B);
	}
}

void AHuntGameMode::StartRound()
{
	if (State()->IsRoundRunning()) return;
	HideSeconds = State()->TimeOf(ETimes::Hide);
	RoundSeconds = State()->TimeOf(ETimes::Round);
	FinalPushSeconds = State()->TimeOf(ETimes::Final);
	ClearPawns();
	MatchBotCount();
	TArray<AController*> Everyone;
	if (!bWatchOnly) for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It) if (It->Get()->PlayerState) Everyone.Add(It->Get());
	for (AHuntBot* B : Bots) Everyone.Add(B);
	if (Everyone.Num() < 2) return;

	const int32 Round = ++State()->Round;
	State()->StartsAt = 0.f;
	bArrived = false;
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
		P->bOut = P->bSoup = false;
		P->TimesCaught = 0;
		P->Tally = FHuntTally();
		P->BeastFill = 0.f;
		P->bBeastPass = false;
		P->Anger = 0;
		P->WildShots.Reset();
		P->Tally.PointsBefore = P->Points;
		P->Tally.RescuesBefore = P->Rescues;
		if (bHunter) P->LastHunterRound = Round;
		SpawnFor(Everyone[i], P->Team, bHunter ? i : i - Hunters, bHunter ? Hunters : Everyone.Num() - Hunters);
	}
	State()->Winner = EHuntTeam::None;
	State()->AnimalsTotal = Everyone.Num() - Hunters;
	State()->RoundEnds = State()->GetServerWorldTimeSeconds() + RoundSeconds;
	State()->NewRound();
	State()->UavUntil = 0.f;
	State()->WallsUntil.Init(0.f, Burrow::Walls);
	for (int32 i = Burrow::DirtWalls; i < Burrow::Walls; ++i) State()->WallsUntil[i] = AHuntGameState::StaysOpen;
	NextCave = State()->GetServerWorldTimeSeconds() + HideSeconds + 40.f;
	State()->Escape = EEscape::Closed;
	State()->EscapeOpens = State()->GetServerWorldTimeSeconds() + FMath::Max(RoundSeconds / 3.f, HideSeconds + 20.f);
	State()->PartsIn = State()->Holders = 0;
	State()->EscapeHeld = 0.f;
	NextAlarm = 0.f;
	State()->BeastCount = 0;
	State()->PlugsUntil.Init(0.f, Burrow::Holes);
	State()->PotFixedAt = -100.f;
	State()->BeastMeter = 0.f;
	State()->BeastStage = EBeast::Filling;
	State()->BeastWho = nullptr;
	State()->BeastFrom = State()->GetServerWorldTimeSeconds() + HideSeconds + FMath::Min(AHuntGameState::BeastWait, RoundSeconds * .25f);
	State()->Awards.Reset();
	State()->Podium.Reset();
	if (ALunch* Old = ALunch::Get(GetWorld())) Old->Destroy();
	GetWorld()->SpawnActor<ALunch>(ALunch::Table(), FRotator::ZeroRotator);
	State()->NewPurses(Hunters, Everyone.Num() - Hunters, RoundSeconds);
	static int32 Gift = -1;
	if (Gift < 0) { Gift = 0; FParse::Value(FCommandLine::Get(), TEXT("HuntCoins="), Gift); }   // to test the shops
	if (Gift) { State()->HunterCoins = State()->AnimalCoins = Gift; for (APlayerState* S : State()->PlayerArray) if (AHuntPlayerState* P = Cast<AHuntPlayerState>(S)) P->Coins = Gift; }
	SetPhase(EHuntPhase::Hide, HideSeconds);
	CountAnimals();
	State()->Announce(FString::Printf(TEXT("%s: animals, find a place to hide!"), *(bListOn && MapList.Num() ? FString::Printf(TEXT("Round %d of %d"), ListPos + 1, MapList.Num()) : FString::Printf(TEXT("Round %d"), Round))), "S_Horn");
}

void AHuntGameMode::Dress(AHuntCharacter* Body, AController* C)
{
	AHuntPlayerState* P = C->GetPlayerState<AHuntPlayerState>();
	if (!Body || !P) return;
	if (!C->IsPlayerController())
	{
		const int32 Mine = Bots.IndexOfByPredicate([C](const AHuntBot* B) { return B == C; }) + State()->Round * 2;   // they have no player number of their own
		P->Outfit = uint8((Mine * 5 + 1) % HuntLooks::Outfits);
		P->Fur = uint8(Mine % HuntLooks::Furs);
	}
	Body->SetLook(Body->IsA<AHunterCharacter>() ? P->Outfit : P->Fur);
}

void AHuntGameMode::SpawnFor(AController* C, EHuntTeam Team, int32 Index, int32 TeamSize)
{
	const bool bHunter = Team == EHuntTeam::Hunters;
	FVector Where;
	if (bHunter) Where = AWildWorld::Ground(AWildWorld::Camp.X - 90.f + 180.f * (Index % 4), AWildWorld::Camp.Y + 250.f + 180.f * (Index / 4), 100.f);
	else
	{
		// Spread along an arc in the southern half: near enough to camp that hiding well matters.
		const float A = FMath::DegreesToRadians(35.f + 110.f * (Index + .5f) / FMath::Max(1, TeamSize));
		Where = AWildWorld::Ground(AWildWorld::Camp.X + FMath::Cos(A) * 3600.f, AWildWorld::Camp.Y + FMath::Sin(A) * 3600.f, 110.f);
		if (AWildWorld::Kind == EWild::Burrow) Where = Burrow::Start(Index) + FVector(0, 0, 60);
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	UClass* Class = bHunter ? AHunterCharacter::StaticClass() : AAnimalCharacter::ClassFor(AWildWorld::Kind);
	APawn* Pawn = GetWorld()->SpawnActor<APawn>(Class, Where, FRotator(0, 90, 0), P);
	if (AHunterCharacter* Hunter = Cast<AHunterCharacter>(Pawn)) if (AWildWorld::Kind == EWild::Burrow) Hunter->Sticks = 1;   // the first stick is free
	if (AAnimalCharacter* Deer = Cast<AAnimalCharacter>(Pawn)) if (Deer->Kind == EWild::Forest) {
		const AHuntPlayerState* P2 = C->GetPlayerState<AHuntPlayerState>();
		Deer->Trick = C->IsPlayerController() && P2 ? P2->DeerTrick : ETrick(FMath::RandRange(0, 1));
	}
	C->SetControlRotation(FRotator(-5, 90, 0));
	Dress(Cast<AHuntCharacter>(Pawn), C);
	C->Possess(Pawn);
	if (APlayerController* PC = Cast<APlayerController>(C)) PC->ClientSetRotation(FRotator(-5, 90, 0));
}

void AHuntGameMode::CountAnimals()
{
	int32 Free = 0;
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) if (!It->IsHeld() && It->GetController()) ++Free;
	State()->AnimalsFree = Free;
}

/** Fourteen pieces on the map: four near the camp, where the coins are good and so are the hunters. */
void AHuntGameMode::GrowFood(bool bAll)
{
	int32 Near = 0, Far = 0;
	for (TActorIterator<AFood> It(GetWorld()); It; ++It) if (!It->IsActorBeingDestroyed()) ++(It->bBest ? Near : Far);
	for (; Near < 4; ++Near) { AFood::Grow(GetWorld(), true); if (!bAll) return; }
	for (; Far < 10; ++Far) { AFood::Grow(GetWorld(), false); if (!bAll) return; }
}

void AHuntGameMode::Eat(AAnimalCharacter* Animal, int32 Worth, bool bRisky)
{
	if (bRisky) FillBeast(Animal, .05f);
	if (AHuntPlayerState* P = Animal->GetPlayerState<AHuntPlayerState>()) { P->AddCoins(Worth); P->AddPoints(1); ++P->Tally.Food; }
	NextFood = FMath::Max(NextFood, float(State()->GetServerWorldTimeSeconds()) + 6.f);
}

bool AHuntGameMode::Buy(AHuntCharacter* Who, int32 Index)
{
	AHuntPlayerState* P = Who ? Who->GetPlayerState<AHuntPlayerState>() : nullptr;
	AHunterCharacter* Hunter = Cast<AHunterCharacter>(Who);
	AAnimalCharacter* Animal = Cast<AAnimalCharacter>(Who);
	const float Now = State()->GetServerWorldTimeSeconds();
	if (!P || Index < 0 || Index >= WareCount(Hunter != nullptr) || !State()->IsRoundRunning() || Now < P->NextBuy) return false;
	const int32 Price = State()->Price(Hunter != nullptr, Index);
	if (P->Team == EHuntTeam::None) return false;
	int32& Purse = State()->PurseOf(P);
	if (Purse < Price || (Hunter ? Hunter->IsFrozen() : !Animal->CanAct() || Animal->IsBeast())) return false;
	const int32 Free = P->FreeSlot();
	if (Free < 0) { AHuntPlayerController::Tell(Who, FString::Printf(TEXT("Your %d slots are full. Use something first"), AHuntPlayerState::BagSlots)); return false; }
	Purse -= Price;
	P->Tally.Spent += Price;
	State()->ForceNetUpdate();
	P->NextBuy = Now + .3f;
	P->PutInBag(Free, Index);
	UE_LOG(LogHunt, Log, TEXT("%s bought %s, %d coins left"), *Who->PlayerLabel(), Ware(Hunter != nullptr, Index).Name, Purse);
	return true;
}

bool AHuntGameMode::UseBag(AHuntCharacter* Who, int32 Slot)
{
	AHuntPlayerState* P = Who ? Who->GetPlayerState<AHuntPlayerState>() : nullptr;
	const int32 Index = P ? P->InBag(Slot) : -1;
	if (Index < 0 || !State()->IsRoundRunning()) return false;
	const bool bHunter = Cast<AHunterCharacter>(Who) != nullptr;
	if (!UseWare(Who, Index)) { AHuntPlayerController::Tell(Who, FString(Ware(bHunter, Index).Name) + TEXT(": not possible right now")); return false; }
	P->PutInBag(Slot, -1);
	Who->ForceNetUpdate();
	UE_LOG(LogHunt, Log, TEXT("%s used %s from slot %d"), *Who->PlayerLabel(), Ware(bHunter, Index).Name, Slot + 1);
	return true;
}

bool AHuntGameMode::UseWare(AHuntCharacter* Who, int32 Index)
{
	AHunterCharacter* Hunter = Cast<AHunterCharacter>(Who);
	AAnimalCharacter* Animal = Cast<AAnimalCharacter>(Who);
	const float Now = State()->GetServerWorldTimeSeconds();
	if (Hunter ? Hunter->IsFrozen() || Hunter->Carried : !Animal || !Animal->CanAct() || Animal->IsBeast()) return false;
	if (Hunter) switch (EHunterWare(Index))
	{
	case EHunterWare::Whistle:
	{
		State()->Announce(Who->PlayerLabel() + TEXT(" blew the whistle"), "S_Whistle");
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
			if (It->State == EAnimalState::Free && FVector::Dist2D(It->GetActorLocation(), Who->GetActorLocation()) < 4500.f) It->Yelp();
		break;
	}
	case EHunterWare::Trap:
		if (!Hunter->UseExtraTrap()) return false;
		break;
	case EHunterWare::Uav:
		if (Now < State()->UavUntil) return false;
		State()->UavUntil = Now + AHuntGameState::UavSeconds;
		State()->Announce(TEXT("A UAV is over the map! Hunters see every animal"), "S_Drone");
		break;
	case EHunterWare::Reload:
		if (Hunter->IsQuick()) return false;
		Hunter->QuickUntil = Now + AHunterCharacter::QuickSeconds;
		break;
	case EHunterWare::NetGun:
		if (Hunter->Nets > 0) return false;
		Hunter->Arm(EGun::Net, AHunterCharacter::NetShots);
		break;
	case EHunterWare::Rocket:
		if (Hunter->Rockets > 0) return false;
		Hunter->Arm(EGun::Rocket, 1);
		State()->Announce(Who->PlayerLabel() + TEXT(" bought an RPG. Run!"), "S_Horn");
		break;
	case EHunterWare::Dynamite:
		if (Hunter->Sticks >= AHunterCharacter::MostSticks) return false;
		Hunter->Arm(EGun::Dynamite, 1);
		break;
	}
	else switch (EAnimalWare(Index))
	{
	case EAnimalWare::Key:
		if (Animal->bMasterKey) return false;
		Animal->bMasterKey = true;
		break;
	case EAnimalWare::Decoy:
	{
		if (Animal->bInTree) return false;
		FActorSpawnParameters Q;
		Q.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		const FVector Side = Animal->GetActorForwardVector().RotateAngleAxis(FMath::RandBool() ? 60.f : -60.f, FVector::UpVector);
		AAnimalCharacter* D = GetWorld()->SpawnActor<AAnimalCharacter>(Animal->GetClass(), Animal->GetActorLocation() + Side * 130.f + FVector(0, 0, 15), Side.Rotation(), Q);
		if (!D) return false;
		D->bDecoy = true;
		D->SetLook(Animal->LookNow());
		D->DecoyYaw = Side.Rotation().Yaw;
		D->GetCharacterMovement()->bRunPhysicsWithNoController = true;
		D->SetLifeSpan(14.f);
		break;
	}
	case EAnimalWare::Boost:
		if (Animal->IsBoosted() || Animal->IsLimping()) return false;
		Animal->BoostUntil = Now + AAnimalCharacter::BoostSeconds;
		break;
	case EAnimalWare::Smoke:
	{
		const FVector At = Animal->GetActorLocation();
		GetWorld()->SpawnActor<ASmoke>(AWildWorld::Surface(At.X, At.Y), FRotator::ZeroRotator);
		break;
	}
	}
	State()->ForceNetUpdate();
	return true;
}

void AHuntGameMode::HurtBeast(AAnimalCharacter* Beast, int32 Much)
{
	const FString Name = FString(Beast->Species().Name).ToLower();
	Beast->DartsLeft = FMath::Max(0, Beast->DartsLeft - Much);
	if (Beast->Prey) Beast->Prey->Shake += .3f * Much;
	if (Beast->DartsLeft > 0) State()->Announce(FString::Printf(TEXT("The %s was hit! %d more %s"), *Name, Beast->DartsLeft, Beast->DartsLeft == 1 ? TEXT("dart") : TEXT("darts")), "S_Hit");
	else
	{
		Beast->DropPrey(FVector(0, 0, 200));
		Beast->State = EAnimalState::Asleep;
		Beast->ChargeUntil = 0.f;
		Beast->WakeAt = Beast->ServerNow() + 20.f;
		State()->Announce(FString::Printf(TEXT("The %s is asleep! Catch it before it wakes up"), *Name), "S_Horn");
	}
	Beast->ForceNetUpdate();
}

// ---- Nets, rockets and dynamite

void AHuntGameMode::NetHit(AHunterCharacter* Hunter, AAnimalCharacter* Animal)
{
	if (!Hunter || !State()->IsRoundRunning() || Animal->State != EAnimalState::Free || Animal->IsInHole()) return;
	const bool bWas = Animal->IsTangled();
	if (Animal->IsDigging()) Animal->PopUp();
	if (Animal->bInTree) Animal->LeaveTree(FVector(0, 0, 60));
	const bool bDecoy = Animal->bDecoy, bBeast = Animal->IsBeast();
	Tangle(Animal);
	Hunter->ClientHit(false);
	if (!bWas && !bDecoy && !bBeast && Animal->IsTangled()) if (AHuntPlayerState* P = Hunter->GetPlayerState<AHuntPlayerState>()) P->AddCoins(3);
}

void AHuntGameMode::Explode(AHunterCharacter* Hunter, const FVector& Where, bool bRocket)
{
	AHuntGameState* GS = State();
	GS->Boom(Where, bRocket ? 1.f : .8f);
	if (!GS->IsRoundRunning()) return;
	const float Now = GS->GetServerWorldTimeSeconds();
	// Walls of earth stop most of it.
	auto Far = [&](const AActor* A)
	{
		FCollisionQueryParams Q(NAME_None, false, A);
		const bool bBehind = GetWorld()->LineTraceTestByObjectType(Where + FVector(0, 0, 45), A->GetActorLocation() + FVector(0, 0, 25), FCollisionObjectQueryParams(ECC_WorldStatic), Q);
		return float(FVector::Dist(Where, A->GetActorLocation())) * (bBehind ? 1.7f : 1.f);
	};
	TArray<AAnimalCharacter*> Animals;   // some of them go away on the way through the list
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) if (It->State == EAnimalState::Free && !It->IsInHole()) Animals.Add(*It);
	int32 Down = 0;
	for (AAnimalCharacter* A : Animals)
	{
		const float D = Far(A);
		if (D > (bRocket ? 950.f : 700.f)) continue;
		if (A->bDecoy) { A->Destroy(); continue; }
		if (Now < A->SafeUntil) continue;
		if (A->IsDigging()) A->PopUp();
		A->bBush = false;
		if (A->bInTree) A->LeaveTree(FVector(0, 0, 80));
		const FVector Away = (A->GetActorLocation() - Where).GetSafeNormal2D();
		if (A->IsBeast())
		{
			if (bRocket) { HurtBeast(A, D < 560.f ? 4 : 2); A->LaunchCharacter(Away * 500.f + FVector(0, 0, 350), true, true); }
			else A->DizzyUntil = Now + 1.5f;
			continue;
		}
		A->LaunchCharacter(Away * 850.f + FVector(0, 0, 620), true, true);
		A->MulticastHit(EBlow::Heavy, A->GetActorLocation(), Away, Hunter);
		if (bRocket && D < 560.f)
		{
			A->State = EAnimalState::Asleep;
			A->WakeAt = Now + 20.f;
			A->SlowUntil = A->LimpUntil = 0.f;
			A->DropGun();
			++Down;
			if (AHuntPlayerState* P = Hunter ? Hunter->GetPlayerState<AHuntPlayerState>() : nullptr) P->AddPoints(10);
		}
		else if (bRocket) A->SlowUntil = Now + 5.f;
		else A->DizzyUntil = Now + 2.5f;
		A->ForceNetUpdate();
	}
	if (bRocket) GS->Announce(Down ? FString::Printf(TEXT("BOOM! The rocket put %d %s to sleep"), Down, Down == 1 ? TEXT("animal") : TEXT("animals")) : FString(TEXT("BOOM! The rocket hit nobody")), "S_Hit");
	// Hunters only fly. Standing right on top of it is not a good idea though.
	for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
	{
		const float D = Far(*It);
		if (D > (bRocket ? 620.f : 520.f) || It->HeldBy) continue;
		if (It->Carried && D < 350.f) LetGo(It->Carried, TEXT(" was blown off the shoulders of the hunter!"));
		It->LaunchCharacter((It->GetActorLocation() - Where).GetSafeNormal2D() * 900.f + FVector(0, 0, 640), true, true);
		It->MulticastShoved();
		It->MulticastHit(EBlow::Heavy, It->GetActorLocation(), (It->GetActorLocation() - Where).GetSafeNormal2D(), nullptr);
		if (D > 230.f || It->IsDazed() || GS->Phase == EHuntPhase::Hide) continue;
		It->DazedUntil = Now + 2.5f;
		It->ForceNetUpdate();
		GS->Announce(It->PlayerLabel() + (*It == Hunter ? TEXT(" blew themself up") : TEXT(" stood too close to the bang")), "S_Bonk");
	}
	if (AWildWorld::Kind == EWild::Burrow)
	{
		bool bOpened = false;
		for (int32 i = 0; i < Burrow::Walls && GS->WallsUntil.IsValidIndex(i); ++i)
			if (!GS->IsWallOpen(i, i < Burrow::DirtWalls ? 5.f : 0.f) && FVector2D::Distance(Burrow::Wall[i].At, FVector2D(Where)) < 650.f)
			{
				GS->WallsUntil[i] = i < Burrow::DirtWalls ? Now + 60.f : AHuntGameState::StaysOpen;
				bOpened = true;
			}
		if (bOpened) { GS->ForceNetUpdate(); if (Hunter) GS->Announce(Hunter->PlayerLabel() + TEXT(" blew a tunnel open!"), "S_Crumble"); }
	}
	if (const AWildWorld* W = AWildWorld::Get(this)) if (W->Herd)
	{
		TArray<int32> Hit;
		W->Herd->Around(Where, 480.f, Hit);
		for (const int32 i : Hit) ShotWild(Hunter, i);
	}
}

// ---- Wild animals

void AHuntGameMode::ShotWild(AHuntCharacter* Shooter, int32 Index)
{
	AHuntGameState* GS = State();
	const float Now = GS->GetServerWorldTimeSeconds();
	const AWildWorld* W = AWildWorld::Get(this);
	GS->WildDown(Index, Now + 18.f);
	const FString Name = FString(WildRig::Species(AWildWorld::Kind).Name).ToLower();
	if (Shooter) GS->Announce(Shooter->PlayerLabel() + TEXT(" shot a wild ") + Name + TEXT("!"), "S_Boing");
	AHunterCharacter* Hunter = Cast<AHunterCharacter>(Shooter);
	AHuntPlayerState* P = Hunter ? Hunter->GetPlayerState<AHuntPlayerState>() : nullptr;
	if (!P || !W || !W->Herd || !GS->IsRoundRunning() || W->Herd->IsCharging()) return;
	P->WildShots.RemoveAll([Now](float T) { return Now - T > WildSeconds; });
	P->WildShots.Add(Now);
	P->Anger = P->WildShots.Num();
	if (P->Anger >= WildLimit)
	{
		P->WildShots.Reset();
		P->Anger = 0;
		GS->Announce(FString::Printf(TEXT("The wild herd has had enough of %s. Here they come!"), *Hunter->PlayerLabel()), "S_Horn");
		GS->WildCharge(W->Herd->NearestHerd(Hunter->GetActorLocation()), Hunter, Now + 1.f);
	}
	P->ForceNetUpdate();
}

void AHuntGameMode::Trample(AHunterCharacter* Hunter)
{
	if (!State()->IsRoundRunning() || Hunter->IsDazed() || Hunter->HeldBy) return;
	Hunter->LaunchCharacter(FVector(0, 0, 720), true, true);
	KnockDown(nullptr, Hunter, TEXT(" was run over by the wild herd"));
}

void AHuntGameMode::FixPot(AHunterCharacter* Hunter)
{
	if (!State()->IsPotBroken()) return;
	State()->PotFixedAt = State()->GetServerWorldTimeSeconds();
	State()->ForceNetUpdate();
	if (AHuntPlayerState* P = Hunter->GetPlayerState<AHuntPlayerState>()) P->AddPoints(10);
	State()->Announce(Hunter->PlayerLabel() + TEXT(" fixed the cooking pot"), "S_Pot");
}

void AHuntGameMode::SetOwnCoins(bool bOwn)
{
	State()->bOwnCoinsNext = bOwn;
	State()->ForceNetUpdate();
	GConfig->SetBool(TEXT("HuntGame"), TEXT("OwnCoins"), bOwn, HuntPrefs::File());
	HuntPrefs::Save();
}

// ---- The Great Escape

void AHuntGameMode::TickEscape(float Now, float Dt)
{
	AHuntGameState* GS = State();
	if (GS->Phase == EHuntPhase::Hide) return;
	static const bool bSoon = FParse::Param(FCommandLine::Get(), TEXT("HuntEscape"));   // for tests: open as soon as the hunt begins
	if (GS->Escape == EEscape::Closed && (bSoon || Now >= GS->EscapeOpens))
	{
		const bool bHill = AWildWorld::Kind == EWild::Burrow;   // on the farm
		const FVector2D Low(-6800, bHill ? 6300 : 3400), High(6800, bHill ? 8100 : 7700);
		FVector Spot;
		if (!AEscapePart::FindRoom(GetWorld(), Low, High, 310.f, .95f, {}, 0.f, Spot) && !AEscapePart::FindRoom(GetWorld(), Low, High, 260.f, .86f, {}, 0.f, Spot) && !AEscapePart::FindRoom(GetWorld(), FVector2D(-7600, -3000), FVector2D(7600, 8000), 200.f, .8f, {}, 0.f, Spot)) { GS->EscapeOpens = Now + 5.f; return; }
		GS->ExitSpot = Spot;
		TArray<FVector> Used = {Spot};
		int32 Laid = 0;
		for (int32 i = 0; i < AHuntGameState::EscapeParts; ++i)
		{
			FVector P;
			bool bFound = false;
			for (const float Apart : {4200.f, 2800.f, 1300.f}) if (!bFound) bFound = AEscapePart::FindRoom(GetWorld(), FVector2D(-7600, -7600), FVector2D(7600, 7600), 90.f, .86f, Used, Apart, P);
			AEscapePart* Part = bFound ? GetWorld()->SpawnActor<AEscapePart>(P, FRotator::ZeroRotator) : nullptr;
			if (!Part) continue;
			Part->Sort = i;
			Part->Rest = P;
			Used.Add(P);
			++Laid;
		}
		if (Laid < AHuntGameState::EscapeParts) GS->PartsIn = AHuntGameState::EscapeParts - Laid;   // no room for one: it is in the truck already
		const FQuat Way = FQuat::FindBetweenNormals(FVector::UpVector, AWildWorld::GroundNormal(Spot.X, Spot.Y)) * FRotator(0, FMath::FRandRange(20.f, 160.f), 0).Quaternion();
		GetWorld()->SpawnActor<AGetaway>(Spot, Way.Rotator());
		GS->Escape = EEscape::Parts;
		GS->ForceNetUpdate();
		GS->Announce(TEXT("The Great Escape! The animals can fix the hunters' old truck and drive off"), "S_Horn");
		UE_LOG(LogHunt, Log, TEXT("Escape: open, truck at %s, %d parts"), *Spot.ToCompactString(), Laid);
	}
	else if (GS->Escape == EEscape::Parts)
	{
		for (TActorIterator<AEscapePart> It(GetWorld()); It; ++It)
		{
			AAnimalCharacter* Who = It->Carrier;
			if (!IsValid(Who) || Who->State != EAnimalState::Free || FVector::Dist2D(Who->GetActorLocation(), GS->ExitSpot) > AHuntGameState::EscapeReach) continue;
			++GS->PartsIn;
			Who->Loot = nullptr;
			if (AHuntPlayerState* P = Who->GetPlayerState<AHuntPlayerState>()) { P->AddPoints(20); P->AddCoins(6.f * GS->FoodRate); }
			FillBeast(Who, .1f);
			GS->Announce(FString::Printf(TEXT("%s put the %s in the truck: %d of %d"), *Who->PlayerLabel(), AEscapePart::Name(It->Sort), GS->PartsIn, AHuntGameState::EscapeParts), "S_Clang");
			It->Destroy();
		}
		if (GS->PartsIn >= AHuntGameState::EscapeParts)
		{
			GS->Escape = EEscape::Hold;
			GS->Announce(FString::Printf(TEXT("The truck is ready! Animals, hold it for %d seconds"), FMath::RoundToInt32(AHuntGameState::EscapeSeconds)), "S_Horn");
			GS->ForceNetUpdate();
		}
	}
	else if (GS->Escape == EEscape::Hold)
	{
		int32 Here = 0;
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
			Here += !It->bDecoy && It->GetController() && It->State == EAnimalState::Free && !It->IsTangled() && !It->IsInHole() && FVector::Dist2D(It->GetActorLocation(), GS->ExitSpot) < AHuntGameState::EscapeReach;
		if (Here && !GS->Holders && Now > NextAlarm) { NextAlarm = Now + 12.f; GS->Announce(TEXT("The truck's alarm is going off! Hunters, get them away from it"), "S_Whistle"); }
		GS->Holders = Here;
		if (Here) GS->EscapeHeld = FMath::Min(1.f, GS->EscapeHeld + Dt / AHuntGameState::EscapeSeconds * (1.f + .5f * (Here - 1)));
		if (GS->EscapeHeld >= 1.f)
		{
			GS->Escape = EEscape::Away;
			EndRound(EHuntTeam::Animals, TEXT("they drove off in the hunters' truck"));
		}
	}
}

/** Now and then a tunnel falls in. Every room can still be reached, and nobody is under it. */
void AHuntGameMode::TickCaves(float Now)
{
	AHuntGameState* GS = State();
	if (AWildWorld::Kind != EWild::Burrow || GS->Phase == EHuntPhase::Hide || Now < NextCave) return;
	static const bool bFast = FParse::Param(FCommandLine::Get(), TEXT("HuntCaves"));   // for tests
	TArray<int32> Can;
	for (int32 i = Burrow::DirtWalls; i < Burrow::Walls && GS->WallsUntil.IsValidIndex(i); ++i)
	{
		bool bFree = GS->WallsUntil[i] > AHuntGameState::StaysOpen * .5f;
		for (TActorIterator<AHuntCharacter> It(GetWorld()); It && bFree; ++It) bFree = FVector2D::Distance(FVector2D(It->GetActorLocation()), Burrow::Wall[i].At) > 480.f;
		if (bFree) Can.Add(i);
	}
	NextCave = Now + (bFast ? 6.f : Can.Num() ? FMath::Clamp((GS->TimeOf(ETimes::Round) - GS->TimeOf(ETimes::Hide)) / 9.f, 20.f, 60.f) : 4.f);
	if (!Can.Num()) return;
	GS->WallsUntil[Can[FMath::RandRange(0, Can.Num() - 1)]] = 0.f;
	GS->ForceNetUpdate();
	GS->Announce(TEXT("Rumble! A small tunnel caved in. Groundhogs can dig through"), "S_Crumble");
}

void AHuntGameMode::DartHit(AHuntCharacter* Hunter, AAnimalCharacter* Deer, EZone Zone)
{
	if (!Hunter || !State()->IsRoundRunning() || Deer->State != EAnimalState::Free || Deer->ServerNow() < Deer->SafeUntil) return;
	if (Deer->IsDigging()) { Deer->PopUp(); return; }   // the dirt takes the dart, and the groundhog jumps out
	if (AHuntPlayerState* P = Hunter->GetPlayerState<AHuntPlayerState>()) ++(Deer->bDecoy ? P->Tally.Fooled : P->Tally.Hits);
	if (Deer->bDecoy)
	{
		State()->Announce(Hunter->PlayerLabel() + TEXT(" shot a decoy"), "S_Poof");
		Deer->Destroy();
		return;
	}
	if (Cast<AAnimalCharacter>(Hunter)) State()->Announce(Hunter == Deer ? Deer->PlayerLabel() + TEXT(" shot itself!") : Hunter->PlayerLabel() + TEXT(" shot its own friend!"), NAME_None);
	const float Now = Deer->ServerNow();
	UE_LOG(LogHunt, Log, TEXT("Dart in the %s%s"), Zone == EZone::Head ? TEXT("head") : Zone == EZone::Foot ? TEXT("foot") : TEXT("body"), Deer->IsDiving() ? TEXT(", under water") : TEXT(""));
	if (Deer->IsBeast())
	{
		const int32 Much = Zone == EZone::Head ? 2 : 1;
		if (Cast<AHunterCharacter>(Hunter)) if (AHuntPlayerState* P = Hunter->GetPlayerState<AHuntPlayerState>()) P->AddCoins(Zone == EZone::Head ? 10 : 5);
		HurtBeast(Deer, Much);
		return;
	}
	Deer->bBush = false;
	if (Deer->bInTree) Deer->LeaveTree(FVector(0, 0, 80));
	if (Cast<AHunterCharacter>(Hunter)) if (AHuntPlayerState* P = Hunter->GetPlayerState<AHuntPlayerState>())
	{
		P->AddCoins(Zone == EZone::Head ? 15 : Zone == EZone::Body ? 5 : 3);
		if (Zone == EZone::Head) P->AddPoints(10);
	}
	if (Zone == EZone::Foot)
	{
		Deer->LimpUntil = Now + AAnimalCharacter::LimpSeconds;
		Deer->BoostUntil = 0.f;
		State()->Announce(Deer->PlayerLabel() + TEXT(" was hit in the foot and is limping"), "S_Hit");
	}
	else if (Zone == EZone::Head || Now < Deer->SecondDartUntil)
	{
		Deer->State = EAnimalState::Asleep;
		Deer->WakeAt = Now + 20.f * State()->DartHold;
		Deer->SlowUntil = Deer->LimpUntil = 0.f;
		Deer->DropGun();
		Deer->GetCharacterMovement()->Velocity *= FVector(.3, .3, 1);   // out of the sky, not on across the valley
		State()->Announce((Zone == EZone::Head ? TEXT("Headshot! ") : TEXT("")) + Deer->PlayerLabel() + TEXT(" is asleep. Get there before it wakes up!"), "S_Hit");
	}
	else
	{
		Deer->SecondDartUntil = Now + 15.f * State()->DartHold;
		Deer->SlowUntil = Now + 5.f * State()->DartHold;
		State()->Announce(Deer->PlayerLabel() + TEXT(" was hit by a dart"), "S_Hit");
	}
}

void AHuntGameMode::Catch(AHunterCharacter* Hunter, AAnimalCharacter* Deer)
{
	if (!Deer || (Deer->State != EAnimalState::Asleep && !Deer->IsTangled())) return;
	const bool bBeast = Deer->IsBeast();
	if (bBeast)
	{
		State()->Announce(Hunter->PlayerLabel() + TEXT(" caught the ") + FString(Deer->Species().Name).ToLower() + TEXT("!"), "S_Horn");
		Deer = ChangeBody(Deer, AWildWorld::Kind);
		if (!Deer) return;
		Deer->State = EAnimalState::Asleep;
		State()->BeastGone();
	}
	else if (State()->BeastStage == EBeast::Filling) State()->BeastMeter = FMath::Max(0.f, State()->BeastMeter - .1f);
	Deer->TangledUntil = Deer->SlowUntil = Deer->LimpUntil = Deer->HotUntil = Deer->Heat = Deer->Cough = Deer->DizzyUntil = 0.f;
	Deer->SetStone(false);
	Deer->bBush = false;
	Deer->DropGun();
	AHuntPlayerState* H = Hunter->GetPlayerState<AHuntPlayerState>();
	AHuntPlayerState* D = Deer->GetPlayerState<AHuntPlayerState>();
	if (H) { ++H->Catches; H->AddPoints(bBeast ? 120 : 50); H->AddCoins(bBeast ? 50 : 10); }
	if (D) ++D->Tally.Caught;
	if (D && ++D->TimesCaught >= 2)
	{
		Remove(Deer, TEXT(" was caught again and is out this round"), "S_Cage");
	}
	else
	{
		TSet<int32> Used;
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) if (It->State == EAnimalState::Caged) Used.Add(It->CageIndex);
		Deer->CageIndex = 0;
		for (int32 i : {3, 2, 4, 1, 5, 0, 6, 7, 8, 9, 10}) if (!Used.Contains(i)) { Deer->CageIndex = i; break; }
		Deer->State = EAnimalState::Caged;
		Deer->Bolts = 0;
		Deer->ChanceEnds = 0.f;
		if (AWildWorld* F = AWildWorld::Get(this)) Deer->TeleportTo(F->CageSpot(Deer->CageIndex) + FVector(0, 0, 80), FRotator(0, 90, 0), false, true);
		// Alone against the hunters, one catch would end the round. So a lone animal can try to get out by itself, once.
		if (State()->AnimalsAtStart == 1 && State()->Phase == EHuntPhase::Hunt)
		{
			Deer->ChanceEnds = State()->GetServerWorldTimeSeconds() + AAnimalCharacter::ChanceSeconds;
			State()->Announce(FString::Printf(TEXT("%s is caged, but works on the bolts! Guard the cage for %d seconds"), *Deer->PlayerLabel(), FMath::RoundToInt32(AAnimalCharacter::ChanceSeconds)), "S_Cage");
		}
		else State()->Announce(Deer->PlayerLabel() + TEXT(" was caught and caged"), "S_Cage");
	}
	CountAnimals();
}

void AHuntGameMode::Remove(AAnimalCharacter* Animal, const FString& News, FName Sound)
{
	State()->Announce(Animal->PlayerLabel() + News, Sound);
	if (AHuntPlayerState* P = Animal->GetPlayerState<AHuntPlayerState>()) P->bOut = true;
	if (AController* C = Animal->GetController()) C->UnPossess();
	Animal->Destroy();
}

void AHuntGameMode::Lift(AHunterCharacter* Hunter, AAnimalCharacter* Animal)
{
	if (Hunter->Carried || Animal->State != EAnimalState::Caged || Animal->HasChance()) return;
	Hunter->Carried = Animal;
	Animal->Carrier = Hunter;
	Animal->State = EAnimalState::Carried;
	Animal->ForceNetUpdate();
	State()->Announce(Hunter->PlayerLabel() + TEXT(" is carrying ") + Animal->PlayerLabel() + TEXT(" to the cooking pot!"), "S_Horn");
}

void AHuntGameMode::Cook(AHunterCharacter* Hunter, AAnimalCharacter* Animal)
{
	if (Hunter->Carried != Animal || Animal->State != EAnimalState::Carried || State()->IsPotBroken()) return;
	Hunter->Carried = nullptr;
	Animal->Carrier = nullptr;
	Animal->State = EAnimalState::Cooking;
	Animal->CookedAt = State()->GetServerWorldTimeSeconds() + State()->TimeOf(ETimes::Cook);
	Animal->ForceNetUpdate();
	if (AHuntPlayerState* P = Hunter->GetPlayerState<AHuntPlayerState>()) { P->AddCoins(10); P->AddPoints(20); }
	State()->Announce(FString::Printf(TEXT("%s is in the pot! Soup in %d seconds"), *Animal->PlayerLabel(), State()->TimeOf(ETimes::Cook)), "S_Pot");
}

void AHuntGameMode::LetGo(AAnimalCharacter* Animal, const TCHAR* News)
{
	if (Animal->State != EAnimalState::Carried) return;
	AHunterCharacter* Hunter = Animal->Carrier;
	const FVector From = IsValid(Hunter) ? Hunter->GetActorLocation() : Animal->GetActorLocation();
	if (IsValid(Hunter)) Hunter->Carried = nullptr;
	Animal->Carrier = nullptr;
	Animal->State = EAnimalState::Free;
	Animal->SecondDartUntil = 0.f;
	Animal->BoostUntil = State()->GetServerWorldTimeSeconds() + 3.f;   // a head start
	Animal->SetActorEnableCollision(true);
	for (int32 i = 0; i < 12; ++i)
	{
		const FVector P = From + FRotator(0, i * 30.f, 0).Vector() * 170.f;
		if (AWildWorld::Kind == EWild::Burrow && !Burrow::IsOpen(P.X, P.Y, false)) continue;
		if (Animal->TeleportTo(AWildWorld::Surface(P.X, P.Y, Animal->Species().Half + 15.f), FRotator(0, i * 30.f, 0))) break;
	}
	Animal->ForceNetUpdate();
	State()->Announce(Animal->PlayerLabel() + News, "S_Free");
	CountAnimals();
}

bool AHuntGameMode::Bruise(AHunterCharacter* Hunter, float Hard)
{
	const float Now = Hunter->ServerNow();
	Hunter->Bruises.RemoveAll([Now](const FVector2D& B) { return Now - B.X > BruiseSeconds; });
	Hunter->Bruises.Add(FVector2D(Now, Hard));
	float Sum = 0.f;
	for (const FVector2D& B : Hunter->Bruises) Sum += B.Y;
	return Sum >= BruisesDown;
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
	if (State()->Phase == EHuntPhase::Hide || Now < Hunter->SafeUntil || Hunter->IsDazed()) return;   // no hitting people who cannot see
	// One animal cannot keep a hunter busy with shoves: it has to wait a little, or bring a friend.
	const float* Last = Hunter->RecentHits.Find(Animal);
	if (Last && Now - *Last < 2.4f && Hit == EHit::Shove) return;
	struct FBlow { float Out, Up; bool bHeavy; const TCHAR* News; const TCHAR* Flat; };
	static const FBlow Blows[] = {
		{650, 260, false, TEXT(" headbutted "), TEXT(" was headbutted flat by ")},
		{650, 260, true, TEXT(" landed on "), TEXT(" was flattened from above by ")},
		{1250, 470, true, TEXT(" drop kicked "), TEXT(" was drop kicked flat by ")},
		{1650, 420, true, TEXT(" rammed "), TEXT(" was rammed flat by ")},
		{620, 330, true, TEXT(" slapped a fish in the face of "), TEXT(" was slapped silly with a fish by ")},
		{380, 780, true, TEXT(" popped up right under "), TEXT(" was launched into the ceiling by ")},
		{1000, 430, true, TEXT(" flattened "), TEXT(" was flattened by ")}};
	const FBlow& B = Blows[int32(Hit)];
	if (AHuntPlayerState* P = Animal->GetPlayerState<AHuntPlayerState>()) ++P->Tally.Shoves;
	if (Hunter->Carried) LetGo(Hunter->Carried, TEXT(" was knocked off the shoulders of the hunter!"));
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
	// Three light hits, or a hard and a light one, put a hunter on the ground anywhere outside the camp. Far from friends one hard hit is enough,
	// but not in the groundhogs' hill: there nobody goes down from a single hit, not even from the beast.
	const bool bHill = AWildWorld::Kind == EWild::Burrow, bCamp = FVector2D::Distance(FVector2D(Hunter->GetActorLocation()), AWildWorld::Camp) < 1400.f;
	bool bDown = Bruise(Hunter, B.bHeavy ? 2.f : 1.f) && !bCamp;
	bDown |= IsAlone(Hunter) && (Pack >= 2 || (B.bHeavy && !bHill));
	bDown |= Hit == EHit::Beast && !bHill;
	if (!bDown)
	{
		Hunter->MulticastHit(B.bHeavy ? EBlow::Heavy : EBlow::Knock, Hunter->GetActorLocation() - Away * 25.f + FVector(0, 0, 30), Away, Animal);
		const FString Verb = Hit == EHit::Shove ? FString::Printf(TEXT(" %s "), Animal->Species().Shoved) : FString(B.News);
		State()->Announce(Animal->PlayerLabel() + Verb + Hunter->PlayerLabel(), NAME_None);
		return;
	}
	KnockDown(Animal, Hunter, Pack >= 2 ? FString(TEXT(" was knocked down by the pack")) : B.Flat + Animal->PlayerLabel());
}

void AHuntGameMode::Fell(AHunterCharacter* Hunter)
{
	AAnimalCharacter* Animal = Hunter->ShovedBy.Get();
	const float Now = Hunter->ServerNow();
	if (!Animal || Now - Hunter->ShovedAt > 5.f || Now < Hunter->SafeUntil || Hunter->IsDazed()) return;
	KnockDown(Animal, Hunter, TEXT(" was sent flying off a ledge by ") + Animal->PlayerLabel());
}

static FVector ToBank(const FVector& P, float Speed)
{
	const float Side = P.Y < AWildWorld::LavaMiddle(P.X) ? -1.f : 1.f;
	return FVector(FMath::FRandRange(-.35f, .35f), Side, 0).GetSafeNormal() * Speed;
}

void AHuntGameMode::Burn(AHunterCharacter* Hunter)
{
	if (!State()->IsRoundRunning()) return;
	const float Now = Hunter->ServerNow();
	const bool bAgain = Hunter->IsBurning();
	Hunter->LavaAgainAt = GetWorld()->GetTimeSeconds() + .8f;
	Hunter->BurnUntil = Now + AHunterCharacter::BurnSeconds;
	if (Hunter->Carried) LetGo(Hunter->Carried, TEXT(" got away!"));
	Hunter->LaunchCharacter(ToBank(Hunter->GetActorLocation(), 430.f) + FVector(0, 0, 1450), true, true);
	if (Hunter->bArmed)
	{
		ADroppedItem::Drop(GetWorld(), AWildWorld::OffLava(Hunter->GetActorLocation(), 700.f) + FVector(FMath::FRandRange(-250.f, 250.f), 0, 0), EHuntItem::Rifle, true);
		Hunter->bArmed = false;
	}
	AAnimalCharacter* Pusher = Now - Hunter->ShovedAt < 5.f ? Hunter->ShovedBy.Get() : nullptr;
	Hunter->ShovedBy = nullptr;
	Hunter->ForceNetUpdate();
	if (Pusher) if (AHuntPlayerState* P = Pusher->GetPlayerState<AHuntPlayerState>()) P->AddPoints(20);
	if (!bAgain) State()->Announce(Pusher ? Pusher->PlayerLabel() + TEXT(" knocked ") + Hunter->PlayerLabel() + TEXT(" into the lava!") : Hunter->PlayerLabel() + TEXT(" stepped in the lava. The robes are on fire!"), "S_Lava");
}

void AHuntGameMode::Overheat(AAnimalCharacter* Dragon)
{
	Dragon->Heat = .35f;
	Dragon->HotUntil = Dragon->ServerNow() + AAnimalCharacter::HotSeconds;
	if (Dragon->bIsCrouched) Dragon->UnCrouch();
	Dragon->LaunchCharacter(ToBank(Dragon->GetActorLocation(), 560.f) + FVector(0, 0, 1550), true, true);
	Dragon->ForceNetUpdate();
	State()->Announce(Dragon->PlayerLabel() + TEXT(" got too hot and shot out of the lava!"), "S_Lava");
}

void AHuntGameMode::Freeze(AHunterCharacter* Hunter, const FVector& Where)
{
	const float Now = Hunter->ServerNow();
	int32 Stuck = 0;
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
	{
		if (It->Kind != EWild::Phoenix || FVector::Dist(It->GetActorLocation(), Where) > 450.f) continue;
		It->DropPrey(FVector::ZeroVector);
		It->DizzyUntil = Now + 4.f;
		It->LaunchCharacter(FVector(0, 0, -500), true, true);
		It->MulticastSound("S_Freeze", 6000.f);
		State()->Announce(TEXT("The phoenix froze and fell out of the sky!"), "S_Hit");
		return;
	}
	FActorSpawnParameters Q;
	Q.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (!GetWorld()->SpawnActor<AFrostRock>(FVector(Where.X, Where.Y, AWildWorld::WaterZ()), FRotator(0, FMath::FRandRange(0.f, 360.f), 0), Q)) return;
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
	{
		if (It->IsHeld() || !It->IsInLava() || FVector::Dist2D(It->GetActorLocation(), Where) > AFrostRock::Radius) continue;
		if (It->bDecoy) { It->Destroy(); continue; }
		It->SetStone(true);
		It->TangledUntil = Now + AFrostRock::Seconds;
		++Stuck;
		State()->Announce(It->PlayerLabel() + TEXT(" is frozen in a block of ice! Get there before it breaks out"), "S_Hit");
	}
	if (AHuntPlayerState* P = Hunter->GetPlayerState<AHuntPlayerState>()) P->AddPoints(10 * Stuck);
	UE_LOG(LogHunt, Log, TEXT("%s froze the lava, %d stuck"), *Hunter->PlayerLabel(), Stuck);
}

void AHuntGameMode::Splat(AAnimalCharacter* Animal, AHunterCharacter* Hunter)
{
	if (State()->Phase == EHuntPhase::Hide || Hunter->ServerNow() < Hunter->SplatUntil - 2.f) return;
	Hunter->SplatUntil = Hunter->ServerNow() + AHunterCharacter::SplatSeconds;
	if (AHuntPlayerState* P = Animal->GetPlayerState<AHuntPlayerState>()) P->AddPoints(5);
	State()->Announce(Animal->PlayerLabel() + (AWildWorld::Kind == EWild::Ruins ? TEXT(" breathed smoke all over ") + Hunter->PlayerLabel() : TEXT(" got ") + Hunter->PlayerLabel() + TEXT(" right in the face")), AWildWorld::Kind == EWild::Ruins ? "S_Poof" : "S_Splat");
}

void AHuntGameMode::Drug(AHuntCharacter* Shooter, AHunterCharacter* Hunter)
{
	if (!State()->IsRoundRunning() || State()->Phase == EHuntPhase::Hide || Hunter->IsDazed()) return;
	Hunter->WoozyUntil = Hunter->ServerNow() + AHunterCharacter::WoozySeconds;
	if (AHuntPlayerState* P = Shooter->GetPlayerState<AHuntPlayerState>()) P->AddPoints(10);
	State()->Announce(Shooter->PlayerLabel() + TEXT(" shot ") + Hunter->PlayerLabel() + TEXT(" with their own dart gun!"), "S_Hit");
}

void AHuntGameMode::Clonk(AAnimalCharacter* Animal, AHunterCharacter* Hunter)
{
	if (!State()->IsRoundRunning() || State()->Phase == EHuntPhase::Hide || Hunter->IsDazed()) return;
	if (AWildWorld::Kind == EWild::Burrow && !Bruise(Hunter, 2.f))
	{
		Hunter->MulticastShoved();
		Hunter->MulticastHit(EBlow::Heavy, Hunter->GetActorLocation() + FVector(0, 0, 60), (Hunter->GetActorLocation() - Animal->GetActorLocation()).GetSafeNormal2D(), Animal);
		State()->Announce(Animal->PlayerLabel() + TEXT(" threw a dart gun at ") + Hunter->PlayerLabel(), "S_Bonk");
		return;
	}
	KnockDown(Animal, Hunter, TEXT(" was hit on the head with a dart gun by ") + Animal->PlayerLabel());
	Hunter->DazedUntil = Hunter->ServerNow() + 3.f;
}

void AHuntGameMode::KnockDown(AAnimalCharacter* Animal, AHunterCharacter* Hunter, const FString& News)
{
	const float Now = Hunter->ServerNow();
	{
		const FVector From = Animal ? (Hunter->GetActorLocation() - Animal->GetActorLocation()).GetSafeNormal2D() : FVector::UpVector;
		Hunter->MulticastHit(EBlow::Flat, Hunter->GetActorLocation() + FVector(0, 0, 45), From, Animal);
	}
	Hunter->RecentHits.Empty();
	Hunter->Bruises.Empty();
	if (AHuntPlayerState* P = Hunter->GetPlayerState<AHuntPlayerState>()) if (++P->Tally.Downs == 1 && Animal) FillBeast(Animal, .05f);   // only the first of each hunter counts
	Hunter->DazedUntil = Now + 5.f;
	Hunter->SafeUntil = Now + 15.f;
	if (Hunter->Carried) LetGo(Hunter->Carried, TEXT(" got away!"));
	auto Drop = [&](EHuntItem Item)
	{
		const FVector P = Hunter->GetActorLocation() + FRotator(0, FMath::FRandRange(0.f, 360.f), 0).Vector() * FMath::FRandRange(350.f, 600.f);
		ADroppedItem::Drop(GetWorld(), P, Item, true);
	};
	if (Hunter->bArmed) Drop(EHuntItem::Rifle);
	if (AWildWorld::Kind != EWild::Ruins) for (int32 i = 0; i < Hunter->Traps; ++i) Drop(EHuntItem::Trap);
	Hunter->bArmed = false;
	Hunter->Traps = 0;
	if (AHuntPlayerState* P = !Animal ? nullptr : Animal->GetPlayerState<AHuntPlayerState>()) P->AddPoints(20);
	State()->Announce(Hunter->PlayerLabel() + News + TEXT("!"), NAME_None);
}

void AHuntGameMode::NextMap()
{
	if (State()->Phase != EHuntPhase::Lobby && State()->Phase != EHuntPhase::Results) return;
	if (State()->Phase == EHuntPhase::Lobby && MapList.Num()) return;   // the list decides
	GoToMap(EWild((int32(AWildWorld::Kind) + 1) % WildCount));
}

void AHuntGameMode::GoToMap(EWild Kind)
{
	bListOn = false;   // the host chose something else. The list goes on from here with Enter
	Travel(Kind);
}

void AHuntGameMode::Travel(EWild Kind)
{
	if (!GetWorld()->NextURL.IsEmpty()) return;   // already on the way
	Keep();
	ListPeople = People();
	const FString Next = WildRig::Species(Kind).Map;
	GetWorld()->ServerTravel(TEXT("/Game/Maps/") + Next + (GetNetMode() == NM_ListenServer ? TEXT("?listen") : TEXT("")) + (UGameplayStatics::HasOption(OptionsString, TEXT("bIsLanMatch")) ? TEXT("?bIsLanMatch=1") : TEXT("")), true);
}

void AHuntGameMode::Tangle(AAnimalCharacter* Deer)
{
	if (Deer->bDecoy) { State()->Announce(TEXT("A net caught a decoy"), "S_Poof"); Deer->Destroy(); return; }
	if (Deer->ServerNow() < Deer->SafeUntil) return;
	if (Deer->IsBeast()) { State()->Announce(FString::Printf(TEXT("The %s ripped a net to pieces"), *FString(Deer->Species().Name).ToLower()), "S_Bonk"); return; }
	Deer->TangledUntil = Deer->ServerNow() + 8.f;
	Deer->bBush = false;
	State()->Announce(Deer->PlayerLabel() + TEXT(" is tangled in a net!"), "S_Hit");
}

void AHuntGameMode::Rescue(AAnimalCharacter* Rescuer, AAnimalCharacter* Deer)
{
	if (!Deer || (Deer->State != EAnimalState::Caged && Deer->State != EAnimalState::Cooking)) return;
	const bool bSoup = Deer->State == EAnimalState::Cooking;
	FillBeast(Rescuer, bSoup ? .35f : .25f);
	Deer->State = EAnimalState::Free;
	Deer->SetActorEnableCollision(true);
	Deer->SecondDartUntil = 0.f;
	const FVector Out = Deer->GetActorLocation() + FVector(0, 260, 20);
	Deer->TeleportTo(bSoup ? AWildWorld::Surface(Out.X, Out.Y, Deer->Species().Half + 15.f) : Out, FRotator(0, 90, 0), false, true);
	if (AHuntPlayerState* P = Rescuer->GetPlayerState<AHuntPlayerState>()) { ++P->Rescues; P->AddPoints(30); }
	State()->Announce(Rescuer->PlayerLabel() + (bSoup ? TEXT(" pulled ") : TEXT(" freed ")) + Deer->PlayerLabel() + (bSoup ? TEXT(" out of the soup!") : TEXT("")), "S_Free");
	CountAnimals();
}

void AHuntGameMode::BreakOut(AAnimalCharacter* Animal)
{
	const float Now = State()->GetServerWorldTimeSeconds();
	Animal->State = EAnimalState::Free;
	Animal->ChanceEnds = Animal->SecondDartUntil = 0.f;
	Animal->SafeUntil = Now + 4.f;
	Animal->BoostUntil = Now + 6.f;   // a head start
	Animal->TeleportTo(Animal->GetActorLocation() + FVector(0, 260, 20), FRotator(0, 90, 0), false, true);
	Animal->ForceNetUpdate();
	if (AHuntPlayerState* P = Animal->GetPlayerState<AHuntPlayerState>()) { ++P->Tally.Breakouts; P->AddPoints(30); }
	State()->Announce(Animal->PlayerLabel() + TEXT(" broke out of the cage! There is no second time"), "S_Free");
	CountAnimals();
}

void AHuntGameMode::EatLunch(AAnimalCharacter* Thief)
{
	FillBeast(Thief, .2f);
	if (AHuntPlayerState* P = Thief->GetPlayerState<AHuntPlayerState>()) { P->AddCoins(AHuntGameState::LunchPays * State()->FoodRate); P->AddPoints(10); ++P->Tally.Lunches; }
	State()->Announce(Thief->PlayerLabel() + TEXT(" got away and ate the hunters' lunch!"), "S_Coin");
}

void AHuntGameMode::BreakPot(AAnimalCharacter* Animal)
{
	if (!Animal->CanSabotage()) return;
	State()->PotFixedAt = State()->GetServerWorldTimeSeconds() + AHuntGameState::PotBreak;
	State()->ForceNetUpdate();
	if (AHuntPlayerState* P = Animal->GetPlayerState<AHuntPlayerState>()) { P->AddCoins(AHuntGameState::PotPays * State()->FoodRate); P->AddPoints(10); ++P->Tally.Pots; }
	State()->Announce(FString::Printf(TEXT("%s knocked over the cooking pot! No soup for %d seconds"), *Animal->PlayerLabel(), FMath::RoundToInt32(AHuntGameState::PotBreak)), "S_Pot");
}

void AHuntGameMode::EndRound(EHuntTeam Winner, const FString& Why)
{
	State()->Winner = Winner;
	UE_LOG(LogHunt, Log, TEXT("Coins at the end: hunters earned %d of %d and have %d, animals earned %d of %d and have %d, %d s left"), State()->HunterEarned, State()->HunterMost, State()->HunterCoins, State()->AnimalEarned, State()->AnimalMost, State()->AnimalCoins, FMath::RoundToInt32(State()->RoundEnds - State()->GetServerWorldTimeSeconds()));
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		if (!It->IsHeld()) if (AHuntPlayerState* P = It->GetPlayerState<AHuntPlayerState>()) P->AddPoints(40);
	if (!Lesson)
	{
		HuntRecord::FRound R;
		static const TCHAR* Maps[WildCount] = {TEXT("Forest"), TEXT("Savanna"), TEXT("Mountain"), TEXT("Swamp"), TEXT("Jungle"), TEXT("Ruins"), TEXT("Burrow")};
		R.Map = Maps[int32(AWildWorld::Kind)];
		R.Winner = Winner == EHuntTeam::Hunters ? TEXT("Hunters") : TEXT("Animals");
		R.Why = Why;
		for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It) if (It->GetController()) { ++R.Hunters; R.Bots += !It->IsPlayerControlled(); }
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) if (It->GetController()) { ++R.Animals; R.Bots += !It->IsPlayerControlled(); R.Free += !It->IsHeld(); }
		R.HunterCoins = State()->HunterEarned; R.AnimalCoins = State()->AnimalEarned;
		R.Limit = FMath::RoundToInt32(RoundSeconds);
		R.Lasted = FMath::RoundToInt32(RoundSeconds - FMath::Max(0.f, State()->RoundEnds - State()->GetServerWorldTimeSeconds()));
		HuntRecord::Write(R);
	}
	State()->GiveAwards();
	SetPhase(EHuntPhase::Results, State()->Podium.Num() ? 9.f + APodium::Seconds : 15.f);
	State()->Announce(FString(Winner == EHuntTeam::Hunters ? TEXT("Hunters win: ") : TEXT("Animals win: ")) + Why, "S_Horn");
}

void AHuntGameMode::Tick(float Dt)
{
	Super::Tick(Dt);
	static const bool bSteamTest = FParse::Param(FCommandLine::Get(), TEXT("HuntSteamTest"));
	if (bSteamTest) HuntSteam::TestServer();
	AHuntGameState* GS = State();
	if (!GS) return;
	if (Lesson) { Lesson->Step(this, Dt); return; }
	const float Now = GS->GetServerWorldTimeSeconds();
	const bool bDone = Now >= GS->PhaseEnds;
	static const bool bHop = FParse::Param(FCommandLine::Get(), TEXT("HuntHop"));   // tests changing the map after every round
	static const bool bAngry = FParse::Param(FCommandLine::Get(), TEXT("HuntAngry"));   // tests the wild herd: somebody shoots five of them every 25 seconds
	if (bAngry && GS->Phase == EHuntPhase::Hunt && FMath::Fmod(Now, 25.f) < Dt)
		for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
			if (!It->IsDazed()) { for (int32 i = 0; i < WildLimit; ++i) ShotWild(*It, i); break; }
	static const bool bThrow = FParse::Param(FCommandLine::Get(), TEXT("HuntThrow"));   // measures thrown guns: every animal jumps high and throws one, at every slope in turn
	if (bThrow && GS->Phase == EHuntPhase::Hunt)
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		{
			const float Beat = FMath::Fmod(Now, 4.f);
			if (Beat < Dt) It->LaunchCharacter(It->GetActorForwardVector() * 1400.f + FVector(0, 0, FMath::FRandRange(500.f, 2600.f)), true, true);
			else if (Beat >= .8f && Beat < .8f + Dt) It->TestThrow(FRotator(FMath::FRandRange(-20.f, 75.f), It->GetActorRotation().Yaw, 0).Vector());
		}
	if (bHop && GS->Phase == EHuntPhase::Results && Now > GS->PhaseEnds - 3.f && GetWorld()->NextURL.IsEmpty()) NextMap();

	if (GS->IsRoundRunning() && AWildWorld::Get(this))
	{
		const bool bNow = AWildWorld::Get(this)->Weather() > .1f;
		if (bNow && !bStorm) GS->Announce(AWildWorld::WeatherNews(), AWildWorld::Kind == EWild::Jungle ? "S_Rain" : AWildWorld::Kind == EWild::Burrow ? "S_Crumble" : "S_Wind");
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
				It->DartsLeft = FMath::Max(2, It->DartsAll / 2);
				GS->Announce(It->PlayerLabel() + TEXT(" woke up"), "S_Tick");
			}
		TArray<AAnimalCharacter*> Soup;
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) if (It->State == EAnimalState::Cooking && Now > It->CookedAt) Soup.Add(*It);
		for (AAnimalCharacter* A : Soup)
		{
			for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It) if (AHuntPlayerState* P = It->GetPlayerState<AHuntPlayerState>()) P->AddPoints(20);
			GS->Earn(true, 15);   // once for the team
			if (AHuntPlayerState* P = A->GetPlayerState<AHuntPlayerState>()) P->bSoup = true;
			Remove(A, TEXT(" is soup now, and out for this round"), "S_Pot");
		}
		if (Now > NextFood && GS->Phase != EHuntPhase::Hide) { NextFood = Now + 6.f; GrowFood(false); }
		if (Now > NextSecond)
		{
			// A point for every five seconds spent free, and coins for the hunters for every animal behind bars.
			int32 Caged = 0;
			for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) Caged += It->IsHeld();
			if (Caged) GS->Earn(true, 4.f * Caged / GS->AnimalsAtStart);   // by how much of the other team is held, so that team sizes do not matter
			NextSecond = Now + 5.f;
			if (GS->Phase != EHuntPhase::Hide)
				for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
					if (It->State == EAnimalState::Free) if (AHuntPlayerState* P = It->GetPlayerState<AHuntPlayerState>()) P->AddPoints(1);
		}
		for (APlayerState* S : GS->PlayerArray) if (AHuntPlayerState* P = Cast<AHuntPlayerState>(S)) if (P->Anger > 0 && P->WildShots.RemoveAll([Now](float T) { return Now - T > WildSeconds; })) P->Anger = P->WildShots.Num();
		TickBeast(Now);
		TickCaves(Now);
		TickEscape(Now, Dt);
		if (!GS->IsRoundRunning()) return;   // they got away
		CountAnimals();
		if (Hunters == 0) { EndRound(EHuntTeam::Animals, TEXT("no hunters are left")); return; }
		bool bChance = false;
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) bChance |= It->HasChance();
		if (GS->AnimalsFree == 0 && !bChance) { EndRound(EHuntTeam::Hunters, TEXT("every animal was caught")); return; }
	}
	switch (GS->Phase)
	{
	case EHuntPhase::Lobby:
		if (bArrived && bListOn)
		{
			// Everybody loads at their own speed. Wait for them, but not forever.
			// Then straight into the round, with no waiting screen in between.
			if (Now > 1.5f && (People() >= ListPeople || Now > 45.f)) Go();
		}
		else if (bAutoStart && Now > 3.f) { static bool bOnce = false; if (!bOnce || !MapList.Num()) { bOnce = true; Go(); } }
		break;
	case EHuntPhase::Hide:
		if (bDone)
		{
			SetPhase(EHuntPhase::Hunt, FMath::Max(1.f, GS->RoundEnds - FinalPushSeconds - Now));
			GS->Announce(TEXT("The hunt is on!"), "S_Horn");
			// Hiding is only for hiding: food and other ways to earn coins appear now, and never beside an animal.
			GrowFood(true);
			NextFood = Now + 6.f;
			GS->PotFixedAt = Now + ALunch::FirstServing - AHuntGameState::PotRest;
			// For testing lock picking (-HuntCaged): start with one computer deer already caged.
			const bool bCagePeople = FParse::Param(FCommandLine::Get(), TEXT("HuntCagePeople"));   // or every person who plays an animal
			if (bCagePeople || FParse::Param(FCommandLine::Get(), TEXT("HuntCaged")))
				for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
					if (Bots.Contains(Cast<AHuntBot>(It->GetController())) != bCagePeople)
					{
						It->State = EAnimalState::Asleep;
						for (TActorIterator<AHunterCharacter> H(GetWorld()); H; ++H)
						{
							Catch(*H, *It);
							if (FParse::Param(FCommandLine::Get(), TEXT("HuntSoup"))) { Lift(*H, *It); if (!FParse::Param(FCommandLine::Get(), TEXT("HuntCarry"))) Cook(*H, *It); }   // to test the pot
							break;
						}
						if (!bCagePeople) break;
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
			const bool bAnimals = GS->AnimalsFree > 0;   // one that is still out there is enough
			EndRound(bAnimals ? EHuntTeam::Animals : EHuntTeam::Hunters, FString::Printf(TEXT("%d of %d still free"), GS->AnimalsFree, GS->AnimalsTotal));
		}
		break;
	case EHuntPhase::Results:
		if (bDone && GetWorld()->NextURL.IsEmpty()) AfterRound();
		break;
	}
}
