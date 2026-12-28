#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ForestWorld.generated.h"

class UInstancedStaticMeshComponent;
class UProceduralMeshComponent;

/**
 * The whole forest map: ground, creek, trees, hunters' camp, light and animal tracks.
 * Everything is placed from a fixed seed, so every player's PC builds exactly the same forest.
 */
UCLASS()
class AForestWorld : public AActor
{
	GENERATED_BODY()
public:
	AForestWorld();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	static AForestWorld* Get(const UObject* Context);
	static float Height(float X, float Y);
	static FVector Ground(float X, float Y, float Up = 0.f) { return FVector(X, Y, Height(X, Y) + Up); }
	static FVector GroundNormal(float X, float Y);

	static constexpr float PlayHalfSize = 9000.f;
	static const FVector2D Camp;
	FVector CageSpot(int32 Index) const;

	/** Tracks are drawn locally by each PC from the deer it sees running. */
	void AddTrack(const FVector& Where, float Yaw, bool bDartTrail);
	/** Newest track within Radius of a point, used by the computer-controlled hunter. */
	bool FindFreshTrack(const FVector& Near, float Radius, FVector& Out) const;
	void ClearTracks();
	/** Nearest leafy tree whose trunk is within Radius. Perch is a spot among its leaves, on the side of From. */
	bool FindTree(const FVector& From, float Radius, FVector& Trunk, FVector& Perch) const;

	/** Nearest bush whose middle is within Radius. */
	bool FindBush(const FVector& From, float Radius, FVector& Middle) const;

	UPROPERTY(EditAnywhere) int32 Seed = 1207;

private:
	UInstancedStaticMeshComponent* AddInstances(FName Mesh, const TArray<FTransform>& Where, bool bCollide, bool bShadow, float CullDistance);
	void BuildGround();
	void BuildPlants();
	void BuildCamp();

	TArray<FVector> Trees;   // X, Y, scale
	TArray<FVector> Bushes;
	struct FTrack { FVector Where; float Time; bool bDart; };
	TArray<FTrack> Tracks;
	int32 NextTrack[2] = {0, 0};
	float NextTrackSweep = 0.f;
	// Screenshots for unattended tests (-HuntShots=seconds).
	float ShotEvery = 0.f, NextShot = 0.f;
	int32 ShotNumber = 0;
	/** Test pictures of deer hiding in bushes and trees (-HuntPhotos). */
	void NextPhoto();
	int32 Photo = -1;
	/** Fires thousands of test shots and counts those stopped by something that is not drawn there (-HuntShotTest). */
	void ShotTest();
	bool bNextPhoto = false;
	UPROPERTY() TObjectPtr<AActor> Model;
	UPROPERTY() TObjectPtr<AActor> Model2;

	UPROPERTY() TObjectPtr<UProceduralMeshComponent> GroundMesh;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Water;
	UPROPERTY() TObjectPtr<class UDirectionalLightComponent> Sun;
	UPROPERTY() TObjectPtr<class USkyLightComponent> Sky;
	UPROPERTY() TObjectPtr<class USkyAtmosphereComponent> Atmosphere;
	UPROPERTY() TObjectPtr<class UExponentialHeightFogComponent> Fog;
	UPROPERTY() TObjectPtr<class UPostProcessComponent> Post;
	UPROPERTY() TObjectPtr<class UPointLightComponent> FireLight;
	UPROPERTY() TObjectPtr<class UCameraComponent> Overview;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> TrackMeshes[2];
};
