// What hunters buy to shoot and throw besides darts.
#include "HuntArms.h"
#include "AnimalCharacter.h"
#include "HunterCharacter.h"
#include "HuntGameMode.h"
#include "Herd.h"
#include "LowPoly.h"
#include "WildWorld.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

AGunShot::AGunShot()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = 8.f;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Visual = CreateDefaultSubobject<UStaticMeshComponent>("Visual");
	Visual->SetupAttachment(RootComponent);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	for (int32 i = 0; i < 8; ++i)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Tail%d"), i));
		C->SetupAttachment(RootComponent);
		C->SetUsingAbsoluteLocation(true);
		C->SetUsingAbsoluteRotation(true);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetVisibility(false);
		Tail.Add(C);
	}
}

void AGunShot::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AGunShot, Sort);
}

void AGunShot::BeginPlay()
{
	Super::BeginPlay();
	const FVector Way = GetActorForwardVector();
	Velocity = Sort == EGun::Net ? Way * 4300.f + FVector(0, 0, 60) : Sort == EGun::Rocket ? Way * 4800.f : Way * 1500.f + FVector(0, 0, 330);
	UHuntArt* Art = UHuntArt::Get(this);
	if (!Art) return;
	Visual->SetStaticMesh(Art->Mesh(Sort == EGun::Net ? "NetTrap" : Sort == EGun::Rocket ? "RocketShot" : "Dynamite"));
	if (Sort == EGun::Net) { Visual->SetRelativeRotation(FRotator(-90, 0, 0)); Visual->SetRelativeScale3D(FVector(.25f)); }
	if (Sort == EGun::Dynamite) Visual->SetRelativeScale3D(FVector(1.3f));
	for (UStaticMeshComponent* C : Tail) C->SetStaticMesh(Art->Mesh("Puff"));
}

/** Done flying. With a bang, or just lying there for a moment. */
void AGunShot::End(const FVector& Where, bool bBang)
{
	bLanded = true;
	SetActorLocation(Where);
	for (UStaticMeshComponent* C : Tail) C->SetVisibility(false);
	if (bBang) Visual->SetVisibility(false);
	if (!HasAuthority()) return;
	SetLifeSpan(bBang ? .3f : 1.2f);
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	if (bBang && GM) GM->Explode(Cast<AHunterCharacter>(GetInstigator()), Where, Sort == EGun::Rocket);
}

void AGunShot::Tick(float Dt)
{
	Super::Tick(Dt);
	const float Age = GetGameTimeSinceCreation();
	for (int32 i = 0; i < Tail.Num(); ++i) if (Tail[i]->IsVisible()) Tail[i]->SetWorldScale3D(FVector(FMath::Max(.01f, float(Tail[i]->GetComponentScale().X) - Dt * .35f)));
	if (bLanded) return;
	const FVector From = GetActorLocation();
	Velocity.Z -= (Sort == EGun::Net ? 420.f : Sort == EGun::Rocket ? 0.f : 1300.f) * Dt;
	FVector To = From + Velocity * Dt;
	if (Sort != EGun::Net && Age > NextSpark)   // a trail of smoke
	{
		NextSpark = Age + (Sort == EGun::Rocket ? .03f : .12f);
		UStaticMeshComponent* C = Tail[Spark++ % Tail.Num()];
		C->SetVisibility(Age > .06f);
		C->SetWorldLocation(From + (Sort == EGun::Dynamite ? FVector(0, 0, 18) : FVector::ZeroVector));
		C->SetWorldScale3D(FVector(Sort == EGun::Rocket ? .22f : .09f));
	}
	if (Sort == EGun::Net) Visual->SetRelativeScale3D(FVector(FMath::Min(1.f, .25f + Age * 5.f)));   // it opens on the way
	if (Sort == EGun::Dynamite) Visual->AddLocalRotation(FRotator(-640.f * Dt * FMath::Min(1.f, Velocity.Size() / 700.f), 0, 0));

	FHitResult Wall;
	bool bWall = GetWorld()->LineTraceSingleByObjectType(Wall, From, To, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(NAME_None, false, this));
	if (bWall) To = Wall.ImpactPoint;
	if (Sort == EGun::Dynamite)
	{
		if (bWall)
		{
			To += Wall.ImpactNormal * 6.f;
			Velocity = FMath::GetReflectionVector(Velocity, Wall.ImpactNormal) * (Wall.ImpactNormal.Z > .6f ? .42f : .5f);
			if (Velocity.Size() < 160.f) Velocity = FVector::ZeroVector;
			else if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Tick", To, .8f, 2500.f, .7f);
		}
		SetActorLocation(To);
		if (Age > Fuse) End(To, true);
		return;
	}
	// The first body on the way.
	AHuntCharacter* Struck = nullptr;
	float First = 2.f;
	const float Reach = Sort == EGun::Net ? 95.f : 45.f;
	for (TActorIterator<AHuntCharacter> It(GetWorld()); It; ++It)
	{
		const AAnimalCharacter* Animal = Cast<AAnimalCharacter>(*It);
		if (*It == GetInstigator() || (Animal ? Animal->IsHeld() || Animal->IsInHole() : Sort == EGun::Net)) continue;
		const FVector Middle = It->GetActorLocation();
		FVector A, B;
		FMath::SegmentDistToSegmentSafe(From, To, Middle - FVector(0, 0, 30), Middle + FVector(0, 0, 30), A, B);
		const float Along = FVector::Dist(From, A) / FMath::Max(1.f, FVector::Dist(From, To));
		if (FVector::Dist(A, B) < Reach + (Animal ? Animal->Species().Radius : 36.f) && Along < First) { First = Along; Struck = *It; }
	}
	if (Sort == EGun::Rocket && !Struck)
	{
		float Along = 2.f;
		const AWildWorld* W = AWildWorld::Get(this);
		if (W && W->Herd && W->Herd->DartTouches(From, To, Along) >= 0) { bWall = true; To = FMath::Lerp(From, To, Along); }
	}
	if (Struck) To = FMath::Lerp(From, To, First);
	if (!Struck && !bWall && Age < 5.f) { SetActorLocation(To); return; }
	if (Sort == EGun::Rocket) { End(To - Velocity.GetSafeNormal() * 20.f, true); return; }
	if (!Struck) { Visual->SetWorldRotation(FQuat::FindBetweenNormals(FVector::UpVector, bWall ? FVector(Wall.ImpactNormal) : FVector::UpVector)); if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Rustle", To, .8f, 2500.f); }
	else Visual->SetVisibility(false);
	End(To, false);
	if (Struck && HasAuthority()) if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) GM->NetHit(Cast<AHunterCharacter>(GetInstigator()), CastChecked<AAnimalCharacter>(Struck));
}

