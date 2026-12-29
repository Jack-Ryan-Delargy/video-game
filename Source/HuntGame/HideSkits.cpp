// The puppet shows themselves. The stage reaches from about X -540 to 540, and Y is the way to the audience.
#include "HideShow.h"
#include "WildWorld.h"

static constexpr float Right = 0.f, Front = 90.f, Left = 180.f;
/** From 0 to 1 between two moments: gently, evenly, and there and back again like a jump. */
static float Go(float T, float A, float B) { return FMath::SmoothStep(A, B, T); }
static float Run(float T, float A, float B) { return FMath::Clamp((T - A) / (B - A), 0.f, 1.f); }
static float Arc(float T, float A, float B) { const float U = Run(T, A, B); return 4.f * U * (1.f - U); }
static bool In(float T, float A, float B) { return T >= A && T < B; }
/** 1 at the moment of a hit, and quickly less. */
static float Hit(float T, float A, float Speed = 6.f) { return T < A ? 0.f : FMath::Exp(-(T - A) * Speed); }
static float Wobble(float T, float A, float Speed = 4.f) { return Hit(T, A, Speed) * FMath::Sin((T - A) * 30.f); }
static float Mix(float A, float B, float U) { return FMath::Lerp(A, B, U); }

const TArray<AHideShow::FSkit>& AHideShow::Skits()
{
	typedef AHideShow H;
	static const TArray<FSkit> All = {
		{0, TEXT("The New Guy"), 12.5f, &H::NewGuy}, {0, TEXT("Fruit Season"), 12.5f, &H::Apples}, {0, TEXT("A Very Good Mirror"), 12.f, &H::Mirror},
		{1, TEXT("Round One"), 12.f, &H::Boxing}, {1, TEXT("Taxi!"), 12.5f, &H::Taxi}, {1, TEXT("Leapfrog"), 12.f, &H::Leapfrog},
		{2, TEXT("Again! Again!"), 13.5f, &H::Again}, {2, TEXT("Snow Day"), 12.f, &H::Snowball}, {2, TEXT("Goats Eat Anything"), 12.5f, &H::Lunch},
		{3, TEXT("The Fish Duel"), 12.f, &H::Fish}, {3, TEXT("Gone Fishing"), 13.f, &H::Fishing}, {3, TEXT("The Swimming Team"), 12.5f, &H::Swimming},
		{4, TEXT("A Fair Trade"), 13.f, &H::Swap}, {4, TEXT("Good Reflexes"), 12.f, &H::Dodge}, {4, TEXT("Nothing Up There"), 12.5f, &H::Stack},
		{5, TEXT("Practice Makes Perfect"), 13.5f, &H::Practice}, {5, TEXT("Happy Birthday"), 12.5f, &H::Birthday}, {5, TEXT("Bless You"), 12.f, &H::Sneeze},
		{6, TEXT("Whack"), 13.f, &H::Whack}, {6, TEXT("A Good Harvest"), 12.5f, &H::Harvest}, {6, TEXT("Something Is Moving"), 12.f, &H::Surf},
		{-1, TEXT("Right Behind You"), 11.2f, &H::Tiptoe}, {-1, TEXT("Who Is Chasing Whom?"), 14.f, &H::Chase}, {-1, TEXT("Three Doors"), 14.f, &H::Doors}};
	return All;
}

static FName Call(EWild Kind)
{
	static const FName Names[] = {"S_TauntDeer", "S_TauntRoo", "S_TauntGoat", "S_TauntOtter", "S_TauntMonkey", "S_TauntDragon", "S_TauntHog", "S_RoarBear", "S_RoarLion", "S_RoarYeti", "S_RoarGator", "S_RoarGorilla", "S_RoarPhoenix", "S_RoarBadger"};
	return Names[int32(Kind)];
}

// ---- With any animal

/** A hunter tiptoes along with an animal dancing right behind. Whenever the hunter looks back, there is only a bush. */
void AHideShow::Tiptoe(float T)
{
	const EWild K = Local();
	const bool bLook = In(T, 3.f, 4.7f) || In(T, 7.f, 8.7f);
	const float Look = Go(T, 3.f, 3.2f) - Go(T, 4.5f, 4.7f) + Go(T, 7.f, 7.2f) - Go(T, 8.5f, 8.7f);
	const float X = -760.f + (T - FMath::Clamp(T - 3.f, 0.f, 1.7f) - FMath::Clamp(T - 7.f, 0.f, 1.7f)) * 195.f;
	FManPose M; M.At = FVector(X, 0, 0); M.Yaw = Look * 165.f; M.bSneak = true; M.Look = Look * FMath::Sin(T * 9.f) * 24.f;
	Man(0, M);
	if (!bLook)
	{
		FPetPose P; P.At = FVector(X - 215.f, 25, 0); P.Dance = FMath::Fmod(T, 3.6f) > 1.1f ? 1.f : 0.f; P.Upright = K == EWild::Forest ? 1.f - P.Dance : 0.f; P.bDressed = K == EWild::Forest;
		Pet(0, K, P);
	}
	else Prop(0, "Bush0", FVector(X - 215.f, 25, 38), FRotator::ZeroRotator, FVector(1.1f, 1.1f, 1.1f * (1.f + .3f * (Wobble(T, 3.f, 7.f) + Wobble(T, 7.f, 7.f)))));
	Cue(3.f, "S_Rustle"); Cue(7.f, "S_Rustle");
}

/** Hunter after animal, animals after hunter, everybody after everybody, and all of them away from the beast. */
void AHideShow::Chase(float T)
{
	const EWild K = Local(), Beast = BeastOf(K);
	auto Man1 = [&](int32 Id, float X, float Yaw, bool bScared) { FManPose M; M.At = FVector(X, Id * 45.f - 30.f, 0); M.Yaw = Yaw; M.Arms = bScared ? 70.f + 14.f * FMath::Sin(T * 22.f) : 0.f; M.bGun = !bScared; M.Lean = -8.f; Man(Id, M); };
	auto Pet1 = [&](int32 Id, float X, float Yaw) { FPetPose P; P.At = FVector(X, 40.f - Id * 45.f, 0); P.Yaw = Yaw; Pet(Id, K, P); };
	if (T < 3.8f) { const float X = Mix(-800, 1050, Run(T, .7f, 3.8f)); Pet1(0, X, Right); Man1(0, X - 250, Right, false); }
	else if (T < 6.9f) { const float X = Mix(800, -1250, Run(T, 3.9f, 6.9f)); Man1(0, X, Left, true); Pet1(0, X + 230, Left); Pet1(1, X + 420, Left); }
	else if (T < 9.9f) { const float X = Mix(-800, 1400, Run(T, 7.f, 9.9f)); Pet1(0, X, Right); Pet1(1, X - 170, Right); Man1(0, X - 380, Right, false); Man1(1, X - 520, Right, false); }
	else
	{
		const float X = Mix(800, -1500, Run(T, 10.f, 13.4f));
		Man1(0, X, Left, true); Pet1(0, X + 170, Left); Man1(1, X + 330, Left, true); Pet1(1, X + 480, Left);
		FPetPose P; P.At = FVector(X + 860, 0, 0); P.Yaw = Left; P.Size = FMath::Min(1.7f, WildRig::Species(Beast).Big); Pet(9, Beast, P);
	}
	Cue(3.9f, Call(K)); Cue(10.3f, Call(Beast));
}

