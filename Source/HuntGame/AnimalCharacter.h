#pragma once
#include "HuntCharacter.h"
#include "WildRig.h"
#include "AnimalCharacter.generated.h"

UENUM()
enum class EAnimalState : uint8 { Free, Asleep, Caged, Carried, Cooking };

/** What Q does. A deer has one of the first two, which its player picks; every other animal has its own. */
UENUM()
enum class ETrick : uint8 { Bush, Bounce, DropKick, Ram, Fish, Poop, Breath, Dig, Charge, Roar, Snowball, Drag, Hurl, Snatch, Tunnel };

/** The ways an animal can hit a hunter. */
enum class EHit : uint8 { Shove, Above, DropKick, Ram, Fish, PopUp, Beast };

/** Any playable animal. This class on its own is the deer; the other animals are at the end of this file. */

UCLASS()
class AAnimalCharacter : public AHuntCharacter
{
	GENERATED_BODY()
public:
	AAnimalCharacter(const FObjectInitializer& Init) : AAnimalCharacter(Init, EWild::Forest) {}
	AAnimalCharacter(const FObjectInitializer& Init, EWild InKind);
	EWild Kind = EWild::Forest;
	const FSpecies& Species() const { return WildRig::Species(Kind); }
	// ---- The beast of a map: one player of the animal team for a while
	UFUNCTION(NetMulticast, Unreliable) void MulticastSound(FName Sound, float Radius);
	UFUNCTION(NetMulticast, Reliable) void MulticastVoice(float Pitch);
	bool IsBeast() const { return IsBeastKind(Kind); }
	/** It turns back into its old self at this time. */
	UPROPERTY(Replicated) float BeastEnds = 0.f;
	static constexpr float BeastSeconds = 45.f;
	/** How many more darts it takes, and how many it took at the start. */
	UPROPERTY(Replicated) int32 DartsLeft = 5;
	UPROPERTY(Replicated) int32 DartsAll = 5;
	UPROPERTY(Replicated) float ChargeUntil = 0.f;
	bool IsCharging() const { return State == EAnimalState::Free && ServerNow() < ChargeUntil; }
	/** A hunter in its jaws, hands or claws. */
	UPROPERTY(Replicated) TObjectPtr<class AHunterCharacter> Prey;
	UPROPERTY(Replicated) float PreyUntil = 0.f;
	/** Where that hunter is. */
	FVector PreySpot() const;
	/** Host: takes hold of a hunter, or lets go. */
	void Grab(class AHunterCharacter* Hunter);
	void DropPrey(const FVector& Velocity);
	bool bSmashed = false;
	float GrabUntil = 0.f, NextGrowl = 0.f;
	/** The lion's second move, on E. */
	void Pounce();
	/** For computer players: beats its wings. */
	void GlideHeld(bool bOn) { bWings = bOn; }
	/** The phoenix stays up for this long. */
	static constexpr float FlySeconds = 5.f;
	FName Voice() const;
	/** The animal that lives on a map. */
	static UClass* ClassFor(EWild Kind);
	virtual FVector GetPawnViewLocation() const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float SpeedFor(bool bSprint, bool bSneak) const override;
	virtual float LeapBoost() const override { return IsHurt() || bBush || IsDressed() ? 0.f : Species().Leap; }
	virtual bool IsFrozen() const override { return State != EAnimalState::Free || bInTree || IsTangled() || IsInHole() || Super::IsFrozen(); }
	virtual void Jump() override;
	virtual void StopJumping() override { bWings = false; Super::StopJumping(); }
	/** A dragon can stay up for this long after each leap, while its player holds Space. */
	static constexpr float GlideSeconds = 2.4f;
	float GlideLeft = GlideSeconds;
	/** After a glide its wings need a rest: longer after a longer flight. */
	static constexpr float WingsRestLeast = 4.f, WingsRestMost = 12.f;
	float WingsReady = 0.f, WingsRest = 1.f;
	bool bGlided = false;
	float WingsWait() const { return FMath::Max(0.f, WingsReady - GetWorld()->GetTimeSeconds()); }
	bool bWings = false;
	/** Awake, not tangled, and the round is on. Also true up in a tree. */
	bool CanAct() const { return State == EAnimalState::Free && !IsTangled() && !IsInHole() && !AHuntCharacter::IsFrozen(); }
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
	virtual AHuntCharacter* FindInteractTarget() const override;
	virtual float InteractSeconds() const override { return 3.f * PinsNeeded(); }   // computer players only; people pick the lock
	virtual void FinishInteract(AHuntCharacter* Target) override;
	/** For test pictures: stays in this pose. */
	void HoldPose(const FGait& G) { Gait = G; bHeld = true; }
	bool IsSlowed() const { return ServerNow() < SlowUntil; }
	/** A dart in the foot: no running, climbing or leaping for a while. */
	bool IsLimping() const { return ServerNow() < LimpUntil; }
	bool IsHurt() const { return IsSlowed() || IsLimping(); }
	/** Caught: in a cage, on a hunter's shoulders or in the pot. */
	bool IsHeld() const { return State >= EAnimalState::Caged; }
	/** On the shoulders of a hunter, or in the pot. */
	bool IsLifted() const { return State == EAnimalState::Carried || State == EAnimalState::Cooking; }
	UPROPERTY(Replicated) TObjectPtr<class AHunterCharacter> Carrier;
	/** The soup is ready at this time. */
	UPROPERTY(Replicated) float CookedAt = 0.f;
	UPROPERTY(Replicated) float LimpUntil = 0.f;
	static constexpr float LimpSeconds = 12.f;

