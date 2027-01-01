// What each map looks like: the shape and colour of the ground, light and fog, and which plants grow where.
#include "WildWorld.h"
#include "WildBurrow.h"
#include "HuntGame.h"
#include "LowPoly.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"

static float CreekDistance(float X, float Y) { return FMath::Abs(Y - (900.f + 750.f * FMath::Sin(X / 2600.f))); }
static float Noise(float X, float Y, float Size, float Seed) { return FMath::PerlinNoise2D(FVector2D(X, Y) / Size + Seed); }
static float ToCamp(float X, float Y) { return FVector2D::Distance(FVector2D(X, Y), AWildWorld::Camp); }
static const FVector2D Pool(2200.f, 1800.f);   // the savanna's waterhole
static float ToPool(float X, float Y) { return FVector2D::Distance(FVector2D(X, Y), Pool) * (1.f + .22f * Noise(X, Y, 700.f, 3.3f)); }

// ---- Shape of the ground

float AWildWorld::Height(float X, float Y)
{
	if (Kind == EWild::Burrow) return Burrow::Height(X, Y);
	float H = 0.f;
	switch (Kind)
	{
	case EWild::Forest:
	case EWild::Jungle:
	case EWild::Ruins:
	{
		const bool bForest = Kind == EWild::Forest;
		H = bForest ? Noise(X, Y, 3100.f, 7.3f) * 330.f + Noise(X, Y, 900.f, 41.7f) * 55.f : Kind == EWild::Ruins ? Noise(X, Y, 3400.f, 47.3f) * 560.f + Noise(X, Y, 1000.f, 13.7f) * 60.f : Noise(X, Y, 2700.f, 17.3f) * 520.f + Noise(X, Y, 800.f, 61.7f) * 80.f;
		const float Creek = CreekDistance(X, Y);
		H *= FMath::SmoothStep(300.f, 1900.f, Creek);
		H = FMath::Lerp(H, -135.f, 1.f - FMath::SmoothStep(130.f, 520.f, Creek));
		break;
	}
	case EWild::Savanna:
		H = Noise(X, Y, 4300.f, 27.3f) * 290.f + Noise(X, Y, 1200.f, 11.7f) * 45.f;
		H = FMath::Lerp(-150.f, H * FMath::SmoothStep(700.f, 2400.f, ToPool(X, Y)), FMath::SmoothStep(450.f, 1150.f, ToPool(X, Y)));
		break;
	case EWild::Mountain:
	{
		// Shelves with cliffs between them, and slopes here and there that people can walk up.
		const float Base = 240.f + Noise(X, Y, 3300.f, 5.3f) * 820.f + Noise(X, Y, 1200.f, 31.7f) * 130.f + 1150.f * FMath::SmoothStep(-5200.f, 7000.f, Y);
		const float Shelf = 470.f, Level = FMath::FloorToFloat(Base / Shelf);
		const float Cliffs = (Level + FMath::SmoothStep(.4f, .6f, Base / Shelf - Level)) * Shelf;
		H = FMath::Lerp(Cliffs, Base, FMath::SmoothStep(-.02f, .2f, Noise(X, Y, 1700.f, 77.f))) + Noise(X, Y, 420.f, 3.f) * 26.f;
		break;
	}
	case EWild::Swamp:
		H = FMath::Clamp(Noise(X, Y, 1700.f, 9.3f) * 330.f + Noise(X, Y, 560.f, 21.7f) * 60.f - 34.f, -152.f, 130.f);
		break;
	}
	H *= FMath::SmoothStep(1300.f, Kind == EWild::Mountain ? 3600.f : 2600.f, ToCamp(X, Y));
	return H + FMath::SmoothStep(PlayHalfSize - 200.f, PlayHalfSize + 2600.f, FMath::Max(FMath::Abs(X), FMath::Abs(Y))) * 1500.f;
}

float AWildWorld::WaterZ() { return Kind == EWild::Savanna ? -72.f : Kind == EWild::Swamp ? -40.f : -80.f; }

float AWildWorld::Depth(float X, float Y)
{
	const bool bWet = Kind == EWild::Swamp || (Kind == EWild::Savanna ? ToPool(X, Y) < 1200.f : Kind != EWild::Mountain && Kind != EWild::Burrow && CreekDistance(X, Y) < 520.f);
	return bWet ? FMath::Max(0.f, WaterZ() - Height(X, Y)) : 0.f;
}

/** Above 0 where the savanna's grass grows tall. */
static float GrassField(float X, float Y)
{
	return FMath::Min3(Noise(X, Y, 1500.f, 5.f) - .02f, (ToCamp(X, Y) - 1700.f) / 1000.f, (ToPool(X, Y) - 1250.f) / 1000.f);
}

// ---- Colour of the ground

