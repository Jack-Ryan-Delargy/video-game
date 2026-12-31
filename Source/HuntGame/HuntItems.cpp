#include "HuntItems.h"
#include "HuntGame.h"
#include "AnimalCharacter.h"
#include "WildWorld.h"
#include "WildBurrow.h"
#include "HunterCharacter.h"
#include "HuntGameMode.h"
#include "LowPoly.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

ADroppedItem::ADroppedItem()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Visual = CreateDefaultSubobject<UStaticMeshComponent>("Visual");
	Visual->SetupAttachment(RootComponent);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ADroppedItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADroppedItem, Item);
	DOREPLIFETIME(ADroppedItem, bCanSteal);
}

ADroppedItem* ADroppedItem::Drop(UWorld* World, FVector P, EHuntItem Item, bool bCanSteal)
{
	const float Limit = AWildWorld::PlayHalfSize - 300.f;
	if (AWildWorld::Kind == EWild::Burrow) P = Burrow::Open(P, true);
	P = AWildWorld::OffLava(P);   // nobody could pick it up there
	ADroppedItem* D = World->SpawnActor<ADroppedItem>(AWildWorld::Surface(FMath::Clamp(P.X, -Limit, Limit), FMath::Clamp(P.Y, -Limit, Limit)), FRotator::ZeroRotator);
	if (D) { D->Item = Item; D->bCanSteal = bCanSteal; }
	return D;
}

void ADroppedItem::Tick(float Dt)
{
	Super::Tick(Dt);
	const float Now = GetWorld()->GetTimeSeconds();
	if (!Visual->GetStaticMesh())
		if (UHuntArt* Art = UHuntArt::Get(this)) Visual->SetStaticMesh(Art->Mesh(Item == EHuntItem::Rifle ? "Rifle" : "NetTrap"));
	Visual->SetRelativeScale3D(FVector(Item == EHuntItem::Rifle ? 1.3f : .45f));
	Visual->SetRelativeLocationAndRotation(FVector(0, 0, 45 + 8 * FMath::Sin(Now * 3.f)), FRotator(0, Now * 90.f, 0));
	if (!HasAuthority()) return;
	for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
		if (!It->IsDazed() && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 140.f && It->PickUp(Item))
		{
			Destroy();
			return;
		}
	if (Item == EHuntItem::Rifle && bCanSteal)
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
			if (FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 130.f && It->StealGun())
			{
				Destroy();
				return;
			}
}

