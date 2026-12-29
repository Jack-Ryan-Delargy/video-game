#include "HunterCharacter.h"
#include "HuntGame.h"
#include "Herd.h"
#include "AnimalCharacter.h"
#include "WildWorld.h"
#include "HuntGameMode.h"
#include "HuntItems.h"
#include "HuntState.h"
#include "LowPoly.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

AHunterCharacter::AHunterCharacter(const FObjectInitializer& Init) : Super(Init)
{
	GetCapsuleComponent()->InitCapsuleSize(36.f, 92.f);
	GetMesh()->SetRelativeLocation(FVector(0, 0, -92));
	GetCharacterMovement()->SetCrouchedHalfHeight(62.f);
	GetCharacterMovement()->JumpZVelocity = 430.f;
	BaseEyeHeight = 72.f;
	CrouchedEyeHeight = 44.f;
	bUseControllerRotationYaw = true;

	Camera = CreateDefaultSubobject<UCameraComponent>("Camera");
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(6, 0, 72));
	Camera->bUsePawnControlRotation = true;
	Camera->SetFieldOfView(95.f);

	Rig = CreateDefaultSubobject<USceneComponent>("Rig");
	Rig->SetupAttachment(GetMesh());
	Stars = AddPart("Stars", GetMesh(), FVector(0, 0, 70));
	Stars->SetVisibility(false);
	Torso = AddPart("HunterTorso", Rig, FVector(0, 0, 90));
	Head = AddPart("HunterHead", Torso, FVector(0, 0, 68));
	Mess = AddPart("Splat", Head, FVector(17, 0, 14));
	Mess->SetRelativeRotation(FRotator(-90, 0, 0));
	Mess->SetRelativeScale3D(FVector(.5f));
	Mess->SetVisibility(false);
	Mess->SetOwnerNoSee(true);
	Arms = AddPart("HunterArms", Torso, FVector(0, 0, 52));
	HeldRifle = AddPart("Rifle", Arms, FVector(38, 12, -4));
	for (int32 i = 0; i < 2; ++i)
	{
		Thigh[i] = AddPart("HunterThigh", Rig, FVector(0, i ? 11 : -11, 88));
		Shin[i] = AddPart("HunterShin", Thigh[i], FVector(0, 0, -42));
	}
	for (UStaticMeshComponent* C : {Torso.Get(), Head.Get(), Arms.Get(), HeldRifle.Get(), Thigh[0].Get(), Thigh[1].Get(), Shin[0].Get(), Shin[1].Get()})
		C->SetOwnerNoSee(true);
	ViewRifle = AddPart("Rifle", Camera, FVector(34, 15, -15));
	ViewRifle->SetOnlyOwnerSee(true);
	ViewRifle->SetRelativeScale3D(FVector(.7f));
	ViewRifle->SetCastShadow(false);
}

void AHunterCharacter::BeginPlay() { Super::BeginPlay(); LoadParts(); }

void AHunterCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	Input->BindAction("Fire", IE_Pressed, this, &AHunterCharacter::Fire);
	Input->BindAction("Trick", IE_Pressed, this, &AHunterCharacter::PlaceTrap);
	Input->BindAction("Zoom", IE_Pressed, this, &AHunterCharacter::ZoomOn);
	Input->BindAction("Zoom", IE_Released, this, &AHunterCharacter::ZoomOff);
}

float AHunterCharacter::Wading() const
{
	const FVector P = GetActorLocation();
	return AWildWorld::Kind == EWild::Swamp || AWildWorld::Kind == EWild::Savanna ? FMath::GetMappedRangeValueClamped(FVector2D(25, 95), FVector2D(1.f, .5f), AWildWorld::Depth(P.X, P.Y)) : 1.f;
}

void AHunterCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	if (GM && Highest - GetActorLocation().Z > 430.f) GM->Fell(this);
}

bool AHunterCharacter::IsFrozen() const
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	return Super::IsFrozen() || (GS && GS->Phase == EHuntPhase::Hide) || IsDazed();
}

float AHunterCharacter::ReloadFraction() const { return FMath::Clamp((GetWorld()->GetTimeSeconds() - LastShot) / (ReloadSeconds * (IsQuick() ? .45f : 1.f)), 0.f, 1.f); }

