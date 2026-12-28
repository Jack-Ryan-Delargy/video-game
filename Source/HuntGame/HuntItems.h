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
private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Visual;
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