FLinearColor AWildWorld::GroundColour(const FVector& P)
{
	if (Kind == EWild::Burrow)
	{
		const float Near = ToCamp(P.X, P.Y);
		return FMath::Lerp(FLinearColor(150, 112, 76), Burrow::Colour(P), FMath::SmoothStep(700.f, 1300.f, Near));
	}
	const float Patch = Noise(P.X, P.Y, 700.f, 3.f), Fine = Noise(P.X, P.Y, 330.f, 9.f), Wet = Depth(P.X, P.Y);
	const float Above = P.Z - WaterZ();   // dry ground just over the water looks damp
	FLinearColor Col, Trodden(128, 98, 66);
	switch (Kind)
	{
	default:
		Col = FMath::Lerp(FLinearColor(134, 92, 48), FLinearColor(110, 106, 52), FMath::SmoothStep(-.22f, .22f, Patch));
		Col = FMath::Lerp(Col, FLinearColor(180, 106, 46), .6f * FMath::SmoothStep(.1f, .35f, Fine));
		if (CreekDistance(P.X, P.Y) < 420.f) Col = FMath::Lerp(FLinearColor(146, 126, 92), Col, FMath::SmoothStep(250.f, 420.f, CreekDistance(P.X, P.Y)));
		break;
	case EWild::Savanna:
		Col = FMath::Lerp(FLinearColor(196, 150, 78), FLinearColor(184, 158, 72), FMath::SmoothStep(-.2f, .2f, Patch));
		Col = FMath::Lerp(Col, FLinearColor(188, 110, 58), .7f * FMath::SmoothStep(.08f, .34f, Fine - Patch * .4f));
		Col = FMath::Lerp(FLinearColor(140, 108, 70), Col, FMath::SmoothStep(620.f, 1250.f, ToPool(P.X, P.Y)));
		Trodden = FLinearColor(176, 124, 74);
		break;
	case EWild::Mountain:
	{
		const float Flat = GroundNormal(P.X, P.Y).Z;
		Col = FMath::Lerp(FLinearColor(206, 218, 234), FLinearColor(238, 242, 248), FMath::SmoothStep(-.2f, .2f, Patch));
		const float Band = Noise(P.X * .3f, P.Z * 7.f, 330.f, 2.f);
		Col = FMath::Lerp(FLinearColor(112, 106, 108) * (1.f + Band * .5f), Col, FMath::SmoothStep(.62f, .8f, Flat + Fine * .12f));
		Trodden = FLinearColor(196, 200, 210);
		break;
	}
	case EWild::Swamp:
		Col = FMath::Lerp(FLinearColor(74, 82, 40), FLinearColor(92, 100, 46), FMath::SmoothStep(-.2f, .2f, Patch));
		Col = FMath::Lerp(Col, FLinearColor(84, 66, 42), .7f * FMath::SmoothStep(.05f, .3f, Fine));
		Col = FMath::Lerp(FLinearColor(66, 56, 38), Col, FMath::SmoothStep(4.f, 46.f, Above));
		Trodden = FLinearColor(92, 76, 50);
		break;
	case EWild::Jungle:
		Col = FMath::Lerp(FLinearColor(58, 80, 36), FLinearColor(78, 104, 42), FMath::SmoothStep(-.2f, .2f, Patch));
		Col = FMath::Lerp(Col, FLinearColor(112, 74, 44), .75f * FMath::SmoothStep(.08f, .32f, Fine));
		if (CreekDistance(P.X, P.Y) < 440.f) Col = FMath::Lerp(FLinearColor(186, 160, 112), Col, FMath::SmoothStep(280.f, 440.f, CreekDistance(P.X, P.Y)));
		Trodden = FLinearColor(122, 88, 56);
		break;
	case EWild::Ruins:
		Col = FMath::Lerp(FLinearColor(66, 60, 66), FLinearColor(92, 84, 86), FMath::SmoothStep(-.22f, .22f, Patch));
		Col = FMath::Lerp(Col, FLinearColor(112, 68, 52), .5f * FMath::SmoothStep(.08f, .32f, Fine));
		Col = FMath::Lerp(FLinearColor(196, 74, 26), Col, FMath::SmoothStep(300.f, 520.f, CreekDistance(P.X, P.Y)));   // baked by the lava
		Trodden = FLinearColor(104, 86, 78);
		break;
	}
	if (Wet > 0.f) Col *= .8f;
	else if (!HasLava() && Kind != EWild::Mountain && Above < 40.f) Col *= FMath::Lerp(.8f, 1.f, FMath::SmoothStep(0.f, 40.f, Above));
	const float Camping = ToCamp(P.X, P.Y);
	if (Camping < 1300.f) Col = FMath::Lerp(Trodden, Col, FMath::SmoothStep(700.f, 1300.f, Camping));
	return Col * (1.f + Fine * (Kind == EWild::Mountain ? .06f : .14f));
}

// ---- Light

void AWildWorld::SetMood()
{
	struct FMood { FRotator Sun; float Bright; FLinearColor SunColour; float SkyBright, Fog, MaxFog, Falloff; FLinearColor FogColour; float Exposure; FLinearColor SkyColour; };
	static const FMood Moods[WildCount] = {
		{FRotator(-33, 38, 0), 7.f, FLinearColor(1.f, .86f, .68f), 3.f, .01f, .7f, .12f, FLinearColor(.46f, .36f, .28f), .45f, FLinearColor::White},
		{FRotator(-27, 28, 0), 8.f, FLinearColor(1.f, .83f, .6f), 1.6f, .007f, .6f, .1f, FLinearColor(.56f, .46f, .34f), .36f, FLinearColor(1.5f, 1.9f, 2.6f)},
		{FRotator(-29, -140, 0), 5.2f, FLinearColor(1.f, .93f, .84f), 1.4f, .012f, .75f, .05f, FLinearColor(.5f, .58f, .7f), .1f, FLinearColor(1.3f, 1.55f, 1.9f)},
		{FRotator(-38, 60, 0), 3.8f, FLinearColor(1.f, .94f, .72f), 3.4f, .17f, .96f, .1f, FLinearColor(.24f, .3f, .2f), .6f, FLinearColor::White},
		{FRotator(-52, 50, 0), 7.6f, FLinearColor(1.f, .92f, .74f), 2.f, .02f, .75f, .1f, FLinearColor(.26f, .38f, .28f), .45f, FLinearColor(1.4f, 1.7f, 2.1f)},
		{FRotator(-24, 150, 0), 6.6f, FLinearColor(1.f, .74f, .56f), 3.6f, .009f, .6f, .1f, FLinearColor(.26f, .085f, .05f), 1.15f, FLinearColor(1.15f, .5f, .42f)},
		{FRotator(-40, 125, 0), 7.f, FLinearColor(1.f, .9f, .7f), 2.2f, .008f, .6f, .1f, FLinearColor(.5f, .5f, .44f), .55f, FLinearColor(1.3f, 1.6f, 2.f)},
	};
	const FMood& M = Moods[int32(Kind)];
	Sun->SetRelativeRotation(M.Sun);
	Sun->SetIntensity(M.Bright);
	Sun->SetLightColor(M.SunColour);
	Sky->SetIntensity(M.SkyBright);
	SkyBright = M.SkyBright;
	Atmosphere->SetSkyLuminanceFactor(M.SkyColour);
	FogThickness = M.Fog; FogMost = M.MaxFog; FogColour = M.FogColour; SunBright = M.Bright;
	Fog->SetFogDensity(M.Fog);
	Fog->SetFogMaxOpacity(M.MaxFog);
	Fog->SetFogHeightFalloff(M.Falloff);
	Fog->SetFogInscatteringColor(M.FogColour);
	Post->Settings.AutoExposureBias = M.Exposure;
	// Each map its own touch of colour: how vivid, how much contrast, and the tint of what is in the shade.
	struct FTouch { float Vivid, Contrast; FLinearColor Shade; float Bloom; };
	static const FTouch Touches[WildCount] = {
		{1.08f, 1.04f, FLinearColor(.97f, .98f, 1.1f), .5f}, {.97f, 1.05f, FLinearColor(1.f, .97f, 1.06f), .5f}, {1.12f, 1.05f, FLinearColor(.94f, 1.f, 1.12f), .6f},
		{1.05f, 1.12f, FLinearColor(.95f, 1.03f, 1.02f), .5f}, {1.02f, 1.08f, FLinearColor(.95f, 1.f, 1.1f), .5f}, {.94f, 1.03f, FLinearColor(.95f, .96f, 1.16f), .9f}, {1.08f, 1.02f, FLinearColor(1.f, .97f, 1.08f), .8f}};
	const FTouch& Touch = Touches[int32(Kind)];
	FPostProcessSettings& Look = Post->Settings;
	Look.bOverride_ColorSaturation = Look.bOverride_ColorContrast = Look.bOverride_ColorGainShadows = Look.bOverride_BloomIntensity = true;
	Look.ColorSaturation = FVector4(1, 1, 1, Touch.Vivid);
	Look.ColorContrast = FVector4(1, 1, 1, Touch.Contrast);
	Look.ColorGainShadows = FVector4(Touch.Shade.R, Touch.Shade.G, Touch.Shade.B, 1);
	Look.BloomIntensity = Touch.Bloom;
}

