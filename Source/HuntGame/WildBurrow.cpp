// The groundhogs' hill: the shape of its tunnels, what is in them, and how computer players find their way.
#include "WildBurrow.h"
#include "WildWorld.h"
#include "HuntGame.h"
#include "HuntState.h"
#include "AnimalCharacter.h"
#include "LowPoly.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "Algo/Reverse.h"

namespace Burrow
{
	const FHole Hole[Holes] = {
		{{-4900, -2300}, {-2000, 6700}}, {{4900, -2300}, {2000, 6700}}, {{-7800, -4300}, {-8100, 7700}}, {{7800, -4300}, {8100, 7700}}, {{-7700, -200}, {-5200, 6300}},
		{{7700, -200}, {5200, 6300}}, {{-4200, 3300}, {-4300, 8300}}, {{4200, 3300}, {4300, 8300}}, {{350, -3900}, {800, 7700}}, {{-1900, 2900}, {-800, 8500}}};
	const FSoft Wall[Walls] = {{{-4150, -850}, 78.7f}, {{4150, -850}, 101.3f}, {{0, 700}, 90.f},
		// These cave in during a round. All of them are in small tunnels: the ones hunters walk through stay open.
		{{-6800, -3700}, 32.f}, {{6800, -3700}, 148.f}, {{-1300, -4150}, 22.9f}, {{1300, -4150}, 157.1f}, {{-3400, -2150}, 22.2f}, {{3400, -2150}, 157.8f}, {{-4750, 1350}, -25.3f}, {{4750, 1350}, -154.7f}};
	const float RampX[Ramps] = {-6500, -3300, 0, 3300, 6500};

	static float BurrowNoise(float X, float Y, float Size, float Seed) { return FMath::PerlinNoise2D(FVector2D(X, Y) / Size + Seed); }

	struct FLayout
	{
		static constexpr int32 N = 60;
		static constexpr float Cell = 400.f;
		TArray<FShape> S;
		TArray<uint8> Bucket[N * N];

		FLayout()
		{
			auto Room = [&](float X, float Y, float R, float Top) { S.Add({{X, Y}, {X, Y}, R, Top, false}); if (X != 0.f) S.Add({{-X, Y}, {-X, Y}, R, Top, false}); };
			auto Wide = [&](FVector2D A, FVector2D B) { S.Add({A, B, 250.f, 440.f, false}); if (A.X != 0.f || B.X != 0.f) S.Add({{-A.X, A.Y}, {-B.X, B.Y}, 250.f, 440.f, false}); };
			auto Small = [&](TArray<FVector2D> P) { for (int32 i = 0; i + 1 < P.Num(); ++i) for (const float M : {1.f, -1.f}) S.Add({{M * P[i].X, P[i].Y}, {M * P[i + 1].X, P[i + 1].Y}, 125.f, 210.f, true}); };
			const FVector2D A(0, -6500), B(-4200, -6300), D(0, -3600), K(0, -900), E(-4500, -2600), G(-7600, -4200), I(-7400, -400), L(-3800, 900), Nn(0, 2200);
			Room(A.X, A.Y, 1900, 1000); Room(B.X, B.Y, 700, 620); Room(D.X, D.Y, 600, 580); Room(K.X, K.Y, 800, 700); Room(E.X, E.Y, 650, 600);
			Room(G.X, G.Y, 500, 560); Room(I.X, I.Y, 600, 580); Room(L.X, L.Y, 650, 600); Room(Nn.X, Nn.Y, 600, 580);
			Wide(A, B); Wide(A, D); Wide(B, G); Wide(B, E); Wide(D, E); Wide(D, K); Wide(E, I); Wide(G, I); Wide(K, L); Wide(L, I); Wide(L, Nn); Wide(E, L); Wide(K, Nn);
			Wide(I, {-6500, 4300}); Wide(L, {-3300, 4300}); Wide(Nn, {0, 4300});
			Wide({-6500, 4300}, {-6500, 5900}); Wide({-3300, 4300}, {-3300, 5900}); Wide({0, 4300}, {0, 5900});
			Small({G, {-6000, -3200}, E}); Small({B, {-2600, -4700}, D}); Small({{-1600, -5400}, {-2600, -4700}}); Small({E, {-2300, -1700}, K});
			Small({I, {-5700, 1800}, L}); Small({L, {-1900, 2900}, Nn}); Small({{-5700, 1800}, {-4200, 3300}}); Small({G, {-8200, -6600}, B});
			for (int32 x = 0; x < N; ++x) for (int32 y = 0; y < N; ++y)
			{
				const FVector2D P((x + .5f) * Cell - 12000.f, (y + .5f) * Cell - 12000.f);
				for (int32 i = 0; i < S.Num(); ++i) if (Far(S[i], P) < 300.f + Cell * .75f) Bucket[x * N + y].Add(uint8(i));
			}
		}
		static float Far(const FShape& Q, const FVector2D& P)
		{
			const FVector2D AB = Q.B - Q.A;
			const float Long = AB.SizeSquared(), T = Long > 1.f ? FMath::Clamp(float((P - Q.A) | AB) / Long, 0.f, 1.f) : 0.f;
			return FVector2D::Distance(P, Q.A + AB * T) - Q.R;
		}
		const TArray<uint8>& Near(float X, float Y) const
		{
			return Bucket[FMath::Clamp(int32((X + 12000.f) / Cell), 0, N - 1) * N + FMath::Clamp(int32((Y + 12000.f) / Cell), 0, N - 1)];
		}
	};
	static const FLayout& Layout() { static const FLayout L; return L; }
	const TArray<FShape>& Shapes() { return Layout().S; }

