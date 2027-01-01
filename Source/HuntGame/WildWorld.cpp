#include "WildWorld.h"
#include "HuntLooks.h"
#include "WildBurrow.h"
#include "HuntGame.h"
#include "AnimalCharacter.h"
#include "HunterCharacter.h"
#include "LowPoly.h"
#include "Herd.h"
#include "HuntState.h"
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
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "AIController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "ProceduralMeshComponent.h"

const FVector2D AWildWorld::Camp(0.f, -6500.f);
static constexpr int32 MaxTracks = 700;

EWild AWildWorld::Kind = EWild::Forest;

EWild AWildWorld::KindOf(const FString& MapName)
{
	for (int32 i = 0; i < WildCount; ++i) if (MapName.EndsWith(WildRig::Species(EWild(i)).Map)) return EWild(i);
	return EWild::Forest;
}

void AWildWorld::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (GetWorld()->IsGameWorld()) Kind = KindOf(GetWorld()->GetMapName());
}

FVector AWildWorld::GroundNormal(float X, float Y)
{
	return FVector(Height(X - 60, Y) - Height(X + 60, Y), Height(X, Y - 60) - Height(X, Y + 60), 120.f).GetSafeNormal();
}

UPrimitiveComponent* AWildWorld::GroundBody() const { return GroundMesh; }

float AWildWorld::Weather() const
{
	static const bool bAlways = FParse::Param(FCommandLine::Get(), TEXT("HuntStorm"));   // for test pictures
	if (bAlways) return 1.f;
	const AGameStateBase* GS = GetWorld()->GetGameState();
	if (!GS) return 0.f;
	const float T = FMath::Fmod(float(GS->GetServerWorldTimeSeconds()), 90.f);
	return FMath::SmoothStep(58.f, 64.f, T) * (1.f - FMath::SmoothStep(80.f, 86.f, T));
}

float AWildWorld::Clearness() const { return Kind == EWild::Swamp ? .7f - .35f * Weather() : 1.f - .62f * Weather(); }

const TCHAR* AWildWorld::WeatherName()
{
	static const TCHAR* Names[WildCount] = {TEXT("Thick fog! Hunters can hardly see"), TEXT("Dust storm! Hunters can hardly see"), TEXT("Blizzard! Footprints are gone"), TEXT("The fog is closing in"), TEXT("Heavy rain! Tracks are washed away"), TEXT("Ash storm! Hunters can hardly see"), TEXT("Cave-in! Dust fills the tunnels")};
	return Names[int32(Kind)];
}

const TCHAR* AWildWorld::WeatherNews()
{
	static const TCHAR* News[WildCount] = {TEXT("Fog is rolling in"), TEXT("A dust storm!"), TEXT("A blizzard! It covers every footprint"), TEXT("The swamp fog is getting thicker"), TEXT("Heavy rain! It washes the tracks away"), TEXT("Ash is falling from the sky!"), TEXT("A cave-in! Dust fills the tunnels")};
	return News[int32(Kind)];
}

AWildWorld::AWildWorld()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	RootComponent->SetMobility(EComponentMobility::Movable);

	GroundMesh = CreateDefaultSubobject<UProceduralMeshComponent>("Ground");
	GroundMesh->SetupAttachment(RootComponent);
	GroundMesh->bUseAsyncCooking = false;
	GroundMesh->SetCollisionProfileName("BlockAll");
	Roof = CreateDefaultSubobject<UProceduralMeshComponent>("Roof");
	Roof->SetupAttachment(RootComponent);
	Roof->bUseAsyncCooking = false;
	Roof->SetCollisionProfileName("BlockAll");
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
	Sun->ContactShadowLength = .035f;            // plants touch the ground
	Sun->SetEnableLightShaftBloom(true);        // rays between the trees
	Sun->SetBloomScale(.09f);
	Sun->SetBloomThreshold(.6f);
	Sun->SetBloomTint(FColor(255, 214, 160));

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
	Post->Settings.bOverride_AmbientOcclusionIntensity = Post->Settings.bOverride_AmbientOcclusionRadius = true;
	Post->Settings.AmbientOcclusionIntensity = .65f;
	Post->Settings.AmbientOcclusionRadius = 110.f;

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

AWildWorld* AWildWorld::Get(const UObject* Context)
{
	if (UWorld* W = Context ? Context->GetWorld() : nullptr)
		for (TActorIterator<AWildWorld> It(W); It; ++It) return *It;
	return nullptr;
}

void AWildWorld::BeginPlay()
{
	Super::BeginPlay();
	SetMood();
	FParse::Value(FCommandLine::Get(), TEXT("HuntShots="), ShotEvery);
	if (FParse::Param(FCommandLine::Get(), TEXT("HuntPhotos")) || FParse::Param(FCommandLine::Get(), TEXT("HuntPoses"))) Photo = 0;
	const bool bShotTest = FParse::Param(FCommandLine::Get(), TEXT("HuntShotTest"));
	if (bShotTest) UHuntArt::Get(this)->bKeepShapes = true;
	const double Start = FPlatformTime::Seconds();
	BuildGround();
	BuildClouds();
	BuildPlants();
	BuildCamp();
	if (HasLava()) BuildVolcano();
	if (Kind == EWild::Burrow) BuildBurrow();
	for (int32 i = 0; i < TrackSorts; ++i)
	{
		TArray<FTransform> Hidden;
		Hidden.Init(FTransform(FQuat::Identity, FVector(0, 0, -5000), FVector(.01f)), MaxTracks);
		TrackMeshes[i] = AddInstances(i == 2 ? FName("EmberTrack") : i ? FName("DartDrop") : FName(WildRig::Species(Kind).Track), Hidden, false, false, 0.f);
	}
	Tracks.SetNum(MaxTracks * TrackSorts);
	ClearTracks();
	UE_LOG(LogHunt, Log, TEXT("Map built in %.2f s"), FPlatformTime::Seconds() - Start);
	{
		Herd = GetWorld()->SpawnActor<AHerd>();
		Herd->Join(this);
	}
	const bool bRain = Kind == EWild::Jungle, bDust = Kind == EWild::Savanna || Kind == EWild::Burrow, bAsh = Kind == EWild::Ruins;
	if (Kind == EWild::Mountain || bRain || bDust || bAsh)
		for (int32 i = Kind == EWild::Mountain || bAsh ? 0 : 1; i < 2; ++i)   // light snow all the time in the mountains, light ash at the volcano, and the storm
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
			C->SetStaticMesh(UHuntArt::Get(this)->Mesh(bRain ? "RainDrops" : "SnowFlakes"));
			UMaterialInstanceDynamic* M = C->CreateDynamicMaterialInstance(0);
			M->SetVectorParameterValue("Wind", bRain ? FLinearColor(280, 140, -2100) : Kind == EWild::Burrow ? FLinearColor(140, 90, -190) : bDust ? FLinearColor(1900, 800, 60) : bAsh ? (i ? FLinearColor(420, 260, -230) : FLinearColor(45, 25, -75)) : i ? FLinearColor(1500, 700, -520) : FLinearColor(60, 35, -120));
			if (bRain) M->SetVectorParameterValue("Colour", FLinearColor(.42f, .5f, .56f));
			if (bDust) M->SetVectorParameterValue("Colour", FLinearColor(.62f, .4f, .2f));
			if (bAsh) M->SetVectorParameterValue("Colour", i ? FLinearColor(.08f, .06f, .055f) : FLinearColor(.34f, .25f, .22f));
			M->SetScalarParameterValue("Size", i ? 0.f : bAsh ? .6f : .8f);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(false);
			C->SetupAttachment(RootComponent);
			C->RegisterComponent();
			Snow[i] = C;
			if (i) Storm = M;
		}
	if (bShotTest) ShotTest();
}

