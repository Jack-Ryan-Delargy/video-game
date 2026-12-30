#include "HuntLooks.h"
#include "HuntPrefs.h"
#include "LowPoly.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

using namespace HuntLooks;

const FOutfit& HuntLooks::Outfit(int32 Index)
{
	static const FColor Brown(110, 66, 38), Leather(104, 76, 56), White(246, 242, 234), Skin(228, 176, 138);
	//                 name                 hat            print              coat                 yoke, sleeves       band                 pants                boots             hair                 robe on the volcano
	static const FOutfit All[Outfits] = {
		{TEXT("Ranger"), EHat::Ranger, EPrint::None, FColor(236, 112, 34), FColor(86, 92, 56), FColor(240, 226, 120), FColor(66, 78, 100), Leather, Brown, FColor(56, 76, 172), true, false, true},
		{TEXT("Lumberjack"), EHat::Beanie, EPrint::Plaid, FColor(196, 36, 30), FColor(196, 36, 30), FColor(70, 44, 30), FColor(52, 62, 92), FColor(150, 98, 48), FColor(170, 78, 28), FColor(150, 34, 34), false, false, true},
		{TEXT("Explorer"), EHat::Pith, EPrint::Buttons, FColor(206, 180, 128), FColor(188, 160, 108), FColor(120, 78, 44), FColor(176, 146, 96), FColor(112, 72, 42), FColor(206, 198, 186), FColor(176, 142, 78), true, true, false},
		{TEXT("Chef"), EHat::Chef, EPrint::Buttons, White, White, FColor(206, 40, 36), FColor(58, 60, 68), FColor(34, 32, 36), FColor(48, 34, 28), FColor(214, 212, 206), false, false, false},
		{TEXT("Pool party"), EHat::Swim, EPrint::Stripes, FColor(226, 52, 60), Skin, FColor(255, 206, 40), FColor(226, 52, 60), Skin, FColor(96, 58, 34), FColor(36, 156, 170), false, true, false},
		{TEXT("Pirate"), EHat::Tricorn, EPrint::Stripes, FColor(40, 52, 88), FColor(120, 26, 32), FColor(222, 170, 60), FColor(74, 50, 40), FColor(36, 30, 30), FColor(40, 30, 28), FColor(70, 26, 40), false, false, true},
		{TEXT("Bucket knight"), EHat::Bucket, EPrint::None, FColor(150, 158, 170), FColor(120, 128, 142), FColor(196, 44, 40), FColor(88, 94, 106), FColor(110, 116, 128), Brown, FColor(98, 106, 122), false, false, false},
		{TEXT("Banana"), EHat::Banana, EPrint::None, FColor(255, 214, 44), FColor(255, 214, 44), FColor(255, 236, 140), FColor(238, 190, 34), FColor(96, 66, 34), Brown, FColor(236, 192, 34), false, false, false},
		{TEXT("Forest king"), EHat::Crown, EPrint::None, FColor(168, 22, 44), FColor(168, 22, 44), White, FColor(84, 30, 96), FColor(222, 170, 60), FColor(240, 238, 232), FColor(112, 30, 122), false, false, true}};
	return All[FMath::Clamp(Index, 0, Outfits - 1)];
}

