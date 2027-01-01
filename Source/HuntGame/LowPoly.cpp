#include "LowPoly.h"
#include "HuntLooks.h"
#include "WildWorld.h"
#include "HuntGame.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Styling/SlateBrush.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpression.h"
#include "PhysicsEngine/BodySetup.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "StaticMeshAttributes.h"
#include "Async/ParallelFor.h"

/** At the volcano the hunters are wizards: they look and sound different, but play by the same rules. */
static FName Costume(FName Name)
{
	if (AWildWorld::Kind != EWild::Ruins) return Name;
	static const TMap<FName, FName> Wizard = {{"HunterTorso", "WizardTorso"}, {"HunterHead", "WizardHead"}, {"HunterArms", "WizardArms"}, {"HunterThigh", "WizardThigh"}, {"HunterShin", "WizardShin"}, {"Rifle", "Staff"}, {"Dart", "Spell"}, {"Tent", "WizardTent"}, {"S_Shot", "S_Spell"}};
	const FName* Other = Wizard.Find(Name);
	return Other ? *Other : Name;
}

static FColor Mix(FColor A, FColor B, float T)
{
	auto L = [T](uint8 X, uint8 Y) { return uint8(FMath::Clamp(FMath::RoundToInt32(FMath::Lerp(float(X), float(Y), T)), 0, 255)); };
	return FColor(L(A.R, B.R), L(A.G, B.G), L(A.B, B.B), A.A);
}

void FLowPoly::Tri(FVector A, FVector B, FVector C, const FVector& Inside, FColor Color)
{
	if (((B - A) ^ (C - A)).SizeSquared() < 1e-4f) return;
	if ((Normal(A, B, C) | ((A + B + C) / 3.f - Inside)) < 0.f) Swap(B, C);
	const FVector N = Normal(A, B, C);
	Verts.Append({A, B, C});
	Norms.Append({N, N, N});
	Colors.Append({Color, Color, Color});
}

void FLowPoly::Quad(const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& Inside, FColor Color)
{
	Tri(A, B, C, Inside, Color);
	Tri(A, C, D, Inside, Color);
}

void FLowPoly::Smooth(const FVector (&P)[3], const FVector (&N)[3], const FColor (&C)[3])
{
	if (((P[1] - P[0]) ^ (P[2] - P[0])).SizeSquared() < 1e-6f) return;
	const bool bTurn = (Normal(P[0], P[1], P[2]) | (N[0] + N[1] + N[2])) < 0.f;
	for (const int32 i : {0, bTurn ? 2 : 1, bTurn ? 1 : 2}) { Verts.Add(P[i]); Norms.Add(N[i]); Colors.Add(C[i]); }
}

void FLowPoly::Sheet(TFunctionRef<FVector(float, float)> Shape, int32 CountU, int32 CountV, const FVector& Inside, TFunctionRef<FColor(float, float)> Paint)
{
	auto Facing = [&](float U, float V)
	{
		U = FMath::Clamp(U, .002f, .998f); V = FMath::Clamp(V, .002f, .998f);
		return ((Shape(U + .002f, V) - Shape(U - .002f, V)) ^ (Shape(U, V + .002f) - Shape(U, V - .002f))).GetSafeNormal();
	};
	const float Sign = (Facing(.5f, .5f) | (Shape(.5f, .5f) - Inside)) < 0.f ? -1.f : 1.f;
	TArray<FVector> P, N; TArray<FColor> C;
	for (int32 i = 0; i <= CountU; ++i) for (int32 j = 0; j <= CountV; ++j)
	{
		const float U = float(i) / CountU, V = float(j) / CountV;
		P.Add(Shape(U, V)); N.Add(Facing(U, V) * Sign); C.Add(Paint(U, V));
	}
	const int32 Row = CountV + 1;
	for (int32 i = 0; i < CountU; ++i) for (int32 j = 0; j < CountV; ++j)
	{
		const int32 A = i * Row + j, B = A + 1, D = A + Row, E = D + 1;
		Smooth({P[A], P[B], P[E]}, {N[A], N[B], N[E]}, {C[A], C[B], C[E]});
		Smooth({P[A], P[E], P[D]}, {N[A], N[E], N[D]}, {C[A], C[E], C[D]});
	}
}

void FLowPoly::Tube(const FVector& A, const FVector& B, float RadiusA, float RadiusB, int32 Sides, FColor Color)
{
	Sides = FMath::Max(6, Sides * 2);
	const FVector Axis = (B - A).GetSafeNormal();
	FVector U, V;
	Axis.FindBestAxisVectors(U, V);
	const float Slope = (RadiusA - RadiusB) / FMath::Max(1.f, FVector::Dist(A, B));
	const FColor C[3] = {Color, Color, Color};
	for (int32 i = 0; i < Sides; ++i)
	{
		const float T0 = 2.f * PI * i / Sides, T1 = 2.f * PI * (i + 1) / Sides;
		const FVector D0 = U * FMath::Cos(T0) + V * FMath::Sin(T0), D1 = U * FMath::Cos(T1) + V * FMath::Sin(T1);
		const FVector N0 = (D0 + Axis * Slope).GetSafeNormal(), N1 = (D1 + Axis * Slope).GetSafeNormal();
		const FVector A0 = A + D0 * RadiusA, A1 = A + D1 * RadiusA, B0 = B + D0 * RadiusB, B1 = B + D1 * RadiusB;
		Smooth({A0, A1, B1}, {N0, N1, N1}, C);
		Smooth({A0, B1, B0}, {N0, N1, N0}, C);
		Smooth({A, A0, A1}, {-Axis, -Axis, -Axis}, C);
		Smooth({B, B0, B1}, {Axis, Axis, Axis}, C);
	}
}

void FLowPoly::Trunk(const TArray<FVector4>& Points, float Roots, FColor Color, int32 Seed)
{
	const int32 Sides = 20, Rows = 16, Last = Points.Num() - 1;
	auto Shape = [&](float U, float V)
	{
		const float Along = FMath::Pow(FMath::Clamp(V, 0.f, 1.f), 1.5f) * Last;   // more rows near the ground
		const int32 i = FMath::Min(int32(Along), Last - 1);
		const float T = Along - i, T2 = T * T, T3 = T2 * T;
		const FVector4 P0 = Points[FMath::Max(i - 1, 0)], P1 = Points[i], P2 = Points[i + 1], P3 = Points[FMath::Min(i + 2, Last)];
		const FVector4 P = (P1 * 2.f + (P2 - P0) * T + (P0 * 2.f - P1 * 5.f + P2 * 4.f - P3) * T2 + (P1 * 3.f - P0 - P2 * 3.f + P3) * T3) * .5f;
		const float A = U * 2.f * PI, Low = FMath::Exp(-FMath::Max(0.f, float(P.Z) + 8.f) / 30.f);
		const float R = P.W * (1.f + Low * Roots * (.55f + .45f * FMath::Cos(A * 5.f + Seed)) + .045f * FMath::Sin(A * 3.f + Seed + P.Z * .012f));
		return FVector(P.X + FMath::Cos(A) * R, P.Y + FMath::Sin(A) * R, P.Z);
	};
	Sheet(Shape, Sides, Rows, FMath::Lerp(FVector(Points[0]), FVector(Points[Last]), FMath::Pow(.5f, 1.5f)), [&](float U, float V)
	{
		// Soft streaks of bark, darker at the ground.
		return Shade(Color, .1f * FMath::Sin(U * 2.f * PI * 6.f + 5.f * V + Seed) + .06f * FMath::Sin(U * 2.f * PI * 2.f + 9.f * V) - .28f * FMath::Exp(-V * 12.f));
	});
	const int32 Cuts[] = {0, 3, 5, 8, 12, 16};
	for (int32 c = 0; c < 5; ++c)
	{
		TArray<FVector> Hull;
		for (int32 i = 0; i < Sides; i += 2) for (const int32 Row : {Cuts[c], Cuts[c + 1]}) Hull.Add(Shape(float(i) / Sides, float(Row) / Rows));
		Hulls.Add(MoveTemp(Hull));
	}
}

void FLowPoly::Blob(const FVector& Center, const FVector& Radii, FColor Color, float Jitter, int32 Seed, FRotator Rot)
{
	static const float X = .525731f, Z = .850651f;
	static const FVector P[12] = {{-X,0,Z},{X,0,Z},{-X,0,-Z},{X,0,-Z},{0,Z,X},{0,Z,-X},{0,-Z,X},{0,-Z,-X},{Z,X,0},{-Z,X,0},{Z,-X,0},{-Z,-X,0}};
	static const int32 F[20][3] = {{0,4,1},{0,9,4},{9,5,4},{4,5,8},{4,8,1},{8,10,1},{8,3,10},{5,3,8},{5,2,3},{2,7,3},{7,10,3},{7,6,10},{7,11,6},{11,0,6},{0,1,6},{6,1,10},{9,0,11},{9,11,2},{9,2,5},{7,2,11}};
	const FVector Off(Seed * 3.17f + .3f, Seed * 1.71f + .6f, Seed * 2.33f + .1f);
	auto Place = [&](const FVector& N) { return N * Radii * (1.f + (Jitter > 0.f ? Jitter * 1.6f * FMath::PerlinNoise3D(N * 1.25f + Off) : 0.f)); };
	auto Facing = [&](const FVector& N)
	{
		FVector U, V;
		N.FindBestAxisVectors(U, V);
		const FVector D = (Place((N + U * .02f).GetSafeNormal()) - Place((N - U * .02f).GetSafeNormal())) ^ (Place((N + V * .02f).GetSafeNormal()) - Place((N - V * .02f).GetSafeNormal()));
		return D.GetSafeNormal() * ((D | N) < 0.f ? -1.f : 1.f);
	};
	TArray<FVector> Dirs;
	for (const auto& T : F) Dirs.Append({P[T[0]], P[T[1]], P[T[2]]});
	const float Biggest = Radii.GetMax();
	for (int32 Level = Biggest < 25.f ? 2 : 3; Level > 0; --Level)
	{
		TArray<FVector> Finer;
		for (int32 i = 0; i < Dirs.Num(); i += 3)
		{
			const FVector A = Dirs[i], B = Dirs[i + 1], C = Dirs[i + 2], AB = (A + B).GetSafeNormal(), BC = (B + C).GetSafeNormal(), CA = (C + A).GetSafeNormal();
			Finer.Append({A, AB, CA, AB, B, BC, CA, BC, C, AB, BC, CA});
		}
		Dirs = MoveTemp(Finer);
	}
	for (int32 i = 0; i < Dirs.Num(); i += 3)
	{
		FVector Where[3], Out[3]; FColor C[3];
		for (int32 k = 0; k < 3; ++k)
		{
			Where[k] = Center + Rot.RotateVector(Place(Dirs[i + k]));
			Out[k] = Rot.RotateVector(Facing(Dirs[i + k]));
			C[k] = Jitter > 0.f ? Shade(Color, .22f * FMath::PerlinNoise3D(Dirs[i + k] * 2.3f + Off) + .08f * Out[k].Z) : Color;
		}
		Smooth(Where, Out, C);
	}
}