void AWildWorld::LightStage(AActor* Stage, UCameraComponent* Eye) const
{
	Stage->SetActorRotation(FRotator(0, Sun->GetRelativeRotation().Yaw + 62.f, 0));
	FPostProcessSettings& Look = Eye->PostProcessSettings;
	Look.bOverride_AutoExposureBias = Look.bOverride_ColorSaturation = Look.bOverride_ColorContrast = Look.bOverride_ColorGainShadows = true;
	Look.AutoExposureBias = -.1f + FMath::Log2(6.6f / SunBright);
	Look.ColorSaturation = Look.ColorContrast = Look.ColorGainShadows = FVector4(1, 1, 1, 1);
}

/** A dome far outside the map with slow clouds painted on it. */
void AWildWorld::BuildClouds()
{
	struct FClouds { float Much; FLinearColor Light, Shade; };
	static const FClouds All[WildCount] = {
		{.52f, FLinearColor(1.f, .9f, .76f), FLinearColor(.72f, .69f, .72f)}, {.4f, FLinearColor(1.1f, 1.f, .86f), FLinearColor(.78f, .76f, .78f)},
		{.5f, FLinearColor(1.f, 1.f, 1.02f), FLinearColor(.66f, .74f, .86f)}, {0.f, FLinearColor::White, FLinearColor::White},
		{.5f, FLinearColor(1.05f, 1.02f, .94f), FLinearColor(.7f, .77f, .82f)}, {.78f, FLinearColor(.5f, .12f, .04f), FLinearColor(.07f, .035f, .035f)},
		{.48f, FLinearColor(1.05f, 1.f, .9f), FLinearColor(.72f, .76f, .82f)}};
	const FClouds& Mine = All[int32(Kind)];
	CloudCover = Mine.Much;
	if (CloudCover <= 0.f) return;
	TArray<FVector> V, N; TArray<int32> T;
	const int32 Round = 40, Up = 12;
	for (int32 j = 0; j <= Up; ++j) for (int32 i = 0; i <= Round; ++i)
	{
		const FVector D = FRotator(90.f * j / Up, 360.f * i / Round, 0).Vector();
		V.Add(D * 90000.f); N.Add(D);
		if (j < Up && i < Round) { const int32 a = j * (Round + 1) + i, b = a + Round + 1; T.Append({a, b, a + 1, a + 1, b, b + 1}); }
	}
	Dome = NewObject<UProceduralMeshComponent>(this, "Dome");
	Dome->SetupAttachment(RootComponent);
	Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Dome->SetCastShadow(false);
	Dome->RegisterComponent();
	Dome->CreateMeshSection(0, V, T, N, TArray<FVector2D>(), TArray<FColor>(), TArray<FProcMeshTangent>(), false);
	Clouds = UMaterialInstanceDynamic::Create(UHuntArt::Get(this)->Material("M_Clouds"), this);
	Clouds->SetScalarParameterValue("Much", CloudCover);
	Clouds->SetVectorParameterValue("Light", Mine.Light);
	Clouds->SetVectorParameterValue("Shade", Mine.Shade);
	Dome->SetMaterial(0, Clouds);
}