/** In through one door, out through another. Nobody asks how. */
void AHideShow::Doors(float T)
{
	const EWild K = Local(), Beast = BeastOf(K);
	static const float Xs[] = {-340.f, 0.f, 340.f};
	struct FTrip { float At; int32 From, To, Who; };   // Who: 0 the animal, 1 the hunter, 2 the beast, 3 a second hunter
	static const FTrip Trips[] = {{1.1f, 0, 2, 0}, {1.9f, 0, 2, 1}, {3.9f, 1, 0, 0}, {4.6f, 2, 0, 1}, {6.4f, 1, 2, 1}, {7.1f, 1, 2, 0}, {8.9f, 2, 0, 1}, {9.4f, 2, 0, 3}, {9.9f, 2, 0, 2}};
	constexpr float Long = 1.55f;
	float Open[3] = {0, 0, 0};
	for (const FTrip& R : Trips)
	{
		const float U = (T - R.At) / Long;
		auto Swing = [&](int32 Door, float At) { Open[Door] = FMath::Max(Open[Door], FMath::Min(Go(T, At - .28f, At - .05f), 1.f - Go(T, At + .3f, At + .5f))); };
		Swing(R.From, R.At); Swing(R.To, R.At + Long);
		if (U <= 0.f || U >= 1.f) continue;
		const float Way = Xs[R.To] > Xs[R.From] ? Right : Left, Side = Way == Right ? -1.f : 1.f;
		const float Out = Go(U, 0.f, .24f), Back = Go(U, .76f, 1.f), X = Mix(Xs[R.From], Xs[R.To], Go(U, .1f, .9f)), Y = -330.f + 300.f * (Out - Back);
		const float Yaw = Way == Right ? 90.f - 90.f * Go(U, .1f, .3f) - 90.f * Go(U, .7f, .9f) : 90.f + 90.f * Go(U, .1f, .3f) + 90.f * Go(U, .7f, .9f);
		if (R.Who == 1 || R.Who == 3) { FManPose M; M.At = FVector(X, Y, 0); M.Yaw = Yaw; const bool bFlee = R.At > 6.f; M.bGun = !bFlee; M.Arms = bFlee ? 70.f + 14.f * FMath::Sin(T * 22.f) : 0.f; Man(R.Who, M); }
		else { FPetPose P; P.At = FVector(X, Y, 0); P.Yaw = Yaw; P.Size = R.Who == 2 ? 1.15f : 1.f; Pet(R.Who, R.Who == 2 ? Beast : K, P); }
	}
	// Then it looks out of every door at once.
	if (T > 11.7f)
	{
		for (int32 i = 0; i < 3; ++i)
		{
			Open[i] = Go(T, 11.7f, 11.95f);
			FPetPose P; P.At = FVector(Xs[i], Mix(-330, -150, Go(T, 11.8f, 12.2f)), 0); P.Yaw = Front; P.Dance = Go(T, 12.3f, 12.5f);
			Pet(i, K, P);
		}
	}
	for (int32 i = 0; i < 3; ++i) { Prop(i, "DoorFrame", FVector(Xs[i], -225, 0)); Prop(i, "DoorLeaf", FVector(Xs[i] - 63, -222, 0), FRotator(0, 105.f * Open[i], 0)); }
	for (const FTrip& R : Trips) { Cue(R.At - .1f, "S_Cage", .35f); Cue(R.At + Long + .4f, "S_Bonk", .3f); }
	Cue(9.9f, Call(Beast)); Cue(12.3f, Call(K));
}

// ---- Forest

/** A deer in a hunter costume joins the line. Nobody notices. */
void AHideShow::NewGuy(float T)
{
	const float March = FMath::Max(0.f, T - 8.6f) * 165.f, Turn = Go(T, 8.2f, 8.6f);
	for (int32 i = 0; i < 3; ++i)
	{
		FManPose M; M.At = FVector(-10 + i * 150 + March, 0, 0); M.Yaw = Mix(Front, Right, Turn);
		const float Late = i * .25f;
		M.Look = 78.f * (Go(T, 4.4f + Late, 4.7f + Late) - Go(T, 6.1f + Late * .5f, 6.4f + Late * .5f)); M.Nod = -12.f * Arc(T, 5.4f + Late, 5.9f + Late);
		Man(i, M);
	}
	FPetPose P; P.At = FVector(Mix(-720, -190, Run(T, 1.f, 3.7f)) + March, 0, 0);
	P.Yaw = Mix(Right, Front, Go(T, 3.6f, 4.f) * (1.f - Turn)); P.bDressed = true;
	P.Dance = Go(T, 6.7f, 6.9f) - Go(T, 7.9f, 8.1f) + Go(T, 10.f, 10.2f); P.Upright = 1.f - P.Dance;
	Pet(0, EWild::Forest, P);
	Cue(6.8f, "S_TauntDeer"); Cue(8.3f, "S_Whistle", .5f);
}

/** Something keeps falling out of this tree. */
void AHideShow::Apples(float T)
{
	Prop(0, "CardTree", FVector(40, -60, 0));
	const float Falls[] = {3.f, 5.2f, 7.6f};
	const float Hide = Go(T, 3.5f, 3.7f) - Go(T, 4.5f, 4.7f) + Go(T, 5.7f, 5.9f) - Go(T, 6.7f, 6.9f);
	FPetPose P; P.At = FVector(20, -75, 196); P.Yaw = Front - 25.f; P.Low = .4f + .6f * Hide; P.Size = .75f; P.Dance = Go(T, 8.6f, 8.8f); P.Low *= 1.f - P.Dance;
	Pet(0, EWild::Forest, P);
	const float X = Mix(-650, 40, Run(T, .8f, 2.6f)) + FMath::Max(0.f, T - 9.6f) * 230.f, Flat = Hit(T, 7.95f, 1.6f) * (T < 9.2f ? 1.f : 0.f);
	FManPose M; M.At = FVector(X, 70, 0); M.Yaw = Mix(Mix(Right, Front, Go(T, 2.5f, 2.8f)), Right, Go(T, 9.3f, 9.6f));
	M.Nod = 34.f * (Go(T, 3.7f, 3.9f) - Go(T, 4.7f, 4.9f) + Go(T, 5.9f, 6.1f) - Go(T, 6.9f, 7.1f)); M.Squash = 1.f - .16f * Hit(T, 3.3f) - .3f * Hit(T, 5.5f) - .55f * Flat; M.Look = Wobble(T, 9.7f, .6f) * 20.f;
	Man(0, M);
	const FName Fruit[] = {"Food0", "Food0", "Pumpkin"}; const float Size[] = {1.f, 2.4f, 1.f};
	for (int32 i = 0; i < 3; ++i)
	{
		if (T < Falls[i]) continue;
		const float Down = Falls[i] + .3f, Off = FMath::Max(0.f, T - Down);
		if (i == 2 && T > Down) { FTransform H = OnHead(0); Prop(i, Fruit[i], H.TransformPosition(FVector(0, 0, -22)), H.Rotator(), FVector(1.15f)); continue; }
		if (Off > 1.2f) continue;
		Prop(i, Fruit[i], T < Down ? FVector(40, 70, Mix(330, 205, FMath::Square(Run(T, Falls[i], Down)))) : FVector(40 + Off * 190, 100, FMath::Max(14.f, 205 + 170 * Off - 620 * Off * Off)), FRotator(-Off * 400, 0, 0), FVector(Size[i]));
	}
	Cue(3.3f, "S_Bonk"); Cue(5.5f, "S_Bonk"); Cue(7.9f, "S_Splat"); Cue(8.7f, "S_TauntDeer");
}

/** The mirror does everything the hunter does. Nearly. */
void AHideShow::Mirror(float T)
{
	Prop(0, "MirrorFrame", FVector(0, 0, 0), FRotator(0, 24, 0));
	auto Lean = [](float X) { return Go(X, 3.f, 3.3f) - Go(X, 3.9f, 4.2f); };
	auto Jump = [](float X) { return Arc(X, 4.8f, 5.25f) + Arc(X, 5.3f, 5.75f); };
	const float Walk = Run(T, .8f, 2.6f), Away = Run(T, 9.7f, 11.8f);
	FManPose M; M.At = FVector(Mix(-700, -140, Walk) - 640 * Away, 0, Jump(T) * 46.f + Arc(T, 7.9f, 8.35f) * 46.f);
	M.Yaw = 360.f * Go(T, 6.3f, 7.f) + 180.f * Go(T, 9.4f, 9.7f); M.Lean = -24.f * Lean(T); M.Nod = -14.f * Arc(T, 9.f, 9.35f); M.Arms = 22.f * Go(T, 8.6f, 8.8f) * (1.f - Go(T, 9.f, 9.2f));
	Man(0, M);
	const float Late = T - .1f;
	FPetPose P; P.At = FVector(Mix(700, 150, Walk), 0, Jump(Late) * 46.f + Arc(T, 8.65f, 9.05f) * 60.f); P.Yaw = Left - 360.f * Go(T, 6.75f, 7.5f); P.bDressed = true;
	P.Tip = -9.f * Lean(Late) - 6.f * Arc(T, 9.1f, 9.45f); P.Dance = Go(T, 10.6f, 10.8f); P.Upright = 1.f - P.Dance;
	Pet(0, EWild::Forest, P);
	Cue(4.8f, "S_Step"); Cue(8.7f, "S_Boing"); Cue(10.6f, "S_TauntDeer");
}

// ---- Savanna

