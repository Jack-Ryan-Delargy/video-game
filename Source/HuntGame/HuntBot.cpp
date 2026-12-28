#include "HuntBot.h"
#include "DeerCharacter.h"
#include "ForestWorld.h"
#include "HunterCharacter.h"
#include "HuntGame.h"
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
	return !GetWorld()->LineTraceTestByChannel(Me->GetPawnViewLocation(), Them->GetActorLocation() + FVector(0, 0, 30), ECC_Visibility, Q);
}

FVector AHuntBot::RandomSpot(const FVector& Near, float Radius) const
{
	const float Limit = AForestWorld::PlayHalfSize - 900.f;
	const FVector2D P = FVector2D(Near) + FMath::RandPointInCircle(Radius);
	return AForestWorld::Ground(FMath::Clamp(P.X, -Limit, Limit), FMath::Clamp(P.Y, -Limit, Limit));
}

void AHuntBot::Tick(float Dt)
{
	Super::Tick(Dt);
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	AHuntCharacter* Me = Cast<AHuntCharacter>(GetPawn());
	if (!Me || !GS || !GS->IsRoundRunning() || Me->IsFrozen()) return;
	if (AHunterCharacter* H = Cast<AHunterCharacter>(Me)) PlayHunter(H, Dt);
	else if (ADeerCharacter* D = Cast<ADeerCharacter>(Me)) PlayDeer(D, Dt);
}

