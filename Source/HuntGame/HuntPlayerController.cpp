#include "HuntPlayerController.h"
#include "HuntGame.h"
#include "AnimalCharacter.h"
#include "WildWorld.h"
#include "HunterCharacter.h"
#include "HuntGameMode.h"
#include "HideShow.h"
#include "Components/InputComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/ConfigCacheIni.h"

static float& Turnspeed()
{
	static float Value = [] { float V = 1.f; GConfig->GetFloat(TEXT("HuntGame"), TEXT("Sensitivity"), V, GGameUserSettingsIni); return FMath::Clamp(V, AHuntPlayerController::MinSensitivity, AHuntPlayerController::MaxSensitivity); }();
	return Value;
}

float AHuntPlayerController::Sensitivity() { return Turnspeed(); }

void AHuntPlayerController::SetSensitivity(float Value)
{
	Turnspeed() = FMath::Clamp(FMath::RoundToFloat(Value * 20.f) / 20.f, MinSensitivity, MaxSensitivity);
	GConfig->SetFloat(TEXT("HuntGame"), TEXT("Sensitivity"), Turnspeed(), GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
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

void AHuntPlayerController::TurnTime(int32 Index)
{
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	if (GM && IsLocalController() && (bAskLeave || GS->Phase == EHuntPhase::Lobby)) GM->NextTime(ETimes(Index));
}

void AHuntPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController()) return;
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
	bAskLeave = FParse::Param(FCommandLine::Get(), TEXT("HuntPause"));   // for test pictures
}

void AHuntPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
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
	InputComponent->BindKey(EKeys::Seven, IE_Pressed, this, &AHuntPlayerController::TimeKey<0>);
	InputComponent->BindKey(EKeys::Eight, IE_Pressed, this, &AHuntPlayerController::TimeKey<1>);
	InputComponent->BindKey(EKeys::Nine, IE_Pressed, this, &AHuntPlayerController::TimeKey<2>);
	InputComponent->BindKey(EKeys::Zero, IE_Pressed, this, &AHuntPlayerController::TimeKey<3>);
	InputComponent->BindAction("Scores", IE_Pressed, this, &AHuntPlayerController::ScoresOn);
	InputComponent->BindAction("Scores", IE_Released, this, &AHuntPlayerController::ScoresOff);
	InputComponent->BindAction("Jump", IE_Pressed, this, &AHuntPlayerController::NextWatched).bConsumeInput = false;
}

void AHuntPlayerController::Start()
{
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	if (GM && IsLocalController()) GM->StartRound();
}

void AHuntPlayerController::ToggleBots() { if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) GM->ToggleBots(); }
void AHuntPlayerController::NextMap() { AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>(); if (GM && IsLocalController()) GM->NextMap(); }
void AHuntPlayerController::SwitchTeam() { ServerSwitchTeam(); }

void AHuntPlayerController::ServerSwitchTeam_Implementation()
{
	if (AHuntPlayerState* P = GetPlayerState<AHuntPlayerState>())
		P->Wish = P->Wish == EHuntTeam::None ? EHuntTeam::Hunters : P->Wish == EHuntTeam::Hunters ? EHuntTeam::Animals : EHuntTeam::None;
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
	const AHuntGameState* Game = GetWorld()->GetGameState<AHuntGameState>();
	const bool bWait = Cast<AHunterCharacter>(GetPawn()) && Game && Game->Phase == EHuntPhase::Hide;
	if (bWait && !Show) Show = GetWorld()->SpawnActor<AHideShow>(FVector(0, 0, 60000), FRotator(0, -90.f, 0));
	if (!bWait && Show) { Show->Destroy(); Show = nullptr; }
	if (GetPawn())
	{
		Watching = nullptr;
		AActor* See = bWait && Show ? static_cast<AActor*>(Show) : GetPawn();
		if (GetViewTarget() != See) SetViewTarget(See);
		static const bool bDrive = FParse::Param(FCommandLine::Get(), TEXT("HuntDrive"));
		if (bDrive) TestDrive(Dt);
		return;
	}
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	AActor* Target = nullptr;
	if (GS && GS->Phase != EHuntPhase::Lobby)
	{
		TArray<AActor*> Choices;
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) if (!It->IsHeld() && !It->bDecoy) Choices.Add(*It);
		if (Choices.Num()) Target = Watching && Choices.Contains(Watching) && WatchIndex == 0 ? Watching.Get() : Choices[(Choices.IndexOfByKey(Watching) + 1) % Choices.Num()];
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
	if (!Target || bPot) Target = AWildWorld::Get(this);
	if (Target && GetViewTarget() != Target) SetViewTarget(Target);
}

void AHuntPlayerController::TestDrive(float Dt)
{
	AHuntCharacter* Me = Cast<AHuntCharacter>(GetPawn());
	if (!Me) return;
	const float Now = GetWorld()->GetTimeSeconds();
	static const bool bShop = FParse::Param(FCommandLine::Get(), TEXT("HuntShop"));   // buys everything in turn
	if (bShop && FMath::Fmod(Now, 6.f) < Dt) ServerBuy(int32(Now / 6.f) % WareCount);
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
			if (FVector::Dist(Last, D->GetActorLocation()) > 260.f) UE_LOG(LogHunt, Log, TEXT("Fly: jerked %d cm in one frame"), FMath::RoundToInt(FVector::Dist(Last, D->GetActorLocation())));
			Last = D->GetActorLocation();
			if (Now > NextDriveLog) { NextDriveLog = Now + .4f; UE_LOG(LogHunt, Log, TEXT("Fly: up %d, speed %d, left %.1f"), FMath::RoundToInt(Last.Z - AWildWorld::Height(Last.X, Last.Y)), FMath::RoundToInt(D->GetVelocity().Size2D()), D->GlideLeft); }
			return;
		}
		if (FMath::Fmod(Now, 5.f) < Dt) D->Taunt();
		if (FMath::Fmod(Now, 4.f) < Dt) D->DoTrick();
		if (FMath::Fmod(Now, 2.3f) < Dt) D->Headbutt();
		if (D->IsTangled()) D->Jump();
	}
	if (Now > NextDriveLog)
	{
		NextDriveLog = Now + 3.f;
		UE_LOG(LogTemp, Log, TEXT("HuntDrive %s at %s speed %.0f stamina %.2f tree %d bush %d pin %d"), *Me->GetClass()->GetName(), *Me->GetActorLocation().ToCompactString(), Me->GetVelocity().Size2D(), Me->Stamina,
			Cast<AAnimalCharacter>(Me) ? Cast<AAnimalCharacter>(Me)->bInTree : 0, Cast<AAnimalCharacter>(Me) ? Cast<AAnimalCharacter>(Me)->bBush : 0, Cast<AAnimalCharacter>(Me) ? Cast<AAnimalCharacter>(Me)->Pin : 0);
	}
}
