#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HuntArms.generated.h"

/** What a hunter holds. Everything but the dart gun is bought, and gone when it is used up. */
UENUM()
enum class EGun : uint8 { Rifle, Net, Rocket, Dynamite };

/** A flying net, a rocket or a stick of dynamite. Each PC flies its own copy; the host decides what it hits. */
UCLASS()
class AGunShot : public AActor
{
	GENERATED_BODY()
public:
	AGunShot();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(Replicated) EGun Sort = EGun::Net;
	static constexpr float Fuse = 2.4f;
private:
	void End(const FVector& Where, bool bBang);
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Visual;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Tail;
	FVector Velocity = FVector::ZeroVector;
	float NextSpark = 0.f;
	int32 Spark = 0;
	bool bLanded = false;
};

/** A cartoon explosion. Every PC makes its own. */
UCLASS()
class ABoom : public AActor
{
	GENERATED_BODY()
public:
	ABoom();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	/** 1 is a rocket. */
	float Size = 1.f;
	static constexpr float Seconds = 1.6f;
private:
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Puffs;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Fire;
	UPROPERTY() TObjectPtr<class UPointLightComponent> Flash;
};
