#include "HuntPlayerController.h"
#include "DeerCharacter.h"
#include "ForestWorld.h"
#include "HunterCharacter.h"
#include "HuntGameMode.h"
#include "Components/InputComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void AHuntPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController()) return;
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
}

void AHuntPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindAction("Start", IE_Pressed, this, &AHuntPlayerController::Start);
	InputComponent->BindAction("SwitchTeam", IE_Pressed, this, &AHuntPlayerController::SwitchTeam);
	InputComponent->BindAction("ToggleBots", IE_Pressed, this, &AHuntPlayerController::ToggleBots);
	InputComponent->BindAction("Leave", IE_Pressed, this, &AHuntPlayerController::Leave);
	InputComponent->BindAction("ConfirmLeave", IE_Pressed, this, &AHuntPlayerController::ConfirmLeave);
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
void AHuntPlayerController::SwitchTeam() { ServerSwitchTeam(); }

void AHuntPlayerController::ServerSwitchTeam_Implementation()
{
	if (AHuntPlayerState* P = GetPlayerState<AHuntPlayerState>())
		P->Wish = P->Wish == EHuntTeam::None ? EHuntTeam::Hunters : P->Wish == EHuntTeam::Hunters ? EHuntTeam::Animals : EHuntTeam::None;
}

void AHuntPlayerController::ConfirmLeave()
{
	if (bAskLeave) UGameplayStatics::OpenLevel(this, "/Game/Maps/MainMenu");
}

void AHuntPlayerController::PlayerTick(float Dt)
{
	Super::PlayerTick(Dt);
	if (GetPawn())
	{
		Watching = nullptr;
		if (GetViewTarget() != GetPawn()) SetViewTarget(GetPawn());
		static const bool bDrive = FParse::Param(FCommandLine::Get(), TEXT("HuntDrive"));
		if (bDrive) TestDrive(Dt);
		return;
	}
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	AActor* Target = nullptr;
	if (GS && GS->Phase != EHuntPhase::Lobby)
	{
		TArray<AActor*> Choices;
		for (TActorIterator<ADeerCharacter> It(GetWorld()); It; ++It) if (It->State != EAnimalState::Caged) Choices.Add(*It);
		if (Choices.Num()) Target = Watching && Choices.Contains(Watching) && WatchIndex == 0 ? Watching.Get() : Choices[(Choices.IndexOfByKey(Watching) + 1) % Choices.Num()];
		WatchIndex = 0;
	}
	Watching = Target;
	if (!Target) Target = AForestWorld::Get(this);
	if (Target && GetViewTarget() != Target) SetViewTarget(Target);
}

void AHuntPlayerController::TestDrive(float Dt)
{
	AHuntCharacter* Me = Cast<AHuntCharacter>(GetPawn());
	if (!Me) return;
	const float Now = GetWorld()->GetTimeSeconds();
	AddYawInput(FMath::Sin(Now * .8f) * Dt * 20.f);
	Me->AddMovementInput(FRotator(0, GetControlRotation().Yaw, 0).Vector());
	Me->SetSprint(true);
	if (FMath::Fmod(Now, 3.f) < Dt) Me->Jump(); else if (FMath::Fmod(Now, 3.f) > .5f) Me->StopJumping();
	if (AHunterCharacter* H = Cast<AHunterCharacter>(Me)) H->Fire();
	if (Now > NextDriveLog)
	{
		NextDriveLog = Now + 3.f;
		UE_LOG(LogTemp, Log, TEXT("HuntDrive %s at %s speed %.0f stamina %.2f"), *Me->GetClass()->GetName(), *Me->GetActorLocation().ToCompactString(), Me->GetVelocity().Size2D(), Me->Stamina);
	}
}
