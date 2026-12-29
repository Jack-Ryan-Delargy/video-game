#include "WildRig.h"
#include "LowPoly.h"

const FSpecies& WildRig::Species(EWild Kind)
{
	static const FSpecies All[WildCount] = {
		{TEXT("Forest"), TEXT("Autumn forest"), TEXT("Deer hide in bushes and up trees"), TEXT("Deer"), EIcon::Deer, 42, 68, 43, 200, 480, 960, 5, 640, 260, 420, 2600, 8, .25f, 52, 95, 34, 72, 125, TEXT("Hoofprint"), TEXT("Headbutt"), TEXT("headbutted"), TEXT("Lie low")},
		{TEXT("Savanna"), TEXT("Savanna"), TEXT("Kangaroos vanish into tall grass and wild herds"), TEXT("Kangaroo"), EIcon::Kangaroo, 40, 74, 50, 190, 470, 980, 6, 820, 330, 1500, 12000, 16, .9f, 52, 100, 26, 52, 200, TEXT("Rooprint"), TEXT("Punch"), TEXT("punched"), TEXT("Graze")},
		{TEXT("Mountain"), TEXT("Snowy mountain"), TEXT("Goats climb cliffs, but leave footprints until a blizzard"), TEXT("Mountain goat"), EIcon::Goat, 40, 62, 42, 200, 470, 900, 6, 760, 240, 560, 3600, 9, .35f, 84, 90, 32, 64, 120, TEXT("Snowprint"), TEXT("Headbutt"), TEXT("headbutted"), TEXT("Lie low")},
		{TEXT("Swamp"), TEXT("Foggy swamp"), TEXT("Otters race through water, which hides their tracks"), TEXT("Otter"), EIcon::Otter, 32, 36, 32, 190, 430, 780, 5, 600, 220, 720, 4200, 9, .4f, 58, 80, 24, 44, 100, TEXT("Pawprint"), TEXT("Tackle"), TEXT("tackled"), TEXT("Dive")},
		{TEXT("Jungle"), TEXT("Jungle"), TEXT("Monkeys swing from tree to tree, armed with poop"), TEXT("Monkey"), EIcon::Monkey, 32, 50, 36, 180, 390, 730, 5, 700, 240, 720, 4200, 9, .5f, 56, 90, 26, 46, 105, TEXT("Pawprint"), TEXT("Slap"), TEXT("slapped"), TEXT("Lie low")},
		{TEXT("Ruins"), TEXT("Dragon ruins"), TEXT("Dragons glide and breathe smoke. Wizards hunt them by magic"), TEXT("Dragon"), EIcon::Dragon, 42, 66, 44, 190, 460, 920, 5, 820, 260, 480, 3000, 9, .6f, 52, 100, 34, 72, 125, TEXT("Pawprint"), TEXT("Tail whip"), TEXT("whipped"), TEXT("Curl up")},
	};
	return All[int32(Kind)];
}

const TArray<FBone>& WildRig::Bones(EWild Kind)
{
	static TArray<FBone> All[WildCount];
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
	}
	return B;
}

const TArray<WildRig::FTarget>& WildRig::Targets(EWild Kind)
{
	static TArray<FTarget> All[WildCount];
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
	case EWild::Jungle:
		T = {{0, FVector(0, 0, 2), FVector(8, 0, 36), 18}, {1, FVector(2, 0, 10), FVector(10, 0, 12), 18}, {2, FVector(0), FVector(-38, 0, 14), 5}};
		for (int32 i = 0; i < 2; ++i) for (int32 Limb : {4, 6, 8, 10}) T.Add({Limb + i, FVector(0), FVector(0, 0, -25), 6});
		break;
	case EWild::Ruins:
		T = {{0, FVector(-36, 0, 2), FVector(34, 0, 4), 27}, {1, FVector(-6, 0, -8), FVector(26, 0, 42), 15}, {2, FVector(2, 0, 7), FVector(28, 0, -1), 14}, {3, FVector(0), FVector(-46, 0, -8), 11}, {12, FVector(0), FVector(-60, 0, 5), 7}};
		for (int32 i = 0; i < 4; ++i) { T.Add({4 + i, FVector(0), FVector(0, 0, -42), 10}); T.Add({8 + i, FVector(0), FVector(3, 0, -38), 7}); }
		break;
	}
	return T;
}

