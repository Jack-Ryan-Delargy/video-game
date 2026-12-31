// The beast of each map: how the animals fill the meter, who turns into it, and what each one does.
#include "WildBeasts.h"
#include "AnimalCharacter.h"
#include "HunterCharacter.h"
#include "HuntBot.h"
#include "HuntGame.h"
#include "HuntGameMode.h"
#include "HuntItems.h"
#include "HuntState.h"
#include "LowPoly.h"
#include "WildBurrow.h"
#include "WildWorld.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"

// ---- The meter

static FString BeastName(EWild Map) { return FString(WildRig::Species(BeastOf(Map)).Name).ToLower(); }

void AHuntGameMode::FillBeast(AAnimalCharacter* Who, float Part)
{
	AHuntGameState* GS = State();
	AHuntPlayerState* P = Who ? Who->GetPlayerState<AHuntPlayerState>() : nullptr;
	if (!P || Who->bDecoy || GS->BeastStage != EBeast::Filling || !GS->IsRoundRunning() || GS->Phase == EHuntPhase::Hide) return;
	int32 Caged = 0;
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) Caged += It->IsHeld();
	Part *= 1.f + float(Caged) / FMath::Max(1, GS->AnimalsAtStart);   // a team in trouble fills it faster
	const float Before = GS->BeastMeter;
	GS->BeastMeter = FMath::Min(1.f, Before + Part);
	P->BeastFill += Part;
	UE_LOG(LogHunt, Log, TEXT("Meter: +%d%% from %s, now %d%% at %d s"), FMath::RoundToInt32(Part * 100), *P->GetPlayerName(), FMath::RoundToInt32(GS->BeastMeter * 100), FMath::RoundToInt32(GS->RoundEnds - GS->GetServerWorldTimeSeconds()));
	if (Before < 1.f && GS->BeastMeter >= 1.f && GS->GetServerWorldTimeSeconds() < GS->BeastFrom) GS->Announce(FString::Printf(TEXT("The beast meter is full! The %s comes soon"), *BeastName(AWildWorld::Kind)), "S_Horn");
}

AAnimalCharacter* AHuntGameMode::BodyOf(const APlayerState* Who) const
{
	if (Who) for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) if (!It->bDecoy && It->GetPlayerState() == Who) return *It;
	return nullptr;
}

void AHuntGameMode::OfferBeast(float Now)
{
	AHuntGameState* GS = State();
	AHuntPlayerState* Best = nullptr;
	for (int32 Turn = 0; Turn < 2 && !Best; ++Turn)   // nobody twice in a round or two rounds in a row, unless there is no one else
		for (APlayerState* S : GS->PlayerArray)
		{
			AHuntPlayerState* P = Cast<AHuntPlayerState>(S);
			const AAnimalCharacter* Body = P && P->Team == EHuntTeam::Animals ? BodyOf(P) : nullptr;
			if (!Body || Body->State != EAnimalState::Free || P->bBeastPass || (!Turn && P->LastBeastRound >= GS->Round - 1)) continue;
			// People before computer players, then whoever did the most for it.
			auto Rank = [](const AHuntPlayerState* Q) { return Q->BeastFill + (Q->IsABot() ? 0.f : .001f); };
			if (!Best || Rank(P) > Rank(Best)) Best = P;
		}
	if (!Best)
	{
		for (APlayerState* S : GS->PlayerArray) if (AHuntPlayerState* P = Cast<AHuntPlayerState>(S)) P->bBeastPass = false;
		GS->BeastStage = EBeast::Filling;
		GS->BeastWho = nullptr;
		GS->BeastFrom = Now + 4.f;   // everybody is caged, or said no: ask again
		return;
	}
	GS->BeastStage = EBeast::Choosing;
	GS->BeastWho = Best;
	GS->BeastChoiceEnds = Now + AHuntGameState::BeastChoice;
	GS->ForceNetUpdate();
}

