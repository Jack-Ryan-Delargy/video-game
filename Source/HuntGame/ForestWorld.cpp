#include "ForestWorld.h"
#include "HuntGame.h"
#include "DeerCharacter.h"
#include "HunterCharacter.h"
#include "LowPoly.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "ProceduralMeshComponent.h"

const FVector2D AForestWorld::Camp(0.f, -6500.f);
static constexpr int32 MaxTracks = 350;
static constexpr float TrackLife = 40.f;

static float CreekDistance(float X, float Y) { return FMath::Abs(Y - (900.f + 750.f * FMath::Sin(X / 2600.f))); }

float AForestWorld::Height(float X, float Y)
{
	float H = FMath::PerlinNoise2D(FVector2D(X, Y) / 3100.f + 7.3f) * 330.f + FMath::PerlinNoise2D(FVector2D(X, Y) / 900.f + 41.7f) * 55.f;
	const float Creek = CreekDistance(X, Y);
	H *= FMath::SmoothStep(300.f, 1900.f, Creek);
	H = FMath::Lerp(H, -135.f, 1.f - FMath::SmoothStep(130.f, 520.f, Creek));
	H *= FMath::SmoothStep(1300.f, 2600.f, float(FVector2D::Distance(FVector2D(X, Y), Camp)));
	return H + FMath::SmoothStep(PlayHalfSize - 200.f, PlayHalfSize + 2600.f, FMath::Max(FMath::Abs(X), FMath::Abs(Y))) * 1500.f;
}

FVector AForestWorld::GroundNormal(float X, float Y)
{
	return FVector(Height(X - 60, Y) - Height(X + 60, Y), Height(X, Y - 60) - Height(X, Y + 60), 120.f).GetSafeNormal();
}

AForestWorld::AForestWorld()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	RootComponent->SetMobility(EComponentMobility::Movable);

	GroundMesh = CreateDefaultSubobject<UProceduralMeshComponent>("Ground");
	GroundMesh->SetupAttachment(RootComponent);
	GroundMesh->bUseAsyncCooking = false;
	GroundMesh->SetCollisionProfileName("BlockAll");
	Water = CreateDefaultSubobject<UProceduralMeshComponent>("Water");
	Water->SetupAttachment(RootComponent);
	Water->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Water->SetCastShadow(false);

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>("Sun");
	Sun->SetupAttachment(RootComponent);
	Sun->SetRelativeRotation(FRotator(-33.f, 38.f, 0.f));
	Sun->SetIntensity(7.f);
	Sun->SetLightColor(FLinearColor(1.f, .86f, .68f));
	Sun->SetAtmosphereSunLight(true);
	Sun->DynamicShadowDistanceMovableLight = 9000.f;
	Sun->DynamicShadowCascades = 4;

	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>("Atmosphere");
	Atmosphere->SetupAttachment(RootComponent);
	Sky = CreateDefaultSubobject<USkyLightComponent>("Sky");
	Sky->SetupAttachment(RootComponent);
	Sky->bRealTimeCapture = true;
	Sky->SetIntensity(3.f);
	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>("Fog");
	Fog->SetupAttachment(RootComponent);
	Fog->SetRelativeLocation(FVector(0, 0, 100));
	Fog->SetFogDensity(.01f);
	Fog->SetFogMaxOpacity(.7f);
	Fog->SetFogHeightFalloff(.12f);
	Fog->SetFogInscatteringColor(FLinearColor(.46f, .36f, .28f));

	Post = CreateDefaultSubobject<UPostProcessComponent>("Post");
	Post->SetupAttachment(RootComponent);
	Post->bUnbound = true;
	Post->Settings.bOverride_AutoExposureMethod = true;
	Post->Settings.AutoExposureMethod = AEM_Manual;
	Post->Settings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	Post->Settings.AutoExposureApplyPhysicalCameraExposure = false;
	Post->Settings.bOverride_AutoExposureBias = true;
	Post->Settings.AutoExposureBias = .45f;
	Post->Settings.bOverride_VignetteIntensity = true;
	Post->Settings.VignetteIntensity = .3f;

	FireLight = CreateDefaultSubobject<UPointLightComponent>("FireLight");
	FireLight->SetupAttachment(RootComponent);
	FireLight->SetLightColor(FLinearColor(1.f, .45f, .12f));
	FireLight->SetAttenuationRadius(900.f);
	FireLight->SetCastShadows(false);
	FireLight->SetIntensityUnits(ELightUnits::Unitless);
	FireLight->SetIntensity(20.f);

	Overview = CreateDefaultSubobject<UCameraComponent>("Overview");
	Overview->SetupAttachment(RootComponent);
	for (int32 i = 0; i < 4; ++i)
	{
		UBoxComponent* Wall = CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("Wall%d"), i));
		Wall->SetupAttachment(RootComponent);
		const float Out = PlayHalfSize + 350.f;
		Wall->SetRelativeLocation(i < 2 ? FVector(i ? Out : -Out, 0, 1000) : FVector(0, i == 2 ? Out : -Out, 1000));
		Wall->SetBoxExtent(i < 2 ? FVector(100, Out, 3000) : FVector(Out, 100, 3000));
		Wall->SetCollisionProfileName("BlockAll");
		// Walls stop bodies, but not sight or the camera.
		Wall->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		Wall->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	}
}