const FFur& HuntLooks::Fur(EWild Kind, int32 Index)
{
	static const FFur All[WildCount][Furs] = {
		{{TEXT("Chestnut"), 1, 0, 0, EMark::None}, {TEXT("Driftwood"), .45f, 2, 4, EMark::None}, {TEXT("Rusty"), .7f, 16, 6, EMark::None}, {TEXT("Mossy"), .35f, -9, 20, EMark::Patches}, {TEXT("Fox stripes"), .85f, 7, 6, EMark::Stripes}},
		{{TEXT("Red sand"), 1, 0, 0, EMark::None}, {TEXT("Dusty"), .45f, 2, 5, EMark::None}, {TEXT("Sunset"), .8f, 12, 6, EMark::None}, {TEXT("Dry grass"), .5f, -5, 20, EMark::Patches}, {TEXT("Zebra roo"), .9f, 2, 6, EMark::Stripes}},
		{{TEXT("Snowball"), 1, 0, 0, EMark::None}, {TEXT("Ice blue"), .6f, -4, -9, EMark::None}, {TEXT("Dawn"), .6f, 7, 2, EMark::None}, {TEXT("Frozen moss"), .6f, -8, 7, EMark::Patches}, {TEXT("Snow leopard"), .8f, 1, -4, EMark::Spots}},
		{{TEXT("River brown"), 1, 0, 0, EMark::None}, {TEXT("Muddy"), .45f, 1, 4, EMark::None}, {TEXT("Cattail"), .8f, 9, 6, EMark::None}, {TEXT("Algae"), .4f, -9, 15, EMark::Patches}, {TEXT("Raccoon"), .5f, 1, 1, EMark::Stripes}},
		{{TEXT("Cocoa"), 1, 0, 0, EMark::None}, {TEXT("Ash"), .4f, 0, 2, EMark::None}, {TEXT("Mango"), .9f, 6, 14, EMark::None}, {TEXT("Leafy"), .35f, -13, 16, EMark::Patches}, {TEXT("Tiger"), 1.f, 6, 12, EMark::Stripes}},
		{{TEXT("Charcoal"), 1, 0, 0, EMark::None}, {TEXT("Rust"), .9f, 8, 7, EMark::None}, {TEXT("Ember"), .95f, 14, 4, EMark::Patches}, {TEXT("Old bronze"), .8f, 2, 12, EMark::None}, {TEXT("Magma stripes"), 1.f, 10, 8, EMark::Stripes}},
		{{TEXT("Hazelnut"), 1, 0, 0, EMark::None}, {TEXT("Clay"), .8f, 8, 5, EMark::None}, {TEXT("Pebble"), .4f, 1, 3, EMark::None}, {TEXT("Rooty"), .7f, -3, 10, EMark::Patches}, {TEXT("Badger fan"), .7f, 2, 4, EMark::Stripes}}};
	return All[FMath::Clamp(int32(Kind), 0, WildCount - 1)][FMath::Clamp(Index, 0, Furs - 1)];
}

/** Which animal a part belongs to, or -1. */
static int32 OwnerOf(const FString& Part)
{
	static TMap<FString, int32> Owners;
	if (!Owners.Num()) for (int32 k = 0; k < WildCount; ++k) for (const FBone& B : WildRig::Bones(EWild(k))) if (B.Mesh != "Fish") Owners.Add(B.Mesh.ToString(), k);
	const int32* Found = Owners.Find(Part);
	return Found ? *Found : -1;
}

FName HuntLooks::Dressed(FName Part, int32 Look)
{
	if (Look <= 0) return Part;
	const FString N = Part.ToString();
	const bool bHunter = N == TEXT("HunterTorso") || N == TEXT("HunterHead") || N == TEXT("HunterArms") || N == TEXT("HunterThigh") || N == TEXT("HunterShin");
	return bHunter || OwnerOf(N) >= 0 ? FName(*FString::Printf(TEXT("%s~%d"), *N, Look)) : Part;
}

// ---- Colour. Lab keeps light and dark apart from the colour itself.

static FVector ToLab(FColor C)
{
	const FLinearColor L(C);
	auto F = [](float T) { return T > .008856f ? FMath::Pow(T, 1.f / 3.f) : 7.787f * T + 16.f / 116.f; };
	const float X = F((.4124f * L.R + .3576f * L.G + .1805f * L.B) / .9505f), Y = F(.2126f * L.R + .7152f * L.G + .0722f * L.B), Z = F((.0193f * L.R + .1192f * L.G + .9505f * L.B) / 1.089f);
	return FVector(116.f * Y - 16.f, 500.f * (X - Y), 200.f * (Y - Z));
}

static FColor FromLab(const FVector& V, uint8 Alpha)
{
	auto F = [](float T) { return T > .2069f ? T * T * T : (T - 16.f / 116.f) / 7.787f; };
	const float Y = (V.X + 16.f) / 116.f, X = F(Y + V.Y / 500.f) * .9505f, Z = F(Y - V.Z / 200.f) * 1.089f, Y1 = F(Y);
	FColor C = FLinearColor(3.2406f * X - 1.5372f * Y1 - .4986f * Z, -.9689f * X + 1.8758f * Y1 + .0415f * Z, .0557f * X - .204f * Y1 + 1.057f * Z).GetClamped().ToFColor(true);
	C.A = Alpha;
	return C;
}