/** Hunter against kangaroo. The hat goes to the winner. */
void AHideShow::Boxing(float T)
{
	const float Jabs[] = {2.4f, 3.3f, 4.1f, 4.6f, 5.f};
	float Ow = 0, Jab = 0;
	for (float J : Jabs) { Ow += Hit(T, J, 5.f); if (In(T, J - .15f, J + .3f)) Jab = 1.f - Run(T, J - .15f, J + .3f); Cue(J, "S_Hit"); }
	const float Bounce = FMath::Abs(FMath::Sin(T * 7.f)) * 10.f * (T < 5.4f ? 1.f : 0.f), Fly = Run(T, 6.8f, 7.9f), Dizzy = In(T, 5.4f, 6.8f) ? 1.f : 0.f;
	FPetPose P; P.At = FVector(-75, 0, 0); P.Yaw = Right; P.Shove = Jab; P.Trick = In(T, 6.5f, 7.3f) ? 1.f - Run(T, 6.6f, 7.3f) : 0.f; P.Dance = FMath::Max(Go(T, .6f, .8f) - Go(T, 1.8f, 2.f), Go(T, 9.2f, 9.4f));
	if (T < 2.f) P.Yaw = 0.f;
	Pet(0, EWild::Savanna, P);
	if (T < 7.9f)
	{
		FManPose M; M.At = FVector(85 + Ow * 14 + Fly * 720, 0, Bounce + Arc(T, 6.8f, 8.6f) * 190); M.Yaw = Left; M.bGun = false; M.Arms = 34.f + 10.f * FMath::Sin(T * 8.f) * (1.f - Dizzy); M.Lean = Ow * 16.f; M.Look = Wobble(T, 2.4f) * 40.f + Ow * 34.f;
		M.Tip = 760.f * Fly + Dizzy * FMath::Sin(T * 6.f) * 7.f; M.bMiddle = Fly > 0.f; M.Kick = Fly > 0.f; M.bHat = T < 6.8f;
		Man(0, M);
		if (Dizzy > 0.f) Prop(0, "Stars", FVector(85, 0, 214), FRotator(0, T * 300, 0));
	}
	if (T >= 6.8f)   // the hat stays in the air for a moment, then falls into the pouch
	{
		const FVector Pouch = Limb(0, EWild::Savanna, 0).TransformPosition(FVector(30, 0, 14));
		const float U = Go(T, 7.7f, 8.4f);
		Prop(0, "HunterHat", FMath::Lerp(FVector(80, 0, 196 + 40 * Go(T, 6.8f, 7.1f)), Pouch, U) + FVector(0, 0, 50 * 4 * U * (1 - U)), FRotator(18 * U, T < 8.4f ? T * 500 : 0, 0), FVector(1.f - .12f * U));
	}
	Cue(1.9f, "S_Clang"); Cue(6.8f, "S_Bonk", 1.f); Cue(8.4f, "S_Poof", .5f); Cue(9.3f, "S_TauntRoo");
}

/** The best way to travel. On the way back somebody has to pay for it. */
void AHideShow::Taxi(float T)
{
	const float Come = Run(T, 1.8f, 3.6f), Off = FMath::Max(0.f, T - 5.4f);
	if (T < 7.6f)
	{
		FPetPose P; P.At = FVector(Mix(-820, 20, Come) + Off * 420, 0, 0);
		Pet(0, EWild::Savanna, P);
		const FVector Seat = Limb(0, EWild::Savanna, 0).TransformPosition(FVector(30, 0, -52));
		const float In1 = Go(T, 4.f, 4.7f);
		FManPose M; M.At = FMath::Lerp(FVector(190, 0, 0), Seat, In1) + FVector(0, 0, Arc(T, 4.f, 4.7f) * 90); M.Yaw = Mix(Mix(Front, Left, Go(T, 2.8f, 3.1f)), Right, In1); M.Size = 1.f - .3f * In1; M.bLegs = In1 < .8f; M.bGun = false;
		M.Arms = T < 3.f ? 70.f + 20.f * FMath::Sin(T * 14.f) : In1 > .9f ? 60.f + 10.f * FMath::Sin(T * 9.f) : 0.f; if (T < 2.8f) M.Look = 40.f * Go(T, 1.2f, 1.6f);
		Man(0, M);
	}
	else
	{
		FManPose M; M.At = FVector(720 - (T - 7.7f) * 270, 0, 0); M.Yaw = Left; M.bGun = false; M.Lean = -16.f; M.Arms = 76.f; M.Squash = .93f; M.Nod = 14.f;
		Man(0, M);
		FPetPose P; P.At = M.At + FVector(24, 0, 146); P.Yaw = Left; P.Size = .85f; P.Low = .35f + .2f * FMath::Sin(T * 3.f); P.Tree = 1.f;
		Pet(0, EWild::Savanna, P);
	}
	Cue(1.1f, "S_Whistle"); Cue(4.f, "S_Leap"); Cue(4.7f, "S_Boing"); Cue(8.7f, "S_TauntRoo");
}

/** Two good jumps out of three. */
void AHideShow::Leapfrog(float T)
{
	const float Flat = In(T, 5.55f, 9.6f) ? 1.f : 0.f, Pop = Hit(T, 9.6f, 3.f);
	FManPose M; M.At = FVector(Mix(-650, 0, Run(T, .5f, 1.4f)) + (T > 8.f ? (FMath::Min(T, 9.6f) - 8.f) * 130 : 0.f), 0, 0); M.Yaw = Mix(Right, Front, Go(T, 1.4f, 1.6f)) * (T < 8.f ? 1.f : 0.f); M.bGun = false;
	const float Bend = Go(T, 1.5f, 1.8f) * (T < 9.6f ? 1.f : 0.f);
	M.Lean = -52.f * Bend * (1.f - Flat); M.Nod = 40.f * Bend * (1.f - Flat); M.Squash = Flat > 0.f ? .1f + .03f * FMath::Sin(T * 20.f) * (T > 8.f) : 1.f - .1f * Bend + Pop * .35f * FMath::Cos((T - 9.6f) * 22.f);
	if (T > 10.7f) { M.Tip = 90.f * FMath::Square(Run(T, 10.7f, 11.05f)); }
	Man(0, M);
	float X = -760, Z = 0, Yaw = Right;
	if (T < 2.7f) { X = Mix(-760, 330, Run(T, 1.2f, 2.7f)); Z = 210 * Arc(T, 1.95f, 2.6f); }
	else if (T < 4.4f) { X = Mix(330, -330, Run(T, 3.1f, 4.2f)); Z = 215 * Arc(T, 3.3f, 4.f); Yaw = T > 2.9f ? Left : Right; }
	else if (T < 7.9f) { X = Mix(-330, 0, Run(T, 5.f, 5.55f)); Z = T < 5.55f ? 260 * Arc(T, 5.f, 5.7f) : 18.f; Yaw = Right; }
	else { X = Mix(0, -900, Run(T, 7.9f, 9.6f)); Z = 18 * (1.f - Run(T, 7.9f, 8.1f)); Yaw = Left; }
	FPetPose P; P.At = FVector(X, 0, Z); P.Yaw = Yaw; P.Air = Z > 25.f ? 1.f : 0.f; P.Dance = Go(T, 6.2f, 6.4f) - Go(T, 7.4f, 7.6f);
	if (T < 9.6f) Pet(0, EWild::Savanna, P);
	Cue(1.95f, "S_Leap"); Cue(3.3f, "S_Leap"); Cue(5.f, "S_Leap"); Cue(5.55f, "S_Splat", 1.f); Cue(6.3f, "S_TauntRoo"); Cue(9.6f, "S_Boing"); Cue(11.f, "S_Bonk");
}

// ---- Mountain

/** Off the cliff, and up again, and off the cliff. */
void AHideShow::Again(float T)
{
	Prop(0, "CardCliff", FVector(40, 0, 0));
	constexpr float Top = 155.f;
	const float Hits[] = {2.5f, 5.3f, 7.7f};
	float GoatX = -400, Ram = 0;
	FManPose M; M.At = FVector(-10, 0, Top); M.Yaw = Front - 30.f;
	for (int32 i = 0; i < 3; ++i)
	{
		const float H = Hits[i], Next = i < 2 ? Hits[i + 1] - .9f : 9.f;
		if (In(T, H - .55f, H + .1f)) GoatX = Mix(-400, -125, Run(T, H - .5f, H));
		else if (In(T, H + .1f, H + 1.1f)) GoatX = Mix(-125, -400, Go(T, H + .3f, H + 1.1f));
		Ram = FMath::Max(Ram, In(T, H - .2f, H + .25f) ? 1.f - FMath::Abs(Run(T, H - .2f, H + .25f) * 2.f - 1.f) : 0.f);
		if (In(T, H, Next))
		{
			const float U = Run(T, H, H + .75f), Down = Go(T, H + .75f, H + .85f);
			M.At = FVector(Mix(-10, 330, U), 40, Top * (1.f - U * U) + 120 * U * (1.f - U)); M.bMiddle = U < 1.f; M.Tip = U < 1.f ? -400.f * U : -90.f; M.Kick = U < 1.f; M.Yaw = Right; if (U >= 1.f) M.At.Z = 12.f; M.Squash = 1.f - .3f * Hit(T, H + .75f) * Down;
		}
		else if (In(T, Next, Next + .3f)) M.At.Z = Mix(Top - 190, Top, Go(T, Next, Next + .3f));   // nobody saw how it got back up
		Cue(H, "S_Bonk", 1.f); Cue(H + .75f, "S_Hit"); Cue(Next, "S_Boing", .5f);
	}
	if (T > 9.3f)   // it steps aside, for once
	{
		M.At.Y = 45 * Go(T, 10.f, 10.15f); GoatX = Mix(-400, -60, Go(T, 9.9f, 10.5f)); M.At.X = -10;
		M.Arms = 74.f * (Go(T, 10.6f, 10.8f) - Go(T, 11.5f, 11.7f)); if (In(T, 10.7f, 11.5f)) M.At.Z += FMath::Abs(FMath::Sin(T * 12.f)) * 14.f;
		M.Yaw = Mix(Front - 30.f, Right, Go(T, 11.4f, 11.6f));
		const float U = Run(T, 11.9f, 12.6f);
		if (U > 0.f) { M.At = FVector(Mix(-10, 230, U), 45, U < 1.f ? Top * (1.f - U * U) + 60 * U * (1.f - U) : 12.f); M.Tip = -90.f * FMath::Min(1.f, U * 1.6f); M.Kick = U < 1.f; }
	}
	FPetPose P; P.At = FVector(GoatX, -10, Top); P.Yaw = Right; P.Trick = Ram; P.Dance = Go(T, 12.6f, 12.75f);
	Pet(0, EWild::Mountain, P); Man(0, M);
	Cue(11.9f, "S_Whistle", .5f); Cue(12.6f, "S_Hit", 1.f); Cue(12.7f, "S_TauntGoat");
}

