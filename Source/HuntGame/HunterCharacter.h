#pragma once
#include "HuntCharacter.h"
#include "HunterCharacter.generated.h"

enum class EHuntItem : uint8;

UCLASS()
class AHunterCharacter : public AHuntCharacter
{
	GENERATED_BODY()
public:
	AHunterCharacter(const FObjectInitializer& Init);
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
	virtual float SpeedFor(bool bSprint, bool bSneak) const override { return bSneak ? 190.f : bSprint ? 690.f : 440.f; }
	virtual bool IsFrozen() const override;
	virtual AHuntCharacter* FindInteractTarget() const override;
	virtual float InteractSeconds() const override { return 1.2f; }
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual void FinishInteract(AHuntCharacter* Target) override;

	void Fire();
	/** 0 just after a shot, 1 when the next dart is ready. */
	float ReloadFraction() const;
	void PlaceTrap();
	bool PickUp(EHuntItem Item);
	bool IsDazed() const { return ServerNow() < DazedUntil; }
	/** Server: shoved by a deer. Restarts the reload on every PC. */
	UFUNCTION(NetMulticast, Reliable) void MulticastShoved();
	UPROPERTY(Replicated) bool bArmed = true;
	UPROPERTY(Replicated) int32 Traps = 2;
	UPROPERTY(Replicated) float DazedUntil = 0.f;
	// Server only
	float SafeUntil = 0.f;
	TMap<TWeakObjectPtr<AActor>, float> RecentHits;

	bool IsZoomed() const { return bZoom; }
	static constexpr float ReloadSeconds = 2.6f;
	static constexpr float DartSpeed = 8500.f;

protected:
	virtual void OnFootstep(float Speed) override;
	virtual float SprintSeconds() const override { return 7.f; }
	UFUNCTION(Server, Reliable) void ServerFire(FVector_NetQuantize From, FVector_NetQuantizeNormal Direction);
	UFUNCTION(NetMulticast, Unreliable) void MulticastFired();
	UFUNCTION(Server, Reliable) void ServerPlaceTrap();
	UFUNCTION(NetMulticast, Unreliable) void MulticastPickedUp();
	void ShotEffects();
	void ZoomOn() { bZoom = true; }
	void ZoomOff() { bZoom = false; }

	bool bZoom = false;
	float LastShot = -100.f;
	float Kick = 0.f;
	float FallBlend = 0.f;
	UPROPERTY() TObjectPtr<USceneComponent> Rig;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Stars;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Torso;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Arms;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> HeldRifle;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> ViewRifle;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Thigh[2];
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Shin[2];
};

/** A tranquilizer dart in flight. */
UCLASS()
class ADart : public AActor
{
	GENERATED_BODY()
public:
	ADart();
	virtual void BeginPlay() override;
private:
	UFUNCTION() void OnHit(UPrimitiveComponent* Self, AActor* Other, UPrimitiveComponent* OtherComp, FVector Impulse, const FHitResult& Hit);
	UPROPERTY() TObjectPtr<class USphereComponent> Ball;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Visual;
	UPROPERTY() TObjectPtr<class UProjectileMovementComponent> Flight;
	bool bLanded = false;
};