void AWildWorld::BuildGround()
{
	const float Half = PlayHalfSize + 3000.f;
	const int32 N = FMath::RoundToInt32(2 * Half / (Kind == EWild::Mountain ? 90.f : Kind == EWild::Burrow ? 80.f : 120.f));
	const float Cell = 2 * Half / N;
	TArray<FVector> V, Nrm; TArray<int32> T; TArray<FVector2D> UV; TArray<FColor> C; TArray<FProcMeshTangent> Tangents;
	FLowPoly::Lattice(FVector2D(-Half), Cell, N, N, Kind == EWild::Burrow ? 3 : 1, V, T, false,
		[](float X, float Y) { return Height(X, Y); }, [](const FVector2D& P) { return Burrow::IsWall(P.X, P.Y); }, [](const FVector2D&) { return true; });
	for (const FVector& P : V)
	{
		const FLinearColor Col = GroundColour(P);
		Nrm.Add(GroundNormal(P.X, P.Y)); UV.Add(FVector2D(P) / 100.f); Tangents.Add(FProcMeshTangent(1, 0, 0));
		C.Add(FColor(FMath::Clamp(Col.R, 0.f, 255.f), FMath::Clamp(Col.G, 0.f, 255.f), FMath::Clamp(Col.B, 0.f, 255.f)));
	}
	GroundMesh->CreateMeshSection(0, V, T, Nrm, UV, C, Tangents, true);
	GroundMesh->SetMaterial(0, UHuntArt::Get(this)->Material("M_Ground"));

	if (Kind == EWild::Mountain || Kind == EWild::Burrow) return;
	const float S = PlayHalfSize + 500.f, Z = WaterZ();
	const FBox2D Area = Kind == EWild::Savanna ? FBox2D(FVector2D(700, 300), FVector2D(3700, 3300)) : Kind == EWild::Swamp ? FBox2D(FVector2D(-S, -S), FVector2D(S, S)) : FBox2D(FVector2D(-S, -400), FVector2D(S, 2200));
	if (!HasLava())
	{
		// Every corner knows how deep the water is there, so that the edges can look shallow.
		const int32 Nx = FMath::CeilToInt32(Area.GetSize().X / 110.f), Ny = FMath::CeilToInt32(Area.GetSize().Y / 110.f);
		TArray<FVector> Wv, Wn; TArray<int32> Wt; TArray<FVector2D> Wu; TArray<FColor> Wc;
		for (int32 X = 0; X <= Nx; ++X) for (int32 Y = 0; Y <= Ny; ++Y)
		{
			const FVector2D Q = Area.Min + FVector2D(X * Area.GetSize().X / Nx, Y * Area.GetSize().Y / Ny);
			Wv.Add(FVector(Q, Z)); Wn.Add(FVector::UpVector); Wu.Add(FVector2D(Z - Height(Q.X, Q.Y), 0)); Wc.Add((GroundColour(Ground(Q.X, Q.Y)) / 255.f).QuantizeRound());   // the bottom, seen through the water
			if (X < Nx && Y < Ny) { const int32 a = X * (Ny + 1) + Y, b = a + Ny + 1; Wt.Append({a, b + 1, b, a, a + 1, b + 1}); }
		}
		Water->CreateMeshSection(0, Wv, Wt, Wn, Wu, Wc, TArray<FProcMeshTangent>(), false);
	}
	else Water->CreateMeshSection(0, {FVector(Area.Min, Z), FVector(Area.Max.X, Area.Min.Y, Z), FVector(Area.Max, Z), FVector(Area.Min.X, Area.Max.Y, Z)}, {0, 2, 1, 0, 3, 2},
		{FVector::UpVector, FVector::UpVector, FVector::UpVector, FVector::UpVector}, {FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1)},
		TArray<FColor>(), TArray<FProcMeshTangent>(), false);
	if (HasLava()) { Water->SetMaterial(0, UHuntArt::Get(this)->Material("M_Lava")); return; }
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(UHuntArt::Get(this)->Material("M_Water"), this);
	M->SetVectorParameterValue("Colour", Kind == EWild::Savanna ? FLinearColor(.07f, .19f, .2f) : Kind == EWild::Swamp ? FLinearColor(.045f, .075f, .035f) : Kind == EWild::Jungle ? FLinearColor(.03f, .2f, .17f) : FLinearColor(.05f, .16f, .19f));
	// What the water mirrors: the sky and the trees of this map.
	const bool bMurky = Kind == EWild::Swamp;
	M->SetScalarParameterValue("Shine", bMurky ? .45f : .8f);
	M->SetScalarParameterValue("Much", CloudCover);
	M->SetVectorParameterValue("Sky", Kind == EWild::Savanna ? FLinearColor(.36f, .56f, .8f) : bMurky ? FLinearColor(.32f, .42f, .33f) : FLinearColor(.3f, .52f, .78f));
	M->SetVectorParameterValue("Trees", Kind == EWild::Savanna ? FLinearColor(.2f, .15f, .05f) : bMurky ? FLinearColor(.07f, .1f, .045f) : Kind == EWild::Jungle ? FLinearColor(.02f, .08f, .025f) : FLinearColor(.16f, .07f, .02f));
	M->SetScalarParameterValue("Weed", Kind == EWild::Swamp ? .85f : 0.f);
	Water->SetMaterial(0, M);
}

UInstancedStaticMeshComponent* AWildWorld::AddInstances(FName Mesh, const TArray<FTransform>& Where, bool bCollide, bool bShadow, float CullDistance)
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

FVector AWildWorld::CageSpot(int32 Index) const
{
	if (Index < 7) return Ground(Camp.X - 990.f + 330.f * FMath::Max(0, Index), Camp.Y - 850.f);
	return Ground(Camp.X + (Index % 2 ? 1320.f : -1320.f), Camp.Y - (Index < 9 ? 850.f : 300.f));   // for big teams: two on each side
}

void AWildWorld::BuildCamp()
{
	const float Cx = Camp.X, Cy = Camp.Y;
	auto At = [&](float X, float Y, float Yaw, float Scale = 1.f) { return FTransform(FRotator(0, Yaw, 0), Ground(Cx + X, Cy + Y), FVector(Scale)); };
	TArray<FTransform> Cages;
	for (int32 i = 0; i < CageCount; ++i) Cages.Add(FTransform(FRotator(0, 90, 0), CageSpot(i)));
	AddInstances("Cage", Cages, false, true, 0);
	AddInstances("Tent", {At(-620, -150, 20), At(620, -120, 165)}, true, true, 0);
	AddInstances("Campfire", {At(0, -150, 0)}, false, true, 0);
	AddInstances("Flame", {At(0, -150, 0)}, false, false, 0);
	UInstancedStaticMeshComponent* Smoke = AddInstances("Smoke", {At(0, -150, 0)}, false, false, 0);
	AddInstances("Crate", {At(-330, -330, 12), At(-420, -360, 50), At(380, -330, 30), At(-370, -340, 70, .01f)}, true, true, 0);
	AddInstances("Log", {At(-190, -130, 5, .5f), At(190, -130, -8, .5f)}, true, true, 0);
	// The pot goes on the emptiest flat, dry spot in a ring around the camp.
	float Best = -1e9f;
	if (Kind == EWild::Burrow)
	{
		Pot = Ground(0, -900);
		Obstacles.Append({FVector(Pot.X, Pot.Y, 95), FVector(Cx - 620, Cy - 150, 190), FVector(Cx + 620, Cy - 120, 190), FVector(Cx - 370, Cy - 340, 110), FVector(Cx + 380, Cy - 330, 70), FVector(Cx - 190, Cy - 130, 70), FVector(Cx + 190, Cy - 130, 70)});
	}
	else for (int32 i = 0; i < 240; ++i)
	{
		const FVector2D P = Camp + FVector2D(FRotator(0, 25.f + i % 40 * 3.25f, 0).Vector()) * (4600.f + i / 40 * 320.f);
		const FVector G = Ground(P.X, P.Y);
		if (FMath::Abs(P.X) > PlayHalfSize - 1200.f || Depth(P.X, P.Y) > 0.f) continue;
		float Room = 700.f, Rough = 0.f;
		for (const FVector& O : Obstacles) Room = FMath::Min(Room, float(FVector2D::Distance(P, FVector2D(O.X, O.Y)) - O.Z));
		for (const FVector& B : Bushes) Room = FMath::Min(Room, float(FVector2D::Distance(P, FVector2D(B.X, B.Y))) - 60.f);
		for (int32 k = 0; k < 8; ++k) { const FVector E = G + FRotator(0, k * 45.f, 0).Vector() * 170.f; Rough = FMath::Max(Rough, FMath::Abs(Height(E.X, E.Y) - float(G.Z))); }
		if (Room - Rough * 5.f > Best) { Best = Room - Rough * 5.f; Pot = G; }
	}
	PotParts[0] = AddInstances("Pot", {FTransform(Pot)}, true, true, 0);
	PotParts[1] = AddInstances("PotFire", {FTransform(Pot)}, false, true, 0);
	PotParts[2] = AddInstances("PotFlame", {FTransform(FQuat::Identity, Pot - FVector(0, 0, 6), FVector(1.25f, 1.25f, .72f))}, false, false, 0);
	PotParts[3] = AddInstances("PotSmoke", {FTransform(Pot + FVector(0, 0, 70))}, false, false, 0);
	if (Kind != EWild::Burrow)   // brighter in daylight, or nobody would see it
		for (UInstancedStaticMeshComponent* C : {Smoke, PotParts[3].Get()})
			if (UMaterialInstanceDynamic* M = C->CreateDynamicMaterialInstance(0)) M->SetVectorParameterValue("Colour", Kind == EWild::Ruins ? FLinearColor(.55f, .42f, .36f) : FLinearColor(.86f, .85f, .83f));
	FireLight->SetWorldLocation(Ground(Cx, Cy - 150, 90));
	const FVector Eye = Ground(Cx + 900, Cy + 1050, 330);
	Overview->SetWorldLocationAndRotation(Eye, (Ground(Cx - 100, Cy - 250, 160) - Eye).Rotation());
}

