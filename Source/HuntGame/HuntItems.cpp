#include "HuntItems.h"
#include "DeerCharacter.h"
#include "ForestWorld.h"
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
	for (TActorIterator<ADeerCharacter> It(GetWorld()); It; ++It)
		if (It->State == EAnimalState::Free && !It->bInTree && !It->GetCharacterMovement()->IsFalling() && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 100.f)
		{
			if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) GM->Tangle(*It);
			Destroy();
			return;
		}
}