void AHunterCharacter::Fire()
{
	if (IsFrozen() || !bArmed || Carried || ReloadFraction() < 1.f) return;
	ShotEffects();
	// From the camera itself, so that the dart follows the crosshair exactly, also while crouching.
	ServerFire(Camera->GetComponentLocation(), GetBaseAimRotation().Vector());
}

void AHunterCharacter::ServerFire_Implementation(FVector_NetQuantize From, FVector_NetQuantizeNormal Direction)
{
	// A little slack, because messages do not arrive perfectly evenly.
	const bool bRemote = !IsLocallyControlled();
	if (IsFrozen() || !bArmed || Carried || (bRemote && ReloadFraction() < .92f) || FVector::Dist(From, GetActorLocation()) > 300.f) return;
	LastShot = GetWorld()->GetTimeSeconds();
	UE_LOG(LogHunt, Verbose, TEXT("%s fired from %s"), *PlayerLabel(), *From.ToCompactString());
	FActorSpawnParameters P;
	P.Owner = this;
	P.Instigator = this;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	GetWorld()->SpawnActor<ADart>(From, FVector(Direction).Rotation(), P);
	MulticastFired();
}

void AHunterCharacter::ClientHit_Implementation(bool bHead) { LastHit = GetWorld()->GetTimeSeconds(); if (bHead) LastHead = LastHit; }

void AHunterCharacter::MulticastFired_Implementation() { if (!IsLocallyControlled()) ShotEffects(); }

void AHunterCharacter::ShotEffects()
{
	LastShot = GetWorld()->GetTimeSeconds();
	Kick = 1.f;
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Shot", GetActorLocation(), .8f, 6500.f);
}

void AHunterCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHunterCharacter, bArmed);
	DOREPLIFETIME(AHunterCharacter, Carried);
	DOREPLIFETIME(AHunterCharacter, Traps);
	DOREPLIFETIME(AHunterCharacter, DazedUntil);
	DOREPLIFETIME(AHunterCharacter, SpinUntil);
	DOREPLIFETIME(AHunterCharacter, SplatUntil);
	DOREPLIFETIME(AHunterCharacter, WoozyUntil);
	DOREPLIFETIME(AHunterCharacter, QuickUntil);
}

void AHunterCharacter::MulticastShoved_Implementation()
{
	LastShot = GetWorld()->GetTimeSeconds();
	Kick = 1.5f;
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Bonk", GetActorLocation(), 1.f, 3500.f);
}

bool AHunterCharacter::PickUp(EHuntItem Item)
{
	if (Item == EHuntItem::Rifle)
	{
		if (bArmed) return false;
		bArmed = true;
	}
	else ++Traps;
	MulticastPickedUp();
	return true;
}

void AHunterCharacter::MulticastPickedUp_Implementation() { if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Tick", GetActorLocation(), 1.f, 1500.f); }

void AHunterCharacter::PlaceTrap()
{
	if (IsFrozen() || Carried || Traps <= 0) return;
	if (AWildWorld::Kind == EWild::Ruins) ServerBlink(GetBaseAimRotation().Yaw); else ServerPlaceTrap();
}

void AHunterCharacter::ServerBlink_Implementation(float Yaw)
{
	if (IsFrozen() || Carried || Traps <= 0 || AWildWorld::Kind != EWild::Ruins) return;
	const FVector From = GetActorLocation(), Way = FRotator(0, Yaw, 0).Vector();
	for (float Far = BlinkFar; Far > 180.f; Far -= 90.f)
	{
		const FVector P = From + Way * Far;
		if (FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) > AWildWorld::PlayHalfSize || !TeleportTo(AWildWorld::Surface(P.X, P.Y, 97.f), GetActorRotation())) continue;
		if (Traps-- >= FreeBlinks) NextBlink = GetWorld()->GetTimeSeconds() + BlinkSeconds;
		MulticastBlink(From);
		return;
	}
}