void HuntLooks::Paint(FLowPoly& M, const FString& Part, int32 Look)
{
	if (Look <= 0) return;
	if (Part.StartsWith(TEXT("Wizard")))
	{
		const FVector To = ToLab(Outfit(Look).Robe);
		const float Usual = ToLab(FColor(56, 76, 172)).X;
		for (FColor& C : M.Colors) if (C.B > C.R * 1.45f && C.B > C.G * 1.3f) C = FromLab(FVector(FMath::Clamp(To.X + ToLab(C).X - Usual, 4., 97.), To.Y, To.Z), C.A);
		return;
	}
	const int32 Kind = OwnerOf(Part);
	if (Kind < 0) return;
	const FFur& F = Fur(EWild(Kind), Look);
	for (int32 i = 0; i < M.Colors.Num(); ++i)
	{
		FVector L = ToLab(M.Colors[i]);
		if (L.X < 17.) continue;   // eyes, noses and hooves
		const FVector& P = M.Verts[i];
		const float Much = FMath::Clamp((float(L.X) - 17.f) / 15.f, 0.f, 1.f);
		L.Y = FMath::Lerp(L.Y, L.Y * F.Keep + F.Red, double(Much));
		L.Z = FMath::Lerp(L.Z, L.Z * F.Keep + F.Yellow, double(Much));
		// Marks are as much lighter in one place as they are darker in another.
		float Mark = 0.f;
		if (F.Mark == EMark::Patches) Mark = FMath::SmoothStep(-.12f, .12f, (float)FMath::PerlinNoise3D(P / 19.f + FVector(7.3f))) * 2.f - 1.f;
		else if (F.Mark == EMark::Stripes) Mark = FMath::SmoothStep(-.35f, .35f, (float)FMath::Sin((P.X + P.Z * .35f + 5.f * FMath::PerlinNoise3D(P / 14.f)) * .52f)) * 2.f - 1.f;
		else if (F.Mark == EMark::Spots) Mark = FMath::SmoothStep(.12f, .3f, (float)FMath::PerlinNoise3D(P / 7.5f + FVector(3.1f))) * -1.6f + .35f;
		L.X = FMath::Clamp(L.X + Mark * 7.f * Much, 4., 98.);
		M.Colors[i] = FromLab(L, M.Colors[i].A);
	}
}

// ---- Hunters

/** Cloth with a pattern: only where the coat is. */
static void Print(FLowPoly& M, const FOutfit& O, int32 First)
{
	if (O.Print == EPrint::None || O.Print == EPrint::Buttons) return;
	for (int32 i = First; i < M.Verts.Num(); ++i)
	{
		FColor& C = M.Colors[i];
		if (FMath::Abs(int32(C.R) - O.Coat.R) + FMath::Abs(int32(C.G) - O.Coat.G) + FMath::Abs(int32(C.B) - O.Coat.B) > 70) continue;
		const FVector& P = M.Verts[i];
		const uint8 A = C.A;
		if (O.Print == EPrint::Stripes) { if (FMath::Frac(P.Z / 11.f + 100.f) < .5f) C = FColor(244, 240, 230); }
		else
		{
			const int32 Dark = (FMath::Frac(P.Z / 12.f + 100.f) < .42f) + (FMath::Frac(FMath::Atan2(P.Y, P.X) * 26.f / 12.f + 100.f) < .42f);
			C = Dark == 2 ? FColor(26, 20, 22) : Dark == 1 ? FColor(104, 24, 24) : C;
		}
		C.A = A;
	}
}

