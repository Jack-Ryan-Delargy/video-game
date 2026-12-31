// The Great Escape: three parts for the hunters' truck, and then the truck.
#include "HuntEscape.h"
#include "AnimalCharacter.h"
#include "HuntGameMode.h"
#include "HuntState.h"
#include "LowPoly.h"
#include "WildBurrow.h"
#include "WildWorld.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

AEscapePart::AEscapePart()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(10.f);
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Visual = CreateDefaultSubobject<UStaticMeshComponent>("Visual");
	Visual->SetupAttachment(RootComponent);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shine = CreateDefaultSubobject<UStaticMeshComponent>("Shine");
	Shine->SetupAttachment(RootComponent);
	Shine->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shine->SetCastShadow(false);
}

void AEscapePart::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEscapePart, Sort);
	DOREPLIFETIME(AEscapePart, Carrier);
	DOREPLIFETIME(AEscapePart, Rest);
}

const TCHAR* AEscapePart::Name(int32 Which) { static const TCHAR* Names[] = {TEXT("wheel"), TEXT("battery"), TEXT("steering wheel")}; return Names[FMath::Clamp(Which, 0, 2)]; }

bool AEscapePart::FindRoom(const UWorld* World, const FVector2D& Low, const FVector2D& High, float Room, float Flat, const TArray<FVector>& Not, float Apart, FVector& Out)
{
	const AWildWorld* W = AWildWorld::Get(World);
	for (int32 Try = 0; Try < 400 && W; ++Try)
	{
		const FVector2D P(FMath::FRandRange(Low.X, High.X), FMath::FRandRange(Low.Y, High.Y));
		if (FVector2D::Distance(P, AWildWorld::Camp) < 2600.f) continue;
		if (AWildWorld::Kind == EWild::Burrow && !Burrow::IsOpen(P.X, P.Y, true, FMath::Min(Room, 130.f))) continue;   // hunters can get there too
		bool bGood = AWildWorld::GroundNormal(P.X, P.Y).Z > Flat && AWildWorld::Depth(P.X, P.Y) <= 2.f;
		for (int32 i = 0; i < 8 && bGood; ++i)
		{
			const FVector E = FVector(P, 0) + FRotator(0, i * 45.f, 0).Vector() * Room;
			bGood = AWildWorld::Depth(E.X, E.Y) <= 2.f && FMath::Abs(AWildWorld::Height(E.X, E.Y) - AWildWorld::Height(P.X, P.Y)) < Room * .35f;
		}
		for (int32 i = 0; i < W->Obstacles.Num() && bGood; ++i) bGood = FVector2D::Distance(P, FVector2D(W->Obstacles[i])) > W->Obstacles[i].Z + Room;
		for (int32 i = 0; i < Not.Num() && bGood; ++i) bGood = FVector2D::Distance(P, FVector2D(Not[i])) > Apart;
		for (TActorIterator<AHuntCharacter> It(World); It && bGood; ++It) bGood = FVector2D::Distance(P, FVector2D(It->GetActorLocation())) > 900.f;
		if (!bGood) continue;
		Out = AWildWorld::Ground(P.X, P.Y);
		return true;
	}
	return false;
}

bool AEscapePart::IsFree() const { return !IsValid(Carrier); }

void AEscapePart::PutDown(FVector P)
{
	const float Limit = AWildWorld::PlayHalfSize - 300.f;
	if (AWildWorld::Kind == EWild::Burrow) P = Burrow::Open(P, true);
	P = AWildWorld::OffLava(P);
	Rest = AWildWorld::Surface(FMath::Clamp(P.X, -Limit, Limit), FMath::Clamp(P.Y, -Limit, Limit));
	SetActorLocation(Rest);
	if (IsValid(Carrier)) Carrier->Loot = nullptr;
	Carrier = nullptr;
	ForceNetUpdate();
}

void AEscapePart::Tick(float Dt)
{
	Super::Tick(Dt);
	const float Now = GetWorld()->GetTimeSeconds();
	if (!Visual->GetStaticMesh())
		if (UHuntArt* Art = UHuntArt::Get(this)) { Visual->SetStaticMesh(Art->Mesh(Sort == 0 ? "CarWheel" : Sort == 1 ? "CarBattery" : "CarSteering")); Shine->SetStaticMesh(Art->Mesh("Stars")); }
	if (HasAuthority() && Carrier)
	{
		// Asleep, tangled up, caught or gone: it stays where that happened.
		if (!IsValid(Carrier) || Carrier->State != EAnimalState::Free || Carrier->IsTangled() || Carrier->IsBeast())
		{
			if (AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>()) if (GS->IsRoundRunning()) GS->Announce(FString::Printf(TEXT("The %s for the truck lies on the ground"), Name(Sort)), "S_Tick");
			PutDown(GetActorLocation());
		}
	}
	if (IsValid(Carrier))
	{
		const float Out = Carrier->Species().Radius + 42.f, Bob = FMath::Abs(FMath::Sin(Now * 8.f));
		SetActorLocationAndRotation(Carrier->GetActorLocation() + Carrier->GetActorForwardVector() * Out + FVector(0, 0, 5.f * Bob - 6.f), FRotator(0, Carrier->GetActorRotation().Yaw + 90.f, 5.f * FMath::Sin(Now * 8.f)));
		Visual->SetVisibility(!Carrier->IsInHole() && !Carrier->IsDiving() && !Carrier->IsDigging());
		Visual->SetRelativeScale3D(FVector(.85f));
		Visual->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
	}
	else
	{
		SetActorLocationAndRotation(Rest, FRotator::ZeroRotator);
		Visual->SetVisibility(true);
		Visual->SetRelativeScale3D(FVector(1.35f));
		Visual->SetRelativeLocationAndRotation(FVector(0, 0, 66 + 9 * FMath::Sin(Now * 2.2f)), FRotator(14, Now * 65.f, 0));
	}
	Shine->SetVisibility(IsFree());
	Shine->SetRelativeLocationAndRotation(FVector(0, 0, 120), FRotator(0, Now * -120.f, 0));
	Shine->SetRelativeScale3D(FVector(1.5f));
}

