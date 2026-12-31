#include "AnimalCharacter.h"
#include "WildWorld.h"
#include "WildBurrow.h"
#include "HuntGame.h"
#include "HunterCharacter.h"
#include "HuntGameMode.h"
#include "HuntKeys.h"
#include "HuntPlayerController.h"
#include "HuntItems.h"
#include "HuntEscape.h"
#include "HuntState.h"
#include "LowPoly.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/SpringArmComponent.h"
#include "Net/UnrealNetwork.h"

AAnimalCharacter::AAnimalCharacter(const FObjectInitializer& Init, EWild InKind) : Super(Init), Kind(InKind)
{
	const FSpecies& Sp = Species();
	GetCapsuleComponent()->InitCapsuleSize(Sp.Radius, Sp.Half);
	GetMesh()->SetRelativeLocation(FVector(0, 0, -Sp.Half));
	UCharacterMovementComponent* M = GetCharacterMovement();
	M->SetCrouchedHalfHeight(Sp.LowHalf);
	M->JumpZVelocity = Sp.Jump;
	M->GravityScale = 1.25f;
	M->bOrientRotationToMovement = true;
	M->RotationRate = FRotator(0, Sp.Turn, 0);
	M->MaxAcceleration = Sp.Accel;
	M->GroundFriction = Sp.Friction;
	M->AirControl = Sp.AirControl;
	M->SetWalkableFloorAngle(Sp.Slope);
	M->bMaintainHorizontalGroundVelocity = Sp.Slope < 60.f;   // a goat does not run faster up a cliff
	M->MaxStepHeight = FMath::Min(50.f, Sp.Half * .8f);
	bUseControllerRotationYaw = false;
	Trick = Kind == EWild::Forest ? ETrick::Bush : IsBeast() ? ETrick(int32(ETrick::Charge) + int32(Kind) - WildCount) : ETrick(int32(ETrick::DropKick) + int32(Kind) - 1);

	Arm = CreateDefaultSubobject<USpringArmComponent>("Arm");
	Arm->SetupAttachment(GetCapsuleComponent());
	Arm->TargetArmLength = 430.f;
	Arm->TargetOffset = FVector(0, 0, Sp.CameraUp);
	Arm->bUsePawnControlRotation = true;
	Arm->bEnableCameraLag = true;
	Arm->CameraLagSpeed = 14.f;
	Camera = CreateDefaultSubobject<UCameraComponent>("Camera");
	Camera->SetupAttachment(Arm);

	BushCostume = AddPart("Bush0", GetMesh(), FVector(0, 0, 38));
	BushCostume->SetVisibility(false);
	NetWrap = AddPart("NetWrap", GetMesh(), FVector::ZeroVector);
	NetWrap->SetRelativeScale3D(FVector(Sp.Half / 68.f));
	NetWrap->SetVisibility(false);
	if (Kind == EWild::Ruins)
	{
		Ice = AddPart("IceBlock", GetMesh(), FVector::ZeroVector);
		Ice->SetVisibility(false);
		Ice->SetCastShadow(false);
		for (int32 i = 0; i < 26; ++i)
		{
			Steam.Add(AddPart("Steam", GetMesh(), FVector::ZeroVector));
			Steam.Last()->SetVisibility(false);
			Steam.Last()->SetCastShadow(false);
		}
		Clouds.SetNum(Steam.Num());
	}
	if (Kind == EWild::Swamp)
	{
		Bubbles = AddPart("Bubbles", GetCapsuleComponent(), FVector::ZeroVector);
		Bubbles->SetVisibility(false);
	}

	if (Kind == EWild::Burrow)
	{
		Mound = AddPart("DirtMound", GetMesh(), FVector::ZeroVector);
		Mound->SetVisibility(false);
	}

	Rig = CreateDefaultSubobject<USceneComponent>("Rig");
	Rig->SetupAttachment(GetMesh());
	Rig->SetRelativeScale3D(FVector(Sp.Big));
	HeldGun = AddPart("Rifle", GetMesh(), FVector::ZeroVector);
	HeldGun->SetVisibility(false);
	for (const FBone& B : WildRig::Bones(Kind)) Limbs.Add(AddPart(B.Mesh, B.Parent < 0 ? Rig.Get() : static_cast<USceneComponent*>(Limbs[B.Parent].Get()), B.At));
	if (Kind == EWild::Ruins)
		for (int32 i = 0; i < 3; ++i)   // for when it gets too hot
		{
			UStaticMeshComponent* Flame = AddPart("Flame", Limbs[0], FVector(-46 - i * 7, (i - 1) * 15, 8 + (i == 1) * 8));
			Flame->SetCastShadow(false);
			Flame->SetVisibility(false);
			Flames.Add(Flame);
		}
	if (Kind == EWild::Forest)
	{
		Vest = AddPart("DeerVest", Limbs[0], FVector::ZeroVector);
		Hat = AddPart("DeerHat", Limbs[2], FVector::ZeroVector);
		Vest->SetVisibility(false);
		Hat->SetVisibility(false);
	}
}

UClass* AAnimalCharacter::ClassFor(EWild Kind)
{
	switch (Kind)
	{
	case EWild::Savanna: return AKangaroo::StaticClass();
	case EWild::Mountain: return AMountainGoat::StaticClass();
	case EWild::Swamp: return AOtter::StaticClass();
	case EWild::Jungle: return AMonkey::StaticClass();
	case EWild::Ruins: return ADragon::StaticClass();
	case EWild::Burrow: return AGroundhog::StaticClass();
	case EWild::Bear: return ABearBeast::StaticClass();
	case EWild::Lion: return ALionBeast::StaticClass();
	case EWild::Yeti: return AYetiBeast::StaticClass();
	case EWild::Gator: return AGatorBeast::StaticClass();
	case EWild::Gorilla: return AGorillaBeast::StaticClass();
	case EWild::Phoenix: return APhoenixBeast::StaticClass();
	case EWild::Badger: return ABadgerBeast::StaticClass();
	default: return AAnimalCharacter::StaticClass();
	}
}

FVector AAnimalCharacter::GetPawnViewLocation() const { return GetActorLocation() + FVector(0, 0, Species().Half * .7f + FloatUp); }

void AAnimalCharacter::BeginPlay() { Super::BeginPlay(); LoadParts(); }

void AAnimalCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAnimalCharacter, State);
	DOREPLIFETIME(AAnimalCharacter, SlowUntil);
	DOREPLIFETIME(AAnimalCharacter, LimpUntil);
	DOREPLIFETIME(AAnimalCharacter, Carrier);
	DOREPLIFETIME(AAnimalCharacter, CookedAt);
	DOREPLIFETIME(AAnimalCharacter, BoostUntil);
	DOREPLIFETIME(AAnimalCharacter, bMasterKey);
	DOREPLIFETIME(AAnimalCharacter, bDecoy);
	DOREPLIFETIME(AAnimalCharacter, YelpUntil);
	DOREPLIFETIME(AAnimalCharacter, YelpAt);
	DOREPLIFETIME(AAnimalCharacter, WakeAt);
	DOREPLIFETIME(AAnimalCharacter, bInTree);
	DOREPLIFETIME(AAnimalCharacter, ClimbFrom);
	DOREPLIFETIME(AAnimalCharacter, Perch);
	DOREPLIFETIME(AAnimalCharacter, ClimbStart);
	DOREPLIFETIME(AAnimalCharacter, ClimbSeconds);
	DOREPLIFETIME(AAnimalCharacter, bSwinging);
	DOREPLIFETIME(AAnimalCharacter, Swings);
	DOREPLIFETIME(AAnimalCharacter, ClimbAgainAt);
	DOREPLIFETIME(AAnimalCharacter, GunSlipsAt);
	DOREPLIFETIME(AAnimalCharacter, Trick);
	DOREPLIFETIME(AAnimalCharacter, bBush);
	DOREPLIFETIME(AAnimalCharacter, DressedUntil);
	DOREPLIFETIME(AAnimalCharacter, Gun);
	DOREPLIFETIME(AAnimalCharacter, TrickReady);
	DOREPLIFETIME(AAnimalCharacter, TangledUntil);
	DOREPLIFETIME(AAnimalCharacter, Heat);
	DOREPLIFETIME(AAnimalCharacter, DigUntil);
	DOREPLIFETIME(AAnimalCharacter, Cough);
	DOREPLIFETIME(AAnimalCharacter, DizzyUntil);
	DOREPLIFETIME(AAnimalCharacter, HoleUntil);
	DOREPLIFETIME(AAnimalCharacter, HoleReady);
	DOREPLIFETIME(AAnimalCharacter, HotUntil);
	DOREPLIFETIME(AAnimalCharacter, bStone);
	DOREPLIFETIME(AAnimalCharacter, Bolts);
	DOREPLIFETIME(AAnimalCharacter, ChanceEnds);
	DOREPLIFETIME(AAnimalCharacter, BeastEnds);
	DOREPLIFETIME(AAnimalCharacter, DartsLeft);
	DOREPLIFETIME(AAnimalCharacter, DartsAll);
	DOREPLIFETIME(AAnimalCharacter, ChargeUntil);
	DOREPLIFETIME(AAnimalCharacter, Prey);
	DOREPLIFETIME(AAnimalCharacter, PreyUntil);
	DOREPLIFETIME(AAnimalCharacter, Loot);
}

