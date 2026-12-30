#include "HuntBot.h"
#include "HuntGameMode.h"
#include "AnimalCharacter.h"
#include "WildWorld.h"
#include "WildBurrow.h"
#include "HunterCharacter.h"
#include "HuntGame.h"
#include "Herd.h"
#include "HuntEscape.h"
#include "HuntItems.h"
#include "HuntCamp.h"
#include "HuntState.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

AHuntBot::AHuntBot()
{
	bWantsPlayerState = true;
	PrimaryActorTick.bCanEverTick = true;
	bSetControlRotationFromPawnOrientation = false;
}

bool AHuntBot::CanSee(const APawn* Me, const APawn* Them) const
{
	FCollisionQueryParams Q(NAME_None, false, Me);
	Q.AddIgnoredActor(Them);
	return !ASmoke::Blocks(GetWorld(), Me->GetActorLocation(), Them->GetActorLocation()) && !GetWorld()->LineTraceTestByChannel(Me->GetPawnViewLocation(), Them->GetActorLocation() + FVector(0, 0, 30), ECC_Visibility, Q);
}

bool AHuntBot::Shop(AHuntCharacter* Me, int32 Index)
{
	const float Now = GetWorld()->GetTimeSeconds();
	const AHuntPlayerState* P = GetPlayerState<AHuntPlayerState>();
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	const bool bHunter = Cast<AHunterCharacter>(Me) != nullptr;
	if (Now < NextShop || !P || !GS || GS->CoinsOf(P) < GS->Price(bHunter, Index)) return false;
	for (const APlayerState* Mate : GS->PlayerArray) if (const AHuntPlayerState* M = Cast<AHuntPlayerState>(Mate)) if (!M->IsABot() && M->Team == P->Team) return false;   // people decide what their team buys
	NextShop = Now + FMath::FRandRange(6.f, 15.f);
	AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	// Computers use a thing the moment they buy it. What did not work then goes off later.
	for (int32 i = 0; GM && i < AHuntPlayerState::BagSlots; ++i) if (P->InBag(i) >= 0 && GM->UseBag(Me, i)) return true;
	const int32 Free = P->FreeSlot();
	return GM && GM->Buy(Me, Index) && GM->UseBag(Me, Free);
}

FVector AHuntBot::RandomSpot(const FVector& Near, float Radius) const
{
	if (AWildWorld::Kind == EWild::Burrow) return Burrow::Random(Near, Radius, Cast<AHunterCharacter>(GetPawn()) != nullptr);
	const float Limit = AWildWorld::PlayHalfSize - 900.f;
	const FVector2D P = FVector2D(Near) + FMath::RandPointInCircle(Radius);
	return AWildWorld::Ground(FMath::Clamp(P.X, -Limit, Limit), FMath::Clamp(P.Y, -Limit, Limit));
}

void AHuntBot::Tick(float Dt)
{
	Super::Tick(Dt);
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	AHuntCharacter* Me = Cast<AHuntCharacter>(GetPawn());
	if (!Me || !GS || !GS->IsRoundRunning()) return;
	if (const AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) if (GM->Lesson) return;   // they stand still in the tutorial
	if (AAnimalCharacter* D = Cast<AAnimalCharacter>(Me))
	{
		if (D->CanLoosen() && FMath::FRand() < Dt * (D->HasChance() ? .13f : .03f)) D->ServerLoosen(true);
		if (D->State != EAnimalState::Free) return;
		if (D->IsTangled()) { if (FMath::FRand() < Dt * 3.f) D->Jump(); return; }
		if (D->bInTree)
		{
			if (D->Kind == EWild::Jungle)
			{
				// Throw things from up here, and swing away from anyone who gets close.
				const float Now = GetWorld()->GetTimeSeconds();
				const AHunterCharacter* Near = nullptr;
				float Closest = 2600.f;
				for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
				{
					const float Away = FVector::Dist2D(It->GetActorLocation(), D->GetActorLocation());
					if (Away < Closest && !It->IsFrozen()) { Closest = Away; Near = *It; }
				}
				if (Near && Now > NextTrick && D->TrickFraction() >= 1.f && CanSee(D, Near))
				{
					NextTrick = Now + FMath::FRandRange(2.5f, 6.f);
					// Aim above and ahead, because it drops on the way.
					const float T = Closest / APoop::ThrowSpeed;
					const FVector At = Near->GetActorLocation() + Near->GetVelocity() * T + FVector(0, 0, 40.f + .5f * APoop::Drop * T * T - 160.f * T) + FMath::VRand() * Closest * .05f;
					SetControlRotation((At - D->GetActorLocation() - FVector(0, 0, 45)).Rotation());
					D->DoTrick();
					return;
				}
				if (D->ServerNow() - D->ClimbStart > D->ClimbSeconds + (Near && Closest < 1300.f ? .8f : 9.f + 9.f * FMath::Abs(SideBias)))
				{
					const float Yaw = Near ? (D->GetActorLocation() - Near->GetActorLocation()).Rotation().Yaw + FMath::FRandRange(-50.f, 50.f) : FMath::FRandRange(0.f, 360.f);
					SetControlRotation(FRotator(0, Yaw, 0));
					FVector Next;
					if (D->FindSwing(Yaw, Next) && FMath::Max(FMath::Abs(Next.X), FMath::Abs(Next.Y)) < AWildWorld::PlayHalfSize - 300.f) D->Jump();
				}
				return;
			}
			// Sit still, then drop on a hunter who walks underneath, or climb down when bored.
			for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
			{
				const FVector To = It->GetActorLocation() - D->GetActorLocation();
				if (To.Size2D() < 520.f && To.Size2D() > 120.f && !It->IsFrozen()) { SetControlRotation(To.Rotation()); D->Jump(); }
			}
			if (D->ServerNow() - D->ClimbStart > 22.f) { SetControlRotation(FRotator(0, FMath::FRandRange(0.f, 360.f), 0)); D->Jump(); }
			return;
		}
	}
	if (AHunterCharacter* H = Cast<AHunterCharacter>(Me)) if (H->HeldBy && FMath::FRand() < Dt * 5.f) H->ServerShake();
	if (Me->IsFrozen()) return;
	if (AHunterCharacter* H = Cast<AHunterCharacter>(Me)) PlayHunter(H, Dt);
	else if (AAnimalCharacter* D = Cast<AAnimalCharacter>(Me)) { if (D->IsBeast()) PlayBeast(D, Dt); else PlayDeer(D, Dt); }
}

