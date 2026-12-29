#include "Herd.h"
#include "LowPoly.h"
#include "WildWorld.h"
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
	FRandomStream R(501);
	for (int32 i = 0; i < Count; ++i)
	{
		FMember& M = Members.AddDefaulted_GetRef();
		const float A = (i % Each) * 2.39996f, D = 170.f + 190.f * FMath::Sqrt(float(i % Each)) + R.FRandRange(-40, 40);
		M.Offset = FVector(FMath::Cos(A), FMath::Sin(A), 0) * D;
		M.Delay = R.FRandRange(0.f, 3.f);
		M.Yaw = R.FRandRange(0.f, 360.f);
		M.Scale = i % Each > 4 ? R.FRandRange(.62f, .75f) : R.FRandRange(.94f, 1.04f);   // two young ones in each herd
		M.Gait.Time = R.FRandRange(0.f, 20.f);
		M.Where = M.Last = Place(i, Now());
	}
	const TArray<FBone>& Bones = WildRig::Bones(EWild::Savanna);
	TArray<FName> Names;
	for (const FBone& B : Bones)
	{
		int32 Set = Names.Find(B.Mesh);
		if (Set == INDEX_NONE)
		{
			Set = Names.Add(B.Mesh);
			UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this);
			C->SetMobility(EComponentMobility::Movable);
			C->SetStaticMesh(UHuntArt::Get(this)->Mesh(B.Mesh));
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetupAttachment(RootComponent);
			C->RegisterComponent();
			Sets.Add(C);
			Spots.AddDefaulted();
		}
		Slot.Add(MakeTuple(Set, Spots[Set].Num()));
		Spots[Set].AddDefaulted(Count);
	}
	for (int32 i = 0; i < Sets.Num(); ++i)
	{
		Sets[i]->AddInstances(Spots[i], false, true);
		Sets[i]->PerInstancePrevTransform.Init(FMatrix::Identity, Spots[i].Num());   // so that moving ones do not smear
	}
	OldSpots = Spots;
}

FVector AHerd::Middle(int32 H, int32 Stop) const
{
	static const FVector2D Homes[Herds] = {{-4700, -900}, {4600, -1300}, {-3600, 5000}, {4700, 5600}};
	const float A = Stop * 2.4f + H * 1.3f;
	return FVector(Homes[H].X + FMath::Cos(A) * 1300.f, Homes[H].Y + FMath::Sin(A) * 1300.f, 0);
}

FVector AHerd::Place(int32 i, float Time) const
{
	const FMember& M = Members[i];
	const int32 H = i / Each;
	const float T = (Time + H * 6.7f) / StopSeconds + 10.f;
	const int32 Stop = FMath::FloorToInt(T);
	const float Along = FMath::SmoothStep(0.f, 1.f, FMath::Clamp(((T - Stop) * StopSeconds - M.Delay) / 8.5f, 0.f, 1.f));
	FVector P = FMath::Lerp(Middle(H, Stop), Middle(H, Stop + 1), Along) + M.Offset.RotateAngleAxis(Stop * 40.f + Along * 40.f, FVector::UpVector);
	for (const FVector& O : World->Obstacles)   // around trees and rocks
	{
		const FVector2D Off(P.X - O.X, P.Y - O.Y);
		const float D = Off.Size(), Gap = O.Z + 45.f;
		if (D < Gap && D > 1.f) { P.X += Off.X / D * (Gap - D); P.Y += Off.Y / D * (Gap - D); }
	}
	return AWildWorld::Ground(P.X, P.Y);
}

void AHerd::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!World || Dt <= 0.f) return;
	const float Time = Now();
	const TArray<FBone>& Bones = WildRig::Bones(EWild::Savanna);
	const FSpecies& Sp = WildRig::Species(EWild::Savanna);
	Swap(Spots, OldSpots);
	TArray<FTransform> Pose;
	for (int32 i = 0; i < Count; ++i)
	{
		FMember& M = Members[i];
		const bool bAsleep = Time < M.SleepUntil;
		M.Last = M.Where;
		const FVector Goal = Place(i, Time);
		if (!bAsleep)   // after a nap it hurries back to its herd
		{
			const FVector Step = Goal - M.Where;
			M.Where = Step.Size2D() > 1500.f && M.SleepUntil <= 0.f ? Goal : M.Where + Step.GetClampedToMaxSize2D(700.f * Dt);
			M.Where.Z = AWildWorld::Height(M.Where.X, M.Where.Y);
		}
		const FVector V = (M.Where - M.Last) / Dt;
		M.Speed = FMath::FInterpTo(M.Speed, FMath::Min(900.f, float(V.Size2D())), Dt, 8.f);
		if (V.Size2D() > 60.f) M.Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(M.Yaw, float(V.Rotation().Yaw)), -400.f * Dt, 400.f * Dt);
		FGait& G = M.Gait;
		G.Time += Dt;
		G.Walk = FMath::Clamp(M.Speed / 300.f, 0.f, 1.f);
		G.Run = FMath::Clamp((M.Speed - Sp.Walk) / 400.f, 0.f, 1.f);
		WildRig::Move(G, WildRig::PaceOf(Sp), FRotator(0, M.Yaw, 0).Vector() * M.Speed / M.Scale, M.Yaw, false, Dt);
		// Mostly grazing when they stand still, and now and then a look around.
		const bool bGraze = M.Speed < 60.f && FMath::Sin(Time * .35f + i * 2.1f) > -.35f;
		G.Low = FMath::FInterpTo(G.Low, bGraze && !bAsleep ? 1.f : 0.f, Dt, 3.f);
		G.Sleep = FMath::FInterpTo(G.Sleep, bAsleep ? 1.f : 0.f, Dt, 5.f);
		WildRig::Pose(EWild::Savanna, G, Pose);
		const FTransform Root(FRotator(0, M.Yaw, G.Sleep * 82.f), M.Where, FVector(M.Scale));
		for (int32 b = 0; b < Bones.Num(); ++b)
		{
			Pose[b] = Pose[b] * (Bones[b].Parent < 0 ? Root : Pose[Bones[b].Parent]);
			Spots[Slot[b].Key][Slot[b].Value + i] = Pose[b];
		}
	}
	for (int32 i = 0; i < Sets.Num(); ++i) Sets[i]->BatchUpdateInstancesTransforms(0, Spots[i], OldSpots[i], true, true, true);
}

int32 AHerd::DartTouches(const FVector& From, const FVector& To, float& Along) const
{
	int32 Found = -1;
	Along = 2.f;
	for (int32 i = 0; i < Members.Num(); ++i)
	{
		const FMember& M = Members[i];
		if (M.SleepUntil > Now()) continue;
		const FTransform Root(FRotator(0, M.Yaw, 0), M.Where, FVector(M.Scale));
		FVector A, B;
		FMath::SegmentDistToSegmentSafe(From, To, Root.TransformPosition(FVector(0, 0, 55)), Root.TransformPosition(M.Gait.Low > .5f ? FVector(55, 0, 60) : FVector(28, 0, 125)), A, B);
		const float T = FVector::Dist(From, A) / FMath::Max(1.f, FVector::Dist(From, To));
		if (FVector::Dist(A, B) < 26.f * M.Scale && T < Along) { Along = T; Found = i; }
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
		const int32 Stop = FMath::FloorToInt(T);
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
