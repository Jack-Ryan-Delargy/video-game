#include "HideShow.h"
#include "WildWorld.h"
#include "LowPoly.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

FString AHideShow::Title;

AHideShow::AHideShow()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Camera = CreateDefaultSubobject<UCameraComponent>("Camera");
	Camera->SetupAttachment(RootComponent);
	Camera->SetRelativeLocationAndRotation(FVector(0, 900, 165), FRotator(-3, -90, 0));
	Camera->SetFieldOfView(62.f);
	Camera->bConstrainAspectRatio = false;
	UPointLightComponent* Lamp = CreateDefaultSubobject<UPointLightComponent>("Lamp");
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetRelativeLocation(FVector(-150, 620, 520));
	Lamp->SetLightColor(FLinearColor(1.f, .84f, .62f));
	Lamp->SetIntensityUnits(ELightUnits::Unitless);
	Lamp->SetIntensity(34.f);
	Lamp->SetCastShadows(false);   // the curtain would shade the whole stage
	Lamp->SetAttenuationRadius(2600.f);
}

EWild AHideShow::Local() const { return AWildWorld::Kind; }

UStaticMeshComponent* AHideShow::Part(FName Mesh, USceneComponent* Parent, const FVector& Where)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(UHuntArt::Get(this)->Mesh(Mesh));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetupAttachment(Parent);
	C->SetRelativeLocation(Where);
	C->RegisterComponent();
	return C;
}

USceneComponent* AHideShow::Root()
{
	USceneComponent* C = NewObject<USceneComponent>(this);
	C->SetupAttachment(RootComponent);
	C->RegisterComponent();
	return C;
}

void AHideShow::BeginPlay()
{
	Super::BeginPlay();
	if (const AWildWorld* World = AWildWorld::Get(this)) World->LightStage(this, Camera);
	Part("Stage", RootComponent, FVector::ZeroVector);
}

void AHideShow::Man(int32 Id, const FManPose& P)
{
	FMan& M = Men.FindOrAdd(Id);
	if (!M.Root)
	{
		M.Root = Root();
		M.Torso = Part("HunterTorso", M.Root, FVector(0, 0, 90));
		M.Head = Part("HunterHead", M.Torso, FVector(0, 0, 68));
		M.Arms = Part("HunterArms", M.Torso, FVector(0, 0, 52));
		M.Gun = Part("Rifle", M.Arms, FVector(38, 12, -4));
		for (int32 i = 0; i < 2; ++i) { M.Thigh[i] = Part("HunterThigh", M.Root, FVector(0, i ? 11 : -11, 88)); M.Shin[i] = Part("HunterShin", M.Thigh[i], FVector(0, 0, -42)); }
	}
	// Steps come from how far the puppet really moved, so that its feet do not slide.
	const float Moved = M.bWas ? FVector::Dist2D(P.At, M.Last) : 0.f, Speed = Moved < 60.f && Step > 0.f ? Moved / Step : 0.f;
	M.Speed = FMath::FInterpTo(M.Speed, Speed, Step, 14.f);
	if (Moved < 60.f) M.Stride += Moved / (P.bSneak ? 37.f : FMath::Lerp(26.f, 44.f, FMath::Clamp(M.Speed / 500.f, 0.f, 1.f)) * P.Size);
	M.Last = P.At; M.bUsed = true;
	const FRotator Turn(P.Tip, P.Yaw, P.Roll);
	const FVector Middle(0, 0, 90.f * P.Size * P.Squash);
	M.Root->SetRelativeLocationAndRotation(P.bMiddle ? P.At + Middle - Turn.RotateVector(Middle) : P.At, Turn);
	M.Root->SetRelativeScale3D(FVector(P.Size * FMath::Lerp(1.5f, 1.f, FMath::Min(1.f, P.Squash)), P.Size * FMath::Lerp(1.5f, 1.f, FMath::Min(1.f, P.Squash)), P.Size * P.Squash));
	const float Go = FMath::Clamp(M.Speed / 130.f, 0.f, 1.f), Run = FMath::Clamp((M.Speed - 200.f) / 300.f, 0.f, 1.f);
	for (int32 i = 0; i < 2; ++i)
	{
		const float A = M.Stride + i * PI, Flail = P.Kick * FMath::Sin(Clock * 19.f + i * PI) * 48.f;
		if (P.bSneak)
		{
			M.Thigh[i]->SetRelativeRotation(FRotator((FMath::Sin(A) * 38.f + FMath::Max(0.f, FMath::Cos(A)) * 30.f) * Go, 0, 0));
			M.Shin[i]->SetRelativeRotation(FRotator(-FMath::Max(0.f, FMath::Cos(A)) * 78.f * Go, 0, 0));
		}
		else
		{
			M.Thigh[i]->SetRelativeRotation(FRotator(FMath::Sin(A) * FMath::Lerp(26.f, 50.f, Run) * Go + FMath::Max(0.f, FMath::Cos(A)) * 16.f * Go + Flail, 0, 0));
			M.Shin[i]->SetRelativeRotation(FRotator(-FMath::Max(0.f, FMath::Cos(A)) * FMath::Lerp(44.f, 92.f, Run) * Go - FMath::Abs(Flail) * .7f, 0, 0));
		}
	}
	const float Bob = FMath::Abs(FMath::Sin(M.Stride)) * (P.bSneak ? 6.f : 4.f) * Go;
	M.Torso->SetRelativeLocation(FVector(0, 0, 88 + Bob));
	M.Torso->SetRelativeRotation(FRotator(P.Lean - (P.bSneak ? 13.f : 5.f + 9.f * Run) * Go + FMath::Sin(GetWorld()->GetTimeSeconds() * 2.f + Id) * .8f, 0, FMath::Sin(M.Stride) * 5.f * Go));
	M.Head->SetRelativeRotation(FRotator(P.Nod, P.Look, 0));
	M.Arms->SetRelativeRotation(FRotator(P.Arms, 0, 0));
	if (M.bHat != P.bHat) { M.bHat = P.bHat; M.Head->SetStaticMesh(UHuntArt::Get(this)->Mesh(P.bHat ? "HunterHead" : "HunterHeadBare")); }
	M.Gun->SetVisibility(P.bGun);
	for (UStaticMeshComponent* C : {M.Torso, M.Head, M.Arms}) C->SetVisibility(true);
	for (int32 i = 0; i < 2; ++i) { M.Thigh[i]->SetVisibility(P.bLegs); M.Shin[i]->SetVisibility(P.bLegs); }
}

