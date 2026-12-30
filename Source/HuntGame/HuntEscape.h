#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HuntEscape.generated.h"

class AAnimalCharacter;
class UStaticMeshComponent;

/** One of the three things that are missing on the hunters' truck: a wheel, the battery and the steering wheel. */
UCLASS()
class AEscapePart : public AActor
{
	GENERATED_BODY()
public:
	AEscapePart();
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(Replicated) int32 Sort = 0;
	UPROPERTY(Replicated) TObjectPtr<AAnimalCharacter> Carrier;
	/** Where it lies while nobody has it. */
	UPROPERTY(Replicated) FVector_NetQuantize Rest;
	/** Host: puts it down here, or as near as somebody can get. */
	void PutDown(FVector Where);
	bool IsFree() const;
	static const TCHAR* Name(int32 Which);
	/** Hunters see a carried part only from this near. */
	static constexpr float SeenFrom = 1500.f, Reach = 230.f;
	/** Host: a flat, dry place with some room, away from everybody. False if there is none in this part of the map. */
	static bool FindRoom(const UWorld* World, const FVector2D& Low, const FVector2D& High, float Room, float Flat, const TArray<FVector>& Not, float Apart, FVector& Out);
private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Visual;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Shine;
};

/** The hunters' old truck, on the other side of the map. With all its parts and enough time, the animals drive off in it. */
UCLASS()
class AGetaway : public AActor
{
	GENERATED_BODY()
public:
	AGetaway();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	static AGetaway* Get(const UWorld* World);
private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Bits;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Smoke;
	UPROPERTY() TObjectPtr<class UPointLightComponent> Lamp;
	float NextHonk = 0.f, Gone = 0.f;
	int32 Seen = 0, Honk = 0;
	FVector Home = FVector::ZeroVector;
};