// ---- Plants

/** Hands out free spots and remembers what goes where. */
struct FPlanter
{
	FRandomStream R;
	TMap<FName, TArray<FTransform>> Spots;
	TArray<FVector>& Solid;
	FPlanter(int32 Seed, TArray<FVector>& InSolid) : R(Seed), Solid(InSolid) {}

	bool Free(const FVector2D& P, float Radius, float CampGap) const
	{
		if (FVector2D::Distance(P, AWildWorld::Camp) < CampGap) return false;
		for (const FVector& S : Solid) if (FVector2D::DistSquared(P, FVector2D(S.X, S.Y)) < FMath::Square(Radius + S.Z)) return false;
		return true;
	}
	FVector2D Random(float Half) { const float X = R.FRandRange(-Half, Half); return FVector2D(X, R.FRandRange(-Half, Half)); }
	FName Pick(const TCHAR* Name, int32 Kinds) { return *FString::Printf(TEXT("%s%d"), Name, R.RandRange(0, Kinds - 1)); }
	void Put(FName Mesh, const FVector2D& P, float Scale, float Sink = 0.f, bool bTilt = false)
	{
		FQuat Q(FVector::UpVector, R.FRandRange(0, 2 * PI));
		const FString Name = Mesh.ToString();
		if (bTilt || Name.StartsWith(TEXT("Grass")) || Name.StartsWith(TEXT("TallGrass")) || Name.StartsWith(TEXT("Fern")))   // these grow out of the slope
			Q = FQuat::FindBetweenNormals(FVector::UpVector, AWildWorld::GroundNormal(P.X, P.Y)) * Q;
		if (Name.StartsWith(TEXT("Reeds"))) Sink += FMath::Min(34.f, 42.f * float(1.f - AWildWorld::GroundNormal(P.X, P.Y).Z) * 2.2f + 3.f);   // these stand straight, so they go deeper into a slope
		Spots.FindOrAdd(Mesh).Add(FTransform(Q, AWildWorld::Ground(P.X, P.Y, -Sink), FVector(Scale)));
	}
	void Block(const FVector2D& P, float Radius) { Solid.Add(FVector(P.X, P.Y, Radius)); }
};
static bool Inside(const FVector2D& P) { return FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) < AWildWorld::PlayHalfSize; }

void AWildWorld::BuildPlants()
{
	FPlanter Plant(Seed, Obstacles);
	switch (Kind)
	{
	case EWild::Forest: PlantForest(Plant); break;
	case EWild::Savanna: PlantSavanna(Plant); break;
	case EWild::Mountain: PlantMountain(Plant); break;
	case EWild::Swamp: PlantSwamp(Plant); break;
	case EWild::Jungle: PlantJungle(Plant); break;
	case EWild::Ruins: PlantRuins(Plant); break;
	case EWild::Burrow: PlantBurrow(Plant); break;
	}
	// A little grass around everything that stands on the ground, so that nothing looks put there.
	static const TCHAR* Tufts[WildCount] = {TEXT("Grass"), TEXT("GrassDry"), TEXT("GrassFrost"), TEXT("GrassMarsh"), TEXT("GrassLush"), TEXT("GrassMagic"), nullptr};
	if (const TCHAR* Tuft = Tufts[int32(Kind)])
		for (const FVector& O : Obstacles)
			for (int32 i = Plant.R.RandRange(2, 5); i > 0; --i)
			{
				const FVector2D P = FVector2D(O) + FVector2D(FRotator(0, Plant.R.FRandRange(0.f, 360.f), 0).Vector()) * O.Z * Plant.R.FRandRange(.45f, .85f);
				if (ToCamp(P.X, P.Y) > 1000.f && Depth(P.X, P.Y) < 5.f && (Kind != EWild::Ruins || CreekDistance(P.X, P.Y) > 400.f)) Plant.Put(Tuft, P, Plant.R.FRandRange(.6f, 1.15f));
			}
	int32 Total = 0;
	for (const auto& S : Plant.Spots)
	{
		const FString Name = S.Key.ToString();
		auto Is = [&](std::initializer_list<const TCHAR*> Names) { for (const TCHAR* N : Names) if (Name.StartsWith(N)) return true; return false; };
		const bool bSolid = Is({TEXT("Maple"), TEXT("Pine"), TEXT("Rock"), TEXT("Log"), TEXT("Acacia"), TEXT("Baobab"), TEXT("Mound"), TEXT("SnowPine"), TEXT("SnowRock"), TEXT("Cypress"), TEXT("Kapok"), TEXT("Palm"), TEXT("Tower"), TEXT("RuinWall"), TEXT("Pillar"), TEXT("Crystal"), TEXT("Basalt"), TEXT("Beam"), TEXT("HayBale"), TEXT("Fence"), TEXT("Scarecrow")});
		const bool bSmall = Is({TEXT("Grass"), TEXT("Mushroom"), TEXT("Reeds"), TEXT("Fern"), TEXT("Litter"), TEXT("Lily"), TEXT("Flower"), TEXT("Shroom"), TEXT("Roots"), TEXT("Pumpkin")}), bField = Is({TEXT("TallGrass"), TEXT("Corn")});
		AddInstances(S.Key, S.Value, bSolid, !bSmall && !bField, bSmall ? 6000.f : bField ? 9500.f : 0.f);
		Total += S.Value.Num();
	}
	UE_LOG(LogHunt, Log, TEXT("%s has %d plants and rocks, %d trees to climb"), WildRig::Species(Kind).Map, Total, Trees.Num());
}

