// Models for the savanna, mountain, swamp and jungle: their animals first, then plants and small things.
#include "LowPoly.h"

static FColor Between(FColor A, FColor B, float T)
{
	auto L = [T](uint8 X, uint8 Y) { return uint8(FMath::Clamp(FMath::Lerp(float(X), float(Y), T), 0.f, 255.f)); };
	return FColor(L(A.R, B.R), L(A.G, B.G), L(A.B, B.B), A.A);
}

static const FColor Black(28, 24, 24), White(244, 240, 230);

/** A round black eye with a glint, for both sides of a head. */
static void Eyes(FLowPoly& M, FVector At, float Size)
{
	for (int32 S = -1; S <= 1; S += 2)
	{
		M.Blob(FVector(At.X, S * At.Y, At.Z), FVector(Size, Size * .6f, Size * 1.12f), Black);
		M.Blob(FVector(At.X + Size * .5f, S * (At.Y + Size * .42f), At.Z + Size * .5f), FVector(Size * .32f, Size * .2f, Size * .34f), White);
	}
}

static bool Animal(const FString& N, FLowPoly& M)
{
	const FColor Rust(190, 118, 70), RustDark(120, 70, 46), Belly(236, 208, 168), Pink(222, 150, 136);
	const FColor Wool(234, 240, 248), WoolShade(206, 216, 230), Horn(164, 168, 178), Muzzle(204, 206, 214);
	const FColor Brown(126, 82, 52), BrownDark(92, 58, 38), Cream(222, 194, 156);
	const FColor Ape(128, 80, 48), ApeDark(98, 58, 36), Face(236, 192, 148);

	// ---- Kangaroo. The trunk turns at the hips.
	if (N == TEXT("RooBody"))
	{
		M.SoftBall(FVector(-5, 0, -2), FVector(27, 22, 25), Rust);
		M.SoftTube(FVector(0, 0, 6), FVector(26, 0, 40), 21.5f, 15.5f, Rust);
		M.SoftTube(FVector(26, 0, 40), FVector(37, 0, 60), 13.5f, 8.5f, Rust);
		M.SoftBall(FVector(24, 0, 10), FVector(17, 14, 27), Belly, FVector(1, 0, 1.4f)); M.AsPaint();
		M.SoftTube(FVector(37, 0, 34), FVector(48, 0, 58), 9, 6, Belly); M.AsPaint();
		M.SoftBall(FVector(16, 0, -6), FVector(11, 12, 10), Belly);
		M.SoftBall(FVector(22, 0, 2), FVector(9, 11, 2), RustDark); M.AsPaint();   // the pouch
		M.Melt(10.f, 1.3f);
	}
	else if (N == TEXT("RooHead"))
	{
		M.SoftBall(FVector(6, 0, 8), FVector(15.5f, 11.5f, 13), Rust);
		M.SoftTube(FVector(14, 0, 5), FVector(33, 0, 0), 9, 6.6f, Rust);
		M.SoftTube(FVector(16, 0, -5), FVector(38, 0, -6), 5, 5, Belly); M.AsPaint();
		for (int32 S = -1; S <= 1; S += 2)
		{
			const FVector Ear = FVector(-.25f, S * .38f, 1).GetSafeNormal();
			M.SoftBall(FVector(-3, S * 11, 31), FVector(18, 6.2f, 3.2f), Rust, Ear);
			M.SoftBall(FVector(.5f, S * 11, 31), FVector(13, 3.8f, 3.2f), Pink, Ear); M.AsPaint();
		}
		M.Melt(5.f, 1.05f);
		Eyes(M, FVector(15.5f, 9.6f, 11), 4.9f);
		M.Blob(FVector(38.5f, 0, 2.5f), FVector(4, 5, 3.8f), Black);
	}
	else if (N == TEXT("RooTail")) { M.SoftTube(FVector(8, 0, 4), FVector(-56, 0, -26), 15, 8.5f, Rust); M.Melt(3.f, 1.7f); }
	else if (N == TEXT("RooTailTip"))
	{
		M.SoftTube(FVector(0), FVector(-34, 0, -24), 8.5f, 6, Rust); M.SoftTube(FVector(-34, 0, -24), FVector(-66, 0, -36), 6, 3.8f, RustDark);
		M.Melt(4.f, 1.5f);
	}
	else if (N == TEXT("RooArm"))
	{
		M.SoftTube(FVector(0), FVector(3, 0, -17), 5.8f, 4.6f, Rust); M.SoftTube(FVector(3, 0, -17), FVector(17, 0, -26), 4.6f, 3.8f, Rust);
		M.SoftBall(FVector(20, 0, -27.5f), FVector(5.4f, 4.6f, 4.2f), RustDark);
		M.Melt(3.f, 1.2f);
	}
	else if (N == TEXT("RooThigh"))
	{
		M.SoftBall(FVector(8, 0, -7), FVector(23, 11, 18), Rust, FVector(30, 0, -20));
		M.SoftTube(FVector(10, 0, -8), FVector(30, 0, -24), 13, 7.4f, Rust);
		M.Melt(8.f, 1.5f);
	}
	else if (N == TEXT("RooShin")) { M.SoftTube(FVector(0), FVector(-36, 0, -36), 7.4f, 4.8f, FLowPoly::Shade(Rust, -.08f)); M.Melt(2.f, 1.4f); }
	else if (N == TEXT("RooFoot"))
	{
		M.SoftTube(FVector(0), FVector(12, 0, -8), 5.2f, 5.2f, FLowPoly::Shade(Rust, -.08f)); M.SoftTube(FVector(12, 0, -8.5f), FVector(38, 0, -11), 5.4f, 4.6f, RustDark);
		M.SoftBall(FVector(44, 0, -11.5f), FVector(9, 5, 3.6f), RustDark);
		M.Melt(4.f, 1.2f);
	}
	// ---- Mountain goat
	else if (N == TEXT("GoatBody"))
	{
		M.SoftBall(FVector(0, 0, 0), FVector(54, 24, 27), Wool);
		M.SoftBall(FVector(30, 0, 8), FVector(28, 25, 31), Wool);
		M.SoftBall(FVector(-34, 0, 4), FVector(29, 25, 28), Wool);
		M.SoftTube(FVector(34, 0, 10), FVector(50, 0, 20), 23, 19, Wool);
		for (int32 i = 0; i < 9; ++i) for (int32 S = -1; S <= 1; S += 2)   // a shaggy coat
			M.SoftTube(FVector(-44 + i * 11, S * 20, -8 + (i % 2) * 4), FVector(-47 + i * 11, S * 17, -31 - (i * 5 % 9)), 7.5f, 2.2f, i % 2 ? Wool : FLowPoly::Shade(Wool, -.05f));
		for (int32 i = 0; i < 6; ++i) M.SoftTube(FVector(-36 + i * 13, 0, 28 + (i > 2 ? 6 : 0)), FVector(-43 + i * 13, 0, 36 + (i > 2 ? 7 : 0)), 7, 2.4f, Wool);
		M.Melt(8.f, 1.35f);
	}
	else if (N == TEXT("GoatNeck"))
	{
		M.SoftTube(FVector(-8, 0, -12), FVector(22, 0, 36), 23, 13, Wool);
		for (int32 i = 0; i < 4; ++i) M.SoftTube(FVector(10 + i * 5, (i % 2) * 8 - 4, -10 + i * 11), FVector(20 + i * 5, (i % 2) * 8 - 4, -26 + i * 11), 8, 2.5f, WoolShade);
		M.Melt(7.f, 1.5f);
	}
	else if (N == TEXT("GoatHead"))
	{
		M.SoftBall(FVector(5, 0, 6), FVector(17, 11.5f, 13), Wool);
		M.SoftTube(FVector(14, 0, 2), FVector(33, 0, -6), 9.5f, 7, Wool);
		M.SoftBall(FVector(38, 0, -7), FVector(8, 9, 8), Muzzle); M.AsPaint();
		M.SoftTube(FVector(20, 0, -9), FVector(17, 0, -22), 6, 3.6f, Wool); M.SoftTube(FVector(17, 0, -22), FVector(12, 0, -34), 3.6f, 1.2f, WoolShade);   // beard
		for (int32 S = -1; S <= 1; S += 2)
		{
			M.SoftBall(FVector(-3, S * 18, 9), FVector(11, 5, 2.8f), Wool, FVector(-.3f, S, -.12f));
			M.SoftBall(FVector(-1, S * 19, 8), FVector(8, 3, 2.8f), Pink, FVector(-.3f, S, -.12f)); M.AsPaint();
		}
		M.Melt(5.f, 1.1f);
		for (int32 S = -1; S <= 1; S += 2)   // horns that curl back
		{
			FVector Last(3, S * 6, 15);
			for (int32 i = 1; i <= 7; ++i)
			{
				const float A = i / 7.f * 3.5f;
				const FVector Next(3 - 17.f * FMath::Sin(A) * 1.15f - i * .6f, S * (6 + i * 1.7f), 15 + 17.f * (1.f - FMath::Cos(A)) * .92f - i * .8f);
				M.SoftTube(Last, Next, 5.4f - i * .52f, 4.9f - i * .52f, i % 2 ? Horn : FLowPoly::Shade(Horn, .16f));
				Last = Next;
			}
			M.Melt(1.6f, .95f);
		}
		Eyes(M, FVector(16.5f, 9.4f, 9), 4.6f);
		M.Blob(FVector(39.5f, 0, -4.4f), FVector(3, 5, 3), Black);
	}
	else if (N == TEXT("GoatTail")) { M.SoftTube(FVector(4, 0, 0), FVector(-14, 0, 8), 7, 2.4f, Wool); M.Melt(2.f, 1.3f); }
	else if (N == TEXT("GoatThigh"))
	{
		M.SoftBall(FVector(0, 0, -8), FVector(15, 11, 22), Wool);
		M.SoftTube(FVector(0, 0, -12), FVector(0, 0, -42), 11, 7, Wool);
		for (int32 i = 0; i < 4; ++i) M.SoftTube(FVector(FMath::Cos(i * 1.57f) * 7, FMath::Sin(i * 1.57f) * 5, -28), FVector(FMath::Cos(i * 1.57f) * 10, FMath::Sin(i * 1.57f) * 8, -44), 5, 1.8f, i % 2 ? Wool : WoolShade);
		M.Melt(7.f, 1.5f);
	}
	else if (N == TEXT("GoatShin"))
	{
		M.SoftTube(FVector(0, 0, 0), FVector(0, 0, -34), 6.6f, 5, WoolShade);
		M.SoftTube(FVector(.5f, 0, -34), FVector(2, 0, -37), 5.4f, 6.4f, Black);
		M.Melt(2.f, 1.2f);
	}
	// ---- Otter
	else if (N == TEXT("OtterBody"))
	{
		M.SoftBall(FVector(4, 0, 0), FVector(30, 17, 16.5f), Brown); M.SoftTube(FVector(-34, 0, 0), FVector(6, 0, 1), 17, 16.5f, Brown); M.SoftTube(FVector(18, 0, 4), FVector(32, 0, 12), 14.5f, 12, Brown);
		M.SoftBall(FVector(4, 0, -15), FVector(46, 13, 10), Cream); M.AsPaint();
		M.SoftBall(FVector(36, 0, 2), FVector(12, 11, 11), Cream); M.AsPaint();
		M.Melt(9.f, 1.3f);
	}
	else if (N == TEXT("OtterHip"))
	{
		M.SoftTube(FVector(6, 0, 0), FVector(-18, 0, 0), 17.5f, 18, Brown); M.SoftTube(FVector(-18, 0, 0), FVector(-36, 0, -1), 16, 9.5f, Brown);
		M.SoftBall(FVector(-4, 0, -16), FVector(26, 12, 9), Cream); M.AsPaint();
		M.Melt(6.f, 1.4f);
	}
	else if (N == TEXT("OtterHead"))
	{
		M.SoftBall(FVector(6, 0, 4), FVector(17, 15.5f, 13.5f), Brown);
		M.SoftBall(FVector(18, 0, .5f), FVector(9, 11, 7.6f), Cream);
		M.SoftBall(FVector(8, 0, -9), FVector(18, 14, 8), Cream); M.AsPaint();
		for (int32 S = -1; S <= 1; S += 2) M.SoftBall(FVector(-2, S * 12.5f, 14), FVector(3, 4.4f, 4.6f), BrownDark);
		M.Melt(4.f, 1.05f);
		Eyes(M, FVector(17.5f, 8.6f, 9), 3.9f);
		M.Blob(FVector(26.5f, 0, 4), FVector(3.2f, 5, 3.4f), Black);
		for (int32 S = -1; S <= 1; S += 2) for (int32 i = 0; i < 3; ++i) M.Tube(FVector(22, S * 6, .5f - i * 1.6f), FVector(20 - i, S * 21, 3.5f - i * 4), .38f, .2f, 3, White);
	}
	else if (N == TEXT("OtterTail")) { M.SoftTube(FVector(6, 0, 1), FVector(-28, 0, 0), 11, 7.6f, Brown); M.SoftTube(FVector(-28, 0, 0), FVector(-62, 0, 1), 7.6f, 2.8f, BrownDark); M.Melt(5.f, 1.4f); }
	else if (N == TEXT("OtterLeg"))
	{
		M.SoftTube(FVector(0, 0, 3), FVector(0, 0, -17), 7.5f, 5.4f, Brown); M.SoftBall(FVector(4, 0, -20.5f), FVector(9, 7.4f, 3.6f), BrownDark);
		M.Melt(4.f, 1.2f);
	}
	// ---- Monkey
	else if (N == TEXT("MonkeyBody"))
	{
		M.SoftBall(FVector(-1, 0, 0), FVector(17, 16, 16), Ape); M.SoftTube(FVector(0, 0, 4), FVector(9, 0, 34), 16.5f, 14, Ape);
		M.SoftBall(FVector(8, 0, 37), FVector(13, 19, 10), Ape);
		M.SoftBall(FVector(19, 0, 18), FVector(9, 12, 21), Face, FVector(1, 0, .2f)); M.AsPaint();
		M.Melt(7.f, 1.25f);
	}
	else if (N == TEXT("MonkeyHead"))
	{
		M.SoftBall(FVector(3, 0, 14), FVector(16.5f, 16, 15.5f), Ape);
		M.SoftBall(FVector(15, 0, 7.5f), FVector(9.5f, 11, 8), Face);
		for (int32 S = -1; S <= 1; S += 2)
		{
			M.SoftBall(FVector(1, S * 18, 13), FVector(3.6f, 7.4f, 8.4f), Ape);
			M.SoftBall(FVector(4, S * 18.5f, 13), FVector(3, 4.6f, 5.4f), Face); M.AsPaint();
			M.SoftBall(FVector(17, S * 5.6f, 18), FVector(8, 6.8f, 7.4f), Face); M.AsPaint();
		}
		M.SoftTube(FVector(2, 0, 28), FVector(-3, 0, 36), 4.5f, 1.4f, Ape); M.SoftTube(FVector(5, 2, 28), FVector(6, 4, 35), 3.6f, 1.2f, Ape);   // a tuft
		M.Melt(3.4f, 1.05f);
		for (int32 S = -1; S <= 1; S += 2)
		{
			M.Blob(FVector(17, S * 5.8f, 18.4f), FVector(2.6f, 4.2f, 5), White);
			M.Blob(FVector(19.2f, S * 5.4f, 18.4f), FVector(1.2f, 2.4f, 3), Black);
			M.Blob(FVector(24.2f, S * 2.2f, 10.6f), FVector(.9f, 1.1f, .8f), ApeDark);
		}
		for (int32 i = 0; i < 8; ++i)   // a cheeky grin
		{
			auto P = [](float T) { const float Y = (T - .5f) * 14.f; return FVector(24.3f - Y * Y * .075f, Y, 4.f + Y * Y * .055f); };
			M.Tube(P(i / 8.f), P((i + 1) / 8.f), .75f, .75f, 4, ApeDark);
		}
	}
	else if (N == TEXT("MonkeyTail")) { M.SoftTube(FVector(4, 0, 0), FVector(-38, 0, 14), 5.4f, 4.2f, Ape); M.Melt(2.f, 1.3f); }
	else if (N == TEXT("MonkeyTailTip"))
	{
		FVector Last(0);
		for (int32 i = 1; i <= 22; ++i) { const float A = i / 22.f * 5.2f; const FVector Next(-FMath::Sin(A) * (20 - i * .36f) - i * .2f, 0, (1 - FMath::Cos(A)) * (20 - i * .36f)); M.SoftTube(Last, Next, 4.2f, 4.1f, i > 17 ? ApeDark : Ape); Last = Next; }
		M.Melt(1.4f, 1.25f);
	}
	else if (N == TEXT("MonkeyArm")) { M.SoftTube(FVector(0, 0, 1), FVector(0, 0, -28), 6.8f, 5.2f, Ape); M.Melt(2.f, 1.3f); }
	else if (N == TEXT("MonkeyHand"))
	{
		M.SoftTube(FVector(0), FVector(0, 0, -21), 5.2f, 4.6f, Ape); M.SoftBall(FVector(1, 0, -27), FVector(5, 5, 6.4f), Face); M.SoftTube(FVector(2, 0, -24), FVector(8, 0, -28), 2, 1.7f, Face);
		M.Melt(2.4f, 1.1f);
	}
	else if (N == TEXT("MonkeyThigh")) { M.SoftTube(FVector(0), FVector(0, 0, -24), 9, 6.4f, Ape); M.Melt(2.f, 1.3f); }
	else if (N == TEXT("MonkeyShin"))
	{
		M.SoftTube(FVector(0), FVector(0, 0, -20), 6.4f, 5, Ape); M.SoftBall(FVector(5, 0, -23.6f), FVector(10.5f, 5.6f, 3.6f), Face);
		M.Melt(3.f, 1.15f);
	}
	else return false;
	return true;
}

