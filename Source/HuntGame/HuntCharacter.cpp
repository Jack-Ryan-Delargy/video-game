#include "HuntCharacter.h"
#include "HuntLooks.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HuntGame.h"
#include "HuntState.h"
#include "AnimalCharacter.h"
#include "HuntPlayerController.h"
#include "LowPoly.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"

// ---- Movement ---------------------------------------------------------------

class FSavedMove_Hunt : public FSavedMove_Character
{
public:
	bool bSprint = false, bGlide = false;
	virtual void Clear() override { FSavedMove_Character::Clear(); bSprint = bGlide = false; }
	virtual uint8 GetCompressedFlags() const override { return FSavedMove_Character::GetCompressedFlags() | (bSprint ? FLAG_Custom_0 : 0) | (bGlide ? FLAG_Custom_1 : 0); }
	virtual bool CanCombineWith(const FSavedMovePtr& New, ACharacter* C, float MaxDelta) const override
	{
		const FSavedMove_Hunt* Next = static_cast<FSavedMove_Hunt*>(New.Get());
		return bSprint == Next->bSprint && bGlide == Next->bGlide && FSavedMove_Character::CanCombineWith(New, C, MaxDelta);
	}
	virtual void SetMoveFor(ACharacter* C, float Dt, FVector const& Accel, FNetworkPredictionData_Client_Character& Data) override
	{
		FSavedMove_Character::SetMoveFor(C, Dt, Accel, Data);
		bSprint = CastChecked<UHuntMovement>(C->GetCharacterMovement())->bWantsSprint;
		bGlide = CastChecked<UHuntMovement>(C->GetCharacterMovement())->bWantsGlide;
	}
	virtual void PrepMoveFor(ACharacter* C) override
	{
		FSavedMove_Character::PrepMoveFor(C);
		CastChecked<UHuntMovement>(C->GetCharacterMovement())->bWantsSprint = bSprint;
		CastChecked<UHuntMovement>(C->GetCharacterMovement())->bWantsGlide = bGlide;
	}
};

class FPrediction_Hunt : public FNetworkPredictionData_Client_Character
{
public:
	FPrediction_Hunt(const UCharacterMovementComponent& M) : FNetworkPredictionData_Client_Character(M) {}
	virtual FSavedMovePtr AllocateNewMove() override { return FSavedMovePtr(new FSavedMove_Hunt()); }
};

FVector UHuntMovement::NewFallVelocity(const FVector& Before, const FVector& Gravity, float Dt) const
{
	FVector V = Super::NewFallVelocity(Before, Gravity, Dt);
	if (!bWantsGlide || (Cast<AHuntCharacter>(CharacterOwner) && CastChecked<AHuntCharacter>(CharacterOwner)->IsFrozen())) return V;   // asleep in the air: down it goes
	const AAnimalCharacter* Bird = bWantsGlide ? Cast<AAnimalCharacter>(CharacterOwner) : nullptr;
	if (Bird && Bird->Kind == EWild::Phoenix) V.Z = FMath::Min(FMath::Max(Before.Z, -500.) + 1700.f * Dt, 430.);   // up and away
	else V.Z = FMath::Max(V.Z, -double(GlideFall));
	return V;
}

float UHuntMovement::GetMaxSpeed() const
{
	const AHuntCharacter* C = Cast<AHuntCharacter>(CharacterOwner);
	if (bWantsGlide && IsFalling() && C && !C->IsFrozen()) return GlideSpeed;
	return C ? (C->IsFrozen() ? 0.f : C->SpeedFor(bWantsSprint, IsCrouching())) : Super::GetMaxSpeed();
}

bool UHuntMovement::DoJump(bool bReplayingMoves, float DeltaTime)
{
	if (!Super::DoJump(bReplayingMoves, DeltaTime)) return false;
	const AHuntCharacter* C = Cast<AHuntCharacter>(CharacterOwner);
	if (C && Velocity.SizeSquared2D() > 250.f * 250.f) Velocity += Velocity.GetSafeNormal2D() * C->LeapBoost();
	return true;
}

void UHuntMovement::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);
	bWantsSprint = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
	bWantsGlide = (Flags & FSavedMove_Character::FLAG_Custom_1) != 0;
}

FNetworkPredictionData_Client* UHuntMovement::GetPredictionData_Client() const
{
	if (!ClientPredictionData) const_cast<UHuntMovement*>(this)->ClientPredictionData = new FPrediction_Hunt(*this);
	return ClientPredictionData;
}

// ---- Character --------------------------------------------------------------