void AWildWorld::PlantForest(FPlanter& Plant)
{
	FRandomStream& R = Plant.R;
	auto Dry = [](const FVector2D& P, float Gap) { return CreekDistance(P.X, P.Y) >= Gap; };
	for (int32 i = 0; i < 1500 && Obstacles.Num() < 640; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize + 1800.f);
		if (Noise(P.X, P.Y, 1500.f, 21.f) < -.28f) continue;   // clearings
		if (!Plant.Free(P, 185.f, 1500.f) || !Dry(P, 420.f)) continue;
		const int32 Which = R.RandRange(0, 9);
		const float Scale = R.FRandRange(.8f, 1.35f);
		if (Which < 7 && Inside(P)) Trees.Add(FVector(P.X, P.Y, Scale));
		Plant.Put(*(Which < 7 ? FString::Printf(TEXT("Maple%d"), Which % 4) : FString::Printf(TEXT("Pine%d"), Which % 2)), P, Scale);
		Plant.Block(P, 170.f);
	}
	for (int32 i = 0; i < 75; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize);
		if (!Plant.Free(P, 120.f, 1500.f)) continue;
		Plant.Put(Plant.Pick(TEXT("Rock"), 2), P, R.FRandRange(.6f, 1.7f), 12.f, true);
		Plant.Block(P, 130.f);
	}
	for (int32 i = 0; i < 60; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize - 300.f);
		if (!Plant.Free(P, 190.f, 1600.f) || !Dry(P, 420.f)) continue;
		Plant.Put("Log", P, R.FRandRange(.85f, 1.2f), 6.f, true);
		Plant.Block(P, 160.f);
	}
	for (int32 i = 0; i < 130; ++i)   // clumps of bushes make the hiding places
	{
		const FVector2D Middle = Plant.Random(PlayHalfSize - 200.f);
		const int32 Count = R.RandRange(1, 5);
		for (int32 j = 0; j < Count; ++j)
		{
			const FVector2D P = Middle + Plant.Random(260.f);
			if (ToCamp(P.X, P.Y) < 1600.f || !Dry(P, 480.f)) continue;
			const float Scale = R.FRandRange(1.05f, 1.6f);
			Plant.Put(Plant.Pick(TEXT("Bush"), 3), P, Scale, 8.f);
			Bushes.Add(FVector(P.X, P.Y, Scale));
		}
	}
	for (int32 i = 0; i < 6500; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize + 300.f);
		if (ToCamp(P.X, P.Y) > 900.f && Dry(P, 330.f) && Noise(P.X, P.Y, 700.f, 3.f) >= -.15f) Plant.Put("Grass", P, R.FRandRange(.8f, 1.7f));
	}
	for (int32 i = 0; i < 160; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize);
		if (Dry(P, 400.f)) Plant.Put("Mushroom", P, R.FRandRange(.8f, 1.6f));
	}
	for (int32 i = 0; i < 900; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize + 300.f);
		if (ToCamp(P.X, P.Y) > 1100.f && Dry(P, 430.f) && Noise(P.X, P.Y, 1100.f, 13.f) >= -.05f) Plant.Put(Plant.Pick(TEXT("Fern"), 2), P, R.FRandRange(.8f, 1.5f));
	}
	for (int32 i = 0; i < 520; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize + 300.f);
		if (Dry(P, 190.f) && !Dry(P, 420.f)) Plant.Put("Reeds", P, R.FRandRange(.8f, 1.3f));
	}
	for (const FVector& T : Trees)   // fallen leaves under the maples
		for (int32 i = 0; i < 2; ++i)
			Plant.Put(Plant.Pick(TEXT("Litter"), 4), FVector2D(T) + Plant.Random(230.f), R.FRandRange(.9f, 1.3f), 0.f, true);
}