	/** How far a place is inside the earth. Below 0 there is a tunnel. */
	static float Side(float X, float Y, bool bWide, bool bSmall)
	{
		float Best = 400.f;
		const FLayout& L = Layout();
		const float Rough = BurrowNoise(X, Y, 420.f, 3.7f);
		for (const uint8 i : L.Near(X, Y))
			if (L.S[i].bSmall ? bSmall : bWide) Best = FMath::Min(Best, FLayout::Far(L.S[i], FVector2D(X, Y)) + Rough * (L.S[i].bSmall ? 14.f : 55.f));
		return Best;
	}
	static float Rise(float X, float Y) { return 1500.f * FMath::SmoothStep(AWildWorld::PlayHalfSize - 100.f, AWildWorld::PlayHalfSize + 2600.f, FMath::Max(FMath::Abs(X), FMath::Abs(Y))); }
	static float Top(float X, float Y)
	{
		const float Out = BurrowNoise(X, Y, 2100.f, 8.3f) * 110.f + BurrowNoise(X, Y, 700.f, 2.1f) * 26.f;
		return FMath::Lerp(Solid, Field + Out, FMath::SmoothStep(Edge, Edge + 420.f, Y)) + Rise(X, Y);
	}

	float Height(float X, float Y)
	{
		const float High = Top(X, Y), S = Side(X, Y, true, true);
		if (S > 150.f) return High;
		const float Floor = High * FMath::Clamp((Y - RampFrom) / (RampTo - RampFrom), 0.f, 1.f) + (Y < RampFrom ? BurrowNoise(X, Y, 330.f, 5.f) * 9.f : 0.f);
		return FMath::Lerp(Floor, High, FMath::SmoothStep(-10.f, 150.f, S));
	}

