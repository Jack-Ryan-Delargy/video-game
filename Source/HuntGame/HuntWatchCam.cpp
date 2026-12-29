#include "HuntWatchCam.h"
#include "AnimalCharacter.h"
#include "WildBurrow.h"
#include "Camera/CameraTypes.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

AWatchCam::AWatchCam()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	SetCanBeDamaged(false);
}

void AWatchCam::CalcCamera(float Dt, FMinimalViewInfo& Out)
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const FRotator Look = PC ? PC->GetControlRotation() : FRotator::ZeroRotator;
	if (const AActor* Who = Subject.Get())
	{
		const AAnimalCharacter* Animal = Cast<AAnimalCharacter>(Who);
		const bool bLow = Animal && Animal->Kind == EWild::Burrow && Burrow::IsSmall(Who->GetActorLocation());   // a low ceiling
		const FVector Goal = Who->GetActorLocation() + FVector(0, 0, bLow ? 36.f : Animal ? Animal->Species().CameraUp : 75.f);
		if (bJump || FVector::Dist(Goal, Middle) > 1500.f) Middle = Goal;
		Middle = FMath::VInterpTo(Middle, Goal, Dt, 14.f);
		// Closer when a wall is in the way, and back out gently.
		const float Want = bLow ? 235.f : Animal ? 430.f : 380.f;
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(WatchCam), false, Who);
		const bool bBlocked = GetWorld()->SweepSingleByChannel(Hit, Middle, Middle - Look.Vector() * Want, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(12.f), Q);
		const float Room = bBlocked ? FMath::Max(40.f, Hit.Distance) : Want;
		Far = bJump || Room < Far ? Room : FMath::FInterpTo(Far, Room, Dt, 6.f);
		bJump = false;
	}
	Out.Location = Middle - Look.Vector() * Far;
	Out.Rotation = Look;
	Out.FOV = 90.f;
}