void AHuntGameMode::AnswerBeast(APlayerState* Who, bool bYes)
{
	AHuntGameState* GS = State();
	const float Now = GS->GetServerWorldTimeSeconds();
	AHuntPlayerState* P = Cast<AHuntPlayerState>(Who);
	if (!P || GS->BeastStage != EBeast::Choosing || GS->BeastWho != Who || !GS->IsRoundRunning()) return;
	AAnimalCharacter* Body = BodyOf(P);
	if (!bYes || !Body || Body->State != EAnimalState::Free) { P->bBeastPass = true; OfferBeast(Now); return; }
	if (Body->IsInHole()) return;   // press again on the other side
	AAnimalCharacter* Beast = ChangeBody(Body, BeastOf(AWildWorld::Kind));
	if (!Beast) return;
	int32 Hunters = 0;
	for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It) Hunters += It->GetController() != nullptr;
	Beast->DartsAll = Beast->DartsLeft = FMath::Clamp(FMath::RoundToInt32(2.f + 1.4f * Hunters), 3, 16);
	Beast->BeastEnds = Now + AAnimalCharacter::BeastSeconds;
	Beast->SafeUntil = Now + 1.5f;
	Beast->NextGrowl = GetWorld()->GetTimeSeconds() + 4.f;
	P->LastBeastRound = GS->Round;
	GS->BeastStage = EBeast::Loose;
	++GS->BeastCount;
	GS->Announce(FString::Printf(TEXT("%s turned into the %s! %d darts will stop it"), *Beast->PlayerLabel(), *BeastName(AWildWorld::Kind), Beast->DartsAll), "S_Horn");
	Beast->MulticastVoice(.85f);
	GS->ForceNetUpdate();
	UE_LOG(LogHunt, Log, TEXT("Beast: %s, %d darts, %d s left in the round"), *Beast->PlayerLabel(), Beast->DartsAll, FMath::RoundToInt32(GS->RoundEnds - Now));
}

AAnimalCharacter* AHuntGameMode::ChangeBody(AAnimalCharacter* Old, EWild Kind)
{
	AController* C = Old->GetController();
	if (!C) return nullptr;
	Old->DropPrey(FVector::ZeroVector);
	Old->DropGun();
	const FRotator Look = C->GetControlRotation(), Way(0, Old->GetActorRotation().Yaw, 0);
	const FSpecies& Sp = WildRig::Species(Kind);
	FVector Where = Old->GetActorLocation();
	if (AWildWorld::Kind == EWild::Burrow && Sp.Big > 1.f) { Where = Burrow::Open(Where, true); Where.Z = AWildWorld::Height(Where.X, Where.Y) + Sp.Half + 5.f; }
	else if (Old->bInTree) Where = AWildWorld::Surface(Where.X, Where.Y, Sp.Half + 10.f);
	else Where.Z += Sp.Half - Old->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.f;
	const FVector Speed = Old->GetVelocity();
	const bool bKey = Old->bMasterKey;
	C->UnPossess();
	Old->SetActorEnableCollision(false);
	Old->Destroy();
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	AAnimalCharacter* New = GetWorld()->SpawnActor<AAnimalCharacter>(AAnimalCharacter::ClassFor(Kind), Where, Way, P);
	if (!New) return nullptr;
	New->bMasterKey = bKey;
	if (!New->IsBeast()) Dress(New, C);
	if (Kind == EWild::Forest)
	{
		const AHuntPlayerState* S = C->GetPlayerState<AHuntPlayerState>();
		New->Trick = C->IsPlayerController() && S ? S->DeerTrick : ETrick(FMath::RandRange(0, 1));
	}
	C->SetControlRotation(Look);
	C->Possess(New);
	if (APlayerController* PC = Cast<APlayerController>(C)) PC->ClientSetRotation(Look);
	if (New->GetMovementComponent()) New->GetMovementComponent()->Velocity = Speed;
	return New;
}

