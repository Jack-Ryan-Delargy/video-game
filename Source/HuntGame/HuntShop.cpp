#include "HuntShop.h"
#include "HuntHUD.h"
#include "HuntPlayerController.h"
#include "HuntState.h"
#include "HuntKeys.h"
#include "LowPoly.h"
#include "WildWorld.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

static FButtonStyle ShopCard;   // widgets keep a pointer to it
static const FLinearColor ShopCream(1.f, .87f, .66f), ShopGold(1.f, .58f, .06f), ShopTan(.72f, .52f, .34f);

static FSlateFontInfo ShopFont(int32 Size)
{
	FSlateFontInfo F = FCoreStyle::GetDefaultFontStyle("Black", Size);
	F.OutlineSettings = FFontOutlineSettings(FMath::Max(1, Size / 9), FLinearColor(.02f, .01f, .006f));
	return F;
}

AHuntGameState* SHuntShop::Game() const { return Owner.IsValid() && Owner->GetWorld() ? Owner->GetWorld()->GetGameState<AHuntGameState>() : nullptr; }

void SHuntShop::Construct(const FArguments& Args, AHuntPlayerController* InOwner, bool bInHunter)
{
	Owner = InOwner;
	bHunter = bInHunter;
	UHuntArt* Art = UHuntArt::Get(InOwner);
	ShopCard = FButtonStyle().SetNormal(*Art->Brush("T_Button", .34f)).SetHovered(*Art->Brush("T_ButtonHover", .34f)).SetPressed(*Art->Brush("T_ButtonDown", .34f)).SetDisabled(*Art->Brush("T_Button", .34f, FLinearColor(.24f, .2f, .18f))).SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0, 3, 0, 0));
	const bool bMagic = AWildWorld::Kind == EWild::Ruins;
	TSharedRef<SHorizontalBox> Cards = SNew(SHorizontalBox);
	const int32 Count = WareCount(bHunter);
	for (int32 i = 0; i < Count; ++i)
	{
		const FWare& W = Ware(bHunter, i);
		const EIcon Icon = bMagic && W.Icon == EIcon::Net ? EIcon::Blink : W.Icon;
		Cards->AddSlot().AutoWidth().Padding(7, 0)
		[
			SNew(SBox).WidthOverride(Count > 4 ? 206 : 236).HeightOverride(286)
			[
				SNew(SButton).ButtonStyle(&ShopCard).IsFocusable(false).ContentPadding(FMargin(18, 16, 18, 14)).HAlign(HAlign_Fill)
				.IsEnabled_Lambda([this, i] { const AHuntGameState* G = Game(); return G && Owner.IsValid() && Owner->PlayerState && CastChecked<AHuntPlayerState>(Owner->PlayerState)->FreeSlot() >= 0 && G->CoinsOf(Owner->PlayerState) >= G->Price(bHunter, i); })
				.OnClicked_Lambda([this, i] { if (Owner.IsValid()) Owner->BuyWare(i); return FReply::Handled(); })
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SImage).Image(Art->Icon(Icon, 92.f))]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4, 0, 4)[SNew(STextBlock).Font(ShopFont(17)).ColorAndOpacity(FLinearColor(1.f, .95f, .84f)).Text(FText::FromString(FString::Printf(TEXT("%d. %s"), i + 1, *HuntWords(InOwner, W.Name))))]
					+ SVerticalBox::Slot().FillHeight(1)[SNew(STextBlock).AutoWrapText(true).Justification(ETextJustify::Center).Font(FCoreStyle::GetDefaultFontStyle("Bold", 12)).ColorAndOpacity(FLinearColor(1.f, .88f, .7f)).Text(FText::FromString(HuntWords(InOwner, W.Tip)))]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SImage).Image(Art->Icon(EIcon::Coin, 40.f, ShopGold))]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0, 0, 2)[SNew(STextBlock).Font(ShopFont(20)).ColorAndOpacity(ShopGold).Text_Lambda([this, i] { const AHuntGameState* G = Game(); return FText::AsNumber(G ? G->Price(bHunter, i) : Ware(bHunter, i).Price); })]
					]
				]
			]
		];
	}
	ChildSlot
	[
		// Clicks beside the shop do nothing, instead of firing.
		SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBorder")).HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(20, 0, 20, 150)).OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
			[
				SNew(SBorder).BorderImage(Art->Brush("T_Panel", .24f)).Padding(FMargin(42, 32, 42, 32))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(8, 0, 8, 16)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Font(ShopFont(28)).ColorAndOpacity(ShopCream).Text(FText::FromString(HuntWords(InOwner, bHunter ? TEXT("Hunter shop") : TEXT("Animal shop"))))]
						+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(24, 6, 0, 0)[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(ShopTan).Text_Lambda([this] { const AHuntGameState* G = Game(); 
							const AHuntPlayerState* P = Owner.IsValid() ? Cast<AHuntPlayerState>(Owner->PlayerState) : nullptr;
							if (P && P->FreeSlot() < 0) return FText::FromString(HuntKeys::Fill(TEXT("All your slots are full. Close the shop and use something with {Item1}, {Item2} or {Item3}.")));
							return FText::FromString(G ? FString::Printf(TEXT("%s can hold %d at a time."), G->bOwnCoins ? TEXT("Your own coins. You") : TEXT("Shared by your team. It"), G->Most(bHunter)) : FString()); })]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SImage).Image(Art->Icon(EIcon::Coin, 56.f, ShopGold))]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8, 0, 0, 2)[SNew(STextBlock).Font(ShopFont(30)).ColorAndOpacity(ShopGold).Text_Lambda([this] { const AHuntGameState* G = Game(); return FText::AsNumber(G && Owner.IsValid() ? G->CoinsOf(Owner->PlayerState) : 0); })]
					]
					+ SVerticalBox::Slot().AutoHeight()[Cards]
				]
			]
		]
	];
}