AForestWorld* AForestWorld::Get(const UObject* Context)
{
	if (UWorld* W = Context ? Context->GetWorld() : nullptr)
		for (TActorIterator<AForestWorld> It(W); It; ++It) return *It;
	return nullptr;
}

void AForestWorld::BeginPlay()
{
	Super::BeginPlay();
	FParse::Value(FCommandLine::Get(), TEXT("HuntShots="), ShotEvery);
	if (FParse::Param(FCommandLine::Get(), TEXT("HuntPhotos"))) Photo = 0;
	const bool bShotTest = FParse::Param(FCommandLine::Get(), TEXT("HuntShotTest"));
	if (bShotTest) UHuntArt::Get(this)->bKeepShapes = true;
	const double Start = FPlatformTime::Seconds();
	BuildGround();
	BuildPlants();
	BuildCamp();
	for (int32 i = 0; i < 2; ++i)
	{
		TArray<FTransform> Hidden;
		Hidden.Init(FTransform(FQuat::Identity, FVector(0, 0, -5000), FVector(.01f)), MaxTracks);
		TrackMeshes[i] = AddInstances(i ? "DartDrop" : "Hoofprint", Hidden, false, false, 0.f);
	}
	Tracks.SetNum(MaxTracks * 2);
	ClearTracks();
	UE_LOG(LogHunt, Log, TEXT("Forest built in %.2f s"), FPlatformTime::Seconds() - Start);
	if (bShotTest) ShotTest();
}

