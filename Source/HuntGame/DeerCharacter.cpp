#include "DeerCharacter.h"
#include "ForestWorld.h"
#include "HuntGame.h"
#include "HunterCharacter.h"
#include "HuntGameMode.h"
#include "HuntState.h"
#include "LowPoly.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/SpringArmComponent.h"
#include "Net/UnrealNetwork.h"

ADeerCharacter::ADeerCharacter(const FObjectInitializer& Init) : Super(Init)
{
	GetCapsuleComponent()->InitCapsuleSize(42.f, 68.f);
	GetMesh()->SetRelativeLocation(FVector(0, 0, -68));
	UCharacterMovementComponent* M = GetCharacterMovement();
	M->SetCrouchedHalfHeight(43.f);
	M->JumpZVelocity = 640.f;
	M->GravityScale = 1.25f;
	M->bOrientRotationToMovement = true;
	M->RotationRate = FRotator(0, 420, 0);
	M->MaxStepHeight = 50.f;
	bUseControllerRotationYaw = false;

	Arm = CreateDefaultSubobject<USpringArmComponent>("Arm");
	Arm->SetupAttachment(GetCapsuleComponent());
	Arm->TargetArmLength = 430.f;
	Arm->TargetOffset = FVector(0, 0, 95);
	Arm->bUsePawnControlRotation = true;
	Arm->bEnableCameraLag = true;
	Arm->CameraLagSpeed = 14.f;
	Camera = CreateDefaultSubobject<UCameraComponent>("Camera");
	Camera->SetupAttachment(Arm);

	BushCostume = AddPart("Bush0", GetMesh(), FVector(0, 0, 38));
	BushCostume->SetVisibility(false);
	NetWrap = AddPart("NetWrap", GetMesh(), FVector::ZeroVector);
	NetWrap->SetVisibility(false);

	Rig = CreateDefaultSubobject<USceneComponent>("Rig");
	Rig->SetupAttachment(GetMesh());
	Body = AddPart("DeerBody", Rig, FVector(0, 0, 105));
	Neck = AddPart("DeerNeck", Body, FVector(52, 0, 12));
	Head = AddPart("DeerHead", Neck, FVector(30, 0, 48));
	Tail = AddPart("DeerTail", Body, FVector(-70, 0, 14));
	for (int32 i = 0; i < 4; ++i)
	{
		Thigh[i] = AddPart("DeerThigh", Body, FVector(i < 2 ? 42 : -42, i % 2 ? 14 : -14, -10));
		Shin[i] = AddPart("DeerShin", Thigh[i], FVector(0, 0, -48));
	}
}

void ADeerCharacter::BeginPlay() { Super::BeginPlay(); LoadParts(); }

void ADeerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADeerCharacter, State);
	DOREPLIFETIME(ADeerCharacter, SlowUntil);
	DOREPLIFETIME(ADeerCharacter, WakeAt);
	DOREPLIFETIME(ADeerCharacter, bInTree);
	DOREPLIFETIME(ADeerCharacter, ClimbFrom);
	DOREPLIFETIME(ADeerCharacter, Perch);
	DOREPLIFETIME(ADeerCharacter, ClimbStart);
	DOREPLIFETIME(ADeerCharacter, Trick);
	DOREPLIFETIME(ADeerCharacter, bBush);
	DOREPLIFETIME(ADeerCharacter, bDecoy);
	DOREPLIFETIME(ADeerCharacter, TrickReady);
	DOREPLIFETIME(ADeerCharacter, TangledUntil);
}

float ADeerCharacter::SpeedFor(bool bSprint, bool bSneak) const
{
	const float Base = bSneak ? 200.f : bBush ? 260.f : bSprint ? 960.f : 480.f;
	return IsSlowed() ? Base * .5f : Base;
}

void ADeerCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	Input->BindAction("Fire", IE_Pressed, this, &ADeerCharacter::Headbutt);
	Input->BindAction("Trick", IE_Pressed, this, &ADeerCharacter::DoTrick);
}

