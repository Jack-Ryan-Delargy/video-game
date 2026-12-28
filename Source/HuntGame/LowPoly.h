#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LowPoly.generated.h"

class UStaticMesh;
class UMaterialInterface;

/** The parts of the leaf picture (T_Leaves, drawn by Tools/make_leaves.py). */
enum class ELeaf : uint8 { Maple, Oval, Pine, Grass, Fern, Litter, Reeds };

/** The small pictures in T_Icons, in the order Tools/make_ui.py draws them. */
enum class EIcon : uint8 { Deer, Hunter, Clock, Dart, Net, Bush, Bounce, Decoy, Lock, Tree, Star, Bolt, Paw, Eye, Aim, Friends };

/** Builds flat-shaded, vertex-coloured meshes from simple solids. All of the game's art is made with this. */
struct FLowPoly
{
	TArray<FVector> Verts;   // three per triangle
	TArray<FColor> Colors;   // one per triangle

	/** Flat pictures of leaves. Their normals point away from the middle of the plant, which makes a crown look soft and round. */
	struct FCard { FVector P[4], N[4]; FVector2f UV[4]; FColor Color; };
	TArray<FCard> Cards;
	/** What stops darts and players: one tight convex shape around each group of corners. */
	TArray<TArray<FVector>> Hulls;

	/** Side and Up run from the middle of the card to its edges. The alpha of Color is how much it moves in the wind. */
	void Card(ELeaf Leaf, const FVector& Center, const FVector& Side, const FVector& Up, FColor Color, const FVector& PlantMiddle);
	/** A hollow ball of leaves with small gaps, so that an animal inside shows only in specks. */
	void Crown(ELeaf Leaf, const FVector& Center, const FVector& Radii, int32 Count, float Size, FColor Color, int32 Seed);
	/** Wraps everything added since corner number First in one solid shape. */
	void Solid(int32 First);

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
	/** For create_assets.py, because editor scripts cannot reach this material input. Does nothing in the finished game. */
	UFUNCTION(BlueprintCallable, Category = Hunt) static void ConnectWind(class UMaterial* Material, class UMaterialExpression* Wind);
	UStaticMesh* Mesh(FName Name);
	/** The triangles of each mesh as drawn, kept only for the shot test (-HuntShotTest). */
	bool bKeepShapes = false;
	TMap<FName, TArray<FVector>> Shapes;
	UMaterialInterface* Material(FName Name);
	class UTexture2D* Picture(FName Name);
	/** For the menus: a picture whose border keeps its size when stretched. Border is a fraction of the picture. */
	const struct FSlateBrush* Brush(FName Name, float Border = 0.f, FLinearColor Tint = FLinearColor::White);
	const struct FSlateBrush* Icon(EIcon Which, float Size, FLinearColor Tint = FLinearColor::White);
	void PlayAt(const UObject* Context, FName Sound, const FVector& Where, float Volume, float Radius, float Pitch = 1.f);
	void Play2D(const UObject* Context, FName Sound, float Volume = 1.f);

private:
	UStaticMesh* Build(const FLowPoly& Data, FName Material);
	class USoundBase* Sound(FName Name);

	UPROPERTY() TMap<FName, TObjectPtr<UStaticMesh>> Meshes;
	UPROPERTY() TMap<FName, TObjectPtr<UMaterialInterface>> Materials;
	UPROPERTY() TMap<FName, TObjectPtr<class UTexture2D>> Pictures;
	TMap<FString, TSharedPtr<struct FSlateBrush>> Brushes;
	UPROPERTY() TMap<FName, TObjectPtr<class USoundBase>> Sounds;
	UPROPERTY() TMap<int32, TObjectPtr<class USoundAttenuation>> Attenuations;
};