	float Ceiling(float X, float Y)
	{
		const FLayout& L = Layout();
		const float Rough = BurrowNoise(X, Y, 420.f, 3.7f), Wide = Side(X, Y, true, false);
		float Best = 0.f;
		for (const uint8 i : L.Near(X, Y))
		{
			const FShape& Q = L.S[i];
			const float S = FLayout::Far(Q, FVector2D(X, Y)) + Rough * (Q.bSmall ? 14.f : 55.f);
			// Low at the mouth, so that nobody but a groundhog gets in.
			const float High = Q.bSmall ? FMath::Lerp(116.f, 215.f, FMath::SmoothStep(230.f, 390.f, Wide)) : Q.Top;
			const float T = FMath::Clamp(-S / FMath::Min(Q.R, 620.f), 0.f, 1.f), Low = Q.bSmall ? .86f : .6f;
			Best = FMath::Max(Best, S < 0.f ? High * (Low + (1.f - Low) * FMath::Sqrt(1.f - FMath::Square(1.f - T))) : High * Low * (1.f - S / 170.f));
		}
		return Best > 0.f ? Best + BurrowNoise(X, Y, 260.f, 9.f) * FMath::Min(26.f, Best * .02f) : 0.f;
	}

	float Cap(float X, float Y)
	{
		const float High = FMath::Max(Solid + 40.f + BurrowNoise(X, Y, 1300.f, 4.4f) * 50.f + 25.f, Ceiling(X, Y) + 70.f);
		return FMath::Lerp(High, Solid - 3.f, FMath::SmoothStep(Edge - 260.f, Edge, Y)) + Rise(X, Y);
	}

	bool IsWall(float X, float Y) { if (Y > Edge + 900.f) return false; const float S = Side(X, Y, true, true); return S > -230.f && S < 230.f; }

	/** The top of a wall and the foot of the ceiling lie in shade, so that one runs into the other. */
	static float Nook(float X, float Y, float S) { return Y > Edge ? 1.f : 1.f - .28f * FMath::SmoothStep(-190.f, 20.f, S) * (1.f - FMath::SmoothStep(10.f, 210.f, Ceiling(X, Y) - Height(X, Y))); }

	bool IsSmall(const FVector& P) { return IsUnder(P) && Side(P.X, P.Y, false, true) < 0.f && Side(P.X, P.Y, true, false) > 20.f; }

	bool Mouth(const FVector& From, float Reach, const FVector* To, FVector& In)
	{
		float Best = 1e9f;
		for (int32 i = 0; i < 40; ++i)
		{
			const FVector Dir = FRotator(0, i * 9.f, 0).Vector();
			for (float Far = 80.f; Far < Reach; Far += 50.f)
			{
				const FVector P = From + Dir * Far;
				if (!IsOpen(P.X, P.Y, false, 20.f)) break;
				if (!IsSmall(P)) continue;
				const float Score = To ? float(FVector::Dist2D(P, *To)) : Far;
				if (Score < Best)
				{
					Best = Score;
					FVector Q = P;
					for (int32 k = 0; k < 6 && IsSmall(Q + Dir * 40.f); ++k) Q += Dir * 40.f;
					In = FVector(Q.X, Q.Y, Height(Q.X, Q.Y) + 20.f);
				}
				break;
			}
		}
		return Best < 1e8f;
	}

	bool IsOpen(float X, float Y, bool bHunter, float Room)
	{
		if (FMath::Max(FMath::Abs(X), FMath::Abs(Y)) > AWildWorld::PlayHalfSize - 100.f) return false;
		const float S = Side(X, Y, true, !bHunter);
		if (S < -Room) return true;
		if (Y < Edge + 90.f) return false;
		return S > 190.f || Y > RampTo - 110.f;   // the field, but not the steep sides of a ramp
	}

