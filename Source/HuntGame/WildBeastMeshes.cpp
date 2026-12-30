// Models for the beasts. They are made at the size of the other animals, and the game makes them bigger.
#include "LowPoly.h"

static const FColor BeastBlack(26, 22, 24), BeastWhite(248, 242, 228);

/** Angry eyes with a heavy brow. */
static void Glare(FLowPoly& M, FVector At, float Size, FColor Iris, FColor Brow)
{
	for (int32 S = -1; S <= 1; S += 2)
	{
		M.Blob(FVector(At.X, S * At.Y, At.Z), FVector(Size, Size * .7f, Size), Iris);
		M.Blob(FVector(At.X + Size * .62f, S * (At.Y + Size * .16f), At.Z - Size * .05f), FVector(Size * .5f, Size * .42f, Size * .62f), BeastBlack);
		M.Blob(FVector(At.X + Size * .95f, S * (At.Y + Size * .34f), At.Z + Size * .35f), FVector(Size * .2f, Size * .16f, Size * .2f), BeastWhite);
		M.Box(FVector(At.X + Size * .3f, S * (At.Y + Size * .1f), At.Z + Size * 1.02f), FVector(Size * 1.15f, Size * .95f, Size * .32f), Brow, FRotator(0, 0, S * -20.f));
	}
}

static void Tooth(FLowPoly& M, const FVector& Root, const FVector& Tip, float Fat) { M.Tube(Root, Tip, Fat, Fat * .12f, 6, BeastWhite); }

static void Claws(FLowPoly& M, const FVector& At, float Wide, float Long, FColor C)
{
	for (int32 i = -1; i <= 1; ++i) M.Tube(At + FVector(0, i * Wide, 0), At + FVector(Long, i * Wide * 1.15f, -Long * .42f), Long * .22f, .3f, 5, C);
}

