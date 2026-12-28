#pragma once
#include "HuntCharacter.h"
#include "DeerCharacter.generated.h"

UENUM()
enum class EAnimalState : uint8 { Free, Asleep, Caged };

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
	virtual float LeapBoost() const override { return IsSlowed() ? 0.f : 260.f; }
	virtual bool IsFrozen() const override { return State != EAnimalState::Free || Super::IsFrozen(); }
	virtual AHuntCharacter* FindInteractTarget() const override;
	virtual float InteractSeconds() const override { return 4.f; }
	virtual void FinishInteract(AHuntCharacter* Target) override;
	bool IsSlowed() const { return ServerNow() < SlowUntil; }

	UPROPERTY(Replicated) EAnimalState State = EAnimalState::Free;
	UPROPERTY(Replicated) float SlowUntil = 0.f;
	UPROPERTY(Replicated) float WakeAt = 0.f;
	/** Server only: a second dart before this time puts the deer to sleep. */
	float SecondDartUntil = 0.f;
	int32 CageIndex = 0;

protected:
	virtual void OnFootstep(float Speed) override;
	virtual void OnJumped_Implementation() override;
	virtual float StrideLength() const override { return 125.f; }
	virtual float SprintSeconds() const override { return 5.f; }

	float CrouchBlend = 0.f, SleepBlend = 0.f, SpeedBlend = 0.f, AirBlend = 0.f, EarTimer = 0.f;
	UPROPERTY() TObjectPtr<class UBoxComponent> HitBox;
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
