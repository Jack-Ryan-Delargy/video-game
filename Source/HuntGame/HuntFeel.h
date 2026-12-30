#pragma once
#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Actor.h"
#include "HuntFeel.generated.h"

class UStaticMeshComponent;

/** How a hit looks, sounds and shakes. */
UENUM()
enum class EBlow : uint8 { Dart, Foot, Head, Knock, Heavy, Flat, Dust, Muzzle };

/** Shakes and nudges the view. Aiming uses the real view, so this never moves a shot. */
UCLASS()
class AHuntCameraManager : public APlayerCameraManager
{
	GENERATED_BODY()
public:
	virtual void UpdateViewTarget(FTViewTarget& Out, float Dt) override;
	/** 0 to 1. Shakes add up to 1 and fade within a second. */
	void Shake(float Much) { Trauma = FMath::Min(1.f, Trauma + Much); }
	/** A push of the view in degrees (up, right, roll), which springs back. */
	void Nudge(const FRotator& Push) { Speed += Push * 28.f; }
	/** 0 to 1, for the red edges of the screen. */
	float Hurt() const;
	float HurtAt = -10.f, HurtMuch = 0.f;
	/** Where the hit came from, as a direction in the world. */
	float HurtYaw = 0.f;
private:
	float Trauma = 0.f;
	FRotator Off = FRotator::ZeroRotator, Speed = FRotator::ZeroRotator;
};

/** Stars, dust and bits that fly from a hit. Every PC makes its own. */
UCLASS()
class AHitBurst : public AActor
{
	GENERATED_BODY()
public:
	AHitBurst();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	EBlow Kind = EBlow::Dart;
	FVector Way = FVector::UpVector;
	float Size = 1.f;
private:
	struct FBit { FVector At, Speed; float Size, Life, Turn; bool bDust; };
	TArray<FBit> Bits;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Shapes;
};

namespace HuntFeel
{
	/** The player at this PC, if any. */
	AHuntCameraManager* Mine(const UObject* Context);
	/** Shakes the view of whoever is near enough. */
	void ShakeAt(const UObject* Context, const FVector& Where, float Radius, float Much);
	void Burst(const UObject* Context, const FVector& Where, const FVector& Way, EBlow Kind, float Size = 1.f);
	/** How much of all this the player wants, 0 to 1. */
	float Amount();
	void SetAmount(float Value, bool bSave);
}