	FLinearColor Colour(const FVector& P)
	{
		const float Patch = BurrowNoise(P.X, P.Y, 700.f, 3.f), Fine = BurrowNoise(P.X, P.Y, 330.f, 9.f);
		const float S = Side(P.X, P.Y, true, true), Wild = BurrowNoise(P.X, P.Y, 1900.f, 14.f);
		// Grass, with ploughed rows here and there.
		FLinearColor Grass = FMath::Lerp(FLinearColor(112, 138, 52), FLinearColor(150, 146, 62), FMath::SmoothStep(-.25f, .25f, Patch));
		if (P.Y > Edge + 500.f) Grass = FMath::Lerp(Grass, FMath::Lerp(FLinearColor(104, 70, 42), FLinearColor(140, 98, 60), .5f + .5f * FMath::Sin(P.X * 2.f * PI / 300.f)), FMath::SmoothStep(.02f, .1f, Wild));
		// Layers of earth in the walls, and a trodden floor.
		const float Band = BurrowNoise(P.X * .25f, P.Z * 5.f, 330.f, 2.f);
		FLinearColor Earth = FMath::Lerp(FLinearColor(122, 82, 52), FLinearColor(92, 62, 44), FMath::SmoothStep(-.2f, .25f, Band + Fine * .4f));
		Earth = FMath::Lerp(FLinearColor(146, 106, 70), Earth, FMath::SmoothStep(-150.f, 10.f, S));
		const float Deep = P.Y > Edge ? FMath::SmoothStep(30.f, 130.f, float(Top(P.X, P.Y) - P.Z)) : 1.f;
		return FMath::Lerp(Grass, Earth, FMath::Max(Deep, P.Y > Edge && S < 0.f ? .85f : 0.f)) * (1.f + Fine * .16f) * (P.Z < Solid ? Nook(P.X, P.Y, S) : 1.f);
	}

	int32 NearHole(const FVector& P, float Reach, bool& bUp)
	{
		int32 Best = -1;
		for (int32 i = 0; i < Holes; ++i) for (int32 k = 0; k < 2; ++k)
		{
			const float D = FVector2D::Distance(FVector2D(P), k ? Hole[i].Up : Hole[i].Under);
			if (D < Reach) { Reach = D; Best = i; bUp = k > 0; }
		}
		return Best;
	}
	FVector HoleSpot(int32 i, bool bUp) { const FVector2D P = bUp ? Hole[i].Up : Hole[i].Under; return AWildWorld::Ground(P.X, P.Y); }

	FVector Start(int32 Index)
	{
		static const FVector2D Places[] = {{-3800, 900}, {3800, 900}, {0, 2200}, {-7400, -400}, {7400, -400}, {0, -900}, {-4500, -2600}, {4500, -2600}};
		const FVector2D P = Places[Index % 8] + FVector2D(FRotator(0, Index * 77.f + (Index < 8 ? 0.f : 180.f), 0).Vector()) * 160.f;   // two share a room in a big team
		return AWildWorld::Ground(P.X, P.Y);
	}

	// ---- Finding the way: squares of a metre

	static constexpr int32 Grid = 180;
	static constexpr float Square = 100.f;
	static TArray<uint8> Free[2], Gate;   // for animals and hunters; and which soft wall is here
	static int32 At(const FVector& P) { return FMath::Clamp(int32((P.X + 9000.f) / Square), 0, Grid - 1) * Grid + FMath::Clamp(int32((P.Y + 9000.f) / Square), 0, Grid - 1); }
	static FVector Mid(int32 i) { return FVector((i / Grid + .5f) * Square - 9000.f, (i % Grid + .5f) * Square - 9000.f, 0); }

	void BuildNav(const TArray<FVector>& Obstacles)
	{
		Gate.Init(0, Grid * Grid);
		for (int32 k = 0; k < 2; ++k)
		{
			Free[k].Init(0, Grid * Grid);
			for (int32 i = 0; i < Grid * Grid; ++i) { const FVector P = Mid(i); Free[k][i] = IsOpen(P.X, P.Y, k > 0, k ? 44.f : 30.f); }
			for (const FVector& O : Obstacles)
				for (float x = -O.Z - 60.f; x <= O.Z + 60.f; x += 50.f) for (float y = -O.Z - 60.f; y <= O.Z + 60.f; y += 50.f)
				{
					const int32 i = At(FVector(O.X + x, O.Y + y, 0));
					if (FVector2D::Distance(FVector2D(Mid(i)), FVector2D(O.X, O.Y)) < O.Z + 38.f) Free[k][i] = 0;
				}
		}
		for (int32 w = 0; w < Walls; ++w)
			for (int32 i = 0; i < Grid * Grid; ++i)
			{
				const FVector P = FRotator(0, Wall[w].Yaw, 0).UnrotateVector(Mid(i) - FVector(Wall[w].At, 0));
				if (FMath::Abs(P.X) < 170.f && FMath::Abs(P.Y) < 420.f) Gate[i] = uint8(w + 1);
			}
	}

