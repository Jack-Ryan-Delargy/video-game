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
