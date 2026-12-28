#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LowPoly.generated.h"

class UStaticMesh;
class UMaterialInterface;

/** Builds flat-shaded, vertex-coloured meshes from simple solids. All of the game's art is made with this. */
struct FLowPoly
{
	TArray<FVector> Verts;   // three per triangle
	TArray<FColor> Colors;   // one per triangle

	/** Adds a triangle facing away from Inside. */
	void Tri(FVector A, FVector B, FVector C, const FVector& Inside, FColor Color);
	void Quad(const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& Inside, FColor Color);
	void Tube(const FVector& A, const FVector& B, float RadiusA, float RadiusB, int32 Sides, FColor Color);
	void Blob(const FVector& Center, const FVector& Radii, FColor Color, float Jitter = 0.f, int32 Seed = 0, FRotator Rot = FRotator::ZeroRotator);
	void Box(const FVector& Center, const FVector& HalfSize, FColor Color, FRotator Rot = FRotator::ZeroRotator);

	/** The normal Unreal expects for a triangle with this winding. */
	static FVector Normal(const FVector& A, const FVector& B, const FVector& C) { return ((B - C) ^ (A - C)).GetSafeNormal(); }
	static FColor Shade(FColor C, float Amount);
};

/** Creates each mesh once per game and hands out sounds and materials by name. */
UCLASS()
class UHuntArt : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	static UHuntArt* Get(const UObject* Context);
	UStaticMesh* Mesh(FName Name);
	UMaterialInterface* Material(FName Name);
	void PlayAt(const UObject* Context, FName Sound, const FVector& Where, float Volume, float Radius, float Pitch = 1.f);
	void Play2D(const UObject* Context, FName Sound, float Volume = 1.f);

private:
	UStaticMesh* Build(const FLowPoly& Data, FName Material, float CapsuleRadius, float CapsuleHeight, FVector BoxHalf);
	class USoundBase* Sound(FName Name);

	UPROPERTY() TMap<FName, TObjectPtr<UStaticMesh>> Meshes;
	UPROPERTY() TMap<FName, TObjectPtr<UMaterialInterface>> Materials;
	UPROPERTY() TMap<FName, TObjectPtr<class USoundBase>> Sounds;
	UPROPERTY() TMap<int32, TObjectPtr<class USoundAttenuation>> Attenuations;
};