void AHuntGameMode::EndBeast(AAnimalCharacter* Beast)
{
	const FString Name = FString(Beast->Species().Name).ToLower();
	AAnimalCharacter* Animal = ChangeBody(Beast, AWildWorld::Kind);
	State()->BeastGone();
	if (!Animal) return;
	Animal->SafeUntil = Animal->ServerNow() + 2.5f;
	State()->Announce(FString::Printf(TEXT("The %s is gone. %s is back to normal"), *Name, *Animal->PlayerLabel()), "S_Poof");
}

void AHuntGameMode::TickBeast(float Now)
{
	AHuntGameState* GS = State();
	static const bool bNow = FParse::Param(FCommandLine::Get(), TEXT("HuntBeast"));   // for tests: a full meter as soon as the hunt begins
	if (bNow && GS->Phase == EHuntPhase::Hunt && GS->BeastStage == EBeast::Filling && GS->BeastMeter < 1.f) { GS->BeastMeter = 1.f; GS->BeastFrom = Now + 2.f; }
	if (GS->Phase == EHuntPhase::Hide) return;
	if (GS->BeastStage == EBeast::Filling && GS->BeastMeter >= 1.f && Now >= GS->BeastFrom) OfferBeast(Now);
	else if (GS->BeastStage == EBeast::Choosing)
	{
		const AAnimalCharacter* Body = BodyOf(GS->BeastWho);
		const float Asked = AHuntGameState::BeastChoice - (GS->BeastChoiceEnds - Now);
		static const bool bYes = FParse::Param(FCommandLine::Get(), TEXT("HuntBeast"));
		if (!Body || Body->State != EAnimalState::Free || Now > GS->BeastChoiceEnds) { if (GS->BeastWho) AnswerBeast(GS->BeastWho, false); else OfferBeast(Now); }
		else if (Asked > 1.f && (bYes || GS->BeastWho->IsABot())) AnswerBeast(GS->BeastWho, true);
	}
	else if (GS->BeastStage == EBeast::Loose)
	{
		const AAnimalCharacter* Body = BodyOf(GS->BeastWho);
		if (!Body || !Body->IsBeast()) GS->BeastGone();   // left the game
	}
}

void AHuntGameMode::SmashCage(AAnimalCharacter* Beast)
{
	if (Beast->bSmashed || State()->Phase != EHuntPhase::Hunt) return;
	AAnimalCharacter* Friend = nullptr;
	float Best = 430.f;
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		if (It->State == EAnimalState::Caged && FVector::Dist2D(It->GetActorLocation(), Beast->GetActorLocation()) < Best) { Best = FVector::Dist2D(It->GetActorLocation(), Beast->GetActorLocation()); Friend = *It; }
	if (!Friend) return;
	Beast->bSmashed = true;
	State()->Announce(FString::Printf(TEXT("CRASH! The %s smashed a cage open"), *BeastName(AWildWorld::Kind)), "S_Clang");
	Rescue(Beast, Friend);
	Friend->SafeUntil = Friend->ServerNow() + 3.f;
}

void AHuntGameMode::Dunk(AAnimalCharacter* Beast, AHunterCharacter* Hunter)
{
	Beast->DropPrey(FVector(0, 0, 260));
	Beast->MulticastSound("S_Splash", 6000.f);
	KnockDown(Beast, Hunter, TEXT(" was dragged under water by ") + Beast->PlayerLabel());
}

void AHuntGameMode::DropGunOf(AHunterCharacter* Hunter)
{
	if (!Hunter->bArmed) return;
	Hunter->bArmed = false;
	Hunter->SafeUntil = Hunter->ServerNow() + 8.f;
	ADroppedItem::Drop(GetWorld(), Hunter->GetActorLocation() + FRotator(0, FMath::FRandRange(0.f, 360.f), 0).Vector() * 260.f, EHuntItem::Rifle, true);
	Hunter->ForceNetUpdate();
}

// ---- What a beast does

