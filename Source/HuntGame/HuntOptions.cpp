#include "HuntOptions.h"
#include "HuntFeel.h"
#include "HuntGraphics.h"
#include "HuntLooks.h"
#include "HuntPlayerController.h"
#include "HuntPrefs.h"
#include "LowPoly.h"
#include "WildWorld.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

static const FLinearColor OptionDark(.045f, .018f, .009f), OptionCream(1.f, .87f, .66f), OptionTan(.72f, .52f, .34f), OptionOrange(1.f, .3f, .05f), OptionGreen(.36f, .72f, .14f);
static FButtonStyle OptionKey, OptionOn, OptionOff;   // widgets keep a pointer to these
static FSliderStyle OptionSlider;

static void OptionStyles(UHuntArt* Art)
{
	OptionKey = FButtonStyle().SetNormal(*Art->Brush("T_Key", .36f)).SetHovered(*Art->Brush("T_Key", .36f, FLinearColor(1.f, .8f, .35f))).SetPressed(*Art->Brush("T_Key", .36f, FLinearColor(.75f, .5f, .2f))).SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0, 2, 0, 0));
	OptionOn = OptionKey;
	OptionOn.SetNormal(*Art->Brush("T_Key", .36f, FLinearColor(1.f, .62f, .12f)));
	OptionOff = OptionKey;
	OptionOff.SetDisabled(*Art->Brush("T_Key", .36f, FLinearColor(.3f, .24f, .2f)));
	FSlateBrush Knob = *Art->Brush("T_Key", .36f), Track = *Art->Brush("T_BarFrame", .25f);
	Knob.ImageSize = FVector2D(30, 36);
	OptionSlider = FSliderStyle().SetNormalThumbImage(Knob).SetHoveredThumbImage(Knob).SetNormalBarImage(Track).SetHoveredBarImage(Track).SetBarThickness(20.f);
}

static TSharedRef<SWidget> OptionButton(TAttribute<FText> Label, float Wide, TFunction<void()> Do)
{
	return SNew(SBox).WidthOverride(Wide).HeightOverride(42)
	[
		SNew(SButton).ButtonStyle(&OptionKey).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(8, 0, 8, 3)).OnClicked_Lambda([Do] { Do(); return FReply::Handled(); })
		[SNew(STextBlock).Text(Label).Font(FCoreStyle::GetDefaultFontStyle("Black", 13)).ColorAndOpacity(OptionDark)]
	];
}

void SHuntOptions::Construct(const FArguments& Args, UHuntArt* Art, AHuntPlayerController* InGame)
{
	OptionStyles(Art);
	TWeakObjectPtr<AHuntPlayerController> Game = InGame;
	auto Words = [](const FString& Str) { return SNew(STextBlock).Text(FText::FromString(Str)).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(OptionCream); };
	TSharedRef<SHorizontalBox> First = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[OptionButton(TAttribute<FText>::CreateLambda([]
			{
				const bool bAuto = HuntGraphics::Choice() == HuntGraphics::Auto;
				return FText::FromString(bAuto ? FString::Printf(TEXT("Automatic: %s"), HuntGraphics::Name(HuntGraphics::Now())) : FString(HuntGraphics::Name(HuntGraphics::Choice())));
			}), 200, [] { HuntGraphics::Choose(HuntGraphics::Choice() + 1 >= HuntGraphics::Levels ? HuntGraphics::Auto : HuntGraphics::Choice() + 1); })]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12, 0, 0, 3)[SNew(SBox).WidthOverride(184)[Words(TEXT("Graphics"))]]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(180).HeightOverride(40)
			[SNew(SSlider).Style(&OptionSlider).IsFocusable(false).IndentHandle(false).Value_Lambda([] { return HuntFeel::Amount(); }).OnValueChanged_Lambda([](float V) { HuntFeel::SetAmount(V, false); }).OnMouseCaptureEnd_Lambda([] { HuntFeel::SetAmount(HuntFeel::Amount(), true); })]]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12, 0, 0, 3)[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(OptionCream)
			.Text_Lambda([] { return FText::FromString(FString::Printf(TEXT("Screen shake: %d%%"), FMath::RoundToInt32(HuntFeel::Amount() * 100.f))); })];
	TSharedRef<SVerticalBox> All = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[First];
	if (InGame)
	{
		const EWild Kind = AWildWorld::Kind;
		All->AddSlot().AutoHeight().Padding(0, 8, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[OptionButton(TAttribute<FText>::CreateLambda([] { return FText::FromString(HuntLooks::Outfit(HuntLooks::MyOutfit()).Name); }), 200, [Game] { HuntLooks::NextOutfit(); if (Game.IsValid()) Game->SendLooks(); })]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12, 0, 0, 3)[SNew(SBox).WidthOverride(184)[Words(TEXT("Outfit as a hunter"))]]
			+ SHorizontalBox::Slot().AutoWidth()[OptionButton(TAttribute<FText>::CreateLambda([Kind] { return FText::FromString(HuntLooks::Fur(Kind, HuntLooks::MyFur(Kind)).Name); }), 180, [Game, Kind] { HuntLooks::NextFur(Kind); if (Game.IsValid()) Game->SendLooks(); })]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12, 0, 0, 3)[Words(FString(TEXT("Color as a ")) + FString(WildRig::Species(Kind).Name).ToLower())]
		];
	}
	ChildSlot[All];
}