static void Hat(FLowPoly& M, const FOutfit& O)
{
	const FColor White(246, 242, 234), Gilt(236, 180, 50), Black(28, 24, 24);
	switch (O.Hat)
	{
	case EHat::Beanie:
		M.SoftBall(FVector(-1, 0, 25), FVector(15.5f, 15, 15), O.Coat); M.SoftTube(FVector(0, -7, 22), FVector(0, 7, 22), 14.6f, 14.6f, FLowPoly::Shade(O.Coat, -.35f)); M.AsPaint();
		M.SoftBall(FVector(-1, 0, 21.5f), FVector(17, 16.6f, 4.2f), FLowPoly::Shade(O.Coat, -.3f));
		M.Melt(2.f, 1.1f);
		M.Blob(FVector(-2, 0, 42), FVector(6.5f), White, .2f, 4);
		break;
	case EHat::Pith:
		M.SoftBall(FVector(0, 0, 23), FVector(27, 23, 3.2f), O.Yoke); M.SoftBall(FVector(-1, 0, 27), FVector(17, 16, 15), O.Coat);
		M.SoftBall(FVector(0, 0, 26.5f), FVector(40, 40, 2.6f), O.Band); M.AsPaint();
		M.Melt(5.f, 1.1f);
		M.Blob(FVector(-1, 0, 42.5f), FVector(2.6f, 2.6f, 2), O.Band);
		break;
	case EHat::Chef:
		M.SoftTube(FVector(0, 0, 24), FVector(-1, 0, 42), 14.6f, 15.6f, White);
		M.Melt(1.f, 1.2f);
		for (int32 i = 0; i < 7; ++i) { const float A = i * 2 * PI / 7; M.SoftBall(FVector(-1 + FMath::Cos(A) * 11, FMath::Sin(A) * 11, 50), FVector(10.5f, 10.5f, 10), White); }
		M.SoftBall(FVector(-1, 0, 55), FVector(13, 13, 9), White);
		M.Melt(1.6f, 1.3f);
		break;
	case EHat::Swim:
		M.SoftBall(FVector(-1.5f, 0, 20), FVector(15.6f, 14.9f, 13.4f), FColor(255, 120, 170)); M.Melt(1.f, 1.1f);
		for (int32 i = 0; i < 9; ++i) { const float A = i * 2.4f, H = 24 + i * 1.1f, R = 13.6f - i * .95f; M.Blob(FVector(-2 + FMath::Cos(A) * R, FMath::Sin(A) * R, H + 3), FVector(2.6f), White); }
		for (int32 S = -1; S <= 1; S += 2) { M.Blob(FVector(14.4f, S * 6, 17.6f), FVector(3.4f, 5.4f, 4.6f), FColor(30, 70, 160)); M.Blob(FVector(16.4f, S * 6, 17.8f), FVector(2.2f, 4, 3.4f), FColor(130, 220, 250)); }
		M.Tube(FVector(16, -2, 18), FVector(16, 2, 18), 1.2f, 1.2f, 6, FColor(30, 70, 160));
		break;
	case EHat::Tricorn:
		M.SoftBall(FVector(-1, 0, 27), FVector(15.5f, 15, 12), Black);
		M.Melt(2.f, 1.1f);
		for (int32 i = 0; i < 3; ++i)   // three sides folded up, with a golden edge
		{
			const float A = PI + (i - 1) * 2 * PI / 3; const FVector Out(FMath::Cos(A), FMath::Sin(A), 0), Side(-Out.Y, Out.X, 0);
			M.Sheet([&](float U, float V) { const float X = U * 2 - 1; return FVector(-1, 0, 24) + Out * (14.f + 7.f * V + 3.f * X * X * (1 - V)) + Side * X * (27.f - 3.f * V) + FVector(0, 0, V * (15.f - 9.f * X * X)); }, 20, 6, FVector(0, 0, 24), [&](float, float V) { return V > .82f ? Gilt : Black; });
		}
		M.Blob(FVector(13.5f, 0, 32), FVector(1.4f, 3.6f, 3.4f), White);
		M.Blob(FVector(15.4f, -5.6f, 18), FVector(1.6f, 4.2f, 4), Black); M.Tube(FVector(15, -5, 21), FVector(12, 8, 25), .7f, .7f, 5, Black); M.Tube(FVector(14, -8, 18), FVector(2, -14.4f, 21), .7f, .7f, 5, Black);
		break;
	case EHat::Bucket:
	{
		const FColor Tin(168, 176, 188);
		M.Sheet([](float U, float V) { const float A = U * 2 * PI, R = 21.f - 3.4f * V; return FVector(1 + FMath::Cos(A) * R, FMath::Sin(A) * R, -2 + 40.f * V); }, 36, 20, FVector(1, 0, 16), [&](float U, float V)
		{
			const float A = FMath::Abs(U > .5f ? U - 1.f : U);   // U 0 is the front
			if (A < .16f && V > .48f && V < .58f) return Black;
			if (A < .1f && V > .16f && V < .38f && FMath::Frac(A * 28.f + .25f) < .5f) return Black;
			return V < .06f || V > .93f || FMath::Abs(V - .68f) < .02f ? FLowPoly::Shade(Tin, -.25f) : FLowPoly::Shade(Tin, .1f * FMath::Sin(U * 19.f));
		});
		M.Sheet([](float U, float V) { const float A = U * 2 * PI; return FVector(1 + FMath::Cos(A) * 17.6f * V, FMath::Sin(A) * 17.6f * V, 38); }, 36, 3, FVector(1, 0, 0), [&](float, float) { return FLowPoly::Shade(Tin, .12f); });
		FVector Last(1, -19, 33);
		for (int32 i = 1; i <= 10; ++i) { const float A = PI * i / 10; const FVector Next(1 - 12 * FMath::Sin(A), -19 * FMath::Cos(A), 33 + 19 * FMath::Sin(A)); M.Tube(Last, Next, 1.1f, 1.1f, 6, FLowPoly::Shade(Tin, -.4f)); Last = Next; }
		M.Blob(FVector(-6, 0, 48), FVector(4, 3, 9), O.Band, .1f, 2);   // a feather that saw better days
		break;
	}
	case EHat::Banana:
		M.SoftBall(FVector(-5, 0, 14), FVector(17, 19.5f, 21), O.Coat); M.SoftTube(FVector(-4, 0, 26), FVector(-7, 0, 52), 16, 8.5f, O.Coat); M.SoftTube(FVector(-7, 0, 52), FVector(-1, 0, 68), 8.5f, 3.6f, O.Coat);
		M.SoftBall(FVector(0, 0, 71), FVector(9, 9, 6.5f), O.Boots); M.AsPaint();
		M.SoftBall(FVector(10, 0, 46), FVector(9, 3, 24), O.Band); M.AsPaint();
		M.Melt(5.f, 1.3f);
		break;
	case EHat::Crown:
		M.Sheet([](float U, float V) { const float A = U * 2 * PI, Tip = .62f + .38f * FMath::Abs(FMath::Frac(U * 7.f) * 2.f - 1.f), R = 14.6f + 2.4f * V; return FVector(-1 + FMath::Cos(A) * R, FMath::Sin(A) * R, 24 + 19.f * V * Tip); }, 84, 8, FVector(-1, 0, 28), [&](float, float V) { return V < .2f ? FLowPoly::Shade(Gilt, -.18f) : Gilt; });
		M.SoftBall(FVector(-1, 0, 28), FVector(13.8f, 13.4f, 9), O.Coat); M.Melt(1.f, 1.2f);
		for (int32 i = 0; i < 7; ++i) { const float A = (i / 7.f) * 2 * PI; const FVector Out(FMath::Cos(A), FMath::Sin(A), 0); M.Blob(FVector(-1, 0, 43.6f) + Out * 17.f, FVector(2.1f), White); M.Blob(FVector(-1, 0, 30) + FRotator(0, 25.7f, 0).RotateVector(Out) * 15.6f, FVector(1.9f, 1.9f, 2.3f), i % 2 ? FColor(60, 200, 110) : FColor(60, 130, 240)); }
		break;
	default:
		M.SoftBall(FVector(0, 0, 24), FVector(25, 23, 2.4f), FLowPoly::Shade(FColor(112, 84, 54), -.1f)); M.SoftBall(FVector(0, 0, 29), FVector(15, 14, 14), FColor(112, 84, 54));
		M.SoftBall(FVector(0, 0, 28), FVector(40, 40, 2.4f), O.Coat); M.AsPaint();
		M.Melt(3.f, 1.1f);
	}
}