/** It was a small snowball at first. */
void AHideShow::Snowball(float T)
{
	const float Roll = T < 8.f ? Mix(-380, 900, Go(T, 2.6f, 7.2f)) : Mix(900, -950, Run(T, 8.2f, 11.4f)), Size = T < 8.f ? Mix(.28f, 1.15f, Run(T, 2.6f, 5.2f)) : 1.25f, R = 58.f * Size;
	const bool bCaught = Roll > 60.f || T > 8.f;
	const float Spin = -FMath::RadiansToDegrees(Roll / R);
	if (T < 8.f) { FPetPose P; P.At = FVector(-470, -10, 0); P.Trick = In(T, 2.35f, 2.85f) ? 1.f - FMath::Abs(Run(T, 2.35f, 2.85f) * 2 - 1) : 0.f; P.Dance = Go(T, 4.2f, 4.4f); Pet(0, EWild::Mountain, P); }
	if (T > .4f) Prop(0, "SnowBall", FVector(Roll, 0, R), FRotator(Spin, 0, 0), FVector(Size));
	const int32 Count = T > 8.f ? 2 : 1;
	for (int32 i = 0; i < Count; ++i)
	{
		FManPose M; M.Yaw = Right;
		if (!bCaught)
		{
			M.At = FVector(Mix(-160, 180, Go(T, 3.6f, 5.4f)), 30, 0); M.Yaw = T < 3.3f ? Front : Right; if (In(T, 2.9f, 3.6f)) { M.Yaw = Front; M.Look = 80.f; }
			M.Arms = T > 3.6f ? 72.f : 0.f; M.bGun = T < 3.6f;
		}
		else { M.bGun = false; M.bMiddle = true; M.Tip = Spin + i * 150.f; M.Kick = 1.f; M.Arms = 80.f; M.At = FVector(Roll, 12, R - 90); }
		Man(i, M);
	}
	if (T > 8.f) { FPetPose P; P.At = FVector(Roll, 0, R * 2 - 4); P.Yaw = Right; P.Size = .8f; Pet(0, EWild::Mountain, P); }
	Cue(2.6f, "S_Bonk"); Cue(4.3f, "S_TauntGoat"); Cue(5.6f, "S_Splat"); Cue(9.f, "S_TauntGoat");
}

/** First the apple, then the hat, then the gun. Then it looks up. */
void AHideShow::Lunch(float T)
{
	const float Come = Run(T, .8f, 2.f);
	const float Bites[] = {2.6f, 4.4f, 6.4f};
	float Chew = 0; for (float B : Bites) if (In(T, B - .15f, B + 1.f)) Chew = FMath::Max(Chew, .5f + .5f * FMath::Sin((T - B) * 20.f));
	const float Flee = Go(T, 9.8f, 11.6f);
	FPetPose P; P.At = FVector(Mix(-700, -95, Come) + 900 * Go(T, 10.1f, 12.2f), 0, 0); P.Trick = Chew * .28f; if (In(T, 7.9f, 8.3f)) P.Trick = -.3f * Arc(T, 7.9f, 8.3f);
	Pet(0, EWild::Mountain, P);
	FManPose M; M.At = FVector(95 + 850 * Flee, 0, 0); M.Yaw = Mix(Left, Right, Go(T, 9.6f, 9.85f)); M.bGun = T < 6.4f; M.bHat = T < 4.4f || In(T, 8.3f, 99.f); M.Arms = T < 2.6f ? 12.f : In(T, 6.6f, 7.8f) ? 30.f : T > 9.8f ? 74.f : 0.f;
	M.Look = In(T, 6.7f, 7.7f) ? FMath::Sin(T * 7.f) * 26.f : 0.f; M.Nod = -20.f * (Go(T, 2.7f, 2.9f) - Go(T, 3.3f, 3.5f)); M.Lean = 14.f * Hit(T, 8.3f, 2.f) + 8.f * Go(T, 9.f, 9.2f) * (1.f - Go(T, 9.6f, 9.8f));
	Man(0, M);
	const FVector Mouth = Limb(0, EWild::Mountain, 2).TransformPosition(FVector(30, 0, -6));
	auto Eat = [&](int32 Id, FName Mesh, const FTransform& From, float At) { if (T > At + .7f) return; const float U = Go(T, At, At + .3f), S = 1.f - Run(T, At + .3f, At + .7f); if (S > .01f) Prop(Id, Mesh, FMath::Lerp(From.GetTranslation(), Mouth, U), From.Rotator() + FRotator(40 * U, 0, 0), From.GetScale3D() * S); };
	FTransform Hands = InHands(0);
	if (T < 3.4f) Eat(0, "Food0", FTransform(FRotator::ZeroRotator, FVector(28, 14, 150)), 2.6f);
	if (T >= 4.4f) { FTransform H = OnHead(0); H.SetTranslation(H.TransformPosition(FVector(0, 0, 24))); Eat(0, "HunterHat", H, 4.4f); }
	if (T >= 6.4f) Eat(0, "Rifle", Hands, 6.4f);
	if (In(T, 7.95f, 8.3f)) Prop(1, "HunterHat", FMath::Lerp(Mouth, FVector(95, 0, 202), Run(T, 7.95f, 8.3f)), FRotator(-(8.3f - T) * 900, 0, 0));   // it did not like the hat
	for (float B : Bites) Cue(B + .3f, "S_Splat", .4f);
	Cue(7.95f, "S_TauntGoat"); Cue(8.3f, "S_Boing", .5f); Cue(9.9f, "S_Leap"); Cue(10.2f, "S_TauntGoat");
}

// ---- Swamp

/** The otter brought more than one fish. */
void AHideShow::Fish(float T)
{
	Prop(0, "Crate", FVector(-150, 0, 0));
	FPetPose P; P.At = FVector(-150, 0, 62); P.Dance = Go(T, 9.8f, 10.f);
	const float Slaps[] = {2.f, 3.8f, 5.8f}, Sizes[] = {1.f, 2.2f, 4.2f};
	float Ow = 0; bool bFish = false;
	for (int32 i = 0; i < 3; ++i)
	{
		const float H = Slaps[i], S = Sizes[i];
		Ow += Hit(T, H, 3.5f) * (.6f + i * .3f); Cue(H, "S_Slap", 1.f);
		if (!In(T, H - .95f, H + .45f)) continue;
		const float A = Mix(130.f, 12.f, FMath::Pow(Run(T, H - .28f, H + .08f), 1.6f)) + 10.f * Arc(T, H - .9f, H - .3f), Grow = Go(T, H - .95f, H - .7f);
		const FVector Way = FRotator(A, 0, 0).Vector();
		Prop(i, "Fish", FVector(-112, 6, 122) + Way * (30.f * S + 24.f), FRotator(A + 180, 0, 0), FVector(S * Grow + .001f, S * 1.2f * Grow + .001f, S * Grow + .001f)); bFish = true;
	}
	P.Tip = bFish ? 24.f : 0.f;
	if (T < 9.8f) {}
	Pet(0, EWild::Swamp, P);
	if (In(T, 7.2f, 8.75f)) Prop(5, "Fish", FVector(-85, 10, 142), FRotator(20 * FMath::Sin(T * 12), 0, 0), FVector(.7f));   // is that all?
	const float Big = Run(T, 8.6f, 9.6f);
	if (T < 9.05f)
	{
		FManPose M; M.At = FVector(20 + Ow * 16, 0, 0); M.Yaw = Left; M.Tip = Ow * 17.f; M.Look = Ow * 70.f * FMath::Cos((T - 2) * 14.f); M.bGun = false; M.Arms = In(T, 7.5f, 8.6f) ? 78.f : 14.f; M.Lean = In(T, 7.5f, 8.6f) ? 14.f + 4.f * FMath::Sin(T * 24.f) : 0.f;
		Man(0, M);
	}
	if (Big > 0.f && Big < 1.f) Prop(7, "Fish", FVector(Mix(-1150, 1250, Big), 10, 140), FRotator(6 * FMath::Sin(T * 20), 0, 0), FVector(11, 12, 11));
	if (T > 9.6f) Prop(8, "HunterHat", FVector(20, 0, Mix(330, 6, FMath::Square(Run(T, 9.6f, 10.2f)))), FRotator(0, T < 10.2f ? T * 400 : 0, 0));
	Cue(7.5f, "S_TauntOtter", .4f); Cue(9.f, "S_Slap", 1.f); Cue(9.05f, "S_Splash"); Cue(9.9f, "S_TauntOtter");
}

