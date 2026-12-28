#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WildRig.h"
#include "Herd.generated.h"

class UInstancedStaticMeshComponent;

/**
 * Wild kangaroos on the savanna, for players to hide among. Where each one is follows from the time on the host's clock,
 * so every PC shows the same herds without sending anything over the network.
 */
UCLASS()
class AHerd : public AActor
{
	GENERATED_BODY()
public:
	AHerd();
	void Join(class AWildWorld* InWorld);
	virtual void Tick(float DeltaSeconds) override;
	static constexpr int32 Herds = 4, Each = 7, Count = Herds * Each;
	/** The one a dart touches first on this stretch, or -1. Along runs from 0 to 1. */
	int32 DartTouches(const FVector& From, const FVector& To, float& Along) const;
	/** Falls asleep until this time on the host's clock. */
	void Down(int32 Index, float Until);
	/** Middle of the nearest herd. */
	FVector Nearest(const FVector& Near) const;
	bool IsAmong(const FVector& Where) const;

private:
	FVector Middle(int32 H, int32 Stop) const;
	FVector Place(int32 Index, float Time) const;
	float Now() const;
	struct FMember { FVector Offset; float Delay, Yaw, Scale, SleepUntil = 0; FVector Where, Last; FGait Gait; float Speed = 0; };
	TArray<FMember> Members;
	/** One set of instances for each kind of body part, and where each bone's instances start. */
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Sets;
	TArray<TArray<FTransform>> Spots, OldSpots;
	TArray<TPair<int32, int32>> Slot;
	UPROPERTY() TObjectPtr<class AWildWorld> World;
};
