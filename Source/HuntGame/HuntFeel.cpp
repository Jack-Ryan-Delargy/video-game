#include "HuntFeel.h"
#include "HuntPrefs.h"
#include "LowPoly.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

static float& Wanted()
{
	static float V = FMath::Clamp(HuntPrefs::Get(TEXT("Shake"), 1.f), 0.f, 1.f);
	return V;
}

float HuntFeel::Amount() { return Wanted(); }

void HuntFeel::SetAmount(float Value, bool bSave)
{
	Wanted() = FMath::Clamp(FMath::RoundToFloat(Value * 20.f) / 20.f, 0.f, 1.f);
	HuntPrefs::Set(TEXT("Shake"), Wanted());
	if (bSave) HuntPrefs::Save();
}

AHuntCameraManager* HuntFeel::Mine(const UObject* Context)
{
	const UWorld* W = Context ? Context->GetWorld() : nullptr;
	const APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
	return PC && PC->IsLocalController() ? Cast<AHuntCameraManager>(PC->PlayerCameraManager) : nullptr;
}

void HuntFeel::ShakeAt(const UObject* Context, const FVector& Where, float Radius, float Much)
{
	if (AHuntCameraManager* C = Mine(Context)) C->Shake(Much * FMath::Square(FMath::Clamp(1.f - float(FVector::Dist(C->GetCameraLocation(), Where)) / Radius, 0.f, 1.f)));
}

void HuntFeel::Burst(const UObject* Context, const FVector& Where, const FVector& Way, EBlow Kind, float Size)
{
	UWorld* W = Context ? Context->GetWorld() : nullptr;
	if (!W || W->GetNetMode() == NM_DedicatedServer) return;
	const FTransform T(Where);
	if (AHitBurst* B = W->SpawnActorDeferred<AHitBurst>(AHitBurst::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		B->Kind = Kind;
		B->Way = Way.GetSafeNormal(1e-4f, FVector::UpVector);
		B->Size = Size;
		B->FinishSpawning(T);
	}
}

float AHuntCameraManager::Hurt() const { return HurtMuch * FMath::Clamp(1.f - (GetWorld()->GetTimeSeconds() - HurtAt) / .7f, 0.f, 1.f); }

void AHuntCameraManager::UpdateViewTarget(FTViewTarget& Out, float Dt)
{
	Super::UpdateViewTarget(Out, Dt);
	Trauma = FMath::Max(0.f, Trauma - Dt * 1.5f);
	// A spring, in small steps so that slow PCs get the same swing.
	for (float Remaining = FMath::Min(Dt, .1f); Remaining > 0.f; Remaining -= .008f)
	{
		const float Step = FMath::Min(Remaining, .008f);
		Speed += (Off * -260.f + Speed * -22.f) * Step;
		Off += Speed * Step;
	}
	const float Much = HuntFeel::Amount(), T = GetWorld()->GetTimeSeconds() * 24.f, Now = Trauma * Trauma * Much;
	auto Noise = [T](float Seed) { return FMath::PerlinNoise1D(T + Seed) * 2.f; };
	const FRotator Extra = Off * Much + FRotator(Noise(3.1f) * 3.2f, Noise(57.7f) * 3.2f, Noise(191.3f) * 4.5f) * Now;
	if (Extra.IsNearlyZero(.001f)) return;
	Out.POV.Rotation = (Out.POV.Rotation.Quaternion() * Extra.Quaternion()).Rotator();
	Out.POV.Location += Out.POV.Rotation.RotateVector(FVector(0, Noise(311.f), Noise(433.f)) * 5.f * Now);
}

static const TCHAR* BitOf(EBlow Kind) { return Kind == EBlow::Dart || Kind == EBlow::Foot ? TEXT("SparkBlue") : TEXT("SparkStar"); }

AHitBurst::AHitBurst()
{
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = 1.3f;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
}

void AHitBurst::BeginPlay()
{
	Super::BeginPlay();
	UHuntArt* Art = UHuntArt::Get(this);
	if (!Art) return;
	struct FMix { int32 Sparks, Dust; float Fast, Big, Life; };
	static const FMix Mixes[] = {{6, 2, 330, .8f, .5f}, {5, 3, 260, .7f, .45f}, {14, 2, 560, 1.25f, .9f}, {7, 5, 380, 1.f, .6f}, {12, 8, 620, 1.3f, .8f}, {16, 12, 640, 1.5f, 1.1f}, {0, 5, 170, .7f, .5f}, {0, 4, 210, .32f, .3f}};
	const FMix& M = Mixes[int32(Kind)];
	for (int32 i = 0; i < M.Sparks + M.Dust; ++i)
	{
		const bool bDust = i >= M.Sparks;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(Art->Mesh(bDust ? FName("Puff") : FName(BitOf(Kind))));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetupAttachment(RootComponent);
		C->RegisterComponent();
		C->SetRelativeScale3D(FVector(.001f));
		Shapes.Add(C);
		FBit B;
		const FVector Any = FMath::VRand();
		B.At = Any * (bDust ? 14.f : 6.f) * Size;
		B.Speed = (Any + Way * (Kind == EBlow::Muzzle ? 2.2f : .8f) + FVector(0, 0, bDust ? .1f : .45f)) * M.Fast * Size * FMath::FRandRange(.55f, 1.f) * (bDust ? .45f : 1.f);
		B.Size = M.Big * Size * FMath::FRandRange(.7f, 1.2f) * (bDust ? .11f : 1.f);
		B.Life = M.Life * FMath::FRandRange(.75f, 1.f) + (bDust ? .15f : 0.f);
		B.Turn = FMath::FRandRange(-720.f, 720.f);
		B.bDust = bDust;
		Bits.Add(B);
	}
}

void AHitBurst::Tick(float Dt)
{
	Super::Tick(Dt);
	const float Age = GetGameTimeSinceCreation();
	const AHuntCameraManager* View = HuntFeel::Mine(this);
	for (int32 i = 0; i < Bits.Num(); ++i)
	{
		FBit& B = Bits[i];
		B.Speed *= FMath::Exp(-Dt * (B.bDust ? 5.f : 1.6f));
		if (!B.bDust) B.Speed.Z -= 900.f * Dt;
		B.At += B.Speed * Dt;
		const float T = Age / B.Life, Grow = B.bDust ? FMath::Sin(PI * FMath::Clamp(FMath::Pow(T, .5f), 0.f, 1.f)) : FMath::Clamp(1.f - T, 0.f, 1.f) * FMath::Min(1.f, T * 12.f + .3f);
		Shapes[i]->SetVisibility(T < 1.f);
		const FRotator Turn = View && !B.bDust ? (View->GetCameraRotation().Quaternion() * FRotator(0, 180.f, B.Turn * Age).Quaternion()).Rotator() : FRotator(0, B.Turn * Age * .1f, 0);
		Shapes[i]->SetRelativeLocationAndRotation(B.At, Turn);
		Shapes[i]->SetRelativeScale3D(FVector(FMath::Max(.001f, B.Size * Grow)));
	}
}
