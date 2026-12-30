#include "WildRig.h"
#include "LowPoly.h"

const FSpecies& WildRig::Species(EWild Kind)
{
	static const FSpecies All[KindCount] = {
		{TEXT("Forest"), TEXT("Autumn forest"), TEXT("Deer hide in bushes and up trees"), TEXT("Deer"), EIcon::Deer, 42, 68, 43, 200, 480, 960, 5, 640, 260, 420, 2600, 8, .25f, 52, 95, 2.5f, 2.7f, .5f, .29f, TEXT("Hoofprint"), TEXT("Headbutt"), TEXT("headbutted"), TEXT("Lie low")},
		{TEXT("Savanna"), TEXT("Savanna"), TEXT("Kangaroos vanish into tall grass and wild herds"), TEXT("Kangaroo"), EIcon::Kangaroo, 40, 74, 50, 190, 470, 980, 6, 820, 330, 1500, 12000, 16, .9f, 52, 100, 2.1f, 2.5f, .38f, .28f, TEXT("Rooprint"), TEXT("Punch"), TEXT("punched"), TEXT("Graze")},
		{TEXT("Mountain"), TEXT("Snowy mountain"), TEXT("Goats climb cliffs, but leave footprints until a blizzard"), TEXT("Mountain goat"), EIcon::Goat, 40, 62, 42, 200, 470, 900, 6, 760, 240, 560, 3600, 9, .35f, 84, 90, 2.6f, 2.8f, .48f, .28f, TEXT("Snowprint"), TEXT("Headbutt"), TEXT("headbutted"), TEXT("Lie low")},
		{TEXT("Swamp"), TEXT("Foggy swamp"), TEXT("Otters race through water, which hides their tracks"), TEXT("Otter"), EIcon::Otter, 32, 36, 32, 190, 430, 780, 5, 600, 220, 720, 4200, 9, .4f, 58, 80, 3.6f, 4.4f, .5f, .35f, TEXT("Pawprint"), TEXT("Tackle"), TEXT("tackled"), TEXT("Dive")},
		{TEXT("Jungle"), TEXT("Jungle"), TEXT("Monkeys swing from tree to tree, armed with poop"), TEXT("Monkey"), EIcon::Monkey, 32, 50, 36, 180, 390, 730, 5, 700, 240, 720, 4200, 9, .5f, 56, 90, 2.9f, 3.4f, .5f, .32f, TEXT("Pawprint"), TEXT("Slap"), TEXT("slapped"), TEXT("Lie low")},
		{TEXT("Ruins"), TEXT("Volcano"), TEXT("Dragons bathe in lava. Wizards freeze it, or fly"), TEXT("Dragon"), EIcon::Dragon, 42, 66, 44, 190, 460, 920, 5, 820, 260, 480, 3000, 9, .6f, 52, 100, 2.5f, 2.7f, .5f, .29f, TEXT("Pawprint"), TEXT("Tail whip"), TEXT("whipped"), TEXT("Curl up")},
		{TEXT("Burrow"), TEXT("Groundhog hill"), TEXT("Groundhogs dig, and pop up right under hunters"), TEXT("Groundhog"), EIcon::Groundhog, 34, 38, 34, 180, 400, 720, 5, 610, 220, 720, 4200, 9, .4f, 58, 78, 3.7f, 4.5f, .5f, .35f, TEXT("Pawprint"), TEXT("Tackle"), TEXT("tackled"), TEXT("Lie low")},
		// The beasts. Their skeletons are the size of the others, and Big makes them what they are.
		{TEXT("Forest"), TEXT(""), TEXT(""), TEXT("Bear"), EIcon::Bear, 62, 86, 86, 200, 470, 860, 8, 560, 200, 330, 2600, 7, .25f, 56, 130, 2.0f, 2.3f, .5f, .32f, TEXT("Pawprint"), TEXT("Swipe"), TEXT("mauled"), TEXT(""), 1.36f},
		{TEXT("Savanna"), TEXT(""), TEXT(""), TEXT("Lion"), EIcon::Lion, 54, 78, 78, 200, 480, 930, 8, 640, 260, 420, 3000, 8, .3f, 56, 120, 2.2f, 2.5f, .5f, .3f, TEXT("Pawprint"), TEXT("Bite"), TEXT("bit"), TEXT(""), 1.22f},
		{TEXT("Mountain"), TEXT(""), TEXT(""), TEXT("Yeti"), EIcon::Yeti, 60, 112, 112, 200, 450, 780, 8, 720, 200, 360, 2600, 8, .3f, 78, 150, 1.6f, 2.0f, .52f, .36f, TEXT("Snowprint"), TEXT("Slam"), TEXT("slammed"), TEXT(""), 1.95f},
		{TEXT("Swamp"), TEXT(""), TEXT(""), TEXT("Alligator"), EIcon::Gator, 58, 60, 60, 200, 430, 800, 8, 480, 180, 300, 3000, 8, .3f, 56, 140, 2.2f, 2.9f, .5f, .38f, TEXT("Pawprint"), TEXT("Bite"), TEXT("bit"), TEXT(""), 1.9f},
		{TEXT("Jungle"), TEXT(""), TEXT(""), TEXT("Gorilla"), EIcon::Gorilla, 60, 98, 98, 200, 470, 850, 8, 760, 220, 420, 3000, 8, .4f, 58, 140, 1.9f, 2.4f, .5f, .32f, TEXT("Pawprint"), TEXT("Punch"), TEXT("punched"), TEXT(""), 1.75f},
		{TEXT("Ruins"), TEXT(""), TEXT(""), TEXT("Phoenix"), EIcon::Phoenix, 48, 74, 74, 200, 440, 800, 8, 760, 260, 420, 3000, 8, .8f, 58, 130, 2.4f, 2.8f, .5f, .36f, TEXT("Pawprint"), TEXT("Peck"), TEXT("pecked"), TEXT(""), 1.f},
		{TEXT("Burrow"), TEXT(""), TEXT(""), TEXT("Giant badger"), EIcon::Badger, 62, 64, 64, 200, 450, 830, 8, 540, 200, 380, 3000, 8, .3f, 58, 110, 2.4f, 3.0f, .5f, .36f, TEXT("Pawprint"), TEXT("Swipe"), TEXT("mauled"), TEXT(""), 1.85f},
	};
	return All[int32(Kind)];
}

EWild WildRig::Plan(EWild Kind)
{
	switch (Kind)
	{
	case EWild::Mountain: case EWild::Ruins: case EWild::Bear: case EWild::Lion: return EWild::Forest;
	case EWild::Burrow: case EWild::Gator: case EWild::Badger: return EWild::Swamp;
	case EWild::Yeti: case EWild::Gorilla: return EWild::Jungle;
	default: return Kind;
	}
}

