#include "LowPoly.h"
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

void FLowPoly::Tri(FVector A, FVector B, FVector C, const FVector& Inside, FColor Color)
{
	if (((B - A) ^ (C - A)).SizeSquared() < 1e-4f) return;
	if ((Normal(A, B, C) | ((A + B + C) / 3.f - Inside)) < 0.f) Swap(B, C);
	Verts.Append({A, B, C});
	Colors.Add(Color);
}

void FLowPoly::Quad(const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& Inside, FColor Color)
{
	Tri(A, B, C, Inside, Color);
	Tri(A, C, D, Inside, Color);
}

void FLowPoly::Tube(const FVector& A, const FVector& B, float RadiusA, float RadiusB, int32 Sides, FColor Color)
{
	const FVector Axis = (B - A).GetSafeNormal();
	FVector U, V;
	Axis.FindBestAxisVectors(U, V);
	const FVector Mid = (A + B) * .5f;
	for (int32 i = 0; i < Sides; ++i)
	{
		const float T0 = 2.f * PI * i / Sides, T1 = 2.f * PI * (i + 1) / Sides;
		const FVector D0 = U * FMath::Cos(T0) + V * FMath::Sin(T0), D1 = U * FMath::Cos(T1) + V * FMath::Sin(T1);
		const FVector A0 = A + D0 * RadiusA, A1 = A + D1 * RadiusA, B0 = B + D0 * RadiusB, B1 = B + D1 * RadiusB;
		Quad(A0, A1, B1, B0, Mid, Color);
		Tri(A, A0, A1, Mid, Color);
		Tri(B, B0, B1, Mid, Color);
	}
}

void FLowPoly::Blob(const FVector& Center, const FVector& Radii, FColor Color, float Jitter, int32 Seed, FRotator Rot)
{
	static const float X = .525731f, Z = .850651f;
	static const FVector P[12] = {{-X,0,Z},{X,0,Z},{-X,0,-Z},{X,0,-Z},{0,Z,X},{0,Z,-X},{0,-Z,X},{0,-Z,-X},{Z,X,0},{-Z,X,0},{Z,-X,0},{-Z,-X,0}};
	static const int32 F[20][3] = {{0,4,1},{0,9,4},{9,5,4},{4,5,8},{4,8,1},{8,10,1},{8,3,10},{5,3,8},{5,2,3},{2,7,3},{7,10,3},{7,6,10},{7,11,6},{11,0,6},{0,1,6},{6,1,10},{9,0,11},{9,11,2},{9,2,5},{7,2,11}};
	auto Place = [&](const FVector& N)
	{
		// The same corner always moves the same way, so neighbouring faces stay joined.
		const uint32 H = HashCombine(GetTypeHash(FIntVector(FMath::RoundToInt(N.X * 50), FMath::RoundToInt(N.Y * 50), FMath::RoundToInt(N.Z * 50))), GetTypeHash(Seed));
		const float Scale = 1.f + Jitter * (float(H % 1000) / 500.f - 1.f);
		return Center + Rot.RotateVector(N * Radii * Scale);
	};
	int32 Face = 0;
	for (const auto& T : F)
	{
		const FVector A = P[T[0]], B = P[T[1]], C = P[T[2]];
		const FVector AB = (A + B).GetSafeNormal(), BC = (B + C).GetSafeNormal(), CA = (C + A).GetSafeNormal();
		const FVector S[4][3] = {{A, AB, CA}, {AB, B, BC}, {CA, BC, C}, {AB, BC, CA}};
		for (const auto& Q : S)
		{
			const float Wobble = Jitter > 0.f ? ((Face * 37 + Seed * 11) % 13) / 13.f * .14f - .07f : 0.f;
			Tri(Place(Q[0]), Place(Q[1]), Place(Q[2]), Center, Shade(Color, Wobble));
			++Face;
		}
	}
}