void AHunterCharacter::MulticastBlink_Implementation(FVector_NetQuantize From)
{
	SparkUntil = GetWorld()->GetTimeSeconds() + .6f;
	UE_LOG(LogHunt, Log, TEXT("Teleported %d cm, %d left"), FMath::RoundToInt(FVector::Dist2D(From, GetActorLocation())), Traps);
	if (UHuntArt* Art = UHuntArt::Get(this)) { Art->PlayAt(this, "S_Blink", From, .8f, 3500.f); Art->PlayAt(this, "S_Blink", GetActorLocation(), 1.f, 3500.f, 1.2f); }
}

void AHunterCharacter::ServerPlaceTrap_Implementation()
{
	const FVector P = GetActorLocation() + GetActorForwardVector() * 130.f;
	if (IsFrozen() || Carried || Traps <= 0 || GetCharacterMovement()->IsFalling() || FVector2D::Distance(FVector2D(P), AWildWorld::Camp) < 1500.f || AWildWorld::Depth(P.X, P.Y) > 10.f) return;
	--Traps;
	const FVector N = AWildWorld::GroundNormal(P.X, P.Y);
	GetWorld()->SpawnActor<ANetTrap>(AWildWorld::Ground(P.X, P.Y, 4.f), FQuat::FindBetweenNormals(FVector::UpVector, N).Rotator());
	MulticastPickedUp();
}

AHuntCharacter* AHunterCharacter::FindInteractTarget() const
{
	const AWildWorld* W = AWildWorld::Get(this);
	bool bPotFull = false;
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) bPotFull |= It->State == EAnimalState::Cooking;
	if (Carried) return W && !bPotFull && FVector::Dist2D(W->PotSpot(), GetActorLocation()) < 330.f ? Carried.Get() : nullptr;
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		if ((It->State == EAnimalState::Asleep || (It->State == EAnimalState::Free && It->IsTangled())) && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 260.f) return *It;
	if (!bPotFull) for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		if (It->State == EAnimalState::Caged && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 270.f) return *It;
	return nullptr;
}

void AHunterCharacter::FinishInteract(AHuntCharacter* Target)
{
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	AAnimalCharacter* Animal = CastChecked<AAnimalCharacter>(Target);
	if (!GM) return;
	if (Animal == Carried) GM->Cook(this, Animal);
	else if (Animal->State == EAnimalState::Caged) GM->Lift(this, Animal);
	else GM->Catch(this, Animal);
}

void AHunterCharacter::OnFootstep(float Speed)
{
	if (Speed < 250.f) return;   // sneaking is silent
	const bool bRun = Speed > 520.f;
	if (AWildWorld::Depth(GetActorLocation().X, GetActorLocation().Y) > 15.f)
	{
		if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Splash", GetActorLocation(), IsLocallyControlled() ? .3f : .8f, 3000.f, FMath::FRandRange(.7f, .9f));
		return;
	}
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Step", GetActorLocation(), IsLocallyControlled() ? .25f : bRun ? .9f : .5f, bRun ? 3000.f : 1500.f, FMath::FRandRange(.85f, 1.1f));
}