float AAnimalCharacter::SpeedFor(bool bSprint, bool bSneak) const
{
	const FSpecies& Sp = Species();
	float Base = bSneak ? Sp.Sneak : bBush ? 260.f : IsDressed() ? 230.f : bSprint ? Sp.Sprint : Sp.Walk;
	if (IsBeast())
	{
		if (IsSwimming()) Base = bSprint ? 1050.f : 760.f;
		if (IsCharging()) return 1450.f;
		if (IsDizzy()) return 190.f;
		return Prey ? Base * .85f : Base;
	}
	if (IsSwimming()) Base = bSneak ? 560.f : bSprint ? 1180.f : 720.f;
	if (Loot) Base *= .87f;   // it is heavy
	if (IsInLava()) Base *= .8f;
	if (IsDigging()) Base = 640.f;
	if (IsDizzy()) Base = FMath::Min(Base, 190.f);
	if (IsLimping()) Base = FMath::Min(Base, IsSwimming() ? 420.f : 235.f);
	else if (IsBoosted() && !bBush) Base *= 1.45f;
	return IsSlowed() ? Base * .5f : Base;
}

void AAnimalCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	Input->BindAction("Fire", IE_Pressed, this, &AAnimalCharacter::Headbutt);
	Input->BindAction("Trick", IE_Pressed, this, &AAnimalCharacter::DoTrick);
	Input->BindAction("Taunt", IE_Pressed, this, &AAnimalCharacter::Taunt);
}

bool AAnimalCharacter::DartTouches(const FVector& From, const FVector& To, float& Along, EZone* Zone) const
{
	Along = 2.f;
	const float Forgive = IsDiving() ? 10.f : 4.f, Big = Species().Big;   // a dart that brushes the fur counts; under water there are only bubbles to aim at
	auto Test = [&](const USceneComponent* Part, const FVector& A, const FVector& B, float Radius, EZone Where)
	{
		FVector OnDart, OnBody;
		const FTransform& T = Part->GetComponentTransform();
		FMath::SegmentDistToSegmentSafe(From, To, T.TransformPosition(A), T.TransformPosition(B), OnDart, OnBody);
		if (FVector::DistSquared(OnDart, OnBody) < FMath::Square(Radius * Big + Forgive))
		{
			const float Here = FVector::Dist(From, OnDart) / FMath::Max(1.f, FVector::Dist(From, To));
			if (Here >= Along) return;
			Along = Here;
			if (Zone) *Zone = Where;
		}
	};
	if (IsInHole()) return false;
	if (IsDigging()) { Test(GetMesh(), FVector(-34, 0, 12), FVector(24, 0, 16), 36.f, EZone::Body); return Along <= 1.f; }
	for (const WildRig::FTarget& T : WildRig::Targets(Kind)) Test(Limbs[T.Bone], T.A, T.B, T.Radius, IsDiving() ? EZone::Body : WildRig::Zone(Kind, T.Bone));
	if (bBush) Test(BushCostume, FVector(-20, 0, 45), FVector(20, 0, 45), 80.f, EZone::Body);
	return Along <= 1.f;
}

// ---- Quick shove

void AAnimalCharacter::Headbutt()
{
	if (Gun) { UseGun(); return; }
	if (!CanHeadbutt()) return;
	const float Yaw = GetControlRotation().Yaw;
	if (!HasAuthority())
	{
		NextButt = GetWorld()->GetTimeSeconds() + 1.6f;
		LaunchCharacter(FRotator(0, Yaw, 0).Vector() * 850.f + FVector(0, 0, 130), true, true);
	}
	ServerHeadbutt(Yaw);
}

void AAnimalCharacter::ServerHeadbutt_Implementation(float Yaw)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (IsFrozen() || IsDressed() || Gun || Now < NextButt - .15f) return;
	NextButt = Now + 1.6f;
	HitUntil = Now + .45f;
	HitYaw = Yaw;
	HitKind = IsBeast() ? EHit::Beast : EHit::Shove;
	bBush = false;
	LaunchCharacter(FRotator(0, Yaw, 0).Vector() * 850.f + FVector(0, 0, 130), true, true);
	MulticastAct(false);
}

void AAnimalCharacter::MulticastAct_Implementation(bool bTrick)
{
	(bTrick ? TrickBlend : ButtBlend) = 1.f;
	UHuntArt* Art = UHuntArt::Get(this);
	if (!Art) return;
	if (IsBeast()) { Art->PlayAt(this, bTrick ? Voice() : FName("S_Leap"), GetActorLocation(), 1.f, bTrick ? 7000.f : 3000.f, bTrick ? 1.f : .6f); return; }
	const FName Sound = !bTrick ? "S_Leap" : Trick == ETrick::DropKick ? "S_Boing" : Trick == ETrick::Ram ? "S_Bleat" : Trick == ETrick::Fish ? "S_Slap" : Trick == ETrick::Breath ? "S_Breath" : Trick == ETrick::Dig ? "S_Dig" : "S_Leap";
	Art->PlayAt(this, Sound, GetActorLocation(), bTrick ? 1.f : .6f, bTrick ? 3000.f : 1800.f, bTrick ? 1.f : .8f);
}

void AAnimalCharacter::MulticastSound_Implementation(FName Sound, float Radius)
{
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, Sound, GetActorLocation(), 1.f, Radius);
}

// ---- Trees

bool AAnimalCharacter::CanClimb() const
{
	FVector Trunk, Spot;
	const AWildWorld* F = AWildWorld::Get(this);
	return F && !Loot && (Kind == EWild::Forest || Kind == EWild::Jungle) && ServerNow() > ClimbAgainAt && !IsFrozen() && !bBush && !IsDressed() && !bDecoy && !IsHurt() && F->FindTree(GetActorLocation(), 190.f, Trunk, Spot);
}

void AAnimalCharacter::Climb() { if (CanClimb()) ServerClimb(); }

void AAnimalCharacter::ServerClimb_Implementation()
{
	FVector Trunk, Spot;
	if (!CanClimb() || !AWildWorld::Get(this)->FindTree(GetActorLocation(), 260.f, Trunk, Spot)) return;
	ClimbFrom = GetActorLocation();
	Perch = Spot;
	ClimbStart = ServerNow();
	ClimbSeconds = Kind == EWild::Jungle ? .65f : .9f;
	bSwinging = false;
	Swings = 0;
	bInTree = true;
	OnRep_InTree();
	NextRustle = GetWorld()->GetTimeSeconds() + 7.f;
	MulticastSound("S_Rustle", 2200.f);
}

void AAnimalCharacter::OnRep_InTree()
{
	if (bIsCrouched) UnCrouch();
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(bInTree ? MOVE_None : MOVE_Falling);
}

void AAnimalCharacter::Jump()
{
	if (bPicking) { bPicking = false; return; }
	if (State == EAnimalState::Free && IsTangled()) { ServerStruggle(); return; }
	if (bInTree)
	{
		if (Kind == EWild::Jungle) ServerSwing(GetControlRotation().Yaw); else ServerLeaveTree(GetControlRotation().Yaw);
		return;
	}
	if (IsDigging()) { DoTrick(); return; }
	bWings = true;
	Super::Jump();
}

void AAnimalCharacter::SneakOn()
{
	if (IsBeast()) return;   // too big to hide
	if (bInTree && Kind == EWild::Jungle) { ServerLeaveTree(GetControlRotation().Yaw); return; }   // let go
	if (IsSwimming() && Stamina < .15f) return;   // out of breath
	Super::SneakOn();
}

// ---- Swinging

bool AAnimalCharacter::FindSwing(float Yaw, FVector& Next) const
{
	const AWildWorld* W = AWildWorld::Get(this);
	return W && W->FindNextTree(GetActorLocation(), Yaw, 1500.f, Next);
}

bool AAnimalCharacter::CanSwing() const
{
	FVector Next;
	return Kind == EWild::Jungle && bInTree && Swings < MaxSwings && ServerNow() - ClimbStart > ClimbSeconds * .8f && FindSwing(GetControlRotation().Yaw, Next);
}

void AAnimalCharacter::ServerSwing_Implementation(float Yaw)
{
	if (!bInTree || !CanAct() || ServerNow() - ClimbStart < ClimbSeconds * .8f) return;
	FVector Next;
	if (Swings >= MaxSwings) ClimbAgainAt = ServerNow() + 4.f;
	if (Swings >= MaxSwings || !FindSwing(Yaw, Next)) { LeapFrom(Yaw); bPouncing = true; return; }
	ClimbFrom = GetActorLocation();
	Perch = Next;
	ClimbStart = ServerNow();
	ClimbSeconds = FMath::Clamp(FVector::Dist(ClimbFrom, Next) / 1050.f, .6f, 1.5f);
	bSwinging = true;
	++Swings;
	NextRustle = GetWorld()->GetTimeSeconds() + 7.f;
	ForceNetUpdate();
	MulticastSound("S_Rustle", 2600.f);
	MulticastSound("S_Leap", 2600.f);
}