void FLowPoly::Box(const FVector& Center, const FVector& H, FColor Color, FRotator Rot)
{
	auto P = [&](float X, float Y, float Z) { return Center + Rot.RotateVector(FVector(X * H.X, Y * H.Y, Z * H.Z)); };
	Quad(P(1,-1,-1), P(1,1,-1), P(1,1,1), P(1,-1,1), Center, Color);
	Quad(P(-1,-1,-1), P(-1,1,-1), P(-1,1,1), P(-1,-1,1), Center, Color);
	Quad(P(-1,1,-1), P(1,1,-1), P(1,1,1), P(-1,1,1), Center, Color);
	Quad(P(-1,-1,-1), P(1,-1,-1), P(1,-1,1), P(-1,-1,1), Center, Color);
	Quad(P(-1,-1,1), P(1,-1,1), P(1,1,1), P(-1,1,1), Center, Color);
	Quad(P(-1,-1,-1), P(1,-1,-1), P(1,1,-1), P(-1,1,-1), Center, Color);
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

void FLowPoly::Solid(int32 First)
{
	TArray<FVector> Points;
	for (int32 i = First; i < Verts.Num(); ++i)
		if (!Points.ContainsByPredicate([&](const FVector& P) { return P.Equals(Verts[i], .5f); })) Points.Add(Verts[i]);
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
	for (int32 T = 0; T < Data.Colors.Num(); ++T)
	{
		const FVector* V = &Data.Verts[T * 3];
		const FVector N = FLowPoly::Normal(V[0], V[1], V[2]);
		const FVector Tan = (V[1] - V[0]).GetSafeNormal();
		TArray<FVertexInstanceID, TInlineAllocator<3>> Ids;
		for (int32 i = 0; i < 3; ++i)
		{
			const FVertexID Vert = MD.CreateVertex();
			Pos[Vert] = FVector3f(V[i]);
			const FVertexInstanceID Id = MD.CreateVertexInstance(Vert);
			Normals[Id] = FVector3f(N);
			Tangents[Id] = FVector3f(Tan);
			Signs[Id] = 1.f;
			Cols[Id] = FVector4f(FLinearColor(Data.Colors[T]));
			Ids.Add(Id);
		}
		MD.CreateTriangle(Group, Ids);
	}
	const FPolygonGroupID Leaves = Data.Cards.Num() ? NewGroup("M_Leaves") : FPolygonGroupID();
	for (const FLowPoly::FCard& C : Data.Cards)
	{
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
			Cols[Ids[i]] = FVector4f(FLinearColor(C.Color));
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
		B->SetUVRegion(FBox2f(FVector2f(N % 4, N / 4) * .25f, FVector2f(N % 4 + 1, N / 4 + 1) * .25f));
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
	TObjectPtr<USoundAttenuation>& Att = Attenuations.FindOrAdd(FMath::RoundToInt(Radius));
	if (!Att)
	{
		Att = NewObject<USoundAttenuation>(this);
		Att->Attenuation.AttenuationShapeExtents = FVector(150.f);
		Att->Attenuation.FalloffDistance = Radius;
		Att->Attenuation.bSpatialize = true;
	}
	if (USoundBase* S = Sound(Name)) UGameplayStatics::PlaySoundAtLocation(Context, S, Where, Volume, Pitch, 0.f, Att);
}

void UHuntArt::Play2D(const UObject* Context, FName Name, float Volume)
{
	if (USoundBase* S = Sound(Name)) UGameplayStatics::PlaySound2D(Context, S, Volume);
}

UStaticMesh* UHuntArt::Mesh(FName Name)
{
	if (TObjectPtr<UStaticMesh>* Found = Meshes.Find(Name)) return *Found;

	FLowPoly M;
	FName Mat = "M_LowPoly";
	const FString N = Name.ToString();

	const FColor Fur(156, 98, 56), FurDark(112, 68, 40), Cream(226, 200, 164), Black(28, 24, 24), White(244, 240, 230), Antler(206, 178, 138);
	const FColor Bark(134, 98, 70), BarkDark(104, 76, 56), Wood(150, 108, 66), Metal(108, 114, 122), Orange(236, 112, 34), Olive(86, 92, 56), Skin(228, 176, 138), Denim(66, 78, 100);

	// ---- Trees and plants
	// Trunks and boughs are solid, leaves never are: darts and players pass through them.
	auto SolidTube = [&](const FVector& A, const FVector& B, float RA, float RB, int32 Sides, FColor C) { const int32 First = M.Verts.Num(); M.Tube(A, B, RA, RB, Sides, C); M.Solid(First); };
	if (N.StartsWith(TEXT("Maple")))
	{
		const int32 V = FCString::Atoi(*N.Mid(5));
		const FColor Leaves[4] = {FColor(236, 122, 40), FColor(208, 66, 40), FColor(244, 184, 60), FColor(220, 98, 38)};
		const FColor L = Leaves[V % 4];
		FRandomStream R(V + 90);
		SolidTube(FVector(0, 0, -60), FVector(2, 0, 70), 50, 33, 8, Bark);
		SolidTube(FVector(2, 0, 66), FVector(10, -6, 330), 33, 25, 8, Bark);
		SolidTube(FVector(10, -6, 322), FVector(-6, 8, 700), 25, 11, 7, Bark);
		for (int32 i = 0; i < 5; ++i)   // roots
		{
			const FVector D = FRotator(0, i * 72 + R.FRandRange(-15, 15), 0).Vector();
			M.Tube(D * 22 + FVector(0, 0, 34), D * 74 + FVector(0, 0, -14), 15, 5, 5, BarkDark);
		}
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
	else if (N.StartsWith(TEXT("Pine")))
	{
		const int32 V = FCString::Atoi(*N.Mid(4));
		const FColor G = V ? FColor(98, 132, 66) : FColor(124, 146, 62);
		FRandomStream R(V + 70);
		SolidTube(FVector(0, 0, -60), FVector(0, 0, 320), 36, 25, 8, BarkDark);
		SolidTube(FVector(0, 0, 316), FVector(0, 0, 1130), 25, 4, 7, BarkDark);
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
			}
		}
		for (int32 i = 0; i < 3; ++i) { FColor C = FLowPoly::Shade(G, .2f); C.A = 90; M.Card(ELeaf::Pine, FVector(0, 0, 1110), FRotator(0, i * 60, 0).Vector() * 42, FVector(0, 0, 80), C, FVector(0, 0, 900)); }
	}
	else if (N.StartsWith(TEXT("Bush")))
	{
		const int32 V = FCString::Atoi(*N.Mid(4));
		const FColor B[3] = {FColor(164, 160, 66), FColor(214, 122, 54), FColor(132, 148, 66)};
		const FColor L = B[V % 3];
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
	else if (N == TEXT("Grass") || N == TEXT("Reeds") || N.StartsWith(TEXT("Fern")))
	{
		const bool bFern = N.StartsWith(TEXT("Fern")), bReeds = N == TEXT("Reeds");
		const float Wide = bFern ? 62 : bReeds ? 60 : 46, High = bFern ? 38 : bReeds ? 88 : 33;
		const FColor Base = bFern ? (N.EndsWith(TEXT("1")) ? FColor(196, 128, 58) : FColor(112, 142, 62)) : bReeds ? FColor(160, 160, 88) : FColor(204, 176, 84);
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
		M.Tube(FVector(0, 0, 12), FVector(0, 0, 22), 13, 3, 7, FColor(190, 48, 38));
		M.Tube(FVector(18, 8, -4), FVector(18, 8, 8), 3, 2, 5, Cream);
		M.Tube(FVector(18, 8, 7), FVector(18, 8, 14), 9, 2, 7, FColor(206, 70, 44));
	}
	else if (N.StartsWith(TEXT("Rock")))
	{
		const int32 V = FCString::Atoi(*N.Mid(4));
		M.Blob(FVector(0, 0, 40), FVector(120, 95, 80), FColor(126, 122, 116), .2f, V + 60);
		M.Solid(0);
		const int32 First = M.Verts.Num();
		if (V) { M.Blob(FVector(95, 30, 20), FVector(62, 60, 46), FColor(112, 110, 106), .2f, V + 70); M.Solid(First); }
		M.Blob(FVector(-14, 6, 92), FVector(72, 58, 24), FColor(116, 134, 66), .18f, V + 80);   // moss
	}
	else if (N == TEXT("Log"))
	{
		SolidTube(FVector(0, -230, 32), FVector(0, 230, 36), 36, 30, 8, Bark);
		M.Tube(FVector(0, 229, 36), FVector(0, 233, 36), 25, 25, 8, Wood);
		M.Tube(FVector(0, -233, 32), FVector(0, -229, 32), 30, 30, 8, Wood);
		M.Tube(FVector(10, 60, 50), FVector(50, 90, 110), 10, 5, 5, BarkDark);
		M.Blob(FVector(0, -90, 62), FVector(26, 70, 9), FColor(98, 118, 58), .1f, 3);
	}
	// ---- Hunters' camp
	else if (N == TEXT("Tent"))
	{
		const FVector A(-170, -150, 0), B(170, -150, 0), C(170, 150, 0), D(-170, 150, 0), E(-170, 0, 230), F(170, 0, 230), In(0, 0, 80);
		M.Quad(A, B, F, E, In, FColor(176, 88, 44)); M.Quad(D, C, F, E, In, FColor(158, 76, 40));
		M.Tri(A, D, E, In, FColor(120, 60, 36)); M.Tri(B, C, F, In, FColor(120, 60, 36));
		M.Tri(FVector(172, -70, 0), FVector(172, 70, 0), FVector(172, 0, 170), In, FColor(50, 36, 30));
		M.Solid(0);
	}
	else if (N == TEXT("Campfire"))
	{
		for (int32 i = 0; i < 9; ++i) { const float T = i * 2 * PI / 9; M.Blob(FVector(FMath::Cos(T) * 58, FMath::Sin(T) * 58, 8), FVector(17, 17, 14), FColor(116, 112, 108), .15f, i); }
		for (int32 i = 0; i < 4; ++i) { const float T = i * PI / 2; M.Tube(FVector(FMath::Cos(T) * 42, FMath::Sin(T) * 42, 4), FVector(0, 0, 44), 8, 6, 5, BarkDark); }
	}
	else if (N == TEXT("Flame"))
	{
		Mat = "M_Glow";
		M.Tube(FVector(0, 0, 12), FVector(4, 0, 100), 27, 0, 6, FColor(255, 120, 20));
		M.Tube(FVector(12, 10, 12), FVector(18, 14, 70), 16, 0, 5, FColor(255, 180, 40));
		M.Tube(FVector(-12, -8, 12), FVector(-18, -10, 62), 15, 0, 5, FColor(255, 150, 30));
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
		M.Blob(FVector(0, 0, 0), FVector(62, 23, 27), Fur);
		M.Blob(FVector(38, 0, 4), FVector(33, 24, 31), Fur);
		M.Blob(FVector(-40, 0, 5), FVector(34, 25, 30), FLowPoly::Shade(Fur, -.05f));
		M.Blob(FVector(0, 0, -9), FVector(54, 19, 20), Cream);
		M.Blob(FVector(-68, 0, 2), FVector(8, 15, 18), White);
		for (int32 i = 0; i < 6; ++i) for (int32 S = -1; S <= 1; S += 2) M.Blob(FVector(-46 + i * 13, S * (21 - (i % 2) * 3), 12 + (i % 2) * 7), FVector(3.6f, 3, 3.6f), Cream);
	}
	else if (N == TEXT("DeerNeck"))
	{
		M.Tube(FVector(-6, 0, -14), FVector(30, 0, 50), 20, 11, 8, Fur);
		M.Tube(FVector(8, 0, -14), FVector(35, 0, 40), 12, 7, 7, Cream);
	}
	else if (N == TEXT("DeerHead"))
	{
		M.Blob(FVector(8, 0, 6), FVector(20, 12, 14), Fur);
		M.Tube(FVector(18, 0, 3), FVector(42, 0, -4), 9.5f, 6.5f, 7, Fur);
		M.Tube(FVector(14, 0, -3), FVector(41, 0, -8), 7, 4.5f, 6, Cream);
		M.Blob(FVector(43, 0, -2), FVector(4.5f, 5.5f, 4), Black);
		for (int32 S = -1; S <= 1; S += 2)
		{
			M.Blob(FVector(17, S * 10.5f, 10), FVector(4, 2.4f, 4.6f), Black);
			M.Blob(FVector(18.5f, S * 12.4f, 12), FVector(1.3f, .8f, 1.4f), White);
			M.Tube(FVector(-2, S * 9, 14), FVector(-10, S * 32, 24), 6.5f, 0, 5, FurDark);
			M.Tube(FVector(2, S * 6, 16), FVector(-10, S * 17, 44), 3.4f, 2.6f, 5, Antler);
			M.Tube(FVector(-10, S * 17, 44), FVector(4, S * 27, 70), 2.6f, .6f, 5, Antler);
			M.Tube(FVector(-10, S * 17, 44), FVector(-26, S * 23, 64), 2.4f, .5f, 5, Antler);
			M.Tube(FVector(-3, S * 11, 30), FVector(14, S * 15, 46), 2.2f, .5f, 5, Antler);
		}
	}
	else if (N == TEXT("DeerTail")) { M.Blob(FVector(-7, 0, 2), FVector(12, 6, 8), White); M.Blob(FVector(-5, 0, 6), FVector(11, 5, 5), FurDark); }
	else if (N == TEXT("DeerThigh")) { M.Blob(FVector(0, 0, -8), FVector(15, 10, 22), Fur); M.Tube(FVector(0, 0, -10), FVector(0, 0, -50), 9.5f, 5.8f, 6, Fur); }
	else if (N == TEXT("DeerShin")) { M.Tube(FVector(0, 0, 3), FVector(0, 0, -40), 5.8f, 4, 6, FurDark); M.Tube(FVector(0, 0, -38), FVector(2, 0, -47), 4.6f, 6.4f, 6, Black); }
	// ---- Hunter (faces +X)
	else if (N == TEXT("HunterTorso"))
	{
		M.Blob(FVector(0, 0, 4), FVector(19, 24, 18), Denim);
		M.Tube(FVector(0, 0, 4), FVector(0, 0, 58), 23, 25, 8, Orange);
		M.Blob(FVector(0, 0, 56), FVector(20, 28, 11), Olive);
		M.Tube(FVector(0, 0, 8), FVector(0, 0, 14), 25, 25, 8, BarkDark);
		M.Box(FVector(-25, 0, 34), FVector(9, 17, 21), Olive);
		for (int32 S = -1; S <= 1; S += 2) M.Box(FVector(22, S * 9, 34), FVector(2.5f, 2.5f, 20), FColor(240, 226, 120));
	}
	else if (N == TEXT("HunterHead"))
	{
		M.Tube(FVector(0, 0, -8), FVector(0, 0, 4), 7, 7, 6, Skin);
		M.Blob(FVector(1, 0, 14), FVector(14, 13, 16), Skin);
		M.Blob(FVector(5, 0, 5), FVector(12, 12, 10), FColor(110, 66, 38));
		M.Blob(FVector(15, 0, 13), FVector(4, 3, 3.5f), FLowPoly::Shade(Skin, -.08f));
		for (int32 S = -1; S <= 1; S += 2) M.Blob(FVector(13, S * 5, 18), FVector(2, 1.8f, 2.4f), Black);
		M.Tube(FVector(0, 0, 22), FVector(0, 0, 25), 23, 22, 10, FColor(98, 74, 48));
		M.Tube(FVector(0, 0, 24), FVector(0, 0, 38), 14, 10, 8, FColor(112, 84, 54));
		M.Tube(FVector(0, 0, 25), FVector(0, 0, 28), 14.8f, 14.4f, 8, Orange);
	}
	else if (N == TEXT("HunterThigh")) M.Tube(FVector(0, 0, 4), FVector(0, 0, -42), 11, 8.5f, 7, Denim);
	else if (N == TEXT("HunterShin")) { M.Tube(FVector(0, 0, 2), FVector(0, 0, -34), 8.5f, 7, 7, Denim); M.Tube(FVector(0, 0, -22), FVector(0, 0, -44), 9, 8, 7, BarkDark); M.Box(FVector(6, 0, -42), FVector(14, 7, 4), BarkDark); }
	else if (N == TEXT("HunterArms"))
	{
		M.Tube(FVector(0, 29, 0), FVector(16, 27, -24), 8.5f, 7, 6, Olive); M.Tube(FVector(16, 27, -24), FVector(34, 14, -10), 7, 5, 6, Olive); M.Blob(FVector(36, 12, -9), FVector(6), Skin);
		M.Tube(FVector(0, -29, 0), FVector(26, -20, -20), 8.5f, 7, 6, Olive); M.Tube(FVector(26, -20, -20), FVector(60, 8, -9), 7, 5, 6, Olive); M.Blob(FVector(62, 10, -8), FVector(6), Skin);
	}
	else if (N == TEXT("Rifle"))
	{
		M.Box(FVector(-22, 0, -5), FVector(15, 2.6f, 6), FColor(126, 78, 44), FRotator(12, 0, 0));
		M.Box(FVector(6, 0, 0), FVector(18, 3, 4.6f), FColor(126, 78, 44));
		M.Box(FVector(30, 0, -.5f), FVector(14, 2.6f, 3), FColor(140, 90, 52));
		M.Tube(FVector(10, 0, 3), FVector(68, 0, 3), 2, 1.8f, 7, FColor(62, 66, 72));
		M.Tube(FVector(0, 0, 10), FVector(24, 0, 10), 2.7f, 3.2f, 7, FColor(44, 46, 50));
		M.Box(FVector(6, 0, 6.5f), FVector(1.5f, 1.2f, 3), Metal); M.Box(FVector(18, 0, 6.5f), FVector(1.5f, 1.2f, 3), Metal);
		M.Blob(FVector(-4, 0, -8), FVector(5, 1.5f, 5), Metal);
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

	if (bKeepShapes) { TArray<FVector>& Keep = Shapes.Add(Name); for (const FVector& P : M.Verts) Keep.Add(P); }
	UStaticMesh* Result = Build(M, Mat);
	Meshes.Add(Name, Result);
	return Result;
}
