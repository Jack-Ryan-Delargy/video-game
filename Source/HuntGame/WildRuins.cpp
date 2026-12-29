// Models for the volcano: the dragon, its wizards, broken castles, black rock and the mountain itself.
#include "LowPoly.h"

static const FColor Scale1(150, 124, 196), Scale2(112, 90, 164), DragonBelly(242, 214, 150), Spike(244, 150, 66), Web(222, 112, 116), Robe(56, 76, 172), RobeTrim(240, 196, 84), Stone(86, 77, 80);

/** A thin flap of skin, seen from both sides. */
static void Flap(FLowPoly& M, TFunctionRef<FVector(float, float)> Shape, FColor Color)
{
	const FVector Middle = Shape(.5f, .5f);
	for (const float Side : {-1.f, 1.f})
		M.Sheet([&](float U, float V) { return Shape(U, V) + FVector(0, 0, Side * .5f); }, 18, 6, Middle - FVector(0, 0, Side * 60), [&](float U, float V) { return FLowPoly::Shade(Color, .1f - .22f * V); });
}

static void Spikes(FLowPoly& M, const TArray<FVector>& Along, float Size)
{
	for (const FVector& P : Along) M.Tube(P, P + FVector(-Size * .7f, 0, Size * 1.5f), Size * .62f, .3f, 7, Spike);
}

/** One wall column of rough bricks, solid from the ground to its broken top. */
static void Bricks(FLowPoly& M, const FVector& Foot, float Yaw, float Wide, float Deep, float Low, float High, FRandomStream& R)
{
	const int32 First = M.Verts.Num();
	const float Row = 62.f;
	for (float Z = Low; Z < High; Z += Row)
	{
		const float Tall = FMath::Min(Row, High - Z), Moss = R.FRand();
		const FColor C = Moss < .14f ? FColor(104, 66, 54) : FLowPoly::Shade(Stone, R.FRandRange(-.16f, .1f));
		M.Box(Foot + FVector(0, 0, Z + Tall * .5f), FVector(Deep * R.FRandRange(.92f, 1.08f), Wide - 1.2f, Tall * .5f - 1.2f), C, FRotator(0, Yaw, 0));
	}
	M.Solid(First, 8.f);
}