AHuntCharacter::AHuntCharacter(const FObjectInitializer& Init)
	: Super(Init.SetDefaultSubobjectClass<UHuntMovement>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;
	bAlwaysRelevant = true;
	AutoPossessAI = EAutoPossessAI::Disabled;
	UCharacterMovementComponent* M = GetCharacterMovement();
	M->NavAgentProps.bCanCrouch = true;
	M->bCanWalkOffLedgesWhenCrouching = true;
	M->AirControl = .25f;
	M->MaxAcceleration = 2600.f;
	M->BrakingDecelerationWalking = 2200.f;
	M->SetWalkableFloorAngle(52.f);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AHuntCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHuntCharacter, InteractProgress);
	DOREPLIFETIME(AHuntCharacter, Dress);
}

float AHuntCharacter::ServerNow() const
{
	const AGameStateBase* GS = GetWorld()->GetGameState();
	return GS ? GS->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

FString AHuntCharacter::PlayerLabel() const { return GetPlayerState() ? GetPlayerState()->GetPlayerName() : FString(TEXT("Someone")); }

bool AHuntCharacter::IsFrozen() const
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	static const bool bParade = FParse::Param(FCommandLine::Get(), TEXT("HuntParade"));   // a test of the animations
	return !bParade && GS && !GS->IsRoundRunning();
}

UStaticMeshComponent* AHuntCharacter::AddPart(FName Name, USceneComponent* Parent, const FVector& Where)
{
	// Several parts share a mesh (four legs), so the component name gets a number.
	UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("%s_%d"), *Name.ToString(), Parts.Num()));
	C->SetupAttachment(Parent);
	C->SetRelativeLocation(Where);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Parts.Emplace(C, Name);
	return C;
}

void AHuntCharacter::LoadParts()
{
	UHuntArt* Art = UHuntArt::Get(this);
	if (Art) for (const auto& P : Parts) 
	{
		const FName Name = HuntLooks::Dressed(P.Value, Dress);
		if (!P.Key->GetStaticMesh() || Name != P.Value || HuntLooks::Dressed(P.Value, 1) != P.Value) P.Key->SetStaticMesh(Art->Mesh(Name));   // a gun in the hand stays what it is
	}
}

void AHuntCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
	Input->BindAxis("Forward", this, &AHuntCharacter::MoveForward);
	Input->BindAxis("Right", this, &AHuntCharacter::MoveRight);
	Input->BindAxis("Turn", this, &AHuntCharacter::Turn);
	Input->BindAxis("LookUp", this, &AHuntCharacter::Look);
	Input->BindAction("Jump", IE_Pressed, this, &ACharacter::Jump);
	Input->BindAction("Jump", IE_Released, this, &ACharacter::StopJumping);
	Input->BindAction("Sprint", IE_Pressed, this, &AHuntCharacter::SprintOn);
	Input->BindAction("Sprint", IE_Released, this, &AHuntCharacter::SprintOff);
	Input->BindAction("Sneak", IE_Pressed, this, &AHuntCharacter::SneakOn);
	Input->BindAction("Sneak", IE_Released, this, &AHuntCharacter::SneakOff);
	Input->BindAction("Interact", IE_Pressed, this, &AHuntCharacter::InteractOn);
	Input->BindAction("Interact", IE_Released, this, &AHuntCharacter::InteractOff);
}

void AHuntCharacter::MoveForward(float V) { if (V) AddMovementInput(FRotator(0, GetControlRotation().Yaw, 0).Vector(), V); }
void AHuntCharacter::MoveRight(float V) { if (V) AddMovementInput(FRotator(0, GetControlRotation().Yaw + 90.f, 0).Vector(), V); }
void AHuntCharacter::Turn(float V) { AddControllerYawInput(V * LookScale * AHuntPlayerController::Sensitivity()); }
void AHuntCharacter::Look(float V) { AddControllerPitchInput(V * LookScale * AHuntPlayerController::Sensitivity()); }
void AHuntCharacter::SetSprint(bool bOn) { bSprintHeld = bOn; }

bool AHuntCharacter::CanJumpInternal_Implementation() const { return !IsFrozen() && Super::CanJumpInternal_Implementation(); }

void AHuntCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	if (IsLocallyControlled()) Stamina = FMath::Max(0.f, Stamina - .08f);
}

void AHuntCharacter::SetInteracting(bool bHeld)
{
	bInteracting = bHeld;
	if (!HasAuthority()) ServerSetInteracting(bHeld);
}

