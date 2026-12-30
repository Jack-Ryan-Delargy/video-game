#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WildRig.h"
#include "HuntLooks.h"
#include "Herd.generated.h"

class UInstancedStaticMeshComponent;

/**
 * Wild animals of the same sort as the players', to hide among. Where each one is follows from the time on the host's clock,
 * so every PC shows the same herds without sending anything over the network. A hunter who shoots too many of them gets run over.
 */
UCLASS()
class AHerd : public AActor
{
	GENERATED_BODY()
public:
	AHerd();
	void Join(class AWildWorld* InWorld);
	virtual void Tick(float DeltaSeconds) override;
	static constexpr int32 Herds = 4;
	int32 Each = 7, Count = Herds * 7;
	/** The one a dart touches first on this stretch, or -1. Along runs from 0 to 1. */
	int32 DartTouches(const FVector& From, const FVector& To, float& Along) const;
	/** Falls asleep until this time on the host's clock. */
	void Down(int32 Index, float Until);
	/** Middle of the nearest herd. */
	FVector Nearest(const FVector& Near) const;
	/** For test pictures: where this one is. */
	FVector Someone(int32 Index) const { return Members[Index % Members.Num()].Where; }
	bool IsAmong(const FVector& Where) const;
	int32 NearestHerd(const FVector& Near) const;
	/** The ones that are awake and this near. */
	void Around(const FVector& Where, float Radius, TArray<int32>& Out) const;
	/** From this time on the herd runs at somebody, until it got them or gives up. */
	void Charge(int32 Herd, AActor* Who, float From);
	bool IsCharging() const { return ChargeHerd >= 0; }
	static constexpr float ChargeSeconds = 13.f, ChargeSpeed = 960.f;

private:
	FVector Middle(int32 H, int32 Stop) const;
	FVector Place(int32 Index, float Time) const;
	float Now() const;
	/** Can a wild animal walk here? */
	static bool IsGood(const FVector& P);
	void FindStops();
	void EndCharge();
	EWild Kind = EWild::Savanna;
	/** Where each herd goes, one place after the other. Empty on the savanna, where it can go anywhere. */
	TArray<FVector> Stops[Herds];
	int32 ChargeHerd = -1;
	TWeakObjectPtr<AActor> ChargeWho;
	float ChargeFrom = 0.f, NextWay = 0.f;
	TArray<FVector> Way;
	struct FMember { FVector Offset; float Delay, Yaw, Scale, SleepUntil = 0; FVector Where, Last; FGait Gait; float Speed = 0; };
	TArray<FMember> Members;
	/** One set of instances for each kind of body part, and where each bone's instances start. */
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Sets;
	TArray<TArray<FTransform>> Spots, OldSpots;
	TArray<TPair<int32, int32>> Slot;
	/** Every herd has every colour the players can have, so that no fur stands out. Each fur has its own sets. */
	int32 FurOf(int32 Index) const { const int32 k = Index % Each; return k < HuntLooks::Furs ? (k + Index / Each) % HuntLooks::Furs : 0; }
	TArray<int32> Turn, Alike;
	int32 Sorts = 0;
	int32 SetOf(int32 Bone, int32 Index) const { return FurOf(Index) * Sorts + Slot[Bone].Key; }
	int32 SpotOf(int32 Bone, int32 Index) const { return Slot[Bone].Value * Alike[FurOf(Index)] + Turn[Index]; }
	UPROPERTY() TObjectPtr<class AWildWorld> World;
};