void AForestWorld::BuildGround()
{
	const float Half = PlayHalfSize + 3000.f, Cell = 120.f;
	const int32 N = FMath::RoundToInt(2 * Half / Cell), Row = N + 1;
	TArray<FVector> V, Nrm; TArray<int32> T; TArray<FVector2D> UV; TArray<FColor> C; TArray<FProcMeshTangent> Tan;
	for (int32 X = 0; X <= N; ++X) for (int32 Y = 0; Y <= N; ++Y)
	{
		const FVector P = Ground(-Half + X * Cell, -Half + Y * Cell);
		const FVector2D Flat(P);
		const float Creek = CreekDistance(P.X, P.Y);
		const float Patch = FMath::PerlinNoise2D(Flat / 700.f + 3.f), Fine = FMath::PerlinNoise2D(Flat / 330.f + 9.f);
		FLinearColor Col = FMath::Lerp(FLinearColor(134, 92, 48), FLinearColor(110, 106, 52), FMath::SmoothStep(-.22f, .22f, Patch));
		Col = FMath::Lerp(Col, FLinearColor(180, 106, 46), .6f * FMath::SmoothStep(.1f, .35f, Fine));
		if (Creek < 420.f) Col = FMath::Lerp(FLinearColor(146, 126, 92), Col, FMath::SmoothStep(250.f, 420.f, Creek));
		const float ToCamp = FVector2D::Distance(Flat, Camp);
		if (ToCamp < 1300.f) Col = FMath::Lerp(FLinearColor(128, 98, 66), Col, FMath::SmoothStep(700.f, 1300.f, ToCamp));
		Col *= 1.f + Fine * .14f;
		V.Add(P); Nrm.Add(GroundNormal(P.X, P.Y)); UV.Add(Flat / 100.f); Tan.Add(FProcMeshTangent(1, 0, 0));
		C.Add(FColor(FMath::Clamp(Col.R, 0.f, 255.f), FMath::Clamp(Col.G, 0.f, 255.f), FMath::Clamp(Col.B, 0.f, 255.f)));
	}
	auto Add = [&](int32 A, int32 B, int32 D) { if (FLowPoly::Normal(V[A], V[B], V[D]).Z < 0) Swap(B, D); T.Append({A, B, D}); };
	for (int32 X = 0; X < N; ++X) for (int32 Y = 0; Y < N; ++Y)
	{
		const int32 A = X * Row + Y, B = A + Row, D = B + 1, E = A + 1;
		if ((X + Y) & 1) { Add(A, B, D); Add(A, D, E); } else { Add(A, B, E); Add(B, D, E); }
	}
	GroundMesh->CreateMeshSection(0, V, T, Nrm, UV, C, Tan, true);
	GroundMesh->SetMaterial(0, UHuntArt::Get(this)->Material("M_Ground"));

	const float S = PlayHalfSize + 500.f;
	Water->CreateMeshSection(0, {FVector(-S, -400, -80), FVector(S, -400, -80), FVector(S, 2200, -80), FVector(-S, 2200, -80)}, {0, 2, 1, 0, 3, 2},
		{FVector::UpVector, FVector::UpVector, FVector::UpVector, FVector::UpVector}, {FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1)},
		TArray<FColor>(), TArray<FProcMeshTangent>(), false);
	Water->SetMaterial(0, UHuntArt::Get(this)->Material("M_Water"));
}

UInstancedStaticMeshComponent* AForestWorld::AddInstances(FName Mesh, const TArray<FTransform>& Where, bool bCollide, bool bShadow, float CullDistance)
{
	// Named components so that players standing on a rock or log agree on it across the network.
	UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this, *FString::Printf(TEXT("Inst_%s"), *Mesh.ToString()));
	C->SetNetAddressable();
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(UHuntArt::Get(this)->Mesh(Mesh));
	C->SetCollisionProfileName(bCollide ? "BlockAll" : "NoCollision");
	C->SetCastShadow(bShadow);
	if (CullDistance > 0) C->SetCullDistances(CullDistance * .8f, CullDistance);
	C->SetupAttachment(RootComponent);
	C->RegisterComponent();
	C->AddInstances(Where, false);
	return C;
}