	// ---- Bought with coins
	bool IsBoosted() const { return ServerNow() < BoostUntil; }
	UPROPERTY(Replicated) float BoostUntil = 0.f;
	static constexpr float BoostSeconds = 5.f;
	/** The next lock needs only one pin. */
	UPROPERTY(Replicated) bool bMasterKey = false;
	int32 PinsNeeded() const;
	/** Not a player: a copy that runs away to fool the hunters. */
	UPROPERTY(Replicated) bool bDecoy = false;
	float DecoyYaw = 0.f;
	/** Host: a hunter's whistle makes it yelp. Hunters see where for a moment. */
	void Yelp();
	UPROPERTY(Replicated) float YelpUntil = 0.f;
	UPROPERTY(Replicated) FVector_NetQuantize YelpAt;
	static constexpr float YelpSeconds = 3.f;

	virtual void InteractOn() override;
	/** A part of the hunters' truck, on the way to it. */
	UPROPERTY(Replicated) TObjectPtr<class AEscapePart> Loot;
	/** One that lies here for the taking, or null. */
	class AEscapePart* LootHere() const;
	/** Host: takes the part that lies here, or puts down its own. */
	void TakeLoot();
	/** Does this stretch of a dart's flight touch the body as drawn? Along is how far down the stretch, 0 to 1. */
	bool DartTouches(const FVector& From, const FVector& To, float& Along, EZone* Zone = nullptr) const;

	// ---- Quick shove (the deer's headbutt)
	void Headbutt();
	float ButtFraction() const { return FMath::Clamp(1.f - (NextButt - GetWorld()->GetTimeSeconds()) / 1.6f, 0.f, 1.f); }
	bool CanHeadbutt() const { return !IsFrozen() && !IsDressed() && !Gun && !IsDigging() && GetWorld()->GetTimeSeconds() > NextButt; }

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

	/** A monkey in a tree: the next tree to swing to, near where the player looks. */
	static constexpr int32 MaxSwings = 3;   // then its arms are tired and it drops
	bool FindSwing(float Yaw, FVector& Next) const;
	bool CanSwing() const;
	UPROPERTY(Replicated) bool bSwinging = false;
	UPROPERTY(Replicated) int32 Swings = 0;
	/** Tired arms: no climbing before this. */
	UPROPERTY(Replicated) float ClimbAgainAt = 0.f;
	UPROPERTY(Replicated) float ClimbSeconds = .9f;

	// ---- Water (otters)
	float WaterDepth() const;
	bool IsSwimming() const { return (Kind == EWild::Swamp || Kind == EWild::Gator) && WaterDepth() > 45.f; }
	/** Under water: nobody can see it, but a dart still hits it. Its bubbles give it away. */
	bool IsDiving() const { return bIsCrouched && State == EAnimalState::Free && !IsTangled() && IsSwimming(); }

