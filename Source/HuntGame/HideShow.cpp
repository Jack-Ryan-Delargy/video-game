#include "HideShow.h"
#include "WildWorld.h"
#include "LowPoly.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"

AHideShow::AHideShow()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Camera = CreateDefaultSubobject<UCameraComponent>("Camera");
	Camera->SetupAttachment(RootComponent);
	Camera->SetRelativeLocationAndRotation(FVector(0, 900, 165), FRotator(-3, -90, 0));
	Camera->SetFieldOfView(62.f);
	Camera->bConstrainAspectRatio = false;
	Man = CreateDefaultSubobject<USceneComponent>("Man");
	Man->SetupAttachment(RootComponent);
	Animal = CreateDefaultSubobject<USceneComponent>("Animal");
	Animal->SetupAttachment(RootComponent);
	UPointLightComponent* Lamp = CreateDefaultSubobject<UPointLightComponent>("Lamp");
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetRelativeLocation(FVector(-150, 620, 520));
	Lamp->SetLightColor(FLinearColor(1.f, .84f, .62f));
	Lamp->SetIntensityUnits(ELightUnits::Unitless);
	Lamp->SetIntensity(34.f);
	Lamp->SetAttenuationRadius(2600.f);
}

UStaticMeshComponent* AHideShow::Part(FName Mesh, USceneComponent* Parent, const FVector& Where, float Yaw, FVector Scale)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(UHuntArt::Get(this)->Mesh(Mesh));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetupAttachment(Parent);
	C->SetRelativeLocationAndRotation(Where, FRotator(0, Yaw, 0));
	C->SetRelativeScale3D(Scale);
	C->RegisterComponent();
	return C;
}

void AHideShow::BeginPlay()
{
	Super::BeginPlay();
	Part("Stage", RootComponent, FVector::ZeroVector);
	Torso = Part("HunterTorso", Man, FVector(0, 0, 90));
	Head = Part("HunterHead", Torso, FVector(0, 0, 68));
	UStaticMeshComponent* Arms = Part("HunterArms", Torso, FVector(0, 0, 52));
	Part("Rifle", Arms, FVector(38, 12, -4));
	for (int32 i = 0; i < 2; ++i)
	{
		Thigh[i] = Part("HunterThigh", Man, FVector(0, i ? 11 : -11, 88));
		Shin[i] = Part("HunterShin", Thigh[i], FVector(0, 0, -42));
	}
	const EWild Kind = AWildWorld::Kind;
	for (const FBone& B : WildRig::Bones(Kind)) Limbs.Add(Part(B.Mesh, B.Parent < 0 ? Animal.Get() : static_cast<USceneComponent*>(Limbs[B.Parent].Get()), B.At));
	Bush = Part("Bush0", RootComponent, FVector(0, 0, 38));
}

void AHideShow::Tick(float Dt)
{
	Super::Tick(Dt);
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now > NextTune) { NextTune = Now + 5.6f; if (UHuntArt* Art = UHuntArt::Get(this)) Art->Play2D(this, "S_Tiptoe", .5f); }
	Clock = FMath::Fmod(Clock + Dt, 11.2f);
	// Walk, look back, walk, look back, walk off.
	const bool bLook = (Clock > 3.f && Clock < 4.7f) || (Clock > 7.f && Clock < 8.7f);
	const float Walked = Clock - FMath::Clamp(Clock - 3.f, 0.f, 1.7f) - FMath::Clamp(Clock - 7.f, 0.f, 1.7f), X = -760.f + Walked * 195.f;
	LookBack = FMath::FInterpTo(LookBack, bLook ? 1.f : 0.f, Dt, 11.f);
	if (!bLook) Stride += Dt * 5.2f;

	Man->SetRelativeLocationAndRotation(FVector(X, 0, 0), FRotator(0, LookBack * 165.f, 0));
	const float Go = 1.f - LookBack;
	for (int32 i = 0; i < 2; ++i)   // big, careful, very silly steps
	{
		const float P = Stride + i * PI;
		Thigh[i]->SetRelativeRotation(FRotator(FMath::Sin(P) * 38.f * Go + FMath::Max(0.f, FMath::Cos(P)) * 30.f * Go, 0, 0));
		Shin[i]->SetRelativeRotation(FRotator(-FMath::Max(0.f, FMath::Cos(P)) * 78.f * Go, 0, 0));
	}
	Torso->SetRelativeLocation(FVector(0, 0, 88 + FMath::Abs(FMath::Sin(Stride)) * 6.f * Go));
	Torso->SetRelativeRotation(FRotator(-13.f * Go + 7.f * LookBack, 0, FMath::Sin(Stride) * 5.f * Go));
	Head->SetRelativeRotation(FRotator(0, LookBack * FMath::Sin(Clock * 9.f) * 24.f, 0));

	// The animal has excellent timing.
	const EWild Kind = AWildWorld::Kind;
	const bool bHide = LookBack > .12f;
	const FVector Behind(X - 215.f, 25, 0);
	Gait.Time += Dt;
	Gait.Walk = 1.f;
	Gait.Stride = Stride * 1.3f;
	Gait.Dance = FMath::Fmod(Clock, 3.6f) > 1.1f ? 1.f : 0.f;
	Gait.Upright = Kind == EWild::Forest ? 1.f - Gait.Dance : 0.f;
	const FTransform Dance = WildRig::Dance(Kind, Gait);
	Animal->SetRelativeLocationAndRotation(Behind + Dance.GetTranslation(), Dance.GetRotation());
	WildRig::Pose(Kind, Gait, Placed);
	for (int32 i = 0; i < Limbs.Num(); ++i) { Limbs[i]->SetRelativeTransform(Placed[i]); Limbs[i]->SetVisibility(!bHide); }
	Bush->SetVisibility(bHide);
	const float Pop = 1.f + .3f * FMath::Exp(-FMath::Fmod(FMath::Max(0.f, Clock - (Clock > 7.f ? 7.f : 3.f)), 4.f) * 7.f) * FMath::Sin(Clock * 40.f);
	Bush->SetRelativeLocation(Behind + FVector(0, 0, 38));
	Bush->SetRelativeScale3D(FVector(1.1f, 1.1f, 1.1f * Pop));
}