void AForestWorld::BuildPlants()
{
	FRandomStream R(Seed);
	TMap<FName, TArray<FTransform>> Spots;
	TArray<FVector> Solid;   // X, Y, radius of things that must not overlap
	auto Free = [&](const FVector2D& P, float Radius, float CampGap, float CreekGap)
	{
		if (FVector2D::Distance(P, Camp) < CampGap || CreekDistance(P.X, P.Y) < CreekGap) return false;
		for (const FVector& S : Solid) if (FVector2D::DistSquared(P, FVector2D(S.X, S.Y)) < FMath::Square(Radius + S.Z)) return false;
		return true;
	};
	auto Random = [&](float Half) { const float X = R.FRandRange(-Half, Half); return FVector2D(X, R.FRandRange(-Half, Half)); };
	auto Put = [&](FName Mesh, const FVector2D& P, float Scale, float Sink, bool bTilt)
	{
		FQuat Q(FVector::UpVector, R.FRandRange(0, 2 * PI));
		if (bTilt) Q = FQuat::FindBetweenNormals(FVector::UpVector, GroundNormal(P.X, P.Y)) * Q;
		Spots.FindOrAdd(Mesh).Add(FTransform(Q, Ground(P.X, P.Y, -Sink), FVector(Scale)));
	};

	for (int32 i = 0; i < 1500 && Solid.Num() < 640; ++i)
	{
		const FVector2D P = Random(PlayHalfSize + 1800.f);
		if (FMath::PerlinNoise2D(P / 1500.f + 21.f) < -.28f) continue;   // clearings
		if (!Free(P, 185.f, 1500.f, 420.f)) continue;
		const int32 Kind = R.RandRange(0, 9);
		const float Scale = R.FRandRange(.8f, 1.35f);
		if (Kind < 7 && FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) < PlayHalfSize) Trees.Add(FVector(P.X, P.Y, Scale));
		Put(*(Kind < 7 ? FString::Printf(TEXT("Maple%d"), Kind % 4) : FString::Printf(TEXT("Pine%d"), Kind % 2)), P, Scale, 0.f, false);
		Solid.Add(FVector(P.X, P.Y, 170.f));
	}
	for (int32 i = 0; i < 75; ++i)
	{
		const FVector2D P = Random(PlayHalfSize);
		if (!Free(P, 120.f, 1500.f, 0.f)) continue;
		Put(*FString::Printf(TEXT("Rock%d"), R.RandRange(0, 1)), P, R.FRandRange(.6f, 1.7f), 12.f, true);
		Solid.Add(FVector(P.X, P.Y, 130.f));
	}
	for (int32 i = 0; i < 60; ++i)
	{
		const FVector2D P = Random(PlayHalfSize - 300.f);
		if (!Free(P, 190.f, 1600.f, 420.f)) continue;
		Put("Log", P, R.FRandRange(.85f, 1.2f), 6.f, true);
		Solid.Add(FVector(P.X, P.Y, 160.f));
	}
	for (int32 i = 0; i < 130; ++i)   // clumps of bushes make the hiding places
	{
		const FVector2D Middle = Random(PlayHalfSize - 200.f);
		const int32 Count = R.RandRange(1, 5);
		for (int32 j = 0; j < Count; ++j)
		{
			const FVector2D P = Middle + Random(260.f);
			if (FVector2D::Distance(P, Camp) < 1600.f || CreekDistance(P.X, P.Y) < 480.f) continue;
			const float Scale = R.FRandRange(1.05f, 1.6f);
			Put(*FString::Printf(TEXT("Bush%d"), R.RandRange(0, 2)), P, Scale, 8.f, false);
			Bushes.Add(FVector(P.X, P.Y, Scale));
		}
	}
	for (int32 i = 0; i < 6500; ++i)
	{
		const FVector2D P = Random(PlayHalfSize + 300.f);
		if (FVector2D::Distance(P, Camp) < 900.f || CreekDistance(P.X, P.Y) < 330.f || FMath::PerlinNoise2D(P / 700.f + 3.f) < -.15f) continue;
		Put("Grass", P, R.FRandRange(.8f, 1.7f), 0.f, false);
	}
	for (int32 i = 0; i < 160; ++i)
	{
		const FVector2D P = Random(PlayHalfSize);
		if (CreekDistance(P.X, P.Y) > 400.f) Put("Mushroom", P, R.FRandRange(.8f, 1.6f), 0.f, false);
	}
	for (int32 i = 0; i < 900; ++i)
	{
		const FVector2D P = Random(PlayHalfSize + 300.f);
		if (FVector2D::Distance(P, Camp) < 1100.f || CreekDistance(P.X, P.Y) < 430.f || FMath::PerlinNoise2D(P / 1100.f + 13.f) < -.05f) continue;
		Put(*FString::Printf(TEXT("Fern%d"), R.RandRange(0, 1)), P, R.FRandRange(.8f, 1.5f), 0.f, false);
	}
	for (int32 i = 0; i < 520; ++i)
	{
		const FVector2D P = Random(PlayHalfSize + 300.f);
		const float Creek = CreekDistance(P.X, P.Y);
		if (Creek > 190.f && Creek < 420.f) Put("Reeds", P, R.FRandRange(.8f, 1.3f), 0.f, false);
	}
	for (const FVector& T : Trees)   // fallen leaves under the maples
		for (int32 i = 0; i < 2; ++i)
			Put(*FString::Printf(TEXT("Litter%d"), R.RandRange(0, 3)), FVector2D(T) + Random(230.f), R.FRandRange(.9f, 1.3f), 0.f, true);
	int32 Total = 0;
	for (const auto& S : Spots)
	{
		const FString Name = S.Key.ToString();
		const bool bTree = Name.StartsWith(TEXT("Maple")) || Name.StartsWith(TEXT("Pine"));
		const bool bSmall = Name == TEXT("Grass") || Name == TEXT("Mushroom") || Name == TEXT("Reeds") || Name.StartsWith(TEXT("Fern")) || Name.StartsWith(TEXT("Litter"));
		AddInstances(S.Key, S.Value, bTree || Name.StartsWith(TEXT("Rock")) || Name == TEXT("Log"), !bSmall, bSmall ? 6000.f : 0.f);
		Total += S.Value.Num();
	}
	UE_LOG(LogHunt, Log, TEXT("Forest has %d plants and rocks"), Total);
}