FVector AWildWorld::OffLava(const FVector& P, float Gap)
{
	const float Off = P.Y - LavaMiddle(P.X);
	return HasLava() && FMath::Abs(Off) < Gap ? FVector(P.X, LavaMiddle(P.X) + (Off < 0.f ? -Gap : Gap), P.Z) : P;
}

void AWildWorld::BuildVolcano()
{
	// Far away behind the camp, where the waiting screen looks, and a small one on the other side.
	const FVector Big(-15000.f, -27000.f, -900.f), Small(17000.f, 27500.f, -900.f);
	for (int32 i = 0; i < 2; ++i)
	{
		const FTransform At(FRotator(0, i * 130.f, 0), i ? Small : Big, FVector(i ? .6f : 1.15f));
		for (const FName Part : {FName("Volcano"), FName("VolcanoGlow"), FName("VolcanoSmoke")})
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
			C->SetStaticMesh(UHuntArt::Get(this)->Mesh(Part));
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(false);
			C->SetupAttachment(RootComponent);
			C->RegisterComponent();
			C->SetWorldTransform(At);
			if (Part == "VolcanoSmoke") Plumes.Add(C);
		}
	}
	TArray<FTransform> Slabs;
	for (const float X : Bridges)
	{
		const float Mid = LavaMiddle(X);
		Slabs.Add(FTransform(FRotator::ZeroRotator, FVector(X, Mid, FMath::Max(Height(X, Mid - BridgeHalf), Height(X, Mid + BridgeHalf)) - 6.f)));
	}
	AddInstances("Bridge", Slabs, true, true, 0);
	for (int32 i = 0; i < 9; ++i)   // the lava lights up its banks
	{
		const float X = -8000.f + i * 2000.f;
		UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
		Light->SetLightColor(FLinearColor(1.f, .3f, .06f));
		Light->SetAttenuationRadius(1700.f);
		Light->SetCastShadows(false);
		Light->SetIntensityUnits(ELightUnits::Unitless);
		Light->SetIntensity(26.f);
		Light->SetSpecularScale(.2f);
		Light->SetupAttachment(RootComponent);
		Light->RegisterComponent();
		Light->SetWorldLocation(FVector(X, LavaMiddle(X), WaterZ() + 260.f));
	}
}

void AWildWorld::AddTrack(const FVector& Where, float Yaw, int32 Which)
{
	if (Depth(Where.X, Where.Y) > 8.f) return;   // water hides tracks
	const int32 Slot = NextTrack[Which];
	NextTrack[Which] = (Slot + 1) % MaxTracks;
	const FVector P = Ground(Where.X, Where.Y, 1.f);
	Tracks[Which * MaxTracks + Slot] = {P, float(GetWorld()->GetTimeSeconds()), Which > 0};
	const FQuat Q = FQuat::FindBetweenNormals(FVector::UpVector, GroundNormal(P.X, P.Y)) * FQuat(FRotator(0, Yaw, 0));
	TrackMeshes[Which]->UpdateInstanceTransform(Slot, FTransform(Q, P, FVector(1.35f, 1.35f, .4f)), true, true, true);
}

bool AWildWorld::FindTree(const FVector& From, float Radius, FVector& Trunk, FVector& Perch) const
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
	Perch = PerchOn(*Found, From);
	return true;
}

FVector AWildWorld::PerchOn(const FVector& Tree, const FVector& From) const
{
	const FVector Trunk = Ground(Tree.X, Tree.Y);
	const bool bJungle = Kind == EWild::Jungle;
	return Trunk + (From - Trunk).GetSafeNormal2D() * (bJungle ? 190.f : 135.f) * Tree.Z + FVector(0, 0, (bJungle ? 610.f : 640.f) * Tree.Z);
}

bool AWildWorld::FindNextTree(const FVector& From, float Yaw, float Range, FVector& Perch) const
{
	const FVector Look = FRotator(0, Yaw, 0).Vector();
	float Best = 1e9f;
	for (const FVector& T : Trees)
	{
		const FVector To = FVector(T.X, T.Y, From.Z) - From;
		const float D = To.Size2D(), Off = FMath::Acos(FMath::Clamp(float(Look | To.GetSafeNormal2D()), -1.f, 1.f));
		if (D < 420.f || D > Range || Off > .75f) continue;
		const float Score = Off * 2200.f + FMath::Abs(D - 1100.f) * .5f;   // straight ahead and a good swing away
		if (Score < Best) { Best = Score; Perch = PerchOn(T, From); }
	}
	return Best < 1e9f;
}

bool AWildWorld::IsCovered(const FVector& Where) const
{
	FVector Middle;
	return FindBush(Where, 150.f, Middle);
}

bool AWildWorld::FindBush(const FVector& From, float Radius, FVector& Middle) const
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

bool AWildWorld::FindFreshTrack(const FVector& Near, float Radius, FVector& Out) const
{
	float Best = GetWorld()->GetTimeSeconds() - 15.f;
	bool bFound = false;
	for (const FTrack& T : Tracks)
		if (T.Time > Best && FVector::DistSquared2D(T.Where, Near) < FMath::Square(Radius)) { Best = T.Time; Out = T.Where; bFound = true; }
	return bFound;
}