const TArray<FBone>& WildRig::Bones(EWild Kind)
{
	static TArray<FBone> All[KindCount];
	TArray<FBone>& B = All[int32(Kind)];
	if (B.Num()) return B;
	auto Pair = [&](FName Mesh, int32 Parent, FVector At, bool bEachParent = false)
	{
		for (int32 i = 0; i < 2; ++i) B.Add({Mesh, Parent + (bEachParent ? i : 0), FVector(At.X, i ? At.Y : -At.Y, At.Z)});
	};
	switch (Kind)
	{
	case EWild::Forest:
		B = {{"DeerBody", -1, FVector(0, 0, 105)}, {"DeerNeck", 0, FVector(52, 0, 12)}, {"DeerHead", 1, FVector(30, 0, 48)}, {"DeerTail", 0, FVector(-70, 0, 14)}};
		Pair("DeerThigh", 0, FVector(42, 14, -10)); Pair("DeerThigh", 0, FVector(-42, 14, -10));
		for (int32 i = 0; i < 4; ++i) B.Add({"DeerShin", 4 + i, FVector(0, 0, -48)});
		break;
	case EWild::Savanna:
		B = {{"RooBody", -1, FVector(0, 0, 80)}, {"RooHead", 0, FVector(36, 0, 56)}, {"RooTail", 0, FVector(-22, 0, -8)}, {"RooTailTip", 2, FVector(-56, 0, -26)}};
		Pair("RooArm", 0, FVector(33, 15, 38)); Pair("RooThigh", 0, FVector(-2, 17, -4)); Pair("RooShin", 6, FVector(30, 3, -24), true); Pair("RooFoot", 8, FVector(-36, 0, -36), true);
		break;
	case EWild::Mountain:
		B = {{"GoatBody", -1, FVector(0, 0, 92)}, {"GoatNeck", 0, FVector(46, 0, 12)}, {"GoatHead", 1, FVector(22, 0, 34)}, {"GoatTail", 0, FVector(-60, 0, 18)}};
		Pair("GoatThigh", 0, FVector(36, 15, -10)); Pair("GoatThigh", 0, FVector(-36, 15, -10));
		for (int32 i = 0; i < 4; ++i) B.Add({"GoatShin", 4 + i, FVector(0, 0, -41)});
		break;
	case EWild::Swamp:
		B = {{"OtterBody", -1, FVector(12, 0, 32)}, {"OtterHip", 0, FVector(-32, 0, 0)}, {"OtterHead", 0, FVector(30, 0, 12)}, {"OtterTail", 1, FVector(-32, 0, -2)}};
		Pair("OtterLeg", 0, FVector(12, 14, -8)); Pair("OtterLeg", 1, FVector(-12, 15, -8));
		B.Add({"Fish", 2, FVector(31, 0, -3)});
		break;
	case EWild::Burrow:   // built like the otter, but shorter and much fatter
		B = {{"HogBody", -1, FVector(9, 0, 33)}, {"HogHip", 0, FVector(-26, 0, 0)}, {"HogHead", 0, FVector(25, 0, 11)}, {"HogTail", 1, FVector(-26, 0, 0)}};
		Pair("HogLeg", 0, FVector(10, 15, -9)); Pair("HogLeg", 1, FVector(-6, 16, -9));
		break;
	case EWild::Jungle:
		B = {{"MonkeyBody", -1, FVector(0, 0, 54)}, {"MonkeyHead", 0, FVector(14, 0, 50)}, {"MonkeyTail", 0, FVector(-14, 0, 2)}, {"MonkeyTailTip", 2, FVector(-38, 0, 14)}};
		Pair("MonkeyArm", 0, FVector(8, 17, 36)); Pair("MonkeyHand", 4, FVector(0, 0, -28), true); Pair("MonkeyThigh", 0, FVector(0, 10, -3)); Pair("MonkeyShin", 8, FVector(0, 0, -24), true);
		break;
	case EWild::Ruins:   // the first twelve are in the same order as a deer's
		B = {{"DragonBody", -1, FVector(0, 0, 96)}, {"DragonNeck", 0, FVector(44, 0, 12)}, {"DragonHead", 1, FVector(28, 0, 46)}, {"DragonTail", 0, FVector(-54, 0, 2)}};
		Pair("DragonThigh", 0, FVector(34, 17, -12)); Pair("DragonThigh", 0, FVector(-34, 18, -12));
		for (int32 i = 0; i < 4; ++i) B.Add({"DragonShin", 4 + i, FVector(0, 0, -42)});
		B.Append({{"DragonTailTip", 3, FVector(-46, 0, -8)}, {"DragonWingL", 0, FVector(16, -13, 23)}, {"DragonWingR", 0, FVector(16, 13, 23)}, {"DragonTipL", 13, FVector(6, -66, 12)}, {"DragonTipR", 14, FVector(6, 66, 12)}});
		break;
	case EWild::Bear:
		B = {{"BearBody", -1, FVector(0, 0, 84)}, {"BearNeck", 0, FVector(46, 0, 8)}, {"BearHead", 1, FVector(24, 0, 10)}, {"BearTail", 0, FVector(-62, 0, 12)}};
		Pair("BearThigh", 0, FVector(36, 21, -12)); Pair("BearThigh", 0, FVector(-40, 20, -12));
		for (int32 i = 0; i < 4; ++i) B.Add({"BearShin", 4 + i, FVector(0, 0, -36)});
		break;
	case EWild::Lion:
		B = {{"LionBody", -1, FVector(0, 0, 90)}, {"LionNeck", 0, FVector(46, 0, 12)}, {"LionHead", 1, FVector(20, 0, 16)}, {"LionTail", 0, FVector(-60, 0, 8)}};
		Pair("LionThigh", 0, FVector(38, 16, -10)); Pair("LionThigh", 0, FVector(-42, 15, -10));
		for (int32 i = 0; i < 4; ++i) B.Add({"LionShin", 4 + i, FVector(0, 0, -40)});
		break;
	case EWild::Yeti:
		B = {{"YetiBody", -1, FVector(0, 0, 54)}, {"YetiHead", 0, FVector(8, 0, 48)}, {"BeastNub", 0, FVector(0)}, {"BeastNub", 2, FVector(0)}};
		Pair("YetiArm", 0, FVector(2, 25, 36)); Pair("YetiHand", 4, FVector(0, 0, -28), true); Pair("YetiThigh", 0, FVector(0, 12, -3)); Pair("YetiShin", 8, FVector(0, 0, -24), true);
		break;
	case EWild::Gorilla:
		B = {{"GorillaBody", -1, FVector(0, 0, 54)}, {"GorillaHead", 0, FVector(14, 0, 48)}, {"BeastNub", 0, FVector(0)}, {"BeastNub", 2, FVector(0)}};
		Pair("GorillaArm", 0, FVector(6, 25, 36)); Pair("GorillaHand", 4, FVector(0, 0, -28), true); Pair("GorillaThigh", 0, FVector(0, 12, -3)); Pair("GorillaShin", 8, FVector(0, 0, -24), true);
		break;
	case EWild::Gator:
		B = {{"GatorBody", -1, FVector(12, 0, 31)}, {"GatorHip", 0, FVector(-32, 0, 0)}, {"GatorHead", 0, FVector(30, 0, 6)}, {"GatorTail", 1, FVector(-30, 0, -2)}};
		Pair("GatorLeg", 0, FVector(12, 18, -7)); Pair("GatorLeg", 1, FVector(-10, 18, -7));
		B.Append({{"GatorJaw", 2, FVector(4, 0, -5)}, {"GatorTailTip", 3, FVector(-40, 0, 0)}});
		break;
	case EWild::Badger:
		B = {{"BadgerBody", -1, FVector(12, 0, 33)}, {"BadgerHip", 0, FVector(-30, 0, 0)}, {"BadgerHead", 0, FVector(28, 0, 8)}, {"BadgerTail", 1, FVector(-28, 0, 2)}};
		Pair("BadgerLeg", 0, FVector(10, 17, -9)); Pair("BadgerLeg", 1, FVector(-8, 17, -9));
		break;
	case EWild::Phoenix:
		B = {{"PhoenixBody", -1, FVector(0, 0, 92)}, {"PhoenixNeck", 0, FVector(30, 0, 16)}, {"PhoenixHead", 1, FVector(16, 0, 32)}, {"PhoenixTail", 0, FVector(-36, 0, 2)}};
		Pair("PhoenixThigh", 0, FVector(-2, 13, -16)); Pair("PhoenixShin", 4, FVector(0, 0, -34), true);
		B.Append({{"PhoenixWingL", 0, FVector(14, -16, 16)}, {"PhoenixWingR", 0, FVector(14, 16, 16)}, {"PhoenixTipL", 8, FVector(0, -78, 0)}, {"PhoenixTipR", 9, FVector(0, 78, 0)}});
		break;
	}
	return B;
}

