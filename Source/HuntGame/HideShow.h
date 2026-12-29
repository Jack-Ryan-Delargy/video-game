#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WildRig.h"
#include "HideShow.generated.h"

class UStaticMeshComponent;

/**
 * What hunters watch while the animals hide: a small puppet show, far above the map, so that nobody can peek.
 * A hunter tiptoes along with an animal dancing right behind. Whenever the hunter looks back, there is only a bush.
 * Each PC makes its own.
 */
UCLASS()
class AHideShow : public AActor
{
	GENERATED_BODY()
public:
	AHideShow();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
private:
	UStaticMeshComponent* Part(FName Mesh, USceneComponent* Parent, const FVector& Where, float Yaw = 0.f, FVector Scale = FVector(1));
	UPROPERTY() TObjectPtr<class UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<USceneComponent> Man;
	UPROPERTY() TObjectPtr<USceneComponent> Animal;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Torso;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Thigh[2];
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Shin[2];
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Bush;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Limbs;
	TArray<FTransform> Placed;
	FGait Gait;
	float Clock = 0.f, Stride = 0.f, LookBack = 0.f, NextTune = 0.f;
};