EZone WildRig::Zone(EWild Kind, int32 Bone)
{
	const bool bOneNeck = Kind == EWild::Savanna || Kind == EWild::Jungle;
	if (Bone == (bOneNeck ? 1 : 2)) return EZone::Head;
	if (Bone >= 12 && Kind == EWild::Ruins) return EZone::Body;   // tail and wings
	return Bone >= (Kind == EWild::Savanna ? 8 : 4) ? EZone::Foot : EZone::Body;
}

/** Deer and goats: four long legs. */
static void PoseHoofed(const FGait& G, TArray<FTransform>& Out, float Sink, float Fall)
{
	auto Turn = [&](int32 Bone, float Pitch, float Yaw = 0.f) { Out[Bone].SetRotation(FRotator(Pitch, Yaw, 0).Quaternion()); };
	const float Bob = FMath::Sin(G.Stride * (G.Run > .5f ? 1.f : 2.f)) * FMath::Lerp(1.5f * G.Walk, 11.f, G.Run);
	Out[0].AddToTranslation(FVector(0, 0, Bob - G.Low * Sink - G.Sleep * Fall));
	const float Rock = FMath::Sin(G.Stride + .9f) * 9.f * G.Run + G.Air * FMath::Clamp(G.Rise / 25.f, -20.f, 20.f);
	Turn(0, Rock);
	for (int32 i = 0; i < 4; ++i)
	{
		const bool bFront = i < 2;
		const float WalkPhase = G.Stride + (bFront ? 0.f : PI * .5f) + (i % 2 ? PI : 0.f);         // four separate steps
		const float RunPhase = G.Stride + (bFront ? 0.f : PI * .9f) + (i % 2 ? .45f : 0.f);        // front pair, then back pair
		const float S = FMath::Lerp(FMath::Sin(WalkPhase) * 24.f * G.Walk, FMath::Sin(RunPhase) * 50.f, G.Run);
		const float Lift = FMath::Lerp(FMath::Max(0.f, FMath::Cos(WalkPhase)) * 34.f * G.Walk, FMath::Max(0.f, FMath::Cos(RunPhase)) * 70.f, G.Run);
		float Upper = S, Lower = bFront ? -Lift : Lift * -.6f;
		Upper = FMath::Lerp(Upper, bFront ? 58.f : -52.f, G.Air);
		Lower = FMath::Lerp(Lower, bFront ? -75.f : -12.f, G.Air);
		Turn(4 + i, Upper + G.Low * (bFront ? 55.f : 62.f));
		Turn(8 + i, Lower - G.Low * (bFront ? 118.f : 122.f));
	}
	const float Look = FMath::Sin(G.Time * .7f) * 14.f * (1.f - G.Walk), Butt = FMath::Max(G.Shove, G.Trick);
	Turn(1, -Rock * .7f - G.Run * 24.f - G.Low * 48.f - G.Sleep * 50.f - Butt * 75.f, Look);
	Turn(2, G.Run * 18.f + G.Low * 44.f + FMath::Sin(G.Time * 1.3f) * 3.f, Look);
	Turn(3, G.Run * -55.f + FMath::Sin(G.Time * 9.f) * 6.f * (1.f - G.Run));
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
	PoseHoofed(Legs, Out, 40.f, 74.f);
	auto Add = [&](int32 Bone, float Pitch, float Yaw = 0.f, float Roll = 0.f) { Out[Bone].SetRotation(Out[Bone].GetRotation() * FRotator(Pitch, Yaw, Roll).Quaternion()); };
	Out[0].SetRotation(FRotator(0, -360.f * G.Shove, 0).Quaternion() * Out[0].GetRotation());   // whips its tail all the way round
	// Breathing: the head goes back, then forward.
	const float Breath = FMath::Sin(FMath::Clamp(1.f - G.Trick, 0.f, 1.f) * PI) * (G.Trick > 0.f);
	Add(1, -26.f * Breath); Add(2, 14.f * Breath);
	const float Lazy = FMath::Sin(G.Time * 2.2f), Awake = 1.f - G.Sleep;
	Out[3].SetRotation(FRotator(-8.f * G.Run + 6.f * Lazy * Awake + G.Low * -10.f, FMath::Sin(G.Time * 1.6f + G.Stride * .5f) * 18.f * Awake, 0).Quaternion());
	Out[12].SetRotation(FRotator(-12.f - 6.f * Lazy, FMath::Sin(G.Time * 1.6f + G.Stride * .5f - .9f) * 26.f * Awake + G.Low * 40.f, 0).Quaternion());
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
	const float Hop = G.Walk * (1.f - G.Air), Up = FMath::Max(0.f, FMath::Sin(G.Stride)), Push = FMath::Cos(G.Stride);
	const float Kick = FMath::Clamp(G.Trick * 1.6f, 0.f, 1.f), Upright = 1.f - Kick;
	Out[0].AddToTranslation(FVector(0, 0, Up * Hop * FMath::Lerp(16.f, 46.f, G.Run) - (1.f - Up) * Hop * 5.f - G.Low * 15.f - G.Sleep * 58.f));
	const float Lean = (-(Hop * 12.f + G.Run * 20.f) - Push * Hop * 6.f - G.Low * 62.f + G.Air * FMath::Clamp(G.Rise / 40.f, -14.f, 10.f)) * Upright + Kick * 48.f;
	Turn(0, Lean);
	const float Look = FMath::Sin(G.Time * .8f) * 22.f * (1.f - G.Walk) * (1.f - G.Low), Munch = FMath::Sin(G.Time * 7.f) * 3.f * G.Low;
	Turn(1, -Lean * .75f - G.Low * 34.f + Munch - Kick * 10.f, Look);
	Turn(2, -Lean * .55f + Push * Hop * 13.f - G.Low * 8.f + G.Air * -14.f, FMath::Sin(G.Time * 1.1f) * 5.f);
	Turn(3, -Lean * .2f + Push * Hop * 10.f - G.Air * 10.f, FMath::Sin(G.Time * 1.1f - .7f) * 8.f);
	const float Leg = -Push * Hop * FMath::Lerp(26.f, 46.f, G.Run), Reach = FMath::Max(0.f, Push) * Hop;
	// How the legs stand, measured from the ground up, so that the feet are flat on it and the heels rise last.
	const float Thigh = Leg + G.Low * 16.f, Shin = Thigh + Reach * 34.f - G.Low * 30.f, Foot = -Reach * 42.f;
	auto At = [](FVector V, float Pitch) { return FRotator(Pitch, 0, 0).RotateVector(V).Z; };
	const float Heel = At(FVector(-2, 0, -4), Lean) + At(FVector(30, 0, -24), Thigh) + At(FVector(-36, 0, -36), Shin);
	const float Lowest = Out[0].GetTranslation().Z + Heel + FMath::Min3(-5.5, At(FVector(12, 0, -14), Foot), At(FVector(46, 0, -15), Foot));
	const float Hopping = Up * Hop * FMath::Lerp(16.f, 46.f, G.Run);
	Out[0].AddToTranslation(FVector(0, 0, (Hopping - Lowest) * (1.f - G.Air) * Upright * (1.f - G.Sleep)));
	for (int32 i = 0; i < 2; ++i)
	{
		const float Side = i ? 1.f : -1.f, Boxing = i ? FMath::Clamp(G.Shove * 2.f - 1.f, 0.f, 1.f) : FMath::Clamp(1.f - FMath::Abs(G.Shove * 2.f - .9f), 0.f, 1.f) * (G.Shove > .02f);
		Turn(4 + i, 18.f - Lean * .5f + FMath::Sin(G.Stride) * Hop * 14.f + G.Low * 20.f + Boxing * 85.f + Kick * 20.f, -Side * 8.f, Side * -6.f);
		Turn(6 + i, FMath::Lerp(FMath::Lerp(Thigh - Lean, -26.f - Lean, G.Air), -4.f, Kick));
		Turn(8 + i, FMath::Lerp(FMath::Lerp(Shin - Thigh, 30.f, G.Air), 101.f, Kick));
		Turn(10 + i, FMath::Lerp(FMath::Lerp(Foot - Shin, -44.f, G.Air), -65.f, Kick));
	}
}