const TArray<WildRig::FTarget>& WildRig::Targets(EWild Kind)
{
	static TArray<FTarget> All[KindCount];
	TArray<FTarget>& T = All[int32(Kind)];
	if (T.Num()) return T;
	switch (Kind)
	{
	case EWild::Forest:
		T = {{0, FVector(-46, 0, 4), FVector(44, 0, 4), 27}, {1, FVector(-6, 0, -14), FVector(30, 0, 50), 14}, {2, FVector(0, 0, 6), FVector(40, 0, -3), 11}};
		for (int32 i = 0; i < 4; ++i) { T.Add({4 + i, FVector(0), FVector(0, 0, -50), 8}); T.Add({8 + i, FVector(0), FVector(0, 0, -45), 5}); }
		break;
	case EWild::Savanna:
		T = {{0, FVector(-4, 0, 2), FVector(26, 0, 40), 24}, {1, FVector(0, 0, 0), FVector(26, 0, 20), 11}, {2, FVector(0), FVector(-56, 0, -26), 10}, {3, FVector(0), FVector(-60, 0, -6), 6}};
		for (int32 i = 0; i < 2; ++i) { T.Add({6 + i, FVector(0), FVector(28, 0, -22), 12}); T.Add({8 + i, FVector(0), FVector(-34, 0, -34), 6}); T.Add({10 + i, FVector(0), FVector(44, 0, -8), 6}); }
		break;
	case EWild::Mountain:
		T = {{0, FVector(-40, 0, 2), FVector(38, 0, 2), 29}, {1, FVector(-4, 0, -8), FVector(22, 0, 34), 15}, {2, FVector(0, 0, 6), FVector(30, 0, -4), 12}};
		for (int32 i = 0; i < 4; ++i) { T.Add({4 + i, FVector(0), FVector(0, 0, -42), 10}); T.Add({8 + i, FVector(0), FVector(0, 0, -38), 6}); }
		break;
	case EWild::Swamp:
		T = {{0, FVector(-20, 0, 0), FVector(24, 0, 4), 18}, {1, FVector(8, 0, 0), FVector(-26, 0, 0), 17}, {2, FVector(0, 0, 2), FVector(20, 0, 0), 14}, {3, FVector(0), FVector(-56, 0, 0), 7}};
		for (int32 i = 4; i < 8; ++i) T.Add({i, FVector(0), FVector(3, 0, -20), 6});
		break;
	case EWild::Burrow:
		T = {{0, FVector(-14, 0, 0), FVector(18, 0, 3), 22}, {1, FVector(6, 0, 0), FVector(-16, 0, 0), 22}, {2, FVector(0, 0, 3), FVector(16, 0, 1), 15}, {3, FVector(0), FVector(-22, 0, 2), 7}};
		for (int32 i = 4; i < 8; ++i) T.Add({i, FVector(0), FVector(3, 0, -20), 6});
		break;
	case EWild::Jungle:
		T = {{0, FVector(0, 0, 2), FVector(8, 0, 36), 18}, {1, FVector(2, 0, 10), FVector(10, 0, 12), 18}, {2, FVector(0), FVector(-38, 0, 14), 5}};
		for (int32 i = 0; i < 2; ++i) for (int32 Limb : {4, 6, 8, 10}) T.Add({Limb + i, FVector(0), FVector(0, 0, -25), 6});
		break;
	case EWild::Ruins:
		T = {{0, FVector(-36, 0, 2), FVector(34, 0, 4), 27}, {1, FVector(-6, 0, -8), FVector(26, 0, 42), 15}, {2, FVector(2, 0, 7), FVector(28, 0, -1), 14}, {3, FVector(0), FVector(-46, 0, -8), 11}, {12, FVector(0), FVector(-60, 0, 5), 7}};
		for (int32 i = 0; i < 4; ++i) { T.Add({4 + i, FVector(0), FVector(0, 0, -42), 10}); T.Add({8 + i, FVector(0), FVector(3, 0, -38), 7}); }
		break;
	case EWild::Bear:
		T = {{0, FVector(-38, 0, 4), FVector(38, 0, 6), 34}, {1, FVector(-6, 0, 0), FVector(22, 0, 10), 21}, {2, FVector(2, 0, 4), FVector(28, 0, -2), 15}};
		for (int32 i = 0; i < 4; ++i) { T.Add({4 + i, FVector(0), FVector(0, 0, -38), 13}); T.Add({8 + i, FVector(0), FVector(2, 0, -32), 9}); }
		break;
	case EWild::Lion:
		T = {{0, FVector(-42, 0, 2), FVector(42, 0, 4), 25}, {1, FVector(0, 0, 2), FVector(18, 0, 14), 26}, {2, FVector(0, 0, 4), FVector(26, 0, -2), 16}, {3, FVector(0), FVector(-60, 0, -20), 5}};
		for (int32 i = 0; i < 4; ++i) { T.Add({4 + i, FVector(0), FVector(0, 0, -42), 10}); T.Add({8 + i, FVector(0), FVector(2, 0, -36), 7}); }
		break;
	case EWild::Yeti: case EWild::Gorilla:
		T = {{0, FVector(0, 0, 4), FVector(4, 0, 32), 27}, {1, FVector(2, 0, 6), FVector(6, 0, 12), 15}};
		for (int32 i = 0; i < 2; ++i) for (int32 Limb : {4, 6, 8, 10}) T.Add({Limb + i, FVector(0), FVector(0, 0, -25), 9});
		break;
	case EWild::Gator:
		T = {{0, FVector(-20, 0, 0), FVector(26, 0, 2), 20}, {1, FVector(8, 0, 0), FVector(-26, 0, 0), 19}, {2, FVector(0, 0, 0), FVector(48, 0, -3), 10}, {3, FVector(0), FVector(-40, 0, 0), 11}, {9, FVector(0), FVector(-50, 0, 0), 6}};
		for (int32 i = 4; i < 8; ++i) T.Add({i, FVector(0), FVector(3, 0, -20), 7});
		break;
	case EWild::Badger:
		T = {{0, FVector(-14, 0, 0), FVector(20, 0, 3), 23}, {1, FVector(6, 0, 0), FVector(-18, 0, 0), 23}, {2, FVector(0, 0, 3), FVector(24, 0, -1), 13}, {3, FVector(0), FVector(-22, 0, 2), 7}};
		for (int32 i = 4; i < 8; ++i) T.Add({i, FVector(0), FVector(3, 0, -20), 8});
		break;
	case EWild::Phoenix:
		T = {{0, FVector(-22, 0, 0), FVector(24, 0, 6), 23}, {1, FVector(0), FVector(16, 0, 32), 11}, {2, FVector(0, 0, 4), FVector(22, 0, 0), 12}, {3, FVector(0), FVector(-70, 0, -14), 12}};
		for (int32 i = 0; i < 2; ++i) { T.Add({4 + i, FVector(0), FVector(0, 0, -34), 9}); T.Add({6 + i, FVector(0), FVector(0, 0, -38), 6}); T.Add({8 + i, FVector(0), FVector(0, i ? 78 : -78, 0), 14}); T.Add({10 + i, FVector(0), FVector(-10, i ? 80 : -80, 0), 12}); }
		break;
	}
	return T;
}

EZone WildRig::Zone(EWild Kind, int32 Bone)
{
	const bool bOneNeck = Kind == EWild::Savanna || Plan(Kind) == EWild::Jungle;
	if (Bone == (bOneNeck ? 1 : 2)) return EZone::Head;
	if (Kind == EWild::Gator && Bone == 8) return EZone::Head;
	if (Bone >= 8 && (Kind == EWild::Gator || Kind == EWild::Phoenix)) return EZone::Body;
	if (Bone >= 12 && Kind == EWild::Ruins) return EZone::Body;   // tail and wings
	return Bone >= (Kind == EWild::Savanna ? 8 : 4) ? EZone::Foot : EZone::Body;
}

// ---- Stepping

void WildRig::Move(FGait& G, const FPace& Pace, const FVector& Velocity, float Yaw, bool bAir, float Dt)
{
	Dt = FMath::Min(Dt, .05f);
	if (Dt <= 0.f) return;
	const FVector V = FRotator(0, Yaw, 0).UnrotateVector(Velocity);
	const FVector2D Flat(V.X, V.Y);
	const float Speed = Flat.Size();
	if (G.bFresh) { G.bFresh = false; G.LastYaw = Yaw; G.LastSpeed = FVector2D(Velocity.X, Velocity.Y); }
	if (Speed > 30.f)
	{
		const FVector2D To = Flat / Speed, Mix = FMath::Lerp(G.Way, To, FMath::Min(1.f, Dt * 14.f));
		G.Way = Mix.Size() > .15f ? Mix.GetSafeNormal() : To;
	}
	G.Turn = FMath::FInterpTo(G.Turn, FMath::Clamp(FMath::FindDeltaAngleDegrees(G.LastYaw, Yaw) / Dt, -420.f, 420.f), Dt, 9.f);
	G.LastYaw = Yaw;
	G.Pivot = FMath::FInterpTo(G.Pivot, Speed < 50.f && FMath::Abs(G.Turn) > 35.f && !bAir ? 1.f : 0.f, Dt, 8.f);

	// Steps. How far a foot goes back follows from the speed, so that it never slides.
	const float Fast = FMath::Clamp((Speed - Pace.Walk) / (Pace.Run - Pace.Walk), 0.f, 1.f), Slow = FMath::Clamp(Speed / Pace.Walk, 0.f, 1.f);
	const float Hz = Slow < 1.f ? Pace.HzWalk * FMath::Lerp(.5f, 1.f, Slow) : FMath::Lerp(Pace.HzWalk, Pace.HzRun, Fast) * FMath::Max(1.f, Speed / Pace.Run);
	G.Duty = Slow < 1.f ? FMath::Lerp(.68f, Pace.DutyWalk, Slow) : FMath::Lerp(Pace.DutyWalk, Pace.DutyRun, Fast);
	const float Reach = Speed * G.Duty / Hz;
	G.Reach = FMath::FInterpTo(FMath::Max(0.f, G.Reach), Reach, Dt, Reach > G.Reach ? 22.f : 9.f);
	if (!bAir && (Speed > 8.f || G.Reach > 5.f || G.Pivot > .1f)) G.Stride += Hz * 2.f * PI * Dt;

	// Weight.
	const FVector2D World(Velocity.X, Velocity.Y);
	const FVector Push = FRotator(0, Yaw, 0).UnrotateVector(FVector((World - G.LastSpeed) / Dt, 0));
	G.LastSpeed = World;
	const FVector Capped = Push.GetClampedToMaxSize(4000.f);
	G.LastPush = FMath::Lerp(G.LastPush, FVector2D(Capped.X, Capped.Y), FMath::Min(1.f, Dt * 9.f));
	G.Nod = FMath::FInterpTo(G.Nod, bAir ? 0.f : FMath::Clamp(float(G.LastPush.X) / 260.f, -9.f, 9.f), Dt, 8.f);
	G.Lean = FMath::FInterpTo(G.Lean, bAir ? 0.f : FMath::Clamp(float(V.X) * FMath::DegreesToRadians(G.Turn) / 980.f * 24.f, -17.f, 17.f), Dt, 8.f);
	if (bAir && !G.bWasAir && Velocity.Z > 100.f) G.SinkSpeed -= 110.f;                                    // stretches as it takes off
	if (!bAir && G.bWasAir) G.SinkSpeed += FMath::Clamp(-G.LastRise * .55f, 0.f, 560.f);      // and lands on bent legs
	G.bWasAir = bAir;
	if (bAir) G.LastRise = Velocity.Z;
	for (int32 i = 0; i < 2; ++i)
	{
		G.SinkSpeed += (-170.f * G.Sink - 16.f * G.SinkSpeed) * Dt * .5f;
		G.Sink = FMath::Clamp(G.Sink + G.SinkSpeed * Dt * .5f, -8.f, 34.f);
	}
}