void AHuntCharacter::MulticastHit_Implementation(EBlow Blow, FVector_NetQuantize Where, FVector_NetQuantizeNormal Way, AHuntCharacter* By)
{
	struct FFeel { float Squash, Shake, Push, Hurt; const TCHAR* Sound; float Far, Pitch; };
	static const FFeel Feels[] = {{.5f, .45f, 5.f, .55f, TEXT("S_DartHit"), 4500.f, 1.f}, {.4f, .4f, 4.f, .45f, TEXT("S_DartHit"), 4500.f, 1.25f}, {1.f, .8f, 9.f, .9f, TEXT("S_Headshot"), 7000.f, 1.f},
		{.6f, .55f, 7.f, .6f, TEXT("S_Thump"), 3500.f, 1.2f}, {1.f, .8f, 11.f, .85f, TEXT("S_Thump"), 5000.f, .85f}, {1.15f, 1.f, 13.f, 1.f, TEXT("S_KnockOut"), 6000.f, 1.f}, {0, 0, 0, 0, nullptr, 0, 1}, {0, 0, 0, 0, nullptr, 0, 1}};
	const FFeel& F = Feels[int32(Blow)];
	const FVector Dir = FVector(Way);
	BlowAt = GetWorld()->GetTimeSeconds();
	BlowMuch = F.Squash;
	BlowWay = GetActorRotation().UnrotateVector(Dir.GetSafeNormal2D());
	HuntFeel::Burst(this, Where, Dir, Blow, FMath::Clamp(GetSimpleCollisionHalfHeight() / 75.f, .7f, 1.5f));
	UHuntArt* Art = UHuntArt::Get(this);
	if (Art && F.Sound) Art->PlayAt(this, F.Sound, Where, 1.f, F.Far, F.Pitch * FMath::FRandRange(.94f, 1.06f));
	AHuntCameraManager* View = HuntFeel::Mine(this);
	const bool bMine = IsLocallyControlled() && IsPlayerControlled();
	if (View && bMine)
	{
		const FVector Side = FRotator(0, GetControlRotation().Yaw, 0).UnrotateVector(Dir);
		View->Shake(F.Shake);
		View->Nudge(FRotator(-Side.X, Side.Y * .7f, Side.Y) * F.Push);
		View->HurtAt = BlowAt;
		View->HurtMuch = F.Hurt;
		View->HurtYaw = (-Dir).Rotation().Yaw;
	}
	else if (F.Shake > .7f) HuntFeel::ShakeAt(this, Where, 1500.f, F.Shake * .5f);
	if (By && By != this && By->IsLocallyControlled() && By->IsPlayerControlled())
	{
		By->LandedAt = BlowAt;
		By->bLandedHard = F.Squash >= 1.f;
		if (Art) Art->Play2D(this, "S_Marker", By->bLandedHard ? .8f : .5f);
		if (View && Blow >= EBlow::Knock) { View->Shake(F.Shake * .4f); View->Nudge(FRotator(-3.f, 0, 0)); }
	}
}

FVector AHuntCharacter::Squash() const
{
	const float T = GetWorld()->GetTimeSeconds() - BlowAt;
	if (T > .7f || T < 0.f) return FVector(1.f);
	const float V = BlowMuch * .34f * FMath::Exp(-T * 6.5f) * FMath::Cos(T * 26.f);
	return FVector(1.f + V * .6f, 1.f + V * .6f, 1.f - V);
}

FQuat AHuntCharacter::Flinch() const
{
	const float T = GetWorld()->GetTimeSeconds() - BlowAt;
	if (T > .6f || T < 0.f) return FQuat::Identity;
	const float V = BlowMuch * 26.f * FMath::Sin(FMath::Min(1.f, T / .6f) * PI) * FMath::Exp(-T * 3.f);
	return FRotator(-BlowWay.X * V, 0, BlowWay.Y * V).Quaternion();
}

void AHuntCharacter::ServerSetInteracting_Implementation(bool bHeld) { bInteracting = bHeld; }

void AHuntCharacter::Tick(float Dt)
{
	Super::Tick(Dt);
	const float Speed = GetVelocity().Size2D();
	if (IsLocallyControlled())
	{
		const bool bMoving = GetCharacterMovement()->GetCurrentAcceleration().SizeSquared2D() > 1.f && !IsFrozen();
		const bool bSprint = bSprintHeld && !bExhausted && bMoving && !bIsCrouched;
		HuntMove()->bWantsSprint = bSprint;
		Stamina = FMath::Clamp(Stamina + (bSprint ? -Dt / SprintSeconds() : Dt / (Speed < 50.f ? 6.f : 9.f)), 0.f, 1.f);
		if (Stamina <= 0.f) bExhausted = true; else if (Stamina > .3f) bExhausted = false;
	}
	if (HasAuthority())
	{
		AHuntCharacter* Target = bInteracting && !IsFrozen() ? FindInteractTarget() : nullptr;
		InteractProgress = Target || (bInteracting && !IsFrozen() && CanWorkHere()) ? InteractProgress + Dt / InteractSeconds() : 0.f;
		if (InteractProgress >= 1.f)
		{
			InteractProgress = 0.f;
			bInteracting = false;
			FinishInteract(Target);
		}
	}
	const FVector Now = GetActorLocation();
	const float Moved = FVector::Dist2D(Now, LastSpot);
	LastSpot = Now;
	if (Moved < 300.f && !GetCharacterMovement()->IsFalling())
	{
		const int32 Count = StepCount();   // in time with the feet
		if (Count != LastStep && Speed > 60.f) OnFootstep(Speed);
		LastStep = Count;
	}
}