// ---- The truck

AGetaway::AGetaway()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(2.f);   // it only stands there
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = Body = CreateDefaultSubobject<UStaticMeshComponent>("Body");
	Body->SetMobility(EComponentMobility::Movable);
	Body->SetCollisionProfileName("BlockAll");
	auto Bit = [&](const TCHAR* Name, int32 i, const FVector& Where, FRotator Turn = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("%s%d"), Name, i));
		C->SetupAttachment(Body);
		C->SetRelativeLocationAndRotation(Where, Turn);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return C;
	};
	// The missing ones first: a wheel, the battery under the hood, the steering wheel. Then the three wheels it still has.
	Bits.Add(Bit(TEXT("Bit"), 0, FVector(118, 78, 36)));
	Bits.Add(Bit(TEXT("Bit"), 1, FVector(128, 0, 108)));
	Bits.Add(Bit(TEXT("Bit"), 2, FVector(48, -30, 122), FRotator(-52, 0, 0)));
	Bits.Add(Bit(TEXT("Bit"), 3, FVector(118, -78, 36)));
	Bits.Add(Bit(TEXT("Bit"), 4, FVector(-112, 78, 36)));
	Bits.Add(Bit(TEXT("Bit"), 5, FVector(-112, -78, 36)));
	for (int32 i = 0; i < 6; ++i) { Smoke.Add(Bit(TEXT("Smoke"), i, FVector(-190, 40, 30))); Smoke[i]->SetCastShadow(false); Smoke[i]->SetVisibility(false); }
	Lamp = CreateDefaultSubobject<UPointLightComponent>("Lamp");
	Lamp->SetupAttachment(Body);
	Lamp->SetRelativeLocation(FVector(40, 0, 230));
	Lamp->SetLightColor(FLinearColor(1.f, .35f, .08f));
	Lamp->SetAttenuationRadius(1500.f);
	Lamp->SetCastShadows(false);
	Lamp->SetIntensity(0.f);
}

AGetaway* AGetaway::Get(const UWorld* World)
{
	for (TActorIterator<AGetaway> It(World); It; ++It) if (!It->IsActorBeingDestroyed()) return *It;
	return nullptr;
}

void AGetaway::BeginPlay()
{
	Super::BeginPlay();
	Home = GetActorLocation();
	UHuntArt* Art = UHuntArt::Get(this);
	if (!Art) return;
	Body->SetStaticMesh(Art->Mesh("Getaway"));
	for (int32 i = 0; i < Bits.Num(); ++i) Bits[i]->SetStaticMesh(Art->Mesh(i == 1 ? "CarBattery" : i == 2 ? "CarSteering" : "CarWheel"));
	for (UStaticMeshComponent* C : Smoke) C->SetStaticMesh(Art->Mesh("Puff"));
}

void AGetaway::Tick(float Dt)
{
	Super::Tick(Dt);
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	UHuntArt* Art = UHuntArt::Get(this);
	if (!GS || !Art) return;
	const float Now = GetWorld()->GetTimeSeconds();
	for (int32 i = 0; i < 3; ++i) Bits[i]->SetVisibility(i < GS->PartsIn);
	if (GS->PartsIn > Seen) Art->PlayAt(this, "S_Clang", Home, 1.f, 5000.f, 1.2f);
	Seen = GS->PartsIn;
	const bool bAlarm = GS->Escape == EEscape::Hold && GS->Holders > 0 && GS->IsRoundRunning(), bAway = GS->Escape == EEscape::Away;
	if (bAlarm && Now > NextHonk)
	{
		NextHonk = Now + .62f;
		Art->PlayAt(this, "S_Horn", Home, 1.f, 16000.f, ++Honk % 2 ? 1.55f : 1.25f);
	}
	Lamp->SetIntensity(bAlarm && FMath::Fmod(Now, .5f) < .25f ? 26000.f : 0.f);
	// It rattles on the spot, and off it goes.
	const float Rattle = bAlarm || bAway ? 1.f : 0.f;
	if (bAway) Gone += Dt;
	const FRotator Way = GetActorRotation();
	const FVector Ahead = FRotator(0, Way.Yaw, 0).Vector() * FMath::Min(9000.f, 420.f * Gone * Gone);
	if (bAway)
	{
		const FVector P = Home + Ahead;
		Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetActorLocation(FVector(P.X, P.Y, AWildWorld::Kind == EWild::Burrow || FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) > AWildWorld::PlayHalfSize ? Home.Z : AWildWorld::Height(P.X, P.Y)) + FVector(0, 0, 9.f * FMath::Abs(FMath::Sin(Now * 11.f))));
	}
	for (int32 i = 0; i < 6; ++i)
	{
		if (i != 1 && i != 2) Bits[i]->SetRelativeRotation(FRotator(bAway ? -Gone * 700.f : 0.f, 0, 0));
		const float T = FMath::Frac(Now * 1.1f + i / 6.f);
		Smoke[i]->SetVisibility(Rattle > 0.f);
		Smoke[i]->SetRelativeLocation(FVector(-195.f - T * 150.f, 40.f + 14.f * FMath::Sin(i * 2.f), 34.f + T * 80.f));
		Smoke[i]->SetRelativeScale3D(FVector(.05f + .24f * FMath::Sin(PI * T)));
	}
}
