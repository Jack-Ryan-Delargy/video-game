#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HuntItems.generated.h"

UENUM()
enum class EHuntItem : uint8 { Rifle, Trap };

/** Something a knocked-down hunter dropped. Any hunter picks it up by walking over it. */
UCLASS()
class ADroppedItem : public AActor
{
	GENERATED_BODY()
public:
	ADroppedItem();
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(Replicated) EHuntItem Item = EHuntItem::Rifle;
	/** Animals can steal a dart gun, but not one that an animal has already used up. */
	UPROPERTY(Replicated) bool bCanSteal = true;
	static ADroppedItem* Drop(UWorld* World, FVector Where, EHuntItem Item, bool bCanSteal);
private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Visual;
};

/** What monkeys throw. It flies in an arc, blocks the view of the hunter it hits, and leaves a mess on anything else. */
UCLASS()
class APoop : public AActor
{
	GENERATED_BODY()
public:
	APoop();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	static constexpr float ThrowSpeed = 2300.f, Drop = 900.f;
private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Visual;
	FVector Velocity;
	bool bLanded = false;
};

/** An empty dart gun, thrown at a hunter by an animal that has no idea what else to do with it. */
UCLASS()
class AThrownGun : public AActor
{
	GENERATED_BODY()
public:
	AThrownGun();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	/** It never gets farther than Farthest from the hands that threw it, however high they were. */
	static constexpr float ThrowSpeed = 1900.f, Fall = 1500.f, Farthest = 1500.f;
private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Visual;
	FVector Velocity, Hands = FVector::ZeroVector;
	bool bLanded = false;
};

/** A net on the ground. The first deer to step on it gets tangled. */
UCLASS()
class ANetTrap : public AActor
{
	GENERATED_BODY()
public:
	ANetTrap();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Visual;
};

/** Something tasty. Animals eat it for coins. The best food is near the hunters' camp. */
UCLASS()
class AFood : public AActor
{
	GENERATED_BODY()
public:
	AFood();
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(Replicated) int32 Worth = 2;
	/** Near the hunters' camp. */
	UPROPERTY(Replicated) bool bBest = false;
	/** Host: puts a piece somewhere that an animal can reach. */
	static AFood* Grow(UWorld* World, bool bNearCamp);
private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Visual;
};

/** A cloud that nobody can see through. Animals see only thin puffs, so they still find their way. */
UCLASS()
class ASmoke : public AActor
{
	GENERATED_BODY()
public:
	ASmoke();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	/** Is there smoke between these two places? */
	static bool Blocks(const UWorld* World, const FVector& A, const FVector& B);
	static constexpr float Seconds = 9.f, Radius = 620.f;
private:
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Puffs;
	float Thick() const;
};

/** A hunter's smoke bomb in the groundhogs' small tunnels. The smoke creeps along the tunnel, slower than a groundhog runs. */
UCLASS()
class ATunnelSmoke : public AActor
{
	GENERATED_BODY()
public:
	ATunnelSmoke();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	/** Where it was thrown from, for the flight. */
	UPROPERTY(Replicated) FVector_NetQuantize From;
	/** The smoke around this place in a small tunnel, or null. */
	static const ATunnelSmoke* At(const UWorld* World, const FVector& Where);
	static constexpr float Seconds = 9.f, Flight = .6f, Creep = 330.f, Reach = 950.f;
private:
	/** How far the smoke has come. */
	float Front() const;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Puffs;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Bomb;
	TArray<FVector> Spots;
	bool bBurst = false;
};

/** Lava that a wizard's spell turned into solid rock for a few seconds. */
UCLASS()
class AFrostRock : public AActor
{
	GENERATED_BODY()
public:
	AFrostRock();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	static constexpr float Seconds = 7.f, Radius = 370.f;
	/** Host: the rock at this place, if there is one. */
	static AFrostRock* At(const UWorld* World, const FVector& Where, float Slack = 0.f);
private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Visual;
	float Start = 0.f;
};