	static bool Shut(const UWorld* World, int32 Cell)
	{
		if (!Gate[Cell]) return false;
		const AHuntGameState* GS = World->GetGameState<AHuntGameState>();
		return !GS || !GS->IsWallOpen(Gate[Cell] - 1, 1.5f);
	}

	static int32 Closest(const FVector& P, bool bHunter)
	{
		if (!Free[0].Num()) return At(P);
		const int32 Middle = At(P), X = Middle / Grid, Y = Middle % Grid;
		if (Free[bHunter][Middle]) return Middle;
		int32 Best = -1;
		float Least = 1e9f;
		for (int32 r = 1; r < Grid && (Best < 0 || (r - 1) * Square < Least); ++r)
			for (int32 a = -r; a <= r; ++a) for (int32 k = 0; k < 4; ++k)
			{
				const int32 x = X + (k == 0 ? a : k == 1 ? a : k == 2 ? -r : r), y = Y + (k == 0 ? -r : k == 1 ? r : a);
				if (x < 0 || y < 0 || x >= Grid || y >= Grid || !Free[bHunter][x * Grid + y]) continue;
				const float D = FVector::Dist2D(Mid(x * Grid + y), P);
				if (D < Least) { Least = D; Best = x * Grid + y; }
			}
		return Best < 0 ? Middle : Best;
	}

	FVector Open(const FVector& P, bool bHunter)
	{
		if (IsOpen(P.X, P.Y, bHunter, 45.f)) return P;
		const FVector M = Mid(Closest(P, bHunter));
		return FVector(M.X, M.Y, AWildWorld::Height(M.X, M.Y) + FMath::Max(0.f, float(P.Z) - AWildWorld::Height(P.X, P.Y)));
	}

