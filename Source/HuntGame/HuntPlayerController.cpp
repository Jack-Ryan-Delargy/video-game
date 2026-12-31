#include "HuntPlayerController.h"
#include "HuntGraphics.h"
#include "HuntLooks.h"
#include "HuntOptions.h"
#include "Widgets/SBoxPanel.h"
#include "Misc/App.h"
#include "HuntGame.h"
#include "HuntPrefs.h"
#include "AnimalCharacter.h"
#include "WildBeasts.h"
#include "WildWorld.h"
#include "WildBurrow.h"
#include "HunterCharacter.h"
#include "HuntItems.h"
#include "HuntGameMode.h"
#include "HideShow.h"
#include "HuntCamp.h"
#include "HuntSetup.h"
#include "HuntKeys.h"
#include "HuntShop.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScaleBox.h"
#include "HuntWatchCam.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Components/InputComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/ConfigCacheIni.h"

AHuntPlayerController::AHuntPlayerController() { PlayerCameraManagerClass = AHuntCameraManager::StaticClass(); }

static float& Turnspeed()
{
	static float Value = [] { float V = 1.f; GConfig->GetFloat(TEXT("HuntGame"), TEXT("Sensitivity"), V, HuntPrefs::File()); return FMath::Clamp(V, AHuntPlayerController::MinSensitivity, AHuntPlayerController::MaxSensitivity); }();
	return Value;
}

float AHuntPlayerController::Sensitivity() { return Turnspeed(); }

void AHuntPlayerController::SetSensitivity(float Value)
{
	Turnspeed() = FMath::Clamp(FMath::RoundToFloat(Value * 20.f) / 20.f, MinSensitivity, MaxSensitivity);
	GConfig->SetFloat(TEXT("HuntGame"), TEXT("Sensitivity"), Turnspeed(), HuntPrefs::File());
	GConfig->Flush(false, HuntPrefs::File());
}

void AHuntPlayerController::Turning(float Step)
{
	SetSensitivity(Sensitivity() + Step);
	SensitivityShown = GetWorld()->GetTimeSeconds();
}

void AHuntPlayerController::PickMap(int32 Index)
{
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	if (bAskLeave && GM && IsLocalController()) GM->GoToMap(EWild(Index));
}

void AHuntPlayerController::ServerBuy_Implementation(int32 Index)
{
	if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) GM->Buy(Cast<AHuntCharacter>(GetPawn()), Index);
}

void AHuntPlayerController::ServerUse_Implementation(int32 Slot)
{
	if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) GM->UseBag(Cast<AHuntCharacter>(GetPawn()), Slot);
}

void AHuntPlayerController::Tell(const AHuntCharacter* Who, const FString& Text) { if (AHuntPlayerController* PC = Who ? Cast<AHuntPlayerController>(Who->GetController()) : nullptr) PC->ClientNote(Text); }

void AHuntPlayerController::ClientNote_Implementation(const FString& Text)
{
	Note = Text;
	NoteAt = GetWorld()->GetTimeSeconds();
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->Play2D(this, "S_Tick", .5f);
}

void AHuntPlayerController::ShowBoard(TSharedPtr<SWidget>& Board, bool bShow, TFunctionRef<TSharedRef<SWidget>()> Make)
{
	UGameViewportClient* View = GEngine ? GEngine->GameViewport : nullptr;
	if (!View || bShow == Board.IsValid()) return;
	if (bShow) { Board = Make(); View->AddViewportWidgetContent(Board.ToSharedRef(), 5); }
	else { View->RemoveViewportWidgetContent(Board.ToSharedRef()); Board.Reset(); }
}

bool AHuntPlayerController::CanShop() const
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	const AHunterCharacter* Hunter = Cast<AHunterCharacter>(GetPawn());
	const AAnimalCharacter* Animal = Cast<AAnimalCharacter>(GetPawn());
	return GS && GS->IsRoundRunning() && ((Hunter && GS->Phase != EHuntPhase::Hide && !Hunter->IsDazed()) || (Animal && !Animal->IsBeast() && Animal->State == EAnimalState::Free));
}

void AHuntPlayerController::SendLooks() { ServerLooks(uint8(HuntLooks::MyOutfit()), uint8(HuntLooks::MyFur(AWildWorld::Kind))); }

void AHuntPlayerController::ServerLooks_Implementation(uint8 Outfit, uint8 Fur)
{
	AHuntPlayerState* P = GetPlayerState<AHuntPlayerState>();
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	if (!P || !GS) return;
	P->Outfit = FMath::Min<uint8>(Outfit, HuntLooks::Outfits - 1);
	P->Fur = FMath::Min<uint8>(Fur, HuntLooks::Furs - 1);
	AHuntCharacter* Body = Cast<AHuntCharacter>(GetPawn());
	const AAnimalCharacter* Animal = Cast<AAnimalCharacter>(Body);
	if (Body && GS->Phase != EHuntPhase::Hunt && GS->Phase != EHuntPhase::FinalPush && !(Animal && Animal->IsBeast())) Body->SetLook(Animal ? P->Fur : P->Outfit);
}

