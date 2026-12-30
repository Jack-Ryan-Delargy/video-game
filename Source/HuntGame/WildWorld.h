#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WildRig.h"
#include "WildWorld.generated.h"

class UInstancedStaticMeshComponent;
class UProceduralMeshComponent;

/**
 * A whole map: ground, water, plants, hunters' camp, light, weather and animal tracks. The name of the level says which one.
 * Everything is placed from a fixed seed, so every player's PC builds exactly the same place.
 * What the maps look like is in WildMaps.cpp.
 */
UCLASS()
class AWildWorld : public AActor
{
	GENERATED_BODY()
public:
	AWildWorld();
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	static AWildWorld* Get(const UObject* Context);
	/** The map being played. */
	static EWild Kind;
	static EWild KindOf(const FString& MapName);
	static float Height(float X, float Y);
	static float WaterZ();
	/** How deep the water is here, or 0. */
	static float Depth(float X, float Y);
	/** The volcano's river is lava. Its middle, for this X, and the bridges across it. */
	static bool HasLava() { return Kind == EWild::Ruins; }
	static float LavaMiddle(float X) { return 900.f + 750.f * FMath::Sin(X / 2600.f); }
	static constexpr float Bridges[4] = {-6500.f, -2200.f, 2200.f, 6500.f}, BridgeHalf = 620.f;
	/** Do these feet touch lava? Not on a bridge, on frozen rock or in the air. */
	static bool InLava(const FVector& Feet) { return HasLava() && Depth(Feet.X, Feet.Y) > 6.f && Feet.Z < WaterZ() + 6.f; }
	/** The nearest dry place beside the lava, on the same side. */
	static FVector OffLava(const FVector& P, float Gap = 620.f);
	/** Ground, or the top of the water. */
	static FVector Surface(float X, float Y, float Up = 0.f) { return FVector(X, Y, Height(X, Y) + Depth(X, Y) + Up); }
	/** 0 on a clear day, 1 when the map's bad weather is at its worst: fog, dust, a blizzard or rain. The same on every PC. */
	float Weather() const;
	float Blizzard() const { return Kind == EWild::Mountain ? Weather() : 0.f; }
	/** What to call it, and its sound. */
	static const TCHAR* WeatherName();
	static const TCHAR* WeatherNews();
	/** How far animals and hunters can see here and now, compared with a clear day. */
	float Clearness() const;
	static FVector Ground(float X, float Y, float Up = 0.f) { return FVector(X, Y, Height(X, Y) + Up); }
	static FVector GroundNormal(float X, float Y);

	static constexpr float PlayHalfSize = 9000.f;
	static const FVector2D Camp;
	/** One for each animal of the biggest lobby: twelve players, and at least one of them hunts. */
	static constexpr int32 CageCount = 11;
	FVector CageSpot(int32 Index) const;
	/** The cooking pot, a good walk away from the cages. */
	FVector PotSpot() const { return Pot; }

	/** Tracks are drawn locally by each PC from the deer it sees running. Sort: 0 is a footprint, 1 a drop from a dart wound, 2 a glowing print of a dragon that got too hot. */
	void AddTrack(const FVector& Where, float Yaw, int32 Sort);
	static constexpr int32 TrackSorts = 3;
	/** Newest track within Radius of a point, used by the computer-controlled hunter. */
	bool FindFreshTrack(const FVector& Near, float Radius, FVector& Out) const;
	void ClearTracks();
	/** Nearest leafy tree whose trunk is within Radius. Perch is a spot among its leaves, on the side of From. */
	bool FindTree(const FVector& From, float Radius, FVector& Trunk, FVector& Perch) const;

	/** A leafy tree in the direction of Yaw, to swing to. */
	bool FindNextTree(const FVector& From, float Yaw, float Range, FVector& Perch) const;
	/** True inside a bush or in tall grass. */
	bool IsCovered(const FVector& Where) const;
	/** X, Y and radius of everything solid. */
	TArray<FVector> Obstacles;
	UPROPERTY() TObjectPtr<class AHerd> Herd;
	UPrimitiveComponent* GroundBody() const;

	/** Nearest bush whose middle is within Radius. */
	bool FindBush(const FVector& From, float Radius, FVector& Middle) const;

	UPROPERTY(EditAnywhere) int32 Seed = 1207;

private:
	UInstancedStaticMeshComponent* AddInstances(FName Mesh, const TArray<FTransform>& Where, bool bCollide, bool bShadow, float CullDistance);
	void BuildGround();
	void BuildPlants();
	void PlantForest(struct FPlanter& Plant);
	void PlantSavanna(struct FPlanter& Plant);
	void PlantMountain(struct FPlanter& Plant);
	void PlantSwamp(struct FPlanter& Plant);
	void PlantJungle(struct FPlanter& Plant);
	void PlantRuins(struct FPlanter& Plant);
	void PlantBurrow(struct FPlanter& Plant);
	/** Light, sky and fog. */
	void SetMood();
	static FLinearColor GroundColour(const FVector& P);
	FVector PerchOn(const FVector& Tree, const FVector& From) const;
	void BuildCamp();

	FVector Pot = FVector::ZeroVector;
	/** The pot, its fire and its flame. */
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> PotParts[3];
	float PotFall = 0.f;
	TArray<FVector> Trees;   // X, Y, scale
	TArray<FVector> Bushes;
	struct FTrack { FVector Where; float Time; bool bDart; };
	TArray<FTrack> Tracks;
	int32 NextTrack[TrackSorts] = {0, 0, 0};
	float NextTrackSweep = 0.f;
	float FogThickness = .01f, FogMost = .7f, SunBright = 7.f, WeatherSeen = 0.f;
	FLinearColor FogColour = FLinearColor::White;
	bool bSwept = false;
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> Snow[2];
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Storm;
	// Screenshots for unattended tests (-HuntShots=seconds).
	float ShotEvery = 0.f, NextShot = 0.f;
	int32 ShotNumber = 0;
	/** Test pictures of deer hiding in bushes and trees (-HuntPhotos). */
	void NextPhoto();
	/** Pictures of this map's animal in every pose (-HuntPoses). */
	void PosePhoto(int32 N);
	/** For tests: an animal and a hunter walk, run, turn, jump, stop, sneak and go sideways, seen from beside them. */
	void Parade(float Dt);
	float ParadeTime = -1.f, Skid[2] = {0.f, 0.f};
	int32 Standing[2] = {0, 0};
	TMap<USceneComponent*, FVector> OldFeet;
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
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> TrackMeshes[TrackSorts];
	/** The great volcano behind the camp, and its smoke. */
	void BuildVolcano();
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Plumes;
	/** The groundhogs' hill: its ceiling and grass top, walls of loose dirt, plugged holes, and places that glow (W: 0 and 1 mushrooms, 2 a lantern). */
	void BuildBurrow();
	void TickBurrow(float Dt);
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Roof;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> SoftWalls;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Plugs;
	TArray<FVector4> Glows;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Dome;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Clouds;
	float CloudCover = 0.f;
	void BuildClouds();
public:
	/** Stages turn to the sun of the map, and their camera is set for it, so that every show is lit the same way. */
	void LightStage(class AActor* Stage, class UCameraComponent* Eye) const;
private:
	float SkyBright = 3.f, Dark = 0.f;
};