/** What to use when nobody called Move: pictures, the puppet show. */
static float ReachOf(const FGait& G) { return G.Reach >= 0.f ? G.Reach : FMath::Lerp(74.f * G.Walk, 100.f, G.Run); }
static float DutyOf(const FGait& G) { return G.Reach >= 0.f ? G.Duty : FMath::Lerp(.5f, .3f, G.Run); }

FVector WildRig::Foot(const FGait& G, float Late, float Lift, float* StandingFor)
{
	const float P = FMath::Frac(FMath::Frac(G.Stride / (2.f * PI) - Late) + 1.f), Duty = DutyOf(G), Reach = ReachOf(G);
	if (StandingFor) *StandingFor = P < Duty ? P / Duty : 1.f + (P - Duty) / (1.f - Duty);
	float S, Up = 0.f;
	if (P < Duty) S = .5f - P / Duty;
	else
	{
		// It leaves the ground backwards and touches it backwards too, or it would skid.
		const float T = (P - Duty) / (1.f - Duty), Pull = -FMath::Min(1.6f, (1.f - Duty) / Duty), T2 = T * T, T3 = T2 * T;
		S = -.5f * (2 * T3 - 3 * T2 + 1) + .5f * (-2 * T3 + 3 * T2) + Pull * ((T3 - 2 * T2 + T) + (T3 - T2));
		Up = FMath::Sin(PI * FMath::Pow(T, .85f)) * Lift * FMath::Clamp(FMath::Max(Reach / 45.f, G.Pivot * .5f), 0.f, 1.f);
	}
	return FVector(G.Way.X * S * Reach, G.Way.Y * S * Reach, Up);
}

void WildRig::Leg(const FVector& Want, const FVector& Upper, const FVector& Lower, float Bend, FQuat& OutUpper, FQuat& OutLower)
{
	const FQuat Aside(FVector::XAxisVector, FMath::Clamp(FMath::Atan2(Want.Y, FMath::Max(-Want.Z, 14.)), -.8, .8));
	const FVector P = Aside.UnrotateVector(Want);
	const float A = Upper.Size(), B = Lower.Size(), Far = FMath::Clamp(FVector2D(P.X, P.Z).Size(), FMath::Abs(A - B) + 4.f, A + B - .25f);
	const float To = FMath::Atan2(P.Z, P.X);
	const float AtHip = FMath::Acos(FMath::Clamp((A * A + Far * Far - B * B) / (2 * A * Far), -1.f, 1.f)), AtFoot = FMath::Acos(FMath::Clamp((B * B + Far * Far - A * A) / (2 * B * Far), -1.f, 1.f));
	const float First = FMath::RadiansToDegrees(To + Bend * AtHip - FMath::Atan2(Upper.Z, Upper.X)), Second = FMath::RadiansToDegrees(To - Bend * AtFoot - FMath::Atan2(Lower.Z, Lower.X));
	OutUpper = Aside * FRotator(First, 0, 0).Quaternion();
	OutLower = FRotator(Second - First, 0, 0).Quaternion();
}

static FQuat Tip(float Pitch) { return FRotator(Pitch, 0, 0).Quaternion(); }

/** How much lower a body must be so that legs this long can reach that far. */
static float Crouch(const FGait& G, float Length) { const float Half = FMath::Min(ReachOf(G) * .5f, Length * .75f); return (Length - FMath::Sqrt(Length * Length - Half * Half)) * .85f + 2.f; }

/** Deer, goats and dragons: four long legs. */
static void PoseHoofed(const FGait& G, TArray<FTransform>& Out, float Sink, float Fall)
{
	auto Turn = [&](int32 Bone, float Pitch, float Yaw = 0.f) { Out[Bone].SetRotation(FRotator(Pitch, Yaw, 0).Quaternion()); };
	const FVector Middle = Out[0].GetTranslation();
	const float Length = Middle.Z + Out[4].GetTranslation().Z, Awake = 1.f - G.Sleep;
	const float Slow = 1.f - FMath::Clamp((ReachOf(G) - 62.f) / 22.f, 0.f, 1.f), Ground = 1.f - G.Air;
	// A walk goes one leg at a time, a trot two and two, a gallop back pair and front pair.
	const float Late[4] = {0.f, FMath::Lerp(.5f, .13f, G.Run), FMath::Lerp(FMath::Lerp(.5f, .75f, Slow), .52f, G.Run), FMath::Lerp(FMath::Lerp(0.f, .25f, Slow), .64f, G.Run)};
	const float Trot = FMath::Cos(2.f * (G.Stride - PI * .5f)) * -3.2f * G.Walk, Gallop = FMath::Cos(G.Stride - 2.75f) * 10.f;
	const float Breathe = FMath::Sin(G.Time * 1.9f) * .9f * (1.f - G.Walk);
	Out[0].AddToTranslation(FVector(0, 0, (FMath::Lerp(Trot, Gallop, G.Run) - Crouch(G, Length) + Breathe) * Ground * Awake - G.Sink * Awake - G.Low * Sink - G.Sleep * Fall));
	const float Rock = (FMath::Cos(G.Stride - .95f) * -8.5f * G.Run + G.Nod * (1.f - G.Low)) * Ground + G.Air * FMath::Clamp(G.Rise / 24.f, -20.f, 22.f);
	Out[0].SetRotation(FRotator(Rock, 0, (G.Lean + FMath::Sin(G.Stride) * 2.f * G.Walk * (1.f - G.Run) + FMath::Sin(G.Time * .6f) * 1.2f * (1.f - G.Walk)) * Awake).Quaternion());
	const float Up = FMath::Clamp(G.Rise / 450.f, -1.f, 1.f) * .5f + .5f;
	for (int32 i = 0; i < 4; ++i)
	{
		const bool bFront = i < 2;
		const FVector Hip = Out[4 + i].GetTranslation(), Upper = Out[8 + i].GetTranslation(), Lower(0, 0, -(Length + Upper.Z));
		const FVector Home(Middle.X + Hip.X, Hip.Y * 1.05f, G.Slope[i]);
		FQuat A, B;
		WildRig::Leg(Out[0].InverseTransformPosition(Home + WildRig::Foot(G, Late[i], FMath::Lerp(17.f, 34.f, G.Run))) - Hip, Upper, Lower, bFront ? 1.f : -1.f, A, B);
		// In the air they tuck on the way up and reach for the ground on the way down.
		const FQuat AirA = Tip(bFront ? FMath::Lerp(26.f, 62.f, Up) : FMath::Lerp(8.f, -56.f, Up)), AirB = Tip(bFront ? FMath::Lerp(-14.f, -92.f, Up) : FMath::Lerp(20.f, 10.f, Up));
		A = FQuat::Slerp(FQuat::Slerp(A, AirA, G.Air), Tip(bFront ? 24.f : -14.f), G.Sleep);
		B = FQuat::Slerp(FQuat::Slerp(B, AirB, G.Air), Tip(bFront ? -40.f : 34.f), G.Sleep);
		Out[4 + i].SetRotation(A);
		Out[8 + i].SetRotation(B);
	}
	const float Look = FMath::Sin(G.Time * .7f) * 14.f * (1.f - G.Walk) + FMath::Clamp(G.Turn * .13f, -26.f, 26.f), Butt = FMath::Max(G.Shove, G.Trick);
	Turn(1, -Rock * .7f - G.Run * 24.f - G.Low * 48.f - G.Sleep * 50.f - Butt * 75.f, Look);
	Turn(2, G.Run * 18.f + G.Low * 44.f + FMath::Sin(G.Time * 1.3f) * 3.f, Look);
	Turn(3, G.Run * -55.f + FMath::Sin(G.Time * 9.f) * 6.f * (1.f - G.Run) - G.Nod * 1.5f + G.SinkSpeed * .06f, FMath::Clamp(G.Turn * -.12f, -30.f, 30.f));
	if (G.Upright > .001f)
	{
		// Standing like a person: the back legs carry everything, the front ones wave about for balance.
		const float U = G.Upright, Sway = FMath::Sin(G.Time * 3.1f) * 7.f, Lean = 74.f + Sway * .4f;
		Out[0].SetTranslation(FMath::Lerp(Out[0].GetTranslation(), FVector(0, 0, 93.f + Sink) + FVector(0, 0, FMath::Abs(FMath::Sin(G.Stride)) * 5.f * G.Walk), U));
		Out[0].SetRotation(FQuat::Slerp(Out[0].GetRotation(), FRotator(Lean, 0, Sway).Quaternion(), U));
		for (int32 i = 0; i < 4; ++i)
		{
			const bool bFront = i < 2;
			const float Step = FMath::Sin(G.Stride + (i % 2 ? PI : 0.f)) * 26.f * G.Walk;
			Turn(4 + i, FMath::Lerp(Out[4 + i].Rotator().Pitch, bFront ? -28.f + FMath::Sin(G.Time * 9.f + i * 2.4f) * 26.f : -Lean + Step, U));
			Turn(8 + i, FMath::Lerp(Out[8 + i].Rotator().Pitch, bFront ? 24.f : -FMath::Max(0.f, FMath::Cos(G.Stride + (i % 2 ? PI : 0.f))) * 34.f * G.Walk, U));
		}
		Turn(1, FMath::Lerp(Out[1].Rotator().Pitch, -30.f, U), Look * (1.f - U));
		Turn(2, FMath::Lerp(Out[2].Rotator().Pitch, -38.f, U), Look);
	}
}