void AWildWorld::ClearTracks()
{
	for (int32 i = 0; i < Tracks.Num(); ++i)
	{
		Tracks[i].Time = -1000.f;
		TrackMeshes[i / MaxTracks]->UpdateInstanceTransform(i % MaxTracks, FTransform(FQuat::Identity, FVector(0, 0, -5000), FVector(.01f)), true, false, true);
	}
	for (auto& C : TrackMeshes) C->MarkRenderStateDirty();
}

void AWildWorld::ShotTest()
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
		if (Kind == EWild::Burrow && !Burrow::IsOpen(P.X, P.Y, true)) continue;   // inside the hill
		const float Seen = Drawn(Eye, Aim), Full = FVector::Dist(Eye, Aim);
		const bool bHit = GetWorld()->LineTraceSingleByObjectType(H, Eye, Aim, What);
		if (bHit && (H.GetComponent() == Roof || SoftWalls.Contains(H.GetComponent()))) continue;   // drawn, but not one of the plants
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

void AWildWorld::NextPhoto()
{
	const int32 N = Photo++;
	static const bool bPoses = FParse::Param(FCommandLine::Get(), TEXT("HuntPoses"));
	if (bPoses) { PosePhoto(N); return; }
	static const bool bLooks = FParse::Param(FCommandLine::Get(), TEXT("HuntLooks"));   // the outfits, the furs, and the furs from far away between the plants
	if (bLooks)
	{
		static TArray<TWeakObjectPtr<AHuntCharacter>> Row;
		for (auto& R : Row) if (R.IsValid()) R->Destroy();
		Row.Reset();
		FActorSpawnParameters Q;
		Q.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const bool bCoats = N % 6 < 2, bBack = N % 6 == 1 || N % 6 == 3, bFar = N % 6 > 3;
		const int32 Many = bCoats ? HuntLooks::Outfits : HuntLooks::Furs;
		FVector2D Mid(Camp.X, Camp.Y + 700);
		if (bFar) { FVector Bush = Ground(N % 6 == 4 ? 2600 : -2600, 3600); FindBush(Bush, 9000.f, Bush); Mid = FVector2D(Bush.X, Bush.Y); }
		const FSpecies& Sp = WildRig::Species(Kind);
		for (int32 i = 0; i < Many; ++i)
		{
			const float X = Mid.X + (i - (Many - 1) * .5f) * (bCoats ? 95.f : bFar ? 230.f : Sp.Radius * 2.f + 70.f);
			AHuntCharacter* C = GetWorld()->SpawnActor<AHuntCharacter>(bCoats ? AHunterCharacter::StaticClass() : AAnimalCharacter::ClassFor(Kind), Ground(X, Mid.Y, bCoats ? 94 : Sp.Half + 2), FRotator(0, bBack ? -60 : bFar ? 160 : 60, 0), Q);
			if (!C) continue;
			C->GetCharacterMovement()->DisableMovement();
			C->SetLook(i);
			Row.Add(C);
		}
		const FVector Look = Ground(Mid.X, Mid.Y, bCoats ? 95 : Sp.Half), Eye = Ground(Mid.X, Mid.Y + (bCoats ? 560 : bFar ? 1500 : 430), bFar ? 165 : 150);
		Overview->SetWorldLocationAndRotation(Eye, (Look - Eye).Rotation());
		Overview->SetFieldOfView(bFar ? 45.f : 80.f);
		return;
	}
	static const bool bPond = FParse::Param(FCommandLine::Get(), TEXT("HuntPond"));   // the water from the shore, and the fire
	if (bPond)
	{
		FVector Eye = Ground(Camp.X + 170, Camp.Y + 120, 120), Look = Ground(Camp.X, Camp.Y - 150, 60);
		if (N % 4 < 3)
			for (int32 i = 300 + N * 977; i < 200000; i += 7)
			{
				const FVector2D P = FVector2D(FRotator(0, i * 2.39996f * 57.29578f, 0).Vector()) * FMath::Sqrt(i * 300.f);
				const FVector Uphill = GroundNormal(P.X, P.Y).GetSafeNormal2D();
				const FVector2D In = P + FVector2D(Uphill) * 420.f;
				if (Depth(P.X, P.Y) > 1.f || Depth(P.X, P.Y) < .1f || Depth(In.X, In.Y) < 30.f) continue;
				Eye = Ground(P.X, P.Y) - Uphill * 190.f + FVector(0, 0, N % 4 == 1 ? 90.f : 190.f); Look = FVector(P, WaterZ()) + Uphill * (N % 4 == 2 ? 120.f : 700.f);
				break;
			}
		Overview->SetWorldLocationAndRotation(Eye, (Look - Eye).Rotation());
		Overview->SetFieldOfView(85.f);
		return;
	}
	static const bool bPoster = FParse::Param(FCommandLine::Get(), TEXT("HuntPoster"));   // pictures for the loading screen
	static const bool bPhotos = FParse::Param(FCommandLine::Get(), TEXT("HuntPhotos"));
	if (Kind == EWild::Burrow && bPhotos && !FParse::Param(FCommandLine::Get(), TEXT("HuntPortrait")))
	{
		static const float Views[][5] = {{0, -4950, 170, -90, -4}, {-1200, -7300, 260, 40, 0}, {-2100, -6400, 170, 180, 2}, {-4300, -3050, 170, 110, 0}, {-1300, -4100, 80, 160, 4}, {500, -400, 170, -120, 0}, {-5000, 700, 170, 0, 2}, {0, 3500, 170, 90, 6}, {0, 6900, 900, -90, -14}, {-4900, 6700, 900, 40, -12}, {3300, 6500, 180, -90, 4}, {-2500, 8300, 170, 20, 0}};
		const float* Q = Views[N % UE_ARRAY_COUNT(Views)];
		Overview->SetWorldLocationAndRotation(Ground(Q[0], Q[1], Q[2]), FRotator(Q[4], Q[3], 0));
		Overview->SetFieldOfView(85.f);
		if (FParse::Param(FCommandLine::Get(), TEXT("HuntPoster")) && N < 2)   // for the menu: a groundhog in front, a hunter behind it
		{
			FActorSpawnParameters P;
			P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			const FVector Hog = Ground(-4330, -2700, 37), Man = Ground(-4720, -2150, 94), Cam = Ground(-4080, -2960, 85);
			if (AAnimalCharacter* A = GetWorld()->SpawnActor<AAnimalCharacter>(AAnimalCharacter::ClassFor(Kind), Hog, FRotator(0, -20, 0), P)) { A->GetCharacterMovement()->DisableMovement(); FGait G; G.Run = G.Walk = 1.f; G.Stride = 1.2f; A->HoldPose(G); Model = A; }
			if (AHunterCharacter* H = GetWorld()->SpawnActor<AHunterCharacter>(Man, (Hog - Man).Rotation(), P)) { H->GetCharacterMovement()->DisableMovement(); Model2 = H; }
			Overview->SetWorldLocationAndRotation(Cam, (Hog + FVector(-60, 40, 45) - Cam).Rotation());
			Overview->SetFieldOfView(78.f);
		}
		return;
	}
	static const bool bHerd = FParse::Param(FCommandLine::Get(), TEXT("HuntHerd"));   // the wild animals
	if (bHerd && Herd)
	{
		const FVector Mid = Herd->Someone(N * 5 + 1);
		FVector Eye = Mid + FRotator(0, N * 70.f, 0).Vector() * (Kind == EWild::Burrow ? 380.f : 750.f) + FVector(0, 0, Kind == EWild::Burrow ? 110.f : 260.f);
		if (Kind != EWild::Burrow) Eye.Z = FMath::Max(Eye.Z, double(Height(Eye.X, Eye.Y)) + 160.);
		Overview->SetWorldLocationAndRotation(Eye, (Mid + FVector(0, 0, 40) - Eye).Rotation());
		Overview->SetFieldOfView(70.f);
		return;
	}
	static const bool bArms = FParse::Param(FCommandLine::Get(), TEXT("HuntArms"));   // the new weapons, the truck and its parts
	if (bArms)
	{
		static const FName Names[] = {"NetGun", "Rpg", "RocketShot", "Dynamite", "CarWheel", "CarBattery", "CarSteering", "Getaway"};
		const int32 Which = (N / 2) % 8;
		static TWeakObjectPtr<AStaticMeshActor> Thing;
		if (Thing.IsValid()) Thing->Destroy();
		AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>();
		Thing = A;
		A->SetMobility(EComponentMobility::Movable);
		A->GetStaticMeshComponent()->SetStaticMesh(UHuntArt::Get(this)->Mesh(Names[Which]));
		const FBoxSphereBounds B = A->GetStaticMeshComponent()->GetStaticMesh()->GetBounds();
		const FVector Mid = Ground(Camp.X, Camp.Y + 900, Which == 7 ? 0 : 120), At = Which == 7 ? Mid + FVector(0, 0, B.Origin.Z) : Mid;
		A->SetActorLocation(At - B.Origin);
		const FVector From = FRotator(-18, N % 2 ? 60 : 200, 0).Vector() * B.SphereRadius * -2.6f;
		Overview->SetWorldLocationAndRotation(At + From, (-From).Rotation());
		Overview->SetFieldOfView(50.f);
		return;
	}
	const int32 View = bPoster ? 4 : N % 4;   // standing in a bush, lying in a bush, up a tree, open view
	const float Far[] = {450.f, 900.f, 1800.f};
	const float Away = Far[(N / 4) % 3];
	FRandomStream R(N + 5);
	if (Model) Model->Destroy();
	if (Model2) Model2->Destroy();
	FVector Spot = Ground(R.FRandRange(-6000, 6000), R.FRandRange(2500, 7000)), Trunk, Perch;
	if (View < 2) FindBush(Spot, 9000.f, Spot);
	if (View == 2 && FindTree(Spot, 9000.f, Trunk, Perch)) Spot = Perch;
	const FVector Side = FRotator(0, R.FRandRange(0, 360), 0).Vector();
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AAnimalCharacter* D = View == 3 ? nullptr : GetWorld()->SpawnActor<AAnimalCharacter>(AAnimalCharacter::ClassFor(Kind), Spot + FVector(0, 0, View == 2 ? 0 : 70), Side.Rotation() + FRotator(0, 90, 0), P))
	{
		D->GetCharacterMovement()->DisableMovement();
		if (View == 1) { D->bIsCrouched = true; D->SetActorLocation(Spot + FVector(0, 0, 70)); }
		Model = D;
	}
	if (bPoster)
	{
		const FVector Right = Side ^ FVector::UpVector, Cam = Ground(Spot.X + Side.X * 520, Spot.Y + Side.Y * 520, 105), At = Spot - Side * 1500 + Right * 420;
		const FVector Stand = Spot - Right * 190;
		if (AAnimalCharacter* A = Cast<AAnimalCharacter>(Model))
		{
			A->SetActorLocationAndRotation(Ground(Stand.X, Stand.Y, A->Species().Half + Depth(Stand.X, Stand.Y)), FRotator(0, Side.Rotation().Yaw + 55, 0));
			FGait G;
			G.Walk = G.Run = Kind == EWild::Swamp || Kind == EWild::Mountain ? 0.f : 1.f;
			G.Stride = Kind == EWild::Savanna ? 1.2f : 1.6f;
			G.bHolding = true;
			A->HoldPose(G);
		}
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
		if (AAnimalCharacter* D = GetWorld()->SpawnActor<AAnimalCharacter>(AAnimalCharacter::ClassFor(Kind), A, FRotator(0, 60, 0), P)) { D->GetCharacterMovement()->DisableMovement(); Model = D; }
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
	Overview->SetWorldLocationAndRotation(Eye, (Spot + FVector(0, 0, View == 2 ? 0 : 60) - Eye).Rotation());
	Overview->SetFieldOfView(Away > 800 ? 45.f : 70.f);
}