/** Everyone works out the path from the same start time: up the trunk and out along a branch, or in an arc on a vine. */
void AAnimalCharacter::MoveInTree()
{
	const float T = FMath::Clamp((ServerNow() - ClimbStart) / ClimbSeconds, 0.f, 1.f);
	const FVector A = ClimbFrom, B = Perch;
	if (bSwinging)
	{
		const float Along = FMath::SmoothStep(0.f, 1.f, T) * .5f + T * .5f;
		FVector P = FMath::Lerp(A, B, Along);
		P.Z -= FMath::Sin(T * PI) * FMath::Min(260.f, FVector::Dist2D(A, B) * .2f);
		SetActorLocationAndRotation(P, FRotator(0, (B - A).Rotation().Yaw, 0));
	}
	else SetActorLocation(FVector(FMath::Lerp(A.X, B.X, T * T), FMath::Lerp(A.Y, B.Y, T * T), FMath::Lerp(A.Z, B.Z, FMath::Sqrt(T))));
}

void AAnimalCharacter::MoveLifted()
{
	if (IsLifted() != bWasLifted)
	{
		bWasLifted = IsLifted();
		if (bIsCrouched) UnCrouch();
		SetActorEnableCollision(!bWasLifted);
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->SetMovementMode(bWasLifted ? MOVE_None : MOVE_Falling);
		if (!bWasLifted) SetActorRotation(FRotator(0, GetActorRotation().Yaw, 0));
	}
	if (State == EAnimalState::Carried && Carrier)
	{
		const float Yaw = Carrier->GetActorRotation().Yaw;
		SetActorLocationAndRotation(Carrier->GetActorLocation() + FRotator(0, Yaw, 0).RotateVector(FVector(-24, 0, 72 + (Species().Half - 68.f) * .4f)), FRotator(0, Yaw + 90.f, FMath::Sin(Gait.Time * 7.f) * 6.f));
	}
	else if (const AWildWorld* W = State == EAnimalState::Cooking ? AWildWorld::Get(this) : nullptr)
	{
		// Sitting up in the soup, bobbing and turning, not at all happy about it.
		const float T = ServerNow();
		SetActorLocationAndRotation(W->PotSpot() + FVector(0, 0, 118 + Species().Half * .55f + 5.f * FMath::Sin(T * 3.1f)), FRotator(Kind == EWild::Jungle ? 34.f : Kind == EWild::Savanna ? 40.f : 58.f, T * 26.f, 0));
		if (GetWorld()->GetTimeSeconds() > NextBubble) { NextBubble = GetWorld()->GetTimeSeconds() + 1.3f; if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Pot", GetActorLocation(), .9f, 5000.f); }
	}
}

// ---- Water

float AAnimalCharacter::WaterDepth() const { const FVector P = GetActorLocation(); return AWildWorld::HasLava() && !IsInLava() ? 0.f : AWildWorld::Depth(P.X, P.Y); }

bool AAnimalCharacter::IsInLava() const { return Kind == EWild::Ruins && !bStone && AWildWorld::InLava(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight())); }

void AAnimalCharacter::SetStone(bool bOn)
{
	if (bStone == bOn) return;
	bStone = bOn;
	if (bOn && bIsCrouched) UnCrouch();
	if (bOn) GetCharacterMovement()->StopMovementImmediately();
	PassRocks();
	ForceNetUpdate();
}

void AAnimalCharacter::PassRocks()
{
	if (bStone) for (TActorIterator<AFrostRock> It(GetWorld()); It; ++It) GetCapsuleComponent()->IgnoreActorWhenMoving(*It, true);
	else if (bPassing) GetCapsuleComponent()->ClearMoveIgnoreActors();
	bPassing = bStone;
}

void AAnimalCharacter::LeapFrom(float Yaw) { LeaveTree(FRotator(0, Yaw, 0).Vector() * 700.f + FVector(0, 0, 330)); }
void AAnimalCharacter::ServerLeaveTree_Implementation(float Yaw) { if (bInTree && ServerNow() - ClimbStart > ClimbSeconds) { LeapFrom(Yaw); bPouncing = true; } }

void AAnimalCharacter::LeaveTree(const FVector& V)
{
	if (!bInTree) return;
	bInTree = false;
	OnRep_InTree();
	LaunchCharacter(V, true, true);
	MulticastSound("S_Rustle", 2500.f);
}

void AAnimalCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	bPouncing = false;
}

// ---- Silly tricks

/** The leap that starts a drop kick or a ram. */
void AAnimalCharacter::Spring(const FVector& Forward)
{
	if (Trick == ETrick::DropKick) LaunchCharacter(Forward * 1250.f + FVector(0, 0, 430), true, true);
	if (Trick == ETrick::Ram) LaunchCharacter(Forward * 1750.f + FVector(0, 0, 210), true, true);
}

void AAnimalCharacter::DoTrick()
{
	if (!CanAct() || (bInTree && Trick != ETrick::Poop) || IsDressed() || IsDiving() || (Trick == ETrick::Dig && (Gun || IsDizzy())) || (!bBush && !IsDigging() && !Prey && TrickFraction() < 1.f)) return;
	const FVector Aim = GetControlRotation().Vector();
	if (!HasAuthority()) { if (!IsBeast()) Spring(Aim.GetSafeNormal2D()); else if (!Prey) Lunge(Aim); }
	ServerTrick(Aim);
}

void AAnimalCharacter::ServerTrick_Implementation(FVector_NetQuantizeNormal Aim)
{
	if (!CanAct() || (bInTree && Trick != ETrick::Poop) || IsDressed() || IsDiving()) return;
	if (bBush) { bBush = false; TrickReady = ServerNow() + TrickSeconds() * .4f; return; }
	if (IsDigging()) { PopUp(); return; }
	if (IsBeast()) { if (Prey || TrickFraction() > .97f) BeastMove(Aim); return; }
	if (TrickFraction() < .97f || (Trick == ETrick::Dig && (Gun || IsDizzy()))) return;
	const FVector Forward = Aim.GetSafeNormal2D();
	const float Now = GetWorld()->GetTimeSeconds();
	HitYaw = Forward.Rotation().Yaw;
	static const bool bAlwaysWrong = FParse::Param(FCommandLine::Get(), TEXT("HuntCostume"));   // to test it
	if (Kind == EWild::Forest && (bAlwaysWrong || FMath::FRand() < .15f))
	{
		TrickReady = ServerNow() + TrickSeconds();
		DressedUntil = ServerNow() + DressedSeconds;
		GetWorld()->GetGameState<AHuntGameState>()->Announce(PlayerLabel() + TEXT(" put on the wrong costume!"), "S_Boing");
		return;
	}
	switch (Trick)
	{
	case ETrick::DropKick:
	case ETrick::Ram:
		TrickReady = ServerNow() + TrickSeconds();
		HitKind = Trick == ETrick::Ram ? EHit::Ram : EHit::DropKick;
		HitUntil = Now + .85f;
		Spring(Forward);
		MulticastAct(true);
		break;
	case ETrick::Fish:
		TrickReady = ServerNow() + TrickSeconds();
		HitKind = EHit::Fish;
		HitUntil = Now + .45f;
		LaunchCharacter(Forward * 500.f + FVector(0, 0, 120), true, true);
		MulticastAct(true);
		break;
	case ETrick::Poop:
	{
		TrickReady = ServerNow() + TrickSeconds();
		FActorSpawnParameters P;
		P.Owner = P.Instigator = this;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GetWorld()->SpawnActor<APoop>(GetActorLocation() + FVector(0, 0, 45) + Forward * 55.f, FVector(Aim).Rotation(), P);
		MulticastAct(true);
		break;
	}
	case ETrick::Breath:
	{
		TrickReady = ServerNow() + TrickSeconds();
		const FVector P = GetActorLocation() + Forward * 560.f;
		GetWorld()->SpawnActor<ASmoke>(AWildWorld::Surface(P.X, P.Y, 0.f), FRotator::ZeroRotator);
		if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>())
			for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
			{
				const FVector To = It->GetActorLocation() - GetActorLocation();
				if (To.Size() < 950.f && (To.GetSafeNormal2D() | Forward) > .6f) GM->Splat(this, *It);
			}
		MulticastAct(true);
		break;
	}
	case ETrick::Dig:
		TrickReady = ServerNow() + TrickSeconds();
		DigUntil = ServerNow() + DigSeconds;
		if (bIsCrouched) UnCrouch();
		MulticastAct(true);
		break;
	default: break;
	case ETrick::Bush:
		bBush = true;
		MulticastSound("S_Rustle", 900.f);
		break;
	case ETrick::Bounce:
		TrickReady = ServerNow() + TrickSeconds();
		LaunchCharacter(Forward * 900.f + FVector(0, 0, 1650), true, true);
		bPouncing = true;
		MulticastSound("S_Boing", 3500.f);
		break;
	}
}

// ---- Groundhogs

static float DigRest(const AActor* Me) { const AHuntGameState* GS = Me->GetWorld()->GetGameState<AHuntGameState>(); return GS ? GS->DigRest : 1.f; }

float AAnimalCharacter::TrickSeconds() const
{
	static const float All[] = {16, 16, 11, 9, 8, 5, 13, 14, 6, 9, 3.5f, 6, 6, 7, 8};
	return All[int32(Trick)] * (Trick == ETrick::Dig ? DigRest(this) : 1.f);
}