bool ADeerCharacter::DartTouches(const FVector& From, const FVector& To, float& Along) const
{
	Along = 2.f;
	const float Forgive = 4.f;   // a dart that brushes the fur counts
	auto Test = [&](const USceneComponent* Part, const FVector& A, const FVector& B, float Radius)
	{
		FVector OnDart, OnBody;
		const FTransform& T = Part->GetComponentTransform();
		FMath::SegmentDistToSegmentSafe(From, To, T.TransformPosition(A), T.TransformPosition(B), OnDart, OnBody);
		if (FVector::DistSquared(OnDart, OnBody) < FMath::Square(Radius + Forgive))
			Along = FMath::Min(Along, float(FVector::Dist(From, OnDart) / FMath::Max(1.f, FVector::Dist(From, To))));
	};
	Test(Body, FVector(-46, 0, 4), FVector(44, 0, 4), 27.f);
	Test(Neck, FVector(-6, 0, -14), FVector(30, 0, 50), 14.f);
	Test(Head, FVector(0, 0, 6), FVector(40, 0, -3), 11.f);
	for (int32 i = 0; i < 4; ++i)
	{
		Test(Thigh[i], FVector(0, 0, 0), FVector(0, 0, -50), 8.f);
		Test(Shin[i], FVector(0, 0, 0), FVector(0, 0, -45), 5.f);
	}
	if (bBush) Test(BushCostume, FVector(-20, 0, 45), FVector(20, 0, 45), 80.f);
	return Along <= 1.f;
}

// ---- Headbutt

void ADeerCharacter::Headbutt()
{
	if (!CanHeadbutt()) return;
	const float Yaw = GetControlRotation().Yaw;
	if (!HasAuthority())
	{
		NextButt = GetWorld()->GetTimeSeconds() + 1.6f;
		LaunchCharacter(FRotator(0, Yaw, 0).Vector() * 850.f + FVector(0, 0, 130), true, true);
	}
	ServerHeadbutt(Yaw);
}

void ADeerCharacter::ServerHeadbutt_Implementation(float Yaw)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (IsFrozen() || Now < NextButt - .15f) return;
	NextButt = Now + 1.6f;
	ButtUntil = Now + .4f;
	bBush = false;
	LaunchCharacter(FRotator(0, Yaw, 0).Vector() * 850.f + FVector(0, 0, 130), true, true);
	MulticastButt();
}

void ADeerCharacter::MulticastButt_Implementation()
{
	ButtBlend = 1.f;
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Leap", GetActorLocation(), .6f, 1800.f, .8f);
}

void ADeerCharacter::MulticastSound_Implementation(FName Sound, float Radius)
{
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, Sound, GetActorLocation(), 1.f, Radius);
}

// ---- Trees

bool ADeerCharacter::CanClimb() const
{
	FVector Trunk, Spot;
	const AForestWorld* F = AForestWorld::Get(this);
	return F && !IsFrozen() && !bBush && !bDecoy && !IsSlowed() && F->FindTree(GetActorLocation(), 190.f, Trunk, Spot);
}

void ADeerCharacter::Climb() { if (CanClimb()) ServerClimb(); }

void ADeerCharacter::ServerClimb_Implementation()
{
	FVector Trunk, Spot;
	if (!CanClimb() || !AForestWorld::Get(this)->FindTree(GetActorLocation(), 260.f, Trunk, Spot)) return;
	ClimbFrom = GetActorLocation();
	Perch = Spot;
	ClimbStart = ServerNow();
	bInTree = true;
	OnRep_InTree();
	NextRustle = GetWorld()->GetTimeSeconds() + 7.f;
	MulticastSound("S_Rustle", 2200.f);
}

void ADeerCharacter::OnRep_InTree()
{
	if (bIsCrouched) UnCrouch();
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(bInTree ? MOVE_None : MOVE_Falling);
}

void ADeerCharacter::Jump()
{
	if (bPicking) { bPicking = false; return; }
	if (State == EAnimalState::Free && IsTangled()) { ServerStruggle(); return; }
	if (bInTree) { ServerLeaveTree(GetControlRotation().Yaw); return; }
	Super::Jump();
}

void ADeerCharacter::LeapFrom(float Yaw) { LeaveTree(FRotator(0, Yaw, 0).Vector() * 700.f + FVector(0, 0, 330)); }
void ADeerCharacter::ServerLeaveTree_Implementation(float Yaw) { if (bInTree && ServerNow() - ClimbStart > 1.f) { LeapFrom(Yaw); bPouncing = true; } }