AThrownGun::AThrownGun()
{
	bReplicates = true;   // each PC then flies its own copy, like a dart
	bAlwaysRelevant = true;
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = 12.f;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Visual = CreateDefaultSubobject<UStaticMeshComponent>("Visual");
	Visual->SetupAttachment(RootComponent);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AThrownGun::BeginPlay()
{
	Super::BeginPlay();
	Hands = GetActorLocation();
	Velocity = GetActorForwardVector() * ThrowSpeed + FVector(0, 0, 190);
	if (UHuntArt* Art = UHuntArt::Get(this)) Visual->SetStaticMesh(Art->Mesh("Rifle"));
}

void AThrownGun::Tick(float Dt)
{
	Super::Tick(Dt);
	if (bLanded) return;
	const FVector From = GetActorLocation();
	Velocity.Z -= Fall * Dt;
	FVector To = From + Velocity * Dt;
	if (FVector::Dist2D(To, Hands) > Farthest)   // that was as far as an animal can throw: from here it only drops
	{
		const FVector Edge = Hands + (To - Hands).GetSafeNormal2D() * Farthest;
		To.X = Edge.X; To.Y = Edge.Y;
		Velocity.X = Velocity.Y = 0.f;
	}
	Visual->AddLocalRotation(FRotator(-1000.f * Dt, 0, 0));   // end over end
	AHunterCharacter* Struck = nullptr;
	for (TActorIterator<AHunterCharacter> It(GetWorld()); It && !Struck; ++It)
	{
		const FVector Middle = It->GetActorLocation();
		FVector A, B;
		FMath::SegmentDistToSegmentSafe(From, To, Middle - FVector(0, 0, 50), Middle + FVector(0, 0, 65), A, B);
		if (FVector::Dist(A, B) < 75.f) { Struck = *It; To = A; }
	}
	FHitResult Wall;
	const bool bWall = !Struck && GetWorld()->LineTraceSingleByObjectType(Wall, From, To, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(NAME_None, false, this));
	if (bWall) To = Wall.ImpactPoint;
	SetActorLocation(To);
	const bool bLost = GetGameTimeSinceCreation() > 6.f;
	if (!Struck && !bWall && !bLost) return;
	bLanded = true;
	SetActorHiddenInGame(true);
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Clang", To, .8f, 3500.f, .8f);
	if (!HasAuthority()) return;
	SetLifeSpan(.3f);
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	AAnimalCharacter* Who = Cast<AAnimalCharacter>(GetInstigator());
	if (Struck && Who && GM) GM->Clonk(Who, Struck);
	// Under the ground it slides to the nearest tunnel. If that is too far, it slides back towards the thrower instead.
	if (AWildWorld::Kind == EWild::Burrow)
	{
		const FVector Hit = To;
		for (float Back = 0.f; Back <= 1.f && FVector::Dist2D(Burrow::Open(To, true), Hands) > Farthest; Back += .1f) To = FMath::Lerp(Hit, Hands, Back);
	}
	const ADroppedItem* Lies = ADroppedItem::Drop(GetWorld(), To, EHuntItem::Rifle, false);
	UE_LOG(LogHunt, Log, TEXT("Thrown gun: flew %.1f m, lies %.1f m away, %.1f m lower"), FVector::Dist2D(To, Hands) / 100.f, Lies ? FVector::Dist2D(Lies->GetActorLocation(), Hands) / 100.f : -1.f, (Hands.Z - To.Z) / 100.f);
}

APoop::APoop()
{
	bReplicates = true;   // each PC then flies its own copy, like a dart
	bAlwaysRelevant = true;
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = 14.f;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Visual = CreateDefaultSubobject<UStaticMeshComponent>("Visual");
	Visual->SetupAttachment(RootComponent);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void APoop::BeginPlay()
{
	Super::BeginPlay();
	Velocity = GetActorForwardVector() * ThrowSpeed + FVector(0, 0, 160);
	if (UHuntArt* Art = UHuntArt::Get(this)) Visual->SetStaticMesh(Art->Mesh("Poop"));
}

void APoop::Tick(float Dt)
{
	Super::Tick(Dt);
	if (bLanded) return;
	const FVector From = GetActorLocation();
	Velocity.Z -= Drop * Dt;
	const FVector To = From + Velocity * Dt;
	Visual->AddLocalRotation(FRotator(-500.f * Dt, 260.f * Dt, 0));
	for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
	{
		const FVector Middle = It->GetActorLocation();
		FVector A, B;
		FMath::SegmentDistToSegmentSafe(From, To, Middle - FVector(0, 0, 50), Middle + FVector(0, 0, 65), A, B);
		if (FVector::Dist(A, B) > 62.f) continue;
		bLanded = true;
		SetActorHiddenInGame(true);
		if (!HasAuthority()) return;
		SetLifeSpan(.3f);
		if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) if (AAnimalCharacter* Who = Cast<AAnimalCharacter>(GetInstigator())) GM->Splat(Who, *It);
		return;
	}
	FHitResult Wall;
	if (GetWorld()->LineTraceSingleByObjectType(Wall, From, To, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(NAME_None, false, this)))
	{
		bLanded = true;
		SetActorLocationAndRotation(Wall.ImpactPoint, FQuat::FindBetweenNormals(FVector::UpVector, Wall.ImpactNormal));
		Visual->SetRelativeRotation(FRotator::ZeroRotator);
		if (UHuntArt* Art = UHuntArt::Get(this)) { Visual->SetStaticMesh(Art->Mesh("Splat")); Art->PlayAt(this, "S_Splat", Wall.ImpactPoint, .7f, 2200.f); }
		return;
	}
	SetActorLocation(To);
}

ANetTrap::ANetTrap()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = Visual = CreateDefaultSubobject<UStaticMeshComponent>("Visual");
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetCastShadow(false);
}