static void PoseDragon(const FGait& G, TArray<FTransform>& Out)
{
	FGait Legs = G;
	Legs.Shove = Legs.Trick = 0.f;
	PoseHoofed(Legs, Out, 38.f, 74.f);
	auto Add = [&](int32 Bone, float Pitch, float Yaw = 0.f, float Roll = 0.f) { Out[Bone].SetRotation(Out[Bone].GetRotation() * FRotator(Pitch, Yaw, Roll).Quaternion()); };
	Out[0].SetRotation(FRotator(0, -360.f * G.Shove, 0).Quaternion() * Out[0].GetRotation());   // whips its tail all the way round
	// Breathing: the head goes back, then forward.
	const float Breath = FMath::Sin(FMath::Clamp(1.f - G.Trick, 0.f, 1.f) * PI) * (G.Trick > 0.f);
	Add(1, -26.f * Breath); Add(2, 14.f * Breath);
	const float Lazy = FMath::Sin(G.Time * 2.2f), Awake = 1.f - G.Sleep;
	Out[3].SetRotation(FRotator(-8.f * G.Run + 6.f * Lazy * Awake + G.Low * -10.f, (FMath::Sin(G.Time * 1.6f + G.Stride * .5f) * 18.f - FMath::Clamp(G.Turn * .13f, -28.f, 28.f)) * Awake, 0).Quaternion());
	Out[12].SetRotation(FRotator(-12.f - 6.f * Lazy, (FMath::Sin(G.Time * 1.6f + G.Stride * .5f - .9f) * 26.f - FMath::Clamp(G.Turn * .16f, -34.f, 34.f)) * Awake + G.Low * 40.f, 0).Quaternion());
	// Wings: folded against the body, wide open in the air.
	const float Open = FMath::Clamp(FMath::Max3(G.Air, G.Dance, .75f * Breath), 0.f, 1.f), Fast = G.Dance > .1f ? 24.f : G.Rise > 40.f ? 19.f : 6.f;
	const float Beat = FMath::Sin(G.Time * Fast) * (G.Dance > .1f || G.Rise > 40.f ? 38.f : 8.f) + 10.f;
	for (int32 i = 0; i < 2; ++i)
	{
		const float S = i ? 1.f : -1.f;
		Out[13 + i].SetRotation(FRotator(0, S * FMath::Lerp(64.f + G.Run * 6.f, 4.f, Open), -S * FMath::Lerp(34.f + 3.f * Lazy, Beat, Open)).Quaternion());
		Out[15 + i].SetRotation(FRotator(0, S * FMath::Lerp(26.f, 6.f, Open), S * FMath::Lerp(12.f, 12.f - Beat * .6f, Open)).Quaternion());
	}
}

static void PoseRoo(const FGait& G, TArray<FTransform>& Out)
{
	auto Turn = [&](int32 Bone, float Pitch, float Yaw = 0.f, float Roll = 0.f) { Out[Bone].SetRotation(FRotator(Pitch, Yaw, Roll).Quaternion()); };
	// Both feet together: push off, fly, land.
	float At;
	const FVector Swing = WildRig::Foot(G, 0.f, FMath::Lerp(16.f, 30.f, G.Run), &At);
	const float Hop = FMath::Clamp(FMath::Max(ReachOf(G) / 60.f, G.Pivot * .4f), 0.f, 1.f) * (1.f - G.Air), Fly = FMath::Max(0.f, At - 1.f), Stand = FMath::Min(At, 1.f);
	const float Up = At > 1.f ? 4.f * Fly * (1.f - Fly) : 0.f, Press = At <= 1.f ? FMath::Sin(Stand * PI) : 0.f, Push = At > 1.f ? 1.f - 2.f * Fly : 2.f * Stand - 1.f;
	const float Kick = FMath::Clamp(G.Trick * 1.6f, 0.f, 1.f), Upright = 1.f - Kick;
	const float High = Up * Hop * FMath::Lerp(20.f, 50.f, G.Run);
	Out[0].AddToTranslation(FVector(0, 0, High - Press * Hop * 11.f - Hop * 4.f - G.Sink - G.Low * 15.f - G.Sleep * 58.f + FMath::Sin(G.Time * 1.9f) * (1.f - G.Walk)));
	const float Lean = (-(Hop * 12.f + G.Run * 20.f) - Push * Hop * 7.f + G.Nod - G.Low * 62.f + G.Air * FMath::Clamp(G.Rise / 40.f, -14.f, 10.f)) * Upright + Kick * 48.f;
	Turn(0, Lean, 0.f, G.Lean * 1.2f);
	const float Look = FMath::Sin(G.Time * .8f) * 22.f * (1.f - G.Walk) * (1.f - G.Low) + FMath::Clamp(G.Turn * .1f, -24.f, 24.f), Munch = FMath::Sin(G.Time * 7.f) * 3.f * G.Low;
	Turn(1, -Lean * .75f - G.Low * 34.f + Munch - Kick * 10.f, Look);
	Turn(2, -Lean * .55f + Push * Hop * 13.f - G.Low * 8.f + G.Air * -14.f + G.SinkSpeed * .05f, FMath::Sin(G.Time * 1.1f) * 5.f - FMath::Clamp(G.Turn * .12f, -30.f, 30.f));
	Turn(3, -Lean * .2f + Push * Hop * 10.f - G.Air * 10.f, FMath::Sin(G.Time * 1.1f - .7f) * 8.f - FMath::Clamp(G.Turn * .12f, -30.f, 30.f));
	// The heel comes up first, the toes leave last, and it lands on the whole foot.
	const float Heel = Hop * (At <= 1.f ? 46.f * FMath::SmoothStep(.45f, 1.f, Stand) : FMath::Lerp(62.f, -8.f, FMath::SmoothStep(0.f, 1.f, Fly)));
	const FVector Upper(30, 0, -24), Lower(-36, 0, -36), Sole(46, 0, -15);
	for (int32 i = 0; i < 2; ++i)
	{
		const float Side = i ? 1.f : -1.f, Boxing = i ? FMath::Clamp(G.Shove * 2.f - 1.f, 0.f, 1.f) : FMath::Clamp(1.f - FMath::Abs(G.Shove * 2.f - .9f), 0.f, 1.f) * (G.Shove > .02f);
		Turn(4 + i, 18.f - Lean * .5f + FMath::Sin(G.Stride) * Hop * 14.f - G.SinkSpeed * .05f + G.Low * 20.f + Boxing * 85.f + Kick * 20.f, -Side * 8.f, Side * -6.f);
		const FVector Hip = Out[6 + i].GetTranslation(), Toes = FVector(38.f, Side * 20.f, G.Slope[i]) + Swing + FVector(0, 0, High * .8f);
		const FVector Ankle = Toes - FRotator(-Heel, 0, 0).RotateVector(Sole);
		FQuat A, B;
		WildRig::Leg(Out[0].InverseTransformPosition(Ankle) - Hip, Upper, Lower, 1.f, A, B);
		const FQuat C = (Out[0].GetRotation() * A * B).Inverse() * FRotator(-Heel, 0, 0).Quaternion();
		const float Rising = FMath::Clamp(G.Rise / 500.f, -1.f, 1.f) * .5f + .5f, Rest = FMath::Max(G.Air, G.Sleep);
		Out[6 + i].SetRotation(FQuat::Slerp(FQuat::Slerp(A, Tip(FMath::Lerp(14.f, -36.f, Rising) - Lean), Rest), Tip(-4.f), Kick));
		Out[8 + i].SetRotation(FQuat::Slerp(FQuat::Slerp(B, Tip(FMath::Lerp(4.f, 34.f, Rising)), Rest), Tip(101.f), Kick));
		Out[10 + i].SetRotation(FQuat::Slerp(FQuat::Slerp(C, Tip(FMath::Lerp(-6.f, -58.f, Rising)), Rest), Tip(-65.f), Kick));
	}
}

