#include "LowPoly.h"
#include "HuntGame.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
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

FColor FLowPoly::Shade(FColor C, float Amount)
{
	auto S = [Amount](uint8 V) { return uint8(FMath::Clamp(V * (1.f + Amount), 0.f, 255.f)); };
	return FColor(S(C.R), S(C.G), S(C.B));
}

UHuntArt* UHuntArt::Get(const UObject* Context)
{
	UGameInstance* GI = UGameplayStatics::GetGameInstance(Context);
	return GI ? GI->GetSubsystem<UHuntArt>() : nullptr;
}

UStaticMesh* UHuntArt::Build(const FLowPoly& Data, FName MaterialName, float CapsuleRadius, float CapsuleHeight, FVector BoxHalf)
{
	FMeshDescription MD;
	FStaticMeshAttributes Attr(MD);
	Attr.Register();
	const FPolygonGroupID Group = MD.CreatePolygonGroup();
	Attr.GetPolygonGroupMaterialSlotNames()[Group] = MaterialName;
	auto Pos = Attr.GetVertexPositions();
	auto Normals = Attr.GetVertexInstanceNormals();
	auto Tangents = Attr.GetVertexInstanceTangents();
	auto Signs = Attr.GetVertexInstanceBinormalSigns();
	auto Cols = Attr.GetVertexInstanceColors();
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

	UStaticMesh* Result = NewObject<UStaticMesh>(this, NAME_None, RF_Transient);
	Result->GetStaticMaterials().Add(FStaticMaterial(Material(MaterialName), MaterialName));
	Result->GetStaticMaterials()[0].UVChannelData = FMeshUVChannelInfo(1.f);
	UStaticMesh::FBuildMeshDescriptionsParams Params;
	Params.bFastBuild = true;
	Params.bMarkPackageDirty = false;
	Params.bCommitMeshDescription = false;
	Result->BuildFromMeshDescriptions({&MD}, Params);

	Result->CreateBodySetup();
	UBodySetup* Body = Result->GetBodySetup();
	Body->CollisionTraceFlag = CTF_UseSimpleAsComplex;
	Body->AggGeom.EmptyElements();
	if (CapsuleRadius > 0.f)
	{
		FKSphylElem Capsule(CapsuleRadius, CapsuleHeight);
		Capsule.Center = FVector(0, 0, CapsuleHeight * .5f);
		Body->AggGeom.SphylElems.Add(Capsule);
	}
	else if (!BoxHalf.IsZero())
	{
		FKBoxElem Box(BoxHalf.X * 2, BoxHalf.Y * 2, BoxHalf.Z * 2);
		Box.Center = FVector(0, 0, BoxHalf.Z);
		Body->AggGeom.BoxElems.Add(Box);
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
	float CapR = 0, CapH = 0;
	FVector BoxHalf = FVector::ZeroVector;
	const FString N = Name.ToString();

	const FColor Fur(156, 98, 56), FurDark(112, 68, 40), Cream(226, 200, 164), Black(28, 24, 24), White(244, 240, 230), Antler(206, 178, 138);
	const FColor Bark(92, 66, 48), BarkDark(70, 50, 38), Wood(150, 108, 66), Metal(108, 114, 122), Orange(236, 112, 34), Olive(86, 92, 56), Skin(228, 176, 138), Denim(66, 78, 100);

	// ---- Trees and plants
	if (N.StartsWith(TEXT("Maple")))
	{
		const int32 V = FCString::Atoi(*N.Mid(5));
		const FColor Leaves[4] = {FColor(224, 118, 38), FColor(196, 62, 36), FColor(236, 172, 52), FColor(206, 92, 34)};
		const FColor L = Leaves[V % 4];
		M.Tube(FVector(0, 0, -60), FVector(8, 0, 260), 40, 26, 7, Bark);
		M.Tube(FVector(8, 0, 250), FVector(-10, 12, 620), 26, 12, 6, Bark);
		M.Tube(FVector(6, 0, 300), FVector(150, 40, 520), 13, 6, 5, BarkDark);
		M.Tube(FVector(4, 0, 340), FVector(-130, -60, 540), 12, 6, 5, BarkDark);
		M.Blob(FVector(0, 0, 720), FVector(250, 240, 210), L, .13f, V * 3 + 1);
		M.Blob(FVector(170, 50, 560), FVector(180, 170, 140), FLowPoly::Shade(L, -.1f), .13f, V * 3 + 2);
		M.Blob(FVector(-160, -70, 580), FVector(180, 180, 150), FLowPoly::Shade(L, .08f), .13f, V * 3 + 3);
		M.Blob(FVector(-20, 130, 860), FVector(150, 150, 130), FLowPoly::Shade(L, .14f), .13f, V * 3 + 4);
		CapR = 34; CapH = 600;
	}
	else if (N.StartsWith(TEXT("Pine")))
	{
		const int32 V = FCString::Atoi(*N.Mid(4));
		const FColor G = V ? FColor(58, 92, 62) : FColor(74, 104, 58);
		M.Tube(FVector(0, 0, -60), FVector(0, 0, 1000), 34, 8, 7, BarkDark);
		for (int32 i = 0; i < 5; ++i)
		{
			const float Z = 260 + i * 175;
			M.Tube(FVector(0, 0, Z), FVector(0, 0, Z + 290), 235 - i * 40, 0, 9, FLowPoly::Shade(G, i * .05f - .08f));
		}
		CapR = 32; CapH = 900;
	}
	else if (N.StartsWith(TEXT("Bush")))
	{
		const int32 V = FCString::Atoi(*N.Mid(4));
		const FColor B[3] = {FColor(122, 126, 54), FColor(178, 98, 44), FColor(92, 112, 58)};
		M.Blob(FVector(0, 0, 55), FVector(105, 95, 85), B[V % 3], .16f, V + 20);
		M.Blob(FVector(75, 30, 40), FVector(75, 70, 62), FLowPoly::Shade(B[V % 3], -.1f), .16f, V + 30);
		M.Blob(FVector(-65, -45, 42), FVector(80, 70, 64), FLowPoly::Shade(B[V % 3], .1f), .16f, V + 40);
	}
	else if (N == TEXT("Grass"))
	{
		FRandomStream R(5);
		for (int32 i = 0; i < 11; ++i)
		{
			const FVector P(R.FRandRange(-28, 28), R.FRandRange(-28, 28), -4);
			M.Tube(P, P + FVector(R.FRandRange(-16, 16), R.FRandRange(-16, 16), R.FRandRange(32, 62)), 3.4f, 0, 3, FLowPoly::Shade(FColor(172, 146, 66), R.FRandRange(-.2f, .15f)));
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
		if (V) M.Blob(FVector(95, 30, 20), FVector(62, 60, 46), FColor(112, 110, 106), .2f, V + 70);
		BoxHalf = FVector(88, 70, 54);
	}
	else if (N == TEXT("Log"))
	{
		M.Tube(FVector(0, -230, 32), FVector(0, 230, 36), 36, 30, 8, Bark);
		M.Tube(FVector(0, 229, 36), FVector(0, 233, 36), 25, 25, 8, Wood);
		M.Tube(FVector(0, -233, 32), FVector(0, -229, 32), 30, 30, 8, Wood);
		M.Tube(FVector(10, 60, 50), FVector(50, 90, 110), 10, 5, 5, BarkDark);
		M.Blob(FVector(0, -90, 62), FVector(26, 70, 9), FColor(98, 118, 58), .1f, 3);
		BoxHalf = FVector(30, 228, 33);
	}
	// ---- Hunters' camp
	else if (N == TEXT("Tent"))
	{
		const FVector A(-170, -150, 0), B(170, -150, 0), C(170, 150, 0), D(-170, 150, 0), E(-170, 0, 230), F(170, 0, 230), In(0, 0, 80);
		M.Quad(A, B, F, E, In, FColor(176, 88, 44)); M.Quad(D, C, F, E, In, FColor(158, 76, 40));
		M.Tri(A, D, E, In, FColor(120, 60, 36)); M.Tri(B, C, F, In, FColor(120, 60, 36));
		M.Tri(FVector(172, -70, 0), FVector(172, 70, 0), FVector(172, 0, 170), In, FColor(50, 36, 30));
		BoxHalf = FVector(168, 110, 90);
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
		for (int32 S = -1; S <= 1; S += 2) { M.Box(FVector(0, S * 40, 40), FVector(42, 3, 7), BarkDark, FRotator(45, 0, 0)); M.Box(FVector(S * 40, 0, 40), FVector(3, 42, 7), BarkDark); }
		BoxHalf = FVector(42);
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

	UStaticMesh* Result = Build(M, Mat, CapR, CapH, BoxHalf);
	Meshes.Add(Name, Result);
	return Result;
}
