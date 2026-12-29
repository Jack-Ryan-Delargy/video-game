#pragma once
#include "CoreMinimal.h"

enum class EIcon : uint8;

/** The maps. Each has its own animal. */
enum class EWild : uint8 { Forest, Savanna, Mountain, Swamp, Jungle, Ruins };
static constexpr int32 WildCount = 6;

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
	float StrideWalk, StrideRun, Step;       // cm for each radian of the walking animation, and for each footprint
	const TCHAR* Track;
	const TCHAR* Shove;                      // the quick attack: label and what the news says
	const TCHAR* Shoved;
	const TCHAR* Low;                        // what lying low is called
};

/** What a body is doing. The numbers from 0 to 1 blend smoothly. */
struct FGait
{
	float Time = 0, Stride = 0, Walk = 0, Run = 0, Air = 0, Rise = 0;   // Rise is the speed upwards
	float Low = 0, Sleep = 0, Shove = 0, Trick = 0, Tree = 0, Swing = 0, Swim = 0;
	float Upright = 0;       // a deer on its back legs, in its hunter costume
	float Dance = 0;         // the taunt
	bool bHolding = false;   // the otter has its fish ready
};

struct FBone { FName Mesh; int32 Parent; FVector At; };

/** Where a dart hit. */
enum class EZone : uint8 { Body, Head, Foot };

namespace WildRig
{
	const FSpecies& Species(EWild Kind);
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
