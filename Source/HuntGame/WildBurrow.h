#pragma once
#include "CoreMinimal.h"

/**
 * The groundhogs' map: three quarters of it is a hill full of tunnels, the rest is a farm field on top.
 * No place has a tunnel and a field above each other, so the ground still has one height everywhere, and the tunnels get a separate ceiling.
 */
namespace Burrow
{
	/** South of this line (smaller Y) everything is inside the hill. */
	static constexpr float Edge = 4500.f, Solid = 700.f, Field = 720.f;
	static constexpr int32 Holes = 10, DirtWalls = 3, Walls = 11, Ramps = 5;
	/** A way for groundhogs only, between a burrow and the field. */
	struct FHole { FVector2D Under, Up; };
	extern const FHole Hole[Holes];
	/** A wide tunnel filled with loose dirt. A digging groundhog makes it crumble for a while.
	 * After the first three come the places that are open at first and cave in during the round. With all of them shut every room can still be reached. */
	struct FSoft { FVector2D At; float Yaw; };
	extern const FSoft Wall[Walls];
	extern const float RampX[Ramps];
	/** Where a ramp reaches the field. */
	static constexpr float RampFrom = 4300.f, RampTo = 5900.f;

	float Height(float X, float Y);
	/** The highest point of the tunnel here, or 0 in solid ground. */
	float Ceiling(float X, float Y);
	/** Where the floor turns into a wall, and the wall into the ceiling. */
	bool IsWall(float X, float Y);
	/** Grass on top of the hill. */
	float Cap(float X, float Y);
	FLinearColor Colour(const FVector& P);
	inline bool IsUnder(const FVector& P) { return P.Y < Edge; }
	/** In a tunnel that only a groundhog fits through. */
	bool IsSmall(const FVector& P);
	/** A way into a small tunnel that can be seen from here, the one nearest to a place if there is one. In is just inside. */
	bool Mouth(const FVector& From, float Reach, const FVector* To, FVector& In);
	/** Is there room to stand here? Hunters do not fit into small tunnels. */
	bool IsOpen(float X, float Y, bool bHunter, float Room = 40.f);
	/** The nearest place with room. */
	FVector Open(const FVector& P, bool bHunter);
	FVector Random(const FVector& Near, float Radius, bool bHunter);
	/** The wide tunnels and rooms, for lamps and wooden beams. */
	struct FShape { FVector2D A, B; float R, Top; bool bSmall; };
	const TArray<FShape>& Shapes();
	/** The number of the nearest hole, seen from either side, or -1. bUp says on which side it is. */
	int32 NearHole(const FVector& P, float Reach, bool& bUp);
	FVector HoleSpot(int32 Index, bool bUp);
	/** A place for the animals to start. */
	FVector Start(int32 Index);

	// ---- For computer players
	void BuildNav(const TArray<FVector>& Obstacles);
	/** The way there. Z is 0, or 1 + the number of the hole to go through at that point. */
	void Path(const UWorld* World, const FVector& From, const FVector& To, bool bHunter, const FVector* Avoid, TArray<FVector>& Out, bool bHoles = true);
	/** Can it walk there in a straight line? */
	bool Straight(const UWorld* World, const FVector& From, const FVector& To, bool bHunter);
}