	// ---- Silly tricks
	void DoTrick();
	float TrickFraction() const { return FMath::Clamp(1.f - (TrickReady - ServerNow()) / TrickSeconds(), 0.f, 1.f); }
	float TrickSeconds() const;
	UPROPERTY(Replicated) ETrick Trick = ETrick::Bush;
	UPROPERTY(Replicated) bool bBush = false;
	/** Now and then a deer pulls out the wrong costume: a hunter's. It is slow, wobbly and stuck on for a while. */
	bool IsDressed() const { return ServerNow() < DressedUntil; }
	UPROPERTY(Replicated) float DressedUntil = 0.f;
	static constexpr float DressedSeconds = 6.f;
	UPROPERTY(Replicated) float TrickReady = 0.f;

	// ---- Groundhogs
	/** Under the ground, with only a heap of moving dirt to see. It slips under hunters and through walls of loose dirt. */
	bool IsDigging() const { return State == EAnimalState::Free && ServerNow() < DigUntil; }
	UPROPERTY(Replicated) float DigUntil = 0.f;
	static constexpr float DigSeconds = 3.6f;
	/** On the way through a hole. */
	bool IsInHole() const { return ServerNow() < HoleUntil; }
	UPROPERTY(Replicated) float HoleUntil = 0.f;
	UPROPERTY(Replicated) float HoleReady = 0.f;
	static constexpr float HoleSeconds = .9f, HoleRest = 7.f;
	/** The hole it could dive into now, or -1. Plugged ones count too, so that its player can be told. */
	int32 HoleHere() const;
	/** Host: dives in. */
	void EnterHole();
	/** Smoke in a small tunnel: at 1 it cannot stand it any longer, and tumbles out dizzy. */
	UPROPERTY(Replicated) float Cough = 0.f;
	static constexpr float CoughSeconds = 4.f, DizzySeconds = 2.5f;
	bool IsDizzy() const { return ServerNow() < DizzyUntil; }
	UPROPERTY(Replicated) float DizzyUntil = 0.f;
	float NextCough = 0.f;
	/** Host: out of the ground with a leap. */
	void PopUp();

	// ---- A stolen dart gun: one wild shot, then all that is left is to throw it
	/** 0 is none, 1 is empty, 2 is loaded. */
	UPROPERTY(Replicated) int32 Gun = 0;
	bool CanUseGun() const { return Gun > 0 && CanAct() && !IsDiving() && GetWorld()->GetTimeSeconds() > NextGun; }
	/** Host: takes a gun off the ground. */
	bool StealGun();
	/** Host: lets go of it, for a hunter to find. */
	void DropGun();
	void TestThrow(const FVector& Aim);   // -HuntThrow
	/** Where the barrel points: roughly where the player looks, but hooves are not made for this. */
	FRotator GunAim() const;
	virtual void Destroyed() override;
	static constexpr float GunSeconds = 10.f;
	UPROPERTY(Replicated) float GunSlipsAt = 0.f;

	// ---- Taunt
	void Taunt();
	bool IsTaunting() const { return GetWorld()->GetTimeSeconds() < TauntEnds; }
	float TauntFraction() const { return FMath::Clamp(1.f - (NextTaunt - GetWorld()->GetTimeSeconds()) / 4.f, 0.f, 1.f); }

	// ---- Net trap
	bool IsTangled() const { return ServerNow() < TangledUntil; }
	UPROPERTY(Replicated) float TangledUntil = 0.f;

	// ---- Lava (dragons)
	/** 0 is cool. At 1 it shoots out of the lava with its tail on fire. */
	UPROPERTY(Replicated) float Heat = 0.f;
	static constexpr float HeatSeconds = 10.f, CoolSeconds = 9.f, HotSeconds = 15.f;
	bool IsInLava() const;
	/** Too hot: it leaves glowing prints. */
	bool IsHot() const { return ServerNow() < HotUntil; }
	UPROPERTY(Replicated) float HotUntil = 0.f;
	/** Stuck up to its neck in lava that a spell turned to rock. */
	UPROPERTY(Replicated) bool bStone = false;
	/** Host: starts or ends that. */
	void SetStone(bool bOn);