void ADeerCharacter::LeaveTree(const FVector& V)
{
	if (!bInTree) return;
	bInTree = false;
	OnRep_InTree();
	LaunchCharacter(V, true, true);
	MulticastSound("S_Rustle", 2500.f);
}

void ADeerCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	bPouncing = false;
}

// ---- Silly tricks

void ADeerCharacter::DoTrick()
{
	if (!IsFrozen() && !bDecoy && (bBush || TrickFraction() >= 1.f)) ServerTrick(GetControlRotation().Yaw);
}

void ADeerCharacter::ServerTrick_Implementation(float Yaw)
{
	if (IsFrozen()) return;
	if (bBush) { bBush = false; TrickReady = ServerNow() + TrickSeconds * .4f; return; }
	if (TrickFraction() < 1.f) return;
	const FVector Forward = FRotator(0, Yaw, 0).Vector();
	switch (Trick)
	{
	case EDeerTrick::Bush:
		bBush = true;
		MulticastSound("S_Rustle", 900.f);
		break;
	case EDeerTrick::Bounce:
		TrickReady = ServerNow() + TrickSeconds;
		LaunchCharacter(Forward * 900.f + FVector(0, 0, 1650), true, true);
		bPouncing = true;
		MulticastSound("S_Boing", 3500.f);
		break;
	case EDeerTrick::Decoy:
	{
		TrickReady = ServerNow() + TrickSeconds;
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		const FVector Side = Forward.RotateAngleAxis(FMath::RandBool() ? 60.f : -60.f, FVector::UpVector);
		if (ADeerCharacter* D = GetWorld()->SpawnActor<ADeerCharacter>(GetActorLocation() + Side * 130.f + FVector(0, 0, 15), Side.Rotation(), P))
		{
			D->bDecoy = true;
			D->DecoyYaw = Side.Rotation().Yaw;
			D->GetCharacterMovement()->bRunPhysicsWithNoController = true;
			D->SetLifeSpan(11.f);
		}
		MulticastSound("S_Boing", 1200.f);
		break;
	}
	}
}

void ADeerCharacter::ServerStruggle_Implementation()
{
	// About ten quick presses to get out.
	if (IsTangled()) TangledUntil -= .75f;
}

// ---- Lock picking

void ADeerCharacter::NewPin()
{
	PickZone = FMath::FRandRange(.2f, .8f);
	PickStart = GetWorld()->GetTimeSeconds();
}

void ADeerCharacter::InteractOn()
{
	if (IsFrozen() || bBush) return;
	if (bPicking)
	{
		if (FMath::Abs(PickMarker() - PickZone) <= PickWidth() * .5f)
		{
			if (UHuntArt* Art = UHuntArt::Get(this)) Art->Play2D(this, "S_Tick", .8f);
			if (++Pin >= Pins) { bPicking = false; ServerPickDone(); return; }
		}
		else
		{
			PickFlash = GetWorld()->GetTimeSeconds();
			Pin = FMath::Max(0, Pin - 1);
			ServerPickMiss();
		}
		NewPin();
	}
	else if (FindInteractTarget()) { bPicking = true; Pin = 0; NewPin(); }
	else Climb();
}

void ADeerCharacter::ServerPickMiss_Implementation()
{
	if (AHuntCharacter* Cage = FindInteractTarget())
	{
		MulticastSound("S_Clang", 9000.f);
		GetWorld()->GetGameState<AHuntGameState>()->Announce(TEXT("Clang! Someone is picking a lock at the camp"), NAME_None);
	}
}

void ADeerCharacter::ServerPickDone_Implementation()
{
	if (AHuntCharacter* Cage = IsFrozen() ? nullptr : FindInteractTarget()) FinishInteract(Cage);
}