static void PoseOtter(const FGait& G, TArray<FTransform>& Out, bool bFish)
{
	auto Turn = [&](int32 Bone, float Pitch, float Yaw = 0.f, float Roll = 0.f) { Out[Bone].SetRotation(FRotator(Pitch, Yaw, Roll).Quaternion()); };
	const float Land = 1.f - G.Swim, Wave = FMath::Sin(G.Stride), Flow = FMath::Sin(G.Time * FMath::Lerp(3.f, 11.f, G.Walk));
	const float Bound = FMath::Lerp(6.f * G.Walk, 24.f, G.Run) * Land;
	Out[0].AddToTranslation(FVector(0, 0, (Wave * Bound * .35f + G.Run * 5.f) * Land - G.Low * 14.f * Land - (G.Sink * .5f + 6.f * G.Walk * (1.f - G.Run)) * Land - G.Sleep * 12.f));
	const float Slap = FMath::Sin(G.Trick * PI) * 1.f, Sweep = G.Trick > 0.f ? FMath::Sin((1.f - G.Trick) * 2.f * PI) * 95.f : 0.f;
	Turn(0, Wave * Bound + G.Air * FMath::Clamp(G.Rise / 22.f, -25.f, 25.f) + Slap * 26.f - G.Low * G.Swim * 14.f, Flow * 5.f * G.Swim + Sweep * .35f + FMath::Clamp(G.Turn * .06f, -14.f, 14.f), G.Lean * FMath::Lerp(1.f, 1.8f, G.Swim));
	Turn(1, -Wave * Bound * 1.7f - Slap * 26.f, -Flow * 9.f * G.Swim - Sweep * .35f - FMath::Clamp(G.Turn * .13f, -30.f, 30.f));
	const float Idle = (1.f - G.Walk) * Land;
	Turn(2, -Wave * Bound * .6f + 8.f * Idle + FMath::Sin(G.Time * 1.4f) * 4.f + G.Swim * (1.f - G.Low) * 14.f, FMath::Sin(G.Time * .9f) * 20.f * Idle + Sweep * .7f + FMath::Clamp(G.Turn * .12f, -26.f, 26.f));
	Turn(3, Wave * Bound * .8f + FMath::Sin(G.Time * 5.f) * 5.f * Idle, -Flow * 20.f * G.Swim + FMath::Sin(G.Time * 2.f) * 10.f * Land);
	for (int32 i = 0; i < 4; ++i)
	{
		const bool bFront = i < 2;
		const float Late = FMath::Lerp((bFront ? 0.f : .5f) + (i % 2 ? .5f : 0.f), (bFront ? 0.f : .45f) + (i % 2 ? .08f : 0.f), G.Run);
		const FVector Swing = WildRig::Foot(G, Late, 9.f);
		const float Step = FMath::Clamp(FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(float(Swing.X) / 27.f, -.95f, .95f))), -58.f, 58.f);
		Out[4 + i].AddToTranslation(FVector(0, 0, Swing.Z * Land));
		const float Paddle = bFront ? -62.f + Flow * 12.f : -78.f + FMath::Sin(G.Time * 13.f + i * PI) * 24.f * G.Walk;
		Turn(4 + i, FMath::Lerp(FMath::Lerp(Step, bFront ? 60.f : -60.f, G.Air), Paddle, G.Swim), 0.f, (i % 2 ? -1.f : 1.f) * G.Low * Land * 50.f);
	}
	if (!bFish) return;
	Out[8].SetScale3D(FVector(G.bHolding || G.Trick > .02f ? 1.f + Slap * 1.3f : .001f));
	Turn(8, 0.f, 90.f);
}

static void PoseMonkey(const FGait& G, TArray<FTransform>& Out, bool bUpright = false)
{
	auto Turn = [&](int32 Bone, float Pitch, float Yaw = 0.f, float Roll = 0.f) { Out[Bone].SetRotation(FRotator(Pitch, Yaw, Roll).Quaternion()); };
	const float Perch = G.Tree * (1.f - G.Swing), Four = FMath::Clamp(FMath::Max(G.Run * 1.6f, (ReachOf(G) - 52.f) / 14.f), 0.f, 1.f) * (1.f - G.Tree) * (1.f - G.Air) * (1.f - G.Low) * (bUpright ? 0.f : 1.f);
	const float Wave = FMath::Sin(G.Stride);
	Out[0].AddToTranslation(FVector(0, 0, -Four * 12.f + Wave * G.Run * 6.f - (Crouch(G, 50.f) * (1.f - Four) + G.Sink) * (1.f - G.Tree) * (1.f - G.Air) * (1.f - G.Sleep) - G.Low * 22.f - G.Sleep * 36.f - Perch * 12.f));
	const float Lean = -8.f * G.Walk - Four * 62.f - Wave * G.Run * 8.f + G.Nod - G.Low * 48.f + G.Swing * 14.f + G.Trick * 14.f;
	Turn(0, Lean, 0.f, (G.Lean * 1.2f + FMath::Sin(G.Stride) * 5.f * G.Walk * (1.f - Four)) * (1.f - G.Tree));
	const float Look = FMath::Sin(G.Time * 1.2f) * 26.f * (1.f - G.Walk) * (1.f - G.Swing) + FMath::Clamp(G.Turn * .1f, -24.f, 24.f);
	Turn(1, -Lean * .85f + FMath::Sin(G.Time * 2.1f) * 4.f, Look, FMath::Sin(G.Time * .9f) * 7.f);
	Turn(2, -Lean * .5f - 24.f + FMath::Sin(G.Time * 2.3f) * 9.f, FMath::Sin(G.Time * 1.7f) * 14.f - FMath::Clamp(G.Turn * .14f, -36.f, 36.f));
	Turn(3, -34.f + FMath::Sin(G.Time * 2.3f - .8f) * 14.f, FMath::Sin(G.Time * 1.7f - .8f) * 18.f - FMath::Clamp(G.Turn * .14f, -36.f, 36.f));
	for (int32 i = 0; i < 2; ++i)
	{
		const float Side = i ? 1.f : -1.f, Phase = G.Stride + i * PI;
		const float Step = FMath::Sin(Phase) * FMath::Lerp(28.f * G.Walk, 52.f, G.Run);
		const float Throw = i ? G.Trick : 0.f, Slap = i ? 0.f : G.Shove;
		float Arm = 8.f + Step * .8f, Hand = 14.f + FMath::Max(0.f, FMath::Cos(Phase)) * 34.f * G.Walk;
		const float Busy = FMath::Max3(Throw, Slap, G.Low);
		Arm = FMath::Lerp(Arm, 120.f, G.Air); Hand = FMath::Lerp(Hand, 30.f, G.Air);
		if (Perch > 0.f) { Arm = FMath::Lerp(Arm, i ? 48.f : 165.f, Perch); Hand = FMath::Lerp(Hand, i ? 60.f : 18.f, Perch); }   // one hand on the branch above
		Arm = FMath::Lerp(Arm, 172.f - Lean - i * 26.f, G.Swing); Hand = FMath::Lerp(Hand, 6.f, G.Swing);
		Arm = FMath::Lerp(Arm, 200.f - (1.f - Throw) * 170.f, FMath::Clamp(Throw * 4.f, 0.f, 1.f));
		Arm = FMath::Lerp(Arm, 95.f, Slap);
		FQuat A = FRotator(Arm + G.Low * 55.f, 0.f, Side * -(6.f + Slap * 20.f)).Quaternion(), B = Tip(Hand);
		if (Four > .01f)   // hands on the ground
		{
			const FVector Shoulder = Out[4 + i].GetTranslation(), Home(Out[0].TransformPosition(Shoulder).X + 6.f, Side * 17.f, G.Slope[i]);
			FQuat C, D;
			WildRig::Leg(Out[0].InverseTransformPosition(Home + WildRig::Foot(G, i * FMath::Lerp(.5f, .12f, G.Run), 16.f)) - Shoulder, FVector(0, 0, -28), FVector(0, 0, -30), -1.f, C, D);
			A = FQuat::Slerp(A, C, Four * (1.f - Busy)); B = FQuat::Slerp(B, D, Four * (1.f - Busy));
		}
		Out[4 + i].SetRotation(A); Out[6 + i].SetRotation(B);
		const FVector Hip = Out[8 + i].GetTranslation(), Home(0.f, Side * 13.f, G.Slope[2 + i]);
		WildRig::Leg(Out[0].InverseTransformPosition(Home + WildRig::Foot(G, FMath::Lerp(i ? 0.f : .5f, .55f + i * .12f, G.Run), 14.f)) - Hip, FVector(0, 0, -24), FVector(0, 0, -27), 1.f, A, B);
		auto Mix = [&](float Thigh, float Shin, float How) { A = FQuat::Slerp(A, Tip(Thigh), How); B = FQuat::Slerp(B, Tip(Shin), How); };
		const float Rising = FMath::Clamp(G.Rise / 450.f, -1.f, 1.f) * .5f + .5f;
		Mix(FMath::Lerp(30.f, 64.f, Rising), FMath::Lerp(-28.f, -96.f, Rising), G.Air);
		Mix(92.f, -100.f, Perch);
		Mix(38.f + i * 24.f, -58.f, G.Swing);
		Mix(20.f, -40.f, G.Sleep);
		Out[8 + i].SetRotation(A); Out[10 + i].SetRotation(B);
	}
}