bool BuildRuinsMesh(const FString& N, FLowPoly& M, FName& Material)
{
	// ---- Dragon
	if (N == TEXT("DragonBody"))
	{
		M.SoftBall(FVector(0, 0, 0), FVector(46, 26, 28), Scale1); M.SoftBall(FVector(30, 0, 6), FVector(26, 23, 26), Scale1); M.SoftBall(FVector(-32, 0, 2), FVector(27, 21, 23), Scale1);
		M.SoftBall(FVector(4, 0, -22), FVector(56, 17, 15), DragonBelly); M.AsPaint();
		for (int32 i = 0; i < 6; ++i) { M.SoftBall(FVector(-30 + i * 15, (i % 2 ? 1 : -1) * 21, 10 + i % 3 * 4), FVector(6, 6, 5), Scale2); M.AsPaint(); }
		M.Melt(9.f, 1.4f);
		Spikes(M, {FVector(34, 0, 28), FVector(18, 0, 26), FVector(2, 0, 25), FVector(-14, 0, 23), FVector(-30, 0, 22), FVector(-44, 0, 19)}, 7.f);
	}
	else if (N == TEXT("DragonNeck"))
	{
		M.SoftTube(FVector(-10, 0, -10), FVector(26, 0, 42), 19, 12, Scale1); M.SoftTube(FVector(8, 0, -14), FVector(38, 0, 34), 10, 7, DragonBelly); M.AsPaint();
		M.Melt(4.f, 1.4f);
		Spikes(M, {FVector(-10, 0, 10), FVector(0, 0, 24), FVector(10, 0, 38)}, 6.f);
	}
	else if (N == TEXT("DragonHead"))
	{
		M.SoftBall(FVector(2, 0, 7), FVector(19, 16, 16), Scale1); M.SoftBall(FVector(24, 0, 0), FVector(18, 12.5f, 9.5f), Scale1); M.SoftBall(FVector(22, 0, -7), FVector(19, 12, 5.5f), DragonBelly); M.AsPaint();
		for (int32 S = -1; S <= 1; S += 2) { M.SoftBall(FVector(36, S * 6, 6), FVector(4.6f, 4, 4), Scale1); M.SoftBall(FVector(9, S * 10, 17), FVector(8, 6, 5), Scale1); M.SoftBall(FVector(-9, S * 20, 8), FVector(15, 3, 7), Web, FVector(-1, S * .8f, .35f)); }
		M.Melt(5.f, 1.05f);
		for (int32 S = -1; S <= 1; S += 2)
		{
			M.Tube(FVector(-4, S * 9, 18), FVector(-17, S * 14, 31), 4.6f, 3.2f, 10, DragonBelly); M.Tube(FVector(-17, S * 14, 31), FVector(-24, S * 14, 44), 3.2f, .4f, 10, DragonBelly);
			M.Blob(FVector(12, S * 12, 13.5f), FVector(6.2f, 4.4f, 7.2f), FColor(250, 236, 150)); M.Blob(FVector(15.6f, S * 14, 13.5f), FVector(2.6f, 2.4f, 5.4f), FColor(28, 24, 24)); M.Blob(FVector(17.4f, S * 14.6f, 16.4f), FVector(1.2f), FColor(255, 255, 255));
			M.Blob(FVector(39.6f, S * 6, 7), FVector(1.5f, 1.8f, 1.6f), FColor(44, 28, 60));
			M.Tube(FVector(33, S * 9, -5), FVector(34, S * 9.6f, -12), 2.2f, .3f, 7, FColor(250, 246, 236));   // two teeth that stick out
		}
	}
	else if (N == TEXT("DragonTail")) { M.SoftTube(FVector(10, 0, 2), FVector(-48, 0, -8), 17, 9.5f, Scale1); M.SoftTube(FVector(6, 0, -10), FVector(-46, 0, -18), 9, 5, DragonBelly); M.AsPaint(); M.Melt(3.f, 1.4f); Spikes(M, {FVector(-10, 0, 13), FVector(-26, 0, 8), FVector(-42, 0, 3)}, 5.5f); }
	else if (N == TEXT("DragonTailTip"))
	{
		M.SoftTube(FVector(0), FVector(-54, 0, 4), 9.5f, 3.4f, Scale1); M.Melt(2.f, 1.2f);
		Spikes(M, {FVector(-14, 0, 8), FVector(-32, 0, 7)}, 4.5f);
		M.SoftBall(FVector(-66, 0, 6), FVector(16, 11, 3.6f), Spike); M.SoftBall(FVector(-60, 9, 5), FVector(8, 7, 3), Spike, FVector(-1, 1, 0)); M.SoftBall(FVector(-60, -9, 5), FVector(8, 7, 3), Spike, FVector(-1, -1, 0)); M.Melt(4.f, 1.1f);
	}
	else if (N == TEXT("DragonThigh")) { M.SoftBall(FVector(0, 0, -8), FVector(16, 11, 20), Scale1); M.SoftTube(FVector(0, 0, -14), FVector(0, 0, -42), 10.5f, 7.6f, Scale1); M.Melt(6.f, 1.4f); }
	else if (N == TEXT("DragonShin"))
	{
		M.SoftTube(FVector(0), FVector(0, 0, -34), 7.6f, 6.6f, Scale1); M.SoftBall(FVector(5, 0, -38), FVector(13, 10, 6), Scale2); M.Melt(4.f, 1.2f);
		for (int32 i = -1; i <= 1; ++i) M.Tube(FVector(14, i * 6, -38), FVector(21, i * 6.6f, -42), 2.4f, .3f, 7, DragonBelly);
	}
	else if (N.StartsWith(TEXT("DragonWing")) || N.StartsWith(TEXT("DragonTip")))
	{
		const float S = N.EndsWith(TEXT("R")) ? 1.f : -1.f;
		const bool bTip = N.StartsWith(TEXT("DragonTip"));
		const FVector End = bTip ? FVector(-24, S * 92, -4) : FVector(6, S * 66, 12);
		M.SoftTube(FVector(0), End, bTip ? 4.4f : 6.f, bTip ? 1.6f : 4.4f, Scale2); M.Melt(1.f, 1.1f);
		if (bTip) M.Tube(FVector(2, 0, 2), FVector(15, S * 2, 9), 2.6f, .3f, 7, DragonBelly);
		Flap(M, [&](float U, float V)
		{
			const float Chord = bTip ? 82.f * FMath::Pow(1.f - U, .7f) : FMath::Lerp(56.f, 82.f, U), Scallop = 1.f - .2f * FMath::Abs(FMath::Sin(U * PI * (bTip ? 2.f : 1.f)));
			return End * U + FVector(-V * Chord * Scallop, 0, -7.f * FMath::Sin(V * PI) - V * 5.f);
		}, Web);
		if (bTip) M.Tube(FVector(0), FVector(-66, S * 40, -10), 2.4f, .8f, 6, Scale2);
	}
	// ---- Wizard (arms and legs are the hunter's, in blue)
	else if (N == TEXT("WizardTorso"))
	{
		M.SoftBall(FVector(0, 0, 32), FVector(22, 25, 32), Robe); M.SoftBall(FVector(0, 0, 53), FVector(17, 28, 13), Robe); M.SoftTube(FVector(0, 0, 20), FVector(0, 0, -28), 21, 27, Robe);
		M.SoftBall(FVector(0, 0, 9), FVector(60, 60, 4.5f), RobeTrim); M.AsPaint(); M.SoftBall(FVector(0, 0, -52), FVector(70, 70, 8), RobeTrim); M.AsPaint();
		for (int32 i = 0; i < 9; ++i) { const float A = i * 2.4f; M.SoftBall(FVector(FMath::Cos(A) * 25, FMath::Sin(A) * 26, -34 + i * 10), FVector(5, 5, 5), RobeTrim); M.AsPaint(); }
		M.Melt(9.f, 1.f);
		M.Box(FVector(0, 25, 2), FVector(7, 5, 8), FColor(124, 80, 48));   // a pouch and some potions
		for (int32 i = 0; i < 2; ++i) { M.Blob(FVector(17 - i * 5, -18 - i * 6, 3), FVector(4.4f, 4.4f, 5), i ? FColor(110, 214, 130) : FColor(236, 96, 160)); M.Tube(FVector(17 - i * 5, -18 - i * 6, 7), FVector(17 - i * 5, -18 - i * 6, 12), 1.8f, 2.2f, 8, FColor(150, 108, 66)); }
	}
	else if (N == TEXT("WizardHead"))
	{
		const FColor Skin(228, 176, 138), Beard(240, 238, 232);
		M.SoftTube(FVector(0, 0, -8), FVector(0, 0, 6), 7, 7, Skin); M.SoftBall(FVector(1, 0, 14), FVector(14.5f, 13.5f, 16), Skin);
		for (int32 S = -1; S <= 1; S += 2) M.SoftBall(FVector(0, S * 14, 14), FVector(3.5f, 2.5f, 4.5f), Skin);
		M.Melt(3.f, 1.1f);
		M.SoftBall(FVector(7, 0, 3), FVector(11, 13.5f, 9), Beard); M.SoftTube(FVector(13, 0, 0), FVector(20, 0, -34), 11, 2, Beard);
		for (int32 S = -1; S <= 1; S += 2) { M.SoftTube(FVector(11, S * 7, 0), FVector(17, S * 8, -22), 7, 1.8f, Beard); M.SoftBall(FVector(16.5f, S * 6, 8), FVector(3, 7.5f, 3), Beard, FVector(1, S * .2f, 0)); }
		M.Melt(4.f, 1.1f);
		M.Blob(FVector(17, 0, 13), FVector(5.4f, 4.4f, 4.4f), FColor(226, 150, 122));
		for (int32 S = -1; S <= 1; S += 2)
		{
			M.Blob(FVector(13.4f, S * 5.6f, 18), FVector(2.2f, 2.2f, 3.1f), FColor(28, 24, 24)); M.Blob(FVector(15.4f, S * 5.2f, 19.2f), FVector(.7f), FColor(255, 255, 255));
			M.Blob(FVector(14.6f, S * 6, 22.6f), FVector(2, 5, 1.7f), Beard, 0.f, 0, FRotator(0, 0, S * 12));
		}
		M.SoftBall(FVector(0, 0, 25), FVector(30, 28, 2.6f), Robe); M.SoftTube(FVector(0, 0, 27), FVector(-3, 0, 48), 15, 9.5f, Robe); M.SoftTube(FVector(-3, 0, 48), FVector(-11, 0, 66), 9.5f, 5, Robe); M.SoftTube(FVector(-11, 0, 66), FVector(-25, 0, 72), 5, 1.4f, Robe);
		M.SoftBall(FVector(0, 0, 30), FVector(40, 40, 3), RobeTrim); M.AsPaint();
		for (int32 i = 0; i < 6; ++i) { const float A = i * 2.1f; M.SoftBall(FVector(FMath::Cos(A) * 12 - 3, FMath::Sin(A) * 12, 38 + i * 5), FVector(3.6f), RobeTrim); M.AsPaint(); }
		M.Melt(3.f, 1.1f);
	}
	else if (N == TEXT("Staff"))   // held like a rifle; the crystal points ahead
	{
		const FColor Old(120, 78, 46), Glow(90, 226, 240);
		FVector Last(-50, 0, -17);
		for (int32 i = 1; i <= 7; ++i) { const FVector Next(-50 + i * 15, FMath::Sin(i * 1.9f) * 1.3f, -17 + i * 3.1f + FMath::Cos(i * 2.3f) * 1.1f); M.SoftTube(Last, Next, 3.f + (i == 7) * .8f, 3.f + (i >= 6) * .8f, i % 2 ? Old : FLowPoly::Shade(Old, -.1f)); Last = Next; }
		for (int32 i = 0; i < 4; ++i)   // roots that hold the crystal
		{
			const FVector Out = FVector(0, FMath::Cos(i * PI / 2 + .5f), FMath::Sin(i * PI / 2 + .5f));
			M.SoftTube(Last, Last + FVector(6, 0, 0) + Out * 7, 2.4f, 1.7f, Old); M.SoftTube(Last + FVector(6, 0, 0) + Out * 7, Last + FVector(13, 0, 0) + Out * 8, 1.7f, .7f, Old);
		}
		M.Melt(2.f, .6f);
		M.Tube(Last + FVector(5, 0, 2), Last + FVector(16, 0, 6), 2.f, 8.6f, 6, FLowPoly::Shade(Glow, -.1f)); M.Tube(Last + FVector(16, 0, 6), Last + FVector(38, 0, 14), 8.6f, .3f, 6, Glow);
		M.Tube(FVector(-9, 0, -8.6f), FVector(-4, 0, -7.6f), 3.6f, 3.6f, 12, RobeTrim);
	}
	else if (N == TEXT("Spell"))
	{
		Material = "M_Glow";
		M.Blob(FVector(4, 0, 0), FVector(7), FColor(236, 200, 255));
		for (int32 i = 0; i < 6; ++i) { const FVector D = FVector(0, FMath::Cos(i * PI / 3), FMath::Sin(i * PI / 3)); M.Tube(FVector(4, 0, 0) + D * 4, FVector(-4, 0, 0) + D * 13, 2.6f, .2f, 5, FColor(168, 96, 255)); }
		for (int32 i = 0; i < 7; ++i) M.Blob(FVector(-10 - i * 9, FMath::Sin(i * 2.f) * 4, FMath::Cos(i * 2.f) * 4), FVector(4.6f - i * .55f), i % 2 ? FColor(110, 220, 255) : FColor(196, 120, 255));
	}
	// ---- Ruins
	else if (N.StartsWith(TEXT("Tower")))   // round and hollow, with a way in
	{
		const int32 V = FCString::Atoi(*N.Mid(5));
		FRandomStream R(V + 11);
		const int32 Count = 16;
		for (int32 i = 0; i < Count; ++i)
		{
			const float Yaw = i * 360.f / Count, Break = .5f + .5f * FMath::Sin(i * .55f + V * 2.f);
			const float High = FMath::Lerp(V ? 230.f : 430.f, V ? 620.f : 980.f, Break) + R.FRandRange(-60, 60);
			Bricks(M, FRotator(0, Yaw, 0).Vector() * 235, Yaw, 47, 24, i < 3 ? 290 : -110, FMath::Max(High, 380.f * (i < 3)), R);
		}
		for (int32 i = 0; i < 5; ++i) M.Blob(FRotator(0, 24 + i * 70 + V * 20, 0).Vector() * R.FRandRange(300, 350) + FVector(0, 0, 8), FVector(R.FRandRange(22, 40), R.FRandRange(20, 34), 24), FLowPoly::Shade(Stone, -.08f), .2f, i + V * 5);
	}
	else if (N.StartsWith(TEXT("RuinWall")))   // with a gate, or with a window
	{
		const int32 V = FCString::Atoi(*N.Mid(8));
		FRandomStream R(V + 31);
		for (int32 i = 0; i < 10; ++i)
		{
			const FVector Foot(0, -288 + i * 64.f, 0);
			const float High = 210 + 190 * FMath::Abs(FMath::Sin(i * .7f + V)) + R.FRandRange(-30, 30);
			const bool bGap = i == 4 || i == 5;
			if (bGap && V) Bricks(M, Foot, 0, 32, 26, -110, 110, R);
			Bricks(M, Foot, 0, 32, 26, bGap ? 262 : -110, bGap ? 390 : High, R);
		}
	}
	else if (N.StartsWith(TEXT("Pillar")))
	{
		const bool bTall = N.EndsWith(TEXT("0"));
		const FColor Pale(108, 97, 98);
		M.Box(FVector(0, 0, -20), FVector(56, 56, 44), FLowPoly::Shade(Pale, -.12f)); M.Solid(0, 8.f);
		const int32 First = M.Verts.Num();
		const float Top = bTall ? 420.f : 170.f;
		M.Sheet([&](float U, float V) { const float A = U * 2 * PI, Rad = 37.f - V * 4.f + 1.8f * FMath::Cos(A * 12); return FVector(FMath::Cos(A) * Rad, FMath::Sin(A) * Rad, 24 + (Top - 24) * V + (bTall ? 0.f : V * 26.f * FMath::Sin(A + 1.f))); }, 72, 6, FVector(0, 0, Top * .5f), [&](float, float V) { return FLowPoly::Shade(Pale, .06f * FMath::Sin(V * 19)); });
		M.Solid(First, 8.f);
		if (bTall) { const int32 Cap = M.Verts.Num(); M.Tube(FVector(0, 0, Top), FVector(0, 0, Top + 26), 34, 54, 20, Pale); M.Box(FVector(0, 0, Top + 40), FVector(58, 58, 15), Pale); M.Solid(Cap, 8.f); }
		else M.Blob(FVector(0, 0, 166), FVector(32, 32, 14), FLowPoly::Shade(Pale, -.1f), .15f, 5);
	}
	else if (N.StartsWith(TEXT("Crystal")))
	{
		const int32 V = FCString::Atoi(*N.Mid(7));
		const FColor Colours[3] = {FColor(255, 112, 40), FColor(236, 62, 44), FColor(255, 176, 66)};
		FRandomStream R(V + 51);
		for (int32 i = 0; i < 6; ++i)
		{
			const int32 First = M.Verts.Num();
			const FVector Way = (FRotator(0, i * 72 + R.FRandRange(-12, 12), 0).Vector() * (i ? .55f : .08f) + FVector(0, 0, 1)).GetSafeNormal();
			const float Long = i ? R.FRandRange(80, 150) : 235.f, Fat = i ? R.FRandRange(15, 24) : 34.f;
			FVector A, B; Way.FindBestAxisVectors(A, B);
			for (int32 k = 0; k < 6; ++k)   // flat faces, each with its own shade
			{
				auto Edge = [&](int32 j, float At, float Rad) { return Way * At + (A * FMath::Cos(j * PI / 3) + B * FMath::Sin(j * PI / 3)) * Rad; };
				const FColor C = FLowPoly::Shade(Colours[V % 3], -.28f + .5f * FMath::Frac(k * .37f + i * .21f));
				M.Quad(Edge(k, -34, Fat * .8f), Edge(k + 1, -34, Fat * .8f), Edge(k + 1, Long, Fat), Edge(k, Long, Fat), Way * Long * .5f, C);
				M.Tri(Edge(k, Long, Fat), Edge(k + 1, Long, Fat), Way * (Long + Fat * 1.7f), Way * Long * .5f, FLowPoly::Shade(C, .16f));
			}
			M.Solid(First, 6.f);
		}
	}
	else if (N.StartsWith(TEXT("Basalt")))   // six-sided black columns, broken off at different heights
	{
		FRandomStream R(N.EndsWith(TEXT("1")) ? 67 : 61);
		const float Rad = 44.f;
		for (int32 i = 0; i < 7; ++i)
		{
			const int32 First = M.Verts.Num();
			const FVector Foot = i ? FRotator(0, i * 60 + 30, 0).Vector() * Rad * 1.75f : FVector(0);
			const float High = (i ? R.FRandRange(60, 260) : 330.f) * (N.EndsWith(TEXT("1")) ? .62f : 1.f);
			for (int32 k = 0; k < 6; ++k)
			{
				auto Edge = [&](int32 j, float Z, float Wide) { return Foot + FRotator(0, j * 60, 0).Vector() * Wide + FVector(0, 0, Z); };
				const FColor C = FLowPoly::Shade(FColor(66, 58, 62), -.12f + .3f * FMath::Frac(k * .37f + i * .23f));
				M.Quad(Edge(k, -70, Rad), Edge(k + 1, -70, Rad), Edge(k + 1, High, Rad), Edge(k, High, Rad), Foot + FVector(0, 0, High * .5f), C);
				M.Quad(Edge(k, High, Rad), Edge(k + 1, High, Rad), Edge(k + 1, High + 7, Rad - 8), Edge(k, High + 7, Rad - 8), Foot, FColor(112, 98, 98));
				M.Tri(Edge(k, High + 7, Rad - 8), Edge(k + 1, High + 7, Rad - 8), Foot + FVector(0, 0, High + 7), Foot, FColor(98, 86, 88));
			}
			M.Solid(First, 6.f);
		}
	}
	else if (N == TEXT("Ember"))   // a small stone with a glowing crack
	{
		M.Blob(FVector(0, 0, 4), FVector(15, 13, 9), FColor(62, 54, 56), .2f, 3); M.Blob(FVector(17, 8, 2), FVector(8, 9, 6), FColor(72, 62, 62), .2f, 4);
	}
	else if (N == TEXT("Bridge"))   // an arch of black slabs; Y runs across the river
	{
		FRandomStream R(9);
		const float Half = 640.f;
		const int32 Count = 11;
		auto Top = [&](float Y) { return 100.f * (1.f - FMath::Square(Y / Half)); };
		for (int32 i = 0; i < Count; ++i)
		{
			const float Y0 = -Half + 2 * Half * i / Count, Y1 = -Half + 2 * Half * (i + 1) / Count, Mid = (Y0 + Y1) * .5f, Z = (Top(Y0) + Top(Y1)) * .5f;
			const float Tilt = FMath::RadiansToDegrees(FMath::Atan2(Top(Y1) - Top(Y0), Y1 - Y0));
			int32 First = M.Verts.Num();
			M.Box(FVector(0, Mid, Z - 24), FVector(135, (Y1 - Y0) * .5f + 4, 24), FLowPoly::Shade(Stone, R.FRandRange(-.1f, .12f)), FRotator(0, 0, -Tilt));
			M.Solid(First, 6.f);
			if (i % 2 == 0) for (int32 S = -1; S <= 1; S += 2)
			{
				First = M.Verts.Num();
				M.Box(FVector(S * 122, Mid, Z + 24), FVector(15, 30, R.FRandRange(26, 40)), FLowPoly::Shade(Stone, R.FRandRange(-.18f, .05f)));
				M.Solid(First, 6.f);
			}
		}
	}
	else if (N == TEXT("FrostRock"))   // lava that a spell turned to stone, white with frost
	{
		const int32 First = M.Verts.Num(), Sides = 18;
		FRandomStream R(5);
		TArray<float> Far;
		for (int32 i = 0; i < Sides; ++i) Far.Add(R.FRandRange(345, 400));
		auto Rim = [&](int32 i, float Size, float Z) { return FRotator(0, i * 360.f / Sides, 0).Vector() * Far[i % Sides] * Size + FVector(0, 0, Z); };
		for (int32 i = 0; i < Sides; ++i)
		{
			const FColor Ice = FLowPoly::Shade(FColor(104, 186, 240), R.FRandRange(-.16f, .1f)), Rock = FLowPoly::Shade(FColor(92, 98, 116), R.FRandRange(-.14f, .12f));
			M.Quad(Rim(i, 1.02f, -40), Rim(i + 1, 1.02f, -40), Rim(i + 1, .97f, 11), Rim(i, .97f, 11), FVector(0, 0, -10), Rock);
			M.Quad(Rim(i, .97f, 11), Rim(i + 1, .97f, 11), Rim(i + 1, .6f, 14), Rim(i, .6f, 14), FVector(0, 0, -200), Ice);
			M.Tri(Rim(i, .6f, 14), Rim(i + 1, .6f, 14), FVector(0, 0, 16), FVector(0, 0, -200), i % 3 ? FLowPoly::Shade(Ice, .06f) : Rock);
		}
		M.Solid(First, 8.f);
		for (int32 i = 0; i < 12; ++i)   // icicles that shot up around the edge
		{
			const FVector Foot = Rim(i * 3 / 2, .94f, 0);
			M.Tube(Foot, Foot * 1.05f + FVector(0, 0, R.FRandRange(34, 78)), R.FRandRange(9, 15), .4f, 3, FColor(150, 214, 255));
		}
	}
	else if (N == TEXT("EmberTrack")) { Material = "M_Glow"; M.Blob(FVector(-5, 0, 3), FVector(15, 12, 6), FColor(255, 116, 24)); for (int32 i = -1; i <= 1; ++i) M.Tube(FVector(6, i * 7, 4), FVector(22, i * 10, 4), 4.6f, 1.f, 5, FColor(255, 176, 50)); }
	else if (N.StartsWith(TEXT("Volcano")))   // 13 kilometres of cartoon mountain, squeezed into 260 metres
	{
		const float High = 13500.f;
		auto Slope = [&](float A, float V)
		{
			const float Ridge = FMath::Sin(A * 7.f + 2.f * FMath::Sin(A * 2.f)) * .6f + FMath::Sin(A * 17.f + 1.f) * .25f + FMath::PerlinNoise2D(FVector2D(FMath::Cos(A) * 2.f + V * 3.f, FMath::Sin(A) * 2.f + 7.f));
			const float Rad = 1750.f + 14800.f * FMath::Pow(1.f - V, 1.75f) + Ridge * 900.f * FMath::Sin(FMath::Clamp(V * 1.05f, 0.f, 1.f) * PI);
			const float Rim = V > .9f ? FMath::Sin(A * 3.f + 1.f) * 420.f * (V - .9f) * 10.f : 0.f;   // one side of the crater is broken down
			return FVector(FMath::Cos(A) * Rad, FMath::Sin(A) * Rad, High * V + Rim);
		};
		if (N == TEXT("Volcano"))
		{
			M.Sheet([&](float U, float V) { return Slope(U * 2 * PI, V); }, 120, 48, FVector(0, 0, High * .3f), [&](float U, float V)
			{
				const float Grain = FMath::PerlinNoise2D(FVector2D(U * 60.f, V * 22.f));
				return FLowPoly::Shade(V > .86f ? FColor(96, 46, 36) : FColor(56, 45, 48), Grain * .4f + (V > .86f ? 0.f : V * .12f));
			});
			// The inside of the crater, seen where the rim is low
			M.Sheet([&](float U, float V) { const FVector P = Slope(U * 2 * PI, 1.f); return FMath::Lerp(P, FVector(0, 0, High - 1500.f), V); }, 60, 6, FVector(0, 0, High + 90000.f), [](float, float V) { return FLowPoly::Shade(FColor(190, 62, 22), -V * .2f); });
		}
		else if (N == TEXT("VolcanoGlow"))
		{
			Material = "M_Glow";
			M.Blob(FVector(0, 0, High - 420), FVector(1650, 1650, 420), FColor(255, 128, 28), .12f, 3);
			const float Starts[] = {.35f, 1.35f, 2.3f, 3.5f, 4.4f, 5.4f}, Ends[] = {.2f, .5f, .12f, .4f, .16f, .34f};
			for (int32 i = 0; i < 6; ++i)   // rivers of lava down the sides
			{
				FVector Last = Slope(Starts[i], .995f);
				for (float V = .97f; V > Ends[i]; V -= .025f)
				{
					const FVector P = Slope(Starts[i] + .1f * FMath::Sin(V * 19.f + i * 2.f), V);
					const float Fat = FMath::Lerp(300.f, 130.f, V) * (.8f + .3f * FMath::Sin(V * 40.f + i));
					M.Tube(Last, P, Fat, Fat, 4, V > .7f ? FColor(255, 150, 40) : V > .4f ? FColor(255, 98, 20) : FColor(214, 54, 14));
					Last = P;
				}
			}
		}
		else   // smoke, lit red from below
		{
			for (int32 i = 0; i < 46; ++i)
			{
				const float T = i / 45.f, Wide = 900.f + 3600.f * T;
				const FVector Way = FRotator(0, i * 137.5f, 0).Vector() * Wide * .75f * FMath::Frac(i * .618f);
				const FVector P(Way.X + 5200.f * T * T, Way.Y + 2600.f * T * T, High - 300.f + 9800.f * T);
				const float Size = (900.f + 1900.f * T) * (.75f + .5f * FMath::Frac(i * .37f));
				M.Blob(P, FVector(Size, Size, Size * .8f), T < .16f ? FColor(176, 66, 34) : FLowPoly::Shade(FColor(92, 72, 72), .2f * FMath::Frac(i * .53f) - T * .12f), .16f, i);
			}
		}
	}
	else if (N == TEXT("Food5"))   // a drumstick
	{
		const FColor Roast(190, 106, 48), Bone(246, 238, 220);
		M.SoftBall(FVector(-8, 0, -4), FVector(17, 13, 13), Roast, FVector(1, 0, .5f)); M.SoftTube(FVector(-4, 0, -2), FVector(12, 0, 7), 10, 4, Roast); M.SoftBall(FVector(-12, 6, 2), FVector(8, 6, 7), FColor(222, 140, 70)); M.AsPaint();
		M.Melt(4.f, 1.2f);
		M.SoftTube(FVector(10, 0, 6), FVector(26, 0, 14), 3, 2.8f, Bone); M.SoftBall(FVector(28, 3, 14), FVector(4.4f), Bone); M.SoftBall(FVector(27, -3, 17), FVector(4.4f), Bone); M.Melt(2.f, 1.f);
	}
	else return false;
	return true;
}