/** Things only the host decides, checked every frame. */
void ADeerCharacter::ServerRules(float Dt)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (bDecoy)
	{
		// Run ahead in a wobbly line, turning away from anything in the way.
		FCollisionQueryParams Q(NAME_None, false, this);
		const FVector Dir = FRotator(0, DecoyYaw, 0).Vector(), P = GetActorLocation() + Dir * 420.f;
		if (GetWorld()->SweepTestByChannel(GetActorLocation() + FVector(0, 0, 40), AForestWorld::Ground(P.X, P.Y, 125), FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(45.f), Q)) DecoyYaw += 200.f * Dt;
		else DecoyYaw += FMath::Sin(Now * 1.7f) * 30.f * Dt;
		HuntMove()->bWantsSprint = true;
		AddMovementInput(Dir);
		return;
	}
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	if (!GM) return;
	if (Now < ButtUntil || (bPouncing && GetVelocity().Z < -200.f))
	{
		for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
		{
			const FVector To = It->GetActorLocation() - GetActorLocation();
			if (To.Size2D() > (bPouncing ? 170.f : 185.f) || FMath::Abs(To.Z) > 190.f) continue;
			if (!bPouncing && To.Size2D() > 70.f && (To.GetSafeNormal2D() | GetVelocity().GetSafeNormal2D()) < .2f) continue;
			GM->HitHunter(this, *It, bPouncing);
			ButtUntil = 0.f;
			bPouncing = false;
			break;
		}
	}
	if (bInTree)
	{
		const bool bFinal = GetWorld()->GetGameState<AHuntGameState>()->Phase == EHuntPhase::FinalPush;
		if (Now > NextRustle) { NextRustle = Now + 7.f; MulticastSound("S_Rustle", 1600.f); }
		if (ServerNow() - ClimbStart > (bFinal ? 10.f : 30.f))
		{
			LeaveTree(FVector(0, 0, 50));
			GetWorld()->GetGameState<AHuntGameState>()->Announce(TEXT("Crack! A branch broke under ") + PlayerLabel(), "S_Rustle");
		}
	}
}

AHuntCharacter* ADeerCharacter::FindInteractTarget() const
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	if (State != EAnimalState::Free || !GS || GS->Phase != EHuntPhase::Hunt) return nullptr;   // cages lock in the final push
	for (TActorIterator<ADeerCharacter> It(GetWorld()); It; ++It)
		if (It->State == EAnimalState::Caged && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 300.f) return *It;
	return nullptr;
}

void ADeerCharacter::FinishInteract(AHuntCharacter* Target)
{
	if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) GM->Rescue(this, CastChecked<ADeerCharacter>(Target));
}

void ADeerCharacter::OnFootstep(float Speed)
{
	if (Speed < 270.f && !IsSlowed()) return;
	const bool bRun = Speed > 620.f;
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Hoof", GetActorLocation(), IsLocallyControlled() ? .3f : bRun ? .9f : .4f, bRun ? 3500.f : 1200.f, FMath::FRandRange(.85f, 1.15f));
	// Only running, or bleeding tranquilizer, leaves something to follow.
	AForestWorld* Forest = AForestWorld::Get(this);
	if (!Forest) return;
	if (IsSlowed()) Forest->AddTrack(GetActorLocation(), GetActorRotation().Yaw, true);
	if (bRun) Forest->AddTrack(GetActorLocation(), GetActorRotation().Yaw, false);
}

void ADeerCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Leap", GetActorLocation(), .4f, 1500.f);
}