// ---- Boom

ABoom::ABoom()
{
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = Seconds;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	auto Bit = [&](const TCHAR* Name, int32 i)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("%s%d"), Name, i));
		C->SetupAttachment(RootComponent);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetRelativeScale3D(FVector(.01f));
		return C;
	};
	for (int32 i = 0; i < 16; ++i) Puffs.Add(Bit(TEXT("Puff"), i));
	for (int32 i = 0; i < 10; ++i) Fire.Add(Bit(TEXT("Fire"), i));
	Flash = CreateDefaultSubobject<UPointLightComponent>("Flash");
	Flash->SetupAttachment(RootComponent);
	Flash->SetRelativeLocation(FVector(0, 0, 90));
	Flash->SetLightColor(FLinearColor(1.f, .62f, .25f));
	Flash->SetAttenuationRadius(1800.f);
	Flash->SetCastShadows(false);
	Flash->SetIntensity(0.f);
}

void ABoom::BeginPlay()
{
	Super::BeginPlay();
	HuntFeel::ShakeAt(this, GetActorLocation(), 5200.f * Size, 1.3f);
	UHuntArt* Art = UHuntArt::Get(this);
	if (!Art) return;
	for (UStaticMeshComponent* C : Puffs) C->SetStaticMesh(Art->Mesh("Puff"));
	for (UStaticMeshComponent* C : Fire) C->SetStaticMesh(Art->Mesh("Flame"));
	Art->PlayAt(this, "S_Crash", GetActorLocation(), 1.f, 12000.f, .6f);
	Art->PlayAt(this, "S_Crumble", GetActorLocation(), 1.f, 9000.f, .8f);
}

void ABoom::Tick(float Dt)
{
	Super::Tick(Dt);
	const float T = FMath::Clamp(GetGameTimeSinceCreation() / Seconds, 0.f, 1.f), Out = 1.f - FMath::Pow(1.f - T, 3.f);
	for (int32 i = 0; i < Puffs.Num(); ++i)
	{
		const FVector Way = FRotator(15.f + (i * 47) % 70, i * 137.5f, 0).Vector();
		Puffs[i]->SetRelativeLocationAndRotation(Way * Out * Size * (190.f + (i % 4) * 60.f) + FVector(0, 0, 60.f + T * 90.f), FRotator(0, i * 50.f + T * 60.f, 0));
		Puffs[i]->SetRelativeScale3D(FVector(FMath::Max(.01f, Size * (.75f + (i % 3) * .16f) * FMath::Sin(PI * FMath::Pow(T, .45f)))));
	}
	const float Hot = FMath::Clamp(1.f - T * 3.2f, 0.f, 1.f);
	for (int32 i = 0; i < Fire.Num(); ++i)
	{
		const FRotator Way(20.f + (i * 31) % 65, i * 36.f, 0);
		Fire[i]->SetRelativeLocationAndRotation(Way.Vector() * Size * 230.f * (1.f - Hot * Hot) + FVector(0, 0, 40), FRotator(Way.Pitch - 90.f, Way.Yaw, 0));
		Fire[i]->SetRelativeScale3D(FVector(FMath::Max(.01f, Size * 2.6f * Hot)));
	}
	Flash->SetIntensity(90000.f * Hot * Size);
}