static void PoseOtter(const FGait& G, TArray<FTransform>& Out)
{
	auto Turn = [&](int32 Bone, float Pitch, float Yaw = 0.f, float Roll = 0.f) { Out[Bone].SetRotation(FRotator(Pitch, Yaw, Roll).Quaternion()); };
	const float Land = 1.f - G.Swim, Wave = FMath::Sin(G.Stride), Flow = FMath::Sin(G.Time * FMath::Lerp(3.f, 11.f, G.Walk));
	const float Bound = FMath::Lerp(6.f * G.Walk, 24.f, G.Run) * Land;
	Out[0].AddToTranslation(FVector(0, 0, (Wave * Bound * .35f + G.Run * 5.f) * Land - G.Low * 14.f * Land - G.Sleep * 12.f));
	const float Slap = FMath::Sin(G.Trick * PI) * 1.f, Sweep = G.Trick > 0.f ? FMath::Sin((1.f - G.Trick) * 2.f * PI) * 95.f : 0.f;
	Turn(0, Wave * Bound + G.Air * FMath::Clamp(G.Rise / 22.f, -25.f, 25.f) + Slap * 26.f - G.Low * G.Swim * 14.f, Flow * 5.f * G.Swim + Sweep * .35f);
	Turn(1, -Wave * Bound * 1.7f - Slap * 26.f, -Flow * 9.f * G.Swim - Sweep * .35f);
	const float Idle = (1.f - G.Walk) * Land;
	Turn(2, -Wave * Bound * .6f + 8.f * Idle + FMath::Sin(G.Time * 1.4f) * 4.f + G.Swim * (1.f - G.Low) * 14.f, FMath::Sin(G.Time * .9f) * 20.f * Idle + Sweep * .7f);
	Turn(3, Wave * Bound * .8f + FMath::Sin(G.Time * 5.f) * 5.f * Idle, -Flow * 20.f * G.Swim + FMath::Sin(G.Time * 2.f) * 10.f * Land);
	for (int32 i = 0; i < 4; ++i)
	{
		const bool bFront = i < 2;
		const float Phase = FMath::Lerp(G.Stride * 1.f + (bFront ? 0.f : PI) + (i % 2 ? PI : 0.f), G.Stride + (bFront ? 0.f : 2.4f) + (i % 2 ? .4f : 0.f), G.Run);
		const float Step = FMath::Sin(Phase) * FMath::Lerp(30.f * G.Walk, 56.f, G.Run);
		const float Paddle = bFront ? -62.f + Flow * 12.f : -78.f + FMath::Sin(G.Time * 13.f + i * PI) * 24.f * G.Walk;
		Turn(4 + i, FMath::Lerp(FMath::Lerp(Step, bFront ? 60.f : -60.f, G.Air), Paddle, G.Swim), 0.f, (i % 2 ? -1.f : 1.f) * G.Low * Land * 50.f);
	}
	Out[8].SetScale3D(FVector(G.bHolding || G.Trick > .02f ? 1.f + Slap * 1.3f : .001f));
	Turn(8, 0.f, 90.f);
}