/** Fame is what unlocks looks: 50 for a round, 100 more for winning it, and every point. Each PC counts its own. */
void AHuntPlayerController::CountFame()
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	const AHuntPlayerState* P = GetPlayerState<AHuntPlayerState>();
	if (!GS || !P || !IsLocalController()) return;
	const float Now = GetWorld()->GetTimeSeconds();
	if (GS->IsRoundRunning())
	{
		if (GS->Phase == EHuntPhase::Hide || !bPlayed) PointsBefore = P->Points;
		bPlayed = P->Team != EHuntTeam::None;
		FameAt = Now + 2.f;   // the last points are on their way when the round ends
		FameWon = 0;
		NewLooks.Reset();
	}
	else if (bPlayed && GS->Phase == EHuntPhase::Results && Now > FameAt)
	{
		bPlayed = false;
		FameWon = 50 + (GS->Winner == P->Team ? 100 : 0) + FMath::Max(0, P->Points - PointsBefore);
		NewLooks = HuntLooks::Earn(FameWon);
		if (NewLooks.Num()) if (UHuntArt* Art = UHuntArt::Get(this)) Art->Play2D(this, "S_Free", .8f);
		UE_LOG(LogHunt, Log, TEXT("Fame: %d more, %d in all, %d new looks"), FameWon, HuntLooks::Fame(), NewLooks.Num());
	}
}

void AHuntPlayerController::TickBoards()
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	UHuntArt* Art = UHuntArt::Get(this);
	static const bool bPhotos = FParse::Param(FCommandLine::Get(), TEXT("HuntPhotos")) || FParse::Param(FCommandLine::Get(), TEXT("HuntPoses"));
	const bool bHost = HasAuthority(), bReady = GS && Art && !bPhotos && GS->Times.Num();
	bKeys &= bAskLeave;
	bShop = bShop && !bAskLeave && CanShop();
	static const bool bTestShop = FParse::Param(FCommandLine::Get(), TEXT("HuntShopOpen"));   // for test pictures
	if (bTestShop) bShop = CanShop();
	ShowBoard(Setup, bReady && !bKeys && (GS->Phase == EHuntPhase::Lobby ? GS->StartsAt >= 0.f && (bHost || !bAskLeave) : bHost && bAskLeave), [&] { return SNew(SHuntSetup, this, bHost); });
	ShowBoard(ShopBoard, bReady && bShop, [&] { return SNew(SHuntShop, this, Cast<AHunterCharacter>(GetPawn()) != nullptr); });
	ShowBoard(KeysBoard, bReady && bKeys, [&]() -> TSharedRef<SWidget>
	{
		return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBorder")).HAlign(HAlign_Center).VAlign(VAlign_Center).OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
			[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)[SNew(SBorder).BorderImage(Art->Brush("T_Panel", .24f)).Padding(FMargin(46, 40))[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 22)[SNew(SHuntOptions, Art, this)] + SVerticalBox::Slot().AutoHeight()[SNew(SHuntKeys, Art, true)]]]];
	});
	const bool bWant = (Setup && bHost) || ShopBoard || KeysBoard;
	if (bWant == bMouse) return;
	bMouse = bShowMouseCursor = bWant;
	if (bMouse) SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
	else SetInputMode(FInputModeGameOnly());
	FlushPressedKeys();
}

void AHuntPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	for (TSharedPtr<SWidget>* B : {&Setup, &ShopBoard, &KeysBoard})
	{
		if (*B && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(B->ToSharedRef());
		B->Reset();
	}
	Super::EndPlay(Reason);
}

bool AHuntPlayerController::CanSpectate() const
{
	const AAnimalCharacter* Mine = Cast<AAnimalCharacter>(GetPawn());
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	return Mine && GS && GS->IsRoundRunning() && (Mine->State == EAnimalState::Caged || Mine->State == EAnimalState::Cooking);
}

void AHuntPlayerController::ToggleSpectate()
{
	if (!CanSpectate()) return;
	bSpectate = !bSpectate;
	if (bSpectate) CageLook = GetControlRotation(); else SetControlRotation(CageLook);
}

void AHuntPlayerController::WatchTurn(float V) { if (!GetPawn()) AddYawInput(V * Sensitivity()); }
void AHuntPlayerController::WatchLook(float V) { if (!GetPawn()) AddPitchInput(V * Sensitivity()); }

void AHuntPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController()) return;
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
	HuntGraphics::Begin();
	SendLooks();
	bAskLeave = FParse::Param(FCommandLine::Get(), TEXT("HuntPause")) || FParse::Param(FCommandLine::Get(), TEXT("HuntKeysOpen"));   // for test pictures
	bKeys = FParse::Param(FCommandLine::Get(), TEXT("HuntKeysOpen"));
}

void AHuntPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	HuntKeys::Load();
	InputComponent->BindAction("Start", IE_Pressed, this, &AHuntPlayerController::Start);
	InputComponent->BindAction("SwitchTeam", IE_Pressed, this, &AHuntPlayerController::SwitchTeam);
	InputComponent->BindAction("SwitchTrick", IE_Pressed, this, &AHuntPlayerController::SwitchTrick);
	InputComponent->BindAction("ToggleBots", IE_Pressed, this, &AHuntPlayerController::ToggleBots);
	InputComponent->BindAction("NextMap", IE_Pressed, this, &AHuntPlayerController::NextMap);
	InputComponent->BindAction("Leave", IE_Pressed, this, &AHuntPlayerController::Leave);
	InputComponent->BindAction("ConfirmLeave", IE_Pressed, this, &AHuntPlayerController::ConfirmLeave);
	for (const EInputEvent E : {IE_Pressed, IE_Repeat})
	{
		InputComponent->BindAction("TurnFaster", E, this, &AHuntPlayerController::TurnFaster);
		InputComponent->BindAction("TurnSlower", E, this, &AHuntPlayerController::TurnSlower);
	}
	InputComponent->BindKey(EKeys::One, IE_Pressed, this, &AHuntPlayerController::MapKey<0>);
	InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &AHuntPlayerController::MapKey<1>);
	InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &AHuntPlayerController::MapKey<2>);
	InputComponent->BindKey(EKeys::Four, IE_Pressed, this, &AHuntPlayerController::MapKey<3>);
	InputComponent->BindKey(EKeys::Five, IE_Pressed, this, &AHuntPlayerController::MapKey<4>);
	InputComponent->BindKey(EKeys::Six, IE_Pressed, this, &AHuntPlayerController::MapKey<5>);
	InputComponent->BindKey(EKeys::Seven, IE_Pressed, this, &AHuntPlayerController::MapKey<6>);
	InputComponent->BindAction("Item1", IE_Pressed, this, &AHuntPlayerController::ItemKey<0>);
	InputComponent->BindAction("Item2", IE_Pressed, this, &AHuntPlayerController::ItemKey<1>);
	InputComponent->BindAction("Item3", IE_Pressed, this, &AHuntPlayerController::ItemKey<2>);
	InputComponent->BindAction("Scores", IE_Pressed, this, &AHuntPlayerController::ScoresOn);
	InputComponent->BindAction("Scores", IE_Released, this, &AHuntPlayerController::ScoresOff);
	InputComponent->BindAction("Jump", IE_Pressed, this, &AHuntPlayerController::NextWatched).bConsumeInput = false;
	InputComponent->BindAction("Fire", IE_Pressed, this, &AHuntPlayerController::NextWatched).bConsumeInput = false;
	InputComponent->BindAction("Zoom", IE_Pressed, this, &AHuntPlayerController::LastWatched).bConsumeInput = false;
	InputComponent->BindAction("Spectate", IE_Pressed, this, &AHuntPlayerController::ToggleSpectate);
	InputComponent->BindAction("Shop", IE_Pressed, this, &AHuntPlayerController::ToggleShop);
	InputComponent->BindKey(EKeys::K, IE_Pressed, this, &AHuntPlayerController::OpenKeys).bConsumeInput = false;
	InputComponent->BindAxis("Turn", this, &AHuntPlayerController::WatchTurn).bConsumeInput = false;
	InputComponent->BindAxis("LookUp", this, &AHuntPlayerController::WatchLook).bConsumeInput = false;
}

void AHuntPlayerController::Start()
{
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	if (GM && IsLocalController()) GM->Go();
}

void AHuntPlayerController::ToggleBots() { if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) GM->ToggleBots(); }
void AHuntPlayerController::NextMap() { AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>(); if (GM && IsLocalController()) GM->NextMap(); }
void AHuntPlayerController::SwitchTeam() { if (MayBeBeast()) ServerBeast(false); else ServerSwitchTeam(); }

bool AHuntPlayerController::MayBeBeast() const
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	return GS && GS->IsRoundRunning() && GS->BeastStage == EBeast::Choosing && GS->BeastWho && GS->BeastWho == PlayerState;
}

void AHuntPlayerController::ServerBeast_Implementation(bool bYes) { if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) GM->AnswerBeast(PlayerState, bYes); }

void AHuntPlayerController::ServerSwitchTeam_Implementation()
{
	if (AHuntPlayerState* P = GetPlayerState<AHuntPlayerState>())
		P->Wish = P->Wish == EHuntTeam::None ? EHuntTeam::Hunters : P->Wish == EHuntTeam::Hunters ? EHuntTeam::Animals : EHuntTeam::None;
}

void AHuntPlayerController::SwitchTrick()
{
	if (MayBeBeast()) { ServerBeast(true); return; }
	if (AHunterCharacter* H = AWildWorld::HasLava() || AWildWorld::Kind == EWild::Burrow ? Cast<AHunterCharacter>(GetPawn()) : nullptr) H->CastFreeze(); else ServerSwitchTrick();
}

void AHuntPlayerController::ServerSwitchTrick_Implementation()
{
	AHuntPlayerState* P = GetPlayerState<AHuntPlayerState>();
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	if (!P || !GS || GS->Phase == EHuntPhase::Hunt || GS->Phase == EHuntPhase::FinalPush) return;   // before the hunt only
	P->DeerTrick = P->DeerTrick == ETrick::Bush ? ETrick::Bounce : ETrick::Bush;
	AAnimalCharacter* Deer = Cast<AAnimalCharacter>(GetPawn());
	if (Deer && Deer->Kind == EWild::Forest) { Deer->bBush = false; Deer->Trick = P->DeerTrick; }
}

void AHuntPlayerController::ConfirmLeave()
{
	if (bAskLeave) UGameplayStatics::OpenLevel(this, "/Game/Maps/MainMenu");
}

