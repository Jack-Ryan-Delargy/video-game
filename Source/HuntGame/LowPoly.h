#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LowPoly.generated.h"

class UStaticMesh;
class UMaterialInterface;

/** The parts of the leaf picture (T_Leaves, drawn by Tools/make_leaves.py). */
enum class ELeaf : uint8 { Maple, Oval, Pine, Grass, Fern, Litter, Reeds };

/** The small pictures in T_Icons, in the order Tools/make_ui.py draws them. */
enum class EIcon : uint8 { Deer, Hunter, Clock, Dart, Net, Bush, Bounce, Taunt, Lock, Tree, Star, Bolt, Paw, Eye, Aim, Friends, Kangaroo, Goat, Otter, Monkey, Kick, Ram, Fish, Poop, Map, Shuffle, Swing, Drop, Coin, Whistle, Drone, Smoke, Key, Decoy, Food, Reload, Dragon, Wizard, Blink, Spell, Freeze, Flame, Groundhog, Dig, Bear, Lion, Yeti, Gator, Gorilla, Phoenix, Badger, Claw };
/** The icon picture has this many rows of four. */
static constexpr int32 IconRows = 13;

/** Builds smooth, vertex-coloured meshes from simple solids. All of the game's art is made with this. */
struct FLowPoly
{
	TArray<FVector> Verts;   // three per triangle
	TArray<FVector> Norms;   // one per corner: the direction the round surface faces there
	TArray<FColor> Colors;   // one per corner

	/** Flat pictures of leaves. Their normals point away from the middle of the plant, which makes a crown look soft and round. */
	struct FCard { FVector P[4], N[4]; FVector2f UV[4]; FColor Color; };
	TArray<FCard> Cards;
	FName CardMaterial = "M_Leaves";
	/** What stops darts and players: one tight convex shape around each group of corners. */
	TArray<TArray<FVector>> Hulls;

	/** A sheet of squares over the ground. Squares that touch a Fine place are cut into Cut x Cut smaller ones, without gaps to their neighbours. */
	static void Lattice(const FVector2D& Low, float Cell, int32 Nx, int32 Ny, int32 Cut, TArray<FVector>& V, TArray<int32>& T, bool bDown,
		TFunctionRef<float(float, float)> Z, TFunctionRef<bool(const FVector2D&)> Fine, TFunctionRef<bool(const FVector2D&)> Wanted);

	/** Side and Up run from the middle of the card to its edges. The alpha of Color is how much it moves in the wind. */
	void Card(ELeaf Leaf, const FVector& Center, const FVector& Side, const FVector& Up, FColor Color, const FVector& PlantMiddle);
	/** A hollow ball of leaves with small gaps, so that an animal inside shows only in specks. */
	void Crown(ELeaf Leaf, const FVector& Center, const FVector& Radii, int32 Count, float Size, FColor Color, int32 Seed);
	/** Wraps everything added since corner number First in one solid shape. Corners closer together than Gap count once. */
	void Solid(int32 First, float Gap = 4.f);

	/** Adds a triangle facing away from Inside. */
	void Tri(FVector A, FVector B, FVector C, const FVector& Inside, FColor Color);
	/** Adds a triangle of a round surface. */
	void Smooth(const FVector (&P)[3], const FVector (&N)[3], const FColor (&C)[3]);
	/** A curved surface: Shape gives the point for U and V from 0 to 1, Paint its colour. */
	void Sheet(TFunctionRef<FVector(float, float)> Shape, int32 CountU, int32 CountV, const FVector& Inside, TFunctionRef<FColor(float, float)> Paint);
	/** A tree trunk through these points (W is the radius), with roots that spread at the bottom. Darts and players cannot pass it. */
	void Trunk(const TArray<FVector4>& Points, float Roots, FColor Color, int32 Seed);
	void Quad(const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& Inside, FColor Color);
	void Tube(const FVector& A, const FVector& B, float RadiusA, float RadiusB, int32 Sides, FColor Color);
	void Blob(const FVector& Center, const FVector& Radii, FColor Color, float Jitter = 0.f, int32 Seed = 0, FRotator Rot = FRotator::ZeroRotator);
	void Box(const FVector& Center, const FVector& HalfSize, FColor Color, FRotator Rot = FRotator::ZeroRotator);

	/** Clay: soft shapes wait in a list until Melt joins them into one body without seams. */
	struct FClay { FVector A, B; float RadiusA, RadiusB; FQuat Turn; FColor Color; bool bBall, bPaint; };
	TArray<FClay> Clay;
	void SoftBall(const FVector& Center, const FVector& Radii, FColor Color, const FVector& Along = FVector::ForwardVector) { Clay.Add({Center, Radii, 0, 0, FRotationMatrix::MakeFromX(Along).ToQuat(), Color, true, false}); }
	void SoftTube(const FVector& A, const FVector& B, float RadiusA, float RadiusB, FColor Color) { Clay.Add({A, B, RadiusA, RadiusB, FQuat::Identity, Color, false, false}); }
	/** Turns the shape added last into paint: it colours the body where it overlaps it. */
	void AsPaint() { Clay.Last().bPaint = true; }
	/** Blend is how far shapes flow into each other, Cell the size of the triangles, both in cm. */
	void Melt(float Blend, float Cell);

	/** The normal Unreal expects for a triangle with this winding. */
	static FVector Normal(const FVector& A, const FVector& B, const FVector& C) { return ((B - C) ^ (A - C)).GetSafeNormal(); }
	static FColor Shade(FColor C, float Amount);
};

/** Makes one of the models in WildMeshes.cpp. False if it is not one of them. */
bool BuildWildMesh(const FString& Name, FLowPoly& Mesh, FName& Material);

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
