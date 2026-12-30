// Models for what hunters buy, and for the truck of the Great Escape.
#include "LowPoly.h"

bool BuildArmsMesh(const FString& N, FLowPoly& M)
{
	const FColor Steel(92, 98, 108, 40), Dark(40, 43, 50), Rubber(34, 34, 38), Olive(92, 104, 62), Wood(146, 92, 52), Rope(196, 170, 110), Red(206, 52, 40), Cream(244, 232, 204), Brass(214, 170, 78);
	// A ring of round pieces. Flat ones lie in X and Y, others stand in X and Z.
	auto Ring = [&](float Big, float Thick, int32 Count, bool bFlat, TFunctionRef<FColor(int32)> Paint)
	{
		auto At = [&](float i) { const float A = i * 2 * PI / Count; return bFlat ? FVector(FMath::Cos(A) * Big, FMath::Sin(A) * Big, 0) : FVector(FMath::Cos(A) * Big, 0, FMath::Sin(A) * Big); };
		for (int32 i = 0; i < Count; ++i) M.Tube(At(i - .12f), At(i + 1.12f), Thick, Thick, 12, Paint(i));
	};
	if (N == TEXT("NetGun"))   // a fat barrel with a net in it
	{
		M.SoftBall(FVector(-27, 0, -7), FVector(13, 3.4f, 6.4f), Wood, FVector(1, 0, .16f));
		M.SoftTube(FVector(-32, 0, -3.6f), FVector(-4, 0, -.6f), 3.2f, 4.2f, Wood);
		M.SoftTube(FVector(-9, 0, -3), FVector(-13, 0, -10), 2.7f, 2.3f, Wood);
		M.SoftTube(FVector(-4, 0, 0), FVector(20, 0, 0), 5.4f, 6.2f, Olive);
		M.SoftTube(FVector(20, 0, 0), FVector(40, 0, 0), 6.2f, 10.f, Olive);
		M.Melt(3.f, .8f);
		M.Tube(FVector(39, 0, 0), FVector(45, 0, 0), 10.6f, 11.4f, 20, Brass);
		for (int32 i = 0; i < 9; ++i) { const float A = i * 2.4f, D = i ? 6.4f : 0.f; M.Blob(FVector(44.5f, FMath::Cos(A) * D, FMath::Sin(A) * D), FVector(2.6f, 3.6f, 3.6f), i % 2 ? Rope : FLowPoly::Shade(Rope, -.15f), .15f, i); }
		M.Tube(FVector(2, 0, 7), FVector(16, 0, 7.5f), 2.4f, 2.4f, 10, Steel);
	}
	else if (N == TEXT("Rpg"))
	{
		M.SoftTube(FVector(-46, 0, 0), FVector(30, 0, 0), 5.6f, 5.6f, Olive);
		M.SoftTube(FVector(-56, 0, 0), FVector(-44, 0, 0), 9.4f, 5.8f, Olive);
		M.SoftTube(FVector(-6, 0, -3), FVector(-10, 0, -15), 2.6f, 2.2f, Wood); M.SoftTube(FVector(15, 0, -3), FVector(12, 0, -14), 2.6f, 2.2f, Wood);
		M.SoftTube(FVector(-30, 0, 0), FVector(-12, 0, 0), 7, 7, Wood);
		M.Melt(2.6f, .9f);
		M.Tube(FVector(4, 0, 6), FVector(4, 0, 12), .9f, .9f, 6, Dark); M.Tube(FVector(4, 0, 12), FVector(4, 0, 13), 2.4f, 2.4f, 10, Dark);
		M.SoftTube(FVector(32, 0, 0), FVector(44, 0, 0), 4.2f, 8.6f, Red); M.SoftTube(FVector(44, 0, 0), FVector(66, 0, 0), 8.6f, 1.6f, Red);
		M.Melt(2.f, .9f);
		M.Tube(FVector(43, 0, 0), FVector(47, 0, 0), 9, 9, 18, Cream);
	}
	else if (N == TEXT("RocketShot"))
	{
		M.SoftTube(FVector(-18, 0, 0), FVector(12, 0, 0), 5, 8.6f, Red); M.SoftTube(FVector(12, 0, 0), FVector(36, 0, 0), 8.6f, 1.4f, Red);
		M.Melt(2.f, 1.f);
		M.Tube(FVector(10, 0, 0), FVector(14, 0, 0), 9.2f, 9.2f, 18, Cream);
		for (int32 i = 0; i < 4; ++i) { const FRotator R(0, 0, i * 90.f + 45.f); M.Box(R.RotateVector(FVector(-18, 8, 0)), FVector(7, 6, .9f), Dark, R); }
	}
	else if (N == TEXT("Dynamite"))   // three sticks and a fuse
	{
		for (int32 i = 0; i < 3; ++i)
		{
			const FVector At(0, i == 2 ? 0.f : i ? 4.2f : -4.2f, i == 2 ? 7.2f : 0.f);
			M.SoftTube(At + FVector(-15, 0, 0), At + FVector(15, 0, 0), 4, 4, Red);
			M.Melt(.6f, .8f);
			for (const float X : {-18.8f, 18.8f}) M.Tube(At + FVector(X, 0, 0), At + FVector(X * 1.02f, 0, 0), 3, 3, 14, Cream);
		}
		M.Tube(FVector(-3, 0, 2.6f), FVector(3, 0, 2.6f), 9.6f, 9.6f, 20, Dark);
		M.Tube(FVector(18, 0, 7), FVector(24, 1, 11), .8f, .8f, 6, Rope); M.Tube(FVector(24, 1, 11), FVector(27, -1, 17), .8f, .7f, 6, Rope);
		M.Blob(FVector(27.4f, -1, 18), FVector(2.4f), FColor(255, 196, 60), .2f, 3);
	}
	else if (N == TEXT("CarWheel"))
	{
		Ring(26.f, 10.f, 24, false, [&](int32 i) { return i % 2 ? Rubber : FLowPoly::Shade(Rubber, .12f); });
		M.Tube(FVector(0, -7, 0), FVector(0, 7, 0), 18, 18, 20, Steel);
		M.Tube(FVector(0, -9, 0), FVector(0, 9, 0), 7, 7, 14, Brass);
		for (int32 i = 0; i < 5; ++i) { const float A = i * 2 * PI / 5; const FVector At(12.5f * FMath::Cos(A), 0, 12.5f * FMath::Sin(A)); M.Tube(At - FVector(0, 8.4f, 0), At + FVector(0, 8.4f, 0), 1.7f, 1.7f, 8, Dark); }
	}
	else if (N == TEXT("CarBattery"))
	{
		M.Box(FVector(0, 0, -3), FVector(20, 13, 12), Dark);
		M.Box(FVector(0, 0, 10), FVector(21.5f, 14.5f, 3), FColor(84, 86, 96));
		M.Box(FVector(0, 0, -4), FVector(14, 13.8f, 6.5f), FColor(246, 196, 50));
		for (const float S : {-1.f, 1.f})   // a lightning bolt on both sides
		{
			M.Tube(FVector(3, S * 14, 1), FVector(-2, S * 14, -4.5f), 1.3f, 1.3f, 6, Dark); M.Tube(FVector(-2, S * 14, -3.6f), FVector(2.4f, S * 14, -3.8f), 1.2f, 1.2f, 6, Dark); M.Tube(FVector(2.4f, S * 14, -3.6f), FVector(-3, S * 14, -9), 1.3f, .6f, 6, Dark);
		}
		M.Tube(FVector(-11, 0, 12), FVector(-11, 0, 19), 3.4f, 3, 12, Red); M.Tube(FVector(11, 0, 12), FVector(11, 0, 19), 3.4f, 3, 12, FColor(60, 110, 190));
	}
	else if (N == TEXT("CarSteering"))
	{
		Ring(24.f, 2.8f, 26, true, [&](int32) { return Wood; });
		for (int32 i = 0; i < 3; ++i) M.Tube(FVector(0, 0, -1), FRotator(0, i * 120.f + 90.f, 0).Vector() * 23.f, 2.4f, 1.8f, 8, Steel);
		M.Blob(FVector(0, 0, .5f), FVector(7, 7, 4), Red);
	}
	else if (N == TEXT("Getaway"))   // the hunters' truck. It has seen better days
	{
		const FColor Paint(190, 74, 46), PaintDark(150, 54, 36), Glass(120, 176, 196, 40), Rust(132, 82, 52);
		for (const float Y : {-40.f, 40.f})
		{
			M.SoftTube(FVector(-160, Y, 72), FVector(30, Y, 72), 27, 28, Paint);
			M.SoftTube(FVector(30, Y, 74), FVector(150, Y, 74), 29, 26, Paint);
		}
		M.SoftBall(FVector(96, 0, 82), FVector(66, 60, 28), Paint);
		M.SoftBall(FVector(-112, 0, 112), FVector(52, 44, 27), PaintDark); M.AsPaint();
		for (const float Y : {-60.f, 60.f}) { M.SoftBall(FVector(-70, Y * 1.1f, 78), FVector(17, 10, 10), Rust); M.AsPaint(); }
		M.Melt(9.f, 4.2f);
		// The cab: a roof on posts, with glass all around.
		M.Box(FVector(0, 0, 97), FVector(54, 57, 9), Paint);
		M.Box(FVector(0, 0, 165), FVector(50, 55, 6), Paint);
		for (const float S : {-1.f, 1.f})
		{
			for (const float X : {-46.f, -2.f, 44.f}) M.Tube(FVector(X * 1.06f, S * 53, 100), FVector(X, S * 49, 164), 5, 5, 10, Paint);
			M.Tube(FVector(-20, S * 58, 98), FVector(-34, S * 58, 98), 2.4f, 2.4f, 8, Steel);
		}
		// The bed at the back, with walls of planks.
		for (const float S : {-1.f, 1.f}) for (int32 i = 0; i < 2; ++i) M.Box(FVector(-110, S * 62, 112 + i * 21), FVector(60, 3, 8), i ? Wood : FLowPoly::Shade(Wood, -.12f));
		for (int32 i = 0; i < 2; ++i) M.Box(FVector(-171, 0, 112 + i * 21), FVector(3, 62, 8), i ? Wood : FLowPoly::Shade(Wood, -.12f));
		for (const float X : {-168.f, -54.f}) for (const float S : {-1.f, 1.f}) M.Tube(FVector(X, S * 60, 92), FVector(X, S * 60, 148), 4.4f, 4.f, 8, FLowPoly::Shade(Wood, -.25f));
		M.Tube(FVector(172, -66, 58), FVector(172, 66, 58), 7.5f, 7.5f, 12, Steel); M.Tube(FVector(-184, -60, 56), FVector(-184, 60, 56), 6, 6, 12, Steel);
		for (const float S : {-1.f, 1.f})
		{
			M.Blob(FVector(171, S * 44, 86), FVector(7, 13, 13), Steel); M.Blob(FVector(175, S * 44, 86), FVector(6, 10, 10), FColor(255, 238, 170));
			M.Blob(FVector(-187, S * 48, 78), FVector(4, 7, 7), Red);
			M.Tube(FVector(44, S * 62, 128), FVector(48, S * 82, 134), 1.6f, 1.6f, 6, Dark); M.Blob(FVector(48, S * 85, 138), FVector(3, 7, 9), Steel);
			// Somebody thought antlers on the hood were a good idea.
			M.Tube(FVector(150, S * 6, 104), FVector(146, S * 30, 132), 3.6f, 3, 8, Cream); M.Tube(FVector(146, S * 30, 132), FVector(138, S * 34, 162), 3, 1.4f, 8, Cream); M.Tube(FVector(147, S * 24, 125), FVector(158, S * 32, 146), 2.4f, 1.2f, 8, Cream);
		}
		for (int32 i = -2; i <= 2; ++i) M.Tube(FVector(169, i * 12.f, 70), FVector(169, i * 12.f, 94), 2.6f, 2.6f, 8, Dark);
		M.Tube(FVector(-186, 40, 40), FVector(-150, 40, 44), 4.4f, 4.4f, 10, Dark);
		const int32 Block = M.Verts.Num();   // what bodies and darts bump into: two rounded boxes inside the drawn body
		M.Box(FVector(-6, 0, 74), FVector(160, 60, 30), PaintDark);
		M.Solid(Block);
		const int32 Cabin = M.Verts.Num();
		M.Box(FVector(-1, 0, 130), FVector(44, 48, 35), Glass);
		M.Solid(Cabin);
	}
	else if (N == TEXT("SparkStar") || N == TEXT("SparkBlue"))   // a fat little star, facing X
	{
		const bool bBlue = N == TEXT("SparkBlue");
		const FColor Out = bBlue ? FColor(40, 170, 230) : FColor(255, 176, 30), In = bBlue ? FColor(190, 244, 255) : FColor(255, 240, 150);
		for (int32 i = 0; i < 10; ++i)
		{
			auto Tip = [](int32 k, float Big) { const float A = k * PI / 5.f + PI / 2.f, R = (k & 1 ? 4.6f : 10.f) * Big; return FVector(0, FMath::Cos(A) * R, FMath::Sin(A) * R); };
			for (const float S : {-1.f, 1.f})
			{
				M.Tri(FVector(S * 3.4f, 0, 0), Tip(i, 1), Tip(i + 1, 1), FVector::ZeroVector, Out);
				M.Tri(FVector(S * 4.2f, 0, 0), Tip(i, .58f) + FVector(S * 2.2f, 0, 0), Tip(i + 1, .58f) + FVector(S * 2.2f, 0, 0), FVector::ZeroVector, In);
			}
		}
	}
	else return false;
	return true;
}