void AHuntBot::Tunnel(ACharacter* Me, const FVector& To, float Dt)
{
	const float Now = GetWorld()->GetTimeSeconds();
	const FVector From = Me->GetActorLocation();
	AAnimalCharacter* Hog = Cast<AAnimalCharacter>(Me);
	FVector Next = To;
	if (Burrow::Straight(GetWorld(), From, To, !Hog)) { Way.Reset(); NextWay = 0.f; }
	else
	{
		if (Now > NextWay || !Way.Num() || (FVector::Dist2D(WayTo, To) > 350.f && Now > NextWay - 1.4f))
		{
			const AHunterCharacter* Near = nullptr;
			float Best = 3000.f;
			if (Hog) for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
			{
				const float D = FVector::Dist2D(It->GetActorLocation(), From);
				if (D < Best && FVector::Dist2D(It->GetActorLocation(), To) > 500.f) { Best = D; Near = *It; }
			}
			const FVector Bad = Near ? Near->GetActorLocation() : FVector::ZeroVector;
			Burrow::Path(GetWorld(), From, To, !Hog, Near ? &Bad : nullptr, Way, Hog && Hog->ServerNow() > Hog->HoleReady - 1.f);
			WayAt = 0;
			WayTo = To;
			NextWay = Now + FMath::FRandRange(1.8f, 2.6f);
		}
		while (Way.IsValidIndex(WayAt + 1) && Way[WayAt].Z < .5f && (FVector::Dist2D(From, Way[WayAt]) < 60.f || Burrow::Straight(GetWorld(), From, Way[WayAt + 1], !Hog))) ++WayAt;
		if (Way.IsValidIndex(WayAt)) Next = Way[WayAt];
		if (Hog && Next.Z > .5f && FVector::Dist2D(From, Next) < 130.f)
		{
			Hog->EnterHole();
			if (Hog->IsInHole()) { Way.Reset(); NextWay = 0.f; }
			return;
		}
	}
	FVector Want = (Next - From).GetSafeNormal2D();
	if (Now < DodgeUntil) Want = FRotator(0, DodgeYaw, 0).Vector();
	Me->AddMovementInput(Want);
	StuckTime = Me->GetVelocity().Size2D() < 60.f ? StuckTime + Dt : 0.f;
	if (StuckTime > .8f)
	{
		StuckTime = 0.f;
		DodgeUntil = Now + .5f;
		DodgeYaw = FMath::FRandRange(0.f, 360.f);
		NextWay = 0.f;
		Me->Jump();
	}
	else if (Me->GetCharacterMovement()->IsMovingOnGround()) Me->StopJumping();
}

void AHuntBot::Steer(ACharacter* Me, const FVector& To, float Dt)
{
	if (AWildWorld::Kind == EWild::Burrow) { Tunnel(Me, To, Dt); return; }
	const float Now = GetWorld()->GetTimeSeconds();
	const FVector From = Me->GetActorLocation();
	FVector Want = (To - From).GetSafeNormal2D();
	AAnimalCharacter* Hot = Cast<AAnimalCharacter>(Me);
	if (Hot && AWildWorld::HasLava() && Hot->IsInLava() && Hot->Heat > (SideBias > 0.f ? .7f : 1.2f)) Want = (AWildWorld::OffLava(From) - From).GetSafeNormal2D();   // some know when to get out
	if (!Hot && AWildWorld::HasLava())
	{
		// Wizards cross the lava on a bridge.
		const FVector End = AWildWorld::OffLava(To, 700.f);
		const float Mid = AWildWorld::LavaMiddle(From.X), Here = From.Y < Mid ? -1.f : 1.f, There = End.Y < AWildWorld::LavaMiddle(End.X) ? -1.f : 1.f;
		float Bridge = AWildWorld::Bridges[0];
		for (const float X : AWildWorld::Bridges) if (FMath::Abs(X - From.X) + FMath::Abs(X - End.X) < FMath::Abs(Bridge - From.X) + FMath::Abs(Bridge - End.X)) Bridge = X;
		const float BridgeMid = AWildWorld::LavaMiddle(Bridge), Out = AWildWorld::BridgeHalf + 90.f;
		const bool bOn = FMath::Abs(From.X - Bridge) < 125.f && FMath::Abs(From.Y - BridgeMid) < Out;
		Want = (End - From).GetSafeNormal2D();
		if (bOn || Here != There)
		{
			const FVector Foot(Bridge, BridgeMid + Here * Out, 0), Far(Bridge, BridgeMid + There * Out, 0);
			const bool bCross = bOn || FVector::Dist2D(From, Foot) < 110.f;
			Want = ((bCross ? Far + FVector(0, There * 60.f, 0) : Foot) - From).GetSafeNormal2D();
			if (bCross || FVector::Dist2D(From, Foot) < 350.f) { Me->AddMovementInput(Want); StuckTime = 0.f; return; }
		}
	}
	if (Now < DodgeUntil) Want = FRotator(0, DodgeYaw, 0).Vector();
	const float Ahead = 160.f + Me->GetVelocity().Size2D() * .45f;
	FCollisionQueryParams Q(NAME_None, false, Me);
	const AAnimalCharacter* Animal = Cast<AAnimalCharacter>(Me);
	if (AWildWorld::Kind == EWild::Mountain && Animal && AWildWorld::Get(this)) Q.AddIgnoredComponent(AWildWorld::Get(this)->GroundBody());   // cliffs do not stop goats
	const FCollisionShape Shape = FCollisionShape::MakeSphere(50.f);
	auto Clear = [&](const FVector& Dir)
	{
		// Look from chest height and follow the slope, so hills are not mistaken for walls.
		const FVector A = From + FVector(0, 0, 40), P = From + Dir * Ahead;
		if (!Animal && AWildWorld::HasLava() && AWildWorld::Depth(P.X, P.Y) > 0.f) return false;
		if (!Animal && AWildWorld::Kind == EWild::Mountain && From.Z - 92.f - AWildWorld::Height(P.X, P.Y) > 420.f) return false;   // people do not walk off cliffs
		return !GetWorld()->SweepTestByChannel(A, AWildWorld::Ground(P.X, P.Y, 125.f), FQuat::Identity, ECC_WorldStatic, Shape, Q);
	};
	FVector Best = Want;
	for (const float Angle : {0.f, 25.f, -25.f, 50.f, -50.f, 80.f, -80.f, 120.f, -120.f})
	{
		const FVector Dir = Want.RotateAngleAxis(Angle * SideBias, FVector::UpVector);
		if (Clear(Dir)) { Best = Dir; break; }
	}
	Me->AddMovementInput(Best);
	StuckTime = Me->GetVelocity().Size2D() < 60.f ? StuckTime + Dt : 0.f;
	if (StuckTime > .7f)
	{
		StuckTime = 0.f;
		SideBias = -SideBias;
		DodgeUntil = Now + .8f;
		DodgeYaw = FMath::FRandRange(0.f, 360.f);
		Me->Jump();
	}
	else if (Me->GetCharacterMovement()->IsMovingOnGround()) Me->StopJumping();
}