void ANetTrap::BeginPlay()
{
	Super::BeginPlay();
	if (UHuntArt* Art = UHuntArt::Get(this)) Visual->SetStaticMesh(Art->Mesh("NetTrap"));
}

void ANetTrap::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!HasAuthority()) return;
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		if (It->State == EAnimalState::Free && !It->bInTree && !It->GetCharacterMovement()->IsFalling() && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 100.f)
		{
			if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) GM->Tangle(*It);
			Destroy();
			return;
		}
}

// ---- Food

AFood::AFood()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(2.f);   // it only ever appears and goes away
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Visual = CreateDefaultSubobject<UStaticMeshComponent>("Visual");
	Visual->SetupAttachment(RootComponent);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AFood::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFood, Worth);
	DOREPLIFETIME(AFood, bBest);
}

AFood* AFood::Grow(UWorld* World, bool bNearCamp)
{
	const AWildWorld* W = AWildWorld::Get(World);
	if (!W) return nullptr;
	const float Limit = AWildWorld::PlayHalfSize - 900.f;
	for (int32 Try = 0; Try < 40; ++Try)
	{
		const bool bBurrow = AWildWorld::Kind == EWild::Burrow;   // here the best food grows up on the farm
		const FVector2D P = bBurrow ? FVector2D(FMath::FRandRange(-Limit, Limit), bNearCamp ? FMath::FRandRange(Burrow::RampTo - 300.f, Limit) : FMath::FRandRange(-Limit, Burrow::RampFrom - 600.f)) : bNearCamp ? AWildWorld::Camp + FVector2D(FRotator(0, FMath::FRandRange(0.f, 360.f), 0).Vector()) * FMath::FRandRange(1300.f, 2700.f)
			: FVector2D(FMath::FRandRange(-Limit, Limit), FMath::FRandRange(-Limit, Limit));
		if (FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) > Limit) continue;
		const float Away = FVector2D::Distance(P, AWildWorld::Camp);
		if (!bNearCamp && Away < 3000.f) continue;
		if (bBurrow && !Burrow::IsOpen(P.X, P.Y, false, 60.f)) continue;
		if (AWildWorld::GroundNormal(P.X, P.Y).Z < .8f || (AWildWorld::Kind != EWild::Swamp && AWildWorld::Depth(P.X, P.Y) > 5.f)) continue;
		bool bFree = true;
		for (const FVector& O : W->Obstacles) if (FVector2D::DistSquared(P, FVector2D(O.X, O.Y)) < FMath::Square(O.Z + 110.f)) { bFree = false; break; }
		for (TActorIterator<AFood> It(World); It && bFree; ++It) if (FVector2D::Distance(P, FVector2D(It->GetActorLocation())) < 700.f) bFree = false;
		for (TActorIterator<AAnimalCharacter> It(World); It && bFree; ++It) if (!It->bDecoy && !It->IsHeld() && FVector2D::Distance(P, FVector2D(It->GetActorLocation())) < 1300.f) bFree = false;   // no waiting on top of it
		if (!bFree) continue;
		AFood* F = World->SpawnActor<AFood>(AWildWorld::Surface(P.X, P.Y), FRotator::ZeroRotator);
		const AHuntGameState* GS = World->GetGameState<AHuntGameState>();
		if (F) F->Worth = FMath::RoundToInt32((bNearCamp ? 6 : Away < 6000.f ? 3 : 2) * (GS ? GS->FoodRate : 1.f));
		if (F) F->bBest = bNearCamp;
		return F;
	}
	return nullptr;
}