int32 AAnimalCharacter::HoleHere() const
{
	bool bUp;
	return Kind == EWild::Burrow && CanAct() && !bDecoy && !IsDigging() ? Burrow::NearHole(GetActorLocation(), 175.f, bUp) : -1;
}

void AAnimalCharacter::ServerHole_Implementation() { EnterHole(); }

void AAnimalCharacter::EnterHole()
{
	const int32 Hole = HoleHere();
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	if (Hole < 0 || !GS || ServerNow() < HoleReady || IsHurt() || IsDizzy()) return;
	if (GS->IsPlugged(Hole)) { MulticastSound("S_Bonk", 1500.f); return; }
	bool bUp;
	Burrow::NearHole(GetActorLocation(), 400.f, bUp);
	HoleOut = Burrow::HoleSpot(Hole, !bUp);
	bGoesUp = !bUp;
	if (bIsCrouched) UnCrouch();
	GetCharacterMovement()->StopMovementImmediately();
	HoleUntil = ServerNow() + HoleSeconds;
	HoleReady = HoleUntil + HoleRest * DigRest(this);
	bLeavesHole = true;
	MulticastSound("S_Dig", 2200.f);
	ForceNetUpdate();
}

void AAnimalCharacter::PopUp()
{
	DigUntil = 0.f;
	HitKind = EHit::PopUp;
	HitUntil = GetWorld()->GetTimeSeconds() + .2f;
	TrickReady = FMath::Max(TrickReady, ServerNow() + TrickSeconds() * .75f);
	LaunchCharacter(FVector(0, 0, 560), false, true);
	MulticastSound("S_PopUp", 3000.f);
	ForceNetUpdate();
}

void AAnimalCharacter::ServerStruggle_Implementation()
{
	// About ten quick presses to get out.
	if (IsTangled()) TangledUntil -= .75f;
}

// ---- A stolen dart gun

bool AAnimalCharacter::StealGun()
{
	if (Gun || bDecoy || IsBeast() || !CanAct() || bInTree || IsDiving()) return false;
	Gun = 2;
	NextGun = GetWorld()->GetTimeSeconds() + .4f;
	GunUntil = GetWorld()->GetTimeSeconds() + GunSeconds;
	GunSlipsAt = ServerNow() + GunSeconds;   // the hunters need it back at some point
	GetWorld()->GetGameState<AHuntGameState>()->Announce(PlayerLabel() + TEXT(" stole a dart gun!"), "S_Horn");
	return true;
}

void AAnimalCharacter::DropGun()
{
	if (!Gun) return;
	Gun = 0;
	ADroppedItem::Drop(GetWorld(), GetActorLocation(), EHuntItem::Rifle, false);
}

void AAnimalCharacter::Destroyed()
{
	// Whoever leaves in the middle of a round does not take the gun along.
	const AHuntGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHuntGameState>() : nullptr;
	if (HasAuthority() && Gun && GS && GS->IsRoundRunning()) DropGun();
	Super::Destroyed();
}

FRotator AAnimalCharacter::GunAim() const
{
	const float T = ServerNow();
	const FRotator Look = GetBaseAimRotation();
	return FRotator(FRotator::NormalizeAxis(Look.Pitch) + FMath::Sin(T * 2.7f) * 3.6f + FMath::Sin(T * 6.1f) * 1.4f, Look.Yaw + FMath::Sin(T * 2.1f) * 5.5f + FMath::Sin(T * 4.9f) * 2.f, 0);
}

/** The gun kicks far harder than an animal can hold on to. */
void AAnimalCharacter::Recoil(const FRotator& Aim) { LaunchCharacter(Aim.Vector().GetSafeNormal2D() * -1500.f + FVector(0, 0, 420), true, true); }

void AAnimalCharacter::UseGun()
{
	if (!CanUseGun()) return;
	const FRotator Aim = GunAim();
	if (!HasAuthority())
	{
		NextGun = GetWorld()->GetTimeSeconds() + .8f;
		if (Gun == 2 && !bInTree) Recoil(Aim);
	}
	ServerUseGun(Aim.Vector());
}

void AAnimalCharacter::TestThrow(const FVector& Aim) { Gun = 1; NextGun = 0.f; ServerUseGun(Aim); }

void AAnimalCharacter::ServerUseGun_Implementation(FVector_NetQuantizeNormal Aim)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (!Gun || !CanAct() || IsDiving() || Now < NextGun - .15f) return;
	NextGun = Now + .8f;
	bBush = false;
	const FRotator Way = FVector(Aim).Rotation();
	// From the middle of the player's view, so that only the wobble spoils the aim.
	const FTransform From(Way, GetActorLocation() + FVector(0, 0, Species().CameraUp * .75f + FloatUp));
	if (Gun == 2)
	{
		Gun = 1;
		if (ADart* Dart = GetWorld()->SpawnActorDeferred<ADart>(ADart::StaticClass(), From, this, this, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Dart->bWild = true;
			Dart->FinishSpawning(From);
		}
		if (bInTree) LeaveTree(FVector::ZeroVector);
		Recoil(Way);
		MulticastSound("S_Shot", 6500.f);
	}
	else
	{
		Gun = 0;
		FActorSpawnParameters P;
		P.Owner = P.Instigator = this;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GetWorld()->SpawnActor<AThrownGun>(From.GetLocation(), Way, P);
		MulticastSound("S_Leap", 2500.f);
	}
	ForceNetUpdate();
}

// ---- Taunt

void AAnimalCharacter::Taunt()
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (!CanAct() || IsDiving() || bBush || IsDressed() || Now < NextTaunt) return;
	NextTaunt = Now + 4.f;
	ServerTaunt();
}

void AAnimalCharacter::ServerTaunt_Implementation()
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (!CanAct() || IsDiving() || bBush || IsDressed() || Now < TauntEnds) return;
	if (AHuntPlayerState* P = GetPlayerState<AHuntPlayerState>()) ++P->Tally.Taunts;
	MulticastTaunt();
}

void AAnimalCharacter::MulticastTaunt_Implementation()
{
	TauntEnds = GetWorld()->GetTimeSeconds() + 2.2f;
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, Voice(), GetActorLocation(), 1.f, 9000.f, FMath::FRandRange(.92f, 1.1f));
}

void AAnimalCharacter::Yelp()
{
	YelpUntil = ServerNow() + YelpSeconds;
	YelpAt = GetActorLocation();
	MulticastYelp();
}

void AAnimalCharacter::MulticastYelp_Implementation()
{
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, Voice(), GetActorLocation(), 1.f, 9000.f, FMath::FRandRange(1.45f, 1.7f));
}

// ---- Lock picking

void AAnimalCharacter::NewPin()
{
	PickZone = FMath::FRandRange(.2f, .8f);
	PickStart = GetWorld()->GetTimeSeconds();
}

void AAnimalCharacter::InteractOn()
{
	if (IsFrozen() || bBush) return;
	if (IsBeast()) { if (Kind == EWild::Lion) Pounce(); else DoTrick(); return; }
	if (bPicking)
	{
		if (FMath::Abs(PickMarker() - PickZone) <= PickWidth() * .5f)
		{
			if (UHuntArt* Art = UHuntArt::Get(this)) Art->Play2D(this, "S_Tick", .8f);
			if (++Pin >= PinsNeeded()) { bPicking = false; ServerPickDone(); return; }
		}
		else
		{
			PickFlash = GetWorld()->GetTimeSeconds();
			Pin = FMath::Max(0, Pin - 1);
			ServerPickMiss();
		}
		NewPin();
	}
	else if (FindInteractTarget() || CanSabotage()) { bPicking = true; Pin = 0; NewPin(); }
	else if (!Loot && LootHere()) ServerLoot();
	else if (HoleHere() >= 0) ServerHole();
	else if (Loot) ServerLoot();
	else Climb();
}

AEscapePart* AAnimalCharacter::LootHere() const
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	if (!GS || !GS->IsRoundRunning() || GS->Escape != EEscape::Parts || !CanAct() || IsBeast() || bDecoy || bInTree || IsDigging() || IsDressed()) return nullptr;
	for (TActorIterator<AEscapePart> It(GetWorld()); It; ++It)
		if (It->IsFree() && FVector::Dist2D(It->Rest, GetActorLocation()) < AEscapePart::Reach) return *It;
	return nullptr;
}

void AAnimalCharacter::ServerLoot_Implementation() { TakeLoot(); }

void AAnimalCharacter::TakeLoot()
{
	if (Loot) { Loot->PutDown(GetActorLocation() + GetActorForwardVector() * 90.f); return; }
	AEscapePart* Part = LootHere();
	if (!Part) return;
	bBush = false;
	Loot = Part;
	Part->Carrier = this;
	Part->ForceNetUpdate();
	ForceNetUpdate();
	MulticastSound("S_Tick", 1500.f);
	UE_LOG(LogHunt, Log, TEXT("%s carries the %s"), *PlayerLabel(), AEscapePart::Name(Part->Sort));
}

void AAnimalCharacter::ServerPickMiss_Implementation()
{
	if (AHuntCharacter* Cage = FindInteractTarget())
	{
		MulticastSound("S_Clang", 9000.f);
		GetWorld()->GetGameState<AHuntGameState>()->Announce(CastChecked<AAnimalCharacter>(Cage)->State == EAnimalState::Cooking ? TEXT("Clang! Someone is at the cooking pot") : TEXT("Clang! Someone is picking a lock at the camp"), NAME_None);
	}
	else if (CanSabotage())
	{
		MulticastSound("S_Clang", 9000.f);
		GetWorld()->GetGameState<AHuntGameState>()->Announce(TEXT("Clang! Someone is messing with the cooking pot"), NAME_None);
	}
}

