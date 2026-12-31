#include "HunterCharacter.h"
#include "WildRig.h"
#include "HuntGame.h"
#include "Herd.h"
#include "AnimalCharacter.h"
#include "WildWorld.h"
#include "WildBurrow.h"
#include "Components/SpotLightComponent.h"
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

	Headlamp = CreateDefaultSubobject<USpotLightComponent>("Headlamp");
	Headlamp->SetupAttachment(Camera);
	Headlamp->SetRelativeLocation(FVector(18, 0, 14));
	Headlamp->SetLightColor(FLinearColor(1.f, .9f, .72f));
	Headlamp->bUseInverseSquaredFalloff = false;   // or a wall close by would turn white
	Headlamp->LightFalloffExponent = 2.6f;
	Headlamp->SetIntensity(5.f);
	Headlamp->SetAttenuationRadius(3000.f);
	Headlamp->SetInnerConeAngle(12.f);
	Headlamp->SetOuterConeAngle(36.f);
	Headlamp->SetSpecularScale(.1f);
	Headlamp->SetCastShadows(false);
	Headlamp->SetVisibility(false);

	Rig = CreateDefaultSubobject<USceneComponent>("Rig");
	Rig->SetupAttachment(GetMesh());
	for (int32 i = 0; i < 4; ++i)   // robes on fire
	{
		UStaticMeshComponent* Flame = AddPart("Flame", GetMesh(), FVector(i < 2 ? -14 : 12, i % 2 ? 17 : -17, 34 + i * 17));
		Flame->SetOwnerNoSee(true);
		Flame->SetCastShadow(false);
		Flame->SetVisibility(false);
		Flames.Add(Flame);
	}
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

void AHunterCharacter::BeginPlay() { Super::BeginPlay(); LoadParts(); Headlamp->SetVisibility(AWildWorld::Kind == EWild::Burrow); }

void AHunterCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	Input->BindAction("Fire", IE_Pressed, this, &AHunterCharacter::Fire);
	Input->BindAction("Trick", IE_Pressed, this, &AHunterCharacter::PlaceTrap);
	Input->BindAction("Taunt", IE_Pressed, this, &AHunterCharacter::ThrowSmoke);
	Input->BindAction("SwapGun", IE_Pressed, this, &AHunterCharacter::SwapGun);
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
	const float Drop = Highest - GetActorLocation().Z;
	if (AAnimalCharacter* Thrower = GM ? FlungBy.Get() : nullptr)
	{
		FlungBy = nullptr;
		if (Drop > 160.f && !IsDazed() && !AWildWorld::InLava(GetActorLocation() - FVector(0, 0, 92))) { GM->KnockDown(Thrower, this, TEXT(" was thrown by ") + Thrower->PlayerLabel()); return; }
	}
	if (GM && Drop > 430.f) GM->Fell(this);
}

bool AHunterCharacter::IsFrozen() const
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	return Super::IsFrozen() || (GS && GS->Phase == EHuntPhase::Hide) || IsDazed() || HeldBy;
}

float AHunterCharacter::ReloadFraction() const { return FMath::Clamp((GetWorld()->GetTimeSeconds() - LastShot) / (ReloadSeconds * (IsQuick() ? .45f : 1.f)), 0.f, 1.f); }

void AHunterCharacter::Fire()
{
	if (InHand != EGun::Rifle)
	{
		if (IsFrozen() || Carried || ShotsOf(InHand) <= 0 || GetWorld()->GetTimeSeconds() < ArmsAt + .9f) return;
		ServerArms(Camera->GetComponentLocation(), GetBaseAimRotation().Vector(), InHand);
		if (!HasAuthority()) ArmsAt = GetWorld()->GetTimeSeconds();
		return;
	}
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
	if (AHuntPlayerState* Me = GetPlayerState<AHuntPlayerState>()) ++Me->Tally.Shots;
}