void FLowPoly::Box(const FVector& Center, const FVector& H, FColor Color, FRotator Rot)
{
	// Every edge is rounded off.
	const float R = FMath::Min(H.GetMin() * .6f, 7.f);
	const FVector Core = H - FVector(R);
	for (int32 Axis = 0; Axis < 3; ++Axis) for (const float Side : {-1.f, 1.f})
	{
		const int32 I = (Axis + 1) % 3, J = (Axis + 2) % 3;
		auto Point = [&](int32 A, int32 B, FVector& Out)
		{
			auto Step = [&](int32 K, int32 Which) { const double At[] = {-H[Which], -H[Which] + R * .6f, -Core[Which], Core[Which], H[Which] - R * .6f, H[Which]}; return At[K]; };
			FVector P;
			P[Axis] = Side * H[Axis]; P[I] = Step(A, I); P[J] = Step(B, J);
			const FVector Near(FMath::Clamp(P.X, -Core.X, Core.X), FMath::Clamp(P.Y, -Core.Y, Core.Y), FMath::Clamp(P.Z, -Core.Z, Core.Z));
			Out = (P - Near).GetSafeNormal();
			P = Center + Rot.RotateVector(Near + Out * R);
			Out = Rot.RotateVector(Out);
			return P;
		};
		const FColor C[3] = {Color, Color, Color};
		for (int32 A = 0; A < 5; ++A) for (int32 B = 0; B < 5; ++B)
		{
			FVector N[4];
			const FVector P0 = Point(A, B, N[0]), P1 = Point(A + 1, B, N[1]), P2 = Point(A + 1, B + 1, N[2]), P3 = Point(A, B + 1, N[3]);
			Smooth({P0, P1, P2}, {N[0], N[1], N[2]}, C);
			Smooth({P0, P2, P3}, {N[0], N[2], N[3]}, C);
		}
	}
}

void FLowPoly::Melt(float Blend, float Cell)
{
	auto One = [](const FClay& S, const FVector& P) -> float
	{
		if (S.bBall)
		{
			const FVector Q = S.Turn.UnrotateVector(P - S.A);
			const float K = (Q / S.B).Size(), G = (Q / (S.B * S.B)).Size();
			return G > 1e-5f ? K * (K - 1.f) / G : -float(S.B.GetMin());
		}
		const FVector Line = S.B - S.A;
		const float T = FMath::Clamp(((P - S.A) | Line) / FMath::Max(1e-3f, Line.SizeSquared()), 0.f, 1.f);
		return FVector::Dist(P, S.A + Line * T) - FMath::Lerp(S.RadiusA, S.RadiusB, T);
	};
	auto Dist = [&](const FVector& P)
	{
		float D = 1e6f;
		for (const FClay& S : Clay) if (!S.bPaint)
		{
			const float E = One(S, P), H = FMath::Max(Blend - FMath::Abs(D - E), 0.f) / Blend;
			D = FMath::Min(D, E) - H * H * Blend * .25f;
		}
		return D;
	};
	auto Gradient = [&](const FVector& P)
	{
		const float E = .4f;
		return FVector(Dist(P + FVector(E, 0, 0)) - Dist(P - FVector(E, 0, 0)), Dist(P + FVector(0, E, 0)) - Dist(P - FVector(0, E, 0)), Dist(P + FVector(0, 0, E)) - Dist(P - FVector(0, 0, E))).GetSafeNormal(1e-8f, FVector::UpVector);
	};
	auto Colour = [&](const FVector& P)
	{
		float Near = 1e6f, Sum = 0.f;
		for (const FClay& S : Clay) if (!S.bPaint) Near = FMath::Min(Near, One(S, P));
		FVector C(0);
		for (const FClay& S : Clay) if (!S.bPaint) { const float W = FMath::Exp((Near - One(S, P)) / (Cell * .16f)); C += FVector(S.Color.R, S.Color.G, S.Color.B) * W; Sum += W; }
		C /= Sum;
		for (const FClay& S : Clay) if (S.bPaint) C = FMath::Lerp(C, FVector(S.Color.R, S.Color.G, S.Color.B), 1.f - FMath::SmoothStep(-Cell * .35f, Cell * .35f, One(S, P)));
		return FColor(uint8(C.X), uint8(C.Y), uint8(C.Z));
	};

	FBox Room(ForceInit);
	for (const FClay& S : Clay) if (!S.bPaint)
	{
		if (S.bBall) { Room += S.A + FVector(S.B.GetMax()); Room += S.A - FVector(S.B.GetMax()); }
		else { Room += FBox(S.A - FVector(S.RadiusA), S.A + FVector(S.RadiusA)); Room += FBox(S.B - FVector(S.RadiusB), S.B + FVector(S.RadiusB)); }
	}
	Room = Room.ExpandBy(Blend * .25f + Cell * 2.f);
	const FIntVector N(FMath::CeilToInt32(Room.GetSize().X / Cell) + 1, FMath::CeilToInt32(Room.GetSize().Y / Cell) + 1, FMath::CeilToInt32(Room.GetSize().Z / Cell) + 1);
	auto Id = [&](int32 X, int32 Y, int32 Z) { return X + N.X * (Y + N.Y * Z); };
	auto At = [&](int32 X, int32 Y, int32 Z) { return Room.Min + FVector(X, Y, Z) * Cell; };
	TArray<float> D;
	D.SetNumUninitialized(N.X * N.Y * N.Z);
	ParallelFor(N.Z, [&](int32 Z) { for (int32 Y = 0; Y < N.Y; ++Y) for (int32 X = 0; X < N.X; ++X) D[Id(X, Y, Z)] = Dist(At(X, Y, Z)); });

	// One corner in every cell that the surface runs through, pulled onto the surface.
	TArray<int32> Corner;
	Corner.Init(INDEX_NONE, D.Num());
	TArray<FVector> P, Out; TArray<FColor> C;
	for (int32 Z = 0; Z < N.Z - 1; ++Z) for (int32 Y = 0; Y < N.Y - 1; ++Y) for (int32 X = 0; X < N.X - 1; ++X)
	{
		FVector Sum(0); int32 Count = 0;
		for (int32 A = 0; A < 8; ++A) for (int32 Bit = 1; Bit < 8; Bit <<= 1)
		{
			if (A & Bit) continue;
			const int32 B = A | Bit;
			const FIntVector IA(X + (A & 1), Y + ((A >> 1) & 1), Z + (A >> 2)), IB(X + (B & 1), Y + ((B >> 1) & 1), Z + (B >> 2));
			const float DA = D[Id(IA.X, IA.Y, IA.Z)], DB = D[Id(IB.X, IB.Y, IB.Z)];
			if ((DA < 0.f) == (DB < 0.f)) continue;
			Sum += FMath::Lerp(At(IA.X, IA.Y, IA.Z), At(IB.X, IB.Y, IB.Z), DA / (DA - DB));
			++Count;
		}
		if (!Count) continue;
		Corner[Id(X, Y, Z)] = P.Add(Sum / Count);
	}
	Out.SetNum(P.Num()); C.SetNum(P.Num());
	ParallelFor(P.Num(), [&](int32 i)
	{
		for (int32 Pull = 0; Pull < 2; ++Pull) P[i] -= Gradient(P[i]) * FMath::Clamp(Dist(P[i]), -Cell * .5f, Cell * .5f);
		Out[i] = Gradient(P[i]);
		C[i] = Colour(P[i]);
	});
	for (int32 Z = 1; Z < N.Z - 1; ++Z) for (int32 Y = 1; Y < N.Y - 1; ++Y) for (int32 X = 1; X < N.X - 1; ++X)
	{
		const bool bIn = D[Id(X, Y, Z)] < 0.f;
		for (int32 Axis = 0; Axis < 3; ++Axis)
		{
			if (bIn == (D[Id(X + (Axis == 0), Y + (Axis == 1), Z + (Axis == 2))] < 0.f)) continue;
			const FIntVector U(Axis == 1, Axis == 2, Axis == 0), V(Axis == 2, Axis == 0, Axis == 1);
			const int32 Q[4] = {Corner[Id(X, Y, Z)], Corner[Id(X - U.X, Y - U.Y, Z - U.Z)], Corner[Id(X - U.X - V.X, Y - U.Y - V.Y, Z - U.Z - V.Z)], Corner[Id(X - V.X, Y - V.Y, Z - V.Z)]};
			if (Q[0] < 0 || Q[1] < 0 || Q[2] < 0 || Q[3] < 0) continue;
			Smooth({P[Q[0]], P[Q[1]], P[Q[2]]}, {Out[Q[0]], Out[Q[1]], Out[Q[2]]}, {C[Q[0]], C[Q[1]], C[Q[2]]});
			Smooth({P[Q[0]], P[Q[2]], P[Q[3]]}, {Out[Q[0]], Out[Q[2]], Out[Q[3]]}, {C[Q[0]], C[Q[2]], C[Q[3]]});
		}
	}
	Clay.Reset();
}