bool BuildBeastMesh(const FString& N, FLowPoly& M)
{
	if (N == TEXT("BeastNub")) { M.Blob(FVector(0), FVector(2, 2, 2), BeastBlack); return true; }

	// ---- Bear
	const FColor Bear(104, 66, 42), BearDark(70, 44, 32), BearPale(176, 130, 88), Scar(196, 124, 110), Claw(228, 214, 186);
	if (N == TEXT("BearBody"))
	{
		M.SoftBall(FVector(28, 0, 6), FVector(33, 31, 32), Bear); M.SoftBall(FVector(-34, 0, 2), FVector(34, 32, 32), Bear); M.SoftTube(FVector(-30, 0, 2), FVector(30, 0, 4), 31, 30, Bear);
		M.SoftBall(FVector(18, 0, 31), FVector(24, 19, 15), Bear);   // the hump
		M.SoftBall(FVector(0, 0, 40), FVector(60, 11, 12), BearDark); M.AsPaint();
		M.SoftBall(FVector(0, 0, -29), FVector(50, 17, 12), BearPale); M.AsPaint();
		M.Melt(13.f, 1.9f);
		for (int32 i = 0; i < 3; ++i) M.Tube(FVector(-8 + i * 9.f, 30.6f, 20), FVector(-14 + i * 9.f, 34.f, 2), 1.5f, .9f, 5, Scar);
	}
	else if (N == TEXT("BearNeck")) { M.SoftTube(FVector(-18, 0, 0), FVector(20, 0, 9), 27, 20, Bear); M.SoftBall(FVector(2, 0, 24), FVector(26, 9, 9), BearDark); M.AsPaint(); M.Melt(6.f, 1.7f); }
	else if (N == TEXT("BearHead"))
	{
		M.SoftBall(FVector(2, 0, 5), FVector(20, 20, 18), Bear); M.SoftTube(FVector(14, 0, -1), FVector(34, 0, -5), 11.5f, 8.6f, BearPale);
		for (int32 S = -1; S <= 1; S += 2) { M.SoftBall(FVector(-6, S * 17, 20), FVector(5, 7.5f, 8), Bear); M.SoftBall(FVector(-1.5f, S * 17, 20), FVector(3.4f, 4.6f, 5), BearDark); M.AsPaint(); }
		M.SoftTube(FVector(10, 0, -12), FVector(29, 0, -14.5f), 7.6f, 5.6f, BearPale);
		M.Melt(5.f, 1.2f);
		M.Blob(FVector(41, 0, -1), FVector(5, 6.4f, 4.4f), BeastBlack);
		Glare(M, FVector(17, 9.4f, 9), 4.f, FColor(252, 190, 60), BearDark);
		for (int32 S = -1; S <= 1; S += 2) { Tooth(M, FVector(36, S * 5.4f, -10), FVector(37, S * 5.8f, -18.5f), 2.f); Tooth(M, FVector(29, S * 4.8f, -13), FVector(30.5f, S * 5.6f, -6), 1.7f); }
	}
	else if (N == TEXT("BearTail")) { M.SoftBall(FVector(-4, 0, 0), FVector(9, 7, 7), BearDark); M.Melt(2.f, 1.4f); }
	else if (N == TEXT("BearThigh")) { M.SoftTube(FVector(0, 0, 8), FVector(0, 0, -36), 18, 12.5f, Bear); M.Melt(3.f, 1.7f); }
	else if (N == TEXT("BearShin")) { M.SoftTube(FVector(0, 0, 0), FVector(0, 0, -28), 12, 10.5f, BearDark); M.SoftBall(FVector(6, 0, -30), FVector(16, 12.5f, 6.5f), BearDark); M.Melt(4.f, 1.5f); Claws(M, FVector(19, 0, -31), 6.f, 9.f, Claw); }

	// ---- Lion
	const FColor Tawny(222, 164, 82), TawnyPale(246, 214, 156), Mane(134, 66, 34), ManeDark(92, 42, 26);
	if (N == TEXT("LionBody"))
	{
		M.SoftBall(FVector(30, 0, 4), FVector(28, 23, 27), Tawny); M.SoftBall(FVector(-38, 0, 2), FVector(25, 20, 23), Tawny); M.SoftTube(FVector(-32, 0, 2), FVector(28, 0, 1), 20, 22, Tawny);
		M.SoftBall(FVector(-4, 0, -22), FVector(48, 13, 9), TawnyPale); M.AsPaint();
		M.SoftBall(FVector(46, 0, 0), FVector(12, 17, 22), Mane); M.AsPaint();
		M.Melt(11.f, 1.7f);
	}
	else if (N == TEXT("LionNeck"))
	{
		M.SoftTube(FVector(-14, 0, -2), FVector(18, 0, 14), 20, 15, Tawny); M.Melt(4.f, 1.8f);
		for (int32 Ring = 0; Ring < 4; ++Ring) for (int32 i = 0; i < 15; ++i)   // locks of hair
		{
			const float A = (i + Ring * .5f) * 2.f * PI / 15.f, X = 20.f - Ring * 11.f, R = 19.f + Ring * 1.5f;
			if (Ring > 1 && FMath::Cos(A) < -.3f) continue;   // the chest is in the way
			const FVector Out(-.35f, FMath::Sin(A), FMath::Cos(A)), From(X, Out.Y * R * .7f, Out.Z * R * .75f + 5.f + X * .35f);
			M.Tube(From, From + Out * (21.f + (i * 7 + Ring) % 5 * 2.2f), 8.6f, 1.5f, 6, (i + Ring) % 3 ? Mane : ManeDark);
		}
	}
	else if (N == TEXT("LionHead"))
	{
		M.SoftBall(FVector(2, 0, 5), FVector(17, 16, 16), Tawny); M.SoftBall(FVector(17, 0, -3), FVector(14, 11, 9), TawnyPale);
		for (int32 S = -1; S <= 1; S += 2) { M.SoftBall(FVector(-5, S * 15, 19), FVector(4.6f, 7, 7), Tawny); M.SoftBall(FVector(-1.4f, S * 15, 19), FVector(3, 4.2f, 4.6f), Mane); M.AsPaint(); M.SoftBall(FVector(23, S * 5.4f, -5), FVector(7.4f, 6, 6), TawnyPale); }
		M.SoftTube(FVector(14, 0, 9), FVector(27, 0, 3), 6.4f, 5, Tawny);
		M.SoftBall(FVector(18, 0, -13), FVector(10, 6.4f, 4.6f), TawnyPale);
		M.Melt(4.f, 1.1f);
		M.Blob(FVector(32, 0, 4), FVector(3.4f, 5.4f, 3.8f), FColor(74, 38, 36));
		Glare(M, FVector(15, 8.4f, 9.4f), 3.7f, FColor(252, 214, 70), ManeDark);
		for (int32 S = -1; S <= 1; S += 2) { Tooth(M, FVector(28, S * 4.6f, -9), FVector(29, S * 4.8f, -16.5f), 1.7f); for (int32 k = 0; k < 3; ++k) M.Tube(FVector(27, S * 9, -4 - k * 2.f), FVector(24, S * 23, 0 - k * 5.f), .4f, .2f, 3, BeastWhite); }
		for (int32 i = 0; i < 9; ++i) { const float A = (i / 8.f - .5f) * PI * 1.1f; const FVector D(-.5f, FMath::Sin(A), FMath::Cos(A)); M.Tube(FVector(-7, D.Y * 12, 6 + D.Z * 12), FVector(-7, D.Y * 12, 6 + D.Z * 12) + D * 19.f, 7, 1.4f, 6, i % 2 ? Mane : ManeDark); }
		M.SoftTube(FVector(20, 0, -18), FVector(16, 0, -27), 5, 1.5f, Mane); M.Melt(2.f, 1.4f);
	}
	else if (N == TEXT("LionTail")) { M.SoftTube(FVector(6, 0, 0), FVector(-34, 0, -8), 5.4f, 3.8f, Tawny); M.SoftTube(FVector(-34, 0, -8), FVector(-60, 0, 0), 3.8f, 3.4f, Tawny); M.SoftBall(FVector(-68, 0, 4), FVector(13, 7.5f, 7.5f), Mane); M.Melt(4.f, 1.4f); }
	else if (N == TEXT("LionThigh")) { M.SoftTube(FVector(0, 0, 8), FVector(0, 0, -40), 14.5f, 9, Tawny); M.Melt(3.f, 1.5f); }
	else if (N == TEXT("LionShin")) { M.SoftTube(FVector(0), FVector(0, 0, -32), 8.6f, 7, Tawny); M.SoftBall(FVector(5, 0, -34), FVector(13, 9.6f, 5.6f), TawnyPale); M.Melt(4.f, 1.3f); Claws(M, FVector(15, 0, -35), 4.6f, 5.6f, BeastWhite); }

	// ---- Yeti
	const FColor Fur(232, 240, 250), FurBlue(172, 198, 230), Skin(96, 122, 168), Horn(206, 196, 178);
	auto Shaggy = [&](const FVector& At, const FVector& Radii, int32 Count, float Long, int32 Seed)   // hanging tufts all around a shape
	{
		FRandomStream R(Seed);
		for (int32 i = 0; i < Count; ++i)
		{
			const float A = i * 2.399f, Z = 1.f - 2.f * (i + .5f) / Count, F = FMath::Sqrt(1.f - Z * Z);
			const FVector D(FMath::Cos(A) * F, FMath::Sin(A) * F, Z), P = At + D * Radii * .9f;
			M.Tube(P, P + (D * .55f + FVector(0, 0, -.8f)) * Long * R.FRandRange(.8f, 1.25f), Long * .36f, .4f, 5, R.FRand() < .35f ? FurBlue : Fur);
		}
	};
	if (N == TEXT("YetiBody"))
	{
		M.SoftBall(FVector(0, 0, 4), FVector(21, 23, 21), Fur); M.SoftBall(FVector(2, 0, 30), FVector(23, 29, 20), Fur); M.SoftTube(FVector(0, 0, 6), FVector(2, 0, 30), 21, 23, Fur);
		M.SoftBall(FVector(22, 0, 20), FVector(8, 15, 18), Skin); M.AsPaint();
		M.Melt(9.f, 1.6f);
		Shaggy(FVector(-2, 0, 22), FVector(24, 28, 30), 74, 15, 3);
	}
	else if (N == TEXT("YetiHead"))
	{
		M.SoftBall(FVector(0, 0, 8), FVector(16, 17, 18), Fur); M.SoftBall(FVector(11, 0, 7), FVector(8, 12.5f, 12), Skin); M.SoftBall(FVector(13, 0, -1), FVector(9, 11, 7), Skin);
		M.Melt(4.f, 1.1f);
		Glare(M, FVector(18, 5.8f, 12), 3.7f, FColor(120, 236, 255), Fur);
		M.Blob(FVector(20.5f, 0, 6.5f), FVector(3, 4, 2.6f), FColor(60, 78, 120));
		M.Box(FVector(20.4f, 0, 0), FVector(2, 8, 1.7f), BeastBlack);
		for (int32 S = -1; S <= 1; S += 2)
		{
			Tooth(M, FVector(21.5f, S * 5.6f, -1.6f), FVector(23, S * 6.4f, 8), 1.9f);
			M.Tube(FVector(2, S * 13, 20), FVector(5, S * 24, 27), 4.4f, 3.2f, 7, Horn); M.Tube(FVector(5, S * 24, 27), FVector(11, S * 26, 38), 3.2f, .4f, 7, Horn);
		}
		for (int32 i = 0; i < 13; ++i) { const float A = i * 2.f * PI / 13.f; const FVector D(FMath::Cos(A) * .6f - .4f, FMath::Sin(A), .3f); M.Tube(FVector(0, 0, 19) + D * 9.f, FVector(0, 0, 19) + D * 22.f + FVector(0, 0, -4), 5, .5f, 5, i % 3 ? Fur : FurBlue); }
		for (int32 i = -3; i <= 3; ++i) M.Tube(FVector(12, i * 4.f, -5), FVector(13, i * 4.6f, -19 + FMath::Abs(i) * 2.f), 3.6f, .4f, 5, i % 2 ? Fur : FurBlue);
	}
	else if (N == TEXT("YetiArm")) { M.SoftTube(FVector(0, 0, 3), FVector(0, 0, -28), 12, 9.5f, Fur); M.Melt(3.f, 1.4f); Shaggy(FVector(0, 0, -12), FVector(11, 11, 18), 26, 12, 7); }
	else if (N == TEXT("YetiHand"))
	{
		M.SoftTube(FVector(0), FVector(0, 0, -20), 9.4f, 8.6f, Fur); M.SoftBall(FVector(1, 0, -28), FVector(8.6f, 10, 9), Skin);
		for (int32 i = -1; i <= 1; ++i) M.SoftTube(FVector(4, i * 5.4f, -32), FVector(7, i * 6, -40), 3.4f, 2.8f, Skin);
		M.Melt(3.f, 1.1f);
		for (int32 i = -1; i <= 1; ++i) M.Tube(FVector(7.4f, i * 6, -40), FVector(10, i * 6.4f, -46), 2, .2f, 5, BeastBlack);
		Shaggy(FVector(0, 0, -10), FVector(9, 9, 12), 18, 11, 9);
	}
	else if (N == TEXT("YetiThigh")) { M.SoftTube(FVector(0, 0, 3), FVector(0, 0, -24), 12.5f, 10, Fur); M.Melt(3.f, 1.4f); Shaggy(FVector(0, 0, -12), FVector(11, 11, 14), 20, 10, 11); }
	else if (N == TEXT("YetiShin")) { M.SoftTube(FVector(0), FVector(0, 0, -20), 9.6f, 8.6f, Fur); M.SoftBall(FVector(6, 0, -23), FVector(15, 9.6f, 4.6f), Skin); M.Melt(3.f, 1.1f); Shaggy(FVector(0, 0, -10), FVector(9, 9, 9), 16, 9, 13); Claws(M, FVector(18, 0, -24), 5.f, 5.f, BeastBlack); }
	else if (N == TEXT("Snowball")) { for (int32 i = 0; i < 9; ++i) { const float A = i * 2.4f, Z = i / 4.f - 1.f, F = FMath::Sqrt(FMath::Max(0.f, 1.f - Z * Z)); M.SoftBall(FVector(FMath::Cos(A) * F, FMath::Sin(A) * F, Z) * 24.f, FVector(56), i % 3 ? FColor(240, 246, 252) : FColor(206, 222, 242)); } M.Melt(7.f, 5.f); }

	// ---- Alligator
	const FColor Green(82, 112, 58), GreenDark(50, 74, 44), Yellow(206, 198, 128), Mouth(212, 112, 108);
	auto Scutes = [&](float From, float To, int32 Count, float Z, float Side, float Size) { for (int32 i = 0; i < Count; ++i) for (int32 S = -1; S <= 1; S += 2) { const FVector P(FMath::Lerp(From, To, Count > 1 ? i / float(Count - 1) : 0.f), S * Side, Z); M.Tube(P, P + FVector(-Size * .5f, S * Size * .15f, Size), Size * .72f, .3f, 4, GreenDark); } };
	if (N == TEXT("GatorBody"))
	{
		M.SoftBall(FVector(2, 0, 0), FVector(30, 23, 17), Green); M.SoftBall(FVector(-18, 0, 0), FVector(26, 24, 17.5f), Green); M.SoftTube(FVector(14, 0, 0), FVector(34, 0, 3), 16.5f, 13.5f, Green);
		M.SoftBall(FVector(0, 0, -16), FVector(52, 20, 9), Yellow); M.AsPaint();
		M.Melt(9.f, 1.4f);
		Scutes(24, -34, 7, 14.f, 5.5f, 5.6f); Scutes(16, -34, 6, 12.f, 14.f, 4.4f);
	}
	else if (N == TEXT("GatorHip"))
	{
		M.SoftBall(FVector(2, 0, 0), FVector(24, 24, 17), Green); M.SoftTube(FVector(-6, 0, 0), FVector(-34, 0, -2), 17, 12.6f, Green); M.SoftBall(FVector(0, 0, -16), FVector(42, 18, 8), Yellow); M.AsPaint();
		M.Melt(8.f, 1.4f);
		Scutes(12, -28, 5, 13.5f, 5.5f, 5.6f); Scutes(8, -22, 4, 11.f, 13.f, 4.2f);
	}
	else if (N == TEXT("GatorHead"))
	{
		M.SoftBall(FVector(4, 0, 2), FVector(17, 17.5f, 10.5f), Green); M.SoftTube(FVector(14, 0, 1), FVector(56, 0, -1), 10.5f, 7.4f, Green); M.SoftBall(FVector(57, 0, 1), FVector(8.4f, 10, 6.4f), Green);
		for (int32 S = -1; S <= 1; S += 2) M.SoftBall(FVector(12, S * 9.4f, 11), FVector(7.4f, 5.6f, 6.4f), Green);
		M.SoftBall(FVector(32, 0, -8.4f), FVector(40, 14, 4.4f), Mouth); M.AsPaint();
		M.Melt(4.5f, 1.1f);
		for (int32 S = -1; S <= 1; S += 2)
		{
			M.Blob(FVector(16.4f, S * 11, 13), FVector(4, 3, 4), FColor(250, 214, 70)); M.Blob(FVector(18.6f, S * 11.8f, 13), FVector(1.9f, 1.6f, 3.2f), BeastBlack);
			M.Blob(FVector(62, S * 4, 6.4f), FVector(2.6f, 2.2f, 1.8f), GreenDark);
			for (int32 i = 0; i < 9; ++i) Tooth(M, FVector(21 + i * 4.9f, S * (10.f - i * .3f + (i > 7) * -1.5f), -4), FVector(21.4f + i * 4.9f, S * (10.8f - i * .3f), -10 - (i % 3 == 0) * 2.6f), 1.7f);
		}
	}
	else if (N == TEXT("GatorJaw"))
	{
		M.SoftTube(FVector(-4, 0, -3), FVector(50, 0, -3), 9.2f, 6.6f, Yellow); M.SoftBall(FVector(24, 0, 3.4f), FVector(32, 8, 2.6f), Mouth); M.AsPaint();
		M.Melt(3.f, 1.1f);
		for (FVector& P : M.Verts) P.Z *= .62f;
		for (int32 S = -1; S <= 1; S += 2) for (int32 i = 0; i < 8; ++i) Tooth(M, FVector(20 + i * 4.9f, S * (7.8f - i * .25f), 0), FVector(20.4f + i * 4.9f, S * (8.8f - i * .25f), 6 + (i % 3 == 1) * 2.4f), 1.6f);
	}
	else if (N == TEXT("GatorTail")) { M.SoftTube(FVector(8, 0, 0), FVector(-42, 0, 0), 12.6f, 8.2f, Green); M.SoftBall(FVector(-16, 0, -12), FVector(34, 10, 6), Yellow); M.AsPaint(); M.Melt(3.f, 1.3f); for (int32 i = 0; i < 6; ++i) M.Tube(FVector(4 - i * 8.f, 0, 10.5f - i * .5f), FVector(-1 - i * 8.f, 0, 19 - i * .3f), 4.4f, .3f, 4, GreenDark); }
	else if (N == TEXT("GatorTailTip")) { M.SoftTube(FVector(4, 0, 0), FVector(-54, 0, 1), 8.2f, 2.2f, Green); M.Melt(2.f, 1.2f); for (int32 i = 0; i < 7; ++i) M.Tube(FVector(-i * 7.4f, 0, 7.f - i * .6f), FVector(-5 - i * 7.4f, 0, 15 - i * .9f), 3.8f, .3f, 4, GreenDark); }
	else if (N == TEXT("GatorLeg")) { M.SoftTube(FVector(0, 0, 5), FVector(0, 0, -17), 9, 6.4f, Green); M.SoftBall(FVector(5, 0, -21), FVector(11, 8.6f, 3.6f), GreenDark); M.Melt(3.4f, 1.1f); Claws(M, FVector(14, 0, -21), 4.6f, 5.f, BeastWhite); }

	// ---- Gorilla
	const FColor Dark(52, 52, 62), DarkDeep(36, 36, 44), Silver(150, 154, 166), Leather(82, 74, 80);
	if (N == TEXT("GorillaBody"))
	{
		M.SoftBall(FVector(0, 0, 2), FVector(20, 21, 19), Dark); M.SoftBall(FVector(3, 0, 30), FVector(24, 31, 21), Dark); M.SoftTube(FVector(0, 0, 4), FVector(3, 0, 30), 20, 24, Dark);
		M.SoftBall(FVector(-22, 0, 16), FVector(12, 24, 22), Silver); M.AsPaint();
		for (int32 S = -1; S <= 1; S += 2) M.SoftBall(FVector(21, S * 11, 30), FVector(8, 11, 10), Leather);
		M.SoftBall(FVector(19, 0, 10), FVector(7, 13, 13), Leather); M.AsPaint();
		M.Melt(7.f, 1.5f);
	}
	else if (N == TEXT("GorillaHead"))
	{
		M.SoftBall(FVector(-2, 0, 10), FVector(16, 15, 18), Dark); M.SoftBall(FVector(-6, 0, 24), FVector(11, 8, 10), DarkDeep); M.SoftBall(FVector(10, 0, 8), FVector(9, 11.5f, 10), Leather); M.SoftBall(FVector(15, 0, -1), FVector(10, 10.5f, 8.4f), Leather);
		M.SoftTube(FVector(13, -9, 15), FVector(13, 9, 15), 4.6f, 4.6f, DarkDeep);
		for (int32 S = -1; S <= 1; S += 2) M.SoftBall(FVector(-1, S * 15.4f, 9), FVector(3, 3.4f, 5), Leather);
		M.Melt(3.6f, 1.f);
		for (int32 S = -1; S <= 1; S += 2) { M.Blob(FVector(17.4f, S * 5.4f, 10.5f), FVector(2.8f, 2.8f, 2.8f), FColor(250, 170, 60)); M.Blob(FVector(19.6f, S * 5.4f, 10.4f), FVector(1.3f, 1.5f, 1.7f), BeastBlack); M.Blob(FVector(23.6f, S * 3, 4), FVector(2.2f, 2.4f, 1.9f), BeastBlack); Tooth(M, FVector(24, S * 5, -3), FVector(24.8f, S * 5.2f, -8), 1.5f); }
		M.Box(FVector(24, 0, -2.6f), FVector(1.2f, 7, .8f), BeastBlack);
	}
	else if (N == TEXT("GorillaArm")) { M.SoftBall(FVector(0, 0, 0), FVector(14, 13, 13), Dark); M.SoftTube(FVector(0, 0, 0), FVector(0, 0, -28), 12.5f, 10.5f, Dark); M.Melt(4.f, 1.3f); }
	else if (N == TEXT("GorillaHand"))
	{
		M.SoftTube(FVector(0), FVector(0, 0, -20), 11, 9.4f, DarkDeep); M.SoftBall(FVector(1, 0, -25), FVector(8.6f, 9.6f, 7), Leather);
		for (int32 i = -1; i <= 1; ++i) M.SoftTube(FVector(3, i * 5.2f, -28), FVector(5, i * 5.4f, -33), 3.4f, 3, Leather);
		M.Melt(3.f, 1.f);
	}
	else if (N == TEXT("GorillaThigh")) { M.SoftTube(FVector(0, 0, 3), FVector(0, 0, -24), 12.5f, 10, Dark); M.Melt(3.f, 1.3f); }
	else if (N == TEXT("GorillaShin")) { M.SoftTube(FVector(0), FVector(0, 0, -20), 9.6f, 7.4f, DarkDeep); M.SoftBall(FVector(5, 0, -24), FVector(13, 8.6f, 4), Leather); M.Melt(3.f, 1.f); }

	// ---- Giant badger
	const FColor Grey(128, 122, 120), GreyDark(62, 58, 60), BadgerWhite(240, 234, 222);
	if (N == TEXT("BadgerBody"))
	{
		M.SoftBall(FVector(0, 0, 0), FVector(28, 25, 22), Grey); M.SoftBall(FVector(-16, 0, 0), FVector(24, 26, 23), Grey); M.SoftTube(FVector(12, 0, 2), FVector(30, 0, 7), 18, 13.5f, Grey);
		M.SoftBall(FVector(0, 0, -18), FVector(46, 18, 12), GreyDark); M.AsPaint(); M.SoftBall(FVector(4, 0, 23), FVector(46, 6, 6), BadgerWhite); M.AsPaint();
		M.Melt(9.f, 1.4f);
	}
	else if (N == TEXT("BadgerHip")) { M.SoftBall(FVector(0, 0, 0), FVector(26, 26, 23), Grey); M.SoftBall(FVector(-14, 0, -1), FVector(17, 21, 19), Grey); M.SoftBall(FVector(0, 0, -19), FVector(24, 17, 10), GreyDark); M.AsPaint(); M.SoftBall(FVector(0, 0, 23), FVector(34, 6, 6), BadgerWhite); M.AsPaint(); M.Melt(8.f, 1.4f); }
	else if (N == TEXT("BadgerHead"))
	{
		M.SoftBall(FVector(4, 0, 4), FVector(18, 16, 13.5f), BadgerWhite); M.SoftTube(FVector(14, 0, 2), FVector(33, 0, -2), 9.6f, 6, BadgerWhite);
		for (int32 S = -1; S <= 1; S += 2) { M.SoftTube(FVector(-10, S * 10, 12), FVector(27, S * 6.4f, 3), 6, 3.4f, GreyDark); M.AsPaint(); M.SoftBall(FVector(-7, S * 13.6f, 13), FVector(4, 5, 5.4f), GreyDark); }
		M.SoftTube(FVector(10, 0, -9), FVector(27, 0, -8), 6.4f, 4, BadgerWhite);
		M.Melt(4.f, 1.f);
		M.Blob(FVector(38.5f, 0, 0), FVector(3.6f, 4.6f, 3.6f), BeastBlack);
		Glare(M, FVector(17, 8.4f, 9.4f), 3.1f, FColor(250, 120, 60), GreyDark);
		for (int32 S = -1; S <= 1; S += 2) { Tooth(M, FVector(31, S * 4.4f, -6), FVector(32, S * 4.6f, -13), 1.5f); Tooth(M, FVector(26, S * 4.2f, -8), FVector(27, S * 4.8f, -2), 1.3f); }
	}
	else if (N == TEXT("BadgerTail")) { M.SoftTube(FVector(6, 0, 0), FVector(-16, 0, 2), 9, 7.6f, Grey); M.SoftBall(FVector(-20, 0, 3), FVector(12, 7.6f, 7), BadgerWhite); M.Melt(4.f, 1.3f); }
	else if (N == TEXT("BadgerLeg")) { M.SoftTube(FVector(0, 0, 5), FVector(0, 0, -16), 10.5f, 8, GreyDark); M.SoftBall(FVector(5, 0, -20.5f), FVector(12, 10, 4), GreyDark); M.Melt(4.f, 1.1f); Claws(M, FVector(14, 0, -20), 5.6f, 11.f, Claw); }
	else if (N == TEXT("BadgerHole"))   // stands against a wall, open to the front
	{
		const FColor Dirt(112, 76, 48), DirtPale(146, 104, 68);
		FRandomStream R(5);
		M.Tube(FVector(2, 0, 118), FVector(6, 0, 118), 122, 118, 26, FColor(10, 7, 6));
		for (int32 i = 0; i < 36; ++i)
		{
			const float A = i * 2.f * PI / 36.f, D = R.FRandRange(112.f, 136.f);
			M.Blob(FVector(R.FRandRange(2.f, 26.f), FMath::Cos(A) * D, FMath::Max(8.f, 118.f + FMath::Sin(A) * D)), FVector(R.FRandRange(18.f, 32.f)), i % 3 ? Dirt : DirtPale, .22f, i);
		}
		for (int32 i = 0; i < 16; ++i) M.Blob(FVector(R.FRandRange(30.f, 130.f), R.FRandRange(-140.f, 140.f), 4), FVector(R.FRandRange(8.f, 18.f)), i % 2 ? Dirt : DirtPale, .22f, i + 50);
	}

	// ---- Phoenix
	const FColor Red(214, 52, 28), Deep(142, 24, 26), Orange(250, 132, 28), BeastGold(255, 206, 70), Beak(250, 186, 60), Leg(222, 146, 50);
	auto Feather = [&](const FVector& From, const FVector& To, float Fat, FColor A, FColor B)   // flat, with a bright tip
	{
		const FVector Dir = (To - From).GetSafeNormal(), Mid = FMath::Lerp(From, To, .55f), Side = (Dir ^ FVector::UpVector).GetSafeNormal() * Fat, Up(0, 0, 1.1f);
		for (int32 S = -1; S <= 1; S += 2) { M.Quad(From + Side * .5f + Up * S, Mid + Side + Up * S, Mid - Side + Up * S, From - Side * .5f + Up * S, (From + To) * .5f - Up * S * 5.f, A); M.Tri(Mid + Side + Up * S, To, Mid - Side + Up * S, (From + To) * .5f - Up * S * 5.f, B); }
	};
	if (N == TEXT("PhoenixBody"))
	{
		M.SoftBall(FVector(4, 0, 0), FVector(30, 21, 21), Red); M.SoftBall(FVector(-22, 0, 0), FVector(22, 15, 14), Red); M.SoftTube(FVector(14, 0, 6), FVector(34, 0, 18), 17, 11.5f, Red);
		M.SoftBall(FVector(22, 0, -6), FVector(17, 15, 17), BeastGold); M.AsPaint(); M.SoftBall(FVector(4, 0, -20), FVector(26, 13, 10), Orange); M.AsPaint(); M.SoftBall(FVector(-8, 0, 20), FVector(34, 13, 9), Deep); M.AsPaint();
		M.Melt(9.f, 1.4f);
		for (int32 i = 0; i < 9; ++i) { const float A = (i - 4) * .34f; Feather(FVector(24, FMath::Sin(A) * 15, -4 + FMath::Cos(A) * -6), FVector(28, FMath::Sin(A) * 24, -26 + FMath::Abs(i - 4) * 2.f), 5, Orange, BeastGold); }
	}
	else if (N == TEXT("PhoenixNeck")) { M.SoftTube(FVector(-6, 0, -4), FVector(6, 0, 18), 13.5f, 9, Red); M.SoftTube(FVector(6, 0, 18), FVector(16, 0, 32), 9, 8, Red); M.SoftTube(FVector(10, 0, 0), FVector(20, 0, 28), 7, 5, Orange); M.AsPaint(); M.Melt(4.f, 1.2f); }
	else if (N == TEXT("PhoenixHead"))
	{
		M.SoftBall(FVector(3, 0, 5), FVector(13, 10.5f, 11), Red); M.SoftBall(FVector(10, 0, 1), FVector(8, 7.6f, 6), Orange);
		M.Melt(4.f, .95f);
		M.Tube(FVector(13, 0, 4), FVector(25, 0, 2.4f), 5.4f, 3.4f, 8, Beak); M.Tube(FVector(25, 0, 2.4f), FVector(29, 0, -6), 3.4f, .3f, 8, Beak); M.Tube(FVector(13, 0, -1), FVector(23, 0, -2.6f), 3.8f, .6f, 8, FColor(206, 134, 40));
		Glare(M, FVector(10, 7.4f, 8), 3.2f, FColor(255, 244, 150), Deep);
		for (int32 i = 0; i < 6; ++i) { const float A = -.2f + i * .33f; const FVector D(-FMath::Sin(A), (i % 2 ? .22f : -.22f), FMath::Cos(A)); M.Tube(FVector(0, 0, 11) + D * 3.f, FVector(0, 0, 11) + D * (28.f - i), 3.8f, .3f, 5, i % 3 == 0 ? BeastGold : i % 3 == 1 ? Orange : Red); }
	}
	else if (N == TEXT("PhoenixTail"))
	{
		for (int32 i = -3; i <= 3; ++i) { Feather(FVector(4, i * 3.f, 0), FVector(-92 + FMath::Abs(i) * 11.f, i * 17.f, -20 + FMath::Abs(i) * 3.f), 9.5f, i % 2 ? Orange : Red, BeastGold); }
		for (int32 i = -1; i <= 1; ++i) M.Blob(FVector(-88 + FMath::Abs(i) * 12.f, i * 34.f, -16), FVector(8, 6, 2), Deep);
		M.SoftBall(FVector(0, 0, 0), FVector(14, 11, 9), Red); M.Melt(2.f, 1.5f);
	}
	else if (N == TEXT("PhoenixThigh")) { M.SoftTube(FVector(0, 0, 4), FVector(0, 0, -30), 11.5f, 5.4f, Red); M.Melt(3.f, 1.2f); for (int32 i = 0; i < 6; ++i) { const float A = i * PI / 3; Feather(FVector(FMath::Cos(A) * 6, FMath::Sin(A) * 6, -16), FVector(FMath::Cos(A) * 8, FMath::Sin(A) * 8, -36), 4, Orange, BeastGold); } }
	else if (N == TEXT("PhoenixShin"))
	{
		M.Tube(FVector(0), FVector(0, 0, -39), 4, 3.4f, 8, Leg);
		for (int32 i = -1; i <= 1; ++i) { M.Tube(FVector(0, 0, -39), FVector(14, i * 9.f, -40), 3.4f, 2.6f, 6, Leg); M.Tube(FVector(14, i * 9.f, -40), FVector(21, i * 11.f, -45), 2.6f, .2f, 6, BeastBlack); }
		M.Tube(FVector(0, 0, -39), FVector(-10, 0, -40), 3, 2.4f, 6, Leg); M.Tube(FVector(-10, 0, -40), FVector(-16, 0, -45), 2.4f, .2f, 6, BeastBlack);
	}
	else if (N.StartsWith(TEXT("PhoenixWing")) || N.StartsWith(TEXT("PhoenixTip")))
	{
		const float S = N.EndsWith(TEXT("L")) ? -1.f : 1.f;
		const bool bTip = N.Contains(TEXT("Tip"));
		if (!bTip)
		{
			for (int32 i = 0; i < 9; ++i) Feather(FVector(2, S * (4 + i * 9.4f), -1), FVector(-46 - i * 1.6f, S * (6 + i * 10.6f), -5), 8, i % 2 ? Orange : Red, BeastGold);
			for (int32 i = 0; i < 9; ++i) Feather(FVector(5, S * (4 + i * 9.4f), 1.6f), FVector(-22, S * (5 + i * 10.f), 0), 7, Deep, Red);
			M.SoftTube(FVector(0, 0, 0), FVector(4, S * 42, 2), 8.6f, 6, Red); M.SoftTube(FVector(4, S * 42, 2), FVector(0, S * 80, 0), 6, 4.6f, Red);
		}
		else
		{
			for (int32 i = 0; i < 9; ++i) { const float A = i / 8.f * 1.35f; Feather(FVector(2, S * i * 4.4f, -1), FVector(-54 * FMath::Cos(A) + 6, S * (i * 4.4f + 6 + 66 * FMath::Sin(A)), -4), 7.4f, i % 2 ? Orange : Red, BeastGold); }
			for (int32 i = 0; i < 6; ++i) { const float A = i / 5.f * 1.2f; Feather(FVector(3, S * i * 5.4f, 1.6f), FVector(-24 * FMath::Cos(A), S * (i * 5.4f + 5 + 28 * FMath::Sin(A)), 0), 6, Deep, Red); }
			M.SoftTube(FVector(0), FVector(3, S * 38, 0), 4.8f, 2.6f, Red);
		}
		M.Melt(2.f, 1.3f);
	}
	return M.Verts.Num() > 0;
}