/** Who has whom on the line? */
void AHideShow::Fishing(float T)
{
	const FVector Pond(150, 0, 0), Shore(-90, 0, 0);
	Prop(0, "Puddle", Pond, FRotator::ZeroRotator, FVector(1.15f));
	const bool bOtter = T > 7.9f;
	const float Pull = Arc(T, 2.4f, 3.2f) + Arc(T, 4.4f, 5.2f) + .35f * FMath::Abs(FMath::Sin(T * 9.f)) * In(T, 5.9f, 6.9f) + (bOtter ? .3f * FMath::Abs(FMath::Sin(T * 9.f)) * In(T, 9.8f, 10.5f) + Go(T, 10.5f, 10.9f) : 0.f);
	const FVector Grip = bOtter ? FVector(-52, 14, 62) : FVector(-52, 14, 138);
	const float Tilt = Mix(bOtter ? 38.f : 6.f, bOtter ? 74.f : 48.f, FMath::Min(1.f, Pull));
	const FVector End = Grip + FRotator(Tilt, 0, 0).Vector() * (bOtter ? 232.f : 190.f);
	FVector Hook(FMath::Clamp(float(End.X), 90.f, 200.f), 6, -4);
	if (T < 6.9f)
	{
		FManPose M; M.At = Shore; M.Yaw = Right; M.bGun = false; M.Arms = 4.f + 24.f * FMath::Min(1.f, Pull); M.Lean = 10.f * Pull - 12.f * In(T, 5.9f, 6.9f); M.Nod = -8.f;
		Man(0, M);
	}
	else if (T < 7.5f) { const float U = Run(T, 6.9f, 7.5f); FManPose M; M.At = FMath::Lerp(Shore, Pond, U) + FVector(0, 0, 110 * 4 * U * (1 - U) - 60 * U); M.Yaw = Right; M.bGun = false; M.Tip = -130.f * U; M.bMiddle = true; M.Kick = 1.f; M.Arms = 80.f; if (U < .92f) Man(0, M); }
	else if (T > 10.5f)
	{
		const float Up = Go(T, 10.5f, 11.f); Hook = FVector(End.X, 6, FMath::Max(-4.f, float(End.Z) - 24.f)); Hook.X = End.X;
		FManPose M; M.Yaw = Front; M.Tip = 180.f; M.bGun = false; M.bHat = false; M.Arms = 60.f + 20.f * FMath::Sin(T * 9.f); M.Size = .9f; M.At = FVector(End.X, 0, Mix(60, float(End.Z) - 10, Up)); M.Roll = 8.f * FMath::Sin(T * 4.f);
		Man(0, M);
	}
	const float Out = Run(T, 7.9f, 8.6f);
	if (bOtter)
	{
		FPetPose P; P.At = FMath::Lerp(Pond, Shore, Out) + FVector(0, 0, Arc(T, 7.9f, 8.6f) * 90 - 40 * (1 - Out)); P.Yaw = Mix(Left, Right, Go(T, 8.6f, 8.9f)); P.Air = Out < 1.f; P.Tip = 24.f * Go(T, 8.8f, 9.f); P.Dance = 0;
		Pet(0, EWild::Swamp, P);
	}
	if (T < 6.9f || T > 9.f)
	{
		Prop(0, "Rod", Grip, FRotator(Tilt, 0, 0), FVector(bOtter ? 1.22f : 1.f));
		const float High = FMath::Max(1.f, float(End.Z) - (Pull > .4f && !In(T, 5.9f, 6.9f) ? float(End.Z) - 80.f : 0.f));
		if (T < 10.5f) { Hook = FVector(End.X, End.Y, End.Z - High); Prop(0, "Line", End, FRotator::ZeroRotator, FVector(1, 1, High / 100.f)); }
		if (T < 6.f && Pull > .05f) Prop(0, T < 4.f ? FName("Fish") : FName("Food1"), Hook, FRotator(80 + 20 * FMath::Sin(T * 30), 0, 0), FVector(1.1f));
	}
	else Prop(0, "Rod", FVector(-60, 30, 5));
	if (T > 7.4f && T < 10.6f) Prop(3, "HunterHat", Pond + FVector(20, 10, 4 + 3 * FMath::Sin(T * 3)), FRotator(6 * FMath::Sin(T * 2.3f), T * 20, 0));
	for (float A : {2.5f, 4.5f, 7.5f, 7.9f, 10.6f}) Cue(A, "S_Splash");
	Cue(11.2f, "S_TauntOtter");
}

/** Three who practised, and one who did not. */
void AHideShow::Swimming(float T)
{
	for (int32 i = 0; i < 3; ++i) Prop(i, "WaveBoard", FVector((i % 2 ? 1 : -1) * 34 * FMath::Sin(T * 1.7f + i), 95 - i * 75, i * 9.f));
	auto Leap = [&](int32 Id, float At, float From, float To, float High, float Y)
	{
		const float U = Run(T, At, At + 1.1f); if (U <= 0.f || U >= 1.f) return;
		FPetPose P; P.At = FVector(Mix(From, To, U), Y, 4 * U * (1 - U) * High - 70); P.Yaw = To > From ? Right : Left; P.Tip = Mix(62, -62, U); P.Swim = 1.f;
		Pet(Id, EWild::Swamp, P);
	};
	for (int32 i = 0; i < 3; ++i) { Leap(i, 1.f + i * .3f, -430 + i * 60, -40 + i * 60, 270, 55 - i * 5); Leap(i, 3.2f + i * .3f, 430 - i * 60, 40 - i * 60, 270, 55 - i * 5); Leap(i, 5.3f, -300 + i * 300 - (i - 1) * 110, -300 + i * 300 + (i - 1) * 110 + 1, 300, 55); }
	for (float A : {1.f, 3.2f, 5.3f}) { Cue(A, "S_Splash", .5f); Cue(A + 1.3f, "S_Splash", .5f); }
	const float U = Run(T, 7.4f, 8.6f);
	if (U > 0.f && U < 1.f) { FManPose M; M.At = FVector(Mix(-420, 0, U), 55, 4 * U * (1 - U) * 235 - 130); M.Yaw = Right; M.Tip = -90.f; M.bMiddle = true; M.bGun = false; M.Kick = 1.f; M.Arms = 90.f; Man(0, M); }
	if (T > 8.6f)
	{
		FManPose M; M.At = FVector(0, 55, 235 - 140 * (1.f - Go(T, 8.9f, 9.2f))); M.Yaw = Front; M.Tip = 180.f; M.bGun = false; M.Kick = 1.f; M.Size = .95f; Man(0, M);   // only the legs are above the water
		for (int32 i = 0; i < 2; ++i) { FPetPose P; P.At = FVector((i ? 1 : -1) * 210, 55, Mix(-110, 20, Go(T, 9.8f, 10.1f))); P.Yaw = Front - (i ? -35 : 35); P.Tip = 30.f + 6.f * FMath::Sin(T * 6.f); Pet(i, EWild::Swamp, P); }
	}
	Cue(8.6f, "S_Splash", 1.f); Cue(8.6f, "S_Slap", .8f); Cue(10.3f, "S_TauntOtter");
}

// ---- Jungle

