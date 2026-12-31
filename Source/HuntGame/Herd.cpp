#include "Herd.h"
#include "LowPoly.h"
#include "WildWorld.h"
#include "WildBurrow.h"
#include "HuntGameMode.h"
#include "HunterCharacter.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/GameStateBase.h"

static constexpr float StopSeconds = 27.f;

AHerd::AHerd()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
}

float AHerd::Now() const { const AGameStateBase* GS = GetWorld()->GetGameState(); return GS ? GS->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds(); }

void AHerd::Join(AWildWorld* InWorld)
{
	World = InWorld;
	Kind = AWildWorld::Kind;
	Each = Kind == EWild::Savanna ? 7 : Kind == EWild::Burrow ? 4 : 5;
	Count = Herds * Each;
	FindStops();
	FRandomStream R(501);
	for (int32 i = 0; i < Count; ++i)
	{
		FMember& M = Members.AddDefaulted_GetRef();
		const float A = (i % Each) * 2.39996f, D = 170.f + 190.f * FMath::Sqrt(float(i % Each)) + R.FRandRange(-40, 40);
		M.Offset = FVector(FMath::Cos(A), FMath::Sin(A), 0) * D * (Kind == EWild::Burrow ? .55f : 1.f);
		M.Delay = R.FRandRange(0.f, 3.f);
		M.Yaw = R.FRandRange(0.f, 360.f);
		M.Scale = i % Each > (Each == 7 ? 4 : Each - 2) ? R.FRandRange(.62f, .75f) : R.FRandRange(.94f, 1.04f);   // a young one or two in each herd
		M.Gait.Time = R.FRandRange(0.f, 20.f);
		M.Where = M.Last = Place(i, Now());
	}
	const TArray<FBone>& Bones = WildRig::Bones(Kind);
	TArray<FName> Names;
	TArray<int32> Times;
	for (const FBone& B : Bones)
	{
		int32 Set = Names.Find(B.Mesh);
		if (Set == INDEX_NONE) { Set = Names.Add(B.Mesh); Times.Add(0); }
		Slot.Add(MakeTuple(Set, Times[Set]++));
	}
	Sorts = Names.Num();
	Alike.Init(0, HuntLooks::Furs);
	for (int32 i = 0; i < Count; ++i) Turn.Add(Alike[FurOf(i)]++);
	for (int32 f = 0; f < HuntLooks::Furs; ++f) for (int32 s = 0; s < Sorts; ++s)
	{
		UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(UHuntArt::Get(this)->Mesh(HuntLooks::Dressed(Names[s], f)));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetupAttachment(RootComponent);
		C->RegisterComponent();
		Sets.Add(C);
		Spots.AddDefaulted_GetRef().AddDefaulted(Times[s] * Alike[f]);
	}
	for (int32 i = 0; i < Sets.Num(); ++i)
	{
		Sets[i]->AddInstances(Spots[i], false, true);
		Sets[i]->PerInstancePrevTransform.Init(FMatrix::Identity, Spots[i].Num());   // so that moving ones do not smear
	}
	OldSpots = Spots;
}

bool AHerd::IsGood(const FVector& P)
{
	const EWild Map = AWildWorld::Kind;
	if (FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) > AWildWorld::PlayHalfSize - 500.f) return false;
	if (Map == EWild::Burrow) return Burrow::IsOpen(P.X, P.Y, true, 90.f);
	return AWildWorld::GroundNormal(P.X, P.Y).Z > (Map == EWild::Mountain ? .72f : .8f) && AWildWorld::Depth(P.X, P.Y) <= (Map == EWild::Swamp ? 60.f : 4.f);
}