// ---- Beasts

static void PoseBear(EWild Kind, const FGait& G, TArray<FTransform>& Out)
{
	const bool bLion = Kind == EWild::Lion;
	PoseHoofed(G, Out, bLion ? 38.f : 34.f, bLion ? 64.f : 52.f);
	auto Add = [&](int32 Bone, float Pitch, float Yaw = 0.f) { Out[Bone].SetRotation(Out[Bone].GetRotation() * FRotator(Pitch, Yaw, 0).Quaternion()); };
	const float Butt = FMath::Max(G.Shove, G.Trick);
	Add(1, Butt * (bLion ? 95.f : 55.f) + G.Run * 14.f);   // the head stays up: a lion roars at the sky
	Add(5, G.Shove * 85.f);   // a swipe with one paw
	Add(9, G.Shove * -40.f);
	if (bLion) Out[3].SetRotation(FRotator(-24.f + G.Run * 34.f + FMath::Sin(G.Time * 1.7f) * 8.f, FMath::Sin(G.Time * 2.3f + G.Stride * .3f) * 24.f, 0).Quaternion());
}

static void PoseGator(const FGait& G, TArray<FTransform>& Out)
{
	FGait Low = G;
	Low.Run *= .3f;
	Low.Trick = Low.Shove = 0.f;
	PoseOtter(Low, Out, false);
	auto Add = [&](int32 Bone, float Pitch, float Yaw = 0.f) { Out[Bone].SetRotation(Out[Bone].GetRotation() * FRotator(Pitch, Yaw, 0).Quaternion()); };
	const float Sway = FMath::Sin(G.Stride) * 9.f * G.Walk + FMath::Sin(G.Time * 1.3f) * 3.f, Later = FMath::Sin(G.Stride - 1.1f) * 16.f * G.Walk + FMath::Sin(G.Time * 1.3f - .8f) * 7.f;
	Add(0, 0.f, Sway * .5f); Add(1, 0.f, -Sway); Add(2, 0.f, -Sway * .4f + G.Trick * 14.f);
	Add(3, -4.f, Later); Add(9, 6.f, FMath::Sin(G.Stride - 2.f) * 24.f * G.Walk + FMath::Sin(G.Time * 1.3f - 1.7f) * 12.f);
	const float Snap = FMath::Max(G.Trick, G.Shove), Open = FMath::Max3(FMath::Sin(Snap * PI) * 1.f, G.bHolding ? .45f : 0.f, .12f + .1f * FMath::Sin(G.Time * .9f));
	Add(2, Open * 17.f); Add(8, Open * -44.f);
}

static void PoseBadger(const FGait& G, TArray<FTransform>& Out)
{
	FGait Low = G;
	Low.Run *= .5f;
	Low.Trick = 0.f;
	PoseOtter(Low, Out, false);
	auto Add = [&](int32 Bone, float Pitch) { Out[Bone].SetRotation(Out[Bone].GetRotation() * FRotator(Pitch, 0, 0).Quaternion()); };
	for (int32 i = 0; i < 2; ++i) Add(4 + i, FMath::Max(G.Trick * (60.f + FMath::Sin(G.Time * 40.f + i * PI) * 50.f), i * G.Shove * 90.f));
	Add(2, 16.f * G.Shove);
}

static void PoseApe(EWild Kind, const FGait& G, TArray<FTransform>& Out)
{
	const bool bYeti = Kind == EWild::Yeti;
	PoseMonkey(G, Out, bYeti || G.bHolding);
	Out[1].SetRotation(FQuat::Slerp(Out[1].GetRotation(), FQuat::Identity, .25f));
	const float Up = FMath::Max(G.Shove, G.bHolding ? 1.f : 0.f);
	if (Up > .01f)
		for (int32 i = 0; i < 2; ++i)   // both fists, or a hunter over the head
		{
			const float Side = i ? 1.f : -1.f;
			Out[4 + i].SetRotation(FQuat::Slerp(Out[4 + i].GetRotation(), FRotator(G.bHolding ? 168.f + FMath::Sin(G.Time * 9.f) * 4.f : 30.f + G.Shove * 130.f, 0, Side * 14.f).Quaternion(), Up));
			Out[6 + i].SetRotation(FQuat::Slerp(Out[6 + i].GetRotation(), Tip(12.f), Up));
		}
}