void AWildWorld::PlantSavanna(FPlanter& Plant)
{
	FRandomStream& R = Plant.R;
	auto Dry = [](const FVector2D& P) { return ToPool(P.X, P.Y) > 1250.f; };
	for (int32 i = 0; i < 9; ++i)   // a few giants that everyone can find their way by
	{
		const FVector2D P = Plant.Random(PlayHalfSize - 900.f);
		if (!Dry(P) || !Plant.Free(P, 1600.f, 2600.f)) continue;
		Plant.Put("Baobab", P, R.FRandRange(.9f, 1.25f));
		Plant.Block(P, 260.f);
	}
	for (int32 i = 0; i < 700 && Obstacles.Num() < 150; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize + 2200.f);
		if (!Dry(P) || !Plant.Free(P, 480.f, 1700.f)) continue;
		Plant.Put(Plant.Pick(TEXT("Acacia"), 3), P, R.FRandRange(.8f, 1.3f));
		Plant.Block(P, 130.f);
	}
	for (int32 i = 0; i < 26; ++i)   // heaps of boulders
	{
		const FVector2D Middle = Plant.Random(PlayHalfSize - 400.f);
		if (!Dry(Middle) || !Plant.Free(Middle, 420.f, 1900.f)) continue;
		for (int32 j = R.RandRange(1, 5); j > 0; --j)
		{
			const FVector2D P = Middle + Plant.Random(300.f);
			Plant.Put(Plant.Pick(TEXT("RockRed"), 2), P, R.FRandRange(.8f, 2.4f), 16.f, true);
			Plant.Block(P, 170.f);
		}
	}
	for (int32 i = 0; i < 70; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize);
		if (!Dry(P) || !Plant.Free(P, 150.f, 1700.f)) continue;
		Plant.Put("Mound", P, R.FRandRange(.6f, 1.35f), 8.f);
		Plant.Block(P, 90.f);
	}
	const float Cell = 112.f;   // fields of tall grass
	for (float X = -PlayHalfSize - 600; X < PlayHalfSize + 600; X += Cell) for (float Y = -PlayHalfSize - 600; Y < PlayHalfSize + 600; Y += Cell)
	{
		const FVector2D P(X + R.FRandRange(-48, 48), Y + R.FRandRange(-48, 48));
		const float Field = GrassField(P.X, P.Y);
		if (Field < 0.f) { if (R.FRand() < .11f && ToCamp(P.X, P.Y) > 900.f && Dry(P)) Plant.Put("GrassDry", P, R.FRandRange(.8f, 1.7f)); continue; }
		Plant.Put(Plant.Pick(TEXT("TallGrass"), 2), P, FMath::Lerp(.62f, 1.f, FMath::SmoothStep(0.f, .1f, Field)) * R.FRandRange(.85f, 1.15f));
		if (Field > .06f && Inside(P)) Bushes.Add(FVector(P.X, P.Y, 1.f));
	}
	for (int32 i = 0; i < 110; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize);
		if (!Dry(P) || ToCamp(P.X, P.Y) < 1600.f) continue;
		Plant.Put("BushDry", P, R.FRandRange(.8f, 1.35f), 8.f);
		Bushes.Add(FVector(P.X, P.Y, 1.f));
	}
	for (int32 i = 0; i < 150; ++i)
	{
		const FVector2D P = Pool + FVector2D(FRotator(0, R.FRandRange(0, 360), 0).Vector()) * R.FRandRange(650, 1200);
		if (Depth(P.X, P.Y) < 40.f && P.Y > Pool.Y - 500) Plant.Put("Reeds", P, R.FRandRange(.8f, 1.4f));
	}
}

void AWildWorld::PlantMountain(FPlanter& Plant)
{
	FRandomStream& R = Plant.R;
	auto Flat = [](const FVector2D& P) { return GroundNormal(P.X, P.Y).Z; };
	for (int32 i = 0; i < 2600 && Obstacles.Num() < 430; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize + 2000.f);
		if (Noise(P.X, P.Y, 1500.f, 21.f) < -.12f || Flat(P) < .84f || !Plant.Free(P, 200.f, 1500.f)) continue;
		Plant.Put(Plant.Pick(TEXT("SnowPine"), 2), P, R.FRandRange(.65f, 1.25f));
		Plant.Block(P, 150.f);
	}
	for (int32 i = 0; i < 260; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize);
		if (Flat(P) < .8f || !Plant.Free(P, 130.f, 1500.f)) continue;
		Plant.Put(Plant.Pick(TEXT("SnowRock"), 2), P, R.FRandRange(.6f, 2.1f), 14.f, true);
		Plant.Block(P, 130.f);
	}
	for (int32 i = 0; i < 40; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize - 300.f);
		if (Flat(P) < .9f || !Plant.Free(P, 190.f, 1600.f)) continue;
		Plant.Put("LogSnow", P, R.FRandRange(.85f, 1.2f), 6.f, true);
		Plant.Block(P, 160.f);
	}
	for (int32 i = 0; i < 150; ++i)
	{
		const FVector2D Middle = Plant.Random(PlayHalfSize - 200.f);
		for (int32 j = R.RandRange(1, 4); j > 0; --j)
		{
			const FVector2D P = Middle + Plant.Random(240.f);
			if (ToCamp(P.X, P.Y) < 1600.f || Flat(P) < .84f) continue;
			Plant.Put("BushSnow", P, R.FRandRange(1.f, 1.5f), 8.f);
			Bushes.Add(FVector(P.X, P.Y, 1.f));
		}
	}
	for (int32 i = 0; i < 1100; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize + 300.f);
		if (ToCamp(P.X, P.Y) > 900.f && Flat(P) > .85f && Noise(P.X, P.Y, 700.f, 3.f) > .05f) Plant.Put("GrassFrost", P, R.FRandRange(.7f, 1.3f));
	}
}