void AHunterCharacter::ServerArms_Implementation(FVector_NetQuantize From, FVector_NetQuantizeNormal Direction, EGun Which)
{
	if (FVector::Dist(From, GetActorLocation()) < 300.f) ShootArms(From, FVector(Direction), Which);
}

void AHunterCharacter::ShootArms(const FVector& From, const FVector& Way, EGun Which)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (!HasAuthority() || Which == EGun::Rifle || IsFrozen() || Carried || ShotsOf(Which) <= 0 || Now < ArmsAt + .8f) return;
	ArmsAt = Now;
	int32& Remaining = Which == EGun::Net ? Nets : Which == EGun::Rocket ? Rockets : Sticks;
	--Remaining;
	InHand = Remaining > 0 ? Which : EGun::Rifle;
	const FTransform T(Way.Rotation(), From + Way * 45.f);
	if (AGunShot* Shot = GetWorld()->SpawnActorDeferred<AGunShot>(AGunShot::StaticClass(), T, this, this, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		Shot->Sort = Which;
		Shot->FinishSpawning(T);
	}
	MulticastArms(Which);
	ForceNetUpdate();
	UE_LOG(LogHunt, Log, TEXT("%s used %s, %d left"), *PlayerLabel(), Which == EGun::Net ? TEXT("the net gun") : Which == EGun::Rocket ? TEXT("the RPG") : TEXT("dynamite"), Remaining);
}

void AHunterCharacter::MulticastArms_Implementation(EGun Which)
{
	Kick = Which == EGun::Rocket ? 2.f : 1.f;
	if (AHuntCameraManager* View = IsLocallyControlled() && IsPlayerControlled() ? HuntFeel::Mine(this) : nullptr) { View->Shake(Which == EGun::Rocket ? .6f : .2f); View->Nudge(FRotator(Which == EGun::Rocket ? 7.f : 2.5f, 0, 0)); }
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, Which == EGun::Net ? "S_Boing" : Which == EGun::Rocket ? "S_Shot" : "S_Leap", GetActorLocation(), 1.f, Which == EGun::Rocket ? 9000.f : 3500.f, Which == EGun::Rocket ? .6f : 1.2f);
}

void AHunterCharacter::Arm(EGun Which, int32 Shots)
{
	(Which == EGun::Net ? Nets : Which == EGun::Rocket ? Rockets : Sticks) += Shots;
	InHand = Which;
	MulticastPickedUp();
	ForceNetUpdate();
}

void AHunterCharacter::SwapGun()
{
	for (int32 i = 1; i <= 4; ++i)
	{
		const EGun Next = EGun((int32(InHand) + i) % 4);
		if (Next != EGun::Rifle && ShotsOf(Next) <= 0) continue;
		if (Next == InHand) return;
		if (UHuntArt* Art = UHuntArt::Get(this)) Art->Play2D(this, "S_Tick", .6f);
		InHand = Next;
		if (!HasAuthority()) ServerSwap(Next);
		return;
	}
}

void AHunterCharacter::ServerSwap_Implementation(EGun Which) { if (Which == EGun::Rifle || ShotsOf(Which) > 0) InHand = Which; }

void AHunterCharacter::ClientHit_Implementation(bool bHead) { LandedAt = GetWorld()->GetTimeSeconds(); bLandedHard = bHead; if (bHead) LastHead = LandedAt; }

void AHunterCharacter::MulticastFired_Implementation() { if (!IsLocallyControlled()) ShotEffects(); }