void AHuntBot::PlayBeast(AAnimalCharacter* Me, float Dt)
{
	const float Now = GetWorld()->GetTimeSeconds();
	const FVector Here = Me->GetActorLocation();
	Me->SetSprint(true);
	Me->SetInteracting(false);
	if (Me->Prey)
	{
		if (HeldSince <= 0.f) HeldSince = Now;
		const float Held = Now - HeldSince;
		if (Me->Kind == EWild::Gator)
		{
			// To the nearest deep water.
			FVector Best = Here;
			for (float R = 200.f; R < 5000.f && Best == Here; R += 200.f)
				for (int32 i = 0; i < 16; ++i) { const FVector P = Here + FRotator(0, i * 22.5f, 0).Vector() * R; if (AWildWorld::Depth(P.X, P.Y) > 70.f) { Best = P; break; } }
			Steer(Me, Best, Dt);
		}
		else if (Me->Kind == EWild::Gorilla) { if (Held > .9f) { SetControlRotation(FRotator(10, FMath::FRandRange(0.f, 360.f), 0)); Me->DoTrick(); } }
		else if (Held < 2.2f) { SetControlRotation(FRotator(0, GetControlRotation().Yaw, 0)); if (Me->GetCharacterMovement()->IsMovingOnGround()) Me->Jump(); else Me->GlideHeld(true); Me->AddMovementInput(GetControlRotation().Vector()); }
		else Me->DoTrick();
		return;
	}
	HeldSince = 0.f;
	// One cage first, if a friend sits in it.
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	if (CageUntil < Me->BeastEnds - 60.f) CageUntil = Now + 18.f;
	const AAnimalCharacter* Caged = nullptr;
	if (!Me->bSmashed && GS->Phase == EHuntPhase::Hunt && Me->BeastEnds - Me->ServerNow() > 20.f)
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) if (It->State == EAnimalState::Caged) Caged = *It;
	const AHunterCharacter* Foe = nullptr;
	float Closest = 1e9f;
	for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
	{
		const float D = FVector::Dist2D(It->GetActorLocation(), Here) + (It->ServerNow() < It->SafeUntil ? 6000.f : 0.f);
		if (D < Closest && !It->IsFrozen()) { Closest = D; Foe = *It; }
	}
	if (Caged && (Closest > 900.f || !Foe))
	{
		const FVector At = Caged->GetActorLocation();
		if (FVector::Dist2D(At, Here) < 390.f) { SetControlRotation((At - Here).Rotation()); if (Me->CanHeadbutt()) Me->Headbutt(); }
		Steer(Me, At + FVector(0, 200, 0), Dt);
		return;
	}
	if (!Foe) { if (Now > GoalUntil) { GoalUntil = Now + 5.f; Goal = RandomSpot(Here, 3000.f); } Steer(Me, Goal, Dt); return; }
	const FVector At = Foe->GetActorLocation();
	Steer(Me, At, Dt);
	const float Far = Me->Kind == EWild::Bear ? 1300.f : Me->Kind == EWild::Lion ? 1100.f : Me->Kind == EWild::Yeti ? 2600.f : Me->Kind == EWild::Badger ? 0.f : 420.f;
	if (Closest < Far && Now > NextTrick && Me->TrickFraction() >= 1.f && CanSee(Me, Foe))
	{
		NextTrick = Now + FMath::FRandRange(.6f, 2.f);
		const float T = Closest / 2500.f;
		SetControlRotation((At + Foe->GetVelocity() * T + FVector(0, 0, Me->Kind == EWild::Yeti ? 525.f * T * T - 240.f * T : 0.f) - Here - FVector(0, 0, Me->Kind == EWild::Yeti ? 120.f : 20.f)).Rotation());
		if (Me->Kind == EWild::Lion && !Foe->bArmed) Me->Pounce(); else Me->DoTrick();
		return;
	}
	if (Closest < 260.f && Me->CanHeadbutt() && Me->TrickFraction() < .9f) { SetControlRotation((At - Here).Rotation()); Me->Headbutt(); }
}

