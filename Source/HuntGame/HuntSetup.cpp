#include "HuntSetup.h"
#include "HuntGameMode.h"
#include "HuntPlayerController.h"
#include "HuntState.h"
#include "LowPoly.h"
#include "WildWorld.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

static const FLinearColor SetupInk(.02f, .01f, .006f), SetupCream(1.f, .87f, .66f), SetupDim(.56f, .44f, .31f), SetupGold(1.f, .58f, .06f), SetupGreen(.36f, .74f, .12f);
static FSliderStyle SetupSlider;   // widgets keep a pointer to these
static FButtonStyle SetupKey, SetupCard;

static TSharedRef<STextBlock> SetupText(const FString& Str, int32 Size, FLinearColor Color)
{
	FSlateFontInfo F = FCoreStyle::GetDefaultFontStyle("Black", Size);
	F.OutlineSettings = FFontOutlineSettings(FMath::Max(1, Size / 9), SetupInk);
	return SNew(STextBlock).Text(FText::FromString(Str)).Font(F).ColorAndOpacity(Color);
}

static FString SetupClock(int32 Seconds) { return FString::Printf(TEXT("%d:%02d"), Seconds / 60, Seconds % 60); }

/** A small cream button with dark letters. */
static TSharedRef<SWidget> SetupButton(TAttribute<FText> Label, float Wide, float High, int32 Size, TFunction<void()> Do)
{
	return SNew(SBox).MinDesiredWidth(Wide).HeightOverride(High)
	[
		SNew(SButton).ButtonStyle(&SetupKey).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(8, 0, 8, 3)).OnClicked_Lambda([Do] { Do(); return FReply::Handled(); })
		[SNew(STextBlock).Text(Label).Font(FCoreStyle::GetDefaultFontStyle("Black", Size)).ColorAndOpacity(FLinearColor(.045f, .018f, .009f))]
	];
}

static TAttribute<FText> SetupLabel(const TCHAR* Str) { return TAttribute<FText>(FText::FromString(Str)); }

AHuntGameState* SHuntSetup::Game() const { return Owner.IsValid() && Owner->GetWorld() ? Owner->GetWorld()->GetGameState<AHuntGameState>() : nullptr; }
AHuntGameMode* SHuntSetup::Rules() const { return Owner.IsValid() && Owner->GetWorld() ? Owner->GetWorld()->GetAuthGameMode<AHuntGameMode>() : nullptr; }