void AHunterCharacter::ShotEffects()
{
	LastShot = GetWorld()->GetTimeSeconds();
	Kick = 1.f;
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Shot", GetActorLocation(), .85f, 6500.f, FMath::FRandRange(.96f, 1.04f));
	const bool bMine = IsLocallyControlled() && IsPlayerControlled();
	if (AHuntCameraManager* View = bMine ? HuntFeel::Mine(this) : nullptr) { View->Shake(.22f); View->Nudge(FRotator(3.6f, FMath::FRandRange(-1.f, 1.f), 0)); }
	if (AWildWorld::Kind != EWild::Ruins && !(bMine && bZoom)) HuntFeel::Burst(this, (bMine ? ViewRifle : HeldRifle)->GetComponentTransform().TransformPosition(FVector(70, 0, 3)), GetBaseAimRotation().Vector(), EBlow::Muzzle);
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
	DOREPLIFETIME(AHunterCharacter, FreezeReady);
	DOREPLIFETIME(AHunterCharacter, SmokeReady);
	DOREPLIFETIME(AHunterCharacter, BurnUntil);
	DOREPLIFETIME(AHunterCharacter, HeldBy);
	DOREPLIFETIME(AHunterCharacter, Shake);
	DOREPLIFETIME(AHunterCharacter, InHand);
	DOREPLIFETIME(AHunterCharacter, Nets);
	DOREPLIFETIME(AHunterCharacter, Rockets);
	DOREPLIFETIME(AHunterCharacter, Sticks);
}

void AHunterCharacter::MulticastShoved_Implementation()
{
	LastShot = GetWorld()->GetTimeSeconds();
	Kick = 1.5f;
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

bool AHunterCharacter::FreezeSpot(FVector& Where) const
{
	if (!AWildWorld::HasLava()) return false;
	const FVector Eye = GetPawnViewLocation(), Look = GetBaseAimRotation().Vector();
	const float Z = AWildWorld::WaterZ();
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)   // a phoenix can be frozen in the air
	{
		const FVector To = It->GetActorLocation() - Eye;
		if (It->Kind == EWild::Phoenix && To.Size() < FreezeFar && (To.GetSafeNormal() | Look) > .985f) { Where = It->GetActorLocation(); return true; }
	}
	// Walk along the view until it dips into the lava. Looking over it is good enough.
	FVector Best = FVector::ZeroVector;
	bool bFound = false;
	for (float Far = 150.f; Far < FreezeFar; Far += 60.f)
	{
		const FVector P = Eye + Look * Far;
		if (AWildWorld::Depth(P.X, P.Y) > 25.f) { Best = P; bFound = true; }
		if (P.Z < FMath::Max(AWildWorld::Height(P.X, P.Y), Z)) break;
	}
	if (!bFound) return false;
	// The whole patch lies in the river, so that people can cross on it.
	Best.Y = FMath::Clamp(Best.Y, AWildWorld::LavaMiddle(Best.X) - 60.f, AWildWorld::LavaMiddle(Best.X) + 60.f);
	Where = FVector(Best.X, Best.Y, Z);
	FCollisionQueryParams Q(NAME_None, false, this);
	return !GetWorld()->LineTraceTestByObjectType(Eye, Where + FVector(0, 0, 60), FCollisionObjectQueryParams(ECC_WorldStatic), Q);
}

float AHunterCharacter::SpecialSeconds() { return AWildWorld::Kind == EWild::Burrow ? PlugRest : FreezeSeconds; }

int32 AHunterCharacter::PlugSpot() const
{
	bool bUp;
	const int32 Hole = AWildWorld::Kind == EWild::Burrow ? Burrow::NearHole(GetActorLocation(), 420.f, bUp) : -1;
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	return Hole >= 0 && GS && !GS->IsPlugged(Hole) ? Hole : -1;
}

void AHunterCharacter::ServerPlug_Implementation()
{
	const int32 Hole = PlugSpot();
	AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	if (Hole < 0 || IsFrozen() || Carried || FreezeFraction() < .98f || !GS->PlugsUntil.IsValidIndex(Hole)) return;
	FreezeReady = ServerNow() + PlugRest;
	GS->PlugsUntil[Hole] = ServerNow() + AHuntGameState::PlugSeconds;
	GS->ForceNetUpdate();
	GS->Announce(PlayerLabel() + TEXT(" boarded up a hole"), "S_Bonk");
	MulticastPickedUp();
}