void FLowPoly::Card(ELeaf Leaf, const FVector& Center, const FVector& Side, const FVector& Up, FColor Color, const FVector& PlantMiddle)
{
	struct FArea { float X, Y, Z, W; };
	static const FArea Areas[] = {{0, 0, .5f, .5f}, {.5f, 0, 1, .5f}, {0, .5f, .5f, 1}, {.5f, .5f, .75f, .75f}, {.75f, .5f, 1, .75f}, {.5f, .75f, .75f, 1}, {.75f, .75f, 1, 1}};
	const FArea A = Areas[int32(Leaf)];
	FCard C;
	C.Color = Color;
	const FVector Corners[4] = {Center - Side + Up, Center + Side + Up, Center + Side - Up, Center - Side - Up};
	const FVector2f UVs[4] = {{A.X, A.Y}, {A.Z, A.Y}, {A.Z, A.W}, {A.X, A.W}};
	for (int32 i = 0; i < 4; ++i)
	{
		C.P[i] = Corners[i];
		C.UV[i] = UVs[i];
		C.N[i] = (Corners[i] - PlantMiddle).GetSafeNormal(1e-4f, FVector::UpVector);
	}
	Cards.Add(C);
}

void FLowPoly::Lattice(const FVector2D& Low, float Cell, int32 Nx, int32 Ny, int32 Cut, TArray<FVector>& V, TArray<int32>& T, bool bDown,
	TFunctionRef<float(float, float)> Z, TFunctionRef<bool(const FVector2D&)> Fine, TFunctionRef<bool(const FVector2D&)> Wanted)
{
	auto At = [&](float X, float Y) { return Low + FVector2D(X, Y) * Cell; };
	TArray<uint8> Kind;   // of every square: 0 is left out, 1 whole, 2 cut
	Kind.SetNumZeroed(Nx * Ny);
	TArray<uint8> Corner;
	Corner.SetNumUninitialized((Nx + 1) * (Ny + 1));
	for (int32 X = 0; X <= Nx; ++X) for (int32 Y = 0; Y <= Ny; ++Y) { const FVector2D P = At(X, Y); Corner[X * (Ny + 1) + Y] = (Wanted(P) ? 1 : 0) | (Cut > 1 && Fine(P) ? 2 : 0); }
	for (int32 X = 0; X < Nx; ++X) for (int32 Y = 0; Y < Ny; ++Y)
	{
		const int32 A = X * (Ny + 1) + Y, All = Corner[A] | Corner[A + 1] | Corner[A + Ny + 1] | Corner[A + Ny + 2];
		Kind[X * Ny + Y] = All & 1 ? (All & 2 ? 2 : 1) : 0;
	}
	auto IsWhole = [&](int32 X, int32 Y) { return X >= 0 && Y >= 0 && X < Nx && Y < Ny && Kind[X * Ny + Y] == 1; };
	TMap<int64, int32> Made;
	// Corners are counted in small squares.
	auto Point = [&](int32 I, int32 J)
	{
		const int64 Key = int64(I) * (int64(Ny) * Cut + 1) + J;
		if (const int32* Old = Made.Find(Key)) return *Old;
		const int32 X = I / Cut, Y = J / Cut, Dx = I % Cut, Dy = J % Cut;
		const FVector2D P = At(float(I) / Cut, float(J) / Cut);
		float High = Z(P.X, P.Y);
		// On the side of a whole square the corner lies exactly on that side.
		if (Dx && !Dy && (IsWhole(X, Y) || IsWhole(X, Y - 1))) { const FVector2D A = At(X, Y), B = At(X + 1, Y); High = FMath::Lerp(Z(A.X, A.Y), Z(B.X, B.Y), float(Dx) / Cut); }
		if (Dy && !Dx && (IsWhole(X, Y) || IsWhole(X - 1, Y))) { const FVector2D A = At(X, Y), B = At(X, Y + 1); High = FMath::Lerp(Z(A.X, A.Y), Z(B.X, B.Y), float(Dy) / Cut); }
		return Made.Add(Key, V.Add(FVector(P, High)));
	};
	auto Tri = [&](int32 A, int32 B, int32 D) { if ((Normal(V[A], V[B], V[D]).Z < 0) != bDown) Swap(B, D); T.Append({A, B, D}); };
	for (int32 X = 0; X < Nx; ++X) for (int32 Y = 0; Y < Ny; ++Y)
	{
		const int32 Sort = Kind[X * Ny + Y], Parts = Sort == 2 ? Cut : 1, Step = Cut / Parts;
		if (!Sort) continue;
		for (int32 i = 0; i < Parts; ++i) for (int32 j = 0; j < Parts; ++j)
		{
			const int32 I = X * Cut + i * Step, J = Y * Cut + j * Step;
			const int32 A = Point(I, J), B = Point(I + Step, J), D = Point(I + Step, J + Step), E = Point(I, J + Step);
			if ((X + Y + i + j) & 1) { Tri(A, B, D); Tri(A, D, E); } else { Tri(A, B, E); Tri(B, D, E); }
		}
	}
}

void FLowPoly::Crown(ELeaf Leaf, const FVector& Center, const FVector& Radii, int32 Count, float Size, FColor Color, int32 Seed)
{
	FRandomStream R(Seed);
	for (int32 i = 0; i < Count; ++i)
	{
		// Spread evenly over a ball, then shaken a little.
		const float Z = 1.f - 2.f * (i + .5f) / Count, T = i * 2.39996f + R.FRandRange(-.3f, .3f), Flat = FMath::Sqrt(1.f - Z * Z);
		const FVector Out(FMath::Cos(T) * Flat, FMath::Sin(T) * Flat, Z);
		const float Depth = R.FRandRange(.7f, 1.f);
		const FVector Facing = (Out + R.GetUnitVector() * .65f).GetSafeNormal();
		FVector U, V;
		Facing.FindBestAxisVectors(U, V);
		U = U.RotateAngleAxis(R.FRandRange(0.f, 360.f), Facing);
		V = Facing ^ U;
		// Sunny on top, shady underneath and inside.
		FColor C = Shade(Color, Out.Z * .2f - (1.f - Depth) * .9f + R.FRandRange(-.09f, .09f));
		C.A = 150;
		const float Half = Size * R.FRandRange(.42f, .58f);
		Card(Leaf, Center + Out * Radii * Depth, U * Half, V * Half, C, Center - FVector(0, 0, Radii.Z * .35f));
	}
}

void FLowPoly::Solid(int32 First, float Gap)
{
	TArray<FVector> Points;
	for (int32 i = First; i < Verts.Num(); ++i)
		if (!Points.ContainsByPredicate([&](const FVector& P) { return FVector::DistSquared(P, Verts[i]) < Gap * Gap; })) Points.Add(Verts[i]);
	if (Points.Num() > 3) Hulls.Add(MoveTemp(Points));
}

FColor FLowPoly::Shade(FColor C, float Amount)
{
	auto S = [Amount](uint8 V) { return uint8(FMath::Clamp(V * (1.f + Amount), 0.f, 255.f)); };
	return FColor(S(C.R), S(C.G), S(C.B), C.A);
}

UHuntArt* UHuntArt::Get(const UObject* Context)
{
	UGameInstance* GI = UGameplayStatics::GetGameInstance(Context);
	return GI ? GI->GetSubsystem<UHuntArt>() : nullptr;
}

void UHuntArt::ConnectWind(UMaterial* M, UMaterialExpression* Wind)
{
#if WITH_EDITOR
	M->GetEditorOnlyData()->WorldPositionOffset.Connect(0, Wind);
#endif
}

