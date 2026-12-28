#pragma once
#include "HuntCharacter.h"
#include "DeerCharacter.generated.h"

UENUM()
enum class EAnimalState : uint8 { Free, Asleep, Caged };

/** Each deer gets one of these at random every round. */
UENUM()
enum class EDeerTrick : uint8 { Bush, Bounce, Decoy };

UCLASS()
class ADeerCharacter : public AHuntCharacter
{
	GENERATED_BODY()
public:
	ADeerCharacter(const FObjectInitializer& Init);
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float SpeedFor(bool bSprint, bool bSneak) const override;
	virtual float LeapBoost() const override { return IsSlowed() || bBush ? 0.f : 260.f; }
	virtual bool IsFrozen() const override { return State != EAnimalState::Free || bInTree || IsTangled() || Super::IsFrozen(); }
	virtual void Jump() override;
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
	virtual AHuntCharacter* FindInteractTarget() const override;
	virtual float InteractSeconds() const override { return 9.f; }   // computer players only; people pick the lock
	virtual void FinishInteract(AHuntCharacter* Target) override;
	bool IsSlowed() const { return ServerNow() < SlowUntil; }

	virtual void InteractOn() override;
	/** Does this stretch of a dart's flight touch the body as drawn? Along is how far down the stretch, 0 to 1. */
	bool DartTouches(const FVector& From, const FVector& To, float& Along) const;

	// ---- Headbutt
	void Headbutt();
	float ButtFraction() const { return FMath::Clamp(1.f - (NextButt - GetWorld()->GetTimeSeconds()) / 1.6f, 0.f, 1.f); }
	bool CanHeadbutt() const { return !IsFrozen() && !bDecoy && GetWorld()->GetTimeSeconds() > NextButt; }

	// ---- Trees
	/** True if there is a tree here to climb. */
	bool CanClimb() const;
	void Climb();
	void LeaveTree(const FVector& Velocity);
	UPROPERTY(ReplicatedUsing = OnRep_InTree) bool bInTree = false;
	UPROPERTY(Replicated) FVector_NetQuantize ClimbFrom;
	UPROPERTY(Replicated) FVector_NetQuantize Perch;
	UPROPERTY(Replicated) float ClimbStart = 0.f;
	/** Server: jumped out of a tree and has not landed yet. */
	bool bPouncing = false;

	// ---- Silly tricks
	void DoTrick();
	float TrickFraction() const { return FMath::Clamp(1.f - (TrickReady - ServerNow()) / TrickSeconds, 0.f, 1.f); }
	static constexpr float TrickSeconds = 16.f;
	UPROPERTY(Replicated) EDeerTrick Trick = EDeerTrick::Bush;
	UPROPERTY(Replicated) bool bBush = false;
	UPROPERTY(Replicated) bool bDecoy = false;
	UPROPERTY(Replicated) float TrickReady = 0.f;
	float DecoyYaw = 0.f;

	// ---- Net trap
	bool IsTangled() const { return ServerNow() < TangledUntil; }
	UPROPERTY(Replicated) float TangledUntil = 0.f;

	// ---- Lock picking (runs on the player's own PC, which tells the host about misses and success)
	static constexpr int32 Pins = 3;
	bool bPicking = false;
	int32 Pin = 0;
	float PickZone = .5f;
	float PickFlash = -10.f;   // when the last miss happened
	float PickMarker() const { return .5f - .5f * FMath::Cos((GetWorld()->GetTimeSeconds() - PickStart) * (2.6f + Pin * .9f)); }
	float PickWidth() const { return .24f - Pin * .05f; }
	/** Host: a noisy mistake. Computer players use this too. */
	UFUNCTION(Server, Reliable) void ServerPickMiss();

	UPROPERTY(Replicated) EAnimalState State = EAnimalState::Free;
	UPROPERTY(Replicated) float SlowUntil = 0.f;
	UPROPERTY(Replicated) float WakeAt = 0.f;
	/** Server only: a second dart before this time puts the deer to sleep. */
	float SecondDartUntil = 0.f;
	int32 CageIndex = 0;

protected:
	virtual void InteractOff() override {}
	virtual void Landed(const FHitResult& Hit) override;
	void NewPin();
	UFUNCTION() void OnRep_InTree();
	UFUNCTION(Server, Reliable) void ServerHeadbutt(float Yaw);
	UFUNCTION(NetMulticast, Unreliable) void MulticastSound(FName Sound, float Radius);
	UFUNCTION(NetMulticast, Unreliable) void MulticastButt();
	UFUNCTION(Server, Reliable) void ServerClimb();
	UFUNCTION(Server, Reliable) void ServerLeaveTree(float Yaw);
	UFUNCTION(Server, Reliable) void ServerTrick(float Yaw);
	UFUNCTION(Server, Reliable) void ServerStruggle();
	UFUNCTION(Server, Reliable) void ServerPickDone();
	void LeapFrom(float Yaw);
	void ServerRules(float Dt);

	float NextButt = 0.f, ButtUntil = 0.f, ButtBlend = 0.f, PickStart = 0.f, NextRustle = 0.f;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BushCostume;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> NetWrap;
	virtual void OnFootstep(float Speed) override;
	virtual void OnJumped_Implementation() override;
	virtual float StrideLength() const override { return 125.f; }
	virtual float SprintSeconds() const override { return 5.f; }

	float CrouchBlend = 0.f, SleepBlend = 0.f, SpeedBlend = 0.f, AirBlend = 0.f, EarTimer = 0.f;
	UPROPERTY() TObjectPtr<class USpringArmComponent> Arm;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<USceneComponent> Rig;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Neck;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Tail;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Thigh[4];
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Shin[4];
};
