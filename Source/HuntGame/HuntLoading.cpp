#include "HuntLoading.h"
#include "LowPoly.h"
#include "HuntKeys.h"
#include "WildWorld.h"
#include "MoviePlayer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

static const TCHAR* Tips[] = {
	TEXT("A dart in the head puts an animal to sleep at once. In the body it takes two."),
	TEXT("A dart in the foot makes an animal limp for a while."),
	TEXT("Animals: food is worth coins, and the best of it grows near the hunters' camp."),
	TEXT("Hunters earn coins for as long as an animal sits in a cage."),
	TEXT("Animals: steal the lunch at the camp and get far away with it. Every hunter sees the thief."),
	TEXT("Animals: knock over the cooking pot, and the hunters cannot cook for a while."),
	TEXT("In a cage? Press the keys in order to loosen the bolts. Your friends then need fewer pins."),
	TEXT("Outnumbered? Your side earns more coins for everything it does."),
	TEXT("Press {Shop} to open the shop. Everybody on your team spends from the same purse."),
	TEXT("Hunters can carry a caged animal to the cooking pot. Bump into them and it gets away."),
	TEXT("An animal in the pot is soup when the time runs out. Get it out first!"),
	TEXT("Darts fly straight to the crosshair, but a running animal needs you to aim ahead of it."),
	TEXT("A lone hunter is easy prey: two animals together can knock them flat."),
	TEXT("Hunters who get knocked down drop everything they carry."),
	TEXT("Every missed pin on a cage lock can be heard across the whole map."),
};
/** Tips about one map, in the order of the maps. */
static const TCHAR* MapTips[][4] = {
	{TEXT("Lying low inside a bush hides almost all of you. Antlers stick out if you stand."), TEXT("Look for a flash of spotted fur between the leaves."), TEXT("Branches break if you sit on them too long."), TEXT("Not every deer is real. Not every bush is, either.")},
	{TEXT("Kangaroos: graze among a wild herd, and nobody can tell which one is you."), TEXT("Hunters: shooting a wild kangaroo wastes a dart. Watch for the one that hops differently."), TEXT("A kangaroo can turn on the spot at full speed."), TEXT("A drop kick flattens a hunter who is alone.")},
	{TEXT("Every step leaves a print in the snow. Only a blizzard covers them."), TEXT("Goats can walk straight up a cliff. Hunters have to find a slope."), TEXT("Hunters: do not stand near a ledge with a goat behind you."), TEXT("Nobody sees far in a blizzard. Use it.")},
	{TEXT("Water hides an otter's tracks. Bubbles give away one that is diving."), TEXT("Deep water slows hunters down and makes a lot of noise."), TEXT("A slap with a fish leaves a hunter dizzy."), TEXT("An otter can only hold its breath for a few seconds.")},
	{TEXT("Monkeys: look at a tree and press {Jump} to swing there."), TEXT("Hunters: listen for rustling, and look up."), TEXT("A dart knocks a monkey out of its tree."), TEXT("If you cannot see anything, a monkey has good aim.")},
	{TEXT("Dragons can wade through lava, but after ten seconds it gets too hot, even for them."), TEXT("Wizards: press {Special} to turn lava into rock. A dragon inside is stuck up to its neck."), TEXT("A dragon that got too hot leaves glowing prints wherever it goes."), TEXT("Dragons: hold {Jump} in the air to glide, and let go above a wizard to land on them.")},
	{TEXT("Groundhogs: dig with {Trick}, and pop up right under a hunter. The gun goes flying."), TEXT("Hunters: when the dirt shakes, shoot it, and the groundhog jumps out."), TEXT("Small tunnels are for groundhogs only. Hunters: aim into one and press {Taunt} to smoke them out."), TEXT("Groundhogs dive into a hole and come out somewhere else. Hunters can board it up with {Special}.")},
};
static_assert(UE_ARRAY_COUNT(MapTips) == WildCount, "Every map needs its tips");

void UHuntLoading::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UHuntArt>();
	Tip = FMath::RandRange(0, int32(UE_ARRAY_COUNT(Tips)) - 1);
	FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &UHuntLoading::Show);
}

void UHuntLoading::Deinitialize()
{
	FCoreUObjectDelegates::PreLoadMap.RemoveAll(this);
	Super::Deinitialize();
}

void UHuntLoading::Show(const FString& Map)
{
	UHuntArt* Art = GetGameInstance()->GetSubsystem<UHuntArt>();
	if (!Art || IsRunningDedicatedServer() || !IsMoviePlayerEnabled()) return;
	Tip = (Tip + 1) % UE_ARRAY_COUNT(Tips);
	const bool bMenu = Map.EndsWith(TEXT("MainMenu")) || !Map.Contains(TEXT("/"));   // joining a friend does not say which map yet
	const EWild Kind = AWildWorld::KindOf(Map);
	const TCHAR* Say = bMenu || FMath::RandBool() ? Tips[Tip] : MapTips[int32(Kind)][FMath::RandRange(0, 3)];
	const FName Scene = bMenu ? FName("T_Loading") : FName(*FString::Printf(TEXT("T_Map%s"), WildRig::Species(Kind).Map));
	FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Black", 20);
	Font.OutlineSettings = FFontOutlineSettings(2, FLinearColor(.02f, .01f, .006f));
	FLoadingScreenAttributes A;
	A.bAutoCompleteWhenLoadingCompletes = true;
	A.MinimumLoadingScreenDisplayTime = 1.6f;   // long enough to read the tip
	A.WidgetLoadingScreen = SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SScaleBox).Stretch(EStretch::ScaleToFill)[SNew(SImage).Image(Art->Brush(Scene))]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0, 0, 0, 130)[SNew(SBox).WidthOverride(760).HeightOverride(390)[SNew(SImage).Image(Art->Brush("T_Logo"))]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 70)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 16)[SNew(SThrobber).PieceImage(Art->Icon(EIcon::Paw, 54.f)).NumPieces(5).Animate(SThrobber::Opacity)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SBorder).BorderImage(Art->Brush("T_Panel", .24f)).Padding(FMargin(44, 26))
				[SNew(STextBlock).Text(FText::FromString(HuntKeys::Fill(Say))).Font(Font).ColorAndOpacity(FLinearColor(1.f, .87f, .66f))]
			]
		];
	GetMoviePlayer()->SetupLoadingScreen(A);
}