FName AAnimalCharacter::Voice() const
{
	static const FName Noises[KindCount] = {"S_TauntDeer", "S_TauntRoo", "S_TauntGoat", "S_TauntOtter", "S_TauntMonkey", "S_TauntDragon", "S_TauntHog", "S_RoarBear", "S_RoarLion", "S_RoarYeti", "S_RoarGator", "S_RoarGorilla", "S_RoarPhoenix", "S_RoarBadger"};
	return Noises[int32(Kind)];
}

void AAnimalCharacter::MulticastVoice_Implementation(float Pitch)
{
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, Voice(), GetActorLocation(), 1.f, 8000.f, Pitch * FMath::FRandRange(.94f, 1.06f));
}

FVector AAnimalCharacter::PreySpot() const
{
	const FVector Off = Kind == EWild::Gator ? FVector(172, 0, 4) : Kind == EWild::Gorilla ? FVector(12, 0, 205) : FVector(8, 0, -150);
	FVector P = GetActorLocation() + FRotator(0, GetActorRotation().Yaw, 0).RotateVector(Off);
	const float Floor = AWildWorld::Height(P.X, P.Y) + (Kind == EWild::Gator ? 45.f : 93.f);
	P.Z = FMath::Max(P.Z, double(Floor));
	if (AWildWorld::Kind == EWild::Burrow) P.Z = FMath::Min(P.Z, FMath::Max(double(Floor), double(Burrow::Ceiling(P.X, P.Y)) - 95.));
	return P;
}

void AAnimalCharacter::Grab(AHunterCharacter* Hunter)
{
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	if (!GM || Prey || !Hunter || Hunter->HeldBy || Hunter->IsDazed() || ServerNow() < Hunter->SafeUntil) return;
	if (Hunter->Carried) GM->LetGo(Hunter->Carried, TEXT(" was knocked off the shoulders of the hunter!"));
	Prey = Hunter;
	PreyUntil = ServerNow() + (Kind == EWild::Gator ? 7.f : Kind == EWild::Gorilla ? 3.5f : 8.f);
	Hunter->HeldBy = this;
	Hunter->Shake = 0.f;
	Hunter->MoveHeld();
	GrabUntil = HitUntil = 0.f;
	if (Kind == EWild::Phoenix) LaunchCharacter(FVector(0, 0, 900), false, true);
	GetWorld()->GetGameState<AHuntGameState>()->Announce(FString::Printf(TEXT("The %s has %s!"), *FString(Species().Name).ToLower(), *Hunter->PlayerLabel()), "S_Whistle");
	Hunter->ForceNetUpdate();
	ForceNetUpdate();
}

void AAnimalCharacter::DropPrey(const FVector& Velocity)
{
	AHunterCharacter* Hunter = Prey;
	Prey = nullptr;
	if (!Hunter) return;
	TrickReady = ServerNow() + TrickSeconds();
	if (!IsValid(Hunter)) return;
	FVector P = PreySpot();
	P.Z = FMath::Max(P.Z, double(AWildWorld::Height(P.X, P.Y)) + 96.);
	Hunter->HeldBy = nullptr;
	Hunter->Shake = 0.f;
	Hunter->MoveHeld();
	GetCapsuleComponent()->IgnoreActorWhenMoving(Hunter, false);
	if (!Hunter->TeleportTo(P, Hunter->GetActorRotation())) Hunter->TeleportTo(GetActorLocation() + FVector(0, 0, 40), Hunter->GetActorRotation(), false, true);
	Hunter->Highest = Hunter->GetActorLocation().Z;
	Hunter->LaunchCharacter(Velocity, true, true);
	Hunter->ShovedBy = this;
	Hunter->ShovedAt = Hunter->ServerNow();
	Hunter->ForceNetUpdate();
	ForceNetUpdate();
}

