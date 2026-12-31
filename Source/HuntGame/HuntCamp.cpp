#include "HuntCamp.h"
#include "AnimalCharacter.h"
#include "HuntGameMode.h"
#include "HuntState.h"
#include "HuntLooks.h"
#include "LowPoly.h"
#include "WildWorld.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

// ---- Lunch

ALunch::ALunch()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(10.f);
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = Visual = CreateDefaultSubobject<UStaticMeshComponent>("Visual");
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetMobility(EComponentMobility::Movable);
}

void ALunch::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALunch, Thief);
	DOREPLIFETIME(ALunch, bServed);
}

ALunch* ALunch::Get(const UWorld* World)
{
	for (TActorIterator<ALunch> It(World); It; ++It) if (!It->IsActorBeingDestroyed()) return *It;
	return nullptr;
}

FVector ALunch::Table() { return AWildWorld::Ground(AWildWorld::Camp.X + 150.f, AWildWorld::Camp.Y + 60.f); }

void ALunch::Tick(float Dt)
{
	Super::Tick(Dt);
	const float Now = GetWorld()->GetTimeSeconds();
	if (!Visual->GetStaticMesh()) if (UHuntArt* Art = UHuntArt::Get(this)) Visual->SetStaticMesh(Art->Mesh("Lunch"));
	Visual->SetVisibility(IsValid(Thief) || bServed);
	if (IsValid(Thief)) SetActorLocationAndRotation(Thief->GetActorLocation() + Thief->GetActorForwardVector() * (Thief->Species().Radius + 38.f) + FVector(0, 0, 6.f * FMath::Abs(FMath::Sin(Now * 9.f)) - 12.f), FRotator(6.f * FMath::Sin(Now * 9.f), Thief->GetActorRotation().Yaw + 90.f, 0));   // out in front, where it never blocks the view
	else SetActorLocationAndRotation(Table(), FRotator(0, 25, 0));

	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	if (!GM || !GS || (GS->Phase != EHuntPhase::Hunt && GS->Phase != EHuntPhase::FinalPush)) { if (HasAuthority()) Thief = nullptr; return; }
	if (Thief)
	{
		if (!IsValid(Thief) || !Thief->CanAct() || Thief->IsHurt())
		{
			if (IsValid(Thief)) GS->Announce(Thief->PlayerLabel() + TEXT(" lost the stolen lunch. It is back at the camp"), "S_Tick");
			Thief = nullptr;
		}
		else if (FVector2D::Distance(FVector2D(Thief->GetActorLocation()), AWildWorld::Camp) > SafeDistance)
		{
			GM->EatLunch(Thief);
			Thief = nullptr;
			bServed = false;
			ServeAt = Now + NextServing;
		}
		return;
	}
	if (!bServed)
	{
		if (ServeAt < 0.f) ServeAt = Now + FirstServing;
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It && Now > ServeAt; ++It)   // not while one is waiting for it
			if (!It->bDecoy && It->CanAct() && FVector::Dist2D(It->GetActorLocation(), Table()) < 1000.f) ServeAt = Now + 4.f;
		if (Now > ServeAt) { bServed = true; GS->Announce(TEXT("Lunch is served at the camp"), "S_Tick"); }
		return;
	}
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		if (!It->bDecoy && !It->IsBeast() && It->CanAct() && !It->IsHurt() && !It->bInTree && !It->bBush && FVector::Dist2D(It->GetActorLocation(), Table()) < 150.f)
		{
			Thief = *It;
			GS->Announce(It->PlayerLabel() + TEXT(" stole the lunch! Stop that thief"), "S_Whistle");
			return;
		}
}

// ---- Podium

APodium::APodium()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Camera = CreateDefaultSubobject<UCameraComponent>("Camera");
	Camera->SetupAttachment(RootComponent);
	Camera->SetRelativeLocationAndRotation(FVector(-230, 1130, 250), FRotator(-4, -90, 0));   // the awards are to the left of the stage
	Camera->SetFieldOfView(62.f);
	Camera->bConstrainAspectRatio = false;
	UPointLightComponent* Lamp = CreateDefaultSubobject<UPointLightComponent>("Lamp");
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetRelativeLocation(FVector(-100, 680, 560));
	Lamp->SetLightColor(FLinearColor(1.f, .86f, .66f));
	Lamp->SetIntensityUnits(ELightUnits::Unitless);
	Lamp->SetIntensity(34.f);
	Lamp->SetAttenuationRadius(2800.f);
	Lamp->SetCastShadows(false);
}

UStaticMeshComponent* APodium::Part(FName Mesh, USceneComponent* Parent, const FVector& Where, float Scale)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(UHuntArt::Get(this)->Mesh(Mesh));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetupAttachment(Parent);
	C->SetRelativeLocation(Where);
	C->SetRelativeScale3D(FVector(Scale));
	C->RegisterComponent();
	return C;
}

FVector APodium::Step(int32 Place) const
{
	static const FVector Steps[] = {FVector(0, 0, 105), FVector(-260, 0, 70), FVector(260, 0, 40)};
	return Steps[FMath::Clamp(Place, 0, 2)];
}

FVector APodium::NameSpot(int32 Place) const { return GetActorTransform().TransformPosition(Step(Place) + FVector(0, 118, -24)); }

