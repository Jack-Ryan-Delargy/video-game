#include "HuntLoading.h"
#include "LowPoly.h"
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
	TEXT("Two darts put a deer to sleep. Reach it before it wakes up."),
	TEXT("Darts fly straight to the crosshair, but a running deer needs you to aim ahead of it."),
	TEXT("Look for a flash of spotted fur between the leaves."),
	TEXT("Lying low inside a bush hides almost all of you. Antlers stick out if you stand."),
	TEXT("A lone hunter is easy prey: two deer together can knock them flat."),
	TEXT("Hunters who get knocked down drop everything they carry."),
	TEXT("Every missed pin on a cage lock can be heard across the forest."),
	TEXT("Branches break if you sit on them too long."),
	TEXT("Not every deer is real. Not every bush is, either."),
};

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
	FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Black", 20);
	Font.OutlineSettings = FFontOutlineSettings(2, FLinearColor(.02f, .01f, .006f));
	FLoadingScreenAttributes A;
	A.bAutoCompleteWhenLoadingCompletes = true;
	A.MinimumLoadingScreenDisplayTime = 1.6f;   // long enough to read the tip
	A.WidgetLoadingScreen = SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SScaleBox).Stretch(EStretch::ScaleToFill)[SNew(SImage).Image(Art->Brush("T_Loading"))]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0, 0, 0, 130)[SNew(SBox).WidthOverride(760).HeightOverride(390)[SNew(SImage).Image(Art->Brush("T_Logo"))]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 70)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 16)[SNew(SThrobber).PieceImage(Art->Icon(EIcon::Paw, 54.f)).NumPieces(5).Animate(SThrobber::Opacity)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SBorder).BorderImage(Art->Brush("T_Panel", .24f)).Padding(FMargin(44, 26))
				[SNew(STextBlock).Text(FText::FromString(Tips[Tip])).Font(Font).ColorAndOpacity(FLinearColor(1.f, .87f, .66f))]
			]
		];
	GetMoviePlayer()->SetupLoadingScreen(A);
}