void AAnimalCharacter::Lunge(const FVector& Aim)
{
	if (IsDizzy() || (Kind != EWild::Gator && Kind != EWild::Gorilla && Kind != EWild::Phoenix)) return;
	LaunchCharacter(Kind == EWild::Phoenix && GetCharacterMovement()->IsFalling() ? Aim * 1500.f : Aim.GetSafeNormal2D() * 1100.f + FVector(0, 0, 160), true, true);
}

/** The one crazy move of this beast. */
void AAnimalCharacter::BeastMove(const FVector& Aim)
{
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	const FVector Forward = Aim.GetSafeNormal2D();
	const float Now = GetWorld()->GetTimeSeconds();
	if (!GM || IsDizzy()) return;
	if (Prey)
	{
		AHunterCharacter* Hunter = Prey;
		if (Kind == EWild::Gorilla)
		{
			DropPrey(Forward * 1750.f + FVector(0, 0, FMath::Clamp(620.f + float(Aim.Z) * 700.f, 420.f, 1000.f)));
			Hunter->FlungBy = this;
			MulticastAct(true);
		}
		else if (Kind == EWild::Phoenix) { DropPrey(GetVelocity() * .5f); Hunter->FlungBy = this; }
		else DropPrey(FVector::ZeroVector);
		return;
	}
	TrickReady = ServerNow() + TrickSeconds();
	HitYaw = Aim.Rotation().Yaw;
	switch (Kind)
	{
	case EWild::Bear:
		ChargeUntil = ServerNow() + 1.35f;
		HitKind = EHit::Beast;
		HitUntil = Now + 1.35f;
		break;
	case EWild::Lion:
	{
		int32 Scared = 0;
		for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
			if (FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 1500.f && ServerNow() > It->SafeUntil && !It->IsDazed() && It->bArmed)
			{
				if (It->Carried) GM->LetGo(It->Carried, TEXT(" got away!"));
				GM->DropGunOf(*It);
				++Scared;
			}
		if (Scared) GetWorld()->GetGameState<AHuntGameState>()->Announce(FString::Printf(TEXT("The lion roared! %d %s let go of the gun"), Scared, Scared == 1 ? TEXT("hunter") : TEXT("hunters")), "S_Bonk");
		break;
	}
	case EWild::Yeti:
	{
		FActorSpawnParameters P;
		P.Owner = P.Instigator = this;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GetWorld()->SpawnActor<ASnowball>(GetActorLocation() + FVector(0, 0, 120) + Forward * 110.f, Aim.Rotation(), P);
		break;
	}
	case EWild::Gator:
	case EWild::Gorilla:
	case EWild::Phoenix:
		GrabUntil = Now + (Kind == EWild::Phoenix ? .9f : .55f);
		TrickReady = ServerNow() + TrickSeconds() * .5f;   // a miss costs less
		Lunge(Aim);
		break;
	case EWild::Badger:
	{
		FVector Near, Far;
		if (!ABadgerWay::Find(GetActorLocation(), Aim.Rotation().Yaw, Near, Far)) { TrickReady = 0.f; MulticastSound("S_Bonk", 1500.f); return; }
		if (ABadgerWay* Way = GetWorld()->SpawnActor<ABadgerWay>(Near, FRotator::ZeroRotator))
		{
			Way->A = Near;
			Way->B = Far;
			Way->YawA = (Near - Far).Rotation().Yaw;
			Way->YawB = (Far - Near).Rotation().Yaw;
			Way->Through(this, true);
			GetWorld()->GetGameState<AHuntGameState>()->Announce(TEXT("The giant badger dug a tunnel right through the hill! Hunters fit in there too"), "S_Crumble");
		}
		break;
	}
	default: break;
	}
	MulticastAct(true);
	ForceNetUpdate();
}

void AAnimalCharacter::Pounce()
{
	if (!CanAct() || TrickFraction() < 1.f) return;
	const FVector Aim = GetControlRotation().Vector();
	if (!HasAuthority()) LaunchCharacter(Aim.GetSafeNormal2D() * 1350.f + FVector(0, 0, 430), true, true);
	ServerPounce(Aim);
}