FVector AForestWorld::CageSpot(int32 Index) const
{
	return Ground(Camp.X - 990.f + 330.f * (Index % 7), Camp.Y - 850.f);
}

void AForestWorld::BuildCamp()
{
	const float Cx = Camp.X, Cy = Camp.Y;
	auto At = [&](float X, float Y, float Yaw, float Scale = 1.f) { return FTransform(FRotator(0, Yaw, 0), Ground(Cx + X, Cy + Y), FVector(Scale)); };
	TArray<FTransform> Cages;
	for (int32 i = 0; i < 7; ++i) Cages.Add(FTransform(FRotator(0, 90, 0), CageSpot(i)));
	AddInstances("Cage", Cages, false, true, 0);
	AddInstances("Tent", {At(-620, -150, 20), At(620, -120, 165)}, true, true, 0);
	AddInstances("Campfire", {At(0, -150, 0)}, false, true, 0);
	AddInstances("Flame", {At(0, -150, 0)}, false, false, 0);
	AddInstances("Crate", {At(-330, -330, 12), At(-420, -360, 50), At(380, -330, 30), At(-370, -340, 70, .01f)}, true, true, 0);
	AddInstances("Log", {At(-190, -130, 5, .5f), At(190, -130, -8, .5f)}, true, true, 0);
	FireLight->SetWorldLocation(Ground(Cx, Cy - 150, 90));
	const FVector Eye = Ground(Cx + 900, Cy + 1050, 330);
	Overview->SetWorldLocationAndRotation(Eye, (Ground(Cx - 100, Cy - 250, 160) - Eye).Rotation());
}

void AForestWorld::AddTrack(const FVector& Where, float Yaw, bool bDartTrail)
{
	const int32 Kind = bDartTrail ? 1 : 0, Slot = NextTrack[Kind];
	NextTrack[Kind] = (Slot + 1) % MaxTracks;
	const FVector P = Ground(Where.X, Where.Y, 1.f);
	Tracks[Kind * MaxTracks + Slot] = {P, float(GetWorld()->GetTimeSeconds()), bDartTrail};
	const FQuat Q = FQuat::FindBetweenNormals(FVector::UpVector, GroundNormal(P.X, P.Y)) * FQuat(FRotator(0, Yaw, 0));
	TrackMeshes[Kind]->UpdateInstanceTransform(Slot, FTransform(Q, P, FVector(1.35f, 1.35f, .4f)), true, true, true);
}

