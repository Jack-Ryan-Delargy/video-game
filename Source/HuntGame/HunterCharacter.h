#pragma once
#include "HuntCharacter.h"
#include "WildRig.h"
#include "HuntArms.h"
#include "HunterCharacter.generated.h"

enum class EHuntItem : uint8;
enum class EZone : uint8;

UCLASS()
class AHunterCharacter : public AHuntCharacter
{
	GENERATED_BODY()
public:
	AHunterCharacter(const FObjectInitializer& Init);
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
	virtual float SpeedFor(bool bSprint, bool bSneak) const override { return (bSneak ? 190.f : Carried ? 370.f : bSprint ? 690.f : 440.f) * Wading() * (IsWoozy() ? .55f : 1.f); }
	/** Deep water slows people down a lot. */
	float Wading() const;
	virtual void Landed(const FHitResult& Hit) override;
	virtual bool IsFrozen() const override;
	virtual AHuntCharacter* FindInteractTarget() const override;
	virtual float InteractSeconds() const override { return CanFixPot() ? 7.f : 1.2f; }
	/** Beside a broken pot, with nothing else to do here. */
	bool CanFixPot() const;
	virtual bool CanWorkHere() const override { return CanFixPot(); }
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual void FinishInteract(AHuntCharacter* Target) override;

	void Fire();
	/** 0 just after a shot, 1 when the next dart is ready. */
	float ReloadFraction() const;
	void PlaceTrap();
	// ---- Bought guns
	UPROPERTY(Replicated) EGun InHand = EGun::Rifle;
	UPROPERTY(Replicated) int32 Nets = 0;
	UPROPERTY(Replicated) int32 Rockets = 0;
	UPROPERTY(Replicated) int32 Sticks = 0;
	static constexpr int32 MostSticks = 3, NetShots = 3;
	int32 ShotsOf(EGun Which) const { return Which == EGun::Net ? Nets : Which == EGun::Rocket ? Rockets : Which == EGun::Dynamite ? Sticks : int32(bArmed); }
	/** The next one with something left in it. */
	void SwapGun();
	/** Host: takes something out of the shop into the hand. */
	void Arm(EGun Which, int32 Shots);
	/** Host, for computer players and tests too. */
	void ShootArms(const FVector& From, const FVector& Way, EGun Which);
	/** A wizard's Q: a jump of up to 10 m through anything. Traps counts how many are ready. */
	static constexpr int32 FreeBlinks = 2;
	static constexpr float BlinkSeconds = 9.f, BlinkFar = 1000.f;
	/** A wizard's R: turns lava into rock. */
	void CastFreeze();
	/** Where the spell would land, if there is lava in sight there. */
	bool FreezeSpot(FVector& Where) const;
	float FreezeFraction() const { return FMath::Clamp(1.f - (FreezeReady - ServerNow()) / SpecialSeconds(), 0.f, 1.f); }
	static float SpecialSeconds();
	/** In the groundhogs' hill, R hammers planks over a hole instead. The hole within reach, or -1. */
	int32 PlugSpot() const;
	static constexpr float PlugRest = 22.f;
	/** In the groundhogs' hill, G throws a smoke bomb into a small tunnel. */
	void ThrowSmoke();
	/** Is the hunter aiming at a small tunnel? Then this is where the bomb lands. */
	bool SmokeSpot(FVector& Where) const;
	float SmokeFraction() const;
	void SmokeAt(const FVector& Where) { ServerSmoke(Where); }
	UPROPERTY(Replicated) float SmokeReady = 0.f;
	static constexpr float SmokeFar = 1500.f;
	UPROPERTY(Replicated) float FreezeReady = 0.f;
	static constexpr float FreezeSeconds = 35.f, FreezeFar = 3000.f;
	/** Fell into lava: flies through the air with its robes on fire. */
	/** In the jaws, hands or claws of a beast. Tapping Space shakes loose. */
	UPROPERTY(Replicated) TObjectPtr<class AAnimalCharacter> HeldBy;
	UPROPERTY(Replicated) float Shake = 0.f;
	virtual void Jump() override;
	UFUNCTION(Server, Reliable) void ServerShake();
	/** Every PC works out the place by itself. */
	void MoveHeld();
	/** Host: thrown by this beast, and not back on the ground yet. */
	TWeakObjectPtr<class AAnimalCharacter> FlungBy;
	bool IsBurning() const { return ServerNow() < BurnUntil; }
	UPROPERTY(Replicated) float BurnUntil = 0.f;
	static constexpr float BurnSeconds = 4.5f;
	float LavaAgainAt = 0.f;
	bool PickUp(EHuntItem Item);
	/** Hit by an animal's dart: the world swims and the legs will not behave. */
	bool IsWoozy() const { return ServerNow() < WoozyUntil; }
	UPROPERTY(Replicated) float WoozyUntil = 0.f;
	static constexpr float WoozySeconds = 6.f;
	bool IsDazed() const { return ServerNow() < DazedUntil; }
	/** Server: shoved by a deer. Restarts the reload on every PC. */
	UFUNCTION(NetMulticast, Reliable) void MulticastShoved();
	UPROPERTY(Replicated) bool bArmed = true;
	/** An animal on the way to the pot. Both hands are full. */
	UPROPERTY(Replicated) TObjectPtr<class AAnimalCharacter> Carried;
	UPROPERTY(Replicated) int32 Traps = 2;
	UPROPERTY(Replicated) float DazedUntil = 0.f;
	/** Dizzy from a slap with a fish. */
	UPROPERTY(Replicated) float SpinUntil = 0.f;
	/** Cannot see well until this time, for reasons best left alone. */
	UPROPERTY(Replicated) float SplatUntil = 0.f;
	static constexpr float SplatSeconds = 7.f;
	// Server only
	float SafeUntil = 0.f, ShovedAt = -100.f, Highest = -1e9f;
	TWeakObjectPtr<class AAnimalCharacter> ShovedBy;
	TMap<TWeakObjectPtr<AActor>, float> RecentHits;
	/** Hits of the last few seconds: when, and how hard. Enough of them and the hunter goes down. */
	TArray<FVector2D> Bruises;