void AAnimalCharacter::ServerPounce_Implementation(FVector_NetQuantizeNormal Aim)
{
	if (Kind != EWild::Lion || !CanAct() || TrickFraction() < .97f) return;
	TrickReady = ServerNow() + TrickSeconds();   // the roar and the pounce share it
	HitKind = EHit::Beast;
	HitUntil = GetWorld()->GetTimeSeconds() + .95f;
	HitYaw = FVector(Aim).Rotation().Yaw;
	LaunchCharacter(FVector(Aim).GetSafeNormal2D() * 1350.f + FVector(0, 0, 430), true, true);
	MulticastAct(false);
}

/** On the host, every frame. */
void AAnimalCharacter::BeastRules(float Dt)
{
	const float Now = GetWorld()->GetTimeSeconds(), Server = ServerNow();
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	if (!GM || !GS || !GetController() || !GS->IsRoundRunning()) { if (Prey) DropPrey(FVector::ZeroVector); return; }
	if (Prey)
	{
		AHunterCharacter* Hunter = Prey;
		if (!IsValid(Hunter)) { Prey = nullptr; return; }
		Hunter->Shake = FMath::Max(0.f, Hunter->Shake - Dt * .04f);
		const bool bLoose = Hunter->Shake >= 1.f;
		if (Kind == EWild::Gator && AWildWorld::Depth(GetActorLocation().X, GetActorLocation().Y) > 55.f && !bLoose) { GM->Dunk(this, Hunter); return; }
		if (Kind == EWild::Gorilla && Server > PreyUntil && !bLoose && CanAct()) { BeastMove(GetActorForwardVector()); return; }
		if (bLoose || Server > PreyUntil || !CanAct())
		{
			DropPrey(FVector(0, 0, 150));
			Hunter->FlungBy = nullptr;
			Hunter->SafeUntil = FMath::Max(Hunter->SafeUntil, Server + 4.f);
			if (bLoose) GS->HasAuthority() ? const_cast<AHuntGameState*>(GS)->Announce(Hunter->PlayerLabel() + TEXT(" shook loose!"), "S_Boing") : void();
		}
	}
	else if (Now < GrabUntil)
	{
		const float R = Species().Radius;
		const FBox Box(FVector(-R - 60.f, -R - 110.f, -270.f), FVector(R + 190.f, R + 110.f, 240.f));
		if (GetVelocity().SizeSquared2D() > FMath::Square(350.f)) HitYaw = GetVelocity().Rotation().Yaw;
		for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
			if (!It->IsDazed() && Server > It->SafeUntil && InBox(*It, Box, HitYaw)) { Grab(*It); break; }
	}
	if (Now < HitUntil) GM->SmashCage(this);
	if (State == EAnimalState::Free && Now > NextGrowl) { NextGrowl = Now + FMath::FRandRange(5.f, 7.f); MulticastVoice(.8f); }
	if (Server > BeastEnds && State == EAnimalState::Free) GM->EndBeast(this);
}

// ---- The yeti's snowball

ASnowball::ASnowball()
{
	bReplicates = true;   // each PC then flies its own copy, like a dart
	bAlwaysRelevant = true;
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = 9.f;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Visual = CreateDefaultSubobject<UStaticMeshComponent>("Visual");
	Visual->SetupAttachment(RootComponent);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	for (int32 i = 0; i < 14; ++i)
	{
		UStaticMeshComponent* B = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Bit%d"), i));
		B->SetupAttachment(RootComponent);
		B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		B->SetVisibility(false);
		Bits.Add(B);
	}
}

void ASnowball::BeginPlay()
{
	Super::BeginPlay();
	Velocity = GetActorForwardVector() * ThrowSpeed + FVector(0, 0, 240);
	if (UHuntArt* Art = UHuntArt::Get(this))
	{
		Visual->SetStaticMesh(Art->Mesh("Snowball"));
		for (UStaticMeshComponent* B : Bits) B->SetStaticMesh(Art->Mesh("Snowball"));
	}
}