void AHuntBot::Steer(ACharacter* Me, const FVector& To, float Dt)
{
	const float Now = GetWorld()->GetTimeSeconds();
	const FVector From = Me->GetActorLocation();
	FVector Want = (To - From).GetSafeNormal2D();
	if (Now < DodgeUntil) Want = FRotator(0, DodgeYaw, 0).Vector();
	const float Ahead = 160.f + Me->GetVelocity().Size2D() * .45f;
	FCollisionQueryParams Q(NAME_None, false, Me);
	const FCollisionShape Shape = FCollisionShape::MakeSphere(50.f);
	auto Clear = [&](const FVector& Dir)
	{
		// Look from chest height and follow the slope, so hills are not mistaken for walls.
		const FVector A = From + FVector(0, 0, 40), P = From + Dir * Ahead;
		return !GetWorld()->SweepTestByChannel(A, AForestWorld::Ground(P.X, P.Y, 125.f), FQuat::Identity, ECC_WorldStatic, Shape, Q);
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

void AHuntBot::PlayDeer(ADeerCharacter* Me, float Dt)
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
	const bool bHunted = Danger && (Closest < 900.f || (Closest < 2600.f && CanSee(Me, Danger)) || (Me->IsSlowed() && Closest < 5000.f));
	if (bHunted) AlertUntil = Now + 2.5f;

	if (Danger && Now < AlertUntil)
	{
		if (Me->bIsCrouched) Me->UnCrouch();
		Me->SetInteracting(false);
		if (Now > GoalUntil || FVector::Dist2D(Goal, Here) < 400.f)
		{
			// Pick the best of several ways out: far from the hunter and not into the edge of the map.
			float BestScore = -1e9f;
			for (int32 i = 0; i < 10; ++i)
			{
				const FVector Try = RandomSpot(Here, 3500.f);
				const FVector Away = (Here - Danger->GetActorLocation()).GetSafeNormal2D(), Dir = (Try - Here).GetSafeNormal2D();
				const float Score = (Away | Dir) * 2000.f + FVector::Dist2D(Try, Danger->GetActorLocation()) * .6f;
				if (Score > BestScore) { BestScore = Score; Goal = Try; }
			}
			GoalUntil = Now + FMath::FRandRange(1.5f, 3.f);
		}
		Me->SetSprint(true);
		if (FMath::FRand() < Dt * .35f) Me->Jump();
		Steer(Me, Goal, Dt);
		return;
	}
	Me->SetSprint(false);

	// Free a caged friend when the hunters are far from camp.
	bool bCampClear = GetWorld()->GetGameState<AHuntGameState>()->Phase == EHuntPhase::Hunt;
	for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
		bCampClear &= FVector::Dist2D(It->GetActorLocation(), FVector(AForestWorld::Camp, 0)) > 4200.f;
	if (bCampClear)
		for (TActorIterator<ADeerCharacter> It(GetWorld()); It; ++It)
			if (It->State == EAnimalState::Caged)
			{
				if (Me->bIsCrouched) Me->UnCrouch();
				if (Me->FindInteractTarget()) { Me->SetInteracting(true); return; }
				Steer(Me, It->GetActorLocation() + FVector(0, 220, 0), Dt);
				return;
			}
	Me->SetInteracting(false);

	if (Now < PauseUntil) return;
	if (Now > GoalUntil || FVector::Dist2D(Goal, Here) < 200.f)
	{
		Goal = RandomSpot(Here, 2200.f);
		GoalUntil = Now + 12.f;
		PauseUntil = Now + FMath::FRandRange(3.f, 9.f);
		Me->Crouch();
		return;
	}
	if (Me->bIsCrouched) Me->UnCrouch();
	Steer(Me, Goal, Dt);
}

void AHuntBot::PlayHunter(AHunterCharacter* Me, float Dt)
{
	const float Now = GetWorld()->GetTimeSeconds();
	const FVector Here = Me->GetActorLocation();
	const FVector Facing = GetControlRotation().Vector();
	ADeerCharacter* Seen = nullptr;
	float Best = 1e9f;
	for (TActorIterator<ADeerCharacter> It(GetWorld()); It; ++It)
	{
		if (It->State == EAnimalState::Caged) continue;
		const FVector To = It->GetActorLocation() - Here;
		float D = To.Size2D();
		if (It->State == EAnimalState::Asleep) D *= .1f;   // finish the catch first
		else
		{
			const float Range = It->bIsCrouched ? 1100.f : 3800.f;
			if (D > Range || (D > 500.f && (To.GetSafeNormal2D() | Facing.GetSafeNormal2D()) < .35f) || !CanSee(Me, *It)) continue;
		}
		if (D < Best) { Best = D; Seen = *It; }
	}
	if (Seen != Prey.Get()) { Prey = Seen; AimSince = Now; }

	FVector LookAt = Here + GetPawn()->GetVelocity() + Facing * 200.f;
	if (Seen)
	{
		LastSeen = Seen->GetActorLocation() + Seen->GetVelocity() * .8f;
		LastSeenTime = Now;
		if (Seen->State == EAnimalState::Asleep)
		{
			Me->SetSprint(true);
			if (Me->FindInteractTarget()) { Me->SetInteracting(true); return; }
			Steer(Me, Seen->GetActorLocation(), Dt);
			LookAt = Seen->GetActorLocation();
		}
		else
		{
			const float D = FVector::Dist(Seen->GetActorLocation(), Here);
			const FVector Lead = Seen->GetVelocity() * (D / AHunterCharacter::DartSpeed);
			LookAt = Seen->GetActorLocation() + Lead + FVector(0, 0, 25);
			Me->SetSprint(D > 1500.f);
			if (D > 700.f) Steer(Me, Seen->GetActorLocation(), Dt);
			if (D < 2600.f && Now - AimSince > .7f && Now > NextShot && Me->ReloadFraction() >= 1.f)
			{
				const float Miss = D * .035f + Seen->GetVelocity().Size() * .07f;   // roughly a casual player's aim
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
		FVector Track;
		if (Now - LastSeenTime < 4.f) { Goal = LastSeen; GoalUntil = Now + 1.f; }
		else if (AForestWorld* F = AForestWorld::Get(this)) if (F->FindFreshTrack(Here, 2500.f, Track)) { Goal = Track; GoalUntil = Now + 2.f; }
		if (Now > GoalUntil || FVector::Dist2D(Goal, Here) < 250.f) { Goal = RandomSpot(FVector(0, -1500, 0), 7000.f); GoalUntil = Now + 14.f; }
		Me->SetSprint(false);
		Me->SetInteracting(false);
		Steer(Me, Goal, Dt);
		LookAt = Here + Me->GetVelocity().GetSafeNormal2D().RotateAngleAxis(FMath::Sin(Now * 1.1f) * 40.f, FVector::UpVector) * 500.f + FVector(0, 0, 60);
	}
	const FRotator Want = (LookAt - Me->GetPawnViewLocation()).Rotation();
	SetControlRotation(FMath::RInterpTo(GetControlRotation(), Want, Dt, 7.f));
}