void AHuntBot::PlayDeer(AAnimalCharacter* Me, float Dt)
{
	const float Now = GetWorld()->GetTimeSeconds();
	const FVector Here = Me->GetActorLocation();
	const AHunterCharacter* Danger = nullptr;
	float Closest = 1e9f;
	for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
	{
		const float D = FVector::Dist2D(It->GetActorLocation(), Here);
		if (D < Closest && !It->IsFrozen()) { Closest = D; Danger = *It; }
	}
	const bool bBurrow = Me->Kind == EWild::Burrow;
	if (Me->IsInHole()) return;
	if (Me->IsDigging())
	{
		// Up under the hunter, or else as far away as it goes.
		// With more hunters around, it is wiser to get away.
		int32 Crowd = 0;
		for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It) Crowd += !It->IsFrozen() && FVector::Dist2D(It->GetActorLocation(), Here) < 2600.f;
		if (Crowd > 1 || Closest > 1300.f || Me->SecondDartUntil > Me->ServerNow()) { Tunnel(Me, Goal, Dt); return; }
		if (Closest < 130.f && Me->DigUntil - Me->ServerNow() < AAnimalCharacter::DigSeconds - .5f) { Me->DoTrick(); GoalUntil = 0.f; }
		else if (Danger) Tunnel(Me, Danger->GetActorLocation() + Danger->GetVelocity() * .25f, Dt);
		return;
	}
	if (bBurrow && Me->Cough > .25f && Now > SmokeUntil)
	{
		// Out of the smoke: the farthest place from it, and not towards a hunter.
		const ATunnelSmoke* Smoke = ATunnelSmoke::At(GetWorld(), Here);
		const FVector Bad = Smoke ? Smoke->GetActorLocation() : Here;
		float BestScore = -1e9f;
		for (int32 i = 0; i < 14; ++i)
		{
			const FVector Try = RandomSpot(Here, 2600.f);
			const float Score = FVector::Dist2D(Try, Bad) + ((Try - Here).GetSafeNormal2D() | (Here - Bad).GetSafeNormal2D()) * 1500.f + (Danger ? FMath::Min(2500.f, float(FVector::Dist2D(Try, Danger->GetActorLocation()))) * .6f : 0.f);
			if (Score > BestScore) { BestScore = Score; Goal = Try; }
		}
		GoalUntil = Now + 3.f;
		SmokeUntil = Now + 2.2f;
		PauseUntil = 0.f;
	}
	if (Now < SmokeUntil)
	{
		if (Me->bIsCrouched) Me->UnCrouch();
		Me->SetInteracting(false);
		Me->SetSprint(true);
		Steer(Me, Goal, Dt);
		return;
	}
	if (Now > NextMood)
	{
		NextMood = Now + 8.f;
		static const bool bAlways = FParse::Param(FCommandLine::Get(), TEXT("HuntBrave"));   // to test fights
		if (bAlways || FMath::FRand() < .5f) BraveUntil = Now + 8.f;
	}
	if (Me->Gun)
	{
		// Armed and confused.
		if (Danger && Closest < 1900.f && CanSee(Me, Danger))
		{
			if (Me->bIsCrouched) Me->UnCrouch();
			const FVector At = Danger->GetActorLocation() + FVector(0, 0, Me->Gun == 1 ? 40.f + Closest * .09f : 20.f);
			SetControlRotation((At - Here - FVector(0, 0, 50)).Rotation());
			if (Me->CanUseGun() && FMath::FRand() < Dt * 2.f) Me->Headbutt();
			Me->AddMovementInput((Danger->GetActorLocation() - Here).GetSafeNormal2D(), Closest > 700.f ? 1.f : 0.f);
			return;
		}
	}
	else if (!Me->bInTree && !Me->IsSlowed() && Now < BraveUntil)
		for (TActorIterator<ADroppedItem> It(GetWorld()); It; ++It)
			if (It->Item == EHuntItem::Rifle && It->bCanSteal && FVector::Dist2D(It->GetActorLocation(), Here) < 2500.f)
			{
				if (Me->bIsCrouched) Me->UnCrouch();
				Me->SetSprint(true);
				Steer(Me, It->GetActorLocation(), Dt);
				return;
			}
	if (FMath::FRand() < Dt * .012f) Me->Taunt();
	// Two brave deer near the same lone hunter make a pack.
	int32 Friends = 0, Pack = 0;
	if (Danger) for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It) Pack += !It->IsDazed() && FVector::Dist2D(It->GetActorLocation(), Danger->GetActorLocation()) < 2200.f;
	if (Danger) for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		if (*It != Me && !It->bDecoy && It->State == EAnimalState::Free && FVector::Dist2D(It->GetActorLocation(), Danger->GetActorLocation()) < 4000.f) ++Friends;
	const bool bFighter = Me->TrickFraction() >= 1.f && (Me->Trick == ETrick::DropKick || Me->Trick == ETrick::Ram || Me->Trick == ETrick::Fish || Me->Trick == ETrick::Dig);   // dares to go alone
	if (Danger && (Friends > 0 || bFighter) && Pack < 2 && Now < BraveUntil && Closest < 3500.f && !Me->IsSlowed()
		&& FVector2D::Distance(FVector2D(Danger->GetActorLocation()), AWildWorld::Camp) > 2300.f)
	{
		if (Me->bIsCrouched) Me->UnCrouch();
		Me->SetInteracting(false);
		Me->SetSprint(true);
		Steer(Me, Danger->GetActorLocation(), Dt);
		if (Trick(Me, Danger, Closest)) return;
		if (Closest < 330.f && Me->CanHeadbutt())
		{
			SetControlRotation((Danger->GetActorLocation() - Here).Rotation());
			Me->Headbutt();
			if (FMath::FRand() < .6f) BraveUntil = Now + .5f;
		}
		return;
	}
	const bool bHunted = Danger && (Closest < (bBurrow ? 450.f : 900.f) || (Closest < 3100.f && CanSee(Me, Danger)) || (Me->IsSlowed() && Closest < 5000.f));
	if (bHunted) AlertUntil = Now + 2.5f;

	if (Danger && Now < AlertUntil)
	{
		if (Me->bIsCrouched && Now > DiveUntil) Me->UnCrouch();
		Me->SetInteracting(false);
		if (Now > GoalUntil || FVector::Dist2D(Goal, Here) < 400.f)
		{
			// Pick the best of several ways out: far from the hunter and not into the edge of the map.
			float BestScore = -1e9f;
			for (int32 i = 0; i < 10; ++i)
			{
				const FVector Try = RandomSpot(Here, 3500.f);
				const FVector Away = (Here - Danger->GetActorLocation()).GetSafeNormal2D(), Dir = (Try - Here).GetSafeNormal2D();
				float Score = (Away | Dir) * 2000.f + FVector::Dist2D(Try, Danger->GetActorLocation()) * .6f;
				if (AWildWorld::HasLava() && AWildWorld::Depth(Try.X, Try.Y) > 0.f && Me->Heat < .3f) Score += 1500.f;   // wizards cannot follow
				if (bBurrow && Burrow::IsSmall(Try)) Score += 1300.f;   // hunters do not fit in there
				if (Me->Kind == EWild::Swamp) Score += FMath::Min(90.f, AWildWorld::Depth(Try.X, Try.Y)) * 16.f;
				if (Me->Kind == EWild::Mountain) Score += (Try.Z - Here.Z) * 1.3f;
				if (Score > BestScore) { BestScore = Score; Goal = Try; }
			}
			GoalUntil = Now + FMath::FRandRange(1.5f, 3.f);
			if (bBurrow && Me->ServerNow() > Me->HoleReady)   // a hole close by is the best way out
			{
				bool bUp;
				const int32 Hole = Burrow::NearHole(Here, 2200.f, bUp);
				if (Hole >= 0 && !GetWorld()->GetGameState<AHuntGameState>()->IsPlugged(Hole) && FVector::Dist2D(Danger->GetActorLocation(), Burrow::HoleSpot(Hole, bUp)) > FVector::Dist2D(Here, Burrow::HoleSpot(Hole, bUp)) + 200.f) { Goal = Burrow::HoleSpot(Hole, !bUp); GoalUntil = Now + 5.f; }
			}
		}
		Me->SetSprint(true);
		if (Closest < 2000.f) Shop(Me, FMath::RandRange(int32(EAnimalWare::Decoy), int32(EAnimalWare::Smoke)));
		if (bBurrow && (Me->IsSlowed() || (Closest < 1700.f && GetWorld()->GetGameState<AHuntGameState>()->DigRest < .8f && CanSee(Me, Danger))) && Now > NextTrick && Me->TrickFraction() >= 1.f && !Me->GetCharacterMovement()->IsFalling()) { NextTrick = Now + 3.f; Me->DoTrick(); return; }   // hurt: under the ground, quickly
		if (Closest < 700.f && Trick(Me, Danger, Closest)) return;
		if (Me->Kind == EWild::Jungle && Me->CanClimb()) { Me->Climb(); return; }
		if (Me->IsSwimming() && Closest < 1500.f && Now > NextDive) { NextDive = Now + 6.f; DiveUntil = Now + 3.2f; }
		if (Now < DiveUntil && Me->IsSwimming()) Me->Crouch();
		if (FMath::FRand() < Dt * (Me->Kind == EWild::Ruins ? 2.f : .35f) && Now > DiveUntil) Me->Jump();
		if (Me->Kind == EWild::Forest && Now > NextTrick && Closest < 2000.f)
		{
			NextTrick = Now + 6.f;
			if (Me->bBush != (Me->Trick != ETrick::Bush)) { SetControlRotation((Goal - Here).Rotation()); Me->DoTrick(); }
		}
		Steer(Me, Goal, Dt);
		return;
	}
	Me->SetSprint(false);

	// Free a caged friend when the hunters are far from camp.
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		if (It->State == EAnimalState::Cooking)   // no time to be careful
		{
			if (Me->bIsCrouched) Me->UnCrouch();
			if (Me->bBush) Me->DoTrick();
			if (Me->FindInteractTarget()) { Me->SetInteracting(true); return; }
			Me->SetSprint(true);
			Steer(Me, It->GetActorLocation() + (Here - It->GetActorLocation()).GetSafeNormal2D() * 190.f, Dt);
			return;
		}
	bool bCampClear = GetWorld()->GetGameState<AHuntGameState>()->Phase == EHuntPhase::Hunt;
	bool bWorthIt = bCampClear;   // for a friend it dares more than for lunch
	for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
	{
		const float Off = FVector::Dist2D(It->GetActorLocation(), FVector(AWildWorld::Camp, 0));
		bCampClear &= Off > 4200.f;
		bWorthIt &= Off > 2600.f || It->IsDazed();
	}
	if (bWorthIt)
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
			if (It->State == EAnimalState::Caged && GetWorld()->GetGameState<AHuntGameState>()->Phase == EHuntPhase::Hunt)
			{
				if (Me->bIsCrouched) Me->UnCrouch();
				if (Me->FindInteractTarget()) { if (!Me->bMasterKey) Shop(Me, int32(EAnimalWare::Key)); Me->SetInteracting(true); if (FMath::FRand() < Dt * .14f) Me->ServerPickMiss(); return; }
				if (Me->bBush) Me->DoTrick();
				Steer(Me, It->GetActorLocation() + FVector(0, 220, 0), Dt);
				return;
			}
	Me->SetInteracting(false);

	// Run off with the lunch, or steal it when nobody is at home.
	const AHuntGameState* Game = GetWorld()->GetGameState<AHuntGameState>();
	const bool bPoor = !Game->IsFull(Me->GetPlayerState<AHuntPlayerState>());
	// The Great Escape: fetch a part, or sit in the truck.
	if (Me->Loot || (Game->Escape == EEscape::Parts && !Me->LootHere()) || Game->Escape == EEscape::Hold)
	{
		FVector To = Game->ExitSpot;
		bool bGo = Me->Loot || Game->Escape == EEscape::Hold;
		if (!bGo)
		{
			float Least = 1e9f;
			for (TActorIterator<AEscapePart> It(GetWorld()); It; ++It)
				if (It->IsFree() && FVector::Dist2D(It->Rest, Here) < Least) { Least = FVector::Dist2D(It->Rest, Here); To = It->Rest; bGo = true; }
		}
		if (bGo)
		{
			if (Me->bIsCrouched) Me->UnCrouch();
			if (Me->bBush) Me->DoTrick();
			Me->SetSprint(true);
			if (FVector::Dist2D(Here, To) > 330.f || !Me->Loot && Game->Escape == EEscape::Parts) Steer(Me, To, Dt);
			return;
		}
	}
	else if (Me->LootHere()) { Me->TakeLoot(); return; }
	if (const ALunch* Lunch = ALunch::Get(GetWorld()))
	{
		const FVector Home = ALunch::Table();
		if (Lunch->Thief == Me)
		{
			FVector Out = (Here - Home).GetSafeNormal2D();
			if (Out.Y < .3f) Out = FVector(Out.X, .8f, 0).GetSafeNormal();   // the edge of the map is behind the camp
			Me->SetSprint(true);
			Steer(Me, bBurrow ? Burrow::Open(FVector(SideBias * 4500.f, -2600.f, 0), false) : Here + Out * 900.f, Dt);
			return;
		}
		if (Now > NextErrand) { NextErrand = Now + 20.f; Errand = FMath::RandRange(0, 5); }
		if (Errand == 0 && bPoor && bCampClear && Lunch->bServed && !Lunch->Thief && FVector::Dist2D(Here, Home) < 7000.f)
		{
			if (Me->bIsCrouched) Me->UnCrouch();
			if (Me->bBush) Me->DoTrick();
			Me->SetSprint(true);
			Steer(Me, Home, Dt);
			return;
		}
	}
	if (const AWildWorld* World = AWildWorld::Get(this); World && Errand == 1 && bPoor && Game->Phase == EHuntPhase::Hunt && float(Game->GetServerWorldTimeSeconds()) > Game->PotFixedAt + AHuntGameState::PotRest && FVector::Dist2D(Here, World->PotSpot()) < 7000.f)
	{
		if (Me->bIsCrouched) Me->UnCrouch();
		if (Me->bBush) Me->DoTrick();
		if (Me->CanSabotage())
		{
			AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>();
			if (GM && FMath::FRand() < Dt * .25f) GM->BreakPot(Me);
			return;
		}
		Steer(Me, World->PotSpot() + (Here - World->PotSpot()).GetSafeNormal2D() * 200.f, Dt);
		return;
	}

	// While the hunters wait: far away from them first, then into hiding.
	if (Game->Phase == EHuntPhase::Hide && !bBurrow && FVector2D::Distance(FVector2D(Here), AWildWorld::Camp) < 7500.f && Game->SecondsLeft() > 12.f)
	{
		if (Now > GoalUntil || FVector::Dist2D(Goal, Here) < 300.f || FVector2D::Distance(FVector2D(Goal), AWildWorld::Camp) < 7500.f)
		{
			float Best = -1.f;
			for (int32 i = 0; i < 12; ++i)
			{
				const FVector Try = RandomSpot(FVector::ZeroVector, 12000.f);
				const float Score = FMath::Min(9500.f, float(FVector2D::Distance(FVector2D(Try), AWildWorld::Camp))) + FMath::FRand() * 2500.f;
				if (Score > Best) { Best = Score; Goal = Try; }
			}
			GoalUntil = Now + 12.f;
		}
		bWantsTree = false;
		PauseUntil = 0.f;
		if (Me->bIsCrouched) Me->UnCrouch();
		if (Me->bBush) Me->DoTrick();
		Me->SetSprint(true);
		Steer(Me, Goal, Dt);
		return;
	}

	// Never rest beside the cages: run out of camp on the side of the cage row we are already on.
	if (FVector2D::Distance(FVector2D(Here), AWildWorld::Camp) < 2500.f)
	{
		if (Now > GoalUntil || FVector2D::Distance(FVector2D(Goal), AWildWorld::Camp) < 3000.f || FVector::Dist2D(Goal, Here) < 200.f)
		{
			const float Side = Here.Y > AWildWorld::Camp.Y - 850.f ? 90.f : -90.f;
			const FVector Out = FRotator(0, Side + FMath::FRandRange(-70.f, 70.f), 0).Vector();
			Goal = bBurrow ? Burrow::Start(FMath::RandRange(0, 7)) : RandomSpot(FVector(AWildWorld::Camp, 0) + Out * 4200.f, 600.f);
			GoalUntil = Now + 10.f;
		}
		bWantsTree = false;
		PauseUntil = 0.f;
		if (Me->bIsCrouched) Me->UnCrouch();
		if (Me->bBush) Me->DoTrick();
		Me->SetSprint(true);
		Steer(Me, Goal, Dt);
		return;
	}

	if (Now < PauseUntil) return;
	// A snack on the way.
	static const float Hungry = FParse::Param(FCommandLine::Get(), TEXT("HuntHungry")) ? 6000.f : 1600.f;   // -HuntHungry: looks for coins as keenly as a person would
	for (TActorIterator<AFood> It(GetWorld()); It; ++It)
		if (!bWantsTree && FVector::Dist2D(It->GetActorLocation(), Here) < Hungry && FVector2D::Distance(FVector2D(It->GetActorLocation()), AWildWorld::Camp) > 3000.f)
		{
			if (Me->bIsCrouched) Me->UnCrouch();
			Steer(Me, It->GetActorLocation(), Dt);
			return;
		}
	if (Now > GoalUntil || FVector::Dist2D(Goal, Here) < 90.f)
	{
		if (bWantsTree && Me->CanClimb()) { bWantsTree = false; Me->Climb(); return; }
		Goal = RandomSpot(Here, 2200.f);
		GoalUntil = Now + 12.f;
		FVector Trunk, Perch;
		const bool bJungle = Me->Kind == EWild::Jungle;
		bWantsTree = (Me->Kind == EWild::Forest || bJungle) && FMath::FRand() < (bJungle ? .9f : .4f) && AWildWorld::Get(this) && AWildWorld::Get(this)->FindTree(Goal, 1500.f, Trunk, Perch);
		AWildWorld* W = AWildWorld::Get(this);
		if (W && W->Herd && FMath::FRand() < .7f) Goal = RandomSpot(W->Herd->Nearest(Here), 450.f);   // graze with the wild ones
		else if (!bWantsTree && W) W->FindBush(Goal, 1200.f, Goal);   // otherwise rest inside a bush
		if (bWantsTree) Goal = Trunk + (Here - Trunk).GetSafeNormal2D() * 110.f;
		PauseUntil = Now + FMath::FRandRange(8.f, 20.f);
		if (W && W->Herd && W->Herd->IsAmong(Here)) PauseUntil = Now + FMath::FRandRange(12.f, 24.f);
		if (bBurrow && FMath::FRand() < .65f)   // rest where hunters do not fit
			for (int32 i = 0; i < 14; ++i) { const FVector Try = RandomSpot(Here, 3000.f); if (Burrow::IsSmall(Try)) { Goal = Try; break; } }
		if (bBurrow && Burrow::IsSmall(Here)) PauseUntil = Now + FMath::FRandRange(8.f, 18.f);
		if (Me->Trick == ETrick::Bush && !Me->bBush) Me->DoTrick(); else Me->Crouch();
		return;
	}
	if (Me->bIsCrouched) Me->UnCrouch();
	Steer(Me, Goal, Dt);
}