void AWildWorld::PosePhoto(int32 N)
{
	if (Model) Model->Destroy();
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	static const bool bBeast = FParse::Param(FCommandLine::Get(), TEXT("HuntBeast"));
	const EWild Body = bBeast ? BeastOf(Kind) : Kind;
	const FSpecies& Sp = WildRig::Species(Body);
	AAnimalCharacter* A = GetWorld()->SpawnActor<AAnimalCharacter>(AAnimalCharacter::ClassFor(Body), Ground(Camp.X, Camp.Y + 700, Sp.Half), FRotator(0, 60, 0), P);
	if (!A) return;
	A->GetCharacterMovement()->DisableMovement();
	FGait G;
	G.bHolding = true;
	switch (N % 12)
	{
	case 2: case 3: G.Walk = 1; G.Stride = N % 2 ? .6f : 2.6f; break;
	case 4: case 5: case 6: G.Walk = G.Run = 1; G.Stride = (N % 12 - 4) * 1.6f; break;
	case 7: G.Low = 1; break;
	case 8: G.Trick = .6f; break;
	case 9: G.Shove = .7f; break;
	case 10: if (Kind == EWild::Swamp) { G.Swim = G.Walk = 1; } else if (Kind == EWild::Jungle) { G.Tree = G.Swing = 1; } else G.Air = 1; break;
	case 11: if (Kind == EWild::Jungle) G.Tree = 1; else G.Sleep = 1; break;
	}
	static const bool bDance = FParse::Param(FCommandLine::Get(), TEXT("HuntDance"));
	if (bDance)
	{
		G = FGait();
		G.Time = N * .37f;
		if (N % 12 < 7 || Kind != EWild::Forest) G.Dance = 1.f;
		else { G.Upright = 1.f; G.Walk = N % 2; G.Stride = N * 1.3f; }
		if (N % 12 > 9) { G = FGait(); A->Gun = 2; }
	}
	static const bool bGaits = FParse::Param(FCommandLine::Get(), TEXT("HuntGaits"));   // six pictures of a walk, then of a run
	if (bGaits)
	{
		G = FGait();
		G.Walk = 1.f; G.Run = N % 12 > 5;
		G.Stride = (N % 6) * PI / 3.f;
	}
	if (bBeast && !bDance && !bGaits) { G.bHolding = N % 12 == 1; if (N % 12 == 10) { G.Air = 1; G.Trick = .5f; } }
	else if (bBeast) G.bHolding = false;
	A->HoldPose(G);
	Model = A;
	const FVector Look = FRotator(0, bGaits ? 150.f : 60 + (N % 12 == 0 ? 25 : N % 12 == 1 ? 160 : 70), 0).Vector();
	const FVector Mid = Ground(Camp.X, Camp.Y + 700, Sp.Half * (bDance ? 1.4f : .95f)), Cam = Mid + Look * (Sp.Half * 2.6f + (bDance ? 330.f : bBeast ? 250.f : 170.f)) + FVector(0, 0, 45);
	Overview->SetWorldLocationAndRotation(Cam, (Mid - Cam).Rotation());
	Overview->SetFieldOfView(60.f);
}