/** A big soft leaf that rises, then hangs over. Drawn on both sides. */
static void BigLeaf(FLowPoly& M, const FVector& Foot, float Yaw, float Long, float Wide, float Lift, FColor Color)
{
	const FRotator Turn(0, Yaw, 0);
	for (const float Face : {-1.f, 1.f})
		M.Sheet([&](float U, float V)
		{
			const float Side = (U * 2.f - 1.f), Half = Wide * FMath::Pow(FMath::Sin(PI * FMath::Clamp(FMath::Pow(V, .75f), .02f, .995f)), .8f);
			const FVector P(Long * (V * .75f + .1f * FMath::Sin(V * PI)), Side * Half, Lift * FMath::Sin(V * 2.3f) + FMath::Abs(Side) * Half * .3f + Face * .25f);
			return Foot + Turn.RotateVector(P);
		}, 6, 12, Foot + Turn.RotateVector(FVector(Long * .45f, 0, Lift * .7f - Face * 400.f)), [&](float U, float V)
		{
			const float Side = FMath::Abs(U * 2.f - 1.f);
			return Side < .1f ? FLowPoly::Shade(Color, .35f) : FLowPoly::Shade(Color, .12f * FMath::Sin(V * 40.f - Side * 5.f) - .1f + V * .16f);
		});
}