/** Uses this animal's own trick on a hunter if it is close enough. */
bool AHuntBot::Trick(AAnimalCharacter* Me, const AHunterCharacter* Target, float Away)
{
	const float Now = GetWorld()->GetTimeSeconds();
	const float Reach = Me->Trick == ETrick::DropKick ? 560.f : Me->Trick == ETrick::Ram ? 620.f : Me->Trick == ETrick::Fish ? 260.f : Me->Trick == ETrick::Poop ? 1500.f : Me->Trick == ETrick::Breath ? 800.f : Me->Trick == ETrick::Dig ? 1100.f : 0.f;
	if (Away > Reach || Now < NextTrick || Me->TrickFraction() < 1.f || Me->IsDiving() || Me->GetCharacterMovement()->IsFalling() || !CanSee(Me, Target)) return false;
	NextTrick = Now + FMath::FRandRange(1.f, 5.f);
	FVector At = Target->GetActorLocation() + Target->GetVelocity() * (Away / 1600.f);
	if (Me->Trick == ETrick::Poop) At.Z += 60.f + Away * .06f;
	SetControlRotation((At - Me->GetActorLocation()).Rotation());
	Me->DoTrick();
	return true;
}

void AHuntBot::PlayHunter(AHunterCharacter* Me, float Dt)
{
	const float Now = GetWorld()->GetTimeSeconds();
	const FVector Here = Me->GetActorLocation();
	const FVector Facing = GetControlRotation().Vector();
	if (!Me->bArmed)
	{
		// Unarmed: go and get the dart gun back.
		for (TActorIterator<ADroppedItem> It(GetWorld()); It; ++It)
			if (It->Item == EHuntItem::Rifle)
			{
				Me->SetSprint(true);
				Me->SetInteracting(false);
				Steer(Me, It->GetActorLocation(), Dt);
				SetControlRotation(FMath::RInterpTo(GetControlRotation(), (It->GetActorLocation() - Here).Rotation(), Dt, 7.f));
				return;
			}
	}
	if (AWildWorld::Kind == EWild::Burrow && Me->FreezeFraction() >= 1.f && FMath::FRand() < Dt * .5f) Me->CastFreeze();   // boards up a hole on the way
	if (AWildWorld::Kind == EWild::Burrow && !Me->Carried && Now > NextSmoke && Me->SmokeFraction() >= 1.f)
	{
		// Into the nearest small tunnel, if a groundhog went in there, or now and then on a hunch.
		NextSmoke = Now + .5f;
		const bool bKnows = Now - LastSeenTime > .8f && Now - LastSeenTime < 10.f;
		FVector In;
		if ((bKnows || FMath::FRand() < .03f) && Burrow::Mouth(Here, 1100.f, bKnows ? &LastSeen : nullptr, In) && (!bKnows || FVector::Dist2D(In, LastSeen) < 1100.f))
		{
			SetControlRotation((In - Me->GetPawnViewLocation()).Rotation());
			Me->SmokeAt(In);
		}
	}
	if (const AWildWorld* W = Me->Carried ? AWildWorld::Get(this) : nullptr)
	{
		if (Me->FindInteractTarget() || Me->CanFixPot()) { Me->SetInteracting(true); return; }
		Me->SetInteracting(false);
		Steer(Me, W->PotSpot(), Dt);
		SetControlRotation(FMath::RInterpTo(GetControlRotation(), (W->PotSpot() + FVector(0, 0, 100) - Here).Rotation(), Dt, 5.f));
		return;
	}
	AAnimalCharacter* Seen = nullptr;
	float Best = 1e9f;
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
	{
		if (It->IsHeld()) continue;
		const FVector To = It->GetActorLocation() - Here;
		float D = To.Size2D();
		const bool bEasy = It->State == EAnimalState::Asleep || It->IsTangled();
		if (bEasy) D *= .1f;   // finish the catch first
		else
		{
			const AWildWorld* W = AWildWorld::Get(this);
			if (It->IsDiving() || It->IsInHole()) continue;
			const bool bDark = It->Kind == EWild::Burrow && Burrow::IsUnder(It->GetActorLocation());
			const bool bCovered = !It->bInTree && !It->bBush && W && W->IsCovered(It->GetActorLocation());
			const bool bBlended = W && W->Herd && It->GetVelocity().Size2D() < 520.f && W->Herd->IsAmong(It->GetActorLocation());
			const float Eyes = (W ? W->Clearness() : 1.f) * (Now < Me->SplatUntil ? .15f : 1.f);
			const float Range = Eyes * (bBlended ? 450.f : bCovered ? (It->GetVelocity().Size2D() > 60.f ? 1500.f : 550.f) : It->bInTree ? 750.f : It->bBush ? (It->GetVelocity().Size2D() > 60.f ? 1000.f : 350.f) : It->IsDigging() ? 1000.f : It->bIsCrouched ? (bDark ? 800.f : 1100.f) : bDark ? 2400.f : 3000.f);
			if (D > Range || (D > 500.f && (To.GetSafeNormal2D() | Facing.GetSafeNormal2D()) < .5f) || !CanSee(Me, *It)) continue;
		}
		if (D < Best) { Best = D; Seen = *It; }
	}
	if (Seen != Prey.Get()) { Prey = Seen; AimSince = Now; }

	FVector LookAt = Here + GetPawn()->GetVelocity() + Facing * 200.f;
	if (Seen)
	{
		LastSeen = Seen->GetActorLocation() + Seen->GetVelocity() * .8f;
		LastSeenTime = Now;
		if (Seen->State == EAnimalState::Asleep || Seen->IsTangled())
		{
			Me->SetSprint(true);
			if (Me->FindInteractTarget()) { Me->SetInteracting(true); return; }
			Steer(Me, Seen->GetActorLocation(), Dt);
			LookAt = Seen->GetActorLocation();
		}
		else
		{
			const float D = FVector::Dist(Seen->GetActorLocation(), Here);
			const bool bTunnel = Seen->Kind == EWild::Burrow && Burrow::IsUnder(Seen->GetActorLocation());   // it is dark down there
			const FVector Lead = Seen->GetVelocity() * (D / AHunterCharacter::DartSpeed);
			LookAt = Seen->GetActorLocation() + Lead + FVector(0, 0, 25);
			Me->SetSprint(D > 1500.f);
			if (D > 700.f) Steer(Me, Seen->GetActorLocation(), Dt);
			if (Seen->IsInLava() && D < 2400.f && Me->FreezeFraction() >= 1.f && FMath::FRand() < Dt * 1.2f)
			{
				SetControlRotation((Seen->GetActorLocation() - Me->GetPawnViewLocation()).Rotation());
				Me->CastFreeze();
			}
			// Something better than darts, if there is any.
			if (D < 1900.f) Shop(Me, FMath::RandRange(int32(EHunterWare::Reload), WareCount(true) - 1));
			if (Now - AimSince > 1.4f && Now > NextShot && CanSee(Me, Seen))
			{
				const EGun With = Me->Nets > 0 && D < 1300.f ? EGun::Net : Me->Rockets > 0 && D > 750.f && D < 2600.f ? EGun::Rocket : Me->Sticks > 0 && D > 500.f && D < 1200.f && FMath::FRand() < .3f ? EGun::Dynamite : EGun::Rifle;
				if (With != EGun::Rifle)
				{
					const float T = D / (With == EGun::Net ? 4300.f : With == EGun::Rocket ? 4800.f : 1200.f);
					const FVector Aim = Seen->GetActorLocation() + Seen->GetVelocity() * T + FVector(0, 0, With == EGun::Rocket ? -20.f : 0.f) + FMath::VRand() * D * .07f;
					SetControlRotation((Aim - Me->GetPawnViewLocation()).Rotation());
					Me->ShootArms(Me->GetPawnViewLocation(), GetControlRotation().Vector(), With);
					NextShot = Now + FMath::FRandRange(1.f, 2.2f);
					return;
				}
			}
			if (D < 2600.f && Now - AimSince > (bTunnel ? 1.6f : 1.3f) && Now > NextShot && Me->ReloadFraction() >= 1.f)
			{
				const float Miss = (D * .075f + Seen->GetVelocity().Size() * .22f) * (bTunnel ? 1.6f : 1.f);   // roughly a casual player's aim
				const FVector Aim = LookAt + FMath::VRand() * FMath::FRandRange(0.f, Miss);
				SetControlRotation((Aim - Me->GetPawnViewLocation()).Rotation());
				Me->Fire();
				NextShot = Now + AHunterCharacter::ReloadSeconds + FMath::FRandRange(.2f, 1.f);
				return;
			}
		}
	}
	else
	{
		if (Now - LastSeenTime > 12.f) Shop(Me, FMath::RandBool() ? int32(EHunterWare::Whistle) : int32(EHunterWare::Uav));
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
			if (Me->ServerNow() < It->YelpUntil) { LastSeen = It->YelpAt; LastSeenTime = Now; }
			else if (Me->ServerNow() < GetWorld()->GetGameState<AHuntGameState>()->UavUntil && It->State == EAnimalState::Free && Now - LastSeenTime > 4.f) { LastSeen = It->GetActorLocation(); LastSeenTime = Now; }
		const AHuntGameState* Game = GetWorld()->GetGameState<AHuntGameState>();
		if (Game->Escape == EEscape::Hold && Game->Holders > 0) { LastSeen = Game->ExitSpot; LastSeenTime = Now; }   // everybody hears that alarm
		// Nobody in sight: fix the pot when it is near.
		if (const AWildWorld* W = AWildWorld::Get(this); W && Now - LastSeenTime > 5.f && Game->IsPotBroken() && FVector::Dist2D(W->PotSpot(), Here) < 3200.f)
		{
			if (Me->CanFixPot()) { Me->SetInteracting(true); return; }
			Me->SetInteracting(false);
			Steer(Me, W->PotSpot() + (Here - W->PotSpot()).GetSafeNormal2D() * 200.f, Dt);
			return;
		}
		// Or put a caged one in the pot.
		if (Now - LastSeenTime > 6.f)
		{
			bool bFull = false;
			AAnimalCharacter* Meal = nullptr;
			bFull |= Game->IsPotBroken();
			for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) { bFull |= It->IsLifted(); if (It->State == EAnimalState::Caged) Meal = *It; }
			if (Meal && !bFull)
			{
				if (Me->FindInteractTarget()) { Me->SetInteracting(true); return; }
				Me->SetSprint(true);
				Steer(Me, Meal->GetActorLocation() + FVector(0, 220, 0), Dt);
				SetControlRotation(FMath::RInterpTo(GetControlRotation(), (Meal->GetActorLocation() - Here).Rotation(), Dt, 5.f));
				return;
			}
		}
		FVector Track;
		if (Now - LastSeenTime < 4.f)
		{
			Goal = LastSeen; GoalUntil = Now + 1.f;
			if (AWildWorld::Kind == EWild::Ruins && FVector::Dist2D(Goal, Here) > 1400.f && FMath::FRand() < Dt * .6f) { SetControlRotation((Goal - Here).Rotation()); Me->PlaceTrap(); }
		}
		else if (AWildWorld* F = AWildWorld::Get(this)) if (F->FindFreshTrack(Here, AWildWorld::Kind == EWild::Burrow ? 900.f : 2500.f, Track)) { Goal = Track; GoalUntil = Now + 2.f; }
		if (Now > GoalUntil || FVector::Dist2D(Goal, Here) < 250.f) { if (FMath::FRand() < .3f) Me->PlaceTrap(); Goal = AWildWorld::Kind == EWild::Burrow ? RandomSpot(FVector::ZeroVector, 9000.f) : RandomSpot(FVector(0, -1500, 0), 7000.f); GoalUntil = Now + 14.f; }
		Me->SetSprint(false);
		Me->SetInteracting(false);
		Steer(Me, Goal, Dt);
		LookAt = Here + Me->GetVelocity().GetSafeNormal2D().RotateAngleAxis(FMath::Sin(Now * 1.1f) * 40.f, FVector::UpVector) * 500.f + FVector(0, 0, 60);
	}
	const FRotator Want = (LookAt - Me->GetPawnViewLocation()).Rotation();
	SetControlRotation(FMath::RInterpTo(GetControlRotation(), Want, Dt, 7.f));
}
