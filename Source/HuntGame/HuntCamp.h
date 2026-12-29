#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WildRig.h"
#include "HuntCamp.generated.h"

class UStaticMeshComponent;
class AAnimalCharacter;

/** The hunters' lunch, beside the campfire. An animal that gets away with it earns coins, but every hunter sees who has it. */
UCLASS()
class ALunch : public AActor
{
	GENERATED_BODY()
public:
	ALunch();
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	static ALunch* Get(const UWorld* World);
	static FVector Table();
	/** Far enough from the camp to eat in peace. */
	static constexpr float SafeDistance = 3500.f, NextServing = 60.f;
	/** Seconds into the hunt before there is anything to steal, so that nobody waits beside the table. */
	static constexpr float FirstServing = 20.f;
	UPROPERTY(Replicated) TObjectPtr<AAnimalCharacter> Thief;
	UPROPERTY(Replicated) bool bServed = false;
private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Visual;
	float ServeAt = -1.f;
};

/** After a round: the three best players on a stage, and the winner dances. Each PC makes its own, far above the map. */
UCLASS()
class APodium : public AActor
{
	GENERATED_BODY()
public:
	APodium();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	/** Under the feet of number 0, 1 or 2, for the name. */
	FVector NameSpot(int32 Place) const;
	static constexpr float Seconds = 11.f;
private:
	struct FFigure
	{
		USceneComponent* Root = nullptr;
		UStaticMeshComponent *Torso = nullptr, *Head = nullptr, *Arms = nullptr, *Thigh[2] = {}, *Shin[2] = {};
		TArray<UStaticMeshComponent*> Limbs;
		TArray<FTransform> Placed;
		FGait Gait;
		bool bHunter = false;
	};
	UStaticMeshComponent* Part(FName Mesh, USceneComponent* Parent, const FVector& Where, float Scale = 1.f);
	FVector Step(int32 Place) const;
	TArray<FFigure> Figures;   // every component in here is also a component of this actor, which keeps it alive
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Paper;
	UPROPERTY() TObjectPtr<class UCameraComponent> Camera;
	float Clock = 0.f, NextTune = 0.f;
};