void AAnimalCharacter::ServerPickDone_Implementation()
{
	if (AHuntCharacter* Cage = IsFrozen() ? nullptr : FindInteractTarget()) { bMasterKey = false; FinishInteract(Cage); }
	else if (CanSabotage()) if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) GM->BreakPot(this);
}

int32 AAnimalCharacter::PinsNeeded() const
{
	const AAnimalCharacter* Friend = Cast<AAnimalCharacter>(FindInteractTarget());
	if (!Friend) return CanSabotage() ? 2 : Pins;
	return bMasterKey ? 1 : Pins;
}

bool AAnimalCharacter::CanSabotage() const
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	const AWildWorld* W = AWildWorld::Get(this);
	if (!GS || !W || (GS->Phase != EHuntPhase::Hunt && GS->Phase != EHuntPhase::FinalPush) || !CanAct() || bInTree || bDecoy || IsBeast() || ServerNow() < GS->PotFixedAt + AHuntGameState::PotRest) return false;
	if (FVector::Dist2D(W->PotSpot(), GetActorLocation()) > 330.f) return false;
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) if (It->State == EAnimalState::Cooking) return false;
	return true;
}

// ---- In the cage

bool AAnimalCharacter::CanLoosen() const
{
	return HasChance() && Bolts < BoltsAlone;
}

void AAnimalCharacter::NewMoves()
{
	Moves.Reset();
	for (int32 i = 0; i < 5 + Bolts; ++i) Moves.Add(uint8(FMath::RandRange(0, 3)));
	MoveAt = 0;
}

void AAnimalCharacter::PressMove(int32 Way)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (!Moves.IsValidIndex(MoveAt)) return;
	if (Moves[MoveAt] != Way)
	{
		MoveFlash = Now;
		NewMoves();
		ServerLoosen(false);
		return;
	}
	if (MoveAt == 0) MovesEnd = Now + MovesSeconds;
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->Play2D(this, "S_Tick", .8f);
	if (++MoveAt < Moves.Num()) return;
	Moves.Reset();
	MoveAt = 0;
	NextMoves = Now + 1.f;   // long enough for the host to answer
	ServerLoosen(true);
}

void AAnimalCharacter::TickLoosen()
{
	const AHuntPlayerController* PC = Cast<AHuntPlayerController>(GetController());
	const float Now = GetWorld()->GetTimeSeconds();
	if (!PC || !CanLoosen() || PC->bSpectate) { Moves.Reset(); return; }
	if (Now < NextMoves) return;
	if (!Moves.Num()) NewMoves();
	if (MoveAt > 0 && Now > MovesEnd) { MoveFlash = Now; NewMoves(); ServerLoosen(false); }
	for (int32 i = 0; i < 4; ++i) if (PC->WasInputKeyJustPressed(HuntKeys::Get(EAct(int32(EAct::Forward) + i)))) { PressMove(i); return; }
}

void AAnimalCharacter::ServerLoosen_Implementation(bool bGood)
{
	const float Now = GetWorld()->GetTimeSeconds();
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	if (!GM || !CanLoosen()) return;
	if (!bGood) { MulticastSound("S_Clang", 3500.f); return; }
	if (Now < LastBolt + .8f) return;
	LastBolt = Now;
	++Bolts;
	MulticastSound("S_Cage", 2500.f);
	if (Bolts >= BoltsAlone) GM->BreakOut(this);
	ForceNetUpdate();
}

// ---- Ice

void AAnimalCharacter::AnimateIce(float Dt)
{
	if (!Ice) return;
	const float Now = GetWorld()->GetTimeSeconds();
	const bool bIce = bStone && State == EAnimalState::Free;
	auto Puff = [&](float Size, float Up)
	{
		int32 Old = 0;
		for (int32 i = 1; i < Clouds.Num(); ++i) if (Clouds[i].Age / Clouds[i].Life > Clouds[Old].Age / Clouds[Old].Life) Old = i;
		FSteam& C = Clouds[Old];
		const FVector Way = FRotator(0, FMath::FRandRange(0.f, 360.f), 0).Vector();
		C.At = FVector(Way.X * IceSize.X * .5f, Way.Y * IceSize.Y * .5f, IceFrom + IceSize.Z * FMath::FRandRange(.25f, 1.f));
		C.Go = Way * FMath::FRandRange(25.f, 70.f) + FVector(0, 0, Up * FMath::FRandRange(.7f, 1.3f));
		C.Age = 0.f;
		C.Life = FMath::FRandRange(.9f, 1.6f);
		C.Size = Size * FMath::FRandRange(.7f, 1.3f);
	};
	if (bIce && !Ice->IsVisible())
	{
		// As big as the whole animal, with the wings and the tail.
		FBox Body(ForceInit);
		const FTransform ToMe = GetMesh()->GetComponentTransform().Inverse();
		for (const UStaticMeshComponent* L : Limbs) if (L->GetStaticMesh()) Body += L->GetStaticMesh()->GetBoundingBox().TransformBy(L->GetComponentTransform() * ToMe);
		IceSize = Body.GetSize() * .88f + FVector(34.f, 34.f, 34.f);
		IceFrom = -14.f;
		Ice->SetRelativeLocation(FVector(Body.GetCenter().X, Body.GetCenter().Y, 0));
		IceUntil = TangledUntil;
		IceShake = 1.f;
		IceMelt = 0.f;
		for (int32 i = 0; i < 12; ++i) Puff(.5f, 90.f);
	}
	if (bIce)
	{
		// Every push shakes the block and lets off steam.
		if (TangledUntil < IceUntil - .1f)
		{
			IceUntil = TangledUntil;
			IceShake = 1.f;
			for (int32 i = 0; i < 5; ++i) Puff(.62f, 230.f);
		}
		if (Now > NextSteam) { NextSteam = Now + .22f; Puff(.26f, 80.f); }
		IceShake = FMath::Max(0.f, IceShake - Dt * 3.f);
		IceMelt = FMath::FInterpTo(IceMelt, 1.f - FMath::Clamp((TangledUntil - ServerNow()) / AFrostRock::Seconds, 0.f, 1.f), Dt, 5.f);
		const float Rise = -SinkDown;
		Ice->SetRelativeLocation(FVector(Ice->GetRelativeLocation().X, Ice->GetRelativeLocation().Y, Rise + IceFrom));
		Ice->SetRelativeRotation(FRotator(FMath::Sin(Now * 47.f) * 2.6f * IceShake, 0, FMath::Cos(Now * 39.f) * 3.2f * IceShake));
		Ice->SetRelativeScale3D(IceSize / 100.f * (1.f - .07f * IceMelt));
	}
	else if (Ice->IsVisible())
	{
		for (int32 i = 0; i < Clouds.Num(); ++i) Puff(.6f, 170.f);
		if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Freeze", GetActorLocation(), 1.f, 5000.f, 1.5f);
	}
	Ice->SetVisibility(bIce);
	for (int32 i = 0; i < Clouds.Num(); ++i)
	{
		FSteam& C = Clouds[i];
		C.Age += Dt;
		const float T = C.Age / C.Life;
		Steam[i]->SetVisibility(T < 1.f);
		if (T >= 1.f) continue;
		C.At += C.Go * Dt;
		Steam[i]->SetRelativeLocation(C.At + FVector(0, 0, FMath::Max(0.f, -SinkDown)));
		Steam[i]->SetRelativeRotation(FRotator(0, i * 71.f + C.Age * 50.f, 0));
		Steam[i]->SetRelativeScale3D(FVector(FMath::Max(.01f, C.Size * FMath::Sin(FMath::Min(1.f, T * 1.02f + .12f) * PI))));
	}
}

// ---- Hits, and falling asleep in silly places

bool AAnimalCharacter::InBox(const AHunterCharacter* Hunter, const FBox& Box, float Yaw) const
{
	// The player saw the hunter where it was a moment ago, and in one frame a fast animal can jump right over somebody.
	const float Late = GetPlayerState() && !IsLocallyControlled() ? FMath::Clamp(GetPlayerState()->GetPingInMilliseconds() * .001f + .05f, .05f, .3f) : 0.f;
	const FVector Now = Hunter->GetActorLocation(), Then = Now - FVector(Hunter->GetVelocity().X, Hunter->GetVelocity().Y, 0) * Late;
	const FVector Me = GetActorLocation(), Before = FVector::DistSquared(HitFrom, Me) < FMath::Square(420.f) ? HitFrom : Me;
	const FRotator Way(0, Yaw, 0);
	const int32 Steps = FMath::Clamp(FMath::CeilToInt32(FVector::Dist(Before, Me) / 60.f), 1, 7);
	for (int32 i = 1; i <= Steps; ++i)
	{
		const FVector From = FMath::Lerp(Before, Me, float(i) / Steps);
		if (Box.IsInsideOrOn(Way.UnrotateVector(Now - From)) || (Late > 0.f && Box.IsInsideOrOn(Way.UnrotateVector(Then - From)))) return true;
	}
	return false;
}