void ASnowball::Tick(float Dt)
{
	Super::Tick(Dt);
	if (bLanded)
	{
		for (int32 i = 0; i < Bits.Num(); ++i)
		{
			Fly[i].Z -= 1300.f * Dt;
			Bits[i]->AddWorldOffset(Fly[i] * Dt);
			Bits[i]->SetRelativeScale3D(Bits[i]->GetRelativeScale3D() * FMath::Max(0.f, 1.f - Dt * 1.6f));
		}
		return;
	}
	const FVector From = GetActorLocation();
	Velocity.Z -= Drop * Dt;
	FVector To = From + Velocity * Dt;
	Visual->AddLocalRotation(FRotator(-420.f * Dt, 60.f * Dt, 0));
	for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
	{
		FVector A, B;
		const FVector Middle = It->GetActorLocation();
		FMath::SegmentDistToSegmentSafe(From, To, Middle - FVector(0, 0, 50), Middle + FVector(0, 0, 65), A, B);
		if (FVector::Dist(A, B) < Size + 45.f) { Burst(A); return; }
	}
	FHitResult Wall;
	const float Ground = AWildWorld::Height(To.X, To.Y);
	if (To.Z < Ground + Size * .4f) { Burst(FVector(To.X, To.Y, Ground + 20.f)); return; }
	if (GetWorld()->LineTraceSingleByObjectType(Wall, From, To, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(NAME_None, false, this))) { Burst(Wall.ImpactPoint); return; }
	SetActorLocation(To);
}

void ASnowball::Burst(const FVector& Where)
{
	bLanded = true;
	SetActorLocation(Where);
	Visual->SetVisibility(false);
	for (int32 i = 0; i < Bits.Num(); ++i)
	{
		Bits[i]->SetVisibility(true);
		Bits[i]->SetRelativeScale3D(FVector(FMath::FRandRange(.16f, .42f)));
		Fly.Add(FRotator(0, i * 360.f / Bits.Num(), 0).Vector() * FMath::FRandRange(250.f, 800.f) + FVector(0, 0, FMath::FRandRange(300.f, 800.f)));
	}
	HuntFeel::ShakeAt(this, Where, 3000.f, .9f);
	HuntFeel::Burst(this, Where, FVector::UpVector, EBlow::Dust, 3.f);
	if (UHuntArt* Art = UHuntArt::Get(this)) Art->PlayAt(this, "S_Crash", Where, 1.f, 6500.f);
	if (!HasAuthority()) return;
	SetLifeSpan(2.f);
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	AAnimalCharacter* Who = Cast<AAnimalCharacter>(GetInstigator());
	if (!GM || !Who || !GetWorld()->GetGameState<AHuntGameState>()->IsRoundRunning()) return;
	for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
	{
		const float Away = FVector::Dist(It->GetActorLocation(), Where);
		if (Away > Reach) continue;
		if (Away < 200.f) GM->HitHunter(Who, *It, EHit::Beast);
		else { It->LaunchCharacter((It->GetActorLocation() - Where).GetSafeNormal2D() * 750.f + FVector(0, 0, 330), true, true); It->MulticastShoved(); It->MulticastHit(EBlow::Heavy, It->GetActorLocation(), (It->GetActorLocation() - Where).GetSafeNormal2D(), Who); }
	}
}

// ---- The giant badger's tunnel

ABadgerWay::ABadgerWay()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = Seconds;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	for (int32 i = 0; i < 2; ++i)
	{
		UStaticMeshComponent* E = CreateDefaultSubobject<UStaticMeshComponent>(i ? "EndB" : "EndA");
		E->SetupAttachment(RootComponent);
		E->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Ends.Add(E);
	}
}

void ABadgerWay::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABadgerWay, A);
	DOREPLIFETIME(ABadgerWay, B);
	DOREPLIFETIME(ABadgerWay, YawA);
	DOREPLIFETIME(ABadgerWay, YawB);
}

