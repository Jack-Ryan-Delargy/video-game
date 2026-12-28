#include "DeerCharacter.h"
#include "ForestWorld.h"
#include "HuntGame.h"
#include "HuntGameMode.h"
#include "HuntState.h"
#include "LowPoly.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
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

	// The body is longer than the capsule, so darts test against this box as well.
	HitBox = CreateDefaultSubobject<UBoxComponent>("HitBox");
	HitBox->SetupAttachment(GetMesh());
	HitBox->SetRelativeLocation(FVector(12, 0, 105));
	HitBox->SetBoxExtent(FVector(80, 26, 42));
	HitBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	HitBox->SetCollisionObjectType(ECC_WorldDynamic);
	HitBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	HitBox->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);

	Arm = CreateDefaultSubobject<USpringArmComponent>("Arm");
	Arm->SetupAttachment(GetCapsuleComponent());
	Arm->TargetArmLength = 430.f;
	Arm->TargetOffset = FVector(0, 0, 95);
	Arm->bUsePawnControlRotation = true;
	Arm->bEnableCameraLag = true;
	Arm->CameraLagSpeed = 14.f;
	Camera = CreateDefaultSubobject<UCameraComponent>("Camera");
	Camera->SetupAttachment(Arm);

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
}

float ADeerCharacter::SpeedFor(bool bSprint, bool bSneak) const
{
	const float Base = bSneak ? 200.f : bSprint ? 960.f : 480.f;
	return IsSlowed() ? Base * .5f : Base;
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
	if (Speed < 260.f && !IsSlowed()) return;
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
	const float Speed = GetVelocity().Size2D();
	const bool bAir = GetCharacterMovement()->IsFalling();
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
	HitBox->SetRelativeLocation(FVector(12, 0, 105 - CrouchBlend * 44.f - SleepBlend * 60.f));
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
	Neck->SetRelativeRotation(FRotator(-Rock * .7f - Run * 24.f - CrouchBlend * 48.f - SleepBlend * 50.f, Look, 0));
	Head->SetRelativeRotation(FRotator(Run * 18.f + CrouchBlend * 44.f + FMath::Sin(EarTimer * 1.3f) * 3.f, Look, 0));
	Tail->SetRelativeRotation(FRotator(Run * -55.f + FMath::Sin(EarTimer * 9.f) * 6.f * (1.f - Run), 0, 0));
}