static void PoseMonkey(const FGait& G, TArray<FTransform>& Out)
{
	auto Turn = [&](int32 Bone, float Pitch, float Yaw = 0.f, float Roll = 0.f) { Out[Bone].SetRotation(FRotator(Pitch, Yaw, Roll).Quaternion()); };
	const float Perch = G.Tree * (1.f - G.Swing), Four = FMath::Clamp(G.Walk * .5f + G.Run, 0.f, 1.f) * (1.f - G.Tree) * (1.f - G.Air);
	const float Wave = FMath::Sin(G.Stride);
	Out[0].AddToTranslation(FVector(0, 0, -Four * 6.f + Wave * G.Run * 8.f - G.Low * 22.f - G.Sleep * 36.f - Perch * 12.f));
	const float Lean = -8.f * G.Walk - Four * 52.f - Wave * G.Run * 10.f - G.Low * 48.f + G.Swing * 14.f + G.Trick * 14.f;
	Turn(0, Lean);
	const float Look = FMath::Sin(G.Time * 1.2f) * 26.f * (1.f - G.Walk) * (1.f - G.Swing);
	Turn(1, -Lean * .85f + FMath::Sin(G.Time * 2.1f) * 4.f, Look, FMath::Sin(G.Time * .9f) * 7.f);
	Turn(2, -Lean * .5f - 24.f + FMath::Sin(G.Time * 2.3f) * 9.f, FMath::Sin(G.Time * 1.7f) * 14.f);
	Turn(3, -34.f + FMath::Sin(G.Time * 2.3f - .8f) * 14.f, FMath::Sin(G.Time * 1.7f - .8f) * 18.f);
	for (int32 i = 0; i < 2; ++i)
	{
		const float Side = i ? 1.f : -1.f, Phase = G.Stride + i * PI * (1.f - G.Run * .8f);
		const float Step = FMath::Sin(Phase) * FMath::Lerp(28.f * G.Walk, 52.f, G.Run);
		const float Throw = i ? G.Trick : 0.f, Slap = i ? 0.f : G.Shove;
		float Arm = FMath::Lerp(8.f + Step * .8f, -Lean + Step, Four), Hand = 14.f + FMath::Max(0.f, FMath::Cos(Phase)) * 34.f * G.Walk;
		Arm = FMath::Lerp(Arm, 120.f, G.Air); Hand = FMath::Lerp(Hand, 30.f, G.Air);
		if (Perch > 0.f) { Arm = FMath::Lerp(Arm, i ? 48.f : 165.f, Perch); Hand = FMath::Lerp(Hand, i ? 60.f : 18.f, Perch); }   // one hand on the branch above
		Arm = FMath::Lerp(Arm, 172.f - Lean - i * 26.f, G.Swing); Hand = FMath::Lerp(Hand, 6.f, G.Swing);
		Arm = FMath::Lerp(Arm, 200.f - (1.f - Throw) * 170.f, FMath::Clamp(Throw * 4.f, 0.f, 1.f));
		Arm = FMath::Lerp(Arm, 95.f, Slap);
		Turn(4 + i, Arm + G.Low * 55.f, 0.f, Side * -(6.f + Slap * 20.f));
		Turn(6 + i, Hand);
		const float Back = FMath::Sin(Phase + PI * FMath::Lerp(1.f, .85f, G.Run)) * FMath::Lerp(30.f * G.Walk, 54.f, G.Run);
		float Thigh = -Lean * Four + Back + Four * 14.f, Shin = -Four * 22.f - FMath::Max(0.f, FMath::Cos(Phase + PI)) * 40.f * G.Walk;
		Thigh = FMath::Lerp(Thigh, 40.f, G.Air); Shin = FMath::Lerp(Shin, -70.f, G.Air);
		Thigh = FMath::Lerp(Thigh, 92.f, Perch); Shin = FMath::Lerp(Shin, -100.f, Perch);
		Thigh = FMath::Lerp(Thigh, 38.f + i * 24.f, G.Swing); Shin = FMath::Lerp(Shin, -58.f, G.Swing);
		Turn(8 + i, Thigh + G.Low * 118.f, 0.f, Side * -8.f);
		Turn(10 + i, Shin - G.Low * 125.f);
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
	case EWild::Jungle:   // bends over and drums on its own behind
		Add(0, -58.f, Slow * 10.f, Beat * 6.f); Add(1, 58.f, Slow * 30.f); Add(2, 60.f, Beat * 30.f);
		for (int32 i = 0; i < 2; ++i) { Add(4 + i, -62.f + (i ? Beat : -Beat) * 34.f); Add(6 + i, 40.f); Add(8 + i, 52.f); }
		break;
	case EWild::Ruins:   // rears up, beats its wings and roars, or tries to
		Add(0, 34.f + Beat * 3.f, Slow * 8.f); Add(1, -6.f, Slow * 16.f); Add(2, -10.f + Beat * 9.f, 0.f, Slow * 12.f);
		for (int32 i = 0; i < 2; ++i) { Add(4 + i, 40.f + (i ? Beat : -Beat) * 22.f); Add(8 + i, -50.f); Add(6 + i, -34.f); }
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
	case EWild::Swamp: PoseOtter(G, Out); break;
	case EWild::Jungle: PoseMonkey(G, Out); break;
	case EWild::Ruins: PoseDragon(G, Out); break;
	}
	if (G.Dance > .001f) DanceMoves(Kind, G, Out);
}