void AHuntPlayerController::PlayerTick(float Dt)
{
	Super::PlayerTick(Dt);
	TickBoards();
	CountFame();
	if (IsLocalController()) HuntGraphics::Watch(FApp::GetDeltaTime(), GetWorld()->GetTimeSeconds() > 12.f && GetPawn());
	HuntKeys::TestClicks(GetWorld());
	const AHuntGameState* Game = GetWorld()->GetGameState<AHuntGameState>();
	const bool bWait = Cast<AHunterCharacter>(GetPawn()) && Game && Game->Phase == EHuntPhase::Hide;
	if (bWait && !Show) Show = GetWorld()->SpawnActor<AHideShow>(FVector(0, 0, 60000), FRotator(0, -90.f, 0));
	if (!bWait && Show) { Show->Destroy(); Show = nullptr; }
	const bool bPodium = Game && Game->ShowsPodium();
	if (bPodium && !Podium) Podium = GetWorld()->SpawnActor<APodium>(FVector(0, 0, 60000), FRotator(0, -90.f, 0));
	if (!bPodium && Podium) { Podium->Destroy(); Podium = nullptr; }
	if (Podium)
	{
		if (GetViewTarget() != Podium) SetViewTarget(Podium);
		return;
	}
	static const bool bTestLook = FParse::Param(FCommandLine::Get(), TEXT("HuntSpectate"));   // for tests: looks at everybody in turn
	if (bTestLook)
	{
		if (CanSpectate() && !bSpectate) ToggleSpectate();
		if (Watching && GetWorld()->GetTimeSeconds() > NextDriveLog)
		{
			NextDriveLog = GetWorld()->GetTimeSeconds() + 3.f;
			UE_LOG(LogHunt, Log, TEXT("Spectate: %s watches %s from %d cm"), GetPawn() ? TEXT("caged player") : TEXT("player who is out"), *Cast<AHuntCharacter>(Watching)->PlayerLabel(), FMath::RoundToInt32(FVector::Dist(PlayerCameraManager->GetCameraLocation(), Watching->GetActorLocation())));
			NextWatched();
		}
	}
	if (bSpectate && !CanSpectate()) { bSpectate = false; if (GetPawn()) SetControlRotation(CageLook); }   // free again, or on somebody's shoulders
	if (GetPawn() && !bSpectate)
	{
		Watching = nullptr;
		AActor* See = bWait && Show ? static_cast<AActor*>(Show) : GetPawn();
		if (GetViewTarget() != See) SetViewTarget(See);
		static const bool bDrive = FParse::Param(FCommandLine::Get(), TEXT("HuntDrive")) || FParse::Param(FCommandLine::Get(), TEXT("HuntLava"));
		if (bDrive) TestDrive(Dt);
		return;
	}
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	AActor* Target = nullptr;
	if (GS && GS->Phase != EHuntPhase::Lobby)
	{
		TArray<AActor*> Choices;
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) if (!It->IsHeld() && !It->bDecoy && *It != GetPawn()) Choices.Add(*It);
		for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It) Choices.Add(*It);
		const int32 Seen = Choices.IndexOfByKey(Watching), N = Choices.Num();
		if (N) Target = Choices[Seen == INDEX_NONE ? 0 : ((Seen + WatchIndex) % N + N) % N];
		WatchIndex = 0;
	}
	Watching = Target;
	static const bool bWatch = FParse::Param(FCommandLine::Get(), TEXT("HuntWatch"));
	if (bWatch && GetWorld()->GetTimeSeconds() > NextDriveLog)   // for unattended tests: what is everybody up to?
	{
		NextDriveLog = GetWorld()->GetTimeSeconds() + 2.f;
		FString Line;
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
			Line += FString::Printf(TEXT(" | %s %d,%d,%d v%.0f%s%s%s%s%s%s"), *It->PlayerLabel().Left(4), int32(It->GetActorLocation().X / 100), int32(It->GetActorLocation().Y / 100), int32(It->GetActorLocation().Z / 100), It->GetVelocity().Size(),
				It->State == EAnimalState::Free ? TEXT("") : It->State == EAnimalState::Caged ? TEXT(" caged") : TEXT(" down"), It->bInTree ? TEXT(" tree") : TEXT(""), It->bSwinging ? TEXT(" swing") : TEXT(""), It->IsDiving() ? TEXT(" dive") : It->IsSwimming() ? TEXT(" swim") : TEXT(""),
				It->bIsCrouched ? TEXT(" low") : TEXT(""), It->GetCharacterMovement()->IsFalling() ? TEXT(" air") : TEXT(""));
		for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It) Line += FString::Printf(TEXT(" # %d,%d,%d v%.0f"), int32(It->GetActorLocation().X / 100), int32(It->GetActorLocation().Y / 100), int32(It->GetActorLocation().Z / 100), It->GetVelocity().Size());
		UE_LOG(LogTemp, Log, TEXT("HuntWatch%s"), *Line);
	}
	static const bool bPot = FParse::Param(FCommandLine::Get(), TEXT("HuntPot"));
	if (Target)
	{
		if (!WatchCam) WatchCam = GetWorld()->SpawnActor<AWatchCam>();
		WatchCam->Follow(Target);
		Target = WatchCam;
	}
	if (!Target || bPot) Target = AWildWorld::Get(this);
	if (Target && GetViewTarget() != Target) SetViewTarget(Target);
}