static bool Plants(const FString& N, FLowPoly& M)
{
	const int32 V = N.Len() ? FMath::Clamp(int32(N[N.Len() - 1]) - '0', 0, 9) : 0;
	FRandomStream R(V + 300 + N.Len() * 17);
	auto Around = [](float Yaw) { return FRotator(0, Yaw, 0).Vector(); };
	if (N.StartsWith(TEXT("Acacia")))
	{
		const FColor Bark(122, 92, 68), Leaf = V == 1 ? FColor(150, 148, 62) : V ? FColor(126, 138, 66) : FColor(138, 142, 58);
		const float Lean = 24.f + V * 14.f;
		M.Trunk({FVector4(0, 0, -60, 27), FVector4(Lean * .3f, 0, 110, 21), FVector4(Lean, 8, 240, 17), FVector4(Lean * 1.1f, 10, 330, 12)}, .6f, Bark, V + 3);
		const int32 Count = 5 + V % 2;
		for (int32 i = 0; i < Count; ++i)
		{
			const FVector D = Around(i * 360.f / Count + R.FRandRange(-14, 14)), Top = D * R.FRandRange(175, 235) + FVector(Lean, 0, 430 + R.FRandRange(-16, 26));
			M.Tube(FVector(Lean, 8, 225 + i * 14), D * 90 + FVector(Lean, 0, 350), 10, 7, 5, Bark);
			M.Tube(D * 90 + FVector(Lean, 0, 350), Top, 7, 3, 5, Bark);
			M.Crown(ELeaf::Oval, Top + FVector(0, 0, 34), FVector(165, 165, 42), 15, 118, FLowPoly::Shade(Leaf, R.FRandRange(-.08f, .08f)), V * 9 + i);
		}
		M.Crown(ELeaf::Oval, FVector(Lean, 0, 500), FVector(215, 215, 48), 30, 128, FLowPoly::Shade(Leaf, .1f), V * 9 + 8);
	}
	else if (N == TEXT("Baobab"))
	{
		const FColor Bark(168, 130, 100);
		M.Trunk({FVector4(0, 0, -80, 175), FVector4(0, 0, 90, 150), FVector4(6, 0, 330, 138), FVector4(0, 0, 560, 112), FVector4(0, 0, 700, 62)}, .4f, Bark, 5);
		for (int32 i = 0; i < 9; ++i)
		{
			const FVector D = Around(i * 40 + R.FRandRange(-9, 9)), Mid = D * 185 + FVector(0, 0, 760 + R.FRandRange(-40, 70)), End = D * 330 + FVector(0, 0, 880 + R.FRandRange(-60, 90));
			M.SoftTube(D * 40 + FVector(0, 0, 600), Mid, 40, 20, Bark); M.SoftTube(Mid, End, 20, 7, Bark);
			M.SoftTube(Mid, Mid + D.RotateAngleAxis(50, FVector::UpVector) * 100 + FVector(0, 0, 110), 14, 5, Bark);
			M.Crown(ELeaf::Oval, End + FVector(0, 0, 26), FVector(120, 120, 58), 13, 112, FLowPoly::Shade(FColor(132, 144, 66), R.FRandRange(-.08f, .1f)), i + 60);
			M.Crown(ELeaf::Oval, Mid + FVector(0, 0, 130), FVector(100, 100, 50), 9, 104, FColor(142, 150, 70), i + 80);
		}
		M.Melt(22.f, 13.f);
	}
	else if (N == TEXT("Mound"))   // built by termites
	{
		const FColor Earth(176, 98, 58);
		M.SoftTube(FVector(0, 0, -20), FVector(6, 4, 150), 58, 13, Earth); M.SoftTube(FVector(34, 10, -20), FVector(38, 16, 92), 34, 10, Earth);
		M.SoftTube(FVector(-30, -22, -20), FVector(-32, -30, 112), 32, 9, Earth); M.SoftTube(FVector(-6, 36, -20), FVector(-10, 42, 66), 30, 9, Earth);
		M.Melt(20.f, 5.f);
		for (int32 i = 0; i < M.Verts.Num(); ++i) M.Colors[i] = FLowPoly::Shade(M.Colors[i], .25f * FMath::PerlinNoise3D(M.Verts[i] / 21.f) + M.Verts[i].Z * .0007f - .04f);
		M.Solid(0, 16.f);
	}
	else if (N.StartsWith(TEXT("TallGrass")))
	{
		const FColor Base = V ? FColor(216, 184, 92) : FColor(200, 164, 74);
		for (int32 i = 0; i < 4; ++i)
		{
			FColor C = FLowPoly::Shade(Base, i * .06f - .1f);
			C.A = 235;
			const FVector Side = Around(i * 45 + 8 + V * 20);
			M.Card(ELeaf::Grass, FVector(0, 0, 74) + (Side ^ FVector::UpVector) * (i * 14 - 21), Side * 70, FVector(0, 0, 82), C, FVector(0, 0, -420));
		}
	}
	else if (N.StartsWith(TEXT("Cypress")))
	{
		const FColor Bark(104, 88, 70), Leaf = V == 1 ? FColor(112, 128, 66) : FColor(92, 114, 60);
		M.Trunk({FVector4(0, 0, -160, 66), FVector4(0, 0, 60, 46), FVector4(12, -4, 330, 27), FVector4(0, 6, 620, 19), FVector4(-6, 0, 900, 8)}, 1.1f, Bark, V + 6);
		for (int32 i = 0; i < 6; ++i)
		{
			const FVector D = Around(i * 60 + R.FRandRange(-16, 16));
			const float Z = 520 + (i % 3) * 120, Long = 230 - (i % 3) * 40;
			const FVector End = D * Long + FVector(0, 0, Z + 45);
			M.Tube(FVector(0, 0, Z - 40), End, 11, 3.5f, 5, Bark);
			M.Crown(ELeaf::Oval, End + FVector(0, 0, 30), FVector(135, 135, 66), 15, 122, FLowPoly::Shade(Leaf, R.FRandRange(-.1f, .1f)), V * 11 + i);
			for (int32 k = 0; k < 3; ++k)   // hanging moss
			{
				FColor C = FLowPoly::Shade(FColor(142, 150, 104), R.FRandRange(-.12f, .1f)); C.A = 210;
				const FVector At = D * Long * (.45f + k * .28f) + FVector(R.FRandRange(-25, 25), R.FRandRange(-25, 25), Z + 10);
				const float Down = R.FRandRange(75, 130);
				M.Card(ELeaf::Pine, At - FVector(0, 0, Down), Around(R.FRandRange(0, 180)) * 34, FVector(0, 0, -Down), C, At + FVector(0, 0, 80));
			}
		}
		M.Crown(ELeaf::Oval, FVector(0, 0, 900), FVector(160, 160, 95), 28, 130, FLowPoly::Shade(Leaf, .08f), V * 11 + 9);
	}
	else if (N.StartsWith(TEXT("Lily")))
	{
		M.Sheet([](float U, float V2) { const float A = .16f + U * (2 * PI - .32f), Rad = 46.f * V2 * (1.f + .04f * FMath::Sin(A * 7)); return FVector(FMath::Cos(A) * Rad, FMath::Sin(A) * Rad, 1.f + 3.2f * FMath::Pow(V2, 6.f)); }, 26, 5, FVector(-10, 0, -50),
			[](float U, float V2) { return FLowPoly::Shade(FColor(94, 138, 62), .1f * FMath::Cos(U * 2 * PI * 9) + .16f * V2 - .1f); });
		if (N.EndsWith(TEXT("Bloom")))
			for (int32 Ring = 0; Ring < 2; ++Ring) for (int32 i = 0; i < 7; ++i)
			{
				const FVector D = (Around(i * 51.4f + Ring * 25) + FVector(0, 0, .5f + Ring * .8f)).GetSafeNormal();
				M.Blob(FVector(8, 6, 6) + D * 9, FVector(10, 3.8f, 2.2f), Ring ? FColor(250, 206, 218) : FColor(238, 146, 178), 0.f, 0, D.Rotation());
			}
	}
	else if (N.StartsWith(TEXT("Kapok")))
	{
		// Six boughs, exactly 60 degrees apart, because monkeys sit on them.
		const FColor Bark(138, 112, 86), Leaf = V == 1 ? FColor(74, 128, 52) : V ? FColor(58, 112, 58) : FColor(88, 134, 48);
		M.Trunk({FVector4(0, 0, -70, 66), FVector4(4, 0, 150, 50), FVector4(8, -6, 440, 42), FVector4(0, 0, 760, 32), FVector4(-4, 6, 1080, 14)}, 1.05f, Bark, V + 9);
		for (int32 i = 0; i < 6; ++i)
		{
			const FVector D = Around(i * 60);
			M.Tube(D * 20 + FVector(0, 0, 440), D * 130 + FVector(0, 0, 520), 21, 16, 5, Bark);
			M.Tube(D * 130 + FVector(0, 0, 520), D * 310 + FVector(0, 0, 575), 16, 6, 5, Bark);
			M.Crown(ELeaf::Oval, D * 330 + FVector(0, 0, 640 + R.FRandRange(-20, 40)), FVector(150, 150, 92), 14, 165, FLowPoly::Shade(Leaf, R.FRandRange(-.1f, .08f)), V * 13 + i);
			M.Tube(FVector(0, 0, 760), D * 210 + FVector(0, 0, 930), 14, 5, 5, Bark);
			M.Crown(ELeaf::Oval, D * 235 + FVector(0, 0, 975), FVector(190, 190, 110), 15, 190, FLowPoly::Shade(Leaf, .04f + R.FRandRange(-.08f, .08f)), V * 13 + i + 20);
			const FVector Hang = D.RotateAngleAxis(R.FRandRange(-6, 6), FVector::UpVector) * R.FRandRange(215, 290);   // vines
			const float Low = R.FRandRange(150, 360);
			FVector Last = Hang + FVector(0, 0, 560);
			for (int32 k = 1; k <= 5; ++k) { const FVector Next = Hang + FVector(FMath::Sin(k * 1.9f + i) * 11, FMath::Cos(k * 1.6f + i) * 11, FMath::Lerp(560.f, Low, k / 5.f)); M.Tube(Last, Next, 2.6f, 2.4f, 3, FColor(92, 116, 58)); Last = Next; }
			FColor C = FLowPoly::Shade(Leaf, .1f); C.A = 120;
			for (int32 k = 0; k < 2; ++k) M.Card(ELeaf::Oval, Hang + FVector(0, 0, FMath::Lerp(500.f, Low + 20.f, k * .9f)), Around(k * 90 + i * 30) * 32, FVector(0, 0, 32), C, Hang + FVector(0, 0, 300));
		}
		M.Crown(ELeaf::Oval, FVector(0, 0, 1130), FVector(250, 250, 130), 38, 200, FLowPoly::Shade(Leaf, .14f), V * 13 + 40);
	}
	else if (N.StartsWith(TEXT("Palm")))
	{
		const FColor Bark(150, 118, 84), Leaf = V ? FColor(104, 152, 56) : FColor(82, 138, 60);
		const float Bend = V ? 130.f : 60.f;
		M.Trunk({FVector4(0, 0, -50, 24), FVector4(Bend * .12f, 0, 160, 17), FVector4(Bend * .5f, 0, 380, 14), FVector4(Bend, 0, 590, 13)}, .5f, Bark, V + 12);
		const FVector Top(Bend, 0, 592);
		for (int32 i = 0; i < 13; ++i)
		{
			const float Tilt = i % 3 == 0 ? 24.f : i % 3 == 1 ? -8.f : -34.f, Long = R.FRandRange(215, 260);
			const FVector D = FRotator(Tilt, i * 137.5f, 0).Vector(), Side = FRotator(0, i * 137.5f + 90, R.FRandRange(-14, 14)).Vector();
			FColor C = FLowPoly::Shade(Leaf, Tilt * .006f + R.FRandRange(-.07f, .07f)); C.A = 190;
			const FVector Knee = Top + D * Long * .55f, Down = (D + FVector(0, 0, -.55f)).GetSafeNormal();
			M.Card(ELeaf::Pine, Top + D * Long * .42f, Side * 52, D * Long * .46f, C, Top - FVector(0, 0, 120));
			M.Card(ELeaf::Pine, Knee + Down * Long * .3f, Side * 46, Down * Long * .36f, FLowPoly::Shade(C, -.05f), Top - FVector(0, 0, 120));
		}
		for (int32 i = 0; i < 4; ++i) M.Blob(Top + Around(i * 90) * 17 - FVector(0, 0, 12), FVector(11, 11, 12), FColor(118, 78, 46));
	}
	else if (N.StartsWith(TEXT("Banana")))
	{
		const FColor Leaf = V ? FColor(86, 148, 58) : FColor(110, 160, 54);
		M.Tube(FVector(0, 0, -8), FVector(0, 0, 60), 11, 7, 6, FColor(126, 140, 72));
		for (int32 i = 0; i < 9; ++i) BigLeaf(M, FVector(0, 0, 34 + (i % 3) * 14), i * 137.5f + R.FRandRange(-10, 10), 165 - (i % 3) * 24, 33, 88 + (i % 3) * 42, FLowPoly::Shade(Leaf, R.FRandRange(-.12f, .1f)));
	}
	else if (N.StartsWith(TEXT("Flower")))
	{
		const FColor Petal = V ? FColor(250, 176, 50) : FColor(232, 62, 88);
		for (int32 k = 0; k < 3; ++k)
		{
			const FVector Foot = Around(k * 120 + 20) * 15, Top = Foot * 1.7f + FVector(0, 0, 34 + k * 9);
			M.Tube(Foot * .3f, Top, 1.5f, 1.2f, 4, FColor(84, 128, 54));
			for (int32 i = 0; i < 6; ++i) { const FVector D = (Around(i * 60 + k * 20) + FVector(0, 0, .35f)).GetSafeNormal(); M.Blob(Top + D * 7, FVector(7.5f, 4.4f, 1.8f), FLowPoly::Shade(Petal, (i % 2) * .1f), 0.f, 0, D.Rotation()); }
			M.Blob(Top + FVector(0, 0, 2), FVector(3.6f), FColor(255, 224, 110));
			BigLeaf(M, Foot * .2f, k * 120 + 70, 34, 8, 14, FColor(84, 134, 56));
		}
	}
	else return false;
	return true;
}

