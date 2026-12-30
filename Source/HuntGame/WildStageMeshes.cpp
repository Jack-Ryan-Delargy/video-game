// Props for the puppet shows that hunters watch while the animals hide.
#include "LowPoly.h"

bool BuildStageMesh(const FString& N, FLowPoly& M, FName& Mat)
{
	const FColor Card(196, 150, 98), CardDark(150, 108, 66), Gold(226, 172, 58), Wood(150, 104, 62), WoodDark(98, 66, 40), StageWhite(246, 242, 234), Dark(30, 24, 26);
	const FColor Skin(228, 176, 138), Hair(110, 66, 38), Hat(112, 84, 54), Orange(236, 112, 34);
	if (N == TEXT("Drape"))   // half of the curtain that closes between two shows
	{
		M.Sheet([](float U, float V) { const float X = -330 + 660 * U; return FVector(X, 15 * FMath::Sin(X * .075f) + 5 * FMath::Sin(X * .031f), 700 * V - 20); }, 150, 24, FVector(0, -3000, 300),
			[](float U, float V) { return V > .1f ? FLowPoly::Shade(FColor(158, 28, 36), -.14f + .16f * FMath::Sin((-330 + 660 * U) * .075f)) : FColor(222, 170, 60); });
	}
	else if (N == TEXT("HunterHeadBare"))   // what the hat hides
	{
		M.SoftTube(FVector(0, 0, -8), FVector(0, 0, 6), 7, 7, Skin);
		M.SoftBall(FVector(1, 0, 14), FVector(14.5f, 13.5f, 16), Skin); M.SoftBall(FVector(-1, 0, 22), FVector(13.5f, 13, 11), Skin);
		M.SoftBall(FVector(4, 0, 4.5f), FVector(13, 13, 10.5f), Hair);
		M.SoftBall(FVector(-7, 0, 13), FVector(10.5f, 14.8f, 8), Hair);
		for (int32 S = -1; S <= 1; S += 2) M.SoftBall(FVector(0, S * 14, 14), FVector(3.5f, 2.5f, 4.5f), Skin);
		M.Melt(3.f, 1.1f);
		M.Blob(FVector(16, 0, 13), FVector(4.6f, 4, 4), FLowPoly::Shade(Skin, -.08f));
		for (int32 S = -1; S <= 1; S += 2)
		{
			M.Blob(FVector(13.4f, S * 5.6f, 18), FVector(2.2f, 2.2f, 3.1f), Dark); M.Blob(FVector(15.4f, S * 5.2f, 19.2f), FVector(.7f), StageWhite);
			M.Blob(FVector(15.6f, S * 3.6f, 8.6f), FVector(2.4f, 5, 2.4f), Hair, 0.f, 0, FRotator(0, 0, S * -14));
		}
		for (int32 i = -1; i <= 1; ++i) M.Tube(FVector(0, i * 1.5f, 32), FVector(i * 3, i * 6, 42), .7f, .3f, 5, Hair);   // the last three hairs
	}
	else if (N == TEXT("HunterHat"))
	{
		M.SoftBall(FVector(0, 0, 0), FVector(25, 23, 2.4f), FLowPoly::Shade(Hat, -.1f)); M.SoftBall(FVector(0, 0, 5), FVector(15, 14, 14), Hat);
		M.SoftBall(FVector(0, 0, 4), FVector(40, 40, 2.4f), Orange); M.AsPaint();
		M.Melt(3.f, 1.1f);
	}
	else if (N == TEXT("CardTree"))   // cut out of cardboard, strong enough for a deer
	{
		M.Box(FVector(0, 0, 80), FVector(20, 5, 80), FColor(120, 82, 52)); M.Box(FVector(0, 0, 3), FVector(60, 26, 3), CardDark);
		const FVector At[] = {FVector(-78, 0, 158), FVector(78, 0, 158), FVector(0, 0, 176)};
		for (int32 i = 0; i < 3; ++i) { M.Blob(At[i] - FVector(0, 5, 0), FVector(78, 5, 50), CardDark); M.Blob(At[i] + FVector(0, 4, 0), FVector(74, 6, 46), i == 2 ? FColor(134, 176, 62) : FColor(112, 158, 56)); }
	}
	else if (N == TEXT("CardCliff"))   // from -520 to 0, with its top at 150
	{
		M.Box(FVector(-260, 0, 75), FVector(260, 70, 74), FColor(128, 126, 138)); M.Box(FVector(-260, 0, 151), FVector(264, 74, 4), StageWhite);
		for (int32 i = 0; i < 13; ++i) M.Box(FVector(-500 + i * 40, 71, 138 - (i * 23 % 3) * 9), FVector(15, 5, 14 + (i * 23 % 3) * 9), StageWhite);
		for (int32 i = 0; i < 9; ++i) M.Box(FVector(-485 + i * 57, 71, 30 + (i * 31 % 5) * 13), FVector(20, 2, 7), i % 2 ? FColor(104, 102, 116) : FColor(152, 150, 160), FRotator((i * 47 % 40) - 20, 0, 0));
		for (int32 i = 0; i < 6; ++i) M.Box(FVector(1, -58 + i * 23, 75), FVector(2, 7, 72), CardDark);   // the side shows that it is a box
	}
	else if (N == TEXT("MirrorFrame"))   // without any glass
	{
		for (int32 S = -1; S <= 1; S += 2) { M.Tube(FVector(0, S * 66, 0), FVector(0, S * 66, 216), 7, 7, 10, Gold); M.Blob(FVector(0, S * 66, 222), FVector(12), FLowPoly::Shade(Gold, .1f)); M.Box(FVector(0, S * 66, 4), FVector(34, 10, 4), FLowPoly::Shade(Gold, -.15f)); }
		M.Tube(FVector(0, -66, 214), FVector(0, 66, 214), 7, 7, 10, Gold); M.Tube(FVector(0, -66, 14), FVector(0, 66, 14), 5, 5, 10, Gold); M.Blob(FVector(0, 0, 228), FVector(9, 26, 18), FLowPoly::Shade(Gold, .1f));
	}
	else if (N == TEXT("DoorFrame"))   // a dark way out of the stage
	{
		M.Box(FVector(0, -4, 112), FVector(66, 2, 112), FColor(20, 14, 18));
		for (int32 S = -1; S <= 1; S += 2) M.Box(FVector(S * 72, 0, 118), FVector(9, 9, 118), Wood);
		M.Box(FVector(0, 0, 234), FVector(84, 11, 9), Wood);
	}
	else if (N == TEXT("DoorLeaf"))   // hangs on its left side
	{
		M.Box(FVector(63, 0, 111), FVector(62, 3, 110), FColor(74, 122, 148));
		for (int32 i = 0; i < 2; ++i) M.Box(FVector(63, 3, 62 + i * 100), FVector(42, 2, 38), FColor(98, 150, 174));
		M.Blob(FVector(114, 8, 108), FVector(6), Gold);
	}
	else if (N == TEXT("SnowBall"))
	{
		M.SoftBall(FVector(0), FVector(56), StageWhite);
		for (int32 i = 0; i < 26; ++i) { const float Z = 1.f - 2.f * (i + .5f) / 26, A = i * 2.4f, R = FMath::Sqrt(1 - Z * Z); M.SoftBall(FVector(R * FMath::Cos(A), R * FMath::Sin(A), Z) * 47, FVector(15 + i % 4 * 2), i % 3 ? StageWhite : FColor(214, 226, 240)); }
		M.Melt(7.f, 4.f);
	}
	else if (N == TEXT("Hammer"))   // its handle starts at the hands and points along X
	{
		M.Tube(FVector(-14, 0, 0), FVector(92, 0, 0), 3.6f, 3.6f, 10, Wood);
		M.Tube(FVector(98, 0, -36), FVector(98, 0, 36), 25, 25, 18, FColor(206, 58, 48));
		for (int32 S = -1; S <= 1; S += 2) M.Tube(FVector(98, 0, S * 30), FVector(98, 0, S * 40), 28, 28, 18, Gold);
	}
	else if (N == TEXT("OneBanana"))   // held like a gun
	{
		FVector Last(-24, 0, 6);
		for (int32 i = 1; i <= 7; ++i) { const float U = i / 7.f; const FVector P(-24 + 50 * U, 0, 6 - 13 * FMath::Sin(U * PI) + 5 * U); M.SoftTube(Last, P, 6.6f, 6.6f, FColor(250, 206, 52)); Last = P; }
		M.SoftTube(Last, Last + FVector(8, 0, 5), 3.4f, 2.6f, FColor(140, 104, 48)); M.SoftBall(FVector(-27, 0, 8), FVector(4), FColor(110, 80, 40));
		M.Melt(3.f, 1.2f);
	}
	else if (N == TEXT("Marshmallow"))   // on a stick that points along X
	{
		M.Tube(FVector(0), FVector(150, 0, 0), 2.2f, 1.6f, 7, WoodDark);
		M.SoftTube(FVector(142, 0, 0), FVector(158, 0, 0), 12, 12, StageWhite); M.Melt(1.f, 1.4f);
	}
	else if (N == TEXT("Puddle"))
	{
		M.Tube(FVector(0, 0, -4), FVector(0, 0, 2), 96, 96, 36, FColor(196, 178, 130)); M.Tube(FVector(0, 0, -4), FVector(0, 0, 3.5f), 86, 86, 36, FColor(64, 138, 176));
		for (int32 i = 0; i < 4; ++i) M.Box(FVector(-44 + i * 27, (i * 37 % 60) - 30, 3.8f), FVector(15, 2, .6f), FColor(150, 206, 226));
	}
	else if (N == TEXT("Rod"))   // 190 long, along X
	{
		M.Tube(FVector(-24, 0, 0), FVector(30, 0, 0), 3.6f, 3, 9, WoodDark); M.Tube(FVector(30, 0, 0), FVector(190, 0, 0), 2.4f, 1, 8, Wood); M.Blob(FVector(14, 0, -8), FVector(7), FColor(120, 124, 132));
	}
	else if (N == TEXT("Line")) M.Tube(FVector(0), FVector(0, 0, -100), .9f, .9f, 5, StageWhite);   // hangs down
	else if (N == TEXT("WaveBoard"))   // painted waves, cut out
	{
		for (int32 i = -9; i <= 9; ++i) { M.Blob(FVector(i * 90, 0, 26), FVector(58, 4, 34), FColor(66, 142, 182)); M.Blob(FVector(i * 90, 2, 56), FVector(30, 5, 6), StageWhite); }
		M.Box(FVector(0, 0, 13), FVector(870, 4, 14), FColor(66, 142, 182));
	}
	else if (N == TEXT("Cake") || N == TEXT("CakeBurnt"))
	{
		const bool bBurnt = N.EndsWith(TEXT("Burnt"));
		const FColor Sponge = bBurnt ? FColor(44, 38, 38) : FColor(244, 178, 196), Cream = bBurnt ? FColor(66, 58, 58) : StageWhite;
		M.Tube(FVector(0, 0, 0), FVector(0, 0, 3), 42, 42, 28, FColor(200, 206, 214));
		M.Tube(FVector(0, 0, 3), FVector(0, 0, bBurnt ? 16 : 24), 34, bBurnt ? 28 : 34, 26, Sponge); if (!bBurnt) M.Tube(FVector(0, 0, 24), FVector(0, 0, 42), 22, 22, 24, Sponge);
		for (int32 i = 0; i < 14; ++i) { const float A = i * 2 * PI / 14; M.Blob(FVector(FMath::Cos(A) * 32, FMath::Sin(A) * 32, bBurnt ? 14 : 24), FVector(7, 7, 5), Cream, bBurnt ? .3f : 0.f, i); }
		if (!bBurnt) for (int32 i = 0; i < 5; ++i) { const float A = i * 2 * PI / 5; M.Tube(FVector(FMath::Cos(A) * 14, FMath::Sin(A) * 14, 42), FVector(FMath::Cos(A) * 14, FMath::Sin(A) * 14, 58), 2, 2, 7, i % 2 ? FColor(80, 160, 220) : Gold); }
	}
	else return false;
	return true;
}