void AWildWorld::Parade(float Dt)
{
	const FVector2D From(Camp.X - 1500.f, Camp.Y + 900.f);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (ParadeTime < 0.f)
	{
		ParadeTime = 0.f;
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Model = GetWorld()->SpawnActor<AAnimalCharacter>(AAnimalCharacter::ClassFor(Kind), Ground(From.X, From.Y, 70), FRotator::ZeroRotator, P);
		Model2 = GetWorld()->SpawnActor<AHunterCharacter>(Ground(From.X + 60, From.Y + 1100, 94), FRotator::ZeroRotator, P);
		if (PC && PC->GetHUD()) PC->GetHUD()->bShowHUD = false;
	}
	ParadeTime += Dt;
	// What to do from when on: seconds, forwards, sideways, sprint, turn (degrees a second), jump, crouch
	struct FAct { float T, X, Y; bool bRun; float Turn; bool bJump, bLow; };
	static const FAct Acts[] = {{0, 0, 0, false, 0, false, false}, {.6f, 1, 0, false, 0, false, false}, {2.4f, 1, 0, true, 0, false, false}, {4.f, 1, 0, true, 110, false, false}, {5.6f, 1, 0, true, -110, false, false}, {7.2f, 1, 0, true, 0, true, false}, {7.4f, 1, 0, true, 0, false, false}, {8.8f, 0, 0, false, 0, false, false}, {9.6f, 0, 0, false, 100, false, false}, {10.6f, 0, 1, false, 0, false, false}, {12.f, -1, 0, false, 0, false, false}, {13.4f, 1, 0, false, 0, false, true}, {15.f, 0, 0, false, 0, false, false}};
	const FAct* Act = &Acts[0];
	for (const FAct& A : Acts) if (ParadeTime >= A.T) Act = &A;
	int32 n = 0;
	for (AActor* It : {static_cast<AActor*>(Model), static_cast<AActor*>(Model2)})
	{
		AHuntCharacter* C = Cast<AHuntCharacter>(It);
		if (!C) continue;
		if (!C->Controller) { AAIController* Brain = GetWorld()->SpawnActor<AAIController>(); Brain->SetActorTickEnabled(false); Brain->Possess(C); C->GetCharacterMovement()->SetMovementMode(MOVE_Walking); }
		C->Controller->SetControlRotation(C->Controller->GetControlRotation() + FRotator(0, Act->Turn * Dt, 0));
		C->SetActorRotation(FRotator(0, C->Controller->GetControlRotation().Yaw, 0));
		C->HuntMove()->bWantsSprint = Act->bRun;
		if (Act->X || Act->Y) C->AddMovementInput(C->GetActorRotation().RotateVector(FVector(Act->X, Act->Y, 0)));
		if (Act->bJump) C->Jump(); else C->StopJumping();
		if (Act->bLow) C->Crouch(); else C->UnCrouch();
		// How fast do the feet on the ground slide?
		TInlineComponentArray<UStaticMeshComponent*> Parts(C);
		for (UStaticMeshComponent* S : Parts)
		{
			const FString Name = S->GetStaticMesh() ? S->GetStaticMesh()->GetName() : FString();
			if (!Name.Contains(TEXT("Shin")) && !S->GetName().Contains(TEXT("Shin"))) continue;
			const FVector Tip = S->GetComponentTransform().TransformPosition(FVector(0, 0, S->GetName().Contains(TEXT("Hunter")) ? -46.f : -46.f));
			if (const FVector* Old = OldFeet.Find(S)) if (Tip.Z - Height(Tip.X, Tip.Y) < 5.f && Old->Z - Height(Old->X, Old->Y) < 5.f && Dt > 0.f) { Skid[n] += (Tip - *Old).Size2D() / Dt; ++Standing[n]; }
			OldFeet.Add(S, Tip);
		}
		++n;
	}
	static float NextLog = 0.f;
	if (ParadeTime > NextLog && Model)
	{
		NextLog = ParadeTime + .4f;
		UE_LOG(LogHunt, Log, TEXT("Parade %.1f: speed %d, feet on the ground slide %d (animal) and %d (hunter) cm/s"), ParadeTime, FMath::RoundToInt32(Model->GetVelocity().Size2D()), FMath::RoundToInt32(Skid[0] / FMath::Max(1, Standing[0])), FMath::RoundToInt32(Skid[1] / FMath::Max(1, Standing[1])));
		Skid[0] = Skid[1] = 0.f; Standing[0] = Standing[1] = 0;
	}
	static const bool bMan = FParse::Param(FCommandLine::Get(), TEXT("HuntMan"));
	if (Model && Model2)
	{
		const FVector Mid = (bMan ? Model2 : Model)->GetActorLocation();
		const FVector Cam = FVector(Mid.X + 60.f, Mid.Y + 390.f, FMath::Max(Mid.Z + 45.f, Height(Mid.X + 60.f, Mid.Y + 390.f) + 60.f));
		Overview->SetWorldLocationAndRotation(Cam, (Mid - Cam).Rotation());
		Overview->SetFieldOfView(62.f);
	}
	if (ParadeTime < 16.f) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Shots/shot%04d.png"), ShotNumber++), false, false);
}