float AHunterCharacter::SmokeFraction() const
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	return FMath::Clamp(1.f - (SmokeReady - ServerNow()) / (GS ? GS->SmokeRest : 45.f), 0.f, 1.f);
}

bool AHunterCharacter::SmokeSpot(FVector& Where) const
{
	if (AWildWorld::Kind != EWild::Burrow || !Burrow::IsUnder(GetActorLocation())) return false;
	const FVector Eye = GetPawnViewLocation(), Dir = GetBaseAimRotation().Vector(), Flat = Dir.GetSafeNormal2D();
	FVector P = Eye;
	bool bFound = false;
	for (float Far = 60.f; Far < SmokeFar && !bFound; Far += 30.f)
	{
		P = Eye + Dir * Far;
		if (P.Z < Burrow::Height(P.X, P.Y) + 4.f || P.Z > Burrow::Ceiling(P.X, P.Y)) break;
		bFound = Burrow::IsSmall(P);
	}
	// Aiming at the floor or the edge just before the way in is good enough.
	for (float More = 0.f; More < 260.f && !bFound; More += 30.f) if (Burrow::IsSmall(P + Flat * More)) { P += Flat * More; bFound = true; }
	if (!bFound) return false;
	for (int32 i = 0; i < 7 && Burrow::IsSmall(P + Flat * 40.f); ++i) P += Flat * 40.f;   // it rolls on a little
	Where = FVector(P.X, P.Y, Burrow::Height(P.X, P.Y) + 20.f);
	return true;
}

void AHunterCharacter::ThrowSmoke()
{
	FVector Where;
	if (!IsFrozen() && !Carried && SmokeFraction() >= 1.f && SmokeSpot(Where)) ServerSmoke(Where);
}

void AHunterCharacter::ServerSmoke_Implementation(FVector_NetQuantize Where)
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	if (AWildWorld::Kind != EWild::Burrow || !GS || IsFrozen() || Carried || SmokeFraction() < .98f || !Burrow::IsSmall(Where) || FVector::Dist2D(Where, GetActorLocation()) > SmokeFar + 600.f) return;
	SmokeReady = ServerNow() + GS->SmokeRest;
	const FTransform T(Where);
	if (ATunnelSmoke* Smoke = GetWorld()->SpawnActorDeferred<ATunnelSmoke>(ATunnelSmoke::StaticClass(), T, this, this, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		Smoke->From = GetPawnViewLocation();
		Smoke->FinishSpawning(T);
	}
	UE_LOG(LogHunt, Log, TEXT("%s threw smoke into a small tunnel"), *PlayerLabel());
	MulticastPickedUp();
}

void AHunterCharacter::CastFreeze()
{
	if (AWildWorld::Kind == EWild::Burrow) { if (!IsFrozen() && !Carried && FreezeFraction() >= 1.f && PlugSpot() >= 0) ServerPlug(); return; }
	FVector Where;
	if (!IsFrozen() && bArmed && !Carried && FreezeFraction() >= 1.f && FreezeSpot(Where)) ServerFreeze(Where);
}

void AHunterCharacter::ServerFreeze_Implementation(FVector_NetQuantize Where)
{
	if (IsFrozen() || !bArmed || Carried || FreezeFraction() < .98f || !AWildWorld::HasLava() || FVector::Dist2D(Where, GetActorLocation()) > FreezeFar + 300.f) return;
	bool bBird = false;
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) bBird |= It->Kind == EWild::Phoenix && FVector::Dist(It->GetActorLocation(), Where) < 450.f;
	if (!bBird && AWildWorld::Depth(Where.X, Where.Y) < 10.f) return;
	if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>())
	{
		FreezeReady = ServerNow() + FreezeSeconds;
		GM->Freeze(this, Where);
		MulticastFired();
	}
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
	UE_LOG(LogHunt, Log, TEXT("Teleported %d cm, %d left"), FMath::RoundToInt32(FVector::Dist2D(From, GetActorLocation())), Traps);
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