bool AForestWorld::FindTree(const FVector& From, float Radius, FVector& Trunk, FVector& Perch) const
{
	float Best = FMath::Square(Radius);
	const FVector* Found = nullptr;
	for (const FVector& T : Trees)
	{
		const float D = FVector2D::DistSquared(FVector2D(T.X, T.Y), FVector2D(From.X, From.Y));
		if (D < Best) { Best = D; Found = &T; }
	}
	if (!Found) return false;
	Trunk = Ground(Found->X, Found->Y);
	const FVector Side = (From - Trunk).GetSafeNormal2D();
	Perch = Trunk + Side * 135.f * Found->Z + FVector(0, 0, 640.f * Found->Z);
	return true;
}

bool AForestWorld::FindBush(const FVector& From, float Radius, FVector& Middle) const
{
	float Best = FMath::Square(Radius);
	bool bFound = false;
	for (const FVector& B : Bushes)
	{
		const float D = FVector::DistSquared2D(FVector(B.X, B.Y, 0), From);
		if (D < Best) { Best = D; Middle = Ground(B.X, B.Y); bFound = true; }
	}
	return bFound;
}

bool AForestWorld::FindFreshTrack(const FVector& Near, float Radius, FVector& Out) const
{
	float Best = GetWorld()->GetTimeSeconds() - 15.f;
	bool bFound = false;
	for (const FTrack& T : Tracks)
		if (T.Time > Best && FVector::DistSquared2D(T.Where, Near) < FMath::Square(Radius)) { Best = T.Time; Out = T.Where; bFound = true; }
	return bFound;
}

void AForestWorld::ClearTracks()
{
	for (int32 i = 0; i < Tracks.Num(); ++i)
	{
		Tracks[i].Time = -1000.f;
		TrackMeshes[i / MaxTracks]->UpdateInstanceTransform(i % MaxTracks, FTransform(FQuat::Identity, FVector(0, 0, -5000), FVector(.01f)), true, false, true);
	}
	for (auto& C : TrackMeshes) C->MarkRenderStateDirty();
}

