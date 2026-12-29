#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WildRig.h"
#include "HideShow.generated.h"

class UStaticMeshComponent;

/** Where the puppet of a hunter is and what it does right now. Angles in degrees. */
struct FManPose
{
	FVector At = FVector::ZeroVector;
	float Yaw = 90.f;                       // 0 looks to the right, 90 at the audience, 180 to the left
	float Tip = 0.f, Roll = 0.f;            // the whole body: 90 lies on its back, -90 on its nose
	bool bMiddle = false;                   // tips around its belly instead of its feet
	float Lean = 0.f, Look = 0.f, Nod = 0.f, Arms = 0.f;   // forwards is below 0; Look is to its left; Nod and Arms are up
	float Kick = 0.f;                       // legs that wave about
	float Size = 1.f, Squash = 1.f;
	bool bGun = true, bHat = true, bLegs = true, bSneak = false;
};

/** The same for an animal. */
struct FPetPose
{
	FVector At = FVector::ZeroVector;
	float Yaw = 0.f, Tip = 0.f, Roll = 0.f, Size = 1.f, Squash = 1.f;
	float Low = 0.f, Shove = 0.f, Trick = 0.f, Dance = 0.f, Upright = 0.f, Air = 0.f, Swim = 0.f, Tree = 0.f, Sleep = 0.f;
	bool bDressed = false;
};

/**
 * What hunters watch while the animals hide: small puppet shows, far above the map, so that nobody can peek.
 * Every map has its own, and a few go with any animal. They come in a random order, and each comes once before one comes again.
 * A show is a function that places everything for one moment. What it does not place is not on the stage. See HideSkits.cpp.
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
	/** The name of the show that plays now. */
	static FString Title;

private:
	struct FSkit { int32 Map; const TCHAR* Name; float Length; void (AHideShow::*Play)(float T); };   // Map -1: for all
	static const TArray<FSkit>& Skits();
	struct FMan { USceneComponent* Root = nullptr; UStaticMeshComponent *Torso, *Head, *Arms, *Gun, *Thigh[2], *Shin[2]; float Stride = 0, Speed = 0; FVector Last; bool bUsed = false, bWas = false, bHat = true; };
	struct FPet { USceneComponent* Root = nullptr; TArray<UStaticMeshComponent*> Limbs; UStaticMeshComponent *Vest = nullptr, *Hat = nullptr; FGait Gait; FVector Last; bool bUsed = false, bWas = false; };
	struct FProp { UStaticMeshComponent* Mesh = nullptr; bool bUsed = false; };

	UStaticMeshComponent* Part(FName Mesh, USceneComponent* Parent, const FVector& Where);
	USceneComponent* Root();
	// Everything below puts something on the stage for this moment.
	void Man(int32 Id, const FManPose& P);
	void Pet(int32 Id, EWild Kind, const FPetPose& P);
	void Prop(int32 Id, FName Mesh, const FVector& At, FRotator Turn = FRotator::ZeroRotator, FVector Scale = FVector(1));
	void Prop(int32 Id, FName Mesh, const FTransform& Where) { Prop(Id, Mesh, Where.GetTranslation(), Where.Rotator(), Where.GetScale3D()); }
	void Cue(float At, FName Sound, float Volume = .7f);
	void Poof(int32 Id, float At, const FVector& Where, float Size = 1.f);
	/** Where parts of puppets are, seen from the stage. */
	FTransform InHands(int32 Id) const;
	FTransform OnHead(int32 Id) const;
	FTransform Limb(int32 Id, EWild Kind, int32 Bone) const;
	EWild Local() const;

	void Tiptoe(float T); void Chase(float T); void Doors(float T);
	void NewGuy(float T); void Apples(float T); void Mirror(float T);
	void Boxing(float T); void Taxi(float T); void Leapfrog(float T);
	void Again(float T); void Snowball(float T); void Lunch(float T);
	void Fish(float T); void Fishing(float T); void Swimming(float T);
	void Swap(float T); void Dodge(float T); void Stack(float T);
	void Practice(float T); void Birthday(float T); void Sneeze(float T);
	void Whack(float T); void Harvest(float T); void Surf(float T);

	UPROPERTY() TObjectPtr<class UCameraComponent> Camera;
	TMap<int32, FMan> Men;
	TMap<int32, FPet> Pets;
	TMap<FName, FProp> Props;
	int32 Now = -1;
	float Clock = 0.f, Before = 0.f, Step = 0.f, NextTune = 0.f;
};