void AHuntPlayerController::TestDrive(float Dt)
{
	AHuntCharacter* Me = Cast<AHuntCharacter>(GetPawn());
	if (!Me) return;
	const float Now = GetWorld()->GetTimeSeconds();
	static const bool bLava = FParse::Param(FCommandLine::Get(), TEXT("HuntLava")), bFreeze = FParse::Param(FCommandLine::Get(), TEXT("HuntFreeze"));   // into the lava every 24 seconds, and freeze it 3 seconds later
	if (bLava && HasAuthority() && AWildWorld::HasLava())
	{
		const float T = FMath::Fmod(Now, 24.f);
		if (T < Dt) { SetControlRotation(FRotator(-14, 25, 0)); for (FConstPlayerControllerIterator P = GetWorld()->GetPlayerControllerIterator(); P; ++P) if (APawn* Human = P->Get()->GetPawn()) Human->TeleportTo(FVector(-900.f, AWildWorld::LavaMiddle(-900.f) - 80.f, AWildWorld::WaterZ() + 60.f), Human->GetActorRotation()); }
		AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
		if (bFreeze && T >= 3.f && T - Dt < 3.f && GM) for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It) { GM->Freeze(*It, FVector(-900.f, AWildWorld::LavaMiddle(-900.f), 0)); break; }
		if (bFreeze && T > 4.5f && T < 9.f && FMath::Fmod(T, .35f) < Dt) Me->Jump();   // the way a person taps
		return;
	}
	static const bool bHunt = FParse::Param(FCommandLine::Get(), TEXT("HuntBeastDrive"));   // plays the beast, or shakes loose from it, with the buttons a person has
	if (bHunt)
	{
		static float Next = 0.f, Held = 0.f;
		if (MayBeBeast() && FMath::Fmod(Now, 2.f) < Dt) { UE_LOG(LogHunt, Log, TEXT("Drive: says yes")); SwitchTrick(); }
		if (AHunterCharacter* H = Cast<AHunterCharacter>(Me)) { if (H->HeldBy && FMath::Fmod(Now, .16f) < Dt) H->Jump(); }
		AAnimalCharacter* B = Cast<AAnimalCharacter>(Me);
		if (!B || !B->IsBeast() || B->State != EAnimalState::Free) return;
		const FVector Here = B->GetActorLocation();
		static FVector Last;
		if (FVector::Dist(Last, Here) > 300.f) UE_LOG(LogHunt, Log, TEXT("Drive: jumped %d cm in one frame"), FMath::RoundToInt32(FVector::Dist(Last, Here)));
		Last = Here;
		if (Now > NextDriveLog) { NextDriveLog = Now + 1.f; UE_LOG(LogHunt, Log, TEXT("Drive: speed %d, up %d, trick %.2f, prey %d, darts %d, fly %.1f"), FMath::RoundToInt32(B->GetVelocity().Size2D()), FMath::RoundToInt32(Here.Z - AWildWorld::Height(Here.X, Here.Y)), B->TrickFraction(), B->Prey != nullptr, B->DartsLeft, B->GlideLeft); }
		B->SetSprint(true);
		if (B->Prey)
		{
			Held += Dt;
			if (B->Kind == EWild::Phoenix) { if (Held < .1f || FMath::Fmod(Held, .8f) < Dt) B->Jump(); if (Held > 3.f) { B->DoTrick(); Held = 0.f; } }
			else if (B->Kind == EWild::Gorilla && Held > 1.4f) { SetControlRotation(FRotator(15, GetControlRotation().Yaw + 90.f, 0)); B->DoTrick(); Held = 0.f; }
			B->AddMovementInput(FRotator(0, GetControlRotation().Yaw, 0).Vector());
			return;
		}
		if (Held > 0.f) { Held = 0.f; B->StopJumping(); }
		const AHunterCharacter* Foe = nullptr;
		for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It) if (!It->IsDazed() && (!Foe || FVector::Dist(It->GetActorLocation(), Here) < FVector::Dist(Foe->GetActorLocation(), Here))) Foe = *It;
		if (B->Kind == EWild::Badger && B->TrickFraction() >= 1.f && Now > Next)
		{
			Next = Now + 1.f;
			FVector Near, Far;
			for (int32 i = 0; i < 24; ++i) if (ABadgerWay::Find(Here, i * 15.f, Near, Far)) { UE_LOG(LogHunt, Log, TEXT("Drive: digs %d cm"), FMath::RoundToInt32(FVector::Dist2D(Near, Far))); SetControlRotation(FRotator(-8, i * 15.f, 0)); B->DoTrick(); return; }
		}
		if (!Foe) return;
		const FVector To = Foe->GetActorLocation() - Here;
		SetControlRotation(FRotator(B->Kind == EWild::Yeti ? -4.f + To.Size() * .004f : -10.f, FMath::FixedTurn(GetControlRotation().Yaw, To.Rotation().Yaw, 260.f * Dt), 0));
		B->AddMovementInput(FRotator(0, GetControlRotation().Yaw, 0).Vector());
		const float Reach = B->Kind == EWild::Bear ? 1300.f : B->Kind == EWild::Lion ? 1200.f : B->Kind == EWild::Yeti ? 2200.f : 420.f;
		if (To.Size2D() < Reach && B->TrickFraction() >= 1.f && Now > Next && B->Kind != EWild::Badger) { Next = Now + 1.f; UE_LOG(LogHunt, Log, TEXT("Drive: does its move at %d cm"), FMath::RoundToInt32(To.Size2D())); if (B->Kind == EWild::Lion && !Foe->bArmed) B->Pounce(); else B->DoTrick(); }
		else if (To.Size2D() < 230.f && B->CanHeadbutt() && B->TrickFraction() < .9f) B->Headbutt();
		return;
	}
	static const bool bFeel = FParse::Param(FCommandLine::Get(), TEXT("HuntFeel"));   // hits of every kind, right in front of the camera
	if (bFeel && HasAuthority())
	{
		const int32 N = int32(Now * 1.25f);
		AHuntCharacter* Them = nullptr;
		for (TActorIterator<AHuntCharacter> It(GetWorld()); It && !Them; ++It) if (*It != Me && It->IsA<AAnimalCharacter>() != Me->IsA<AAnimalCharacter>()) Them = *It;
		SetControlRotation(FRotator(-8, 90, 0));
		if (Them && N != FMath::TruncToInt((Now - Dt) * 1.25f))
		{
			const FVector P = Me->GetActorLocation() + FVector(20, 360, 0);
			Them->TeleportTo(AWildWorld::Ground(P.X, P.Y, Them->GetSimpleCollisionHalfHeight() + 4.f), FRotator(0, 200, 0));
			const bool bMe = N % 7 >= 5;
			(bMe ? Me : Them)->MulticastHit(EBlow(N % 6), (bMe ? Me : Them)->GetActorLocation() + FVector(0, bMe ? 0 : -30, 20), bMe ? FVector(-1, 0, 0) : FVector(0, 1, 0), bMe ? Them : Me);
		}
	}
	static const bool bBuyAll = FParse::Param(FCommandLine::Get(), TEXT("HuntShop"));   // buys everything in turn
	if (bBuyAll && FMath::Fmod(Now, 6.f) < Dt) ServerBuy(int32(Now / 6.f) % WareCount(Cast<AHunterCharacter>(Me) != nullptr));
	if (bBuyAll && FMath::Fmod(Now, 6.f) > 3.f && FMath::Fmod(Now, 6.f) < 3.f + Dt) for (int32 i = 0; i < AHuntPlayerState::BagSlots; ++i) ServerUse(i);
	static const bool bPranks = FParse::Param(FCommandLine::Get(), TEXT("HuntPranks"));   // steals the lunch, then breaks the pot, then frees somebody
	if (AAnimalCharacter* Joker = bPranks && HasAuthority() ? Cast<AAnimalCharacter>(Me) : nullptr; Joker && Joker->State == EAnimalState::Free)
	{
		const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
		static float Began = -1.f;
		if (GS->Phase != EHuntPhase::Hunt) { Began = -1.f; return; }
		if (Began < 0.f) Began = Now;
		const float T = Now - Began;
		Joker->SafeUntil = Joker->ServerNow() + 5.f;
		auto Put = [&](const FVector& P, float Yaw) { Joker->TeleportTo(P + FVector(0, 0, 90), FRotator(0, Yaw, 0)); SetControlRotation(FRotator(-10, Yaw, 0)); };
		const FVector Pot = AWildWorld::Get(this)->PotSpot();
		if (T < Dt) Put(ALunch::Table() + FVector(0, 300, 0), -90.f);
		else if (T < 2.f) Joker->AddMovementInput(FVector(0, -1, 0), .4f);
		else if (T < 11.f) { SetControlRotation(FRotator(-10, 90, 0)); Joker->AddMovementInput(FVector(0, 1, 0)); Joker->SetSprint(true); if (FMath::Fmod(T, 2.f) < Dt) Joker->Jump(); }
		else if (T < 11.f + Dt) Put(Pot + FVector(0, 270, 0), -90.f);
		else if (T > 26.f && T < 26.f + Dt) Put(AWildWorld::Get(this)->CageSpot(3) + FVector(0, 240, 0), -90.f);
		if (Joker->bPicking) { if (FMath::Abs(Joker->PickMarker() - Joker->PickZone) < Joker->PickWidth() * .3f) Joker->InteractOn(); }
		else if (T > 13.f && (Joker->CanSabotage() || Joker->FindInteractTarget()) && FMath::Fmod(T, 1.f) < Dt) Joker->InteractOn();
		return;
	}
	static const bool bSmoke = FParse::Param(FCommandLine::Get(), TEXT("HuntSmoke"));   // hunters throw smoke at the nearest small tunnel, and a groundhog sits in it until it has to leave
	if (bSmoke && AWildWorld::Kind == EWild::Burrow && GetWorld()->GetGameState<AHuntGameState>()->Phase == EHuntPhase::Hunt)
	{
		static float Began = Now;
		const float T = FMath::Fmod(Now - Began, 16.f);
		FVector In;
		if (AHunterCharacter* Thrower = Cast<AHunterCharacter>(Me))
		{
			if (Burrow::Mouth(Thrower->GetActorLocation(), 1400.f, nullptr, In)) { SetControlRotation((In - Thrower->GetPawnViewLocation()).Rotation()); if (T > 3.f) Thrower->ThrowSmoke(); }
			else Thrower->TeleportTo(AWildWorld::Ground(-1100, -5650, 100), FRotator::ZeroRotator);
			return;
		}
		if (AAnimalCharacter* Hog = HasAuthority() ? Cast<AAnimalCharacter>(Me) : nullptr)
		{
			Hog->SafeUntil = Hog->ServerNow() + 5.f;
			const FVector2D P(-2100, -5050);
			if (T < Dt) for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It) It->TeleportTo(AWildWorld::Ground(-1100, -5650, 100), FRotator::ZeroRotator);
			if (T < Dt) { Hog->TeleportTo(AWildWorld::Ground(P.X, P.Y, 50), FRotator(0, 145, 0)); SetControlRotation(FRotator(-8, 145, 0)); }
			else if (T > 1.f && T - Dt < 1.f && GetWorld()->GetGameState()->PlayerArray.Num() < 2)
				if (ATunnelSmoke* Smoke = GetWorld()->SpawnActor<ATunnelSmoke>(AWildWorld::Ground(P.X + 200, P.Y - 140, 20), FRotator::ZeroRotator)) Smoke->From = Smoke->GetActorLocation() + FVector(500, -400, 100);
			return;
		}
	}
	static const bool bHog = FParse::Param(FCommandLine::Get(), TEXT("HuntHog"));   // through a small tunnel, a wall of loose dirt and a hole, and up under a hunter
	if (AAnimalCharacter* Hog = bHog && HasAuthority() ? Cast<AAnimalCharacter>(Me) : nullptr; Hog && Hog->Kind == EWild::Burrow)
	{
		static float Began = -1.f;
		if (GetWorld()->GetGameState<AHuntGameState>()->Phase != EHuntPhase::Hunt) return;
		if (Began < 0.f) Began = Now;
		const float T = Now - Began;
		Hog->SafeUntil = Hog->ServerNow() + 5.f;
		auto At = [&](float When) { return T >= When && T - Dt < When; };
		auto Put = [&](const FVector2D& P, const FVector2D& To) { const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(To.Y - P.Y, To.X - P.X)); Hog->TeleportTo(AWildWorld::Ground(P.X, P.Y, 50), FRotator(0, Yaw, 0)); SetControlRotation(FRotator(-8, Yaw, 0)); Hog->TrickReady = Hog->HoleReady = 0.f; };
		const FVector2D Wall = Burrow::Wall[Burrow::DirtWalls].At, Along(FRotator(0, Burrow::Wall[Burrow::DirtWalls].Yaw, 0).Vector());   // a cave-in
		if (T < Dt) { AHuntGameState* Game = GetWorld()->GetGameState<AHuntGameState>(); Game->WallsUntil[Burrow::DirtWalls] = 0.f; Game->ForceNetUpdate(); }
		static TWeakObjectPtr<AHunterCharacter> Foe;
		if (At(0.f) || T < Dt) Put({-7200, -3920}, {-6000, -3200});
		else if (T < 6.f) { if (At(3.f)) SetControlRotation(FRotator(-8, 22, 0)); Hog->AddMovementInput(GetControlRotation().Vector(), .6f); }
		else if (At(6.f)) Put(Wall - Along * 420, Wall);
		else if (At(7.f)) Hog->DoTrick();
		else if (T > 7.f && T < 12.f) Hog->AddMovementInput(GetControlRotation().Vector(), .7f);
		else if (At(12.f)) Put(Burrow::Hole[0].Under + FVector2D(120, 0), Burrow::Hole[0].Under);
		else if (At(13.f)) Hog->InteractOn();
		else if (At(18.f))
		{
			Put({0, -2700}, {0, -3600});
			for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It) { Foe = *It; It->TeleportTo(AWildWorld::Ground(0, -3600, 100), FRotator(0, 90, 0)); if (It->GetController()) It->GetController()->SetActorTickEnabled(false); break; }
		}
		else if (At(18.5f)) Hog->DoTrick();
		else if (T > 18.5f && T < 24.f && Foe.IsValid() && Hog->IsDigging())
		{
			const FVector To = Foe->GetActorLocation() - Hog->GetActorLocation();
			SetControlRotation(FRotator(-12, To.Rotation().Yaw, 0));
			Hog->AddMovementInput(To.GetSafeNormal2D());
			if (To.Size2D() < 110.f) Hog->Jump();
		}
		return;
	}
	if (AAnimalCharacter* Far = bHog && !HasAuthority() ? Cast<AAnimalCharacter>(Me) : nullptr; Far && Far->Kind == EWild::Burrow && Far->State == EAnimalState::Free)
	{
		// The same on a guest's PC: to the nearest hole and through it, and a dig every 9 seconds.
		static float NextLog = 0.f;
		if (Now > NextLog) { NextLog = Now + 1.f; UE_LOG(LogHunt, Log, TEXT("[guest] at %s, digging %d, speed %.0f, hole %d"), *Far->GetActorLocation().ToCompactString(), Far->IsDigging(), Far->GetVelocity().Size2D(), Far->HoleHere()); }
		if (Far->HoleHere() >= 0 && Far->ServerNow() > Far->HoleReady && FMath::Fmod(Now, .5f) < Dt) { Far->InteractOn(); return; }
		if (FMath::Fmod(Now, 9.f) < Dt) Far->DoTrick();
		bool bUp;
		const int32 Hole = Burrow::NearHole(Far->GetActorLocation(), 99999.f, bUp);
		TArray<FVector> Way;
		Burrow::Path(GetWorld(), Far->GetActorLocation(), Burrow::HoleSpot(Hole, bUp), false, nullptr, Way, false);
		if (Way.Num() > 2) { const FVector To = Way[2] - Far->GetActorLocation(); SetControlRotation(FRotator(-10, To.Rotation().Yaw, 0)); Far->AddMovementInput(To.GetSafeNormal2D()); }
		return;
	}
	static const bool bLoosen = FParse::Param(FCommandLine::Get(), TEXT("HuntLoosen"));   // plays the game in the cage, with a mistake now and then
	if (AAnimalCharacter* Caged = Cast<AAnimalCharacter>(Me))
		if (Caged->State == EAnimalState::Caged)
		{
			if (bLoosen && Caged->Moves.IsValidIndex(Caged->MoveAt) && FMath::Fmod(Now, .3f) < Dt) Caged->PressMove(FMath::FRand() < .04f ? 3 - Caged->Moves[Caged->MoveAt] : Caged->Moves[Caged->MoveAt]);
			return;
		}
	if (AAnimalCharacter* Picker = Cast<AAnimalCharacter>(Me))
		if (Picker->bPicking)
		{
			if (Now > NextDriveLog) { NextDriveLog = Now + .5f; UE_LOG(LogTemp, Log, TEXT("HuntDrive picking, pin %d"), Picker->Pin); }
			if (FMath::Abs(Picker->PickMarker() - Picker->PickZone) < Picker->PickWidth() * .3f || FMath::FRand() < Dt * .1f) Picker->InteractOn();
			return;
		}
	AddYawInput(FMath::Sin(Now * .8f) * Dt * 20.f);
	Me->AddMovementInput(FRotator(0, GetControlRotation().Yaw, 0).Vector());
	Me->SetSprint(true);
	if (Cast<AHunterCharacter>(Me))   // hunt the nearest animal
	{
		const AAnimalCharacter* Prey = nullptr;
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
			if (!It->IsHeld() && (!Prey || FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()) < FVector::Dist(Prey->GetActorLocation(), Me->GetActorLocation()))) Prey = *It;
		if (Prey) SetControlRotation((Prey->GetActorLocation() + Prey->GetVelocity() * .03f - Me->GetPawnViewLocation()).Rotation());
		const AAnimalCharacter* Found = Prey && Prey->State == EAnimalState::Asleep && FVector::Dist2D(Prey->GetActorLocation(), Me->GetActorLocation()) < 170.f ? Prey : nullptr;
		if (Found) { Me->SetSprint(false); Me->SetInteracting(true); return; }
		Me->SetInteracting(false);
	}
	const AAnimalCharacter* Hiding = Cast<AAnimalCharacter>(Me);
	static const bool bSteady = FParse::Param(FCommandLine::Get(), TEXT("HuntFly"));
	if (!bSteady) { if (FMath::Fmod(Now, Hiding && Hiding->bInTree ? 9.f : 3.f) < Dt) Me->Jump(); else if (FMath::Fmod(Now, 3.f) > .5f) Me->StopJumping(); }
	if (AHunterCharacter* H = Cast<AHunterCharacter>(Me)) { H->Fire(); H->SetZoom(FMath::Fmod(Now, 8.f) > 5.f); if (FMath::Fmod(Now, 9.f) < Dt) H->PlaceTrap(); }
	if (AAnimalCharacter* D = Cast<AAnimalCharacter>(Me))
	{
		AAnimalCharacter* Caged = nullptr;
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) if (It->IsHeld()) Caged = *It;
		if (Caged && Caged != D && D->State == EAnimalState::Free)
		{
			const FVector To = Caged->GetActorLocation() + FVector(0, 230, 0) - D->GetActorLocation();
			SetControlRotation(To.Rotation());
			if (To.Size2D() < 60.f || D->FindInteractTarget()) { Me->SetSprint(false); if (D->GetVelocity().Size2D() < 100.f) D->InteractOn(); return; }
		}
		else if (D->CanClimb()) D->InteractOn();
		if (D->Gun)   // shoot, then throw
		{
			const AHunterCharacter* Foe = nullptr;
			for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It) if (!Foe || It->GetDistanceTo(D) < Foe->GetDistanceTo(D)) Foe = *It;
			if (Foe) SetControlRotation((Foe->GetActorLocation() + FVector(0, 0, D->Gun == 1 ? Foe->GetDistanceTo(D) * .09f : 0.f) - D->GetActorLocation() - FVector(0, 0, 60)).Rotation());
			if (Foe && Foe->GetDistanceTo(D) < 1500.f && D->CanUseGun()) { UE_LOG(LogTemp, Log, TEXT("HuntDrive uses gun %d"), D->Gun); D->Headbutt(); }
			return;
		}
		static const bool bFly = FParse::Param(FCommandLine::Get(), TEXT("HuntFly"));   // holds Space the way a player would
		if (bFly)
		{
			if (!D->GetCharacterMovement()->IsFalling() && FMath::Fmod(Now, 4.f) < .3f) D->Jump();
			else if (FMath::Fmod(Now, 4.f) > 3.7f) D->StopJumping();
			static FVector Last;
			if (FVector::Dist(Last, D->GetActorLocation()) > 260.f) UE_LOG(LogHunt, Log, TEXT("Fly: jerked %d cm in one frame"), FMath::RoundToInt32(FVector::Dist(Last, D->GetActorLocation())));
			Last = D->GetActorLocation();
			if (Now > NextDriveLog) { NextDriveLog = Now + .4f; UE_LOG(LogHunt, Log, TEXT("Fly: up %d, speed %d, left %.1f"), FMath::RoundToInt32(Last.Z - AWildWorld::Height(Last.X, Last.Y)), FMath::RoundToInt32(D->GetVelocity().Size2D()), D->GlideLeft); }
			return;
		}
		if (FMath::Fmod(Now, 5.f) < Dt) D->Taunt();
		if (FMath::Fmod(Now, 4.f) < Dt) D->DoTrick();
		if (FMath::Fmod(Now, 2.3f) < Dt) D->Headbutt();
		if (D->IsTangled() && FMath::Fmod(Now, .4f) < Dt) D->Jump();
	}
	if (Now > NextDriveLog)
	{
		NextDriveLog = Now + 3.f;
		UE_LOG(LogTemp, Log, TEXT("HuntDrive %s at %s speed %.0f stamina %.2f tree %d bush %d pin %d"), *Me->GetClass()->GetName(), *Me->GetActorLocation().ToCompactString(), Me->GetVelocity().Size2D(), Me->Stamina,
			Cast<AAnimalCharacter>(Me) ? Cast<AAnimalCharacter>(Me)->bInTree : 0, Cast<AAnimalCharacter>(Me) ? Cast<AAnimalCharacter>(Me)->bBush : 0, Cast<AAnimalCharacter>(Me) ? Cast<AAnimalCharacter>(Me)->Pin : 0);
	}
}