UStaticMesh* UHuntArt::Build(const FLowPoly& Data, FName MaterialName)
{
	FMeshDescription MD;
	FStaticMeshAttributes Attr(MD);
	Attr.Register();
	TArray<FName> Slots;
	auto NewGroup = [&](FName Name)
	{
		const FPolygonGroupID Id = MD.CreatePolygonGroup();
		Attr.GetPolygonGroupMaterialSlotNames()[Id] = Name;
		Slots.Add(Name);
		return Id;
	};
	auto Pos = Attr.GetVertexPositions();
	auto Normals = Attr.GetVertexInstanceNormals();
	auto Tangents = Attr.GetVertexInstanceTangents();
	auto Signs = Attr.GetVertexInstanceBinormalSigns();
	auto Cols = Attr.GetVertexInstanceColors();
	auto UVs = Attr.GetVertexInstanceUVs();
	const FPolygonGroupID Group = Data.Colors.Num() ? NewGroup(MaterialName) : FPolygonGroupID();
	// Triangles share their corners wherever place, direction and colour are the same.
	TMap<TTuple<FIntVector, FIntVector, uint32>, FVertexInstanceID> Shared;
	for (int32 T = 0; T < Data.Colors.Num(); T += 3)
	{
		TArray<FVertexInstanceID, TInlineAllocator<3>> Ids;
		for (int32 i = T; i < T + 3; ++i)
		{
			const FVector P = Data.Verts[i] * 200.f, N = Data.Norms[i], Q = N * 500.f;
			FVertexInstanceID& Id = Shared.FindOrAdd(MakeTuple(FIntVector(FMath::RoundToInt32(P.X), FMath::RoundToInt32(P.Y), FMath::RoundToInt32(P.Z)), FIntVector(FMath::RoundToInt32(Q.X), FMath::RoundToInt32(Q.Y), FMath::RoundToInt32(Q.Z)), Data.Colors[i].DWColor()), FVertexInstanceID(INDEX_NONE));
			if (Id == FVertexInstanceID(INDEX_NONE))
			{
				const FVertexID Vert = MD.CreateVertex();
				Pos[Vert] = FVector3f(Data.Verts[i]);
				Id = MD.CreateVertexInstance(Vert);
				FVector U, V;
				N.FindBestAxisVectors(U, V);
				Normals[Id] = FVector3f(N);
				Tangents[Id] = FVector3f(U);
				Signs[Id] = 1.f;
				Cols[Id] = FVector4f(FLinearColor(Data.Colors[i]));
			}
			Ids.Add(Id);
		}
		if (Ids[0] != Ids[1] && Ids[1] != Ids[2] && Ids[2] != Ids[0]) MD.CreateTriangle(Group, Ids);
	}
	const FPolygonGroupID Leaves = Data.Cards.Num() ? NewGroup(Data.CardMaterial) : FPolygonGroupID();
	for (const FLowPoly::FCard& C : Data.Cards)
	{
		// Light gathers at the tips and on top. Underneath, and where blades leave the ground, it is darker and cooler.
		const float Foot = FMath::Min(FMath::Min(C.P[0].Z, C.P[1].Z), FMath::Min(C.P[2].Z, C.P[3].Z)), Head = FMath::Max(FMath::Max(C.P[0].Z, C.P[1].Z), FMath::Max(C.P[2].Z, C.P[3].Z));
		const bool bBlades = Foot < 12.f && Head - Foot > 40.f && C.N[0].Z > .8f;
		FVertexInstanceID Ids[4];
		for (int32 i = 0; i < 4; ++i)
		{
			const FVertexID Vert = MD.CreateVertex();
			Pos[Vert] = FVector3f(C.P[i]);
			Ids[i] = MD.CreateVertexInstance(Vert);
			Normals[Ids[i]] = FVector3f(C.N[i]);
			const FVector Along = (C.P[1] - C.P[0]).GetSafeNormal();
			Tangents[Ids[i]] = FVector3f((Along - C.N[i] * (Along | C.N[i])).GetSafeNormal(1e-4f, FVector::ForwardVector));
			Signs[Ids[i]] = 1.f;
			const float Lit = bBlades ? float((C.P[i].Z - Foot) / (Head - Foot)) : Head - Foot < 12.f ? .75f : FMath::SmoothStep(-.75f, .85f, float(C.N[i].Z));
			const float Snowy = FMath::SmoothStep(145.f, 185.f, float(C.Color.B));   // white animals hide in white bushes
			const float Bright = FMath::Lerp(1.12f, FMath::Lerp(bBlades ? .58f : .7f, 1.13f, Lit), 1.f - .8f * Snowy), Warm = FMath::Lerp(-.05f, .04f, Lit);
			auto Part = [Bright](uint8 V, float Tint) { return uint8(FMath::Clamp(FMath::RoundToInt32(V * Bright * (1.f + Tint)), 0, 255)); };
			if (Data.CardMaterial != "M_Leaves") Cols[Ids[i]] = FVector4f(FLinearColor(C.Color));
			else Cols[Ids[i]] = FVector4f(FLinearColor(FColor(Part(C.Color.R, Warm), Part(C.Color.G, Warm * .5f), Part(C.Color.B, -Warm), C.Color.A)));
			UVs.Set(Ids[i], 0, C.UV[i]);
		}
		MD.CreateTriangle(Leaves, {Ids[0], Ids[1], Ids[2]});
		MD.CreateTriangle(Leaves, {Ids[0], Ids[2], Ids[3]});
	}

	UStaticMesh* Result = NewObject<UStaticMesh>(this, NAME_None, RF_Transient);
	for (const FName& Slot : Slots) Result->GetStaticMaterials().Add_GetRef(FStaticMaterial(Material(Slot), Slot)).UVChannelData = FMeshUVChannelInfo(1.f);
	UStaticMesh::FBuildMeshDescriptionsParams Params;
	Params.bFastBuild = true;
	Params.bMarkPackageDirty = false;
	Params.bCommitMeshDescription = false;
	Result->BuildFromMeshDescriptions({&MD}, Params);

	Result->CreateBodySetup();
	UBodySetup* Body = Result->GetBodySetup();
	Body->CollisionTraceFlag = CTF_UseSimpleAsComplex;
	Body->AggGeom.EmptyElements();
	for (const TArray<FVector>& Points : Data.Hulls)
	{
		FKConvexElem Hull;
		Hull.VertexData = Points;
		Hull.UpdateElemBox();
		Body->AggGeom.ConvexElems.Add(Hull);
	}
	Body->CreatePhysicsMeshes();
	return Result;
}

UMaterialInterface* UHuntArt::Material(FName Name)
{
	if (TObjectPtr<UMaterialInterface>* Found = Materials.Find(Name)) return *Found;
	UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Art/%s.%s"), *Name.ToString(), *Name.ToString()));
	if (!M) UE_LOG(LogHunt, Error, TEXT("Missing material %s"), *Name.ToString());
	Materials.Add(Name, M);
	return M;
}

UTexture2D* UHuntArt::Picture(FName Name)
{
	if (TObjectPtr<UTexture2D>* Found = Pictures.Find(Name)) return *Found;
	UTexture2D* T = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/UI/%s.%s"), *Name.ToString(), *Name.ToString()));
	if (!T) UE_LOG(LogHunt, Error, TEXT("Missing picture %s"), *Name.ToString());
	Pictures.Add(Name, T);
	return T;
}

const FSlateBrush* UHuntArt::Brush(FName Name, float Border, FLinearColor Tint)
{
	TSharedPtr<FSlateBrush>& B = Brushes.FindOrAdd(Name.ToString() + Tint.ToString());
	if (!B)
	{
		B = MakeShared<FSlateBrush>();
		UTexture2D* T = Picture(Name);
		B->SetResourceObject(T);
		if (T) B->ImageSize = FVector2D(T->GetSizeX(), T->GetSizeY());
		B->TintColor = Tint;
		B->DrawAs = Border > 0.f ? ESlateBrushDrawType::Box : ESlateBrushDrawType::Image;
		B->Margin = FMargin(Border);
	}
	return B.Get();
}

const FSlateBrush* UHuntArt::Icon(EIcon Which, float Size, FLinearColor Tint)
{
	const int32 N = int32(Which);
	TSharedPtr<FSlateBrush>& B = Brushes.FindOrAdd(FString::Printf(TEXT("Icon%d %.0f %s"), N, Size, *Tint.ToString()));
	if (!B)
	{
		B = MakeShared<FSlateBrush>(*Brush("T_Icons"));
		B->SetUVRegion(FBox2f(FVector2f(N % 4 * .25f, float(N / 4) / IconRows), FVector2f((N % 4 + 1) * .25f, float(N / 4 + 1) / IconRows)));
		B->ImageSize = FVector2D(Size);
		B->TintColor = Tint;
	}
	return B.Get();
}

USoundBase* UHuntArt::Sound(FName Name)
{
	if (TObjectPtr<USoundBase>* Found = Sounds.Find(Name)) return *Found;
	USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Sounds/%s.%s"), *Name.ToString(), *Name.ToString()));
	if (!S) UE_LOG(LogHunt, Error, TEXT("Missing sound %s"), *Name.ToString());
	Sounds.Add(Name, S);
	return S;
}

void UHuntArt::PlayAt(const UObject* Context, FName Name, const FVector& Where, float Volume, float Radius, float Pitch)
{
	TObjectPtr<USoundAttenuation>& Att = Attenuations.FindOrAdd(FMath::RoundToInt32(Radius));
	if (!Att)
	{
		Att = NewObject<USoundAttenuation>(this);
		Att->Attenuation.AttenuationShapeExtents = FVector(150.f);
		Att->Attenuation.FalloffDistance = Radius;
		Att->Attenuation.bSpatialize = true;
	}
	if (USoundBase* S = Sound(Costume(Name))) UGameplayStatics::PlaySoundAtLocation(Context, S, Where, Volume, Pitch, 0.f, Att);
}

void UHuntArt::Play2D(const UObject* Context, FName Name, float Volume)
{
	if (USoundBase* S = Sound(Name)) UGameplayStatics::PlaySound2D(Context, S, Volume);
}