	FVector Random(const FVector& Near, float Radius, bool bHunter)
	{
		for (int32 i = 0; i < 50 && Free[0].Num(); ++i)
		{
			const FVector2D P = FVector2D(Near) + FMath::RandPointInCircle(Radius);
			if (FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) < 8900.f && Free[bHunter][At(FVector(P, 0))]) return AWildWorld::Ground(P.X, P.Y);
		}
		const FVector O = Open(FVector(Near.X, Near.Y, 0), bHunter);
		return AWildWorld::Ground(O.X, O.Y);
	}

	bool Straight(const UWorld* World, const FVector& From, const FVector& To, bool bHunter)
	{
		if (!Free[0].Num()) return true;
		const float Far = FVector::Dist2D(From, To);
		const int32 Steps = FMath::CeilToInt32(Far / 45.f);
		for (int32 i = 1; i <= Steps; ++i)
		{
			const int32 C = At(FMath::Lerp(From, To, float(i) / Steps));
			if ((!Free[bHunter][C] && i * 45.f > 90.f) || Shut(World, C)) return false;
		}
		return true;
	}

	void Path(const UWorld* World, const FVector& From, const FVector& To, bool bHunter, const FVector* Avoid, TArray<FVector>& Out, bool bHoles)
	{
		Out.Reset();
		if (!Free[0].Num()) return;
		const int32 A = Closest(From, bHunter), Z = Closest(To, bHunter);
		static TArray<float> Cost; static TArray<int32> Back, Seen; static int32 Stamp = 0;
		if (!Cost.Num()) { Cost.SetNumZeroed(Grid * Grid); Back.SetNumZeroed(Grid * Grid); Seen.SetNumZeroed(Grid * Grid); }
		++Stamp;
		struct FNode { float F; int32 I; bool operator<(const FNode& O) const { return F < O.F; } };
		TArray<FNode> Heap;
		// The other end of a hole, for whoever fits through.
		TMap<int32, TPair<int32, int32>> Doors;
		const AHuntGameState* GS = World->GetGameState<AHuntGameState>();
		if (!bHunter && bHoles) for (int32 h = 0; h < Holes; ++h) if (GS && !GS->IsPlugged(h))
		{
			const int32 U = Closest(FVector(Hole[h].Under, 0), false), V = Closest(FVector(Hole[h].Up, 0), false);
			Doors.Add(U, {V, h}); Doors.Add(V, {U, h});
		}
		const FVector End = Mid(Z);
		auto Reach = [&](int32 I, float C, int32 By) { if (Seen[I] == Stamp && Cost[I] <= C) return; Seen[I] = Stamp; Cost[I] = C; Back[I] = By; Heap.HeapPush({C + .85f * float(FVector::Dist2D(Mid(I), End)), I}); };
		Reach(A, 0.f, -1);
		int32 Nearest = A, Turns = 0;
		float Least = 1e9f;
		while (Heap.Num() && ++Turns < 60000)
		{
			FNode N;
			Heap.HeapPop(N, EAllowShrinking::No);
			const float Left = FVector::Dist2D(Mid(N.I), End);
			if (N.F > Cost[N.I] + .85f * Left + .5f) continue;   // an old, longer way
			if (Left < Least) { Least = Left; Nearest = N.I; }
			if (N.I == Z) break;
			const int32 X = N.I / Grid, Y = N.I % Grid;
			for (int32 x = -1; x <= 1; ++x) for (int32 y = -1; y <= 1; ++y)
			{
				if ((!x && !y) || X + x < 0 || Y + y < 0 || X + x >= Grid || Y + y >= Grid) continue;
				const int32 I = (X + x) * Grid + Y + y;
				if (!Free[bHunter][I] || Shut(World, I)) continue;
				if (x && y && (!Free[bHunter][(X + x) * Grid + Y] || !Free[bHunter][X * Grid + Y + y])) continue;
				float C = Cost[N.I] + (x && y ? 141.f : 100.f);
				if (Avoid && FVector::DistSquared2D(Mid(I), *Avoid) < 1200.f * 1200.f) C += 350.f;
				Reach(I, C, N.I);
			}
			if (const TPair<int32, int32>* D = Doors.Find(N.I)) Reach(D->Key, Cost[N.I] + 900.f, N.I);
		}
		for (int32 I = Nearest; I >= 0; I = Back[I])
		{
			FVector P = Mid(I);
			if (Out.Num())   // through a hole from here to the next point?
				if (const TPair<int32, int32>* D = Doors.Find(I)) if (D->Key == At(Out.Last()) && FVector::Dist2D(P, Out.Last()) > 200.f) { bool bUp; NearHole(P, 400.f, bUp); P = HoleSpot(D->Value, P.Y > Edge); P.Z = D->Value + 1; }
			Out.Add(P);
		}
		Algo::Reverse(Out);
	}
}

// ---- Building it

