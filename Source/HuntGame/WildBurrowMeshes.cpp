// Models for the groundhogs' hill.
#include "LowPoly.h"

bool BuildBurrowMesh(const FString& N, FLowPoly& M, FName& Material)
{
	const FColor Fur(150, 104, 62), FurDark(92, 60, 38), Belly(214, 172, 118), Dark(30, 24, 22), Tooth(250, 244, 226);
	const FColor Dirt(112, 76, 48), DirtDark(78, 52, 34), DirtPale(146, 104, 68), Plank(150, 104, 62), PlankDark(104, 70, 42);
	FRandomStream R(GetTypeHash(N));
	auto Clod = [&](const FVector& P, float Size, FColor C) { M.Blob(P, FVector(Size, Size * R.FRandRange(.8f, 1.1f), Size * R.FRandRange(.6f, .9f)), FLowPoly::Shade(C, R.FRandRange(-.12f, .1f)), .22f, R.RandRange(0, 99)); };
	if (N == TEXT("HogBody"))
	{
		M.SoftBall(FVector(0, 0, 0), FVector(26, 23, 22), Fur); M.SoftBall(FVector(-14, 0, -1), FVector(22, 24.5f, 23), Fur); M.SoftTube(FVector(12, 0, 4), FVector(26, 0, 10), 18, 14.5f, Fur);
		M.SoftBall(FVector(0, 0, -19), FVector(38, 17, 12), Belly); M.AsPaint();
		M.SoftBall(FVector(-6, 0, 22), FVector(30, 9, 7), FurDark); M.AsPaint();
		M.Melt(9.f, 1.35f);
	}
	else if (N == TEXT("HogHip"))
	{
		M.SoftBall(FVector(-2, 0, 0), FVector(24, 24.5f, 23), Fur); M.SoftBall(FVector(-14, 0, -2), FVector(16, 20, 18), Fur);
		M.SoftBall(FVector(0, 0, -20), FVector(22, 16, 10), Belly); M.AsPaint();
		M.Melt(8.f, 1.4f);
	}
	else if (N == TEXT("HogHead"))
	{
		M.SoftBall(FVector(4, 0, 5), FVector(18, 16.5f, 14.5f), Fur);
		for (int32 S = -1; S <= 1; S += 2) M.SoftBall(FVector(12, S * 9, -1), FVector(9.5f, 8.5f, 8.5f), Belly);   // cheeks full of dinner
		M.SoftBall(FVector(19, 0, 1), FVector(9, 9, 7), Belly);
		M.SoftBall(FVector(6, 0, 18), FVector(17, 9, 5), FurDark); M.AsPaint();
		for (int32 S = -1; S <= 1; S += 2) M.SoftBall(FVector(-5, S * 13, 16), FVector(3, 4.8f, 5), FurDark);
		M.Melt(4.f, 1.05f);
		for (int32 S = -1; S <= 1; S += 2)
		{
			M.Blob(FVector(17.5f, S * 9.4f, 11), FVector(3.6f, 2.8f, 4.4f), Dark);
			M.Blob(FVector(20.2f, S * 10.4f, 12.8f), FVector(1.1f, .9f, 1.3f), Tooth);
			M.Box(FVector(26, S * 2.2f, -6.5f), FVector(1.3f, 2, 4.6f), Tooth);
			for (int32 i = 0; i < 3; ++i) M.Tube(FVector(23, S * 6, 1.f - i * 1.6f), FVector(20 - i, S * 21, 4.f - i * 4), .38f, .2f, 3, Tooth);
		}
		M.Blob(FVector(28, 0, 4.6f), FVector(3, 4.6f, 3.2f), Dark);
	}
	else if (N == TEXT("HogTail")) { M.SoftTube(FVector(6, 0, 1), FVector(-12, 0, 2), 9, 8.6f, Fur); M.SoftBall(FVector(-18, 0, 3), FVector(13, 8.6f, 8), FurDark); M.Melt(5.f, 1.4f); }
	else if (N == TEXT("HogLeg"))
	{
		M.SoftTube(FVector(0, 0, 4), FVector(0, 0, -16), 9.f, 6.4f, FurDark); M.SoftBall(FVector(5, 0, -20.5f), FVector(10, 8, 3.8f), FurDark);
		M.Melt(4.f, 1.2f);
		for (int32 i = -1; i <= 1; ++i) M.Tube(FVector(12, i * 4.4f, -20.5f), FVector(19, i * 5.2f, -23), 1.6f, .3f, 5, Tooth);   // claws
	}
	else if (N == TEXT("DirtMound"))   // over a groundhog that digs
	{
		M.SoftBall(FVector(0, 0, -6), FVector(62, 52, 40), Dirt); M.SoftBall(FVector(-46, 0, -14), FVector(46, 34, 30), DirtDark); M.SoftBall(FVector(24, 0, 10), FVector(30, 28, 24), DirtPale);
		M.Melt(14.f, 4.5f);
		for (int32 i = 0; i < 26; ++i) { const float A = i * 2.4f, D = R.FRandRange(22.f, 66.f); Clod(FVector(FMath::Cos(A) * D, FMath::Sin(A) * D * .85f, FMath::Max(2.f, 36.f - D * .5f)), R.FRandRange(5.f, 12.f), i % 3 ? Dirt : DirtPale); }
	}
	else if (N == TEXT("HoleRim"))   // the way through for groundhogs
	{
		for (int32 i = 0; i < 34; ++i)
		{
			const float A = i * 2.f * PI / 34.f + R.FRandRange(-.05f, .05f), D = R.FRandRange(52.f, 74.f);
			Clod(FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 4.f), R.FRandRange(13.f, 22.f), i % 3 ? Dirt : DirtPale);
		}
		M.Tube(FVector(0, 0, 1), FVector(0, 0, 4), 62, 60, 20, FColor(13, 9, 8));
	}
	else if (N == TEXT("HolePlug"))   // a hunter hammered it shut
	{
		for (int32 i = -1; i <= 1; ++i) M.Box(FVector(i * 34, i * 3, 24 + (i & 1) * 3), FVector(15, 74, 4), i ? Plank : PlankDark, FRotator(0, i * 5.f, i * 2.f));
		M.Box(FVector(0, 0, 32), FVector(66, 11, 4), Plank, FRotator(0, 24, 0));
		for (int32 i = 0; i < 4; ++i) M.Blob(FVector(i & 1 ? 40 : -40, i & 2 ? 24 : -24, 37), FVector(3.4f, 3.4f, 2.4f), FColor(80, 84, 92));
	}
	else if (N == TEXT("SoftDirt"))   // fills a tunnel, which runs along X
	{
		for (int32 y = -5; y <= 5; ++y) for (int32 z = 0; z < 7; ++z)
		{
			const FVector P(R.FRandRange(-16.f, 16.f), y * 62.f + (z % 2) * 28.f, z * 64.f + 14.f);
			Clod(P, R.FRandRange(50.f, 66.f), (y + z) % 3 ? DirtPale : Dirt);
		}
		const int32 First = M.Verts.Num();
		M.Box(FVector(0, 0, 220), FVector(44, 330, 240), Dirt);
		M.Solid(First);
		// Cracks that say: this gives way.
		for (const float S : {-1.f, 1.f}) for (int32 i = 0; i < 4; ++i)
			M.Tube(FVector(S * 66, (i - 1.5f) * 60, 60 + i % 2 * 50), FVector(S * 66, (i - 1.5f) * 84, 170 + i % 2 * 60), 4, 2.4f, 4, DirtDark);
	}
	else if (N == TEXT("Beam"))   // holds up a tunnel along X
	{
		for (const float S : {-1.f, 1.f})
		{
			const int32 First = M.Verts.Num();
			M.Box(FVector(0, S * 205, 165), FVector(13, 13, 190), PlankDark, FRotator(0, 0, S * 3.f));
			M.Solid(First);
			M.Box(FVector(0, S * 168, 312), FVector(9, 44, 8), Plank, FRotator(0, 0, S * 44.f));
			for (int32 i = 0; i < 3; ++i) M.Tube(FVector(0, S * 205, 40 + i * 5), FVector(0, S * 205, 44 + i * 5), 20.5f, 20.5f, 8, FColor(196, 170, 110));
		}
		M.Box(FVector(0, 0, 352), FVector(15, 236, 15), Plank, FRotator(0, 0, 1.2f));
		for (const float Y : {-150.f, 20.f, 140.f}) M.Box(FVector(0, Y, 353), FVector(16, 2, 16), PlankDark);
	}
	else if (N == TEXT("Lantern"))
	{
		M.Tube(FVector(0, 0, 340), FVector(0, 0, 292), 1.6f, 1.6f, 4, FColor(60, 58, 60));
		M.Tube(FVector(0, 0, 292), FVector(0, 0, 282), 4, 15, 8, FColor(70, 66, 66));
		M.Tube(FVector(0, 0, 250), FVector(0, 0, 244), 13, 13, 8, FColor(70, 66, 66));
		for (int32 i = 0; i < 4; ++i) { const FVector At(FMath::Cos(i * PI / 2) * 12, FMath::Sin(i * PI / 2) * 12, 0); M.Tube(At + FVector(0, 0, 250), At + FVector(0, 0, 283), 1.2f, 1.2f, 4, FColor(70, 66, 66)); }
	}
	else if (N == TEXT("ShroomLamp")) { Material = "M_Glow"; M.Blob(FVector(0, 0, 266), FVector(8.5f, 8.5f, 14), FColor(255, 176, 74)); }
	else if (N.StartsWith(TEXT("Shroom")))
	{
		Material = "M_Glow";
		const bool bPurple = N.EndsWith(TEXT("1"));
		const FColor Hat = bPurple ? FColor(112, 44, 168) : FColor(22, 138, 118), Spot = bPurple ? FColor(178, 116, 214) : FColor(110, 200, 170), Stem(44, 42, 38);
		for (const FVector4& T : {FVector4(0, 0, 74, 34), FVector4(34, 20, 44, 23), FVector4(-26, 28, 30, 18), FVector4(12, -36, 36, 20), FVector4(-34, -18, 18, 13)})
		{
			M.Tube(FVector(T.X * .8f, T.Y * .8f, -8), FVector(T.X, T.Y, T.Z), T.W * .26f, T.W * .18f, 8, Stem);
			M.SoftBall(FVector(T.X, T.Y, T.Z), FVector(T.W, T.W, T.W * .62f), Hat); M.SoftBall(FVector(T.X, T.Y, T.Z - T.W * .5f), FVector(T.W * 1.1f, T.W * 1.1f, T.W * .42f), FLowPoly::Shade(Hat, .25f)); M.AsPaint();
			for (int32 i = 0; i < 5; ++i) { const float A = i * 1.3f + T.X; M.SoftBall(FVector(T.X + FMath::Cos(A) * T.W * .6f, T.Y + FMath::Sin(A) * T.W * .6f, T.Z + T.W * .44f), FVector(T.W * .15f), Spot); M.AsPaint(); }
			M.Melt(2.f, FMath::Max(1.6f, T.W * .09f));
		}
	}
	else if (N == TEXT("Roots"))   // hang down from the ceiling
	{
		for (int32 i = 0; i < 7; ++i)
		{
			FVector P(R.FRandRange(-46.f, 46.f), R.FRandRange(-46.f, 46.f), 18);
			float Fat = R.FRandRange(3.f, 6.f);
			for (int32 k = 0; k < 4; ++k) { const FVector Next = P + FVector(R.FRandRange(-13.f, 13.f), R.FRandRange(-13.f, 13.f), R.FRandRange(-36.f, -18.f)); M.Tube(P, Next, Fat, Fat * .68f, 5, FColor(138, 104, 72)); P = Next; Fat *= .68f; }
		}
	}
	else if (N == TEXT("ExitSign"))   // an arrow that points up
	{
		M.Tube(FVector(0, 0, -20), FVector(0, 0, 150), 6, 5, 7, PlankDark);
		M.Box(FVector(-6, 0, 166), FVector(4, 40, 28), Plank);
		M.Box(FVector(-11, 0, 160), FVector(1.6f, 5, 15), Tooth);
		for (const float S : {-1.f, 1.f}) M.Box(FVector(-11, S * 8, 176), FVector(1.6f, 4, 13), Tooth, FRotator(0, 0, S * -45.f));
	}
	else if (N == TEXT("HayBale"))   // a round bale on its side
	{
		const FColor Hay(218, 176, 84);
		const int32 First = M.Verts.Num();
		M.Tube(FVector(0, -62, 78), FVector(0, 62, 78), 84, 84, 22, Hay);
		M.Solid(First);
		for (const float S : {-1.f, 1.f}) for (int32 i = 1; i < 5; ++i) M.Tube(FVector(0, S * 61, 78), FVector(0, S * (66.f - i), 78), i * 19.f, i * 19.f - 6, 20, FLowPoly::Shade(Hay, i % 2 ? -.12f : .08f));
		for (const float Y : {-30.f, 30.f}) M.Tube(FVector(0, Y - 2, 78), FVector(0, Y + 2, 78), 85.5f, 85.5f, 22, FColor(150, 110, 56));
		for (int32 i = 0; i < 30; ++i) { const float A = R.FRandRange(0.f, 6.28f), Y = R.FRandRange(-58.f, 58.f); const FVector P(FMath::Cos(A) * 83, Y, 78 + FMath::Sin(A) * 83); M.Tube(P, P + FVector(FMath::Cos(A + 1.1f), .4f, FMath::Sin(A + 1.1f)) * 16, 1.2f, .3f, 3, FLowPoly::Shade(Hay, .15f)); }
	}
	else if (N.StartsWith(TEXT("Corn")))
	{
		const bool bTwo = N.EndsWith(TEXT("1"));
		for (int32 s = 0; s < 3; ++s)
		{
			const FVector At((s - 1) * 34.f + (bTwo ? 9 : 0), s % 2 ? 22.f : -16.f, 0);
			const float High = 188.f + s * 13.f + bTwo * 10.f;
			M.Tube(At - FVector(0, 0, 8), At + FVector(3, 0, High), 3.4f, 1.6f, 5, FColor(134, 146, 62));
			for (int32 i = 0; i < 7; ++i)
			{
				const float A = i * 2.55f + s, Z = 22.f + i * 23.f;
				const FVector Way(FMath::Cos(A), FMath::Sin(A), 0), Flat(-Way.Y, Way.X, 0), P = At + FVector(0, 0, Z), Q = P + Way * 30 + FVector(0, 0, 21), E = P + Way * 58 + FVector(0, 0, 2);
				const FColor Leaf = FLowPoly::Shade(FColor(138, 156, 60), R.FRandRange(-.14f, .12f));
				for (const float Z2 : {-30.f, 30.f}) { M.Quad(P - Flat * 1.5f, P + Flat * 1.5f, Q + Flat * 6.5f, Q - Flat * 6.5f, P + FVector(0, 0, Z2), Leaf); M.Tri(Q - Flat * 6.5f, Q + Flat * 6.5f, E, Q + FVector(0, 0, Z2), Leaf); }
			}
			M.Blob(At + FVector(7, 0, 108), FVector(5.4f, 5.4f, 14), FColor(244, 200, 74), 0.f, 0, FRotator(-14, 0, 0));
			for (int32 i = 0; i < 4; ++i) M.Tube(At + FVector(3, 0, High), At + FVector(3 + FMath::Cos(i * 1.6f) * 15, FMath::Sin(i * 1.6f) * 15, High + 20), 1.1f, .4f, 3, FColor(214, 178, 96));
		}
	}
	else if (N == TEXT("Pumpkin"))
	{
		for (int32 i = 0; i < 8; ++i) { const float A = i * PI / 4; M.SoftBall(FVector(FMath::Cos(A) * 15, FMath::Sin(A) * 15, 18), FVector(13, 13, 19), i % 2 ? FColor(236, 122, 34) : FColor(222, 104, 26)); }
		M.Melt(2.f, 1.8f);
		M.Tube(FVector(0, 0, 32), FVector(4, 3, 46), 4, 3, 6, FColor(104, 116, 50));
	}
	else if (N == TEXT("Scarecrow"))
	{
		const int32 First = M.Verts.Num();
		M.Tube(FVector(0, 0, -20), FVector(0, 0, 210), 6, 5, 7, PlankDark);
		M.Solid(First);
		M.Tube(FVector(0, -92, 150), FVector(0, 92, 154), 5, 5, 7, PlankDark);
		M.SoftBall(FVector(0, 0, 118), FVector(20, 28, 42), FColor(176, 62, 48)); M.SoftTube(FVector(0, -66, 151), FVector(0, 66, 153), 12, 12, FColor(176, 62, 48)); M.SoftBall(FVector(0, 0, 100), FVector(40, 5, 60), FColor(208, 96, 70)); M.AsPaint();
		M.Melt(8.f, 2.4f);
		M.SoftBall(FVector(0, 0, 192), FVector(19, 18, 21), FColor(222, 192, 134)); M.Melt(1.f, 1.7f);
		M.SoftBall(FVector(0, 0, 206), FVector(36, 36, 3), FColor(196, 156, 78)); M.SoftBall(FVector(0, 0, 216), FVector(18, 18, 18), FColor(196, 156, 78)); M.Melt(3.f, 1.8f);
		for (const float S : {-1.f, 1.f})
		{
			M.Blob(FVector(18, S * 7, 195), FVector(2.4f, 3, 3), Dark);
			for (int32 i = 0; i < 5; ++i) M.Tube(FVector(0, S * 76, 152), FVector((i - 2) * 6, S * 100, 146 + i % 2 * 9), 1.7f, .6f, 3, FColor(224, 186, 96));
		}
		M.Box(FVector(18, 0, 184), FVector(1.4f, 8, 1.2f), Dark);
	}
	else if (N == TEXT("Fence"))   // 3 m along X
	{
		const int32 First = M.Verts.Num();
		M.Box(FVector(-150, 0, 55), FVector(8, 8, 72), PlankDark);
		for (const float Z : {52.f, 100.f}) M.Box(FVector(0, 4, Z), FVector(152, 4, 9), Plank, FRotator(Z > 60 ? 1.f : -1.f, 0, 0));
		M.Solid(First);
	}
	else if (N == TEXT("Food6"))   // a carrot
	{
		M.SoftTube(FVector(-24, 0, -8), FVector(10, 0, 4), 1.6f, 9.4f, FColor(244, 126, 34)); M.SoftBall(FVector(11, 0, 4.6f), FVector(6, 9, 9), FColor(244, 126, 34)); M.Melt(3.f, 1.1f);
		for (int32 i = -2; i <= 2; ++i) M.Tube(FVector(14, 0, 6), FVector(33 - FMath::Abs(i) * 3, i * 7.f, 15 + (i & 1) * 4), 2.2f, .8f, 5, FColor(94, 164, 62));
	}
	else return false;
	return true;
}