void ADeerCharacter::Tick(float Dt)
{
	Super::Tick(Dt);
	if (HasAuthority()) ServerRules(Dt);
	if (bInTree)
	{
		// Everyone works out the climb from the same start time: up the trunk first, then out along a branch.
		const float T = FMath::Clamp((ServerNow() - ClimbStart) / .9f, 0.f, 1.f);
		const FVector A = ClimbFrom, B = Perch;
		SetActorLocation(FVector(FMath::Lerp(A.X, B.X, T * T), FMath::Lerp(A.Y, B.Y, T * T), FMath::Lerp(A.Z, B.Z, FMath::Sqrt(T))));
	}
	if (bPicking && (IsFrozen() || GetVelocity().Size2D() > 260.f || !FindInteractTarget())) bPicking = false;
	Arm->TargetArmLength = FMath::FInterpTo(Arm->TargetArmLength, bInTree ? 900.f : 430.f, Dt, 4.f);   // see past the leaves
	BushCostume->SetVisibility(bBush);
	NetWrap->SetVisibility(State == EAnimalState::Free && IsTangled());
	for (UStaticMeshComponent* C : {Body.Get(), Neck.Get(), Head.Get(), Tail.Get()}) C->SetVisibility(!bBush);
	ButtBlend = FMath::FInterpTo(ButtBlend, 0.f, Dt, 6.f);
	const float Speed = GetVelocity().Size2D();
	const bool bAir = GetCharacterMovement()->IsFalling() || bInTree;
	CrouchBlend = FMath::FInterpTo(CrouchBlend, bIsCrouched ? 1.f : 0.f, Dt, 9.f);
	SleepBlend = FMath::FInterpTo(SleepBlend, State == EAnimalState::Asleep ? 1.f : 0.f, Dt, 5.f);
	SpeedBlend = FMath::FInterpTo(SpeedBlend, Speed, Dt, 9.f);
	AirBlend = FMath::FInterpTo(AirBlend, bAir ? 1.f : 0.f, Dt, 10.f);
	EarTimer += Dt;
	const float Run = FMath::Clamp((SpeedBlend - 480.f) / 380.f, 0.f, 1.f), Walk = FMath::Clamp(SpeedBlend / 300.f, 0.f, 1.f);
	Stride += Speed * Dt / FMath::Lerp(34.f, 72.f, Run);

	// Lie on the slope, and roll over when asleep.
	const FVector P = GetActorLocation();
	FRotator Tilt = FRotator::ZeroRotator;
	if (!bAir)
	{
		const FVector N = GetActorRotation().UnrotateVector(AForestWorld::GroundNormal(P.X, P.Y));
		Tilt = FRotator(FMath::RadiansToDegrees(FMath::Atan2(-N.X, N.Z)) * .8f, 0, 0);
	}
	Tilt.Roll = SleepBlend * 82.f;
	Rig->SetRelativeRotation(FMath::RInterpTo(Rig->GetRelativeRotation(), Tilt, Dt, 8.f));
	// The mesh is lifted while crouched so its feet stay on the ground.
	const float Bob = FMath::Sin(Stride * (Run > .5f ? 1.f : 2.f)) * FMath::Lerp(1.5f * Walk, 11.f, Run);
	Body->SetRelativeLocation(FVector(0, 0, 105 - CrouchBlend * 44.f + Bob - SleepBlend * 80.f));
	const float Rock = FMath::Sin(Stride + .9f) * 9.f * Run + AirBlend * FMath::Clamp(GetVelocity().Z / 25.f, -20.f, 20.f);
	Body->SetRelativeRotation(FRotator(Rock, 0, 0));

	for (int32 i = 0; i < 4; ++i)
	{
		const bool bFront = i < 2;
		const float WalkPhase = Stride + (bFront ? 0.f : PI * .5f) + (i % 2 ? PI : 0.f);         // four separate steps
		const float RunPhase = Stride + (bFront ? 0.f : PI * .9f) + (i % 2 ? .45f : 0.f);        // front pair, then back pair
		const float S = FMath::Lerp(FMath::Sin(WalkPhase) * 24.f * Walk, FMath::Sin(RunPhase) * 50.f, Run);
		const float Lift = FMath::Lerp(FMath::Max(0.f, FMath::Cos(WalkPhase)) * 34.f * Walk, FMath::Max(0.f, FMath::Cos(RunPhase)) * 70.f, Run);
		float Upper = S, Lower = bFront ? -Lift : Lift * -.6f;
		Upper = FMath::Lerp(Upper, bFront ? 58.f : -52.f, AirBlend);
		Lower = FMath::Lerp(Lower, bFront ? -75.f : -12.f, AirBlend);
		Upper += CrouchBlend * (bFront ? 55.f : 62.f);
		Lower -= CrouchBlend * (bFront ? 118.f : 122.f);
		Thigh[i]->SetRelativeRotation(FRotator(Upper, 0, 0));
		Shin[i]->SetRelativeRotation(FRotator(Lower, 0, 0));
	}
	const float Look = FMath::Sin(EarTimer * .7f) * 14.f * (1.f - Walk);
	Neck->SetRelativeRotation(FRotator(-Rock * .7f - Run * 24.f - CrouchBlend * 48.f - SleepBlend * 50.f - ButtBlend * 75.f, Look, 0));
	Head->SetRelativeRotation(FRotator(Run * 18.f + CrouchBlend * 44.f + FMath::Sin(EarTimer * 1.3f) * 3.f, Look, 0));
	Tail->SetRelativeRotation(FRotator(Run * -55.f + FMath::Sin(EarTimer * 9.f) * 6.f * (1.f - Run), 0, 0));
}