void APodium::BeginPlay()
{
	Super::BeginPlay();
	if (const AWildWorld* World = AWildWorld::Get(this)) World->LightStage(this, Camera);
	Part("Stage", RootComponent, FVector::ZeroVector);
	Part("Podium", RootComponent, FVector::ZeroVector);
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	const EWild Kind = AWildWorld::Kind;
	for (int32 i = 0; GS && i < FMath::Min(3, GS->Podium.Num()); ++i)
	{
		FFigure& F = Figures.AddDefaulted_GetRef();
		F.bHunter = GS->Podium[i].bHunter;
		F.Gait.Time = i * 1.7f;
		const int32 Look = GS->Podium[i].Look;
		F.Root = NewObject<USceneComponent>(this);
		F.Root->SetupAttachment(RootComponent);
		F.Root->RegisterComponent();
		F.Root->SetRelativeLocation(Step(i));
		if (F.bHunter)
		{
			F.Torso = Part(HuntLooks::Dressed("HunterTorso", Look), F.Root, FVector(0, 0, 90));
			F.Head = Part(HuntLooks::Dressed("HunterHead", Look), F.Torso, FVector(0, 0, 68));
			F.Arms = Part(HuntLooks::Dressed("HunterArms", Look), F.Torso, FVector(0, 0, 52));
			Part("Rifle", F.Arms, FVector(38, 12, -4));
			for (int32 k = 0; k < 2; ++k)
			{
				F.Thigh[k] = Part(HuntLooks::Dressed("HunterThigh", Look), F.Root, FVector(0, k ? 11 : -11, 88));
				F.Shin[k] = Part(HuntLooks::Dressed("HunterShin", Look), F.Thigh[k], FVector(0, 0, -42));
			}
		}
		else for (const FBone& B : WildRig::Bones(Kind)) F.Limbs.Add(Part(HuntLooks::Dressed(B.Mesh, Look), B.Parent < 0 ? F.Root : static_cast<USceneComponent*>(F.Limbs[B.Parent]), B.At));
		if (!F.bHunter && Kind == EWild::Ruins) F.Root->SetRelativeScale3D(FVector(.72f));
	}
	for (int32 i = 0; i < 66; ++i) Paper.Add(Part(*FString::Printf(TEXT("Paper%d"), i % 4), RootComponent, FVector::ZeroVector));
}

void APodium::Tick(float Dt)
{
	Super::Tick(Dt);
	Clock += Dt;
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now > NextTune) { NextTune = Now + 5.6f; if (UHuntArt* Art = UHuntArt::Get(this)) Art->Play2D(this, "S_Tiptoe", .5f); }
	for (int32 i = 0; i < Figures.Num(); ++i)
	{
		FFigure& F = Figures[i];
		const bool bFirst = i == 0;
		F.Gait.Time += Dt;
		const float T = F.Gait.Time;
		if (F.bHunter)
		{
			// The winner kicks and swings its arms. The others only nod along.
			const float Go = bFirst ? 1.f : .12f, Beat = T * 7.f;
			F.Root->SetRelativeRotation(FRotator(0, 90.f + 38.f * Go * FMath::Sin(Beat * .5f), 0));
			F.Torso->SetRelativeLocation(FVector(0, 0, 88 + 9.f * Go * FMath::Abs(FMath::Sin(Beat))));
			F.Torso->SetRelativeRotation(FRotator(0, 0, 13.f * Go * FMath::Sin(Beat)));
			F.Arms->SetRelativeRotation(FRotator(Go * (42.f + 34.f * FMath::Sin(Beat)), 0, 0));
			F.Head->SetRelativeRotation(FRotator((bFirst ? 10.f : 7.f) * FMath::Sin(Beat), 0, 0));
			for (int32 k = 0; k < 2; ++k)
			{
				const float Up = FMath::Max(0.f, FMath::Sin(Beat + k * PI)) * Go;
				F.Thigh[k]->SetRelativeRotation(FRotator(62.f * Up, 0, 0));
				F.Shin[k]->SetRelativeRotation(FRotator(-48.f * Up, 0, 0));
			}
			continue;
		}
		F.Gait.Dance = bFirst ? 1.f : 0.f;
		const FTransform Dance = WildRig::Dance(AWildWorld::Kind, F.Gait);
		F.Root->SetRelativeLocationAndRotation(Step(i) + Dance.GetTranslation(), FRotator(0, 62.f, 0).Quaternion() * Dance.GetRotation());
		WildRig::Pose(AWildWorld::Kind, F.Gait, F.Placed);
		for (int32 k = 0; k < F.Limbs.Num(); ++k) F.Limbs[k]->SetRelativeTransform(F.Placed[k]);
	}
	for (int32 i = 0; i < Paper.Num(); ++i)   // confetti
	{
		const float A = FMath::Frac(i * .618034f), B = FMath::Frac(i * .414214f), Fall = FMath::Fmod(Clock * (95.f + 60.f * B) + A * 700.f, 700.f);
		Paper[i]->SetRelativeLocationAndRotation(FVector(-640.f + 1280.f * B + 26.f * FMath::Sin(Clock * 2.f + i), -200.f + 480.f * FMath::Frac(i * .732f), 700.f - Fall), FRotator(Clock * 190.f + i * 40, i * 77 + Clock * 90.f, Clock * 130.f));
	}
}