bool AHunterCharacter::UseExtraTrap()
{
	const int32 Had = Traps++;
	if (AWildWorld::Kind == EWild::Ruins) ServerBlink_Implementation(GetBaseAimRotation().Yaw); else ServerPlaceTrap_Implementation();
	if (Traps == Had) return true;
	Traps = Had;
	return false;
}

AHuntCharacter* AHunterCharacter::FindInteractTarget() const
{
	const AWildWorld* W = AWildWorld::Get(this);
	bool bPotFull = false;
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) bPotFull |= It->State == EAnimalState::Cooking;
	if (Carried) return W && !bPotFull && !(GetWorld()->GetGameState<AHuntGameState>() && GetWorld()->GetGameState<AHuntGameState>()->IsPotBroken()) && FVector::Dist2D(W->PotSpot(), GetActorLocation()) < 330.f ? Carried.Get() : nullptr;
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		if ((It->State == EAnimalState::Asleep || (It->State == EAnimalState::Free && It->IsTangled())) && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 260.f) return *It;
	if (!bPotFull) for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		if (It->State == EAnimalState::Caged && !It->HasChance() && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 270.f) return *It;
	return nullptr;
}

bool AHunterCharacter::CanFixPot() const
{
	const AWildWorld* W = AWildWorld::Get(this);
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	return W && GS && GS->IsRoundRunning() && GS->IsPotBroken() && FVector::Dist2D(W->PotSpot(), GetActorLocation()) < 330.f && (Carried || !FindInteractTarget());
}

void AHunterCharacter::FinishInteract(AHuntCharacter* Target)
{
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	if (!Target) { if (GM && CanFixPot()) GM->FixPot(this); return; }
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
	if (!AWildWorld::HasLava() && AWildWorld::Depth(GetActorLocation().X, GetActorLocation().Y) > 15.f)
	{
		if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Splash", GetActorLocation(), IsLocallyControlled() ? .3f : .8f, 3000.f, FMath::FRandRange(.7f, .9f));
		return;
	}
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Step", GetActorLocation(), IsLocallyControlled() ? .25f : bRun ? .9f : .5f, bRun ? 3000.f : 1500.f, FMath::FRandRange(.85f, 1.1f));
}

void AHunterCharacter::Jump()
{
	if (HeldBy) { ServerShake(); return; }
	Super::Jump();
}

void AHunterCharacter::ServerShake_Implementation()
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (!HeldBy || Now - LastShake < .09f) return;
	LastShake = Now;
	Shake += .058f;   // about three seconds of quick tapping
}

void AHunterCharacter::MoveHeld()
{
	const bool bNow = HeldBy != nullptr;
	if (bNow != bWasHeld)
	{
		bWasHeld = bNow;
		if (bIsCrouched) UnCrouch();
		SetActorEnableCollision(!bNow);
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->SetMovementMode(bNow ? MOVE_None : MOVE_Falling);
	}
	if (bNow) SetActorLocation(HeldBy->PreySpot());
}

