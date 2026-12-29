#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WildBeasts.generated.h"

/** What the yeti throws: as big as a hunter, and it bowls over everybody near the place where it lands. */
UCLASS()
class ASnowball : public AActor
{
	GENERATED_BODY()
public:
	ASnowball();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	static constexpr float ThrowSpeed = 2500.f, Drop = 1050.f, Size = 78.f, Reach = 330.f;
private:
	void Burst(const FVector& Where);
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Visual;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Bits;
	TArray<FVector> Fly;
	FVector Velocity;
	bool bLanded = false;
};

/** The tunnel of the giant badger: two holes in the walls of the hill. Whoever walks into one comes out of the other, hunters too. */
UCLASS()
class ABadgerWay : public AActor
{
	GENERATED_BODY()
public:
	ABadgerWay();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	/** The ends, on the ground, and the directions that lead out of them. */
	UPROPERTY(Replicated) FVector_NetQuantize A;
	UPROPERTY(Replicated) FVector_NetQuantize B;
	UPROPERTY(Replicated) float YawA = 0.f;
	UPROPERTY(Replicated) float YawB = 0.f;
	static constexpr float Seconds = 40.f, Longest = 3600.f;
	/** The far side of the wall that the badger looks at. */
	static bool Find(const FVector& From, float Yaw, FVector& Near, FVector& Far);
	void Through(class AHuntCharacter* Who, bool bFromA);
private:
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Ends;
	TMap<TWeakObjectPtr<AActor>, float> Rested;
};