void AFood::Tick(float Dt)
{
	Super::Tick(Dt);
	const float Now = GetWorld()->GetTimeSeconds() + GetActorLocation().X * .01f;
	if (!Visual->GetStaticMesh())
		if (UHuntArt* Art = UHuntArt::Get(this)) Visual->SetStaticMesh(Art->Mesh(AWildWorld::Kind == EWild::Swamp ? FName("Fish") : FName(*FString::Printf(TEXT("Food%d"), int32(AWildWorld::Kind)))));
	Visual->SetRelativeScale3D(FVector(bBest ? 2.1f : 1.3f));
	Visual->SetRelativeLocationAndRotation(FVector(0, 0, 42 + 7 * FMath::Sin(Now * 2.4f)), FRotator(0, Now * 70.f, 0));
	if (!HasAuthority()) return;
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		if (!It->bDecoy && !It->IsBeast() && It->CanAct() && !It->bInTree && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 130.f)
		{
			if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) GM->Eat(*It, Worth, bBest);
			Destroy();
			return;
		}
}

// ---- Smoke

ASmoke::ASmoke()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = Seconds;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	for (int32 i = 0; i < 26; ++i)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Puff%d"), i));
		C->SetupAttachment(RootComponent);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		Puffs.Add(C);
	}
}

void ASmoke::BeginPlay()
{
	Super::BeginPlay();
	UHuntArt* Art = UHuntArt::Get(this);
	if (!Art) return;
	for (UStaticMeshComponent* C : Puffs) C->SetStaticMesh(Art->Mesh("Puff"));
	Art->PlayAt(this, "S_Poof", GetActorLocation(), 1.f, 5000.f);
}

/** Grows quickly, then thins out at the end. */
float ASmoke::Thick() const
{
	const float Age = GetGameTimeSinceCreation();
	return FMath::Clamp(Age / .5f, 0.f, 1.f) * FMath::Clamp((Seconds - Age) / 1.8f, 0.f, 1.f);
}

void ASmoke::Tick(float Dt)
{
	Super::Tick(Dt);
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const bool bAnimal = PC && Cast<AAnimalCharacter>(PC->GetPawn());
	const float Size = Thick(), Age = GetGameTimeSinceCreation();
	for (int32 i = 0; i < Puffs.Num(); ++i)
	{
		const float Out = FMath::Sqrt((i + .5f) / Puffs.Num()) * (Radius - 130.f), Turn = i * 137.5f + Age * (i % 2 ? 9.f : -7.f);
		const FVector Side = FRotator(0, Turn, 0).Vector() * Out * FMath::Min(1.f, Size + .25f);
		Puffs[i]->SetRelativeLocationAndRotation(Side + FVector(0, 0, 60 + (i * 53) % 190 + Age * 9.f), FRotator(0, i * 67.f + Age * 12.f, 0));
		Puffs[i]->SetRelativeScale3D(FVector(FMath::Max(.01f, Size * (bAnimal ? .3f : 1.25f + (i % 4) * .16f))));
	}
}

bool ASmoke::Blocks(const UWorld* World, const FVector& A, const FVector& B)
{
	for (TActorIterator<ASmoke> It(World); It; ++It)
		if (It->Thick() > .5f && FMath::PointDistToSegment(It->GetActorLocation() + FVector(0, 0, 80), A, B) < Radius * .75f) return true;
	return false;
}

// ---- Smoke in a small tunnel

ATunnelSmoke::ATunnelSmoke()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = Seconds;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	auto Part = [&](const FString& Name)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*Name);
		C->SetupAttachment(RootComponent);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		return C;
	};
	for (int32 i = 0; i < 34; ++i) { Puffs.Add(Part(FString::Printf(TEXT("Puff%d"), i))); Puffs[i]->SetVisibility(false); }
	Bomb = Part(TEXT("Bomb"));
}

void ATunnelSmoke::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(ATunnelSmoke, From, COND_InitialOnly);
}

void ATunnelSmoke::BeginPlay()
{
	Super::BeginPlay();
	UHuntArt* Art = UHuntArt::Get(this);
	if (!Art) return;
	for (UStaticMeshComponent* C : Puffs) C->SetStaticMesh(Art->Mesh("Puff"));
	Bomb->SetStaticMesh(Art->Mesh("Puff"));
	Bomb->SetRelativeScale3D(FVector(.12f));
	// Spread along the tunnel, from the bomb outwards.
	const FVector Here = GetActorLocation();
	FRandomStream R(int32(Here.X) * 31 + int32(Here.Y));
	for (int32 i = 0; i < 900 && Spots.Num() < Puffs.Num(); ++i)
	{
		const FVector2D P = FVector2D(Here) + FVector2D(FRotator(0, R.FRandRange(0.f, 360.f), 0).Vector()) * Reach * FMath::Sqrt(R.FRand());
		if (Burrow::IsSmall(FVector(P, 0))) Spots.Add(FVector(P.X, P.Y, Burrow::Height(P.X, P.Y) + R.FRandRange(25.f, 95.f)));
	}
}