void AForestWorld::ShotTest()
{
	TArray<UInstancedStaticMeshComponent*> All;
	GetComponents(All);
	// Distance along a shot to the first thing drawn in its way, ignoring leaves.
	auto Drawn = [&](const FVector& A, const FVector& B)
	{
		float First = FVector::Dist(A, B);
		for (const UInstancedStaticMeshComponent* C : All)
		{
			const FString Name = C->GetName().Mid(5);
			const TArray<FVector>* Shape = C->GetCollisionEnabled() == ECollisionEnabled::NoCollision ? nullptr : UHuntArt::Get(this)->Shapes.Find(*Name);
			if (!Shape) continue;
			for (int32 i = 0; i < C->GetInstanceCount(); ++i)
			{
				FTransform T;
				C->GetInstanceTransform(i, T, true);
				if (FMath::PointDistToSegment(T.GetLocation(), A, B) > 1700.f) continue;
				const FVector LA = T.InverseTransformPosition(A), LB = T.InverseTransformPosition(B);
				for (int32 V = 0; V < Shape->Num(); V += 3)
				{
					FVector Hit, N;
					if (FMath::SegmentTriangleIntersection(LA, LB, (*Shape)[V], (*Shape)[V + 1], (*Shape)[V + 2], Hit, N)) First = FMath::Min(First, float(FVector::Dist(A, T.TransformPosition(Hit))));
				}
			}
		}
		return First;
	};
	FRandomStream R(77);
	TMap<FString, int32> Culprits;
	int32 Clear = 0, Snagged = 0, Blocked = 0, Leaked = 0, Fat = 0;
	for (int32 i = 0; i < 4000; ++i)
	{
		const FVector2D P(R.FRandRange(-8000, 8000), R.FRandRange(-8000, 8000));
		const FVector Eye = Ground(P.X, P.Y, 164.f);
		const FVector2D Q = P + FVector2D(FRotator(0, R.FRandRange(0, 360), 0).Vector()) * R.FRandRange(800, 5000);
		if (FMath::Max(FMath::Abs(Q.X), FMath::Abs(Q.Y)) > PlayHalfSize) continue;
		const FVector Aim = Ground(Q.X, Q.Y, R.FRandRange(50, 130));
		const FCollisionObjectQueryParams What(ECC_WorldStatic);
		FHitResult H, Ground1;
		if (GroundMesh->LineTraceComponent(Ground1, Eye, Aim, FCollisionQueryParams())) continue;   // over a hill
		if (GetWorld()->OverlapAnyTestByObjectType(Eye, FQuat::Identity, What, FCollisionShape::MakeSphere(40.f))) continue;
		const float Seen = Drawn(Eye, Aim), Full = FVector::Dist(Eye, Aim);
		const bool bHit = GetWorld()->LineTraceSingleByObjectType(H, Eye, Aim, What);
		if (Seen >= Full - 1.f)
		{
			++Clear;
			Snagged += bHit;
			if (bHit) ++Culprits.FindOrAdd(H.GetComponent() ? H.GetComponent()->GetName() : FString(TEXT("nothing")));
			Fat += GetWorld()->SweepTestByObjectType(Eye, Aim, FQuat::Identity, What, FCollisionShape::MakeSphere(9.f));
		}
		else { ++Blocked; Leaked += !bHit; }
	}
	UE_LOG(LogHunt, Log, TEXT("Shot test: %d clear shots, %d stopped by something not drawn there (%d with the old wide dart). %d blocked shots, %d went through."), Clear, Snagged, Fat, Blocked, Leaked);
	for (const auto& C : Culprits) UE_LOG(LogHunt, Log, TEXT("  %s: %d"), *C.Key, C.Value);
}