void AAnimalCharacter::RollOff()
{
	const float Now = GetWorld()->GetTimeSeconds(), Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	if (State != EAnimalState::Asleep) { Rolls = 0; NextRoll = Now + .5f; return; }
	if (Now < NextRoll || bStone || AWildWorld::Kind == EWild::Burrow || (GetCharacterMovement()->IsFalling() && Now < NextRoll + 2.5f)) return;
	const FVector Me = GetActorLocation();
	const bool bLava = AWildWorld::HasLava() && AWildWorld::Depth(Me.X, Me.Y) > 6.f;
	if (bLava)
	{
		// On a bridge the wizards can walk up to it.
		if (Me.Z - Half > AWildWorld::WaterZ() + 12.f) for (const float X : AWildWorld::Bridges) if (FMath::Abs(Me.X - X) < 190.f) return;
	}
	else if (Me.Z - Half - AWildWorld::Height(Me.X, Me.Y) < 45.f) return;
	NextRoll = Now + 1.5f;
	const AWildWorld* W = AWildWorld::Get(this);
	const FVector Middle = bLava ? AWildWorld::OffLava(Me, 720.f) : Me;
	FVector Spot = Middle;
	bool bFound = false;
	const float First = GetActorRotation().Yaw + 90.f, Limit = AWildWorld::PlayHalfSize - 150.f;
	for (float R = bLava ? 0.f : 110.f; R < 1500.f && !bFound && W; R += 70.f) for (int32 i = 0; i < 12 && !bFound; ++i)
	{
		const FVector P = Middle + FRotator(0, First + i * 30.f, 0).Vector() * R;
		if (FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) > Limit || AWildWorld::GroundNormal(P.X, P.Y).Z < .72f || (AWildWorld::HasLava() && AWildWorld::Depth(P.X, P.Y) > 0.f)) continue;
		bFound = true;
		for (const FVector& O : W->Obstacles) if (FVector::DistSquared2D(P, FVector(O.X, O.Y, 0)) < FMath::Square(O.Z + Species().Radius + 25.f)) { bFound = false; break; }
		if (bFound) Spot = P;
	}
	if (!bFound) return;
	Spot = AWildWorld::Ground(Spot.X, Spot.Y, Half + 6.f);
	if (++Rolls > 2 || FVector::Dist2D(Spot, Me) > 1100.f) { TeleportTo(Spot, GetActorRotation(), false, true); return; }
	// A tumble that ends right there.
	const float G = FMath::Max(100.f, -GetCharacterMovement()->GetGravityZ()), T = FMath::Clamp(.55f + float(FVector::Dist2D(Spot, Me)) / 1100.f + float(FMath::Max(0., Me.Z - Spot.Z)) / 1800.f, .6f, 1.5f);
	const FVector To = Spot - Me;
	LaunchCharacter(FVector(To.X / T, To.Y / T, To.Z / T + .5f * G * T), true, true);
	MulticastSound("S_Leap", 1500.f);
}

/** Things only the host decides, checked every frame. */
void AAnimalCharacter::ServerRules(float Dt)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (bDecoy)
	{
		// Run ahead in a wobbly line, turning away from anything in the way.
		FCollisionQueryParams Q(NAME_None, false, this);
		const FVector Dir = FRotator(0, DecoyYaw, 0).Vector(), P = GetActorLocation() + Dir * 420.f;
		if (GetWorld()->SweepTestByChannel(GetActorLocation() + FVector(0, 0, 40), AWildWorld::Ground(P.X, P.Y, 125), FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(45.f), Q)) DecoyYaw += 200.f * Dt;
		else DecoyYaw += FMath::Sin(Now * 1.7f) * 30.f * Dt;
		HuntMove()->bWantsSprint = true;
		AddMovementInput(Dir);
		return;
	}
	static const bool bArmAll = FParse::Param(FCommandLine::Get(), TEXT("HuntArmed"));   // to test stolen guns
	if (bArmAll && !Gun && Now > GunUntil + 8.f && GetWorld()->GetGameState<AHuntGameState>()->Phase == EHuntPhase::Hunt) StealGun();
	if (Gun && Now > GunUntil && !bHeld)
	{
		GetWorld()->GetGameState<AHuntGameState>()->Announce(TEXT("The dart gun slipped out of the grip of ") + PlayerLabel(), "S_Tick");
		DropGun();
	}
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	if (!GM) return;
	if (IsBeast()) BeastRules(Dt);
	if (IsActorBeingDestroyed()) return;
	RollOff();
	if (State == EAnimalState::Carried)
	{
		if (!IsValid(Carrier) || Carrier->Carried != this) GM->LetGo(this, TEXT(" got away!"));
		return;
	}
	if (Kind == EWild::Ruins && (State == EAnimalState::Free || State == EAnimalState::Asleep))
	{
		if (bStone && (!AFrostRock::At(GetWorld(), GetActorLocation(), 200.f) || (State == EAnimalState::Free && !IsTangled())))
		{
			UE_LOG(LogHunt, Log, TEXT("%s is out of the rock, %.1f s left, rock %d, height %d"), *PlayerLabel(), TangledUntil - ServerNow(), AFrostRock::At(GetWorld(), GetActorLocation(), 200.f) != nullptr, FMath::RoundToInt32(GetActorLocation().Z));
			// Out of the rock with a jump, or back in the lava when the rock is gone.
			TangledUntil = 0.f;
			if (const AFrostRock* Rock = AFrostRock::At(GetWorld(), GetActorLocation(), 200.f))
			{
				FVector P = GetActorLocation();
				P.Z = Rock->GetActorLocation().Z + 24.f + Species().Half;
				SetActorLocation(P);
				LaunchCharacter(GetActorForwardVector() * 300.f + FVector(0, 0, 620), true, true);
				MulticastSound("S_Boing", 3500.f);
			}
			SetStone(false);
		}
		Heat = FMath::Clamp(Heat + (IsInLava() ? Dt / HeatSeconds : -Dt / CoolSeconds), 0.f, 1.f);
		if (Heat >= 1.f) GM->Overheat(this);
	}
	if (bLeavesHole && !IsInHole())
	{
		bLeavesHole = false;
		if (State == EAnimalState::Free)
		{
			TeleportTo(HoleOut + FVector(0, 0, Species().Half + 12.f), GetActorRotation(), false, true);
			LaunchCharacter(FVector(0, 0, 420), true, true);
			MulticastSound("S_PopUp", 1800.f);
		}
	}
	if (Kind == EWild::Burrow && !bDecoy)
	{
		// Under the ground there is no smoke, and running out of it helps at once.
		const bool bSmoke = State == EAnimalState::Free && !IsDigging() && !IsInHole() && !IsDizzy() && ATunnelSmoke::At(GetWorld(), GetActorLocation());
		Cough = State == EAnimalState::Free ? FMath::Max(0.f, Cough + (bSmoke ? Dt / CoughSeconds : -Dt / 2.f)) : 0.f;
		if (bSmoke && Now > NextCough)
		{
			NextCough = Now + .9f;
			YelpUntil = ServerNow() + 1.3f;   // everybody hears where it is
			YelpAt = GetActorLocation();
			MulticastSound("S_Cough", 4000.f);
		}
		if (Cough >= 1.f)
		{
			Cough = 0.f;
			DizzyUntil = ServerNow() + DizzySeconds;
			MulticastSound("S_PopUp", 3000.f);
			GetWorld()->GetGameState<AHuntGameState>()->Announce(PlayerLabel() + TEXT(" was smoked out!"), "S_Boing");
			ForceNetUpdate();
		}
	}
	if (Kind == EWild::Burrow && !bDecoy && (State == EAnimalState::Asleep || IsTangled() || (IsDizzy() && Burrow::IsSmall(GetActorLocation()))))
	{
		// Out of the small tunnels, or no hunter could ever pick it up.
		const FVector Here = GetActorLocation(), Out = Burrow::Open(Here, true) - Here;
		if (Out.Size2D() > 60.f)
		{
			const FVector P = Here + Out.GetSafeNormal2D() * FMath::Min(float(Out.Size2D()), (IsDizzy() ? 1100.f : 450.f) * Dt);
			SetActorLocation(AWildWorld::Ground(P.X, P.Y, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3.f));
		}
	}
	if (DigUntil > 0.f && !IsDigging()) { if (State == EAnimalState::Free && !IsTangled()) PopUp(); DigUntil = 0.f; }
	if (IsDigging())
	{
		if (IsTangled()) DigUntil = 0.f;
		AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
		for (int32 i = 0; i < Burrow::Walls && GS->WallsUntil.IsValidIndex(i); ++i)
		{
			const FVector P = FRotator(0, Burrow::Wall[i].Yaw, 0).UnrotateVector(GetActorLocation() - FVector(Burrow::Wall[i].At, 0));
			if (FMath::Abs(P.X) < 190.f && FMath::Abs(P.Y) < 340.f && !GS->IsWallOpen(i)) { GS->WallsUntil[i] = ServerNow() + AHuntGameState::WallSeconds; GS->ForceNetUpdate(); }
		}
	}
	const bool bFalling = bPouncing && GetVelocity().Z < -200.f;
	if (Now < HitUntil || bFalling)
	{
		const EHit Hit = Now < HitUntil ? HitKind : EHit::Above;
		// A box in front of the animal: how far ahead, and how far to each side.
		const float R = Species().Radius;
		const FVector2D Size = Hit == EHit::Above ? FVector2D(165, 165) : Hit == EHit::PopUp ? FVector2D(200, 200) : Hit == EHit::Fish ? FVector2D(290, 150) : Hit == EHit::Shove ? FVector2D(245, 125) : Hit == EHit::Beast ? FVector2D(185 + R, 100 + R) : FVector2D(255, 140);
		const bool bRound = Hit == EHit::Above || Hit == EHit::PopUp;   // no front or back
		const FBox Box(FVector(bRound ? -Size.X : -90.f, -Size.Y, Hit == EHit::Above ? -280.f : -200.f), FVector(Size.X, Size.Y, Hit == EHit::Above ? 80.f : 200.f));
		if (GetVelocity().SizeSquared2D() > FMath::Square(350.f)) HitYaw = GetVelocity().Rotation().Yaw;   // when it bumps into somebody it keeps the way it had
		for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
		{
			if (!InBox(*It, Box, HitYaw)) continue;
			GM->HitHunter(this, *It, Hit);
			if (IsCharging()) continue;   // nothing stops it
			HitUntil = 0.f;
			bPouncing = false;
			break;
		}
	}
	HitFrom = GetActorLocation();
	if (bInTree)
	{
		const bool bFinal = GetWorld()->GetGameState<AHuntGameState>()->Phase == EHuntPhase::FinalPush;
		if (Now > NextRustle) { NextRustle = Now + 7.f; MulticastSound("S_Rustle", 1600.f); }
		if (Swings >= MaxSwings && ServerNow() - ClimbStart > ClimbSeconds + 1.5f)
		{
			ClimbAgainAt = ServerNow() + 4.f;
			LeaveTree(FVector(0, 0, 50));
		}
		else if (ServerNow() - ClimbStart > (bFinal ? 10.f : 30.f))
		{
			LeaveTree(FVector(0, 0, 50));
			GetWorld()->GetGameState<AHuntGameState>()->Announce(TEXT("Crack! A branch broke under ") + PlayerLabel(), "S_Rustle");
		}
	}
}