/** One gun for one banana. */
void AHideShow::Swap(float T)
{
	const bool bBanana = In(T, 3.4f, 8.3f);
	const float Fall = FMath::Square(Run(T, 10.f, 10.5f));
	FManPose M; M.At = FVector(60, 0, 0); M.Yaw = Mix(Right, Left, Go(T, 8.8f, 9.f)); M.bGun = T < 3.4f; M.Look = T < 3.4f ? 18.f * FMath::Sin(T * 1.7f) : 0.f;
	M.Arms = 10.f * Go(T, 4.4f, 4.7f) * (1.f - Go(T, 5.9f, 6.1f)) + 7.f * Hit(T, 5.3f) + 34.f * (Go(T, 7.2f, 7.4f) - Go(T, 8.3f, 8.5f)); M.Nod = -26.f * (Go(T, 5.9f, 6.1f) - Go(T, 7.f, 7.2f)); M.Lean = -8.f * Go(T, 4.4f, 4.7f) * (1.f - Go(T, 5.9f, 6.1f)); M.Tip = 90.f * Fall;
	Man(0, M);
	float X = Mix(-720, -20, Run(T, .9f, 2.9f)); float Yaw = Right;
	if (T > 3.7f) { X = Mix(-20, -340, Run(T, 3.9f, 5.f)); Yaw = T < 5.1f ? Left : Right; }
	FPetPose P; P.At = FVector(X, 30, 0); P.Yaw = Yaw; P.Dance = Go(T, 10.9f, 11.1f); P.Size = 1.1f; P.Tree = 0.f;
	Pet(0, EWild::Jungle, P);
	const FVector Paws = P.At + FVector(Yaw == Right ? 26 : -26, 22, 62);
	FTransform Hands = InHands(0);
	if (T < 3.2f) Prop(0, "OneBanana", Paws + FVector(0, 0, 14)); 
	if (bBanana) { const float Eat = Run(T, 7.4f, 8.3f); Prop(0, "OneBanana", Hands.GetTranslation(), Hands.Rotator(), FVector(1.5f * (1.f - Eat) + .001f, 1.5f, 1.5f)); }
	if (In(T, 3.4f, 10.8f)) Prop(0, "Rifle", Paws, FRotator(Yaw == Right ? 8.f + 14.f * Hit(T, 9.6f) : 30.f, Yaw, 0), FVector(.85f));
	if (In(T, 9.6f, 9.95f)) Prop(0, "Dart", FMath::Lerp(Paws, FVector(20, 0, 140), Run(T, 9.6f, 9.95f)), FRotator(12, 0, 0), FVector(2.f));
	if (T > 10.4f) Prop(0, "Stars", FVector(-105, 0, 40), FRotator(0, T * 300, 0));
	Cue(3.4f, "S_Poof", .5f); Cue(5.3f, "S_Tick", 1.f); Cue(5.5f, "S_Tick", 1.f); Cue(8.f, "S_Splat", .4f); Cue(9.6f, "S_Shot", .8f); Cue(10.5f, "S_Bonk"); Cue(11.f, "S_TauntMonkey");
}

/** This hunter can dodge everything that comes from the front. */
void AHideShow::Dodge(float T)
{
	Prop(0, "Crate", FVector(-370, 0, 0));
	const float Throws[] = {1.6f, 2.8f, 3.8f};
	float Trick = 0, Side = 0, Duck = 0;
	for (int32 i = 0; i < 3; ++i)
	{
		const float H = Throws[i]; if (In(T, H - .35f, H + .1f)) Trick = 1.f - Run(T, H - .35f, H + .1f);
		const float D = Arc(T, H + .25f, H + .95f); if (i == 1) Duck = D; else Side += (i ? -1 : 1) * D;
		const float U = Run(T, H, H + 1.1f);
		if (U > 0.f && U < 1.f) Prop(i, "Poop", FVector(Mix(-330, 720, U), 20, 145 + 50 * 4 * U * (1 - U) - 20 * U), FRotator(-U * 700, 0, 0), FVector(1.1f));
		Cue(H, "S_Leap", .5f);
	}
	const float Fall = Run(T, 6.4f, 6.75f); const bool bUnder = Fall >= 1.f;
	FPetPose P; P.At = FVector(-370, 0, 62); P.Trick = Trick; P.Dance = Go(T, 7.3f, 7.5f); if (In(T, 5.4f, 6.4f)) P.Air = 0.f;
	Pet(0, EWild::Jungle, P);
	const float Walk = FMath::Max(0.f, T - 8.6f) * 130.f;
	FManPose M; M.At = FVector(210 + Walk, 0, 0); M.Yaw = T < 8.4f ? Left : Right; M.bGun = false; M.Roll = Side * 26.f; M.Squash = 1.f - .38f * Duck; M.Arms = In(T, 5.f, 6.4f) ? 76.f : 10.f; if (In(T, 5.f, 6.3f)) M.At.Z = FMath::Abs(FMath::Sin(T * 11.f)) * 14.f; M.Nod = 30.f * Go(T, 6.3f, 6.5f);
	if (bUnder) { M.Squash = .8f; M.Nod = 0.f; }
	Man(0, M);
	if (T > 6.4f) { const float S = 6.2f; Prop(4, "Poop", FVector(210 + Walk, 0, bUnder ? 112 + 5 * FMath::Abs(FMath::Sin(T * 7.f)) * (Walk > 0) : Mix(520, 112, Fall * Fall)), FRotator(0, 0, Walk > 0 ? 4 * FMath::Sin(T * 7.f) : 0), FVector(S, S, S * (1.f - .3f * Wobble(T, 6.75f)))); }
	Cue(5.f, "S_Horn", .3f); Cue(6.75f, "S_Splat", 1.f); Cue(7.4f, "S_TauntMonkey");
}

/** It is sure that there is a monkey somewhere. */
void AHideShow::Stack(float T)
{
	const float Jumps[] = {2.6f, 4.8f, 7.f};
	const float Off = FMath::Max(0.f, T - 9.6f) * 150.f;
	FManPose M; M.At = FVector(Mix(-640, -20, Run(T, .6f, 2.5f)) + Off, 0, 0); M.bSneak = T > 9.f;
	M.Yaw = Mix(Right, Front, Go(T, 2.5f, 2.8f)); if (T > 9.3f) M.Yaw = Mix(Front, Right, Go(T, 9.3f, 9.6f));
	M.Look = T < 9.f ? 60.f * FMath::Sin((T - 2.8f) * 1.45f) * Go(T, 2.8f, 3.f) : 0.f;
	int32 On = 0; float Press = 0; for (float J : Jumps) { On += T > J + .35f; Press += Hit(T, J + .35f, 5.f); Cue(J, "S_Leap", .5f); Cue(J + .35f, "S_Boing", .4f); }
	M.Squash = 1.f - On * .035f - .14f * Press; M.Nod = 26.f * (Go(T, 7.9f, 8.1f) - Go(T, 8.7f, 8.9f));
	Man(0, M);
	const FTransform H = OnHead(0);
	const float Sway = FMath::Sin(T * 3.4f) * (T > 9.6f ? 1.6f : .7f);
	FVector At = H.TransformPosition(FVector(-2, 0, 38));
	for (int32 i = 0; i < 3; ++i)
	{
		const float U = Run(T, Jumps[i], Jumps[i] + .35f); if (U <= 0.f) break;
		FPetPose P; P.Size = .62f; P.Yaw = Mix(Front, Right, T > 9.3f ? Go(T, 9.3f, 9.6f) : 0.f); P.Roll = Sway * (i + 1) * 3.f; P.Air = U < 1.f; P.Low = U < 1.f ? 0.f : .5f; P.At = FMath::Lerp(FVector(330, 0, 330), At, U) + FVector(0, 0, 70 * 4 * U * (1 - U));
		if (T > 10.8f && i == On - 1) { P.Dance = 0.f; }
		Pet(i, EWild::Jungle, P);
		At += FRotator(0, 0, 0).RotateVector(FVector(-Sway * (i + 1) * 3.f, 0, 52));
	}
	Cue(10.f, "S_TauntMonkey");
}

// ---- Volcano