/** The same places on every PC: a round trip of six stops for each herd, with nothing but good ground in between. */
void AHerd::FindStops()
{
	if (Kind == EWild::Savanna) return;
	static const FVector2D Usual[Herds] = {{-4700, -900}, {4600, -1300}, {-3600, 5000}, {4700, 5600}}, Hill[Herds] = {{-1700, 7300}, {3600, 7500}, {0, -900}, {-7400, -400}};
	FRandomStream R(907 + int32(Kind));
	auto Clear = [](const FVector& A, const FVector& B)
	{
		const int32 Steps = FMath::CeilToInt32(FVector::Dist2D(A, B) / 140.f);
		for (int32 i = 1; i <= Steps; ++i) if (!IsGood(FMath::Lerp(A, B, float(i) / Steps))) return false;
		return true;
	};
	for (int32 H = 0; H < Herds; ++H)
	{
		const FVector Home((Kind == EWild::Burrow ? Hill : Usual)[H], 0);
		const float Wide = Kind != EWild::Burrow ? 1500.f : Home.Y < Burrow::Edge ? 420.f : 1300.f;
		for (float Spread = Wide; !Stops[H].Num() && Spread < 5000.f; Spread += 500.f)
			for (int32 i = 0; i < 60 && !Stops[H].Num(); ++i) { const FVector P = Home + FRotator(0, R.FRandRange(0.f, 360.f), 0).Vector() * R.FRandRange(0.f, Spread); if (IsGood(P)) Stops[H].Add(P); }
		if (!Stops[H].Num()) Stops[H].Add(Home);
		for (int32 i = 0; i < 300 && Stops[H].Num() < 6; ++i)
		{
			const FVector P = Stops[H][0] + FRotator(0, R.FRandRange(0.f, 360.f), 0).Vector() * R.FRandRange(Wide * .3f, Wide);
			if (IsGood(P) && Clear(Stops[H].Last(), P) && Clear(P, Stops[H][0])) Stops[H].Add(P);
		}
	}
}

FVector AHerd::Middle(int32 H, int32 Stop) const
{
	if (Stops[H].Num()) return Stops[H][Stop % Stops[H].Num()];
	static const FVector2D Homes[Herds] = {{-4700, -900}, {4600, -1300}, {-3600, 5000}, {4700, 5600}};
	const float A = Stop * 2.4f + H * 1.3f;
	return FVector(Homes[H].X + FMath::Cos(A) * 1300.f, Homes[H].Y + FMath::Sin(A) * 1300.f, 0);
}

FVector AHerd::Place(int32 i, float Time) const
{
	const FMember& M = Members[i];
	const int32 H = i / Each;
	const float T = (Time + H * 6.7f) / StopSeconds + 10.f;
	const int32 Stop = FMath::FloorToInt32(T);
	const float Along = FMath::SmoothStep(0.f, 1.f, FMath::Clamp(((T - Stop) * StopSeconds - M.Delay) / 8.5f, 0.f, 1.f));
	const FVector Mid = FMath::Lerp(Middle(H, Stop), Middle(H, Stop + 1), Along);
	FVector P = Mid + M.Offset.RotateAngleAxis(Stop * 40.f + Along * 40.f, FVector::UpVector);
	if (Kind != EWild::Savanna) for (int32 k = 0; k < 4 && !IsGood(P); ++k) P = FMath::Lerp(P, Mid, .45f);   // closer together where there is little room
	for (const FVector& O : World->Obstacles)   // around trees and rocks
	{
		const FVector2D Off(P.X - O.X, P.Y - O.Y);
		const float D = Off.Size(), Gap = O.Z + 45.f;
		if (D < Gap && D > 1.f) { P.X += Off.X / D * (Gap - D); P.Y += Off.Y / D * (Gap - D); }
	}
	return AWildWorld::Ground(P.X, P.Y, Kind == EWild::Swamp ? FMath::Max(0.f, AWildWorld::Depth(P.X, P.Y) - 24.f) : 0.f);   // otters float
}