void AHunterCharacter::Tick(float Dt)
{
	Super::Tick(Dt);
	const float Speed = GetVelocity().Size2D();
	Highest = GetCharacterMovement()->IsFalling() ? FMath::Max(Highest, float(GetActorLocation().Z)) : float(GetActorLocation().Z);
	Mess->SetVisibility(ServerNow() < SplatUntil);
	if (IsLocallyControlled() && Controller && ServerNow() < SpinUntil) Controller->SetControlRotation(Controller->GetControlRotation() + FRotator(0, 900.f * Dt * (SpinUntil - ServerNow()), 0));
	Stride += Speed * Dt / 46.f;
	const float Swing = FMath::Clamp(Speed / 440.f, 0.f, 1.3f) * 30.f, Bend = bIsCrouched ? 1.f : 0.f;
	Kick = FMath::FInterpTo(Kick, 0.f, Dt, 7.f);
	WoozyBlend = FMath::FInterpTo(WoozyBlend, IsWoozy() ? 1.f : 0.f, Dt, 3.f);
	const float Clock = GetWorld()->GetTimeSeconds(), Reel = WoozyBlend * FMath::Sin(Clock * 2.6f);
	const bool bDazed = IsDazed();
	FallBlend = FMath::FInterpTo(FallBlend, bDazed ? 1.f : 0.f, Dt, bDazed ? 9.f : 4.f);
	Rig->SetRelativeLocationAndRotation(FVector(-60.f, 0, 22.f) * FallBlend, FRotator(86.f * FallBlend, 0, Reel * 14.f));
	Stars->SetVisibility(bDazed || GetWorld()->GetTimeSeconds() < SparkUntil);
	if (HasAuthority() && AWildWorld::Kind == EWild::Ruins && Traps < FreeBlinks && GetWorld()->GetTimeSeconds() > NextBlink) { ++Traps; NextBlink = GetWorld()->GetTimeSeconds() + BlinkSeconds; }
	Stars->SetRelativeRotation(FRotator(0, GetWorld()->GetTimeSeconds() * 220.f, 0));
	HeldRifle->SetVisibility(bArmed);
	for (int32 i = 0; i < 2; ++i)
	{
		const float S = FMath::Sin(Stride + i * PI);
		Thigh[i]->SetRelativeRotation(FRotator(S * Swing + Bend * 62.f, 0, WoozyBlend * FMath::Sin(Clock * 7.f + i * 2.f) * 16.f));
		Shin[i]->SetRelativeRotation(FRotator(-FMath::Max(0.f, FMath::Cos(Stride + i * PI)) * Swing * 1.5f - Bend * 105.f, 0, 0));
		Thigh[i]->SetRelativeLocation(FVector(0, i ? 11 : -11, 88 - Bend * 34.f));
	}
	Torso->SetRelativeLocation(FVector(0, 0, 90 - Bend * 34.f + FMath::Abs(FMath::Sin(Stride)) * Swing * .1f));
	Torso->SetRelativeRotation(FRotator(-Speed / 690.f * 9.f, 0, 0));
	const float Pitch = FRotator::NormalizeAxis(GetBaseAimRotation().Pitch);
	Arms->SetRelativeRotation(FRotator(Pitch * .8f + Kick * 8.f, 0, 0));
	Head->SetRelativeRotation(FRotator(Pitch * .6f, 0, 0));

	if (IsLocallyControlled())
	{
		const float Fov = FMath::FInterpTo(Camera->FieldOfView, (bZoom ? 28.f : 95.f) + WoozyBlend * FMath::Sin(Clock * 3.7f) * (bZoom ? 4.f : 13.f), Dt, 12.f);
		Camera->SetFieldOfView(Fov);
		LookScale = Fov / 95.f;
		if (WoozyBlend > .02f) { AddControllerYawInput(FMath::Sin(Clock * 1.7f) * WoozyBlend * 16.f * Dt); AddControllerPitchInput(FMath::Sin(Clock * 2.3f) * WoozyBlend * 7.f * Dt); }
		Camera->SetRelativeLocation(FVector(6, 0, FMath::FInterpTo(Camera->GetRelativeLocation().Z, BaseEyeHeight, Dt, 14.f) - FallBlend * 22.f));
		if (Controller) Controller->SetControlRotation(FRotator(Controller->GetControlRotation().Pitch, Controller->GetControlRotation().Yaw, FallBlend * 38.f + Reel * 19.f));
		const float Lower = (1.f - ReloadFraction()) * 9.f;   // the rifle dips while reloading
		ViewRifle->SetRelativeLocation(FVector(30 - Kick * 9.f, 13 + FMath::Cos(Stride) * Swing * .03f, -15 - Lower + FMath::Abs(FMath::Sin(Stride)) * Swing * .04f));
		ViewRifle->SetRelativeRotation(FRotator(Kick * 7.f - Lower * 1.5f + (AWildWorld::Kind == EWild::Ruins ? 12.f : 0.f), 0, 0));
		ViewRifle->SetVisibility(!bZoom && bArmed && !Carried);
	}
}

bool AHunterCharacter::DartTouches(const FVector& From, const FVector& To, float& Along) const
{
	const FVector Middle = GetActorLocation();
	const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 24.f;
	FVector A, B;
	FMath::SegmentDistToSegmentSafe(From, To, Middle - FVector(0, 0, Half), Middle + FVector(0, 0, Half), A, B);
	Along = FVector::Dist(From, A) / FMath::Max(1.f, FVector::Dist(From, To));
	return FVector::Dist(A, B) < 34.f;
}