/** The spell goes wrong again and again, but the hat is good for one thing. */
void AHideShow::Practice(float T)
{
	Prop(0, "Crate", FVector(400, 0, 0)); Prop(0, "Pumpkin", FVector(400, 0, 62));
	const float Spells[] = {2.f, 4.4f, 6.8f};
	float Arms = 0; for (float A : Spells) { Arms += 26.f * Go(T, A - .7f, A - .2f) * (1.f - Go(T, A, A + .1f)); Cue(A, "S_Spell", .7f); Cue(A + .05f, "S_Poof", .7f); }
	FManPose M; M.At = FVector(120, 0, 0); M.Yaw = Right; M.Arms = Arms;
	if (In(T, 2.1f, 3.9f)) { M.Size = .36f; M.Look = 60.f * FMath::Sin(T * 5.f); }
	else if (In(T, 4.5f, 6.3f)) { M.Tip = 180.f; M.bMiddle = true; M.At.Z = 40 + 10 * FMath::Sin(T * 4.f); M.Kick = 1.f; }
	else if (T > 6.9f) { M.Lean = 5.f; M.Nod = -10.f * Go(T, 7.4f, 7.6f); M.Look = T > 11.2f ? 70.f : 0.f; }
	if (T > 11.9f) { M.At.X += (T - 11.9f) * 520; M.Arms = 74.f; }
	Man(0, M);
	for (int32 i = 0; i < 3; ++i) Poof(i, Spells[i], FVector(120, 30, i ? 110 : 80), 1.1f);
	Poof(3, 3.8f, FVector(120, 30, 90), .9f); Poof(4, 6.2f, FVector(120, 30, 110), .9f);
	const FVector Hat = OnHead(0).TransformPosition(FVector(-8, 0, 62));
	if (T > 6.9f) { const float S = .8f + .12f * FMath::Sin(T * 17.f); Prop(0, "PotFlame", Hat - FVector(0, 0, 8), FRotator(0, T * 90, 0), FVector(.5f, .5f, S)); }
	const float Eat = Go(T, 10.6f, 10.9f);
	FPetPose P; P.At = FVector(Mix(-620, -200, Run(T, 7.4f, 8.6f)), -20, 0); P.Size = .85f; P.Low = 0.f; P.Trick = 0.f; P.Dance = Go(T, 11.6f, 11.8f);
	if (T > 7.2f)
	{
		Pet(0, EWild::Ruins, P);
		const FVector Mouth = Limb(0, EWild::Ruins, 2).TransformPosition(FVector(40, 0, -4));
		if (T < 11.f) { const FVector Tip = FMath::Lerp(Hat + FVector(-10, 0, 46), Mouth + FVector(20, 0, 60), Eat); FVector D = Tip - Mouth; if (T < 8.7f) D = FVector(130, 0, 60); D.Y = 0; if (Eat < .95f) Prop(0, "Marshmallow", Mouth, FRotator(D.Rotation().Pitch, D.X < 0 ? 180 : 0, FMath::Sin(T * 2) * 20), FVector(FMath::Max(.3f, float(D.Size()) / 150.f), 1, 1)); }
	}
	Cue(7.f, "S_Sizzle", .5f); Cue(9.f, "S_Sizzle", .4f); Cue(10.9f, "S_Splat", .4f); Cue(11.7f, "S_TauntDragon"); Cue(11.9f, "S_Whistle", .5f);
}

/** Never ask a dragon to light the candles. */
void AHideShow::Birthday(float T)
{
	const float Fire = Go(T, 4.5f, 4.65f) - Go(T, 5.7f, 5.9f), Again1 = Go(T, 9.6f, 9.7f) - Go(T, 10.f, 10.2f);
	FPetPose P; P.At = FVector(-215, 0, 0); P.Trick = In(T, 3.6f, 5.9f) ? 1.f - Run(T, 3.6f, 5.9f) : In(T, 8.9f, 10.2f) ? 1.f - Run(T, 8.9f, 10.2f) : 0.f; P.Low = .7f * (Go(T, 6.6f, 7.f) - Go(T, 8.3f, 8.6f)); P.Dance = Go(T, 2.f, 2.2f) - Go(T, 3.1f, 3.3f); P.Size = .95f;
	Pet(0, EWild::Ruins, P);
	const bool bBurnt = T > 5.1f;
	FManPose M; M.At = FVector(Mix(720, 150, Run(T, .6f, 2.4f)), 0, 0); M.Yaw = Left; M.bGun = false; M.Arms = 6.f; M.Lean = 14.f * Fire; M.Tip = 90.f * FMath::Square(Run(T, 10.3f, 10.7f)) * (T > 10.3f); M.Look = In(T, 6.f, 7.2f) ? -80.f * Go(T, 6.f, 6.2f) * (1.f - Go(T, 6.9f, 7.2f)) : 0.f; M.Nod = In(T, 7.2f, 8.4f) ? -20.f : 0.f;
	Man(0, M);
	const FVector Cake = M.At + FVector(-62, 0, 118) + (T > 10.3f ? FVector(0, 0, FMath::Max(-118.f, -500 * FMath::Square(T - 10.3f))) : FVector(0));
	Prop(0, bBurnt ? FName("CakeBurnt") : FName("Cake"), Cake);
	const FVector Mouth = Limb(0, EWild::Ruins, 2).TransformPosition(FVector(42, 0, -8));
	if (Fire > .05f) for (int32 i = 0; i < 4; ++i) { const float U = FMath::Frac(T * 2.6f + i * .25f); Prop(i, "PotFlame", FMath::Lerp(Mouth, FVector(190, 10, 170), U), FRotator(-80, 0, 0), FVector(.35f + U * .9f, .35f + U * .9f, .7f + U) * Fire); }
	if (Again1 > .05f) Prop(9, "Flame", Mouth + FVector(8, 0, 0), FRotator(-80, 0, 0), FVector(.14f));
	if (bBurnt) for (int32 i = 0; i < 3; ++i) { const float U = FMath::Frac(T * .5f + i * .33f); Prop(i, "Puff", (i ? OnHead(0).TransformPosition(FVector(0, 0, 50)) : Cake) + FVector(10 * FMath::Sin(T * 3 + i), 0, 90 * U + 12), FRotator(0, i * 90, 0), FVector(.16f * FMath::Sin(PI * U) + .001f)); }
	Cue(2.1f, "S_TauntDragon", .5f); Cue(3.6f, "S_Breath", .8f); Cue(4.6f, "S_Sizzle", .8f); Cue(7.2f, "S_Bleat", .4f); Cue(9.6f, "S_Cough", .8f); Cue(10.7f, "S_Bonk");
}

/** It has a cold. */
void AHideShow::Sneeze(float T)
{
	const float Achoo[] = {2.6f, 4.8f, 7.4f};
	float Man1 = 0, Back = 0, Trick = 0, Blow = 0;
	for (int32 i = 0; i < 3; ++i)
	{
		const float H = Achoo[i];
		if (In(T, H - 1.1f, H + .5f)) Trick = 1.f - Run(T, H - 1.1f, H + .5f);
		if (i < 2) Man1 += (i ? 170 : 110) * Go(T, H, H + .5f); else Back = Go(T, H, H + .8f);
		Blow = FMath::Max(Blow, In(T, H, H + .4f) ? 1.f - Run(T, H, H + .4f) : 0.f);
		Cue(H - .9f, "S_Breath", .6f); Cue(H, "S_Cough", 1.f); Cue(H + .02f, "S_Poof", .7f);
	}
	const float Up = Go(T, 7.4f, 7.6f);
	FPetPose P; P.At = FVector(-190 - 900 * Back, 0, 70 * Arc(T, 7.4f, 8.2f)); P.Trick = Trick; P.Tip = 30.f * (Arc(T, 7.4f, 8.2f)); if (T < 8.3f) Pet(0, EWild::Ruins, P);
	const float Own = Run(T, 10.4f, 11.1f);
	FManPose M; M.At = FVector(60 + Man1 + 760 * Own - 200 * Go(T, 8.6f, 9.3f), 0, 90 * 4 * Own * (1 - Own)); M.Yaw = T < 8.6f ? Left : Front + 60.f; if (T > 9.3f) M.Yaw = Left; M.Lean = -14.f * Blow - 6.f * (T > 1.6f && T < 8.2f) + 24.f * Go(T, 9.5f, 10.3f) * (1.f - Go(T, 10.3f, 10.4f)); M.Nod = 28.f * Go(T, 9.5f, 10.3f) * (1.f - Own); M.Arms = T < 8.2f ? 30.f * Go(T, 1.4f, 1.7f) : 0.f; M.Tip = 400.f * Own; M.bMiddle = Own > 0.f; M.Kick = Own > 0.f; M.bGun = Own <= 0.f;
	Man(0, M);
	const FVector Mouth = FVector(-95, 0, 168);
	if (Blow > .02f) for (int32 i = 0; i < 5; ++i) { const float U = 1.f - Blow; Prop(i, i % 2 ? FName("PotFlame") : FName("Puff"), Mouth + FVector((60 + 70 * i) * FMath::Sqrt(U) * 1.6f, 20, FMath::Sin(i * 2.f) * 40 * U), FRotator(i % 2 ? -80 : 0, 0, 0), FVector((i % 2 ? .8f : .4f) * FMath::Sin(PI * FMath::Min(1.f, U + .1f)) + .001f)); }
	if (Own > 0.f) Poof(5, 10.4f, FVector(110, 40, 160), .8f);
	Cue(9.5f, "S_Breath", .5f); Cue(10.4f, "S_Cough", .8f); Cue(10.4f, "S_Boing", .5f);
	(void)Up;
}

// ---- Groundhog farm

