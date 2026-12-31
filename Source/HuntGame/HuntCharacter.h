#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HuntFeel.h"
#include "HuntCharacter.generated.h"

class UCameraComponent;
class UStaticMeshComponent;

/** Movement with sprinting that is predicted on the player's own PC, so it feels instant online. */
UCLASS()
class UHuntMovement : public UCharacterMovementComponent
{
	GENERATED_BODY()
public:
	bool bWantsSprint = false;
	/** A dragon with its wings spread. */
	bool bWantsGlide = false;
	static constexpr float GlideFall = 150.f, GlideSpeed = 1080.f;
	virtual FVector NewFallVelocity(const FVector& Before, const FVector& Gravity, float Dt) const override;
	virtual float GetMaxSpeed() const override;
	virtual bool DoJump(bool bReplayingMoves, float DeltaTime) override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
};

/** What hunters and animals share: input, stamina, footsteps and holding E. */
UCLASS(Abstract)
class AHuntCharacter : public ACharacter
{
	GENERATED_BODY()
public:
	AHuntCharacter(const FObjectInitializer& Init);
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual float SpeedFor(bool bSprint, bool bSneak) const { return 400.f; }
	virtual float LeapBoost() const { return 0.f; }
	virtual bool IsFrozen() const;

	/** What holding E would act on right now, or null. Works on every PC. */
	virtual AHuntCharacter* FindInteractTarget() const { return nullptr; }
	/** Something to work on that is nobody: a broken pot. */
	virtual bool CanWorkHere() const { return false; }
	virtual float InteractSeconds() const { return 1.f; }
	virtual void FinishInteract(AHuntCharacter* Target) {}
	void SetInteracting(bool bHeld);

	void SetSprint(bool bOn);
	UHuntMovement* HuntMove() const { return CastChecked<UHuntMovement>(GetCharacterMovement()); }
	float ServerNow() const;
	FString PlayerLabel() const;

	UPROPERTY(Replicated) float InteractProgress = 0.f;
	/** Every PC: this one was hit. By gets a mark on the crosshair, and whoever was hit feels it. */
	UFUNCTION(NetMulticast, Unreliable) void MulticastHit(EBlow Blow, FVector_NetQuantize Where, FVector_NetQuantizeNormal Way, AHuntCharacter* By);
	/** 1 just after something of ours hit somebody, fading to 0. */
	float LandedMarker() const { return FMath::Clamp(1.f - (GetWorld()->GetTimeSeconds() - LandedAt) / .4f, 0.f, 1.f); }
	bool bLandedHard = false;
	float Stamina = 1.f;
	bool bExhausted = false;

protected:
	virtual bool CanJumpInternal_Implementation() const override;
	virtual void OnJumped_Implementation() override;
	virtual void OnFootstep(float Speed) {}
	/** Counts up each time a foot lands. */
	virtual int32 StepCount() const { return 0; }
	virtual float SprintSeconds() const { return 5.f; }
	UStaticMeshComponent* AddPart(FName Name, USceneComponent* Parent, const FVector& Where);
	void LoadParts();
	UFUNCTION() void OnRep_Look() { LoadParts(); }
	UPROPERTY(ReplicatedUsing = OnRep_Look) uint8 Dress = 0;
public:
	/** Host, or a stand in the menu: which outfit or fur it wears. */
	void SetLook(int32 Index) { Dress = uint8(Index); LoadParts(); }
	int32 LookNow() const { return Dress; }
protected:

	UFUNCTION(Server, Reliable) void ServerSetInteracting(bool bHeld);
	void MoveForward(float V);
	void MoveRight(float V);
	void Turn(float V);
	void Look(float V);
	void SprintOn() { bSprintHeld = true; }
	void SprintOff() { bSprintHeld = false; }
	virtual void SneakOn() { Crouch(); }
	void SneakOff() { UnCrouch(); }
	virtual void InteractOn() { SetInteracting(true); }
	virtual void InteractOff() { SetInteracting(false); }

	/** Rubber: how much wider and lower a body is after a hit, and the way it tips. */
	FVector Squash() const;
	FQuat Flinch() const;
	float BlowAt = -10.f, BlowMuch = 0.f, LandedAt = -10.f;
	FVector BlowWay = FVector::ZeroVector;

	bool bSprintHeld = false;
	bool bInteracting = false;
	float LookScale = 1.f;
	int32 LastStep = 0;
	FVector LastSpot = FVector::ZeroVector;

	/** Mesh name for each visual part, filled in by the constructor. */
	TArray<TPair<UStaticMeshComponent*, FName>> Parts;
};