// ---- Wardrobe

int32 SHuntWardrobe::Animal = 0;

void SHuntWardrobe::Construct(const FArguments& Args, UHuntArt* Art)
{
	Pictures = Art;
	OptionStyles(Art);
	TSharedRef<SHorizontalBox> Kinds = SNew(SHorizontalBox);
	for (int32 i = 0; i < WildCount; ++i)
		Kinds->AddSlot().AutoWidth().Padding(0, 0, 6, 0)
		[
			SNew(SBox).WidthOverride(74).HeightOverride(70)
			[
				SNew(SButton).ButtonStyle(&OptionOff).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(2, 0, 2, 4)).OnClicked_Lambda([this, i] { Animal = i; Fill(); return FReply::Handled(); })
				[SNew(SImage).Image(Art->Icon(WildRig::Species(EWild(i)).Icon, 48.f)).ColorAndOpacity_Lambda([i] { return Animal == i ? FLinearColor(1.f, .45f, .1f) : FLinearColor(.2f, .1f, .05f); })]
			]
		];
	auto Title = [](const TCHAR* Str, int32 Size, FLinearColor Color) { return SNew(STextBlock).Text(FText::FromString(Str)).Font(FCoreStyle::GetDefaultFontStyle("Black", Size)).ColorAndOpacity(Color); };
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Title(TEXT("Wardrobe"), 26, OptionCream)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 14)[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(OptionTan)
			.Text_Lambda([] { const int32 Next = HuntLooks::NextNeeds(); return FText::FromString(Next ? FString::Printf(TEXT("You have %d fame. The next look unlocks at %d."), HuntLooks::Fame(), Next) : FString::Printf(TEXT("You have %d fame, and every look there is."), HuntLooks::Fame())); })]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 40, 0)[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[Title(TEXT("Hunter"), 20, OptionOrange)] + SVerticalBox::Slot().AutoHeight()[SAssignNew(Coats, SVerticalBox)]]
			+ SHorizontalBox::Slot().AutoWidth()[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[Title(TEXT("Animals"), 20, OptionGreen)] + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[Kinds] + SVerticalBox::Slot().AutoHeight()[SAssignNew(Pelts, SVerticalBox)]]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 16, 0, 0)[SNew(SBox).WidthOverride(880)[SNew(STextBlock).AutoWrapText(true).Font(FCoreStyle::GetDefaultFontStyle("Bold", 13)).ColorAndOpacity(OptionTan)
			.Text(FText::FromString(TEXT("You get fame for every round you play, more for points and for winning. Looks are only for show: every color blends in with the wild herds, and nothing makes you faster or harder to hit.")))]]
	];
	Fill();
}

void SHuntWardrobe::Fill()
{
	Coats->ClearChildren();
	Pelts->ClearChildren();
	auto Row = [](SVerticalBox& Box, const FString& Name, bool bHave, int32 Needs, TFunction<bool()> IsOn, TFunction<void()> Do)
	{
		TSharedRef<STextBlock> Mark = SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(bHave ? OptionGreen : OptionTan);
		Mark->SetText(TAttribute<FText>::CreateLambda([=] { return FText::FromString(!bHave ? FString::Printf(TEXT("%d fame"), Needs) : IsOn() ? FString(TEXT("Wearing")) : FString()); }));
		Box.AddSlot().AutoHeight().Padding(0, 3)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(230).HeightOverride(46)
				[
					SNew(SButton).ButtonStyle(&OptionOff).IsEnabled(bHave).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(8, 0, 8, 3)).OnClicked_Lambda([Do] { Do(); return FReply::Handled(); })
					[SNew(STextBlock).Text(FText::FromString(Name)).Font(FCoreStyle::GetDefaultFontStyle("Black", 14)).ColorAndOpacity(OptionDark)]
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12, 0, 0, 3)[SNew(SBox).WidthOverride(112)[Mark]]
		];
	};
	for (int32 i = 0; i < HuntLooks::Outfits; ++i) Row(*Coats, HuntLooks::Outfit(i).Name, HuntLooks::HasOutfit(i), HuntLooks::OutfitNeeds(i), [i] { return HuntLooks::MyOutfit() == i; }, [i] { HuntLooks::SetOutfit(i); });
	const EWild Kind = EWild(Animal);
	for (int32 i = 0; i < HuntLooks::Furs; ++i) Row(*Pelts, HuntLooks::Fur(Kind, i).Name, HuntLooks::HasFur(i), HuntLooks::FurNeeds(i), [i, Kind] { return HuntLooks::MyFur(Kind) == i; }, [i, Kind] { HuntLooks::SetFur(Kind, i); });
}