void AHunterCharacter::Tick(float Dt)
{
	Super::Tick(Dt);
	if (HasAuthority() && HeldBy && (!IsValid(HeldBy) || HeldBy->Prey != this)) HeldBy = nullptr;
	MoveHeld();
	const float Speed = GetVelocity().Size2D();
	Highest = GetCharacterMovement()->IsFalling() ? FMath::Max(Highest, float(GetActorLocation().Z)) : float(GetActorLocation().Z);
	if (HasAuthority() && GetWorld()->GetTimeSeconds() > LavaAgainAt && AWildWorld::InLava(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight())))
		if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) GM->Burn(this);
	const bool bBurning = IsBurning();
	for (int32 i = 0; i < Flames.Num(); ++i)
	{
		Flames[i]->SetVisibility(bBurning);
		if (bBurning) Flames[i]->SetRelativeScale3D(FVector(.42f, .42f, .5f + .16f * FMath::Sin(GetWorld()->GetTimeSeconds() * (17.f + i * 3.f) + i * 2.f)));
	}
	Mess->SetVisibility(ServerNow() < SplatUntil);
	if (IsLocallyControlled() && Controller && ServerNow() < SpinUntil) Controller->SetControlRotation(Controller->GetControlRotation() + FRotator(0, 900.f * Dt * (SpinUntil - ServerNow()), 0));
	const bool bAir = GetCharacterMovement()->IsFalling();
	static const FPace Pace{440.f, 690.f, 2.4f, 2.9f, .42f, .32f};
	WildRig::Move(Gait, Pace, GetVelocity(), GetActorRotation().Yaw, bAir, Dt);
	const float Stride = Gait.Stride;
	const float Swing = FMath::Clamp(Speed / 440.f, 0.f, 1.3f) * 30.f, Bend = bIsCrouched ? 1.f : 0.f;
	Kick = FMath::FInterpTo(Kick, 0.f, Dt, 7.f);
	WoozyBlend = FMath::FInterpTo(WoozyBlend, IsWoozy() ? 1.f : 0.f, Dt, 3.f);
	const float Clock = GetWorld()->GetTimeSeconds(), Reel = WoozyBlend * FMath::Sin(Clock * 2.6f);
	const bool bDazed = IsDazed() || (HeldBy && HeldBy->Kind == EWild::Gator);
	const float Flail = bBurning || HeldBy ? FMath::Sin(Clock * 19.f) : 0.f;   // arms and legs everywhere
	FallBlend = FMath::FInterpTo(FallBlend, bDazed ? 1.f : 0.f, Dt, bDazed ? 9.f : 4.f);
	Rig->SetRelativeLocationAndRotation(FVector(-60.f, 0, 22.f) * FallBlend, FRotator(86.f * FallBlend, bBurning && GetCharacterMovement()->IsFalling() ? Clock * 420.f : HeldBy && HeldBy->Kind == EWild::Gator ? 90.f : 0.f, Reel * 14.f + Flail * 9.f).Quaternion() * Flinch());
	Rig->SetRelativeScale3D(Squash());
	Stars->SetVisibility(IsDazed() || GetWorld()->GetTimeSeconds() < SparkUntil);
	if (HasAuthority() && AWildWorld::Kind == EWild::Ruins && Traps < FreeBlinks && GetWorld()->GetTimeSeconds() > NextBlink) { ++Traps; NextBlink = GetWorld()->GetTimeSeconds() + BlinkSeconds; }
	Stars->SetRelativeRotation(FRotator(0, GetWorld()->GetTimeSeconds() * 220.f, 0));
	const EGun Best = InHand != EGun::Rifle && ShotsOf(InHand) > 0 ? InHand : EGun::Rifle;
	if (Best != Shown)
	{
		Shown = Best;
		if (UHuntArt* Art = UHuntArt::Get(this)) for (UStaticMeshComponent* C : {HeldRifle.Get(), ViewRifle.Get()}) C->SetStaticMesh(Art->Mesh(Best == EGun::Net ? "NetGun" : Best == EGun::Rocket ? "Rpg" : Best == EGun::Dynamite ? "Dynamite" : "Rifle"));
		ViewRifle->SetRelativeScale3D(FVector(Best == EGun::Dynamite ? .3f : Best == EGun::Rocket ? .6f : .7f));
	}
	HeldRifle->SetVisibility(ShotsOf(Shown) > 0);
	AirBlend = FMath::FInterpTo(AirBlend, bAir ? 1.f : 0.f, Dt, 11.f);
	const float Ground = 1.f - AirBlend, Go = FMath::Clamp(Gait.Reach / 60.f, 0.f, 1.f), Quick = FMath::Clamp((Speed - 440.f) / 250.f, 0.f, 1.f);
	// The hips turn the way it walks, so that nobody slides sideways.
	float Side = FMath::RadiansToDegrees(FMath::Atan2(Gait.Way.Y, Gait.Way.X));
	if (FMath::Abs(Side) > 100.f) Side -= 180.f * FMath::Sign(Side);
	HipYaw = FMath::FInterpTo(HipYaw, Side * .6f * Go, Dt, 9.f);
	const float Legs = 88.f, Half = FMath::Min(Gait.Reach * .5f, 60.f), Down = ((Legs - FMath::Sqrt(Legs * Legs - Half * Half)) * .8f + 2.f + FMath::Cos(2.f * Stride - 1.7f) * FMath::Lerp(2.f, 4.5f, Quick) * Go) * Ground + Gait.Sink + Bend * 34.f - (bBurning || bDazed ? 0.f : FMath::Sin(Clock * 1.8f) * .7f * (1.f - Go));
	const FVector Hips(0, 0, 90.f - Down);
	const FVector Feet = GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	const float Under = AWildWorld::Height(Feet.X, Feet.Y), Rising = FMath::Clamp(float(GetVelocity().Z) / 400.f, -1.f, 1.f) * .5f + .5f;
	const FQuat Twist = FRotator(0, HipYaw, 0).Quaternion();
	for (int32 i = 0; i < 2; ++i)
	{
		const FVector Hip = Hips + Twist.RotateVector(FVector(0, i ? 11 : -11, -2));
		FVector Home = Twist.RotateVector(FVector(i ? -3 : 4, i ? 13 : -13, 0));
		const FVector Spot = GetActorTransform().TransformVectorNoScale(Home) + Feet;
		FootLift[i] = FMath::FInterpTo(FootLift[i], !bAir && FMath::Abs(Feet.Z - Under) < 14.f ? FMath::Clamp(float(AWildWorld::Height(Spot.X, Spot.Y)) - Under, -16.f, 20.f) : 0.f, Dt, 16.f);
		Home.Z = FootLift[i];
		FQuat A, B;
		WildRig::Leg(Twist.UnrotateVector(Home + WildRig::Foot(Gait, i * .5f, FMath::Lerp(14.f, 30.f, Quick)) - Hip), FVector(0, 0, -42), FVector(0, 0, -46), 1.f, A, B);
		A = FQuat::Slerp(A, FRotator(FMath::Lerp(i ? 8.f : 26.f, i ? -14.f : 58.f, Rising), 0, 0).Quaternion(), AirBlend);
		B = FQuat::Slerp(B, FRotator(FMath::Lerp(-16.f, i ? -46.f : -82.f, Rising), 0, 0).Quaternion(), AirBlend);
		Thigh[i]->SetRelativeLocationAndRotation(Hip, Twist * A * FRotator(Flail * (i ? 42.f : -42.f), 0, WoozyBlend * FMath::Sin(Clock * 7.f + i * 2.f) * 16.f).Quaternion());
		Shin[i]->SetRelativeRotation(B);
	}
	// The body leans where it goes, and the shoulders turn against the hips.
	const float Sway = FMath::Sin(Stride) * Go * FMath::Lerp(4.f, 8.f, Quick), Forward = Gait.Way.X * Speed / 690.f * 8.f + Gait.Nod * .9f + Gait.SinkSpeed * .02f + Gait.Sink * .5f;
	Torso->SetRelativeLocation(Hips);
	Torso->SetRelativeRotation(FRotator(-Forward - Bend * 14.f + AirBlend * (Rising - .5f) * 10.f, HipYaw * .25f - Sway, Gait.Lean * .7f + Gait.Way.Y * Go * 5.f + FMath::Clamp(float(Gait.LastPush.Y) / 500.f, -5.f, 5.f)));
	const float Pitch = FRotator::NormalizeAxis(GetBaseAimRotation().Pitch);
	Arms->SetRelativeRotation(FRotator(Pitch * .8f + Kick * 8.f + Forward * .8f + Bend * 14.f + FMath::Cos(2.f * Stride) * 2.5f * Go + AirBlend * Rising * 9.f + (bBurning || HeldBy ? 70.f + Flail * 30.f : 0.f), Sway * .8f - HipYaw * .2f, 0));
	Head->SetRelativeRotation(FRotator(Pitch * .6f + Forward * .7f + Bend * 12.f, Sway - HipYaw * .25f + FMath::Clamp(Gait.Turn * .06f, -14.f, 14.f), Gait.Lean * -.5f));

	if (IsLocallyControlled())
	{
		// A click when the next dart is in.
		const bool bLoaded = ReloadFraction() >= 1.f;
		if (bLoaded && !bWasLoaded && bArmed && IsPlayerControlled()) if (UHuntArt* Art = UHuntArt::Get(this)) Art->Play2D(this, "S_Reload", .45f);
		bWasLoaded = bLoaded;
		const float Fov = FMath::FInterpTo(Camera->FieldOfView, (bZoom && Shown == EGun::Rifle ? 28.f : 95.f) + WoozyBlend * FMath::Sin(Clock * 3.7f) * (bZoom && Shown == EGun::Rifle ? 4.f : 13.f), Dt, 12.f);
		Camera->SetFieldOfView(Fov);
		LookScale = Fov / 95.f;
		if (WoozyBlend > .02f) { AddControllerYawInput(FMath::Sin(Clock * 1.7f) * WoozyBlend * 16.f * Dt); AddControllerPitchInput(FMath::Sin(Clock * 2.3f) * WoozyBlend * 7.f * Dt); }
		Camera->SetRelativeLocation(FVector(6, 0, FMath::FInterpTo(Camera->GetRelativeLocation().Z, BaseEyeHeight, Dt, 14.f) - FallBlend * 22.f));
		if (Controller) Controller->SetControlRotation(FRotator(Controller->GetControlRotation().Pitch, Controller->GetControlRotation().Yaw, FallBlend * 38.f + Reel * 19.f));
		const float Lower = (1.f - ReloadFraction()) * 9.f;   // the rifle dips while reloading
		ViewRifle->SetRelativeLocation(FVector(30 - Kick * 9.f, 13 + FMath::Cos(Stride) * Swing * .05f - Gait.Turn * .008f, -15 - Lower + FMath::Cos(2.f * Stride) * Swing * .025f - Gait.Sink * .22f + AirBlend * (.5f - Rising) * 3.f));
		ViewRifle->SetRelativeRotation(FRotator(Kick * 7.f - Lower * 1.5f + (AWildWorld::Kind == EWild::Ruins ? 12.f : 0.f) - Gait.Sink * .35f + Gait.Nod * .25f, Gait.Turn * -.012f, Gait.Turn * .02f + FMath::Cos(Stride) * Swing * .04f));
		ViewRifle->SetVisibility((!bZoom || Shown != EGun::Rifle) && ShotsOf(Shown) > 0 && !Carried);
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
	if (IsValid(Who)) Who->MulticastHit(Zone == EZone::Head ? EBlow::Head : Zone == EZone::Foot ? EBlow::Foot : EBlow::Dart, GetActorLocation(), GetActorForwardVector(), Shooter);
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
		if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) GM->ShotWild(Cast<AHuntCharacter>(GetInstigator()), Beast);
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
	if (bWall && !Body)
	{
		HuntFeel::Burst(this, Wall.ImpactPoint, Wall.ImpactNormal, EBlow::Dust);
		if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_DartMiss", Wall.ImpactPoint, .8f, 2600.f, FMath::FRandRange(.9f, 1.15f));
	}
	SetActorLocation(Body ? FMath::Lerp(From, To, First) : To);
	if (!bLanded || !HasAuthority()) return;
	SetLifeSpan(Body ? .05f : 2.5f);
	if (Body) Struck(Body, Zone);
}