bool HuntLooks::BuildHunter(const FString& N, FLowPoly& M, int32 Look)
{
	if (Look <= 0) return false;
	const FOutfit& O = Outfit(Look);
	const FColor Skin(228, 176, 138), Black(28, 24, 24), White(246, 242, 234), Gilt(226, 172, 58);
	if (N == TEXT("HunterTorso"))
	{
		M.SoftBall(FVector(0, 0, 4), FVector(18, 23, 18), O.Pants);
		M.SoftBall(FVector(0, 0, 32), FVector(22, 26, 32), O.Coat);
		M.SoftBall(FVector(0, 0, 53), FVector(17, 28, 13), O.Hat == EHat::Swim || O.Hat == EHat::Tricorn ? O.Coat : O.Yoke);
		if (O.Hat == EHat::Crown || O.Hat == EHat::Banana) M.SoftTube(FVector(0, 0, 16), FVector(0, 0, O.Hat == EHat::Crown ? -34 : -14), 21, O.Hat == EHat::Crown ? 28 : 21, O.Coat);
		else if (O.Hat != EHat::Swim) { M.SoftBall(FVector(0, 0, 9), FVector(60, 60, 4), O.Hat == EHat::Tricorn || O.Hat == EHat::Bucket ? O.Band : O.Boots); M.AsPaint(); }
		if (O.Hat == EHat::Banana) { M.SoftBall(FVector(24, 0, 22), FVector(9, 9, 46), O.Band); M.AsPaint(); }
		if (O.Hat == EHat::Crown) { M.SoftBall(FVector(0, 0, -57), FVector(70, 70, 8), O.Band); M.AsPaint(); M.SoftBall(FVector(24, 0, 0), FVector(12, 5, 70), O.Band); M.AsPaint(); }
		const int32 First = M.Verts.Num();
		M.Melt(9.f, .9f);
		Print(M, O, First);
		if (O.Hat == EHat::Crown) for (int32 i = 0; i < 12; ++i) { const float A = i * PI / 6; M.Blob(FVector(FMath::Cos(A) * 15, FMath::Sin(A) * 21, 63), FVector(8, 8, 6.5f), O.Band, .1f, i); }
		if (O.Print == EPrint::Buttons) for (int32 i = 0; i < 4; ++i) for (int32 S = -1; S <= 1; S += 2)
			if (O.Hat == EHat::Chef || S > 0) M.Blob(FVector(20.4f - FMath::Square((i - 1.2f)) * .5f, O.Hat == EHat::Chef ? S * 6.f : 0.f, 20 + i * 9), FVector(1.6f, 1.8f, 1.8f), O.Hat == EHat::Chef ? Black : O.Band);
		if (O.Hat == EHat::Chef) { M.SoftBall(FVector(3, 0, 62), FVector(14, 15, 5), O.Band); M.SoftTube(FVector(17, 0, 60), FVector(22, 5, 48), 4, 2, O.Band); M.SoftTube(FVector(17, 0, 60), FVector(22, -4, 50), 4, 2, O.Band); M.Melt(2.f, 1.f); }
		if (O.Hat == EHat::Tricorn) for (int32 S = -1; S <= 1; S += 2)   // an open coat over the striped shirt
		{
			M.Sheet([S](float U, float V) { const float A = FMath::Lerp(.55f, 3.2f, U), Z = 62 - 88 * V, R = 1.f + .05f + .16f * V; return FVector(FMath::Cos(A) * 23.5f * R, S * FMath::Sin(A) * 27.5f * R * (Z > 45 ? 1.f - (Z - 45) * .012f : 1.f), Z); }, 18, 14, FVector(0, 0, 20), [&](float U, float V) { return U < .07f || V > .95f ? O.Band : O.Yoke; });
		}
		if (O.Hat == EHat::Bucket)
		{
			for (int32 i = 0; i < 3; ++i) M.Blob(FVector(1, 0, 12 + i * 8), FVector(22.5f, 25, 5), FLowPoly::Shade(O.Coat, i % 2 ? .1f : -.08f));
			M.Blob(FVector(17, 0, 44), FVector(8, 17, 13), FLowPoly::Shade(O.Coat, .14f));
			for (int32 S = -1; S <= 1; S += 2) M.Blob(FVector(0, S * 27, 57), FVector(12, 10, 9), FLowPoly::Shade(O.Coat, .05f));
			M.Sheet([](float U, float V) { const float X = U * 2 - 1; return FVector(-22 - 14 * V + 3 * FMath::Sin(U * 14.f) * V, X * (20 + 12 * V), 60 - 92 * V); }, 24, 14, FVector(0, 0, 20), [&](float, float V) { return V > .94f ? Gilt : O.Band; });
		}
		if (O.Hat == EHat::Swim)   // never without the rubber duck
		{
			const FColor Duck(255, 212, 40);
			M.Sheet([](float U, float V) { const float A = U * 2 * PI, B = V * 2 * PI, R = 33 + 11 * FMath::Cos(B); return FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 8 + 10 * FMath::Sin(B)); }, 40, 16, FVector(0, 0, -400), [&](float U, float) { return Duck; });
			for (int32 i = 0; i < M.Verts.Num(); ++i) if (M.Colors[i] == Duck) { const FVector P = M.Verts[i]; const FVector2D Flat(P.X, P.Y); const FVector Core = FVector(Flat.GetSafeNormal() * 33.f, 8); M.Norms[i] = (P - Core).GetSafeNormal(); }
			for (int32 i = 0; i + 2 < M.Verts.Num(); i += 3) if (M.Colors[i] == Duck && (FLowPoly::Normal(M.Verts[i], M.Verts[i + 1], M.Verts[i + 2]) | M.Norms[i]) < 0.f) { Swap(M.Verts[i + 1], M.Verts[i + 2]); Swap(M.Norms[i + 1], M.Norms[i + 2]); }
			M.SoftTube(FVector(42, 0, 12), FVector(46, 0, 28), 7, 6, Duck); M.SoftBall(FVector(49, 0, 34), FVector(10, 9, 9), Duck); M.SoftBall(FVector(61, 0, 32.5f), FVector(6, 5, 2.4f), FColor(255, 128, 30)); M.Melt(3.f, 1.1f);
			for (int32 S = -1; S <= 1; S += 2) M.Blob(FVector(55.5f, S * 5, 37.5f), FVector(1.8f), Black);
		}
		if (!O.bPack) return true;
		M.Box(FVector(-26, 0, 33), FVector(10, 17, 20), O.Boots); M.Box(FVector(-27, 0, 47), FVector(11.5f, 18, 7), FLowPoly::Shade(O.Boots, -.2f));
		M.Tube(FVector(-26, -20, 56), FVector(-26, 20, 56), 5.5f, 5.5f, 12, O.Band);
	}
	else if (N == TEXT("HunterHead"))
	{
		M.SoftTube(FVector(0, 0, -8), FVector(0, 0, 6), 7, 7, Skin);
		M.SoftBall(FVector(1, 0, 14), FVector(14.5f, 13.5f, 16), Skin);
		if (O.bBeard) M.SoftBall(FVector(4, 0, 4.5f), FVector(13, 13, 10.5f), O.Hair);
		for (int32 S = -1; S <= 1; S += 2) M.SoftBall(FVector(0, S * 14, 14), FVector(3.5f, 2.5f, 4.5f), Skin);
		M.Melt(3.f, 1.1f);
		if (O.bBeard && O.Hat != EHat::Tricorn) { M.SoftBall(FVector(9, 0, 1), FVector(9, 11, 8), O.Hair); M.SoftTube(FVector(11, 0, -2), FVector(15, 0, -20), 9, 2.6f, O.Hair); M.Melt(3.f, 1.1f); }
		if (O.Hat != EHat::Bucket)
		{
			M.Blob(FVector(16, 0, 13), FVector(4.6f, 4, 4), FLowPoly::Shade(Skin, -.08f));
			for (int32 S = -1; S <= 1; S += 2)
			{
				M.Blob(FVector(13.4f, S * 5.6f, 18), FVector(2.2f, 2.2f, 3.1f), Black); M.Blob(FVector(15.4f, S * 5.2f, 19.2f), FVector(.7f), White);
				if (O.Hat != EHat::Banana) M.Blob(FVector(15.6f, S * (O.Hat == EHat::Chef ? 5.2f : 3.6f), 8.6f), FVector(2.4f, O.Hat == EHat::Chef ? 7.f : 5.f, O.Hat == EHat::Chef ? 1.7f : 2.4f), O.Hair, 0.f, 0, FRotator(0, 0, S * (O.Hat == EHat::Chef ? 16 : -14)));
			}
		}
		Hat(M, O);
	}
	else if (N == TEXT("HunterThigh"))
	{
		M.SoftTube(FVector(0, 0, -2), FVector(0, 0, O.bShorts ? -24 : -40), O.bShorts ? 12.6f : 11.5f, O.bShorts ? 11.5f : 8.8f, O.Pants);
		if (O.bShorts) M.SoftTube(FVector(0, 0, -26), FVector(0, 0, -40), 8.8f, 8.2f, Skin);
		const int32 First = M.Verts.Num();
		M.Melt(O.bShorts ? .8f : 2.f, 1.4f);
		if (O.Hat == EHat::Swim) Print(M, O, First);
	}
	else if (N == TEXT("HunterShin"))
	{
		const FColor Leg = O.bShorts ? Skin : O.Pants;
		M.SoftTube(FVector(0, 0, -2), FVector(0, 0, -24), 8.6f, 7.6f, Leg);
		if (O.Hat == EHat::Swim) { M.SoftTube(FVector(0, 0, -24), FVector(0, 0, -38), 7.4f, 6.4f, Skin); M.SoftBall(FVector(6, 0, -41), FVector(14, 7.6f, 5), Skin); }
		else { M.SoftTube(FVector(0, 0, O.Hat == EHat::Tricorn ? -16 : -24), FVector(0, 0, -36), 9.6f, 8.6f, O.Boots); M.SoftBall(FVector(6, 0, -39), FVector(15, 8.4f, 7), O.Boots); }
		M.Melt(5.f, 1.4f);
		if (O.Hat == EHat::Swim) M.Tube(FVector(-3, 0, -45), FVector(16, 0, -45), 5.f, 6.f, 10, FColor(40, 160, 220));   // flip-flops
		if (O.Hat == EHat::Bucket) M.Blob(FVector(7, 0, -2), FVector(6, 8, 8), FLowPoly::Shade(O.Coat, .1f));
	}
	else if (N == TEXT("HunterArms"))
	{
		const bool bBare = O.Hat == EHat::Swim;
		const FColor Sleeve = bBare ? Skin : O.Yoke, Cuff = bBare ? Skin : O.Hat == EHat::Tricorn || O.Hat == EHat::Crown || O.Hat == EHat::Chef ? O.Band : FLowPoly::Shade(O.Yoke, -.25f);
		const int32 First = M.Verts.Num();
		M.SoftTube(FVector(0, 27, 0), FVector(16, 27, -24), 9, 7.4f, Sleeve); M.SoftTube(FVector(16, 27, -24), FVector(32, 15, -11), 7.4f, 6, Sleeve); M.SoftBall(FVector(37, 12, -9), FVector(6.6f), O.Hat == EHat::Bucket ? O.Yoke : Skin); M.Melt(3.f, 1.2f);
		M.SoftTube(FVector(0, -27, 0), FVector(26, -20, -20), 9, 7.4f, Sleeve); M.SoftTube(FVector(26, -20, -20), FVector(57, 6, -10), 7.4f, 6, Sleeve); M.SoftBall(FVector(62, 10, -8), FVector(6.6f), O.Hat == EHat::Bucket ? O.Yoke : Skin); M.Melt(3.f, 1.2f);
		if (O.Print == EPrint::Plaid) Print(M, O, First);
		if (!bBare) { M.Tube(FVector(29, 17.2f, -13.4f), FVector(33.4f, 13.9f, -9.8f), 7.1f, 7.1f, 12, Cuff); M.Tube(FVector(53.4f, 3.1f, -11.1f), FVector(58.4f, 7.2f, -9.5f), 7.1f, 7.1f, 12, Cuff); }
	}
	else return false;
	return true;
}