void AWildWorld::PlantSwamp(FPlanter& Plant)
{
	FRandomStream& R = Plant.R;
	auto Wet = [](const FVector2D& P) { return WaterZ() - Height(P.X, P.Y); };   // below 0 on dry land
	for (int32 i = 0; i < 2200 && Obstacles.Num() < 440; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize + 1600.f);
		if (Wet(P) > 75.f || !Plant.Free(P, 230.f, 1500.f)) continue;   // cypresses stand in shallow water too
		Plant.Put(Plant.Pick(TEXT("Cypress"), 3), P, R.FRandRange(.8f, 1.35f));
		Plant.Block(P, 150.f);
	}
	for (int32 i = 0; i < 110; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize - 300.f);
		if (Wet(P) > 45.f || !Plant.Free(P, 190.f, 1600.f)) continue;
		Plant.Put("Log", P, R.FRandRange(.85f, 1.3f), 6.f, true);
		Plant.Block(P, 160.f);
	}
	for (int32 i = 0; i < 50; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize);
		if (!Plant.Free(P, 120.f, 1500.f)) continue;
		Plant.Put(Plant.Pick(TEXT("Rock"), 2), P, R.FRandRange(.6f, 1.6f), 12.f, true);
		Plant.Block(P, 130.f);
	}
	for (int32 i = 0; i < 240; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize - 200.f);
		if (Wet(P) > -8.f || ToCamp(P.X, P.Y) < 1600.f) continue;
		Plant.Put("BushMarsh", P, R.FRandRange(.9f, 1.5f), 8.f);
		Bushes.Add(FVector(P.X, P.Y, 1.f));
	}
	for (int32 i = 0; i < 5200; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize + 300.f);
		const float W = Wet(P);
		if (ToCamp(P.X, P.Y) < 1000.f) continue;
		if (W > -25.f && W < 40.f) Plant.Put("Reeds", P, R.FRandRange(.9f, 1.7f));
		else if (W < -25.f && i % 3 < 2) Plant.Put(i % 2 ? "FernMarsh" : "GrassMarsh", P, R.FRandRange(.9f, 1.6f));
	}
	for (int32 i = 0; i < 1500; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize);
		const float W = Wet(P);
		if (W < 22.f || Noise(P.X, P.Y, 800.f, 14.f) < -.02f) continue;
		Plant.Spots.FindOrAdd(R.FRand() < .16f ? "LilyBloom" : "Lily").Add(FTransform(FRotator(0, R.FRandRange(0, 360), 0), FVector(P.X, P.Y, WaterZ() + 1.f), FVector(R.FRandRange(.7f, 1.5f))));
	}
	for (int32 i = 0; i < 150; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize);
		if (Wet(P) < -12.f) Plant.Put("Mushroom", P, R.FRandRange(1.f, 2.f));
	}
}

void AWildWorld::PlantJungle(FPlanter& Plant)
{
	FRandomStream& R = Plant.R;
	auto Dry = [](const FVector2D& P, float Gap) { return CreekDistance(P.X, P.Y) >= Gap; };
	for (int32 i = 0; i < 3000 && Obstacles.Num() < 420; ++i)   // big trees, close enough to swing between
	{
		const FVector2D P = Plant.Random(PlayHalfSize + 1700.f);
		if (!Plant.Free(P, 330.f, 1700.f) || !Dry(P, 440.f)) continue;
		const float Scale = R.FRandRange(.9f, 1.3f);
		if (Inside(P)) Trees.Add(FVector(P.X, P.Y, Scale));
		Plant.Put(Plant.Pick(TEXT("Kapok"), 3), P, Scale);
		Plant.Block(P, 200.f);
	}
	for (int32 i = 0; i < 260; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize + 600.f);
		if (!Plant.Free(P, 90.f, 1300.f) || !Dry(P, 340.f)) continue;
		Plant.Put(Plant.Pick(TEXT("Palm"), 2), P, R.FRandRange(.75f, 1.25f));
		Plant.Block(P, 90.f);
	}
	for (int32 i = 0; i < 70; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize);
		if (!Plant.Free(P, 120.f, 1500.f)) continue;
		Plant.Put(i % 4 ? Plant.Pick(TEXT("Rock"), 2) : FName("Log"), P, R.FRandRange(.7f, 1.6f), 12.f, true);
		Plant.Block(P, 140.f);
	}
	for (int32 i = 0; i < 420; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize - 100.f);
		if (ToCamp(P.X, P.Y) < 1500.f || !Dry(P, 420.f)) continue;
		Plant.Put(R.FRand() < .5f ? FName("BushLeafy") : Plant.Pick(TEXT("Banana"), 2), P, R.FRandRange(.9f, 1.5f), 6.f);
		Bushes.Add(FVector(P.X, P.Y, 1.f));
	}
	for (int32 i = 0; i < 7600; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize + 300.f);
		if (ToCamp(P.X, P.Y) < 1000.f || !Dry(P, 360.f)) continue;
		Plant.Put(i % 3 == 0 ? FName("FernJungle") : FName("GrassLush"), P, R.FRandRange(.8f, 1.8f));
	}
	for (int32 i = 0; i < 900; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize);
		if (ToCamp(P.X, P.Y) > 1000.f && Dry(P, 380.f)) Plant.Put(Plant.Pick(TEXT("Flower"), 2), P, R.FRandRange(.8f, 1.5f));
	}
}

