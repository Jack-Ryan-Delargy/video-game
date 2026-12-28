#include "HuntItems.h"
#include "AnimalCharacter.h"
#include "WildWorld.h"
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
	ADroppedItem::Drop(GetWorld(), To, EHuntItem::Rifle, false);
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