// ---- Fame

static int32& MyFame()
{
	static int32 V = [] { int32 N = HuntPrefs::GetInt(TEXT("Fame"), 0); FParse::Value(FCommandLine::Get(), TEXT("HuntFame="), N); return FMath::Max(0, N); }();
	return V;
}

int32 HuntLooks::Fame() { return MyFame(); }
int32 HuntLooks::OutfitNeeds(int32 i) { static const int32 Need[Outfits] = {0, 200, 500, 900, 1500, 2200, 3200, 4500, 6000}; return Need[FMath::Clamp(i, 0, Outfits - 1)]; }
int32 HuntLooks::FurNeeds(int32 i) { static const int32 Need[Furs] = {0, 300, 1000, 2500, 4000}; return Need[FMath::Clamp(i, 0, Furs - 1)]; }

int32 HuntLooks::NextNeeds()
{
	int32 Best = 0;
	auto See = [&](int32 N) { if (N > Fame() && (!Best || N < Best)) Best = N; };
	for (int32 i = 0; i < Outfits; ++i) See(OutfitNeeds(i));
	for (int32 i = 0; i < Furs; ++i) See(FurNeeds(i));
	return Best;
}

TArray<FString> HuntLooks::Earn(int32 More)
{
	const int32 Before = Fame();
	MyFame() += FMath::Max(0, More);
	if (!FParse::Param(FCommandLine::Get(), TEXT("HuntAuto")) && !FParse::Param(FCommandLine::Get(), TEXT("HuntWatch"))) HuntPrefs::SetInt(TEXT("Fame"), Fame());   // tests earn nothing
	TArray<FString> New;
	for (int32 i = 1; i < Outfits; ++i) if (OutfitNeeds(i) > Before && HasOutfit(i)) New.Add(FString(TEXT("New hunter outfit: ")) + Outfit(i).Name);
	for (int32 i = 1; i < Furs; ++i) if (FurNeeds(i) > Before && HasFur(i)) New.Add(TEXT("A new color for every animal"));
	return New;
}

