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
	static constexpr float ThrowSpeed = 2500.f, Fall = 1100.f;
private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Visual;
	FVector Velocity;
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