void AWildWorld::BuildBurrow()
{
	using namespace Burrow;
	UMaterialInterface* Soil = UHuntArt::Get(this)->Material("M_Ground");
	TArray<FVector> V, Nrm; TArray<int32> T; TArray<FColor> C;
	auto Shade = [](const FLinearColor& Col) { return FColor(FMath::Clamp(Col.R, 0.f, 255.f), FMath::Clamp(Col.G, 0.f, 255.f), FMath::Clamp(Col.B, 0.f, 255.f)); };
	auto Sheet = [&](int32 Section, FVector2D Low, FVector2D High, float Cell, bool bCeiling)
	{
		V.Reset(); Nrm.Reset(); T.Reset(); C.Reset();
		const int32 Nx = FMath::RoundToInt32((High.X - Low.X) / Cell), Ny = FMath::RoundToInt32((High.Y - Low.Y) / Cell);
		auto Z = [bCeiling](float X, float Y) { return bCeiling ? Ceiling(X, Y) : Cap(X, Y); };
		FLowPoly::Lattice(Low, Cell, Nx, Ny, bCeiling ? 3 : 1, V, T, bCeiling, Z, [](const FVector2D& P) { return IsWall(P.X, P.Y); }, [&](const FVector2D& P) { return !bCeiling || Z(P.X, P.Y) > 4.f; });
		for (const FVector& P : V)
		{
			const FVector N = FVector(Z(P.X - 60, P.Y) - Z(P.X + 60, P.Y), Z(P.X, P.Y - 60) - Z(P.X, P.Y + 60), 120.f).GetSafeNormal();
			Nrm.Add(bCeiling ? -N : N);
			FLinearColor Col = Colour(FVector(P.X, P.Y, bCeiling ? P.Z : 5000.f)) * (bCeiling ? .9f : 1.f);
			if (!bCeiling) { const float F = FMath::PerlinNoise2D(FVector2D(P) / 700.f + 3.f); Col = FMath::Lerp(FLinearColor(112, 138, 52), FLinearColor(150, 146, 62), FMath::SmoothStep(-.25f, .25f, F)); }
			C.Add(Shade(Col));
		}
		Roof->CreateMeshSection(Section, V, T, Nrm, TArray<FVector2D>(), C, TArray<FProcMeshTangent>(), bCeiling);
		Roof->SetMaterial(Section, Soil);
	};
	Sheet(0, FVector2D(-9000, -9000), FVector2D(9000, Edge), 75.f, true);
	Sheet(1, FVector2D(-12000, -12000), FVector2D(12000, Edge), 150.f, false);
	// The face of the hill above the end of each tunnel.
	V.Reset(); Nrm.Reset(); T.Reset(); C.Reset();
	for (const float Mid : RampX)
		for (int32 i = 0; i <= 26; ++i)
		{
			const float X = Mid - 520.f + i * 40.f;
			const int32 a = V.Num();
			V.Add(FVector(X, Edge, FMath::Min(Ceiling(X, Edge), Solid - 5.f))); V.Add(FVector(X, Edge, Solid - 1.f));
			for (int32 k = 0; k < 2; ++k) { Nrm.Add(FVector(0, 1, 0)); C.Add(k ? FColor(126, 104, 58) : FColor(112, 76, 48)); }
			if (i) for (const FIntVector& Q : {FIntVector(a - 2, a - 1, a), FIntVector(a - 1, a + 1, a)}) { int32 b = Q.Y, d = Q.Z; if (FLowPoly::Normal(V[Q.X], V[b], V[d]).Y < 0) Swap(b, d); T.Append({Q.X, b, d}); }
		}
	Roof->CreateMeshSection(2, V, T, Nrm, TArray<FVector2D>(), C, TArray<FProcMeshTangent>(), true);
	Roof->SetMaterial(2, Soil);
	Roof->bCastShadowAsTwoSided = true;
	Roof->SetCastShadow(true);
	Roof->MarkRenderStateDirty();

	// Nobody walks on top of the hill. Bodies stop here, darts and cameras do not.
	UBoxComponent* Fence = NewObject<UBoxComponent>(this, "HillFence");
	Fence->SetNetAddressable();
	Fence->SetupAttachment(RootComponent);
	Fence->SetRelativeLocation(FVector(0, Edge - 60.f, Solid + 2005.f));
	Fence->SetBoxExtent(FVector(PlayHalfSize + 400.f, 40.f, 2000.f));
	Fence->SetCollisionProfileName("BlockAll");
	Fence->SetCollisionObjectType(ECC_WorldDynamic);   // darts look for things that are WorldStatic
	Fence->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Fence->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Fence->RegisterComponent();

	auto Loose = [&](FName Name, FName Mesh, const FTransform& Where, bool bSolid)
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this, Name);
		M->SetNetAddressable();
		M->SetStaticMesh(UHuntArt::Get(this)->Mesh(Mesh));
		M->SetCollisionProfileName(bSolid ? "BlockAll" : "NoCollision");
		M->SetupAttachment(RootComponent);
		M->RegisterComponent();
		M->SetWorldTransform(Where);
		return M;
	};
	for (int32 i = 0; i < Walls; ++i) SoftWalls.Add(Loose(*FString::Printf(TEXT("Soft%d"), i), "SoftDirt", FTransform(FRotator(0, Burrow::Wall[i].Yaw, 0), Ground(Burrow::Wall[i].At.X, Burrow::Wall[i].At.Y)), true));
	for (int32 i = 0; i < Holes * 2; ++i)
	{
		Plugs.Add(Loose(*FString::Printf(TEXT("Plug%d"), i), "HolePlug", FTransform(FRotator(0, i * 71.f, 0), HoleSpot(i / 2, i % 2 > 0)), false));
		Plugs.Last()->SetVisibility(false);
	}

	auto Light = [&](const FVector& At, const FLinearColor& Colour, float Power, float Radius)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetLightColor(Colour);
		L->SetAttenuationRadius(Radius);
		L->SetCastShadows(false);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(Power);
		L->SetSpecularScale(.15f);
		L->MaxDrawDistance = 5200.f;
		L->MaxDistanceFadeRange = 900.f;
		L->SetupAttachment(RootComponent);
		L->RegisterComponent();
		L->SetWorldLocation(At);
	};
	for (const FVector4& G : Glows)
	{
		const int32 Which = int32(G.W);   // 0 and 1 are mushrooms, 2 a lantern
		Light(FVector(G.X, G.Y, G.Z), Which == 2 ? FLinearColor(1.f, .56f, .2f) : Which ? FLinearColor(.72f, .36f, 1.f) : FLinearColor(.16f, .86f, .72f), Which == 2 ? 34.f : 17.f, Which == 2 ? 1250.f : 1050.f);
	}
	Light(Ground(Camp.X, Camp.Y + 100, 620), FLinearColor(1.f, .7f, .42f), 90.f, 2600.f);
	Light(Ground(Pot.X, Pot.Y, 480), FLinearColor(1.f, .66f, .36f), 40.f, 1600.f);
	BuildNav(Obstacles);
}