/** A game for two, until they change places. */
void AHideShow::Whack(float T)
{
	static const float Xs[] = {-300.f, 0.f, 300.f};
	for (int32 i = 0; i < 3; ++i) Prop(i, "HoleRim", FVector(Xs[i], 60, 0));
	struct FPop { float At, Until; int32 Hole; };
	static const FPop Pops[] = {{1.2f, 2.5f, 0}, {2.9f, 3.9f, 2}, {4.3f, 5.1f, 1}, {5.4f, 6.f, 0}, {6.3f, 6.9f, 2}};
	const float Slams[] = {2.55f, 3.95f, 5.15f, 6.05f, 6.95f}; const int32 Where[] = {0, 2, 1, 0, 2};
	const bool bTurned = T > 9.1f;
	float X = 60, Swing = 0;
	for (int32 i = 0; i < 5; ++i)
	{
		const float From = i ? Xs[Where[i - 1]] + (Where[i - 1] == 0 ? 135 : -135) : 100, To = Xs[Where[i]] + (Where[i] == 0 ? 135 : -135), Start = i ? Slams[i - 1] + .25f : 1.4f;
		if (T > Start) X = Mix(From, To, Go(T, Start, Slams[i] - .1f));
		Swing = FMath::Max(Swing, Go(T, Slams[i] - .16f, Slams[i]) - Go(T, Slams[i] + .15f, Slams[i] + .4f)); Cue(Slams[i], "S_Bonk", .7f);
	}
	const int32 Next = T < Slams[0] + .2f ? 0 : T < Slams[1] + .2f ? 1 : T < Slams[2] + .2f ? 2 : T < Slams[3] + .2f ? 3 : 4;
	FPetPose P; P.Yaw = Front; P.Size = 1.15f; P.Tip = 55.f;
	for (const FPop& O : Pops) if (In(T, O.At, O.Until + .15f)) { P.At = FVector(Xs[O.Hole], 40, -120 + 125 * (Go(T, O.At, O.At + .15f) - Go(T, O.Until, O.Until + .1f))); Pet(0, EWild::Burrow, P); Cue(O.At, "S_PopUp", .6f); }
	X = T > 7.3f ? Mix(165, 0, Go(T, 7.6f, 8.3f)) : X;
	const float Sunk = Go(T, 9.1f, 9.2f);
	FManPose M; M.At = FVector(X, Mix(0, 40, Go(T, 7.6f, 8.3f)), -122 * Sunk); M.Yaw = T > 7.3f ? Front : Where[Next] == 0 ? Left : Right; M.bGun = false; M.Arms = bTurned ? 20.f : Mix(48.f, -28.f, Swing); M.Look = In(T, 8.f, 9.f) ? 50.f * FMath::Sin(T * 5.f) : 0.f; M.Squash = 1.f - .2f * Hit(T, 9.1f); M.Lean = bTurned ? 0.f : -14.f * Swing;
	Man(0, M);
	if (T < 7.9f) { const FTransform H = InHands(0); const float A = Mix(70.f, -38.f, Swing); Prop(0, "Hammer", H.GetTranslation() + FVector(0, 6, 0), FRotator(A, M.Yaw, 0)); }
	if (T > 7.9f)   // it came out at the back, and it found the hammer
	{
		const float Hit1 = Go(T, 8.95f, 9.1f) - Go(T, 9.3f, 9.6f);
		FPetPose Q; Q.At = FVector(Mix(-560, -150, Run(T, 7.6f, 8.6f)), 0, 0); Q.Size = 1.35f; Q.Tip = 62.f * Go(T, 8.6f, 8.8f); Q.Dance = Go(T, 10.4f, 10.6f); if (Q.Dance > .1f) { Q.Tip = 0.f; Q.Yaw = Front; }
		Pet(1, EWild::Burrow, Q);
		if (T < 10.4f) Prop(0, "Hammer", FVector(Q.At.X + 24, 20, 88), FRotator(Mix(108.f, 42.f, Hit1), 0, 0), FVector(1.35f));
		else Prop(0, "Hammer", FVector(-290, 40, 26));
	}
	if (T > 9.3f) Prop(0, "Stars", FVector(0, 40, 92), FRotator(0, T * 300, 0));
	Cue(9.1f, "S_Bonk", 1.f); Cue(9.15f, "S_Clang", .4f); Cue(10.5f, "S_TauntHog");
}

/** Carrots, carrots, and something that was not planted here. */
void AHideShow::Harvest(float T)
{
	const float Xs[] = {-260.f, -60.f, 150.f};
	for (int32 i = 0; i < 3; ++i) Prop(i, "DirtMound", FVector(Xs[i], 0, 0), FRotator::ZeroRotator, FVector(.62f, .62f, .3f));
	const float Out[] = {2.2f, 4.f};
	for (int32 i = 0; i < 2; ++i)
	{
		const float U = Run(T, Out[i], Out[i] + .8f);
		if (U < 1.f) Prop(i, "Food6", FVector(Xs[i] - 260 * U, 10, 4 + 190 * 4 * U * (1 - U) + 30 * U), FRotator(80 + 500 * U, 0, 0), FVector(1.7f));
		Cue(Out[i], "S_PopUp"); 
	}
	const float Tug = T > 5.6f && T < 7.9f ? FMath::Abs(FMath::Sin((T - 5.6f) * 4.1f)) : 0.f, Up = Go(T, 7.9f, 8.05f), Down = Go(T, 10.6f, 10.7f);
	FManPose M; M.At = FVector(Xs[2], 0, -168 + 22 * Tug + 168 * Up - 168 * Down); if (In(T, 7.9f, 8.5f)) M.At.Z += 70 * Arc(T, 7.9f, 8.5f); M.Yaw = Front; M.bGun = false; M.Arms = In(T, 8.f, 9.f) ? 72.f : 0.f; M.Look = In(T, 8.9f, 10.4f) ? 78.f * Go(T, 8.9f, 9.1f) : 0.f; M.Nod = In(T, 8.9f, 10.4f) ? -18.f : 0.f; M.Squash = 1.f - .3f * Hit(T, 10.6f);
	Man(0, M);
	float X = Mix(-720, Xs[0] - 85, Run(T, .7f, 1.9f)); X = Mix(X, Xs[1] - 85, Go(T, 3.f, 3.7f)); X = Mix(X, Xs[2] - 80, Go(T, 4.8f, 5.5f)); X -= 60 * Go(T, 7.9f, 8.1f);
	const float Jump = Run(T, 10.1f, 10.6f);
	FPetPose P; P.Size = 1.25f; P.At = FVector(Mix(X, Xs[2], Jump), 0, Jump <= 0.f ? 0.f : Jump < 1.f ? 40 * Jump + 260 * 4 * Jump * (1 - Jump) : 32.f); P.Air = Jump > 0.f && Jump < 1.f; P.Tip = 30.f * Tug + 34.f * (Go(T, 8.6f, 8.8f) - Go(T, 9.9f, 10.1f)); P.Dance = Go(T, 11.f, 11.2f); if (T > 10.8f) P.Yaw = Front;
	P.At.X -= 12 * Tug;
	Pet(0, EWild::Burrow, P);
	Cue(5.8f, "S_Dig", .5f); Cue(6.6f, "S_Dig", .5f); Cue(7.3f, "S_Dig", .5f); Cue(7.9f, "S_Boing", 1.f); Cue(10.1f, "S_Leap"); Cue(10.6f, "S_Bonk", 1.f); Cue(11.f, "S_TauntHog");
}

/** The ground went that way. */
void AHideShow::Surf(float T)
{
	const bool bBack = T > 6.8f;
	const float X = bBack ? Mix(800, -900, Run(T, 6.9f, 11.6f)) : Mix(-800, 950, Run(T, 1.2f, 6.6f)), Dir = bBack ? Left : Right;
	Prop(0, "DirtMound", FVector(X, 0, 4 * FMath::Sin(T * 20)), FRotator(0, Dir, 0), FVector(1.3f));
	const bool bOn = bBack || X > -40.f;
	const float On = bBack ? 1.f : Run(X, -110, -20);
	FManPose M; M.At = FVector(bOn ? X : -20, 0, 46 * On + 4 * FMath::Sin(T * 20) * On); M.Yaw = bBack ? Front + 40.f : Mix(Front, Front - 50.f, On); M.bGun = !bBack && !bOn; M.Arms = bOn ? 44.f + 30.f * FMath::Sin(T * 5.f) : 0.f; M.Roll = On * 11.f * FMath::Sin(T * 4.3f); M.Look = bOn ? 0.f : 50.f * FMath::Sin(T * 2.4f); M.Squash = 1.f - .1f * On;
	Man(0, M);
	if (bBack)
	{
		FPetPose P; P.At = OnHead(0).TransformPosition(FVector(0, 0, 40)); P.Yaw = Left; P.Size = .95f; P.Tip = 8.f * FMath::Sin(T * 4.3f + 1.f); P.Roll = M.Roll; P.Dance = Go(T, 8.6f, 8.8f);
		Pet(0, EWild::Burrow, P);
	}
	Cue(1.3f, "S_Dig"); Cue(3.f, "S_Dig"); Cue(3.6f, "S_Boing", .5f); Cue(7.f, "S_Dig"); Cue(8.7f, "S_TauntHog");
}