void AHerd::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!World || Dt <= 0.f) return;
	const float Time = Now();
	const TArray<FBone>& Bones = WildRig::Bones(Kind);
	const FSpecies& Sp = WildRig::Species(Kind);
	AActor* Prey = ChargeHerd >= 0 && Time > ChargeFrom ? ChargeWho.Get() : nullptr;
	if (ChargeHerd >= 0 && Time > ChargeFrom && (!Prey || Time > ChargeFrom + ChargeSeconds)) EndCharge();
	if (Prey && Kind == EWild::Burrow && Time > NextWay)   // through the tunnels
	{
		NextWay = Time + 1.f;
		Burrow::Path(GetWorld(), Members[ChargeHerd * Each].Where, Prey->GetActorLocation(), true, nullptr, Way, false);
	}
	bool bGot = false;
	Swap(Spots, OldSpots);
	TArray<FTransform> Pose;
	for (int32 i = 0; i < Count; ++i)
	{
		FMember& M = Members[i];
		const bool bAsleep = Time < M.SleepUntil;
		M.Last = M.Where;
		const bool bRuns = Prey && ChargeHerd == i / Each && !bAsleep;
		if (bRuns)
		{
			const FVector Him = Prey->GetActorLocation();
			FVector To = Him + M.Offset * .12f;
			if (Kind == EWild::Burrow && !Burrow::Straight(GetWorld(), M.Where, Him, true)) for (int32 k = Way.Num() - 1; k >= 0; --k) if (k == 0 || Burrow::Straight(GetWorld(), M.Where, Way[k], true)) { To = Way[k]; break; }
			M.Where += (To - M.Where).GetClampedToMaxSize2D(ChargeSpeed * Dt) * FVector(1, 1, 0);
			for (const FVector& O : World->Obstacles)
			{
				const FVector2D Off(M.Where.X - O.X, M.Where.Y - O.Y);
				const float D = Off.Size(), Gap = O.Z + 35.f;
				if (D < Gap && D > 1.f) { M.Where.X += Off.X / D * (Gap - D); M.Where.Y += Off.Y / D * (Gap - D); }
			}
			M.Where.Z = AWildWorld::Height(M.Where.X, M.Where.Y) + (Kind == EWild::Swamp ? FMath::Max(0.f, AWildWorld::Depth(M.Where.X, M.Where.Y) - 24.f) : 0.f);
			bGot |= FVector::Dist2D(M.Where, Him) < 125.f && FMath::Abs(Him.Z - M.Where.Z) < 260.f;
		}
		const FVector Goal = bRuns ? M.Where : Place(i, Time);
		if (!bAsleep && !bRuns)   // after a nap it hurries back to its herd
		{
			const FVector Step = Goal - M.Where;
			M.Where = Step.Size2D() > 1500.f && M.SleepUntil <= 0.f ? Goal : M.Where + Step.GetClampedToMaxSize2D(700.f * Dt);
			M.Where.Z = AWildWorld::Height(M.Where.X, M.Where.Y) + (Kind == EWild::Swamp ? FMath::Max(0.f, AWildWorld::Depth(M.Where.X, M.Where.Y) - 24.f) : 0.f);
		}
		const FVector V = (M.Where - M.Last) / Dt;
		M.Speed = FMath::FInterpTo(M.Speed, FMath::Min(900.f, float(V.Size2D())), Dt, 8.f);
		if (V.Size2D() > 60.f) M.Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(M.Yaw, float(V.Rotation().Yaw)), -400.f * Dt, 400.f * Dt);
		FGait& G = M.Gait;
		G.Time += Dt;
		G.Walk = FMath::Clamp(M.Speed / 300.f, 0.f, 1.f);
		G.Run = FMath::Clamp((M.Speed - Sp.Walk) / 400.f, 0.f, 1.f);
		G.Swim = Kind == EWild::Swamp && AWildWorld::Depth(M.Where.X, M.Where.Y) > 45.f ? 1.f : 0.f;
		WildRig::Move(G, WildRig::PaceOf(Sp), FRotator(0, M.Yaw, 0).Vector() * M.Speed / M.Scale, M.Yaw, false, Dt);
		// Mostly grazing when they stand still, and now and then a look around.
		const bool bGraze = M.Speed < 60.f && FMath::Sin(Time * .35f + i * 2.1f) > -.35f;
		G.Low = FMath::FInterpTo(G.Low, bGraze && !bAsleep ? 1.f : 0.f, Dt, 3.f);
		G.Sleep = FMath::FInterpTo(G.Sleep, bAsleep ? 1.f : 0.f, Dt, 5.f);
		WildRig::Pose(Kind, G, Pose);
		const FTransform Root(FRotator(0, M.Yaw, G.Sleep * 82.f), M.Where, FVector(M.Scale));
		for (int32 b = 0; b < Bones.Num(); ++b)
		{
			Pose[b] = Pose[b] * (Bones[b].Parent < 0 ? Root : Pose[Bones[b].Parent]);
			Spots[SetOf(b, i)][SpotOf(b, i)] = Pose[b];
		}
	}
	for (int32 i = 0; i < Sets.Num(); ++i) Sets[i]->BatchUpdateInstancesTransforms(0, Spots[i], OldSpots[i], true, true, true);
	if (!bGot) return;
	AHunterCharacter* Hunter = Cast<AHunterCharacter>(Prey);
	EndCharge();
	if (AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) if (Hunter) GM->Trample(Hunter);
}