void AWildWorld::PlantRuins(FPlanter& Plant)
{
	FRandomStream& R = Plant.R;
	auto Dry = [](const FVector2D& P, float Gap) { return CreekDistance(P.X, P.Y) >= Gap; };
	for (const float X : Bridges) for (int32 i = -4; i <= 4; ++i) Plant.Block(FVector2D(X, LavaMiddle(X) + i * 260.f), 230.f);   // keep the bridges free
	auto Even = [](const FVector2D& P, float Far) { float Low = 1e9f, High = -1e9f; for (int32 i = 0; i < 8; ++i) { const FVector2D Q = P + FVector2D(FRotator(0, i * 45.f, 0).Vector()) * Far; const float H = Height(Q.X, Q.Y); Low = FMath::Min(Low, H); High = FMath::Max(High, H); } return High - Low; };
	int32 Towers = 0;
	for (int32 i = 0; i < 900 && Towers < 14; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize - 500.f);
		if (!Plant.Free(P, 900.f, 2600.f) || !Dry(P, 900.f) || Even(P, 240.f) > 90.f) continue;
		Plant.Put(Plant.Pick(TEXT("Tower"), 2), P, R.FRandRange(.95f, 1.2f));
		Plant.Block(P, 340.f);
		++Towers;
	}
	for (int32 i = 0; i < 700 && Obstacles.Num() < 52; ++i)   // long broken walls
	{
		const FVector2D P = Plant.Random(PlayHalfSize - 300.f);
		if (!Plant.Free(P, 420.f, 1900.f) || !Dry(P, 780.f) || Even(P, 300.f) > 130.f) continue;
		Plant.Put(Plant.Pick(TEXT("RuinWall"), 2), P, R.FRandRange(.9f, 1.15f));
		Plant.Block(P, 330.f);
	}
	for (int32 i = 0; i < 110; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize);
		if (!Plant.Free(P, 130.f, 1500.f) || !Dry(P, 560.f)) continue;
		Plant.Put(Plant.Pick(TEXT("Pillar"), 2), P, R.FRandRange(.85f, 1.2f));
		Plant.Block(P, 80.f);
	}
	for (int32 i = 0; i < 1200 && Obstacles.Num() < 400; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize + 1800.f);
		if (!Plant.Free(P, 260.f, 1500.f) || !Dry(P, 440.f)) continue;
		const float Sort = R.FRand();
		if (Sort < .13f) { Plant.Put(Plant.Pick(TEXT("Crystal"), 3), P, R.FRandRange(.6f, 1.7f), 6.f, true); Plant.Block(P, 110.f); }
		else if (Sort < .4f) { Plant.Put(Plant.Pick(TEXT("Basalt"), 2), P, R.FRandRange(.8f, 1.6f), 20.f); Plant.Block(P, 170.f); }
		else { Plant.Put(R.FRand() < .5f ? "Maple4" : "Maple5", P, R.FRandRange(.75f, 1.15f)); Plant.Block(P, 170.f); }
	}
	for (int32 i = 0; i < 150; ++i)
	{
		const FVector2D Middle = Plant.Random(PlayHalfSize - 200.f);
		for (int32 j = R.RandRange(1, 5); j > 0; --j)
		{
			const FVector2D P = Middle + Plant.Random(260.f);
			if (ToCamp(P.X, P.Y) < 1600.f || !Dry(P, 480.f)) continue;
			Plant.Put("BushMagic", P, R.FRandRange(1.05f, 1.6f), 8.f);
			Bushes.Add(FVector(P.X, P.Y, 1.f));
		}
	}
	for (int32 i = 0; i < 6500; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize + 300.f);
		if (ToCamp(P.X, P.Y) < 1000.f || !Dry(P, 340.f)) continue;
		if (i % 8 == 0) Plant.Put("FernMagic", P, R.FRandRange(.9f, 1.6f));
		else if (Noise(P.X, P.Y, 700.f, 3.f) > -.12f) Plant.Put("GrassMagic", P, R.FRandRange(.8f, 1.7f));
	}
	for (int32 i = 0; i < 260; ++i)
	{
		const FVector2D P = Plant.Random(PlayHalfSize);
		if (Dry(P, 400.f)) Plant.Put("Ember", P, R.FRandRange(.9f, 2.4f));
	}
}