static bool Things(const FString& N, FLowPoly& M, FName& Mat)
{
	if (N == TEXT("Fish"))   // points along X
	{
		const FColor Scales(104, 158, 184), Silver(224, 232, 232);
		M.SoftBall(FVector(2, 0, 0), FVector(21, 5, 8.4f), Scales); M.SoftTube(FVector(-14, 0, 0), FVector(-22, 0, 0), 4, 2.4f, Scales);
		M.SoftBall(FVector(-27, 0, 5), FVector(8, 1.6f, 3.4f), Scales, FVector(-1, 0, .8f)); M.SoftBall(FVector(-27, 0, -5), FVector(8, 1.6f, 3.4f), Scales, FVector(-1, 0, -.8f));
		M.SoftBall(FVector(-1, 0, 8), FVector(8, 1.3f, 4), Scales, FVector(-1, 0, .35f));
		M.SoftBall(FVector(3, 0, -7), FVector(22, 7, 6), Silver); M.AsPaint();
		M.Melt(2.6f, .85f);
		for (int32 S = -1; S <= 1; S += 2) { M.Blob(FVector(15, S * 3.6f, 1.8f), FVector(2.5f, 1.2f, 2.5f), White); M.Blob(FVector(15.4f, S * 4.6f, 1.8f), FVector(1.3f, .6f, 1.3f), Black); }
	}
	else if (N == TEXT("Poop"))   // a neat cartoon swirl
	{
		const FColor C(122, 74, 40);
		FVector Last(11, 0, -8);
		for (int32 i = 1; i <= 42; ++i)
		{
			const float T = i / 42.f, A = T * 3.1f * 2 * PI, Rad = 11.f * (1.f - T);
			const FVector Next(FMath::Cos(A) * Rad, FMath::Sin(A) * Rad, -8 + 21 * T);
			M.SoftTube(Last, Next, 6.6f - 5.2f * T, 6.4f - 5.2f * T, C);
			Last = Next;
		}
		M.Melt(1.2f, 1.f);
	}
	// ---- Food for each map's animal
	else if (N == TEXT("Food0"))   // apple
	{
		const FColor Red(214, 52, 38), Leaf(98, 158, 52);
		M.SoftBall(FVector(-5, 0, 0), FVector(15, 17, 16), Red); M.SoftBall(FVector(5, 0, 0), FVector(15, 17, 16), Red);
		M.SoftBall(FVector(8, 0, 6), FVector(11, 11, 8), FColor(238, 142, 60)); M.AsPaint();
		M.Melt(5.f, 1.3f);
		M.Tube(FVector(0, 0, 13), FVector(3, 0, 25), 1.6f, 1.2f, 6, FColor(92, 58, 38));
		M.Blob(FVector(3, 8, 22), FVector(4, 9, 1.6f), Leaf);
	}
	else if (N == TEXT("Food1"))   // a slice of melon
	{
		for (int32 i = 0; i < 9; ++i)
		{
			const float A0 = PI * i / 9.f, A1 = PI * (i + 1) / 9.f;
			auto At = [](float A, float R, float Y) { return FVector(FMath::Cos(A) * R, Y, 12 - FMath::Sin(A) * R); };
			for (int32 S = -1; S <= 1; S += 2) M.Quad(FVector(0, S * 5, 12), At(A0, 23, S * 5), At(A1, 23, S * 5), FVector(0, S * 5, 12), FVector(0, 0, 4), FColor(232, 66, 58));
			for (int32 S = -1; S <= 1; S += 2) M.Quad(At(A0, 23, S * 5), At(A0, 28, S * 5), At(A1, 28, S * 5), At(A1, 23, S * 5), FVector(0, 0, 4), FColor(214, 232, 176));
			M.Quad(At(A0, 28, -5), At(A0, 28, 5), At(A1, 28, 5), At(A1, 28, -5), FVector(0, 0, 4), FColor(66, 134, 56));
		}
		M.Quad(FVector(-28, -5, 12), FVector(28, -5, 12), FVector(28, 5, 12), FVector(-28, 5, 12), FVector(0, 0, 0), FColor(232, 66, 58));
		for (int32 i = 0; i < 6; ++i) for (int32 S = -1; S <= 1; S += 2) { const float A = PI * (i + 1) / 7.f, R = i % 2 ? 11.f : 17.f; M.Blob(FVector(FMath::Cos(A) * R, S * 5, 12 - FMath::Sin(A) * R), FVector(1.5f, 1.1f, 2.6f), Black); }
	}
	else if (N == TEXT("Food2"))   // carrot
	{
		M.SoftTube(FVector(-16, 0, -14), FVector(10, 0, 9), 2.f, 9.f, FColor(240, 126, 34));
		M.Melt(1.f, 1.2f);
		for (int32 i = 0; i < 3; ++i) M.Tube(FVector(14, 0, 13), FVector(24 + i * 3, (i - 1) * 9, 26 - i * 2), 2.4f, 1.f, 6, FColor(92, 160, 58));
	}
	else if (N == TEXT("Food4"))   // bananas
	{
		const FColor Yellow(250, 206, 52);
		for (int32 b = -1; b <= 1; ++b)
			for (int32 i = 0; i < 6; ++i)
			{
				auto At = [&](int32 k) { const float A = k / 6.f * 1.9f - .3f; return FVector(FMath::Cos(A) * 24 - 10, b * (3 + k * 1.8f), FMath::Sin(A) * -24 + 14); };
				M.SoftTube(At(i), At(i + 1), 5.2f - FMath::Abs(i - 2.5f) * .7f, 5.2f - FMath::Abs(i - 1.5f) * .7f, Yellow);
			}
		M.Melt(1.2f, 1.2f);
		M.Tube(FVector(12, 0, 20), FVector(13, 0, 29), 5, 3, 7, FColor(126, 82, 52));
	}
	else if (N == TEXT("Pot"))   // big enough for a deer, with soup and vegetables
	{
		const FColor Iron(70, 74, 84), Rim(98, 104, 116), Soup(226, 146, 58);
		auto Wall = [](float U, float V) { const float A = U * 2 * PI, R = 58 + 46 * FMath::Sin(FMath::Min(1.f, V * 1.25f) * PI * .5f) - 8 * FMath::Max(0.f, V - .8f) * 5; return FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 46 + 88 * V); };
		M.Sheet(Wall, 36, 14, FVector(0, 0, 90), [&](float, float V) { return V > .93f ? Rim : FLowPoly::Shade(Iron, .85f + .3f * V); });
		M.Sheet([&](float U, float V) { const FVector P = Wall(U, 1.f); return FVector(P.X * V, P.Y * V, 126 + 1.6f * FMath::Sin(V * 19 + U * 12)); }, 30, 6, FVector(0, 0, 0), [&](float, float V) { return FLowPoly::Shade(Soup, .92f + .12f * V); });
		for (int32 i = 0; i < 30; ++i) { const float A = i * PI / 15, B = (i + 1) * PI / 15; M.Tube(FVector(FMath::Cos(A) * 97, FMath::Sin(A) * 97, 135), FVector(FMath::Cos(B) * 97, FMath::Sin(B) * 97, 135), 6, 6, 8, Rim); }
		for (int32 S = -1; S <= 1; S += 2) for (int32 i = 0; i < 6; ++i) { const float A = PI * i / 6, B = PI * (i + 1) / 6; M.Tube(FVector(S * (100 + FMath::Sin(A) * 20), FMath::Cos(A) * 20, 118), FVector(S * (100 + FMath::Sin(B) * 20), FMath::Cos(B) * 20, 118), 4, 4, 7, Rim); }
		for (int32 i = 0; i < 9; ++i)
		{
			const FVector P = FRotator(0, i * 137.5f, 0).Vector() * (38 + (i * 23) % 46) + FVector(0, 0, 128);
			if (i % 3 == 0) M.Tube(P, P + FVector(5, 9, 15), 7, 2, 9, FColor(240, 126, 34)); else M.Blob(P, FVector(7 + i % 3 * 2), i % 3 == 1 ? FColor(250, 196, 104) : FColor(116, 174, 72));
		}
		for (int32 i = 0; i < 3; ++i) M.Tube(FRotator(0, i * 120.f, 0).Vector() * 52, FRotator(0, i * 120.f, 0).Vector() * 56 + FVector(0, 0, 52), 6, 7, 7, Iron);
		M.Solid(0, 14.f);
	}
	else if (N == TEXT("Lunch"))   // a picnic basket with a checked cloth, bread and a sausage
	{
		const FColor Straw(196, 142, 74), Dark(150, 100, 50);
		for (int32 i = 0; i < 5; ++i) M.Box(FVector(0, 0, 4 + i * 6), FVector(31 + i * .8f, 21 + i * .8f, 2.9f), i % 2 ? Dark : Straw);
		for (int32 x = -4; x <= 4; ++x) for (int32 y = -3; y <= 3; ++y) M.Box(FVector(x * 7.6f, y * 7.2f, 31 + ((x * 5 + y * 3) & 1)), FVector(3.8f, 3.6f, 1.6f), (x + y) & 1 ? FColor(214, 44, 40) : FColor(250, 244, 232));
		M.Blob(FVector(-11, 5, 39), FVector(19, 10, 9), FColor(218, 150, 72));
		for (int32 i = -1; i <= 1; ++i) M.Blob(FVector(-11 + i * 9, 5, 46.5f), FVector(2, 6, 1.6f), FColor(246, 206, 140));
		M.Tube(FVector(4, -11, 37), FVector(28, -4, 41), 5, 5, 9, FColor(182, 62, 44));
		M.Blob(FVector(17, 11, 39), FVector(8, 8, 8), FColor(214, 52, 38));
		for (int32 i = 0; i < 9; ++i) { const float A = PI * i / 9, B = PI * (i + 1) / 9; M.Tube(FVector(0, FMath::Cos(A) * 24, 28 + FMath::Sin(A) * 38), FVector(0, FMath::Cos(B) * 24, 28 + FMath::Sin(B) * 38), 2.7f, 2.7f, 6, Dark); }
	}
	else if (N == TEXT("Podium"))
	{
		const float High[] = {105, 70, 40}, At[] = {0, -260, 260};
		const FColor Colours[] = {FColor(250, 190, 48), FColor(206, 214, 226), FColor(206, 128, 66)};
		for (int32 i = 0; i < 3; ++i)
		{
			M.Box(FVector(At[i], 0, High[i] * .5f - 3), FVector(122, 104, High[i] * .5f - 3), FLowPoly::Shade(FColor(158, 108, 62), i * .05f));
			M.Box(FVector(At[i], 0, High[i] - 5), FVector(128, 110, 5), Colours[i]);
		}
	}
	else if (N.StartsWith(TEXT("Paper")))
	{
		const FColor Colours[] = {FColor(240, 70, 60), FColor(250, 196, 50), FColor(80, 186, 96), FColor(84, 150, 236)};
		M.Box(FVector(0), FVector(6, 4, .4f), Colours[FCString::Atoi(*N.RightChop(5)) % 4]);
	}
	else if (N == TEXT("IceBlock"))   // one metre each way, standing on the ground, with cut corners
	{
		Mat = "M_Ice";
		const FColor Clear(255, 255, 255);
		FRandomStream R(12);
		const int32 Sides = 10;
		auto Ring = [&](int32 i, float Z, float Size)
		{
			const float A = (i % Sides + .5f) * 2 * PI / Sides, C = FMath::Cos(A), S1 = FMath::Sin(A), Square = FMath::Min(1.f / FMath::Max(FMath::Abs(C), FMath::Abs(S1)), 1.22f) * 50.f;
			FRandomStream Own((i % Sides) * 31 + int32(Z));
			return FVector(C, S1, 0) * Square * Size * Own.FRandRange(.96f, 1.05f) + FVector(0, 0, Z + (Z > 1.f ? Own.FRandRange(-3.f, 3.f) : 0.f));
		};
		const float Zs[] = {0, 34, 70, 92, 103}, Sizes[] = {1.07f, 1.04f, 1.f, .93f, .7f};
		for (int32 k = 0; k < 4; ++k) for (int32 i = 0; i < Sides; ++i) M.Quad(Ring(i, Zs[k], Sizes[k]), Ring(i + 1, Zs[k], Sizes[k]), Ring(i + 1, Zs[k + 1], Sizes[k + 1]), Ring(i, Zs[k + 1], Sizes[k + 1]), FVector(0, 0, 45), Clear);
		for (int32 i = 0; i < Sides; ++i) M.Tri(Ring(i, Zs[4], Sizes[4]), Ring(i + 1, Zs[4], Sizes[4]), FVector(0, 0, 105), FVector(0, 0, 45), Clear);
	}
	else if (N == TEXT("Steam"))
	{
		Mat = "M_Steam";
		const FColor Clear(255, 255, 255);
		M.SoftBall(FVector(0), FVector(62, 62, 56), Clear);
		for (int32 i = 0; i < 7; ++i) M.SoftBall(FRotator(-30 + (i % 3) * 34, i * 137.5f, 0).Vector() * 44, FVector(30 + i % 3 * 7), Clear);
		M.Melt(9.f, 8.f);
	}
	else if (N == TEXT("Stage"))   // for the puppet show: boards, a red curtain and two painted trees
	{
		for (int32 i = 0; i < 13; ++i) M.Box(FVector(0, -330 + i * 60, -10), FVector(1500, 29.2f, 10), FLowPoly::Shade(FColor(158, 108, 62), .9f + (i * 37 % 20) * .01f));
		M.Sheet([](float U, float V) { const float X = -1500 + 3000 * U; return FVector(X, -330 + 26 * FMath::Sin(X * .045f) + 7 * FMath::Sin(X * .019f), 900 * V - 5); }, 420, 2, FVector(0, -3000, 300), [](float U, float V) { return FLowPoly::Shade(FColor(150, 26, 30), .78f + .22f * FMath::Sin((-1500 + 3000 * U) * .045f) + .1f * V); });
		for (int32 S = -1; S <= 1; S += 2)
		{
			const FVector At(S * 330 + 30, -240, 0);
			M.Box(At + FVector(0, 0, 90), FVector(17, 4, 90), FColor(120, 82, 52));
			for (int32 i = 0; i < 3; ++i) M.Blob(At + FVector((i - 1) * 62, 3, 210 + (i == 1 ? 62 : 0)), FVector(72, 7, 66), S < 0 ? FColor(226, 128, 46) : FColor(120, 168, 60));
		}
	}
	else if (N == TEXT("Puff"))   // one round piece of a cartoon cloud
	{
		const FColor Grey(206, 204, 214);
		M.SoftBall(FVector(0), FVector(105, 105, 92), Grey);
		for (int32 i = 0; i < 9; ++i) { const FVector Way = FRotator(-35 + (i % 3) * 38, i * 137.5f, 0).Vector(); M.SoftBall(Way * 74, FVector(48 + i % 3 * 9), FLowPoly::Shade(Grey, i % 2 ? 1.04f : .95f)); }
		M.Melt(9.f, 9.f);
	}
	else if (N == TEXT("RainDrops"))   // moved by M_Snow, like the snowflakes
	{
		Mat = "M_Snow";
		FRandomStream R(9);
		for (int32 i = 0; i < 1900; ++i)
		{
			const FColor Place(R.RandRange(0, 255), R.RandRange(0, 255), R.RandRange(0, 255));
			const FVector C = FVector(Place.R, Place.G, Place.B) / 255.f * 1800.f - 900.f, Side = FRotator(0, R.FRandRange(0, 360), 0).Vector() * .55f, Up(4.f, 2.f, R.FRandRange(18.f, 34.f));
			for (int32 k = 0; k < 2; ++k)
				M.Smooth({C - Side - Up, C + Side + Up, k ? C - Side + Up : C + Side - Up}, {FVector::UpVector, FVector::UpVector, FVector::UpVector}, {Place, Place, Place});
		}
	}
	else if (N == TEXT("Splat"))
	{
		const FColor C(110, 66, 36);
		M.SoftBall(FVector(0), FVector(24, 24, 4.5f), C);
		for (int32 i = 0; i < 9; ++i) { const FVector D = FRotator(0, i * 40 + (i % 3) * 9, 0).Vector() * (24 + (i * 7) % 15); M.SoftBall(D, FVector(7 + i % 4, 7 + i % 3, 3.4f), C); if (i % 2) M.SoftBall(D * 1.45f, FVector(3.8f, 3.8f, 2.4f), C); }
		M.Melt(8.f, 1.7f);
	}
	else if (N == TEXT("Bubbles"))
	{
		for (int32 i = 0; i < 11; ++i) { const FVector D = FRotator(0, i * 137.5f, 0).Vector() * (5.f * FMath::Sqrt(float(i)) + 2); M.Blob(D, FVector(3.5f + i * 5 % 4), FColor(196, 222, 214, 30)); }
		M.Sheet([](float U, float V) { const float A = U * 2 * PI, Rad = 30 + 6 * V; return FVector(FMath::Cos(A) * Rad, FMath::Sin(A) * Rad, -.6f + 1.6f * FMath::Sin(V * PI)); }, 28, 3, FVector(0, 0, -60), [](float, float) { return FColor(160, 190, 176, 40); });
	}
	else if (N == TEXT("SnowFlakes"))
	{
		// Every flake's colour holds the place of its middle, which M_Snow uses to blow it around whole.
		Mat = "M_Snow";
		FRandomStream R(8);
		for (int32 i = 0; i < 1500; ++i)
		{
			const FColor Place(R.RandRange(0, 255), R.RandRange(0, 255), R.RandRange(0, 255));
			const FVector C = FVector(Place.R, Place.G, Place.B) / 255.f * 1800.f - 900.f, Facing = R.GetUnitVector();
			FVector U, V;
			Facing.FindBestAxisVectors(U, V);
			const float Half = R.FRandRange(.9f, 2.1f);
			for (int32 k = 0; k < 6; ++k)
				M.Smooth({C, C + (U * FMath::Cos(k * PI / 3) + V * FMath::Sin(k * PI / 3)) * Half, C + (U * FMath::Cos((k + 1) * PI / 3) + V * FMath::Sin((k + 1) * PI / 3)) * Half}, {Facing, Facing, Facing}, {Place, Place, Place});
		}
	}
	// ---- Tracks
	else if (N == TEXT("Rooprint")) for (int32 S = -1; S <= 1; S += 2) { M.Tube(FVector(-20, S * 13, 1.5f), FVector(16, S * 13, 1.5f), 3.4f, 4.4f, 5, FColor(118, 72, 42)); M.Tube(FVector(14, S * 13, 1.5f), FVector(26, S * 13, 1.5f), 2.6f, .8f, 5, FColor(118, 72, 42)); }
	else if (N == TEXT("Snowprint")) for (int32 S = -1; S <= 1; S += 2) M.Tube(FVector(-6, S * 5, 1.5f), FVector(7, S * 3.8f, 1.5f), 3.8f, 1.8f, 5, FColor(158, 176, 206));
	else if (N == TEXT("Pawprint"))
	{
		const FColor C(48, 36, 26);
		M.Blob(FVector(-3, 0, 1.2f), FVector(6, 7, 1.6f), C);
		for (int32 i = 0; i < 4; ++i) M.Blob(FVector(7 - FMath::Abs(i - 1.5f) * 2, (i - 1.5f) * 4.8f, 1.2f), FVector(2.8f, 2, 1.4f), C);
	}
	else return false;
	if (N.EndsWith(TEXT("print"))) for (FVector& P : M.Verts) P.Z = P.Z * .3f + .8f;   // pressed flat
	return true;
}

bool BuildRuinsMesh(const FString& N, FLowPoly& M, FName& Material);
bool BuildBurrowMesh(const FString& N, FLowPoly& M, FName& Material);
bool BuildBeastMesh(const FString& N, FLowPoly& M);
bool BuildStageMesh(const FString& N, FLowPoly& M, FName& Material);
bool BuildArmsMesh(const FString& N, FLowPoly& M);
bool BuildWildMesh(const FString& N, FLowPoly& M, FName& Material) { if (N.StartsWith(TEXT("Spark"))) Material = "M_Glow"; return BuildArmsMesh(N, M) || BuildStageMesh(N, M, Material) || BuildBeastMesh(N, M) || BuildRuinsMesh(N, M, Material) || BuildBurrowMesh(N, M, Material) || Animal(N, M) || Plants(N, M) || Things(N, M, Material); }