void SHuntSetup::Construct(const FArguments& Args, AHuntPlayerController* InOwner, bool bInHost)
{
	Owner = InOwner;
	bHost = bInHost;
	UHuntArt* Art = UHuntArt::Get(InOwner);
	FSlateBrush Knob = *Art->Brush("T_Key", .36f), Track = *Art->Brush("T_BarFrame", .25f);
	Knob.ImageSize = FVector2D(34, 42);
	SetupSlider = FSliderStyle().SetNormalThumbImage(Knob).SetHoveredThumbImage(Knob).SetDisabledThumbImage(Knob).SetNormalBarImage(Track).SetHoveredBarImage(Track).SetDisabledBarImage(Track).SetBarThickness(24.f);
	SetupKey = FButtonStyle().SetNormal(*Art->Brush("T_Key", .36f)).SetHovered(*Art->Brush("T_Key", .36f, FLinearColor(1.f, .8f, .35f))).SetPressed(*Art->Brush("T_Key", .36f, FLinearColor(.75f, .5f, .2f))).SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0, 2, 0, 0));
	SetupCard = FButtonStyle().SetNormal(*Art->Brush("T_Button", .34f)).SetHovered(*Art->Brush("T_ButtonHover", .34f)).SetPressed(*Art->Brush("T_ButtonDown", .34f)).SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0, 3, 0, 0));

	// Left: the four time limits
	TSharedRef<SVerticalBox> Times = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[SetupText(TEXT("Time limits"), 21, SetupCream)];
	static const TCHAR* Names[] = {TEXT("Hiding"), TEXT("Whole round"), TEXT("Final push"), TEXT("Cooking")};
	static const EIcon Icons[] = {EIcon::Bush, EIcon::Clock, EIcon::Lock, EIcon::Food};
	for (int32 i = 0; i < 4; ++i)
	{
		const ETimes Which = ETimes(i);
		TSharedRef<SSlider> Slide = SNew(SSlider).Style(&SetupSlider).IsFocusable(false).IndentHandle(false).Locked(!bHost).MinValue(AHuntGameMode::TimeLow(Which)).MaxValue(AHuntGameMode::TimeHigh(Which))
			.Value_Lambda([this, Which] { const AHuntGameState* G = Game(); return G ? float(G->TimeOf(Which)) : 0.f; })
			.OnValueChanged_Lambda([this, Which](float V) { if (AHuntGameMode* GM = Rules()) GM->SetTime(Which, V, false); })
			.OnMouseCaptureEnd_Lambda([this, Which] { if (AHuntGameMode* GM = Rules()) GM->SetTime(Which, Game()->TimeOf(Which), true); });
		TSharedRef<STextBlock> Value = SetupText(TEXT(""), 20, SetupGold);
		Value->SetText(TAttribute<FText>::CreateLambda([this, Which] { const AHuntGameState* G = Game(); return FText::FromString(SetupClock(G ? G->TimeOf(Which) : 0)); }));
		Times->AddSlot().AutoHeight().Padding(0, 6)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SImage).Image(Art->Icon(Icons[i], 46.f, SetupGreen))]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 8, 0)[SNew(SBox).WidthOverride(142)[SetupText(Names[i], 15, SetupCream)]]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(250).HeightOverride(46)[Slide]]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16, 0, 0, 2)[SNew(SBox).WidthOverride(82)[Value]]
		];
	}
	auto Whose = TAttribute<FText>::CreateLambda([this] { const AHuntGameState* G = Game(); return FText::FromString(G && G->bOwnCoinsNext ? TEXT("Coins: everyone has their own") : TEXT("Coins: shared by the team")); });
	if (bHost) Times->AddSlot().AutoHeight().Padding(0, 8, 0, 0)[SetupButton(Whose, 330, 42, 14, [this] { if (AHuntGameMode* GM = Rules()) GM->SetOwnCoins(!Game()->bOwnCoinsNext); })];
	else { TSharedRef<STextBlock> Coins = SetupText(TEXT(""), 15, SetupCream); Coins->SetText(Whose); Times->AddSlot().AutoHeight().Padding(0, 8, 0, 0)[Coins]; }
	Times->AddSlot().AutoHeight().Padding(0, 8, 0, 0)[SetupText(TEXT("Changes count from the next round on."), 12, SetupDim)];

	// Right: the maps to pick from, and the list
	TSharedRef<SHorizontalBox> Head = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SetupText(TEXT("Map playlist"), 21, SetupCream)]
		+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(22, 4, 0, 0)[SetupText(bHost ? TEXT("Click a map to add a round there.") : TEXT("The host picks the maps."), 13, SetupDim)];
	if (bHost)
	{
		Head->AddSlot().AutoWidth().Padding(6, 0)[SNew(SBox).Visibility_Lambda([this] { const AHuntGameState* G = Game(); return G && G->bPlaying ? EVisibility::Visible : EVisibility::Collapsed; })
			[SetupButton(SetupLabel(TEXT("Stop the playlist")), 0, 40, 13, [this] { if (AHuntGameMode* GM = Rules()) GM->ListStop(); })]];
		Head->AddSlot().AutoWidth().Padding(6, 0)[SetupButton(TAttribute<FText>::CreateLambda([this] { const AHuntGameState* G = Game(); return FText::FromString(G && G->bLoop ? TEXT("Repeat: on") : TEXT("Repeat: off")); }), 126, 40, 13, [this] { if (AHuntGameMode* GM = Rules()) GM->ListRepeat(); })];
		Head->AddSlot().AutoWidth().Padding(6, 0)[SetupButton(SetupLabel(TEXT("Clear")), 0, 40, 13, [this] { if (AHuntGameMode* GM = Rules()) GM->ListClear(); })];
	}
	TSharedRef<SVerticalBox> Maps = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Head];
	if (bHost)
	{
		TSharedRef<SHorizontalBox> Pick = SNew(SHorizontalBox);
		for (int32 i = 0; i < WildCount; ++i)
		{
			const FSpecies& Sp = WildRig::Species(EWild(i));
			Pick->AddSlot().AutoWidth().Padding(0, 0, 8, 0)
			[
				SNew(SBox).WidthOverride(143).HeightOverride(116)
				[
					SNew(SButton).ButtonStyle(&SetupCard).IsFocusable(false).ContentPadding(FMargin(8, 9, 8, 7)).HAlign(HAlign_Center)
					.OnClicked_Lambda([this, i] { if (AHuntGameMode* GM = Rules()) GM->ListAdd(EWild(i)); return FReply::Handled(); })
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SBox).WidthOverride(122).HeightOverride(69)[SNew(SImage).Image(Art->Brush(*(FString(TEXT("T_Map")) + Sp.Map)))]]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 2, 0, 0)[SetupText(Sp.MapTitle, 11, FLinearColor(1.f, .95f, .84f))]
					]
				]
			];
		}
		Maps->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[Pick];
	}
	Maps->AddSlot().AutoHeight().Padding(0, 12, 0, 0)
	[
		SNew(SBox).HeightOverride(148).WidthOverride(1050)
		[
			SAssignNew(Scroll, SScrollBox).Orientation(Orient_Horizontal).ConsumeMouseWheel(EConsumeMouseWheel::Always)
			+ SScrollBox::Slot()[SAssignNew(Row, SHorizontalBox)]
		]
	];

	SetVisibility(bHost ? EVisibility::Visible : EVisibility::HitTestInvisible);
	ChildSlot
	[
		// The empty part of the screen swallows clicks, so that they do not fire a dart or grab the mouse.
		SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBorder")).Padding(FMargin(20, 0, 20, 14)).HAlign(HAlign_Center).VAlign(VAlign_Bottom)
		.OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
			[
				SNew(SBorder).BorderImage(Art->Brush("T_Panel", .24f)).Padding(FMargin(44, 32, 44, 28))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[Times]
					+ SHorizontalBox::Slot().AutoWidth().Padding(46, 0, 0, 0)[Maps]
				]
			]
		]
	];
	Refill();
}