AHuntCharacter* AAnimalCharacter::FindInteractTarget() const
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	if (State != EAnimalState::Free || IsBeast() || !GS || !GS->IsRoundRunning() || IsDigging() || IsInHole()) return nullptr;
	const bool bOpen = GS->Phase == EHuntPhase::Hunt;   // cages lock in the final push, but nobody can lock a pot
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		if (((It->State == EAnimalState::Caged && bOpen) || It->State == EAnimalState::Cooking) && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 300.f) return *It;
	return nullptr;
}

void AAnimalCharacter::FinishInteract(AHuntCharacter* Target)
{
	if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) GM->Rescue(this, CastChecked<AAnimalCharacter>(Target));
}

void AAnimalCharacter::OnFootstep(float Speed)
{
	AWildWorld* World = AWildWorld::Get(this);
	const bool bWet = World && WaterDepth() > 12.f;
	const bool bSnow = World && Kind == EWild::Mountain && World->Blizzard() < .4f;
	if (bSnow && Speed > 40.f) World->AddTrack(GetActorLocation(), GetActorRotation().Yaw, 0);   // snow shows even the slowest step
	if (IsHot() && World) World->AddTrack(GetActorLocation(), GetActorRotation().Yaw, 2);   // even when it walks
	if (IsDigging()) return;
	if (IsBeast())   // everybody hears it coming
	{
		if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, bWet ? "S_Splash" : "S_Hoof", GetActorLocation(), IsLocallyControlled() ? .5f : 1.f, 5500.f, FMath::FRandRange(.42f, .52f));
		if (!IsLocallyControlled()) HuntFeel::ShakeAt(this, GetActorLocation(), 1700.f, .28f);
		if (World && !bWet && Speed > 300.f) World->AddTrack(GetActorLocation(), GetActorRotation().Yaw, 0);
		return;
	}
	if (Speed < 270.f && !IsHurt()) return;
	if (bWet) { if (!IsDiving()) if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, Kind == EWild::Ruins ? "S_Sizzle" : "S_Splash", GetActorLocation(), IsLocallyControlled() ? .2f : .5f, 2200.f, FMath::FRandRange(.85f, 1.2f)); return; }
	const bool bRun = Speed > 620.f;
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Hoof", GetActorLocation(), IsLocallyControlled() ? .3f : bRun ? .9f : .4f, bRun ? 3500.f : 1200.f, FMath::FRandRange(.85f, 1.15f));
	// Only running, or bleeding tranquilizer, leaves something to follow.
	if (!World) return;
	if (IsHurt()) World->AddTrack(GetActorLocation(), GetActorRotation().Yaw, 1);
	if (bRun && Kind != EWild::Mountain) World->AddTrack(GetActorLocation(), GetActorRotation().Yaw, 0);
}

void AAnimalCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Leap", GetActorLocation(), .4f, 1500.f);
}

void AAnimalCharacter::Tick(float Dt)
{
	Super::Tick(Dt);
	if (HasAuthority()) ServerRules(Dt);
	if (IsCharging() && IsLocallyControlled()) AddMovementInput(FRotator(0, GetControlRotation().Yaw, 0).Vector());
	if ((Kind == EWild::Ruins || Kind == EWild::Phoenix) && IsLocallyControlled())
	{
		const bool bBird = Kind == EWild::Phoenix, bAir = GetCharacterMovement()->IsFalling(), bRested = bBird || WingsWait() <= 0.f;
		const bool bGlide = bWings && bAir && bRested && (bBird ? !IsDizzy() : GetVelocity().Z < 40.f) && GlideLeft > 0.f && CanAct() && !IsHurt();
		if (bGlide) { GlideLeft -= Dt; bGlided = true; }
		else if (!bAir && bGlided && !bBird)
		{
			bGlided = false;
			WingsRest = FMath::Lerp(WingsRestMost, WingsRestLeast, FMath::Clamp(GlideLeft / GlideSeconds, 0.f, 1.f));
			WingsReady = GetWorld()->GetTimeSeconds() + WingsRest;
		}
		else if (!bAir && bRested) GlideLeft = bBird ? FlySeconds : GlideSeconds;
		if (bGlide && !HuntMove()->bWantsGlide) UE_LOG(LogHunt, Log, TEXT("Gliding at height %d"), FMath::RoundToInt32(GetActorLocation().Z - AWildWorld::Height(GetActorLocation().X, GetActorLocation().Y)));
		HuntMove()->bWantsGlide = bGlide;
	}
	if (HasAuthority() && HuntMove()->bWantsGlide && !IsBeast()) bPouncing = true;   // folding the wings above a wizard hurts, but not the dragon
	if (bInTree) MoveInTree();
	MoveLifted();
	// With a gun in its grip an animal faces where its player looks, even when that means walking backwards.
	GetCharacterMovement()->bOrientRotationToMovement = !Gun;
	GetCharacterMovement()->bUseControllerDesiredRotation = Gun > 0;
	if (bPicking && (IsFrozen() || GetVelocity().Size2D() > 260.f || (!FindInteractTarget() && !CanSabotage()))) bPicking = false;
	if (IsLocallyControlled()) TickLoosen();
	if (IsLocallyControlled() && IsDiving())
	{
		// Holding its breath.
		Stamina = FMath::Max(0.f, Stamina - Dt * .24f);
		if (Stamina <= 0.f) UnCrouch();
	}
	Animate(Dt);
}