	// ---- Alone in the cage: press the keys in the right order to loosen a bolt. With friends around, only they can open it.
	UPROPERTY(Replicated) int32 Bolts = 0;
	static constexpr int32 BoltsAlone = 3;
	/** The only animal of a round gets one chance to break out by itself, until this time. */
	UPROPERTY(Replicated) float ChanceEnds = 0.f;
	static constexpr float ChanceSeconds = 25.f, MovesSeconds = 4.f;
	bool HasChance() const { return State == EAnimalState::Caged && ServerNow() < ChanceEnds; }
	bool CanLoosen() const;
	UFUNCTION(Server, Reliable) void ServerLoosen(bool bGood);
	/** 0 to 3: forward, back, left, right. */
	void PressMove(int32 Way);
	TArray<uint8> Moves;
	int32 MoveAt = 0;
	float MovesEnd = 0.f, MoveFlash = -10.f, NextMoves = 0.f;
	/** Host: darts and nets do nothing before this time. */
	float SafeUntil = 0.f, LastBolt = 0.f;
	/** Beside a pot that nobody sits in. */
	bool CanSabotage() const;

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
	void TickLoosen();
	void NewMoves();
	void AnimateIce(float Dt);
	UFUNCTION() void OnRep_InTree();
	UFUNCTION(Server, Reliable) void ServerHeadbutt(float Yaw);
	UFUNCTION(NetMulticast, Unreliable) void MulticastAct(bool bTrick);
	UFUNCTION(Server, Reliable) void ServerSwing(float Yaw);
	virtual void SneakOn() override;
	UFUNCTION(Server, Reliable) void ServerClimb();
	UFUNCTION(Server, Reliable) void ServerHole();
	UFUNCTION(Server, Reliable) void ServerLoot();
	FVector HoleOut = FVector::ZeroVector;
	bool bGoesUp = false, bWasDigging = false, bLeavesHole = false;
	float NextDirt = 0.f, SmallBlend = 0.f;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mound;
	UFUNCTION(Server, Reliable) void ServerLeaveTree(float Yaw);
	UFUNCTION(Server, Reliable) void ServerTrick(FVector_NetQuantizeNormal Aim);
	void Spring(const FVector& Forward);
	UFUNCTION(Server, Reliable) void ServerPounce(FVector_NetQuantizeNormal Aim);
	void BeastMove(const FVector& Aim);
	/** The jump forward that grabs somebody. On the host and on the player's own PC. */
	void Lunge(const FVector& Aim);
	void BeastRules(float Dt);
	void UseGun();
	void Recoil(const FRotator& Aim);
	UFUNCTION(Server, Reliable) void ServerUseGun(FVector_NetQuantizeNormal Aim);
	UFUNCTION(Server, Reliable) void ServerTaunt();
	UFUNCTION(NetMulticast, Unreliable) void MulticastTaunt();
	UFUNCTION(NetMulticast, Unreliable) void MulticastYelp();
	UFUNCTION(Server, Reliable) void ServerStruggle();
	UFUNCTION(Server, Reliable) void ServerPickDone();
	void LeapFrom(float Yaw);
	void ServerRules(float Dt);
	void MoveInTree();
	/** Hangs over a shoulder or sits in the pot. Every PC works out the place by itself. */
	void MoveLifted();
	bool bWasLifted = false;
	float NextBubble = 0.f;
	void Animate(float Dt);