void ABadgerWay::BeginPlay()
{
	Super::BeginPlay();
	if (UHuntArt* Art = UHuntArt::Get(this)) for (UStaticMeshComponent* E : Ends) E->SetStaticMesh(Art->Mesh("BadgerHole"));
}

bool ABadgerWay::Find(const FVector& From, float Yaw, FVector& Near, FVector& Far)
{
	if (AWildWorld::Kind != EWild::Burrow) return false;
	const FVector Dir = FRotator(0, Yaw, 0).Vector();
	float In = -1.f;
	for (float D = 0.f; D < 700.f; D += 25.f)
	{
		const FVector P = From + Dir * D;
		if (!Burrow::IsOpen(P.X, P.Y, true, 30.f)) { In = D; break; }
	}
	if (In < 0.f) return false;
	for (float D = In + 200.f; D < Longest; D += 25.f)
	{
		const FVector P = From + Dir * D;
		if (!Burrow::IsOpen(P.X, P.Y, true, 95.f)) continue;
		const FVector N = From + Dir * FMath::Max(0.f, In - 60.f);
		Near = AWildWorld::Ground(N.X, N.Y);
		Far = AWildWorld::Ground(P.X, P.Y);
		return true;
	}
	return false;
}

void ABadgerWay::Through(AHuntCharacter* Who, bool bFromA)
{
	const FVector To = bFromA ? FVector(B) : FVector(A);
	const float Yaw = bFromA ? YawB : YawA;
	const FVector P = To + FRotator(0, Yaw, 0).Vector() * 130.f;
	Rested.Add(Who, GetWorld()->GetTimeSeconds() + 2.f);
	Who->TeleportTo(AWildWorld::Ground(P.X, P.Y, Who->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 8.f), FRotator(0, Yaw, 0), false, true);
	Who->LaunchCharacter(FRotator(0, Yaw, 0).Vector() * 500.f + FVector(0, 0, 150), true, true);
	if (APlayerController* PC = Cast<APlayerController>(Who->GetController())) PC->ClientSetRotation(FRotator(0, Yaw, 0));
	if (AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>()) GS->ForceNetUpdate();
}

void ABadgerWay::Tick(float Dt)
{
	Super::Tick(Dt);
	const float Age = GetGameTimeSinceCreation(), Size = FMath::Clamp(FMath::Min(Age * 4.f, (Seconds - Age) * 2.f), .01f, 1.f);
	for (int32 i = 0; i < 2; ++i)
	{
		const float Yaw = i ? YawB : YawA;
		Ends[i]->SetWorldLocationAndRotation(FVector(i ? B : A) - FRotator(0, Yaw, 0).Vector() * 40.f, FRotator(0, Yaw, 0));
		Ends[i]->SetWorldScale3D(FVector(Size));
	}
	if (!HasAuthority() || Age < .3f) return;
	const float Now = GetWorld()->GetTimeSeconds();
	for (TActorIterator<AHuntCharacter> It(GetWorld()); It; ++It)
	{
		const AAnimalCharacter* Animal = Cast<AAnimalCharacter>(*It);
		const AHunterCharacter* Hunter = Cast<AHunterCharacter>(*It);
		if (It->IsFrozen() || (Animal && (Animal->State != EAnimalState::Free || Animal->IsInHole())) || (Hunter && Hunter->Carried)) continue;
		const float* Rest = Rested.Find(*It);
		if (Rest && Now < *Rest) continue;
		for (int32 i = 0; i < 2; ++i)
		{
			const FVector End = i ? B : A, In = -FRotator(0, i ? YawB : YawA, 0).Vector();
			if (FVector::Dist2D(It->GetActorLocation(), End) < 125.f && FMath::Abs(It->GetActorLocation().Z - End.Z) < 220.f && (It->GetVelocity().GetSafeNormal2D() | In) > .35f) { Through(*It, i == 0); break; }
		}
	}
}