static void PosePhoenix(const FGait& G, TArray<FTransform>& Out)
{
	auto Turn = [&](int32 Bone, float Pitch, float Yaw = 0.f, float Roll = 0.f) { Out[Bone].SetRotation(FRotator(Pitch, Yaw, Roll).Quaternion()); };
	const float Awake = 1.f - G.Sleep, Bob = FMath::Cos(2.f * G.Stride) * 3.f * G.Walk * (1.f - G.Air), Fast = G.Rise > -60.f ? 13.f : 6.f;
	const float Beat = FMath::Sin(G.Time * Fast) * (G.Rise > -60.f ? 40.f : 9.f) + 10.f, Snatch = FMath::Max(G.Trick, G.bHolding ? 1.f : 0.f);
	Out[0].AddToTranslation(FVector(0, 0, (-Crouch(G, 70.f) * .8f + Bob) * (1.f - G.Air) * Awake - G.Sink * Awake * .7f - G.Sleep * 62.f + G.Air * FMath::Cos(G.Time * Fast) * 5.f));
	const float Lean = (-6.f * G.Walk - 10.f * G.Run + G.Nod) * (1.f - G.Air) + G.Air * (-8.f + G.Trick * 24.f) - G.Shove * 26.f;
	Turn(0, Lean, 0.f, G.Lean * 1.4f);
	Turn(1, -Lean * .7f - FMath::Sin(2.f * G.Stride) * 10.f * G.Walk * (1.f - G.Air) - G.Air * 22.f - G.Shove * 55.f - G.Sleep * 60.f, FMath::Clamp(G.Turn * .12f, -30.f, 30.f) + FMath::Sin(G.Time * .8f) * 18.f * (1.f - G.Walk) * (1.f - G.Air));
	Turn(2, G.Air * 16.f + FMath::Sin(G.Time * 1.4f) * 5.f + G.Shove * 20.f, FMath::Sin(G.Time * .8f) * 12.f * (1.f - G.Walk));
	Turn(3, -Lean * .5f + FMath::Sin(G.Time * 2.6f) * 7.f + G.Air * 8.f, FMath::Sin(G.Time * 1.9f + G.Stride * .5f) * 10.f - FMath::Clamp(G.Turn * .1f, -22.f, 22.f));
	const float Length = 76.f;
	for (int32 i = 0; i < 2; ++i)
	{
		const float S = i ? 1.f : -1.f;
		const FVector Hip = Out[4 + i].GetTranslation(), Upper(0, 0, -34), Lower(0, 0, -(Length - 34.f));
		FQuat A, B;
		WildRig::Leg(Out[0].InverseTransformPosition(FVector(2.f, S * 14.f, 0.f) + WildRig::Foot(G, i * .5f, 18.f)) - Hip, Upper, Lower, 1.f, A, B);
		Out[4 + i].SetRotation(FQuat::Slerp(FQuat::Slerp(A, Tip(FMath::Lerp(-34.f, 26.f, Snatch)), G.Air), Tip(20.f), G.Sleep));
		Out[6 + i].SetRotation(FQuat::Slerp(FQuat::Slerp(B, Tip(FMath::Lerp(-30.f, -26.f, Snatch)), G.Air), Tip(-30.f), G.Sleep));
		const float Open = FMath::Clamp(FMath::Max(G.Air, G.Trick), 0.f, 1.f), Lazy = FMath::Sin(G.Time * 2.f);
		Out[8 + i].SetRotation(FRotator(0, S * FMath::Lerp(80.f, 4.f, Open), -S * FMath::Lerp(-14.f + 2.f * Lazy, Beat, Open)).Quaternion());
		Out[10 + i].SetRotation(FRotator(0, S * FMath::Lerp(14.f, 12.f, Open), S * FMath::Lerp(4.f, 10.f - Beat * .55f, Open)).Quaternion());
	}
}

/** The taunts: each animal has its own ridiculous dance. */
static void DanceMoves(EWild Kind, const FGait& G, TArray<FTransform>& Out)
{
	const float D = G.Dance, T = G.Time;
	auto Add = [&](int32 Bone, float Pitch, float Yaw = 0.f, float Roll = 0.f) { Out[Bone].SetRotation(Out[Bone].GetRotation() * FRotator(Pitch * D, Yaw * D, Roll * D).Quaternion()); };
	const float Beat = FMath::Sin(T * 21.f), Slow = FMath::Sin(T * 10.5f);
	switch (Kind)
	{
	case EWild::Forest:   // sticks its rump up and shakes it
		Out[0].AddToTranslation(FVector(0, 0, -4.f + Beat * 5.f) * D);
		Add(0, -16.f + Beat * 7.f, Slow * 12.f, Beat * 10.f);
		for (int32 i = 0; i < 2; ++i) { Add(4 + i, 50.f); Add(8 + i, -66.f); Add(6 + i, 16.f - Beat * 7.f); }
		Add(1, 20.f, Slow * 25.f); Add(3, 60.f, Beat * 60.f);
		break;
	case EWild::Savanna:   // shadow boxing while it hops in circles
		Add(1, Slow * 14.f, Slow * 20.f);
		for (int32 i = 0; i < 2; ++i) Add(4 + i, 45.f + (i ? Beat : -Beat) * 50.f);
		break;
	case EWild::Mountain:   // headbanging
		Add(1, -30.f + Slow * 48.f); Add(2, Slow * 25.f); Add(0, Slow * -5.f);
		break;
	case EWild::Swamp:   // on its back, paddling at the sky
		Add(2, 10.f, Beat * 20.f); Add(3, 0.f, Slow * 40.f);
		for (int32 i = 0; i < 4; ++i) Add(4 + i, FMath::Sin(T * 17.f + i * 1.7f) * 60.f);
		break;
	case EWild::Burrow:   // stands up like a lookout, waves and wiggles its belly
		Add(2, -34.f + Beat * 6.f, Slow * 26.f); Add(1, Slow * 10.f, Beat * 12.f); Add(3, 0.f, Beat * 40.f);
		for (int32 i = 0; i < 2; ++i) { Add(4 + i, 20.f + (i ? Beat : -Beat) * 45.f); Add(6 + i, -46.f); }
		break;
	case EWild::Jungle:   // bends over and drums on its own behind
		Add(0, -58.f, Slow * 10.f, Beat * 6.f); Add(1, 58.f, Slow * 30.f); Add(2, 60.f, Beat * 30.f);
		for (int32 i = 0; i < 2; ++i) { Add(4 + i, -62.f + (i ? Beat : -Beat) * 34.f); Add(6 + i, 40.f); Add(8 + i, 52.f); }
		break;
	case EWild::Ruins:   // rears up, beats its wings and roars, or tries to
		Add(0, 34.f + Beat * 3.f, Slow * 8.f); Add(1, -6.f, Slow * 16.f); Add(2, -10.f + Beat * 9.f, 0.f, Slow * 12.f);
		for (int32 i = 0; i < 2; ++i) { Add(4 + i, 40.f + (i ? Beat : -Beat) * 22.f); Add(8 + i, -50.f); Add(6 + i, -34.f); }
		break;
	case EWild::Yeti: case EWild::Gorilla:   // drums on its chest
		Add(0, 14.f, Slow * 8.f); Add(1, 16.f, Slow * 14.f);
		for (int32 i = 0; i < 2; ++i) { Add(4 + i, 62.f + (i ? Beat : -Beat) * 24.f); Add(6 + i, 84.f); }
		break;
	case EWild::Bear: case EWild::Lion:   // rears up and roars
		Out[0].AddToTranslation(FVector(0, 0, 22.f) * D);
		Add(0, 40.f + Slow * 5.f); Add(1, 6.f + Beat * 6.f, Slow * 14.f);
		for (int32 i = 0; i < 2; ++i) { Add(4 + i, 40.f + (i ? Beat : -Beat) * 26.f); Add(6 + i, -40.f); }
		break;
	default:
		Add(2, 14.f + Beat * 8.f, Slow * 22.f); Add(3, 0.f, Beat * 24.f);
		break;
	}
}

FTransform WildRig::Dance(EWild Kind, const FGait& G)
{
	const float D = G.Dance, Hop = FMath::Abs(FMath::Sin(G.Time * 8.f));
	switch (Kind)
	{
	case EWild::Savanna: return FTransform(FRotator(0, G.Time * 420.f * (D > .02f), 0), FVector(0, 0, Hop * 38.f * D));
	case EWild::Swamp: return FTransform((FRotator(0, G.Time * 520.f * (D > .02f), 0).Quaternion() * FRotator(0, 0, 180.f * D).Quaternion()), FVector(0, 0, 52.f * D));
	case EWild::Burrow: return FTransform(FRotator(62.f * D, FMath::Sin(G.Time * 5.2f) * 40.f * D, 0), FVector(18.f * D, 0, (12.f + Hop * 8.f) * D));
	case EWild::Jungle: return FTransform(FRotator(0, 0, 0), FVector(0, 0, Hop * 14.f * D));
	case EWild::Ruins: return FTransform(FRotator(0, 0, 0), FVector(0, 0, (18.f + Hop * 34.f) * D));
	default: return FTransform::Identity;
	}
}

void WildRig::Pose(EWild Kind, const FGait& G, TArray<FTransform>& Out)
{
	const TArray<FBone>& B = Bones(Kind);
	Out.SetNum(B.Num());
	for (int32 i = 0; i < B.Num(); ++i) Out[i] = FTransform(B[i].At);
	switch (Kind)
	{
	case EWild::Forest: PoseHoofed(G, Out, 44.f, 80.f); break;
	case EWild::Mountain: PoseHoofed(G, Out, 38.f, 66.f); break;
	case EWild::Savanna: PoseRoo(G, Out); break;
	case EWild::Swamp:
	case EWild::Burrow: PoseOtter(G, Out, Kind == EWild::Swamp); break;
	case EWild::Bear: case EWild::Lion: PoseBear(Kind, G, Out); break;
	case EWild::Yeti: case EWild::Gorilla: PoseApe(Kind, G, Out); break;
	case EWild::Gator: PoseGator(G, Out); break;
	case EWild::Badger: PoseBadger(G, Out); break;
	case EWild::Phoenix: PosePhoenix(G, Out); break;
	case EWild::Jungle: PoseMonkey(G, Out); break;
	case EWild::Ruins: PoseDragon(G, Out); break;
	}
	if (G.Dance > .001f) DanceMoves(Kind, G, Out);
}