// ---- Dart -------------------------------------------------------------------

ADart::ADart()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;   // each PC then flies its own copy along the same straight line
	InitialLifeSpan = 4.f;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Visual = CreateDefaultSubobject<UStaticMeshComponent>("Visual");
	Visual->SetupAttachment(RootComponent);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetCastShadow(false);
}

void ADart::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADart, bWild);
}

/** Host: a dart hit somebody. */
void ADart::Struck(AHuntCharacter* Who, EZone Zone)
{
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	AHuntCharacter* Shooter = Cast<AHuntCharacter>(GetInstigator());
	if (!GM || !Shooter) return;
	if (AHunterCharacter* Hunter = Cast<AHunterCharacter>(Who)) GM->Drug(Shooter, Hunter);
	else GM->DartHit(Shooter, CastChecked<AAnimalCharacter>(Who), Zone);
	if (AHunterCharacter* H = Cast<AHunterCharacter>(Shooter)) H->ClientHit(Zone == EZone::Head);
}

void ADart::BeginPlay()
{
	Super::BeginPlay();
	if (UHuntArt* Art = UHuntArt::Get(this)) Visual->SetStaticMesh(Art->Mesh("Dart"));
}

void ADart::Tick(float Dt)
{
	Super::Tick(Dt);
	Age += Dt;
	// Drawn leaving the barrel, then easing onto the true path.
	Visual->SetRelativeLocation(FVector(0, 11, -11) * FMath::Max(0.f, 1.f - Age / .12f));
	Visual->SetVisibility(Age > .05f || bLanded);   // or it would fill the scope
	if (bLanded) return;
	const FVector From = GetActorLocation();
	FVector To = From + GetActorForwardVector() * (bWild ? 6500.f : AHunterCharacter::DartSpeed) * Dt;
	FHitResult Wall;
	const bool bWall = GetWorld()->LineTraceSingleByObjectType(Wall, From, To, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(NAME_None, false, this));
	if (bWall) To = Wall.ImpactPoint;

	AHuntCharacter* Body = nullptr;
	float First = 2.f;
	EZone Zone = EZone::Body;
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
	{
		float Along;
		EZone Where = EZone::Body;
		if (bWild && !Bounces && *It == GetInstigator()) continue;   // after a bounce it can hit whoever fired it
		if (!It->IsHeld() && It->DartTouches(From, To, Along, &Where) && Along < First) { First = Along; Body = *It; Zone = Where; }
	}
	if (bWild) for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
	{
		float Along;
		if (It->DartTouches(From, To, Along) && Along < First) { First = Along; Body = *It; }
	}
	AWildWorld* World = AWildWorld::Get(this);
	float Wild = 2.f;
	const int32 Beast = World && World->Herd ? World->Herd->DartTouches(From, To, Wild) : -1;
	if (Beast >= 0 && Wild < First)
	{
		bLanded = true;
		SetActorLocation(FMath::Lerp(From, To, Wild));
		if (!HasAuthority()) return;
		SetLifeSpan(.05f);
		AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
		const AHuntCharacter* Oops = Cast<AHuntCharacter>(GetInstigator());
		GS->WildDown(Beast, GS->GetServerWorldTimeSeconds() + 18.f);
		if (Oops) GS->Announce(Oops->PlayerLabel() + TEXT(" shot a wild kangaroo!"), "S_Boing");
		return;
	}
	if (bWild && bWall && !Body && Bounces < MaxBounces)
	{
		++Bounces;
		const FVector Way = FMath::GetReflectionVector(GetActorForwardVector(), Wall.ImpactNormal);
		SetActorLocationAndRotation(Wall.ImpactPoint + Wall.ImpactNormal * 2.f, Way.Rotation());
		if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Tick", Wall.ImpactPoint, 1.f, 3500.f, 1.5f);
		return;
	}
	bLanded = Body || bWall;
	SetActorLocation(Body ? FMath::Lerp(From, To, First) : To);
	if (!bLanded || !HasAuthority()) return;
	SetLifeSpan(Body ? .05f : 2.5f);
	if (Body) Struck(Body, Zone);
}