float ATunnelSmoke::Front() const { return FMath::Min(Reach, 130.f + Creep * (GetGameTimeSinceCreation() - Flight)); }

void ATunnelSmoke::Tick(float Dt)
{
	Super::Tick(Dt);
	const float Age = GetGameTimeSinceCreation(), T = FMath::Clamp(Age / Flight, 0.f, 1.f);
	const FVector Here = GetActorLocation();
	Bomb->SetVisibility(T < 1.f);
	Bomb->SetWorldLocation(FMath::Lerp(FVector(From), Here, T) + FVector(0, 0, 90.f * T * (1.f - T)));
	if (T < 1.f) return;
	if (!bBurst) { bBurst = true; if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Poof", Here, 1.f, 4000.f); }
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const bool bAnimal = PC && Cast<AAnimalCharacter>(PC->GetPawn());   // they must find the way out
	const float Fade = FMath::Clamp((Seconds - Age) / 1.6f, 0.f, 1.f);
	for (int32 i = 0; i < Puffs.Num() && i < Spots.Num(); ++i)
	{
		const float Size = FMath::Clamp((Front() - FVector::Dist2D(Spots[i], Here)) / 160.f, 0.f, 1.f) * Fade;
		Puffs[i]->SetVisibility(Size > .02f);
		Puffs[i]->SetWorldLocationAndRotation(Spots[i] + FVector(0, 0, 12.f * FMath::Sin(Age * 1.7f + i)), FRotator(0, i * 67.f + Age * 20.f, 0));
		Puffs[i]->SetWorldScale3D(FVector(FMath::Max(.01f, Size * (bAnimal ? .2f : .5f + (i % 4) * .08f))));
	}
}

const ATunnelSmoke* ATunnelSmoke::At(const UWorld* World, const FVector& Where)
{
	if (!Burrow::IsSmall(Where)) return nullptr;
	for (TActorIterator<ATunnelSmoke> It(World); It; ++It)
		if (It->GetGameTimeSinceCreation() > Flight && It->GetGameTimeSinceCreation() < Seconds - 1.2f && FVector::Dist2D(It->GetActorLocation(), Where) < It->Front()) return *It;
	return nullptr;
}

// ---- Frozen lava

AFrostRock::AFrostRock()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = Seconds;
	RootComponent = Visual = CreateDefaultSubobject<UStaticMeshComponent>("Visual");
	Visual->SetCollisionProfileName("BlockAll");
	Visual->SetMobility(EComponentMobility::Movable);
}

void AFrostRock::BeginPlay()
{
	Super::BeginPlay();
	Start = GetWorld()->GetTimeSeconds();
	if (UHuntArt* Art = UHuntArt::Get(this)) { Visual->SetStaticMesh(Art->Mesh("FrostRock")); Art->PlayAt(this, "S_Freeze", GetActorLocation(), 1.f, 6000.f); }
}

void AFrostRock::Tick(float Dt)
{
	Super::Tick(Dt);
	// It shakes before it melts.
	const float Age = GetWorld()->GetTimeSeconds() - Start, Shake = FMath::Clamp(Age - Seconds + 1.6f, 0.f, 1.6f);
	if (Shake > 0.f) Visual->SetWorldRotation(FRotator(FMath::Sin(Age * 43.f) * Shake * .35f, GetActorRotation().Yaw, FMath::Cos(Age * 37.f) * Shake * .35f));
}

AFrostRock* AFrostRock::At(const UWorld* World, const FVector& Where, float Slack)
{
	for (TActorIterator<AFrostRock> It(World); It; ++It) if (FVector::Dist2D(It->GetActorLocation(), Where) < Radius + Slack) return *It;
	return nullptr;
}