void AWildWorld::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Now = GetWorld()->GetTimeSeconds();
	FireLight->SetIntensity(20.f + 5.f * FMath::Sin(Now * 11.f) + 3.f * FMath::Sin(Now * 23.f));
	if (const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>(); GS && PotParts[0])
	{
		const float Was = PotFall;
		PotFall = FMath::FInterpConstantTo(PotFall, GS->IsPotBroken() ? 1.f : 0.f, DeltaSeconds, 2.2f);
		if (Was != PotFall)
		{
			PotParts[0]->UpdateInstanceTransform(0, FTransform(FRotator(0, 20.f, 82.f * PotFall * PotFall), Pot + FVector(0, 0, 92.f * PotFall)), true, true, true);
			for (int32 i = 1; i < 4; ++i) PotParts[i]->SetVisibility(PotFall <= 0.f);
		}
	}
	for (UStaticMeshComponent* P : Plumes) P->SetWorldRotation(FRotator(0, Now * .7f, 0));
	static const bool bParade = FParse::Param(FCommandLine::Get(), TEXT("HuntParade"));
	if (bParade && HasAuthority() && Now > 6.f) { Parade(DeltaSeconds); return; }
	if (bNextPhoto) { bNextPhoto = false; NextPhoto(); }
	if (ShotEvery > 0.f && Now > NextShot)
	{
		NextShot = Now + ShotEvery;
		if (Photo == 0) { NextPhoto(); return; }
		static FString Into = TEXT("Shots");   // several tests at once need a folder each
		static const bool bNamed = FParse::Value(FCommandLine::Get(), TEXT("HuntShotDir="), Into);
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / Into / FString::Printf(TEXT("shot%02d.png"), ShotNumber++), true, false);
		if (Photo > 0) bNextPhoto = true;
	}
	// Hunters get the worst of it; an animal knows its own home.
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const float Force = Weather(), Seen = Force * (PC && Cast<AAnimalCharacter>(PC->GetPawn()) ? .4f : 1.f);
	if (Seen > 0.f || WeatherSeen > 0.f || Snow[0])
	{
		struct FStorm { float Thick, Most, Sun; FLinearColor Colour; };
		static const FStorm Storms[WildCount] = {
			{.6f, .99f, .5f, FLinearColor(.5f, .54f, .56f)}, {.75f, .99f, .6f, FLinearColor(.62f, .38f, .17f)}, {.32f, .98f, .8f, FLinearColor(.5f, .58f, .7f)},
			{.75f, .99f, .7f, FLinearColor(.3f, .36f, .27f)}, {.34f, .97f, .3f, FLinearColor(.24f, .31f, .33f)}, {.5f, .98f, .45f, FLinearColor(.2f, .11f, .085f)}, {.42f, .97f, .6f, FLinearColor(.17f, .115f, .07f)}};
		const FStorm& W = Storms[int32(Kind)];
		WeatherSeen = Seen;
		for (UStaticMeshComponent* C : Snow) if (C && PC && PC->PlayerCameraManager) C->SetWorldLocation(PC->PlayerCameraManager->GetCameraLocation());
		if (Storm) { Storm->SetScalarParameterValue("Size", Seen * (Kind == EWild::Jungle ? 1.f : Kind == EWild::Ruins ? .7f : 1.6f)); Snow[1]->SetVisibility(Seen > .01f); }
		Fog->SetFogDensity(FMath::Lerp(FogThickness, W.Thick, Seen));
		Fog->SetFogMaxOpacity(FMath::Lerp(FogMost, W.Most, Seen));
		Fog->SetFogInscatteringColor(FMath::Lerp(FogColour, W.Colour, Seen));
		Sun->SetIntensity(SunBright * FMath::Lerp(1.f, W.Sun, Seen));
		if (Clouds) Clouds->SetScalarParameterValue("Much", CloudCover * FMath::Max(0.f, 1.f - 1.6f * Seen));   // the storm swallows the sky
	}
	if (Kind == EWild::Mountain || Kind == EWild::Jungle)
	{
		if (Force > .7f && !bSwept) { bSwept = true; ClearTracks(); }
		if (Force < .1f) bSwept = false;
	}
	static const bool bPot = FParse::Param(FCommandLine::Get(), TEXT("HuntPot"));   // test pictures of the pot, or of whoever is being carried to it
	if (bPot)
	{
		FVector At = Pot + FVector(0, 0, 130);
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) if (It->State == EAnimalState::Carried) At = It->GetActorLocation();
		const FVector Cam = At + FRotator(0, Now * 25.f, 0).Vector() * 420.f + FVector(0, 0, 110);
		Overview->SetWorldLocationAndRotation(Cam, (At - Cam).Rotation());
		static const bool bCages = FParse::Param(FCommandLine::Get(), TEXT("HuntCages"));   // or of all the cages
		if (bCages) { const FVector Mid = Ground(Camp.X, Camp.Y - 500.f, 60); Overview->SetWorldLocationAndRotation(Mid + FVector(0, 1300, Kind == EWild::Burrow ? 330 : 1100), FVector(0, -1300, Kind == EWild::Burrow ? -330 : -1100).Rotation()); Overview->SetFieldOfView(100.f); }
	}
	if (Kind == EWild::Burrow) TickBurrow(DeltaSeconds);
	if (Now < NextTrackSweep) return;
	NextTrackSweep = Now + 1.f;
	for (int32 i = 0; i < Tracks.Num(); ++i)
		if (Tracks[i].Time > 0.f && Now - Tracks[i].Time > (Kind == EWild::Mountain ? 110.f : 40.f))
		{
			Tracks[i].Time = -1000.f;
			TrackMeshes[i / MaxTracks]->UpdateInstanceTransform(i % MaxTracks, FTransform(FQuat::Identity, FVector(0, 0, -5000), FVector(.01f)), true, true, true);
		}
}