void AWildWorld::TickBurrow(float Dt)
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC && PC->PlayerCameraManager)
	{
		const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
		Dark = Eye.Z > 5000.f || (Eye.Z > Burrow::Solid + 40.f && Eye.Y > Burrow::Edge - 200.f) ? 0.f : 1.f - FMath::SmoothStep(3300.f, 5500.f, float(Eye.Y));
		// It is the groundhogs' home, so they see a little more.
		Sky->SetIntensity(FMath::Lerp(SkyBright, Cast<AAnimalCharacter>(PC->GetPawn()) ? 2.6f : 1.8f, Dark));
	}
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	if (!GS) return;
	for (int32 i = 0; i < SoftWalls.Num(); ++i)
	{
		const bool bOpen = GS->IsWallOpen(i);
		if (SoftWalls[i]->IsVisible() != bOpen) continue;
		SoftWalls[i]->SetVisibility(!bOpen);
		SoftWalls[i]->SetCollisionEnabled(bOpen ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
		if (GS->IsRoundRunning()) if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Crumble", SoftWalls[i]->GetComponentLocation() + FVector(0, 0, 150), 1.f, 5000.f);
	}
	for (int32 i = 0; i < Plugs.Num(); ++i) Plugs[i]->SetVisibility(GS->IsPlugged(i / 2));
}