	bool IsZoomed() const { return bZoom; }
	void SetZoom(bool bOn) { bZoom = bOn; }
	/** 1 just after a dart of ours hit an animal, fading to 0. */
	float HitMarker() const { return FMath::Clamp(1.f - (GetWorld()->GetTimeSeconds() - LastHit) / .45f, 0.f, 1.f); }
	/** 1 just after a headshot, fading to 0. */
	float HeadMarker() const { return FMath::Clamp(1.f - (GetWorld()->GetTimeSeconds() - LastHead) / 1.4f, 0.f, 1.f); }
	UFUNCTION(Client, Unreliable) void ClientHit(bool bHead);
	/** Does this stretch of a flight touch the hunter? Along is how far down the stretch, 0 to 1. */
	bool DartTouches(const FVector& From, const FVector& To, float& Along) const;
	static constexpr float ReloadSeconds = 2.6f;
	/** Fast hands, bought with coins. */
	bool IsQuick() const { return ServerNow() < QuickUntil; }
	UPROPERTY(Replicated) float QuickUntil = 0.f;
	static constexpr float QuickSeconds = 40.f;
	static constexpr int32 MostTraps = 5;
	static constexpr float DartSpeed = 15000.f;

protected:
	virtual void OnFootstep(float Speed) override;
	virtual int32 StepCount() const override { return FMath::FloorToInt(Gait.Stride / PI); }
	virtual float SprintSeconds() const override { return 12.f; }
	UFUNCTION(Server, Reliable) void ServerFire(FVector_NetQuantize From, FVector_NetQuantizeNormal Direction);
	UFUNCTION(Server, Reliable) void ServerArms(FVector_NetQuantize From, FVector_NetQuantizeNormal Direction, EGun Which);
	UFUNCTION(Server, Reliable) void ServerSwap(EGun Which);
	UFUNCTION(NetMulticast, Unreliable) void MulticastArms(EGun Which);
	EGun Shown = EGun::Rifle;
	float ArmsAt = -10.f;
	UFUNCTION(NetMulticast, Unreliable) void MulticastFired();
	UFUNCTION(Server, Reliable) void ServerPlaceTrap();
	UFUNCTION(Server, Reliable) void ServerFreeze(FVector_NetQuantize Where);
	UFUNCTION(Server, Reliable) void ServerPlug();
	UFUNCTION(Server, Reliable) void ServerSmoke(FVector_NetQuantize Where);
	UPROPERTY() TObjectPtr<class USpotLightComponent> Headlamp;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Flames;
	UFUNCTION(Server, Reliable) void ServerBlink(float Yaw);
	UFUNCTION(NetMulticast, Unreliable) void MulticastBlink(FVector_NetQuantize From);
	float NextBlink = 0.f, SparkUntil = 0.f;
	UFUNCTION(NetMulticast, Unreliable) void MulticastPickedUp();
	void ShotEffects();
	void ZoomOn() { bZoom = true; }
	void ZoomOff() { bZoom = false; }

	bool bZoom = false, bWasHeld = false;
	float LastShake = 0.f;
	float LastShot = -100.f;
	float LastHit = -100.f, LastHead = -100.f;
	float Kick = 0.f;
	float FallBlend = 0.f, WoozyBlend = 0.f, AirBlend = 0.f, HipYaw = 0.f, FootLift[2] = {0.f, 0.f};
	FGait Gait;
	UPROPERTY() TObjectPtr<USceneComponent> Rig;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Stars;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mess;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Torso;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Arms;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> HeldRifle;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> ViewRifle;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Thigh[2];
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Shin[2];
};

/**
 * A tranquilizer dart. It flies dead straight from the middle of the shooter's view, so it lands where the crosshair points.
 * It is as thin as a line against scenery, and is tested against the visible body of a deer.
 */
UCLASS()
class ADart : public AActor
{
	GENERATED_BODY()
public:
	ADart();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	/** Fired by an animal: slower, bounces off everything, and hits whoever is in the way. */
	UPROPERTY(Replicated) bool bWild = false;
	static constexpr int32 MaxBounces = 4;
private:
	void Struck(AHuntCharacter* Who, EZone Zone);
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Visual;
	int32 Bounces = 0;
	float Age = 0.f;
	bool bLanded = false;
};