int32 HuntLooks::MyOutfit() { static int32 Test = -2; if (Test == -2 && !FParse::Value(FCommandLine::Get(), TEXT("HuntOutfit="), Test)) Test = -1; const int32 i = Test >= 0 ? Test : FMath::Clamp(HuntPrefs::GetInt(TEXT("Outfit"), 0), 0, Outfits - 1); return Test >= 0 || HasOutfit(i) ? i : 0; }
int32 HuntLooks::MyFur(EWild Kind) { const int32 i = FMath::Clamp(HuntPrefs::GetInt(*FString::Printf(TEXT("Fur%d"), int32(Kind)), 0), 0, Furs - 1); return HasFur(i) ? i : 0; }
void HuntLooks::SetOutfit(int32 i) { if (HasOutfit(i)) HuntPrefs::SetInt(TEXT("Outfit"), i); }
void HuntLooks::SetFur(EWild Kind, int32 i) { if (HasFur(i)) HuntPrefs::SetInt(*FString::Printf(TEXT("Fur%d"), int32(Kind)), i); }
void HuntLooks::NextOutfit() { for (int32 k = 1; k <= Outfits; ++k) { const int32 i = (MyOutfit() + k) % Outfits; if (HasOutfit(i)) { SetOutfit(i); return; } } }
void HuntLooks::NextFur(EWild Kind) { for (int32 k = 1; k <= Furs; ++k) { const int32 i = (MyFur(Kind) + k) % Furs; if (HasFur(i)) { SetFur(Kind, i); return; } } }