UStaticMesh* UHuntArt::Mesh(FName Asked)
{
	FString Plain, Number;
	const bool bDressed = Asked.ToString().Split(TEXT("~"), &Plain, &Number);
	const int32 Look = bDressed ? FCString::Atoi(*Number) : 0;
	const FName Part = Costume(bDressed ? FName(*Plain) : Asked), Name = bDressed ? FName(*FString::Printf(TEXT("%s~%d"), *Part.ToString(), Look)) : Part;
	if (TObjectPtr<UStaticMesh>* Found = Meshes.Find(Name)) return *Found;

	FLowPoly M;
	FName Mat = "M_LowPoly";
	const FString N = Part.ToString();

	const FColor Fur(156, 98, 56), FurDark(112, 68, 40), Cream(226, 200, 164), Black(28, 24, 24), White(244, 240, 230), Antler(206, 178, 138);
	const FColor Bark(134, 98, 70), BarkDark(104, 76, 56), Wood(150, 108, 66), Metal(108, 114, 122), Orange(236, 112, 34), Skin(228, 176, 138);
	const bool bWizard = N.StartsWith(TEXT("Wizard"));
	if (Look > 0 && HuntLooks::BuildHunter(N, M, Look)) { UStaticMesh* Result = Build(M, Mat); Meshes.Add(Name, Result); return Result; }
	const FColor Olive = bWizard ? FColor(56, 76, 172) : FColor(86, 92, 56), Denim = bWizard ? FColor(48, 62, 140) : FColor(66, 78, 100);

	// ---- Trees and plants
	// Trunks and boughs are solid, leaves never are: darts and players pass through them.
	auto SolidTube = [&](const FVector& A, const FVector& B, float RA, float RB, int32 Sides, FColor C) { const int32 First = M.Verts.Num(); M.Tube(A, B, RA, RB, Sides, C); M.Solid(First); };
	if (BuildWildMesh(N, M, Mat)) {}
	else if (N.StartsWith(TEXT("Maple")))
	{
		const int32 V = FCString::Atoi(*N.Mid(5));
		const FColor Leaves[6] = {FColor(236, 122, 40), FColor(208, 66, 40), FColor(244, 184, 60), FColor(220, 98, 38), FColor(84, 58, 66), FColor(150, 72, 44)};
		const FColor L = Leaves[V % 6];
		FRandomStream R(V + 90);
		const bool bBurnt = V >= 4;   // these grow on the volcano
		M.Trunk({FVector4(0, 0, -60, 37), FVector4(3, 0, 130, 32), FVector4(10, -6, 330, 25), FVector4(3, 2, 520, 18), FVector4(-6, 8, 700, 9)}, .75f, bBurnt ? FColor(66, 54, 54) : Bark, V);
		for (int32 i = 0; i < 4; ++i)   // boughs, each carrying its own ball of leaves
		{
			const FVector D = FRotator(0, i * 90 + 20 + R.FRandRange(-12, 12), 0).Vector();
			const float Z = R.FRandRange(-25, 30);
			M.Tube(FVector(4, 0, 330 + i * 26), D * 95 + FVector(0, 0, 470 + Z), 13, 9, 5, BarkDark);
			M.Tube(D * 95 + FVector(0, 0, 470 + Z), D * 205 + FVector(0, 0, 610 + Z), 9, 3, 5, BarkDark);
			M.Crown(ELeaf::Maple, D * 172 + FVector(0, 0, 610 + Z), FVector(172, 172, 146), 19, 155, FLowPoly::Shade(L, R.FRandRange(-.1f, .06f)), V * 7 + i);
		}
		M.Crown(ELeaf::Maple, FVector(0, 0, 790), FVector(225, 215, 165), 44, 170, FLowPoly::Shade(L, .06f), V * 7 + 5);
		M.Crown(ELeaf::Maple, FVector(-20, 30, 915), FVector(130, 130, 95), 26, 150, FLowPoly::Shade(L, .14f), V * 7 + 6);
	}
	else if (N.StartsWith(TEXT("Pine")) || N.StartsWith(TEXT("SnowPine")))
	{
		const bool bSnow = N.StartsWith(TEXT("Snow"));
		const int32 V = FCString::Atoi(*N.Mid(bSnow ? 8 : 4));
		const FColor G = bSnow ? (V ? FColor(74, 112, 92) : FColor(88, 122, 96)) : V ? FColor(98, 132, 66) : FColor(124, 146, 62);
		FRandomStream R(V + 70);
		M.Trunk({FVector4(0, 0, -60, 33), FVector4(0, 0, 240, 27), FVector4(3, 0, 540, 19), FVector4(0, 2, 840, 11), FVector4(0, 0, 1130, 3)}, .6f, BarkDark, V + 2);
		for (int32 Ring = 0; Ring < 12; ++Ring)
		{
			const float T = Ring / 11.f, Z = 330 + 745 * T, Long = FMath::Lerp(285.f, 60.f, FMath::Pow(T, .85f)) * R.FRandRange(.93f, 1.05f);
			const int32 Count = Ring < 7 ? 8 : 6;
			for (int32 i = 0; i < Count; ++i)
			{
				const float Yaw = (i + (Ring & 1) * .5f) * 360.f / Count + R.FRandRange(-9, 9);
				const FVector Down = FRotator(FMath::Lerp(-24.f, 12.f, T) + R.FRandRange(-6, 6), Yaw, 0).Vector();
				const FVector Side = FRotator(0, Yaw + 90, R.FRandRange(-16, 16)).Vector();
				FColor C = FLowPoly::Shade(G, T * .3f - .14f + R.FRandRange(-.08f, .08f));
				C.A = 90;
				M.Card(ELeaf::Pine, FVector(0, 0, Z) + Down * Long * .5f, Side * Long * .44f, Down * Long * .5f, C, FVector(0, 0, Z - 170));
				if (!bSnow) continue;
				FColor Cap(236, 242, 250, 90);   // snow lying on the branch
				M.Card(ELeaf::Pine, FVector(0, 0, Z + 9) + Down * Long * .46f, Side * Long * .36f, Down * Long * .44f, FLowPoly::Shade(Cap, R.FRandRange(-.08f, 0.f)), FVector(0, 0, Z - 170));
			}
		}
		for (int32 i = 0; i < 3; ++i) { FColor C = FLowPoly::Shade(G, .2f); C.A = 90; M.Card(ELeaf::Pine, FVector(0, 0, 1110), FRotator(0, i * 60, 0).Vector() * 42, FVector(0, 0, 80), C, FVector(0, 0, 900)); }
	}
	else if (N.StartsWith(TEXT("Bush")))
	{
		const FString Sort = N.Mid(4);   // a number in the forest, a word on the other maps
		const int32 V = FCString::Atoi(*Sort);
		const FColor B[3] = {FColor(164, 160, 66), FColor(214, 122, 54), FColor(132, 148, 66)};
		const FColor L = Sort == TEXT("Dry") ? FColor(168, 146, 78) : Sort == TEXT("Snow") ? FColor(222, 230, 240) : Sort == TEXT("Marsh") ? FColor(96, 116, 56) : Sort == TEXT("Leafy") ? FColor(74, 132, 52) : Sort == TEXT("Magic") ? FColor(104, 72, 84) : B[V % 3];
		FRandomStream R(V + 40);
		for (int32 i = 0; i < 7; ++i)
		{
			const FVector D = FRotator(0, i * 51 + R.FRandRange(-15, 15), 0).Vector();
			M.Tube(FVector(0, 0, -6), D * 62 + FVector(0, 0, R.FRandRange(60, 100)), 4.5f, 1.5f, 4, BarkDark);
		}
		M.Crown(ELeaf::Oval, FVector(0, 0, 62), FVector(112, 102, 84), 25, 84, L, V + 20);
		M.Crown(ELeaf::Oval, FVector(78, 34, 44), FVector(74, 70, 60), 11, 76, FLowPoly::Shade(L, -.08f), V + 30);
		M.Crown(ELeaf::Oval, FVector(-70, -44, 46), FVector(78, 72, 62), 11, 76, FLowPoly::Shade(L, .08f), V + 40);
	}
	else if (N.StartsWith(TEXT("Grass")) || N == TEXT("Reeds") || N.StartsWith(TEXT("Fern")))
	{
		const bool bFern = N.StartsWith(TEXT("Fern")), bReeds = N == TEXT("Reeds");
		const float Wide = bFern ? 62 : bReeds ? 60 : 46, High = bFern ? 38 : bReeds ? 88 : 33;
		const FColor Base = bFern ? (N.EndsWith(TEXT("1")) ? FColor(196, 128, 58) : N.EndsWith(TEXT("Jungle")) ? FColor(74, 146, 58) : N.EndsWith(TEXT("Marsh")) ? FColor(94, 124, 54) : N.EndsWith(TEXT("Magic")) ? FColor(168, 82, 44) : FColor(112, 142, 62)) : bReeds ? FColor(160, 160, 88) : N == TEXT("GrassFrost") ? FColor(214, 220, 214) : N == TEXT("GrassMarsh") ? FColor(120, 134, 62) : N == TEXT("GrassLush") ? FColor(98, 158, 56) : N == TEXT("GrassMagic") ? FColor(132, 96, 78) : FColor(204, 176, 84);
		for (int32 i = 0; i < 3; ++i)
		{
			FColor C = FLowPoly::Shade(Base, i * .07f - .07f);
			C.A = bReeds ? 200 : 170;
			const FVector Side = FRotator(0, i * 60 + 10, 0).Vector();
			M.Card(bFern ? ELeaf::Fern : bReeds ? ELeaf::Reeds : ELeaf::Grass, FVector(0, 0, High - 5) + (Side ^ FVector::UpVector) * (i * 7 - 7), Side * Wide, FVector(0, 0, High), C, FVector(0, 0, -260));
		}
	}
	else if (N.StartsWith(TEXT("Litter")))
	{
		const FColor Leaves[4] = {FColor(214, 112, 40), FColor(186, 62, 38), FColor(226, 168, 58), FColor(200, 90, 38)};
		FRandomStream R(3);
		for (int32 i = 0; i < 4; ++i)
		{
			FColor C = FLowPoly::Shade(Leaves[FCString::Atoi(*N.Mid(6)) % 4], R.FRandRange(-.15f, .1f));
			C.A = 0;
			const FVector Side = FRotator(0, i * 77, 0).Vector() * 110.f;
			M.Card(ELeaf::Litter, FVector((i & 1) * 170 - 85, (i & 2) * 85 - 85, 3.f + i * .6f), Side, Side ^ FVector::UpVector, C, FVector(0, 0, -4000));
		}
	}
	else if (N == TEXT("Mushroom"))
	{
		M.Tube(FVector(0, 0, -4), FVector(0, 0, 14), 4, 3, 5, Cream);
		M.SoftBall(FVector(0, 0, 14), FVector(13, 13, 9), FColor(190, 48, 38));
		for (int32 i = 0; i < 5; ++i) { const float T = i * 1.3f; M.SoftBall(FVector(FMath::Cos(T) * 8.5f, FMath::Sin(T) * 8.5f, 20), FVector(2.4f), White); M.AsPaint(); }
		M.Melt(1.f, 1.6f);
		M.Tube(FVector(18, 8, -4), FVector(18, 8, 8), 3, 2, 5, Cream);
		M.Blob(FVector(18, 8, 9), FVector(9, 9, 6), FColor(206, 70, 44));
	}
	else if (N.StartsWith(TEXT("Rock")) || N.StartsWith(TEXT("SnowRock")))
	{
		const bool bSnow = N.StartsWith(TEXT("Snow")), bRed = N.StartsWith(TEXT("RockRed"));
		const int32 V = N.EndsWith(TEXT("1"));
		M.Blob(FVector(0, 0, 40), FVector(120, 95, 80), bRed ? FColor(178, 112, 74) : FColor(132, 128, 122), .22f, V + 60);
		M.Solid(0, 20.f);
		const int32 First = M.Verts.Num();
		if (V) { M.Blob(FVector(95, 30, 20), FVector(62, 60, 46), bRed ? FColor(162, 98, 66) : FColor(118, 116, 112), .22f, V + 70); M.Solid(First, 14.f); }
		if (!bRed) for (int32 i = 0; i < M.Verts.Num(); ++i)   // moss or snow settles on top
		{
			const float Top = M.Norms[i].Z + .5f * FMath::PerlinNoise3D(M.Verts[i] / 45.f + 5.f);
			if (bSnow) M.Colors[i] = Mix(M.Colors[i], FColor(236, 241, 248), FMath::SmoothStep(.42f, .56f, Top));
			else M.Colors[i] = Mix(M.Colors[i], FLowPoly::Shade(FColor(122, 142, 66), M.Norms[i].Z * .15f), FMath::SmoothStep(.72f, .86f, Top));
		}
	}
	else if (N == TEXT("Log") || N == TEXT("LogSnow"))
	{
		SolidTube(FVector(0, -230, 32), FVector(0, 230, 36), 36, 30, 8, Bark);
		M.Tube(FVector(0, 229, 36), FVector(0, 233, 36), 25, 25, 8, Wood);
		M.Tube(FVector(0, -233, 32), FVector(0, -229, 32), 30, 30, 8, Wood);
		M.Tube(FVector(10, 60, 50), FVector(50, 90, 110), 10, 5, 5, BarkDark);
		M.Blob(FVector(0, -90, 62), FVector(26, 70, 9), N == TEXT("Log") ? FColor(98, 118, 58) : FColor(236, 241, 248), .1f, 3);
		if (N == TEXT("LogSnow")) M.Blob(FVector(0, 110, 66), FVector(25, 96, 9), FColor(230, 236, 246), .1f, 4);
	}
	// ---- Hunters' camp
	else if (N == TEXT("Tent") || N == TEXT("WizardTent"))
	{
		// A round ridge and full sides, like cloth over a frame.
		auto Edge = [](float U) { return FVector2D(-150.f + 300.f * U, 232.f * (1.f - FMath::Pow(FMath::Abs(2.f * U - 1.f), 1.3f))); };
		const FColor Cloth = bWizard ? FColor(70, 84, 176) : FColor(182, 90, 44), Dark(50, 34, 28);
		M.Sheet([&](float U, float V) { const FVector2D E = Edge(U); return FVector(-170.f + 340.f * V, E.X, E.Y); }, 28, 10, FVector(0, 0, 60), [&](float U, float V)
		{
			const float Rib = FMath::Abs(FMath::Frac(V * 3.f + .5f) - .5f);
			return Rib < .06f || U < .04f || U > .96f ? FLowPoly::Shade(Cloth, -.3f) : FLowPoly::Shade(Cloth, .1f * FMath::Sin(U * PI) - .04f);
		});
		M.Solid(0, 14.f);
		for (const float X : {-168.f, 168.f}) M.Sheet([&](float U, float V) { const FVector2D E = Edge(U); return FVector(X, E.X, E.Y * V); }, 28, 1, FVector(0, 0, 60), [&](float, float) { return FLowPoly::Shade(Cloth, -.3f); });
		M.Sheet([&](float U, float V) { const FVector2D E = Edge(U); return FVector(170, E.X * .5f, E.Y * V * .76f); }, 28, 1, FVector(0, 0, 60), [&](float, float) { return Dark; });
		for (const float X : {-170.f, 170.f}) M.Tube(FVector(X, 0, 0), FVector(X, 0, 244), 4, 4, 6, Wood);
	}
	else if (N == TEXT("Campfire") || N == TEXT("PotFire"))
	{
		for (int32 i = 0; i < 9; ++i) { const float T = i * 2 * PI / 9; M.Blob(FVector(FMath::Cos(T) * 58, FMath::Sin(T) * 58, 8), FVector(17, 17, 14), FColor(116, 112, 108), .15f, i); }
		for (int32 i = 0; i < 4; ++i) { const float T = i * PI / 2; M.Tube(FVector(FMath::Cos(T) * 42, FMath::Sin(T) * 42, 4), FVector(0, 0, 44), 8, 6, 5, BarkDark); }
	}
	else if (N == TEXT("Flame") || N == TEXT("PotFlame"))
	{
		// Flat pictures that turn to the camera. See M_Fire for the flames themselves.
		M.CardMaterial = "M_Fire";
		struct FTongue { FVector At; uint8 Wide, Own; float High; };
		for (const FTongue& F : {FTongue{FVector(0, 0, 4), 58, 20, 148.f}, FTongue{FVector(13, 15, 4), 38, 120, 100.f}, FTongue{FVector(-15, -11, 4), 36, 220, 92.f}})
			M.Card(ELeaf::Maple, F.At + FVector(0, 0, F.High * .5f), FVector(0, F.Wide, 0), FVector(0, 0, F.High * .5f), FColor(F.Own, 0, 0, F.Wide), F.At - FVector(0, 0, 100));
	}
	else if (N == TEXT("Smoke") || N == TEXT("PotSmoke"))
	{
		M.CardMaterial = "M_Smoke";
		M.Card(ELeaf::Maple, FVector(0, 0, 290), FVector(0, 130, 0), FVector(0, 0, 220), FColor(0, 0, 0, 130), FVector(0, 0, -100));
	}
	else if (N == TEXT("Crate"))
	{
		M.Box(FVector(0, 0, 40), FVector(40), Wood);
		M.Solid(0);
		for (int32 S = -1; S <= 1; S += 2) { M.Box(FVector(0, S * 40, 40), FVector(42, 3, 7), BarkDark, FRotator(45, 0, 0)); M.Box(FVector(S * 40, 0, 40), FVector(3, 42, 7), BarkDark); }
	}
	else if (N == TEXT("Cage"))
	{
		M.Box(FVector(0, 0, 5), FVector(125, 80, 6), Wood);
		M.Box(FVector(0, 0, 215), FVector(125, 80, 6), Metal);
		for (int32 i = -4; i <= 4; ++i) for (int32 S = -1; S <= 1; S += 2) M.Tube(FVector(i * 29, S * 76, 8), FVector(i * 29, S * 76, 212), 3.5f, 3.5f, 5, Metal);
		for (int32 i = -2; i <= 2; ++i) for (int32 S = -1; S <= 1; S += 2) M.Tube(FVector(S * 120, i * 30, 8), FVector(S * 120, i * 30, 212), 3.5f, 3.5f, 5, Metal);
	}
	// ---- Deer (faces +X, legs hang down from their joint)
	else if (N == TEXT("DeerBody"))
	{
		M.SoftBall(FVector(0, 0, 0), FVector(62, 22, 26), Fur);
		M.SoftBall(FVector(38, 0, 3), FVector(32, 23, 30), Fur);
		M.SoftBall(FVector(-40, 0, 4), FVector(33, 25, 29), Fur);
		M.SoftTube(FVector(40, 0, 8), FVector(56, 0, 20), 21, 17, Fur);
		M.SoftBall(FVector(-6, 0, 31), FVector(56, 7, 8), FurDark); M.AsPaint();
		M.SoftBall(FVector(2, 0, -25), FVector(64, 24, 17), Cream); M.AsPaint();
		M.SoftBall(FVector(-72, 0, 1), FVector(12, 15, 17), White); M.AsPaint();
		for (int32 i = 0; i < 7; ++i) for (int32 S = -1; S <= 1; S += 2)
		{
			M.SoftBall(FVector(-50 + i * 13, S * 22, 13 + (i % 2) * 7), FVector(3.4f, 9, 3.2f), Cream); M.AsPaint();
		}
		M.Melt(16.f, 1.35f);
	}
	else if (N == TEXT("DeerVest"))   // the back of a deer pushed into a hunter's vest
	{
		M.SoftTube(FVector(20, 0, 3), FVector(52, 0, 8), 34, 27, Orange);
		M.SoftTube(FVector(-14, 0, 1), FVector(20, 0, 3), 30, 34, Orange);
		M.SoftBall(FVector(-24, 0, 1), FVector(5, 60, 60), Olive); M.AsPaint();
		M.SoftBall(FVector(20, 0, 3), FVector(4, 60, 60), FColor(240, 226, 120)); M.AsPaint();
		M.Melt(6.f, .9f);
	}
	else if (N == TEXT("DeerHat"))   // with a false moustache
	{
		const FColor Hat(112, 84, 54), Hair(74, 42, 24);
		M.SoftBall(FVector(4, 0, 22), FVector(25, 23, 2.4f), FLowPoly::Shade(Hat, -.1f));
		M.SoftBall(FVector(4, 0, 27), FVector(14, 13, 14), Hat);
		M.SoftBall(FVector(4, 0, 26), FVector(40, 40, 2.4f), Orange); M.AsPaint();
		M.Melt(3.f, 1.1f);
		for (int32 S = -1; S <= 1; S += 2) M.Blob(FVector(43, S * 6.5f, -6), FVector(3.2f, 8, 3.4f), Hair, 0.f, 0, FRotator(0, 0, S * -18));
	}
	else if (N == TEXT("DeerNeck"))
	{
		M.SoftTube(FVector(-8, 0, -14), FVector(30, 0, 50), 20, 11, Fur);
		M.SoftTube(FVector(10, 0, -24), FVector(44, 0, 42), 11, 6.5f, Cream); M.AsPaint();
		M.Melt(4.f, 1.7f);
	}
	else if (N == TEXT("DeerHead"))
	{
		M.SoftBall(FVector(7, 0, 7), FVector(20, 13, 14.5f), Fur);
		M.SoftTube(FVector(18, 0, 2), FVector(41, 0, -3), 10, 7.2f, Fur);
		M.SoftTube(FVector(20, 0, -9), FVector(46, 0, -10), 5.5f, 6, Cream); M.AsPaint();
		for (int32 S = -1; S <= 1; S += 2)
		{
			const FVector Ear = FVector(-9, S * 23, 11).GetSafeNormal();
			M.SoftBall(FVector(-6, S * 21, 20), FVector(15, 7, 3.4f), FurDark, Ear);
			M.SoftBall(FVector(-3, S * 22, 18.5f), FVector(10, 4, 3.2f), Cream, Ear); M.AsPaint();
			M.SoftBall(FVector(17, S * 12, 9.5f), FVector(9, 4, 9), Cream); M.AsPaint();
		}
		M.Melt(6.f, 1.1f);
		for (int32 S = -1; S <= 1; S += 2)
		{
			M.SoftTube(FVector(2, S * 6, 15), FVector(-10, S * 17, 44), 3.6f, 2.9f, Antler);
			M.SoftTube(FVector(-10, S * 17, 44), FVector(4, S * 27, 70), 2.9f, 1.5f, Antler);
			M.SoftTube(FVector(-10, S * 17, 44), FVector(-26, S * 23, 64), 2.7f, 1.4f, Antler);
			M.SoftTube(FVector(-3, S * 11, 30), FVector(14, S * 15, 46), 2.5f, 1.3f, Antler);
			M.Melt(3.f, 1.1f);
			M.Blob(FVector(17.5f, S * 10.8f, 10), FVector(5.4f, 3.2f, 6.2f), Black);
			M.Blob(FVector(20, S * 13, 12.6f), FVector(1.7f, 1.1f, 1.9f), White);
		}
		M.Blob(FVector(46.5f, 0, .5f), FVector(4.6f, 6, 4.4f), Black);
	}
	else if (N == TEXT("DeerTail"))
	{
		M.SoftBall(FVector(-7, 0, 2), FVector(13, 6.5f, 8.5f), White);
		M.SoftBall(FVector(-5, 0, 10), FVector(13, 5, 5), FurDark); M.AsPaint();
		M.Melt(2.f, 1.3f);
	}
	else if (N == TEXT("DeerThigh"))
	{
		M.SoftBall(FVector(0, 0, -8), FVector(15, 10, 22), Fur);
		M.SoftTube(FVector(0, 0, -10), FVector(0, 0, -49), 9.5f, 6, Fur);
		M.Melt(10.f, 1.6f);
	}
	else if (N == TEXT("DeerShin"))
	{
		M.SoftTube(FVector(0, 0, 0), FVector(0, 0, -38), 6, 4.2f, FLowPoly::Shade(Fur, -.12f));
		M.SoftTube(FVector(.5f, 0, -38), FVector(1.5f, 0, -41.2f), 4.8f, 5.9f, Black);
		M.Melt(2.f, 1.2f);
	}
	// ---- Hunter (faces +X)
	else if (N == TEXT("HunterTorso"))
	{
		M.SoftBall(FVector(0, 0, 4), FVector(18, 23, 18), Denim);
		M.SoftBall(FVector(0, 0, 32), FVector(22, 26, 32), Orange);
		M.SoftBall(FVector(0, 0, 53), FVector(17, 28, 13), Olive);
		M.SoftBall(FVector(0, 0, 9), FVector(60, 60, 4), BarkDark); M.AsPaint();
		for (int32 S = -1; S <= 1; S += 2) { M.SoftTube(FVector(22, S * 10, 14), FVector(18, S * 11, 56), 5, 5, FColor(240, 226, 120)); M.AsPaint(); }
		M.Melt(9.f, .8f);
		M.Box(FVector(20.5f, 0, 9), FVector(2, 4.5f, 3.5f), FColor(214, 180, 84));
		M.Box(FVector(-26, 0, 33), FVector(10, 17, 20), Olive);
		M.Box(FVector(-27, 0, 47), FVector(11.5f, 18, 7), FLowPoly::Shade(Olive, -.2f));
	}
	else if (N == TEXT("HunterHead"))
	{
		const FColor Hair(110, 66, 38), Hat(112, 84, 54);
		M.SoftTube(FVector(0, 0, -8), FVector(0, 0, 6), 7, 7, Skin);
		M.SoftBall(FVector(1, 0, 14), FVector(14.5f, 13.5f, 16), Skin);
		M.SoftBall(FVector(4, 0, 4.5f), FVector(13, 13, 10.5f), Hair);
		for (int32 S = -1; S <= 1; S += 2) M.SoftBall(FVector(0, S * 14, 14), FVector(3.5f, 2.5f, 4.5f), Skin);
		M.Melt(3.f, 1.1f);
		M.Blob(FVector(16, 0, 13), FVector(4.6f, 4, 4), FLowPoly::Shade(Skin, -.08f));
		for (int32 S = -1; S <= 1; S += 2)
		{
			M.Blob(FVector(13.4f, S * 5.6f, 18), FVector(2.2f, 2.2f, 3.1f), Black);
			M.Blob(FVector(15.4f, S * 5.2f, 19.2f), FVector(.7f), White);
			M.Blob(FVector(15.6f, S * 3.6f, 8.6f), FVector(2.4f, 5, 2.4f), Hair, 0.f, 0, FRotator(0, 0, S * -14));   // moustache
		}
		M.SoftBall(FVector(0, 0, 24), FVector(25, 23, 2.4f), FLowPoly::Shade(Hat, -.1f));
		M.SoftBall(FVector(0, 0, 29), FVector(15, 14, 14), Hat);
		M.SoftBall(FVector(0, 0, 28), FVector(40, 40, 2.4f), Orange); M.AsPaint();
		M.Melt(3.f, 1.1f);
	}
	else if (N == TEXT("HunterThigh") || N == TEXT("WizardThigh")) { M.SoftTube(FVector(0, 0, -2), FVector(0, 0, -40), 11.5f, 8.8f, Denim); M.Melt(2.f, 1.6f); }
	else if (N == TEXT("HunterShin") || N == TEXT("WizardShin"))
	{
		M.SoftTube(FVector(0, 0, -2), FVector(0, 0, -24), 8.8f, 8, Denim);
		M.SoftTube(FVector(0, 0, -24), FVector(0, 0, -36), 9.4f, 8.6f, BarkDark);
		M.SoftBall(FVector(6, 0, -39), FVector(15, 8.4f, 7), BarkDark);
		M.Melt(5.f, 1.4f);
	}
	else if (N == TEXT("HunterArms") || N == TEXT("WizardArms"))
	{
		M.SoftTube(FVector(0, 27, 0), FVector(16, 27, -24), 9, 7.4f, Olive); M.SoftTube(FVector(16, 27, -24), FVector(32, 15, -11), 7.4f, 6, Olive); M.SoftBall(FVector(37, 12, -9), FVector(6.6f), Skin);
		M.Melt(3.f, 1.3f);
		M.Tube(FVector(29, 17.2f, -13.4f), FVector(33.4f, 13.9f, -9.8f), 7.1f, 7.1f, 12, FLowPoly::Shade(Olive, -.25f));   // cuffs
		M.Tube(FVector(53.4f, 3.1f, -11.1f), FVector(58.4f, 7.2f, -9.5f), 7.1f, 7.1f, 12, FLowPoly::Shade(Olive, -.25f));
		M.SoftTube(FVector(0, -27, 0), FVector(26, -20, -20), 9, 7.4f, Olive); M.SoftTube(FVector(26, -20, -20), FVector(57, 6, -10), 7.4f, 6, Olive); M.SoftBall(FVector(62, 10, -8), FVector(6.6f), Skin);
		M.Melt(3.f, 1.3f);
	}
	else if (N == TEXT("Rifle"))
	{
		const FColor Walnut(140, 82, 44), Steel(70, 76, 86, 40), Blacked(38, 41, 47, 70), Brass(214, 170, 78, 40);
		// A round part along X: each pair is a place and the radius there.
		auto Lathe = [&](const FVector& At, const TArray<FVector2D>& Outline, FColor C)
		{
			const int32 Last = Outline.Num() - 1;
			M.Sheet([&](float U, float V)
			{
				const int32 k = FMath::Min(int32(V * Last), Last - 1);
				const FVector2D E = FMath::Lerp(Outline[k], Outline[k + 1], FMath::Clamp(V * Last - k, 0.f, 1.f));
				return At + FVector(E.X, FMath::Cos(U * 2 * PI) * E.Y, FMath::Sin(U * 2 * PI) * E.Y);
			}, 32, Last * 2, At + FVector(FMath::Lerp(Outline[Last / 2].X, Outline[FMath::Min(Last / 2 + 1, Last)].X, (Last % 2) * .5f), 0, 0), [&](float, float) { return C; });
		};
		// One piece of wood from the shoulder to the front hand.
		M.SoftBall(FVector(-29, 0, -7.5f), FVector(12, 2.9f, 6.2f), Walnut, FVector(1, 0, .16f));
		M.SoftTube(FVector(-34, 0, -4.4f), FVector(-13, 0, -1.6f), 2.6f, 2.7f, Walnut);
		M.SoftTube(FVector(-14, 0, -2.4f), FVector(0, 0, -.6f), 2.7f, 3, Walnut);
		M.SoftTube(FVector(-9, 0, -3), FVector(-13, 0, -8.6f), 2.6f, 2.2f, Walnut);
		M.SoftBall(FVector(9, 0, -.4f), FVector(17, 3.2f, 3.7f), Walnut);
		M.SoftTube(FVector(14, 0, -.2f), FVector(43, 0, .6f), 3.1f, 2.3f, Walnut);
		M.SoftBall(FVector(-44, 0, -8), FVector(5.5f, 12, 14), Blacked); M.AsPaint();
		M.SoftBall(FVector(44.6f, 0, .6f), FVector(3, 8, 8), Blacked); M.AsPaint();
		M.Melt(3.5f, .55f);
		for (int32 i = 0; i < M.Verts.Num(); ++i) if (M.Colors[i].R > 100)   // grain, with a little varnish
		{
			const FVector& P = M.Verts[i];
			const float Wave = P.Z * 1.5f + P.Y * .5f + 2.2f * FMath::PerlinNoise3D(P * FVector(.05f, .2f, .2f) + 4.f);
			M.Colors[i] = FLowPoly::Shade(M.Colors[i], .11f * FMath::Sin(Wave * 2.4f));
			M.Colors[i].A = 130;
		}
		// Action, barrel and muzzle
		M.SoftTube(FVector(-6, 0, 2.6f), FVector(17, 0, 3.1f), 2.5f, 2.6f, Steel);
		M.SoftTube(FVector(1, -2, 3), FVector(10, -2, 3), 1.1f, 1.1f, Blacked);
		M.Melt(.8f, .5f);
		const int32 Metals = M.Verts.Num();
		Lathe(FVector(0, 0, 3), {{14, 2.5f}, {18, 2.5f}, {21, 2.05f}, {40, 1.75f}, {62, 1.6f}, {62.6f, 2.1f}, {63.2f, 2.3f}, {67.4f, 2.3f}, {68, 2.1f}, {68, 1.2f}, {66, 1.1f}}, Steel);
		M.Blob(FVector(66.2f, 0, 3), FVector(.4f, 1.2f, 1.2f), FColor(12, 12, 14));
		// Bolt, trigger and its guard
		M.Tube(FVector(-3, 1.5f, 3), FVector(-4.5f, 5.4f, 1), .75f, .65f, 6, Steel);
		M.Blob(FVector(-4.7f, 6, .6f), FVector(1.35f), Steel);
		M.Sheet([&](float U, float V)
		{
			const float A = PI * (1.f + V), B = U * 2 * PI, R = .5f * FMath::Cos(B);
			return FVector(-3.6f + FMath::Cos(A) * (4.2f + R), .8f * FMath::Sin(B), -2.8f + FMath::Sin(A) * (3.7f + R));
		}, 12, 20, FVector(-3.6f, 0, -6.4f), [&](float, float) { return Steel; });
		M.Tube(FVector(-3, 0, -2.6f), FVector(-4, 0, -5.4f), .5f, .4f, 6, Brass);
		// Scope: a wide eyepiece, a slim tube and a wide front, with glass at both ends
		Lathe(FVector(0, 0, 10), {{-.6f, 2.3f}, {-1.5f, 2.5f}, {-1.7f, 2.8f}, {-1.4f, 3.05f}, {-.8f, 3.15f}, {3, 3.15f}, {4, 3.0f}, {5.4f, 2.3f}, {6.4f, 1.95f}, {10, 1.9f}, {15, 1.9f}, {16.4f, 2.05f}, {19.5f, 3.2f}, {21, 3.45f}, {25, 3.5f}, {25.6f, 3.4f}, {25.9f, 3.1f}, {25.6f, 2.8f}, {24.6f, 2.7f}}, Blacked);
		Lathe(FVector(0, 0, 10), {{1.3f, 3.15f}, {1.4f, 3.32f}, {1.6f, 3.38f}, {2.2f, 3.38f}, {2.4f, 3.32f}, {2.5f, 3.15f}}, Brass);
		for (const FVector& L : {FVector(-.7f, 2.45f, -1), FVector(24.8f, 2.8f, 1)})
			M.Sheet([&](float U, float V) { return FVector(L.X + L.Z * .5f * (1.f - V * V), FMath::Cos(U * 2 * PI) * L.Y * V, 10 + FMath::Sin(U * 2 * PI) * L.Y * V); }, 32, 6, FVector(12, 0, 10), [&](float U, float V)
			{
				// Sky in the top of the glass, dark below.
				const float High = V * FMath::Sin(U * 2 * PI + .6f);
				return Mix(FColor(26, 52, 78, 0), FColor(120, 190, 214, 0), FMath::SmoothStep(-.35f, .85f, High));
			});
		M.Tube(FVector(10.5f, 0, 11.4f), FVector(10.5f, 0, 13.1f), 1.5f, 1.4f, 12, Blacked); M.Blob(FVector(10.5f, 0, 13.1f), FVector(1.4f, 1.4f, .4f), Blacked);
		M.Tube(FVector(10.5f, 1.4f, 10), FVector(10.5f, 3.1f, 10), 1.5f, 1.4f, 12, Blacked); M.Blob(FVector(10.5f, 3.1f, 10), FVector(1.4f, .4f, 1.4f), Blacked);
		for (const float X : {7.6f, 13.6f})
		{
			Lathe(FVector(X, 0, 10), {{-1, 1.9f}, {-.95f, 2.25f}, {-.7f, 2.4f}, {.7f, 2.4f}, {.95f, 2.25f}, {1, 1.9f}}, Steel);
			M.Box(FVector(X, 0, 6.6f), FVector(1, 1.15f, 1.9f), Steel);
		}
	}
	else if (N == TEXT("Dart"))
	{
		Mat = "M_Glow";
		M.Tube(FVector(-12, 0, 0), FVector(8, 0, 0), 1.8f, 1.8f, 6, FColor(80, 220, 230));
		M.Tube(FVector(8, 0, 0), FVector(20, 0, 0), .8f, 0, 4, White);
		M.Tube(FVector(-22, 0, 0), FVector(-10, 0, 0), 5, 1.5f, 6, FColor(255, 70, 120));
	}
	else if (N == TEXT("NetTrap") || N == TEXT("NetWrap"))
	{
		// The same rope grid, flat on the ground or draped over a deer.
		const bool bWrap = N == TEXT("NetWrap");
		const FColor Rope(196, 170, 110);
		auto P = [&](float X, float Y) { return bWrap ? FVector(X * 1.15f, Y * .62f, 150.f - (X * X + Y * Y) * .0085f) : FVector(X, Y, 5.f); };
		for (int32 i = -3; i <= 3; ++i) for (int32 j = -3; j < 3; ++j)
		{
			M.Tube(P(i * 28, j * 28), P(i * 28, j * 28 + 28), 2.2f, 2.2f, 4, Rope);
			M.Tube(P(j * 28, i * 28), P(j * 28 + 28, i * 28), 2.2f, 2.2f, 4, Rope);
		}
		if (!bWrap) for (int32 i = 0; i < 4; ++i) M.Tube(FVector(i & 1 ? 88 : -88, i & 2 ? 88 : -88, -8), FVector(i & 1 ? 94 : -94, i & 2 ? 94 : -94, 22), 4, 3, 5, BarkDark);
	}
	else if (N == TEXT("Stars")) { Mat = "M_Glow"; for (int32 i = 0; i < 4; ++i) M.Blob(FVector(FMath::Cos(i * PI / 2) * 26, FMath::Sin(i * PI / 2) * 26, 0), FVector(4.5f), FColor(255, 214, 60)); }
	// ---- Tracks
	else if (N == TEXT("Hoofprint")) for (int32 S = -1; S <= 1; S += 2) M.Tube(FVector(-7, S * 4.5f, 1.5f), FVector(9, S * 3.2f, 1.5f), 4.2f, 1.6f, 5, FColor(54, 36, 26));
	else if (N == TEXT("DartDrop")) { Mat = "M_Glow"; M.Blob(FVector(0, 0, 3), FVector(8, 8, 3), FColor(70, 210, 230), .2f, 1); }
	else UE_LOG(LogHunt, Error, TEXT("Unknown mesh %s"), *N);

	// Animals have fur, or scales. Their eyes and noses shine as before.
	static const TCHAR* Furry[] = {TEXT("Deer"), TEXT("Roo"), TEXT("Goat"), TEXT("Otter"), TEXT("Monkey"), TEXT("Hog"), TEXT("Bear"), TEXT("Lion"), TEXT("Yeti"), TEXT("Gorilla"), TEXT("Badger"), TEXT("Phoenix")};
	static const TCHAR* Scaly[] = {TEXT("Dragon"), TEXT("Gator")};
	static const TCHAR* Bare[] = {TEXT("DeerVest"), TEXT("DeerHat"), TEXT("Rooprint"), TEXT("BadgerHole")};
	if (Mat == "M_LowPoly")
	{
		for (const TCHAR* A : Furry) if (N.StartsWith(A, ESearchCase::CaseSensitive)) Mat = "M_Fur";
		for (const TCHAR* A : Scaly) if (N.StartsWith(A, ESearchCase::CaseSensitive)) Mat = "M_Scale";
		for (const TCHAR* A : Bare) if (N == A) Mat = "M_LowPoly";
	}
	// Bark and stone have a relief of their own.
	static const TCHAR* Barks[] = {TEXT("Maple"), TEXT("Pine"), TEXT("SnowPine"), TEXT("Acacia"), TEXT("Baobab"), TEXT("Cypress"), TEXT("Kapok"), TEXT("Palm"), TEXT("Log")};
	static const TCHAR* Stones[] = {TEXT("Rock"), TEXT("SnowRock"), TEXT("Mound"), TEXT("Basalt"), TEXT("Pillar"), TEXT("RuinWall"), TEXT("Tower")};
	for (const TCHAR* B : Barks) if (N.StartsWith(B)) Mat = "M_Bark";
	for (const TCHAR* B : Stones) if (N.StartsWith(B) && !N.StartsWith(TEXT("Rocket"))) Mat = "M_Stone";

	if (Look > 0) HuntLooks::Paint(M, N, Look);
	if (bKeepShapes) { TArray<FVector>& Keep = Shapes.Add(Name); for (const FVector& P : M.Verts) Keep.Add(P); }
	UStaticMesh* Result = Build(M, Mat);
	Meshes.Add(Name, Result);
	return Result;
}