void AHerd::Charge(int32 Herd, AActor* Who, float From)
{
	if (Herd < 0 || Herd >= Herds) return;
	ChargeHerd = Herd;
	ChargeWho = Who;
	ChargeFrom = From;
	NextWay = 0.f;
	Way.Reset();
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Hoof", Members[Herd * Each].Where, 1.f, 9000.f, .6f);
}

/** Back home, on foot. In the tunnels nobody sees how. */
void AHerd::EndCharge()
{
	if (ChargeHerd >= 0) for (int32 i = ChargeHerd * Each; i < (ChargeHerd + 1) * Each; ++i) Members[i].SleepUntil = Kind == EWild::Burrow ? FMath::Min(Members[i].SleepUntil, 0.f) : FMath::Max(Members[i].SleepUntil, .01f);
	ChargeHerd = -1;
	ChargeWho = nullptr;
}

int32 AHerd::NearestHerd(const FVector& Near) const
{
	int32 Best = 0;
	float Least = 1e9f;
	for (int32 i = 0; i < Members.Num(); ++i)
	{
		const float D = FVector::Dist2D(Members[i].Where, Near);
		if (Now() >= Members[i].SleepUntil && D < Least) { Least = D; Best = i / Each; }
	}
	return Best;
}

void AHerd::Around(const FVector& Where, float Radius, TArray<int32>& Out) const
{
	for (int32 i = 0; i < Members.Num(); ++i) if (Now() >= Members[i].SleepUntil && FVector::DistSquared(Members[i].Where, Where) < Radius * Radius) Out.Add(i);
}

int32 AHerd::DartTouches(const FVector& From, const FVector& To, float& Along) const
{
	int32 Found = -1;
	Along = 2.f;
	for (int32 i = 0; i < Members.Num(); ++i)
	{
		const FMember& M = Members[i];
		if (M.SleepUntil > Now()) continue;
		if (FMath::PointDistToSegmentSquared(M.Where, From, To) > FMath::Square(400.f)) continue;
		for (const WildRig::FTarget& Part : WildRig::Targets(Kind))   // the same body as the animals that people play
		{
			const FTransform& Bone = Spots[SetOf(Part.Bone, i)][SpotOf(Part.Bone, i)];
			FVector A, B;
			FMath::SegmentDistToSegmentSafe(From, To, Bone.TransformPosition(Part.A), Bone.TransformPosition(Part.B), A, B);
			const float T = FVector::Dist(From, A) / FMath::Max(1.f, FVector::Dist(From, To));
			if (FVector::Dist(A, B) < (Part.Radius + 3.f) * M.Scale && T < Along) { Along = T; Found = i; }
		}
	}
	return Along <= 1.f ? Found : -1;
}

void AHerd::Down(int32 Index, float Until) { if (Members.IsValidIndex(Index)) Members[Index].SleepUntil = Until; }

FVector AHerd::Nearest(const FVector& Near) const
{
	FVector Best = Near;
	float Closest = 1e9f;
	const float Time = Now();
	for (int32 H = 0; H < Herds; ++H)
	{
		const float T = (Time + H * 6.7f + 2.f) / StopSeconds + 10.f;
		const int32 Stop = FMath::FloorToInt32(T);
		const FVector P = FMath::Lerp(Middle(H, Stop), Middle(H, Stop + 1), FMath::Clamp((T - Stop) * StopSeconds / 8.5f, 0.f, 1.f));
		const float D = FVector::Dist2D(P, Near);
		if (D < Closest) { Closest = D; Best = P; }
	}
	return Best;
}

bool AHerd::IsAmong(const FVector& Where) const
{
	int32 Close = 0;
	for (const FMember& M : Members) if (FVector::DistSquared2D(M.Where, Where) < FMath::Square(600.f)) ++Close;
	return Close >= 2;
}