void AAnimalCharacter::Animate(float Dt)
{
	const FSpecies& Sp = Species();
	auto Ease = [Dt](float& V, float To, float Speed) { V = FMath::FInterpTo(V, To, Dt, Speed); };
	const bool bSwim = !IsLifted() && IsSwimming() && !GetCharacterMovement()->IsFalling(), bDive = IsDiving();
	Ease(FloatUp, bSwim ? FMath::Max(0.f, WaterDepth() - (bDive ? 95.f : 40.f)) : 0.f, 7.f);
	if (Kind != EWild::Burrow) Arm->TargetArmLength = FMath::FInterpTo(Arm->TargetArmLength, bInTree ? (Kind == EWild::Jungle ? 700.f : 900.f) : IsBeast() ? 660.f : 430.f, Dt, 4.f);   // see past the leaves
	Arm->TargetOffset.Z = Sp.CameraUp + (bSwim ? FMath::Max(0.f, WaterDepth() - 20.f) : FloatUp);
	BushCostume->SetVisibility(bBush);
	const bool bDressed = bHeld ? Gait.Upright > .5f : IsDressed();
	if (Vest) { Vest->SetVisibility(bDressed); Hat->SetVisibility(bDressed); }
	GunKick = FMath::FInterpTo(GunKick, Gun == 2 ? 1.f : 0.f, Dt, 6.f);
	HeldGun->SetVisibility(Gun > 0 && !bDive);
	if (Gun)
	{
		HeldGun->SetWorldRotation(GunAim() + FRotator(Gun == 1 ? GunKick * 60.f : 0.f, 0, 0));
		HeldGun->SetWorldLocation(Limbs[0]->GetComponentLocation() + GetActorRotation().RotateVector(FVector(Sp.Radius * .8f, Sp.Radius * .8f, 4.f)));
	}
	NetWrap->SetVisibility(State == EAnimalState::Free && IsTangled() && !bStone);
	if (bStone || bPassing) PassRocks();
	const AFrostRock* Rock = bStone ? AFrostRock::At(GetWorld(), GetActorLocation(), 200.f) : nullptr;
	// Frozen: the whole animal is in the block, so it stands on top of the rock.
	Ease(SinkDown, Rock ? -FMath::Clamp(float(Rock->GetActorLocation().Z) + 14.f - float(GetActorLocation().Z) + GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), 0.f, 170.f) : bStone ? SinkDown : IsInLava() && !GetCharacterMovement()->IsFalling() ? 14.f : 0.f, 9.f);
	for (int32 i = 0; i < Flames.Num(); ++i)
	{
		Flames[i]->SetVisibility(IsHot());
		if (IsHot()) Flames[i]->SetRelativeScale3D(FVector(.4f, .4f, .5f + .16f * FMath::Sin(Gait.Time * (17.f + i * 3.f) + i * 2.f)));
	}
	const bool bDig = IsDigging();
	if (bDig != bWasDigging && Mound)
	{
		bWasDigging = bDig;
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, bDig ? ECR_Ignore : ECR_Block);   // right under their feet
		Mound->SetVisibility(bDig);
	}
	if (bDig && Mound)
	{
		Mound->SetRelativeLocation(FVector(0, 0, 4.f * FMath::Sin(Gait.Time * 31.f)));
		Mound->SetRelativeRotation(FRotator(5.f * FMath::Sin(Gait.Time * 23.f), 0, 6.f * FMath::Sin(Gait.Time * 27.f)));
		if (Gait.Time > NextDirt) { NextDirt = Gait.Time + .5f; if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Dig", GetActorLocation(), .8f, 2600.f, FMath::FRandRange(.85f, 1.2f)); }
	}
	if (Kind == EWild::Burrow)
	{
		// Low ceilings: the camera comes closer.
		const bool bSmallPlace = Burrow::IsSmall(GetActorLocation());
		Arm->TargetArmLength = FMath::FInterpTo(Arm->TargetArmLength, bSmallPlace ? 235.f : 430.f, Dt, 8.f);
		SmallBlend = FMath::FInterpTo(SmallBlend, bSmallPlace ? 1.f : 0.f, Dt, 6.f);
		Arm->TargetOffset.Z = FMath::Lerp(Sp.CameraUp, 36.f, SmallBlend);
	}
	for (int32 i = 0; i < Limbs.Num(); ++i) Limbs[i]->SetVisibility(!bBush && !bDive && !bDig && !IsInHole());
	if (Bubbles)
	{
		Bubbles->SetVisibility(bDive);
		if (bDive) Bubbles->SetRelativeLocation(FVector(0, 0, AWildWorld::WaterZ() - GetActorLocation().Z + 2.f + 2.f * FMath::Sin(Gait.Time * 6.f)));
	}

	if (bHeld)
	{
		const FTransform Dance = WildRig::Dance(Kind, Gait);
		Rig->SetRelativeLocationAndRotation(Dance.GetTranslation(), Dance.GetRotation());
		WildRig::Pose(Kind, Gait, Placed);
		for (int32 i = 0; i < Limbs.Num(); ++i) Limbs[i]->SetRelativeTransform(Placed[i]);
		return;
	}
	AnimateIce(Dt);
	if (bStone) { FVector At = Rig->GetRelativeLocation(); At.Z = -SinkDown; Rig->SetRelativeLocation(At); return; }   // frozen stiff
	const float Speed = GetVelocity().Size2D();
	const bool bAir = (GetCharacterMovement()->IsFalling() && !IsLifted()) || (bInTree && Kind == EWild::Forest);
	const bool bHang = bInTree && bSwinging && ServerNow() - ClimbStart < ClimbSeconds;
	Ease(SpeedBlend, Speed, 9.f);
	Gait.Time += Dt;
	Gait.Rise = GetVelocity().Z;
	if (IsLifted()) { Gait.Stride += Dt * 13.f; SpeedBlend = 150.f; }   // legs going nowhere
	Gait.Walk = FMath::Clamp(SpeedBlend / 300.f, 0.f, 1.f);
	Gait.Run = FMath::Clamp((SpeedBlend - Sp.Walk) / ((Sp.Sprint - Sp.Walk) * .8f), 0.f, 1.f);
	FPace Pace = WildRig::PaceOf(Sp);
	Pace.Walk /= Sp.Big; Pace.Run /= Sp.Big;   // the skeleton works in its own size
	WildRig::Move(Gait, Pace, IsLifted() || bInTree ? FVector::ZeroVector : GetVelocity() / Sp.Big, GetActorRotation().Yaw, bAir && !bInTree, Dt);
	if (IsLifted()) Gait.Reach = 60.f;
	// Feet follow the bumps in the ground.
	{
		const FVector Me = GetActorLocation();
		const float Feet = Me.Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), Under = AWildWorld::Height(Me.X, Me.Y);
		const bool bOnGround = !bAir && !bInTree && !bSwim && !IsLifted() && FMath::Abs(Feet - Under) < 14.f;
		const EWild Plan = WildRig::Plan(Kind);
		const int32 First = Plan == EWild::Savanna ? 6 : 4;
		for (int32 i = 0; i < 4 && Plan != EWild::Swamp && Plan != EWild::Phoenix; ++i)
		{
			float To = 0.f;
			if (bOnGround)
			{
				FVector Home = Placed.IsValidIndex(First + i) ? Placed[0].GetTranslation() + Placed[First + i].GetTranslation() : FVector::ZeroVector;
				if (Plan == EWild::Savanna) Home.X = 38.f;
				if (Plan == EWild::Jungle && i > 1) Home.X = 0.f;
				Home.Z = 0.f;
				const FVector Spot = Rig->GetComponentTransform().TransformPosition(Home);
				To = FMath::Clamp(AWildWorld::Height(Spot.X, Spot.Y) - Under + Feet - Spot.Z, -20.f, 24.f) / Sp.Big;
			}
			Ease(Gait.Slope[i], To, 18.f);
		}
	}
	Ease(Gait.Low, bIsCrouched ? 1.f : 0.f, 9.f);
	Ease(Gait.Sleep, State == EAnimalState::Asleep ? 1.f : 0.f, 5.f);
	Ease(Gait.Air, bAir ? 1.f : 0.f, 10.f);
	Ease(Gait.Tree, bInTree ? 1.f : 0.f, 8.f);
	Ease(Gait.Swing, bHang ? 1.f : 0.f, 12.f);
	Ease(Gait.Swim, bSwim ? 1.f : 0.f, 8.f);
	Ease(ButtBlend, 0.f, 6.f);
	TrickBlend = FMath::Max(0.f, TrickBlend - Dt / (Trick == ETrick::Ram ? .8f : Trick == ETrick::DropKick ? .75f : .5f));
	Ease(Gait.Upright, bDressed ? 1.f : 0.f, 7.f);
	Ease(Gait.Dance, IsTaunting() && State == EAnimalState::Free && Speed < 200.f ? 1.f : 0.f, 9.f);
	Gait.Shove = ButtBlend;
	Gait.Trick = TrickBlend;
	Gait.bHolding = IsBeast() ? Prey != nullptr : TrickFraction() >= 1.f && !bIsCrouched && Speed < 60.f;   // shows off its fish, but not while it hides

	// Lie on the slope, and roll over when asleep.
	const FVector P = GetActorLocation();
	FRotator Tilt = FRotator::ZeroRotator;
	if (!bAir && !bInTree && !bSwim && !IsLifted() && WildRig::Plan(Kind) != EWild::Jungle)
	{
		const FVector N = GetActorRotation().UnrotateVector(AWildWorld::GroundNormal(P.X, P.Y));
		const float Upright = Kind == EWild::Savanna ? .35f : .8f;
		Tilt = FRotator(FMath::RadiansToDegrees(FMath::Atan2(-N.X, N.Z)) * Upright, 0, Kind == EWild::Mountain ? FMath::RadiansToDegrees(FMath::Atan2(N.Y, N.Z)) * .5f : 0.f);
	}
	Tilt.Roll += Gait.Sleep * 82.f;
	if (IsLimping() && State == EAnimalState::Free) { const float Hop = FMath::Sin(Gait.Stride) * Gait.Walk; Tilt.Pitch -= 7.f * Hop; Tilt.Roll += 9.f * FMath::Max(0.f, Hop); }
	Lie = FMath::RInterpTo(Lie, bDressed ? FRotator::ZeroRotator : Tilt, Dt, 8.f);
	const FTransform Dance = WildRig::Dance(Kind, Gait);
	Rig->SetRelativeRotation(Flinch() * Lie.Quaternion() * Dance.GetRotation());
	Rig->SetRelativeScale3D(Squash() * Species().Big);
	Rig->SetRelativeLocation(FVector(0, 0, FloatUp - SinkDown) + Dance.GetTranslation());

	WildRig::Pose(Kind, Gait, Placed);
	for (int32 i = 0; i < Limbs.Num(); ++i) Limbs[i]->SetRelativeTransform(Placed[i]);
}