void AHideShow::Pet(int32 Id, EWild Kind, const FPetPose& P)
{
	FPet& M = Pets.FindOrAdd(Id * 100 + int32(Kind));
	if (!M.Root)
	{
		M.Root = Root();
		for (const FBone& B : WildRig::Bones(Kind)) M.Limbs.Add(Part(B.Mesh, B.Parent < 0 ? M.Root : static_cast<USceneComponent*>(M.Limbs[B.Parent]), B.At));
	}
	if (P.bDressed && !M.Vest) { M.Vest = Part("DeerVest", M.Limbs[0], FVector::ZeroVector); M.Hat = Part("DeerHat", M.Limbs[2], FVector::ZeroVector); }
	const FVector Moved = M.bWas ? P.At - M.Last : FVector::ZeroVector;
	const FVector Speed = Step > 0.f && Moved.Size() < 60.f ? Moved / Step / P.Size : FVector::ZeroVector;
	M.Last = P.At; M.bUsed = true;
	FGait& G = M.Gait;
	G.Time += Step;
	WildRig::Move(G, WildRig::PaceOf(WildRig::Species(Kind)), Speed, P.Yaw, P.Air > .5f, Step);
	G.Low = P.Low; G.Shove = P.Shove; G.Trick = P.Trick; G.Dance = P.Dance; G.Upright = P.Upright; G.Air = P.Air; G.Swim = P.Swim; G.Tree = P.Tree; G.Sleep = P.Sleep;
	G.Turn = 0.f; G.Rise = P.Air > .5f ? float(Speed.Z) : 0.f;
	const FTransform Dance = WildRig::Dance(Kind, G);
	const float Wide = FMath::Lerp(1.5f, 1.f, FMath::Min(1.f, P.Squash));
	M.Root->SetRelativeTransform(Dance * FTransform(FRotator(P.Tip, P.Yaw, P.Roll), P.At, FVector(Wide, Wide, P.Squash) * P.Size));
	TArray<FTransform> Placed;
	WildRig::Pose(Kind, G, Placed);
	for (int32 i = 0; i < M.Limbs.Num(); ++i) { M.Limbs[i]->SetRelativeTransform(Placed[i]); M.Limbs[i]->SetVisibility(true); }
	if (M.Vest) { M.Vest->SetVisibility(P.bDressed); M.Hat->SetVisibility(P.bDressed); }
}

void AHideShow::Prop(int32 Id, FName Mesh, const FVector& At, FRotator Turn, FVector Scale)
{
	FProp& P = Props.FindOrAdd(FName(Mesh, Id + 1));
	if (!P.Mesh) P.Mesh = Part(Mesh, RootComponent, At);
	P.bUsed = true;
	P.Mesh->SetRelativeTransform(FTransform(Turn, At, Scale));
	P.Mesh->SetVisibility(true);
}