void AForestWorld::NextPhoto()
{
	const int32 N = Photo++;
	static const bool bPoster = FParse::Param(FCommandLine::Get(), TEXT("HuntPoster"));   // pictures for the loading screen
	const int32 Kind = bPoster ? 4 : N % 4;   // standing in a bush, lying in a bush, up a tree, open view
	const float Far[] = {450.f, 900.f, 1800.f};
	const float Away = Far[(N / 4) % 3];
	FRandomStream R(N + 5);
	if (Model) Model->Destroy();
	if (Model2) Model2->Destroy();
	FVector Spot = Ground(R.FRandRange(-6000, 6000), R.FRandRange(2500, 7000)), Trunk, Perch;
	if (Kind < 2) FindBush(Spot, 9000.f, Spot);
	if (Kind == 2 && FindTree(Spot, 9000.f, Trunk, Perch)) Spot = Perch;
	const FVector Side = FRotator(0, R.FRandRange(0, 360), 0).Vector();
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ADeerCharacter* D = Kind == 3 ? nullptr : GetWorld()->SpawnActor<ADeerCharacter>(Spot + FVector(0, 0, Kind == 2 ? 0 : 70), Side.Rotation() + FRotator(0, 90, 0), P))
	{
		D->GetCharacterMovement()->DisableMovement();
		if (Kind == 1) { D->bIsCrouched = true; D->SetActorLocation(Spot + FVector(0, 0, 70)); }
		Model = D;
	}
	if (bPoster)
	{
		const FVector Right = Side ^ FVector::UpVector, Cam = Ground(Spot.X + Side.X * 520, Spot.Y + Side.Y * 520, 105), At = Spot - Side * 1500 + Right * 420;
		if (Model) Model->SetActorLocation(Spot - Right * 190 + FVector(0, 0, 70));
		if (AHunterCharacter* Hunter = GetWorld()->SpawnActor<AHunterCharacter>(Ground(At.X, At.Y, 94), (Spot - At).Rotation(), P)) { Hunter->GetCharacterMovement()->DisableMovement(); Model2 = Hunter; }
		Overview->SetWorldLocationAndRotation(Cam, (Spot + FVector(0, 0, 190) - Cam).Rotation());
		Overview->SetFieldOfView(75.f);
		return;
	}
	static const bool bPortrait = FParse::Param(FCommandLine::Get(), TEXT("HuntPortrait"));   // a deer and a hunter from close by
	if (bPortrait)
	{
		const FVector2D Open(Camp.X, Camp.Y + 700);
		const FVector Look = FRotator(0, N * 45.f, 0).Vector(), Right = Look ^ FVector::UpVector;
		if (Model) Model->Destroy();
		const FVector A = Ground(Open.X + Right.X * 85, Open.Y + Right.Y * 85, 70), B = Ground(Open.X - Right.X * 85, Open.Y - Right.Y * 85, 94);
		if (ADeerCharacter* D = GetWorld()->SpawnActor<ADeerCharacter>(A, FRotator(0, 60, 0), P)) { D->GetCharacterMovement()->DisableMovement(); Model = D; }
		if (AHunterCharacter* H = GetWorld()->SpawnActor<AHunterCharacter>(B, FRotator(0, 60, 0), P)) { H->GetCharacterMovement()->DisableMovement(); Model2 = H; }
		const FVector Cam = Ground(Open.X + Look.X * 330, Open.Y + Look.Y * 330, 165);
		Overview->SetWorldLocationAndRotation(Cam, (Ground(Open.X, Open.Y, 105) - Cam).Rotation());
		Overview->SetFieldOfView(65.f);
		if (Model2 && N % 2)   // and a closer look at the rifle
		{
			const FVector Gun = Model2->GetActorLocation() + FRotator(0, 60, 0).RotateVector(FVector(42, 8, 46));
			const FVector From = FRotator(0, 60 + (N % 4 == 1 ? 75 : -70), 0).Vector();
			Overview->SetWorldLocationAndRotation(Gun + From * 95 + FVector(0, 0, 22), (-From * 95 - FVector(0, 0, 22)).Rotation());
		}
		return;
	}
	const FVector Eye = Ground(Spot.X + Side.X * Away, Spot.Y + Side.Y * Away, 165);
	Overview->SetWorldLocationAndRotation(Eye, (Spot + FVector(0, 0, Kind == 2 ? 0 : 60) - Eye).Rotation());
	Overview->SetFieldOfView(Away > 800 ? 45.f : 70.f);
}

void AForestWorld::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Now = GetWorld()->GetTimeSeconds();
	FireLight->SetIntensity(20.f + 5.f * FMath::Sin(Now * 11.f) + 3.f * FMath::Sin(Now * 23.f));
	if (bNextPhoto) { bNextPhoto = false; NextPhoto(); }
	if (ShotEvery > 0.f && Now > NextShot)
	{
		NextShot = Now + ShotEvery;
		if (Photo == 0) { NextPhoto(); return; }
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Shots/shot%02d.png"), ShotNumber++), true, false);
		if (Photo > 0) bNextPhoto = true;
	}
	if (Now < NextTrackSweep) return;
	NextTrackSweep = Now + 1.f;
	for (int32 i = 0; i < Tracks.Num(); ++i)
		if (Tracks[i].Time > 0.f && Now - Tracks[i].Time > TrackLife)
		{
			Tracks[i].Time = -1000.f;
			TrackMeshes[i / MaxTracks]->UpdateInstanceTransform(i % MaxTracks, FTransform(FQuat::Identity, FVector(0, 0, -5000), FVector(.01f)), true, true, true);
		}
}
