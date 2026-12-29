#pragma once
#include "CoreMinimal.h"

enum class EIcon : uint8;

/** The maps. Each has its own animal, and after those comes the beast of each map, in the same order. */
enum class EWild : uint8 { Forest, Savanna, Mountain, Swamp, Jungle, Ruins, Burrow, Bear, Lion, Yeti, Gator, Gorilla, Phoenix, Badger };
static constexpr int32 WildCount = 7, KindCount = 14;
inline bool IsBeastKind(EWild Kind) { return int32(Kind) >= WildCount; }
inline EWild BeastOf(EWild Map) { return EWild(int32(Map) + WildCount); }

/** Everything that makes one map's animal different from the others, apart from its body. Lengths are in cm. */
struct FSpecies
{
	const TCHAR* Map;        // file name of the map
	const TCHAR* MapTitle;
	const TCHAR* Blurb;      // one line for the map menu
	const TCHAR* Name;
	EIcon Icon;
	float Radius, Half, LowHalf;             // the capsule it moves with
	float Sneak, Walk, Sprint, SprintSeconds;
	float Jump, Leap;                        // upwards, and extra speed forwards
	float Turn, Accel, Friction, AirControl;
	float Slope;                             // steepest ground it can walk on, in degrees
	float CameraUp;
	float HzWalk, HzRun, DutyWalk, DutyRun;  // steps of one foot each second, and the part of a step that it stays on the ground
	const TCHAR* Track;
	const TCHAR* Shove;                      // the quick attack: label and what the news says
	const TCHAR* Shoved;
	const TCHAR* Low;                        // what lying low is called
	float Big = 1.f;                         // the body is built this much smaller than it is
};

/** What a body is doing. The numbers from 0 to 1 blend smoothly. */
struct FGait
{
	float Time = 0, Stride = 0, Walk = 0, Run = 0, Air = 0, Rise = 0;   // Rise is the speed upwards
	float Low = 0, Sleep = 0, Shove = 0, Trick = 0, Tree = 0, Swing = 0, Swim = 0;
	float Upright = 0;       // a deer on its back legs, in its hunter costume
	float Dance = 0;         // the taunt
	bool bHolding = false;   // the otter has its fish ready

	// How the body feels its own weight. Move() keeps these up to date.
	FVector2D Way = FVector2D(1, 0);         // which way it goes, seen from its own body
	float Reach = -1, Duty = .5f;            // how far a foot travels under the body while it stands still on the ground. Below 0: made up from Walk and Run
	float Lean = 0, Nod = 0, Turn = 0;       // into a turn; backwards when it speeds up; degrees a second
	float Sink = 0, SinkSpeed = 0;           // a spring: landings push the body down onto its legs
	float Pivot = 0;                         // steps on the spot while it turns
	float Slope[4] = {0, 0, 0, 0};           // the ground under each foot, compared to the ground under the body
	FVector2D LastPush = FVector2D(0, 0), LastSpeed = FVector2D(0, 0);
	float LastYaw = 0, LastRise = 0;
	bool bWasAir = false, bFresh = true;
};

struct FBone { FName Mesh; int32 Parent; FVector At; };

/** Where a dart hit. */
enum class EZone : uint8 { Body, Head, Foot };

/** How a body steps: speeds in cm a second, and what goes with them. */
struct FPace { float Walk, Run, HzWalk, HzRun, DutyWalk, DutyRun; };

namespace WildRig
{
	/** Steps, leans, lands. Call it once a frame. */
	void Move(FGait& G, const FPace& Pace, const FVector& Velocity, float Yaw, bool bAir, float Dt);
	/** Where a foot is, compared to where it stands at rest. It stays behind exactly as fast as the body moves on, then swings forward. Late says how much of a step it is behind the first foot. */
	FVector Foot(const FGait& G, float Late, float Lift, float* StandingFor = nullptr);
	/** Bends a leg of two parts so that its end is at Want, seen from the hip. Bend is 1 for a knee that points forward, -1 for backward. */
	void Leg(const FVector& Want, const FVector& Upper, const FVector& Lower, float Bend, FQuat& OutUpper, FQuat& OutLower);
	inline FPace PaceOf(const FSpecies& S) { return {S.Walk, S.Sprint, S.HzWalk, S.HzRun, S.DutyWalk, S.DutyRun}; }
	const FSpecies& Species(EWild Kind);
	/** Whose skeleton a body has: a deer's, a monkey's, an otter's. */
	EWild Plan(EWild Kind);
	/** The parts of an animal's body. The first is the trunk, placed from the ground between its feet. */
	const TArray<FBone>& Bones(EWild Kind);
	/** Places every part, each relative to its parent. */
	void Pose(EWild Kind, const FGait& G, TArray<FTransform>& Out);
	/** What the taunt does to the whole body: a spin, a hop, a roll onto the back. */
	FTransform Dance(EWild Kind, const FGait& G);
	/** What a dart must touch: a thick line in the space of one part. */
	struct FTarget { int32 Bone; FVector A, B; float Radius; };
	const TArray<FTarget>& Targets(EWild Kind);
	EZone Zone(EWild Kind, int32 Bone);
}