/** The tunnels: beams, lanterns, mushrooms that glow and heaps of leaves to hide in. On top, a farm full of holes. */
void AWildWorld::PlantBurrow(FPlanter& Plant)
{
	using namespace Burrow;
	FRandomStream& R = Plant.R;
	auto Side = [](const FVector2D& P, bool bHunter, float Room) { return IsOpen(P.X, P.Y, bHunter, Room); };
	for (int32 i = 0; i < Holes; ++i)
	{
		Plant.Put("HoleRim", Hole[i].Up, 1.f);
		Plant.Put("HoleRim", Hole[i].Under, 1.f);
		Plant.Solid.Add(FVector(Hole[i].Up.X, Hole[i].Up.Y, 1.f));
	}
	for (const FShape& Q : Shapes())
	{
		const FVector2D Along = Q.B - Q.A;
		const float Long = Along.Size();
		if (Q.bSmall || Long < 1.f) continue;
		const FVector2D Way = Along / Long, Across(-Way.Y, Way.X);
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
		if (Q.B.Y > 5000.f) continue;   // the open part of a ramp
		int32 n = 0;
		for (float T = 420.f; T < Long - 300.f; T += 820.f, ++n)
		{
			const FVector2D P = Q.A + Way * T;
			// Only where the tunnel has its usual width.
			if (!Side(P + Across * 170.f, true, 0.f) || !Side(P - Across * 170.f, true, 0.f) || Side(P + Across * 330.f, true, 0.f) || Side(P - Across * 330.f, true, 0.f)) continue;
			Plant.Spots.FindOrAdd("Beam").Add(FTransform(FRotator(0, Yaw, 0), Ground(P.X, P.Y)));
			for (const float S : {-1.f, 1.f}) Plant.Block(P + Across * S * 205.f, 14.f);
			if (n % 2) continue;
			const FTransform Lamp(FRotator(0, Yaw, 0), Ground(P.X, P.Y));
			Plant.Spots.FindOrAdd("Lantern").Add(Lamp);
			Plant.Spots.FindOrAdd("ShroomLamp").Add(Lamp);   // the bright part
			Glows.Add(FVector4(P.X, P.Y, 250.f, 2.f));
		}
	}
	for (const float X : RampX)   // the way out
		for (const float S : {-1.f, 1.f}) Plant.Spots.FindOrAdd("ExitSign").Add(FTransform(FRotator(0, 90, 0), Ground(X + S * 165.f, RampFrom - 60.f)));
	// Mushrooms along the walls: a cluster and its light, and small ones around it.
	for (int32 i = 0; i < 5000 && Glows.Num() < 92; ++i)
	{
		const FVector2D P(R.FRandRange(-8500.f, 8500.f), R.FRandRange(-8400.f, 3900.f));
		if (!Side(P, false, 25.f) || Side(P, false, 95.f)) continue;
		bool bFar = true;
		for (const FVector4& G : Glows) bFar &= FVector2D::Distance(P, FVector2D(G.X, G.Y)) > 860.f;
		if (!bFar) continue;
		const int32 Which = R.RandRange(0, 1);
		Plant.Put(Which ? "Shroom1" : "Shroom0", P, R.FRandRange(1.1f, 1.7f));
		for (int32 k = 0; k < 5; ++k)
		{
			const FVector2D Near = P + Plant.Random(240.f);
			if (Side(Near, false, 15.f) && !Side(Near, false, 110.f)) Plant.Put(Which ? "Shroom1" : "Shroom0", Near, R.FRandRange(.35f, .8f));
		}
		Glows.Add(FVector4(P.X, P.Y, Ground(P.X, P.Y).Z + 95.f, Which));
	}
	for (int32 i = 0; i < 5200; ++i)
	{
		const FVector2D P(R.FRandRange(-8600.f, 8600.f), R.FRandRange(-8500.f, 4200.f));
		if (!Side(P, false, 10.f)) continue;
		const float High = Ceiling(P.X, P.Y);
		if (i % 3 == 0 && High > 380.f) Plant.Spots.FindOrAdd("Roots").Add(FTransform(FRotator(0, R.FRandRange(0.f, 360.f), 0), FVector(P.X, P.Y, High + 6.f), FVector(R.FRandRange(.6f, 1.3f))));
		if (i % 3 == 1 && !Side(P, true, 60.f) && ToCamp(P.X, P.Y) > 1300.f) Plant.Put("Mushroom", P, R.FRandRange(.7f, 1.4f));
	}
	for (int32 i = 0, n = 0; i < 4000 && n < 60; ++i)   // heaps of leaves that somebody carried down here
	{
		const FVector2D P(R.FRandRange(-8500.f, 8500.f), R.FRandRange(-8300.f, 3700.f));
		if (ToCamp(P.X, P.Y) < 1950.f || !Side(P, false, 40.f) || Side(P, false, 170.f) || !Plant.Free(P, 60.f, 0.f)) continue;
		bool bFar = FVector2D::Distance(P, FVector2D(0, -900)) > 420.f;
		for (const FVector& B : Bushes) bFar &= FVector2D::Distance(P, FVector2D(B.X, B.Y)) > 420.f;
		for (const FHole& H : Hole) bFar &= FVector2D::Distance(P, H.Under) > 200.f;
		if (!bFar) continue;
		Plant.Put("BushMarsh", P, R.FRandRange(.75f, .95f), 10.f);
		Bushes.Add(FVector(P.X, P.Y, 1.f));
		++n;
	}
	for (int32 i = 0, n = 0; i < 900 && n < 34; ++i)
	{
		const FVector2D P(R.FRandRange(-8500.f, 8500.f), R.FRandRange(-8300.f, 3700.f));
		if (ToCamp(P.X, P.Y) < 1500.f || !Side(P, true, 30.f) || Side(P, true, 120.f) || !Plant.Free(P, 130.f, 0.f)) continue;
		Plant.Put(Plant.Pick(TEXT("Rock"), 2), P, R.FRandRange(.35f, .7f), 10.f);
		Plant.Block(P, 60.f);
		++n;
	}

	// ---- The field
	auto Farm = [&](const FVector2D& P, float Gap) { return P.Y > Edge + 260.f && Side(P, false, 0.f) && !(P.Y < RampTo + 500.f && [&] { for (const float X : RampX) if (FMath::Abs(P.X - X) < 480.f) return true; return false; }()) && Plant.Free(P, Gap, 0.f) && [&] { for (const FHole& H : Hole) if (FVector2D::Distance(P, H.Up) < 260.f) return false; return true; }(); };
	for (int32 i = 0, n = 0; i < 600 && n < 30; ++i)
	{
		const FVector2D P(R.FRandRange(-8700.f, 8700.f), R.FRandRange(Edge, 8700.f));
		if (!Farm(P, 330.f)) continue;
		Plant.Put("HayBale", P, R.FRandRange(.9f, 1.15f), 4.f);
		Plant.Block(P, 115.f);
		++n;
	}
	for (const FVector2D& P : {FVector2D(-4900, 7500), FVector2D(2900, 7300), FVector2D(6900, 6500)}) if (Farm(P, 100.f)) { Plant.Put("Scarecrow", P, 1.f); Plant.Block(P, 25.f); }
	for (float X = -9000.f; X <= 9000.f; X += 300.f) Plant.Spots.FindOrAdd("Fence").Add(FTransform(FRotator::ZeroRotator, Ground(X, 9060.f)));
	for (float Y = Edge + 150.f; Y <= 9000.f; Y += 300.f) for (const float X : {-9150.f, 9150.f}) Plant.Spots.FindOrAdd("Fence").Add(FTransform(FRotator(0, 90, 0), Ground(X, Y)));
	for (float X = -8900.f; X < 8900.f; X += 150.f) for (float Y = Edge + 200.f; Y < 8900.f; Y += 105.f)   // rows of corn
	{
		const FVector2D P(X, Y + R.FRandRange(-20.f, 20.f));
		const float Here = Noise(P.X, P.Y, 1500.f, 31.f);
		if (Here < .05f || !Farm(P, 60.f)) continue;
		Plant.Put(Plant.Pick(TEXT("Corn"), 2), P, R.FRandRange(.85f, 1.1f));
		if (Here > .09f) Bushes.Add(FVector(P.X, P.Y, 1.f));
	}
	for (int32 i = 0; i < 2600; ++i)
	{
		const FVector2D P(R.FRandRange(-9300.f, 9300.f), R.FRandRange(Edge, 9300.f));
		if (!Farm(P, 30.f)) continue;
		if (i % 14 == 0) Plant.Put("Pumpkin", P, R.FRandRange(.7f, 1.3f), 2.f);
		else Plant.Put(i % 14 < 3 ? "Fern0" : "Grass", P, R.FRandRange(.7f, 1.3f));
	}
	for (int32 i = 0, n = 0; i < 700 && n < 34; ++i)   // trees far off, behind the fence
	{
		const FVector2D P(R.FRandRange(-11500.f, 11500.f), R.FRandRange(-2000.f, 11500.f));
		if (Inside(P) || (P.Y < 9300.f && FMath::Abs(P.X) < 9500.f) || P.Y < Edge || !Plant.Free(P, 260.f, 0.f)) continue;
		Plant.Put(Plant.Pick(TEXT("Maple"), 4), P, R.FRandRange(.9f, 1.5f));
		Plant.Block(P, 170.f);
		++n;
	}
	for (int32 i = 0; i < 900; ++i)   // grass on the hill that nobody can walk on
	{
		const FVector2D P(R.FRandRange(-9000.f, 9000.f), R.FRandRange(500.f, Edge - 60.f));
		Plant.Spots.FindOrAdd("Grass").Add(FTransform(FRotator(0, R.FRandRange(0.f, 360.f), 0), FVector(P.X, P.Y, Cap(P.X, P.Y) - 4.f), FVector(R.FRandRange(.8f, 1.7f))));
	}
}