	/** The rock holds a dragon without pushing it out. */
	void PassRocks();
	bool bPassing = false;
	float SinkDown = 0.f;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Flames;
	float NextButt = 0.f, HitUntil = 0.f, ButtBlend = 0.f, TrickBlend = 0.f, PickStart = 0.f, NextRustle = 0.f;
	EHit HitKind = EHit::Shove;
	/** Host: the way the hit goes, and where the animal was a frame ago. */
	float HitYaw = 0.f;
	FVector HitFrom = FVector::ZeroVector;
	/** Is this hunter in a box around the animal? X is ahead (Min.X behind), measured from its middle to the hunter's middle. */
	bool InBox(const class AHunterCharacter* Hunter, const FBox& Box, float Yaw) const;
	/** Host: a sleeping body does not stay on top of rocks or in the lava. */
	void RollOff();
	float NextRoll = 0.f;
	int32 Rolls = 0;
	float NextGun = 0.f, GunUntil = 0.f, NextTaunt = 0.f, TauntEnds = 0.f, GunKick = 0.f;
	FRotator Lie = FRotator::ZeroRotator;   // how the body lies on the slope
	UPROPERTY() TObjectPtr<UStaticMeshComponent> HeldGun;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Vest;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Hat;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BushCostume;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Bubbles;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> NetWrap;
	/** A block of ice around the whole body, and the steam that comes off it. */
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Ice;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Steam;
	struct FSteam { FVector At = FVector::ZeroVector, Go = FVector::ZeroVector; float Age = 9.f, Life = 1.f, Size = 1.f; };
	TArray<FSteam> Clouds;
	FVector IceSize = FVector::ZeroVector;
	float IceFrom = 0.f, IceUntil = 0.f, IceShake = 0.f, IceMelt = 0.f, NextSteam = 0.f;
	virtual void OnFootstep(float Speed) override;
	virtual void OnJumped_Implementation() override;
	virtual int32 StepCount() const override { return FMath::FloorToInt32(Gait.Stride / (Kind == EWild::Savanna ? 2.f * PI : PI)); }
	virtual float SprintSeconds() const override { return Species().SprintSeconds; }

	FGait Gait;
	bool bHeld = false;
	float SpeedBlend = 0.f, FloatUp = 0.f;
	UPROPERTY() TObjectPtr<class USpringArmComponent> Arm;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<USceneComponent> Rig;
	/** The body, in the order of WildRig::Bones. */
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Limbs;
	TArray<FTransform> Placed;
};

// Each is a class of its own because Unreal reads body sizes from the class.
UCLASS() class AKangaroo : public AAnimalCharacter { GENERATED_BODY() public: AKangaroo(const FObjectInitializer& I) : Super(I, EWild::Savanna) {} };
UCLASS() class AMountainGoat : public AAnimalCharacter { GENERATED_BODY() public: AMountainGoat(const FObjectInitializer& I) : Super(I, EWild::Mountain) {} };
UCLASS() class AOtter : public AAnimalCharacter { GENERATED_BODY() public: AOtter(const FObjectInitializer& I) : Super(I, EWild::Swamp) {} };
UCLASS() class AMonkey : public AAnimalCharacter { GENERATED_BODY() public: AMonkey(const FObjectInitializer& I) : Super(I, EWild::Jungle) {} };
UCLASS() class ADragon : public AAnimalCharacter { GENERATED_BODY() public: ADragon(const FObjectInitializer& I) : Super(I, EWild::Ruins) {} };
UCLASS() class AGroundhog : public AAnimalCharacter { GENERATED_BODY() public: AGroundhog(const FObjectInitializer& I) : Super(I, EWild::Burrow) {} };
UCLASS() class ABearBeast : public AAnimalCharacter { GENERATED_BODY() public: ABearBeast(const FObjectInitializer& I) : Super(I, EWild::Bear) {} };
UCLASS() class ALionBeast : public AAnimalCharacter { GENERATED_BODY() public: ALionBeast(const FObjectInitializer& I) : Super(I, EWild::Lion) {} };
UCLASS() class AYetiBeast : public AAnimalCharacter { GENERATED_BODY() public: AYetiBeast(const FObjectInitializer& I) : Super(I, EWild::Yeti) {} };
UCLASS() class AGatorBeast : public AAnimalCharacter { GENERATED_BODY() public: AGatorBeast(const FObjectInitializer& I) : Super(I, EWild::Gator) {} };
UCLASS() class AGorillaBeast : public AAnimalCharacter { GENERATED_BODY() public: AGorillaBeast(const FObjectInitializer& I) : Super(I, EWild::Gorilla) {} };
UCLASS() class APhoenixBeast : public AAnimalCharacter { GENERATED_BODY() public: APhoenixBeast(const FObjectInitializer& I) : Super(I, EWild::Phoenix) {} };
UCLASS() class ABadgerBeast : public AAnimalCharacter { GENERATED_BODY() public: ABadgerBeast(const FObjectInitializer& I) : Super(I, EWild::Badger) {} };