void SHuntSetup::Tick(const FGeometry& Geometry, const double Now, const float Dt)
{
	SCompoundWidget::Tick(Geometry, Now, Dt);
	Refill();
}

/** Draws the list again when something in it changed. */
void SHuntSetup::Refill()
{
	const AHuntGameState* G = Game();
	UHuntArt* Art = UHuntArt::Get(Owner.Get());
	if (!G || !Art) return;
	FString Now = FString::Printf(TEXT("%d %d:"), G->PlayPos, G->bPlaying);
	for (const uint8 M : G->Playlist) Now += TCHAR('A' + M);
	if (Now == Seen) return;
	Seen = Now;
	Row->ClearChildren();
	if (!G->Playlist.Num())
	{
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(4, 40, 0, 0)[SetupText(bHost ? TEXT("Empty: every round is on the map you are on now.") : TEXT("Empty: every round is on this map."), 15, SetupDim)];
		Shown = 0;
		return;
	}
	for (int32 i = 0; i < G->Playlist.Num(); ++i)
	{
		const FSpecies& Sp = WildRig::Species(EWild(G->Playlist[i]));
		const bool bHere = i == G->PlayPos;
		TSharedRef<SVerticalBox> Tile = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(bHere ? SetupGold : SetupInk).Padding(4)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()[SNew(SBox).WidthOverride(134).HeightOverride(75)[SNew(SImage).Image(Art->Brush(*(FString(TEXT("T_Map")) + Sp.Map)))]]
					+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(7, 0)[SetupText(FString::FromInt(i + 1), 20, bHere ? SetupGold : FLinearColor::White)]
					+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(2)[SNew(SImage).Image(Art->Icon(Sp.Icon, 34.f))]
				]
			];
		if (bHost)
		{
			TSharedRef<SHorizontalBox> Keys = SNew(SHorizontalBox);
			auto Add = [&](const TCHAR* Label, TFunction<void()> Do) { Keys->AddSlot().AutoWidth().Padding(2, 0)[SetupButton(SetupLabel(Label), 42, 34, 12, Do)]; };
			Add(TEXT("<"), [this, i] { if (AHuntGameMode* GM = Rules()) GM->ListMove(i, -1); });
			Add(TEXT("X"), [this, i] { if (AHuntGameMode* GM = Rules()) GM->ListRemove(i); });
			Add(TEXT(">"), [this, i] { if (AHuntGameMode* GM = Rules()) GM->ListMove(i, 1); });
			Tile->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 5, 0, 0)[Keys];
		}
		else Tile->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 5, 0, 0)[SetupText(Sp.MapTitle, 11, SetupCream)];
		Row->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[Tile];
	}
	if (Shown >= 0 && G->Playlist.Num() > Shown) Scroll->ScrollToEnd();
	Shown = G->Playlist.Num();
}