void AHideShow::Cue(float At, FName Sound, float Volume)
{
	if (Before < At && Clock >= At) if (UHuntArt* Art = UHuntArt::Get(this)) Art->Play2D(this, Sound, Volume);
}

void AHideShow::Poof(int32 Id, float At, const FVector& Where, float Size)
{
	const float U = (Clock - At) / .55f;
	if (U <= 0.f || U >= 1.f) return;
	for (int32 i = 0; i < 5; ++i)
	{
		const float A = i * 1.2566f + .4f;
		const FVector Way(FMath::Cos(A), 0, FMath::Sin(A));
		Prop(Id * 8 + i, "Puff", Where + Way * 75.f * Size * FMath::Sqrt(U) + FVector(0, 40, 0), FRotator(i * 40.f, i * 70.f, 0), FVector(.55f * Size * FMath::Sin(PI * FMath::Pow(U, .6f)) + .001f));
	}
}

FTransform AHideShow::InHands(int32 Id) const { const FMan* M = Men.Find(Id); return M && M->Root ? M->Gun->GetComponentTransform().GetRelativeTransform(GetActorTransform()) : FTransform::Identity; }
FTransform AHideShow::OnHead(int32 Id) const { const FMan* M = Men.Find(Id); return M && M->Root ? M->Head->GetComponentTransform().GetRelativeTransform(GetActorTransform()) : FTransform::Identity; }
FTransform AHideShow::Limb(int32 Id, EWild Kind, int32 Bone) const { const FPet* M = Pets.Find(Id * 100 + int32(Kind)); return M && M->Limbs.IsValidIndex(Bone) ? M->Limbs[Bone]->GetComponentTransform().GetRelativeTransform(GetActorTransform()) : FTransform::Identity; }

void AHideShow::Tick(float Dt)
{
	Super::Tick(Dt);
	const TArray<FSkit>& All = Skits();
	const int32 Map = int32(Local());
	if (Now < 0 || Clock >= All[Now].Length)
	{
		static int32 Wanted = -2;   // -HuntSkit=3: start with the third one for this map, then go on in order
		if (Wanted == -2) { Wanted = -1; if (FParse::Value(FCommandLine::Get(), TEXT("HuntSkit="), Wanted)) --Wanted; }
		// What is left for this map. It stays from round to round, so that the next hiding time goes on with new ones.
		static TMap<int32, TArray<int32>> Left;
		TArray<int32>& Bag = Left.FindOrAdd(Map);
		if (!Bag.Num())
		{
			for (int32 i = All.Num() - 1; i >= 0; --i) if (All[i].Map == Map || All[i].Map < 0) Bag.Add(i);
			if (Wanted < 0)
			{
				for (int32 i = Bag.Num() - 1; i > 0; --i) Bag.Swap(i, FMath::RandRange(0, i));
				if (Bag.Num() > 1 && Bag.Last() == Now) Bag.Swap(0, Bag.Num() - 1);
			}
			else for (int32 i = 0; i < Wanted; ++i) Bag.Insert(Bag.Pop(), 0);
		}
		Now = Bag.Pop();
		Title = All[Now].Name;
		Clock = Before = 0.f;
		for (auto& M : Men) M.Value.bWas = false;
		for (auto& M : Pets) M.Value.bWas = false;
	}
	const FSkit& Skit = All[Now];
	Step = FMath::Min(Dt, .1f);
	Before = Clock; Clock += Step;
	const float Time = GetWorld()->GetTimeSeconds();
	if (Time > NextTune) { NextTune = Time + 5.6f; if (UHuntArt* Art = UHuntArt::Get(this)) Art->Play2D(this, "S_Tiptoe", .4f); }

	for (auto& M : Men) M.Value.bUsed = false;
	for (auto& M : Pets) M.Value.bUsed = false;
	for (auto& P : Props) P.Value.bUsed = false;
	(this->*Skit.Play)(Clock);
	// The curtain opens at the start and closes at the end.
	const float Shut = 1.f - FMath::SmoothStep(.15f, .8f, Clock) + FMath::SmoothStep(Skit.Length - .6f, Skit.Length - .1f, Clock);
	if (Shut > .001f) for (int32 i = 0; i < 2; ++i) Prop(i, "Drape", FVector((i ? 1.f : -1.f) * (322.f + 720.f * (1.f - Shut)), 300, 0));

	for (auto& M : Men)
	{
		if (!M.Value.bUsed) M.Value.Root->SetVisibility(false, true);
		M.Value.bWas = M.Value.bUsed;
	}
	for (auto& M : Pets)
	{
		if (!M.Value.bUsed) M.Value.Root->SetVisibility(false, true);
		M.Value.bWas = M.Value.bUsed;
	}
	for (auto& P : Props) if (!P.Value.bUsed) P.Value.Mesh->SetVisibility(false);
}
