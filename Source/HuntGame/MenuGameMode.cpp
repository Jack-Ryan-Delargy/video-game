#include "MenuGameMode.h"
#include "ForestWorld.h"
#include "LowPoly.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

static const FLinearColor Ink(.02f, .01f, .006f), Cream(1.f, .87f, .66f), Tan(.72f, .52f, .34f), Orange(1.f, .3f, .05f), Green(.36f, .72f, .14f);

static FSlateFontInfo Fat(int32 Size, int32 Outline = 2)
{
	FSlateFontInfo F = FCoreStyle::GetDefaultFontStyle("Black", Size);
	F.OutlineSettings = FFontOutlineSettings(Outline, Ink);
	return F;
}

AMenuGameMode::AMenuGameMode()
{
	PlayerControllerClass = AMenuPlayerController::StaticClass();
	DefaultPawnClass = nullptr;
	SpectatorClass = nullptr;
	HUDClass = nullptr;
}

void AMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();
	UHuntArt* Art = UHuntArt::Get(this);
	if (!IsLocalController() || !Art || !GEngine || !GEngine->GameViewport) return;

	static FButtonStyle Style;   // widgets keep a pointer to it
	Style = FButtonStyle().SetNormal(*Art->Brush("T_Button", .34f)).SetHovered(*Art->Brush("T_ButtonHover", .34f)).SetPressed(*Art->Brush("T_ButtonDown", .34f))
		.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0, 3, 0, 0));
	auto Text = [](const TCHAR* S, int32 Size, FLinearColor Color) { return SNew(STextBlock).Text(FText::FromString(S)).Font(Fat(Size)).ColorAndOpacity(Color); };
	auto Button = [&](const TCHAR* Label, EIcon Icon, TFunction<void()> Do)
	{
		return SNew(SBox).HeightOverride(82).WidthOverride(500)
		[
			SNew(SButton).ButtonStyle(&Style).ContentPadding(FMargin(26, 0)).VAlign(VAlign_Center).OnClicked_Lambda([Do] { Do(); return FReply::Handled(); })
			.OnHovered_Lambda([this] { if (UHuntArt* A = UHuntArt::Get(this)) A->Play2D(this, "S_Tick", .25f); })
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SImage).Image(Art->Icon(Icon, 52.f))]
				+ SHorizontalBox::Slot().VAlign(VAlign_Center).Padding(16, 0, 0, 4)[Text(Label, 21, FLinearColor(1.f, .95f, .84f))]
			]
		];
	};
	// One line of the how-to-play board: key, then what it does.
	auto Control = [&](const TCHAR* Key, const TCHAR* What)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).MinDesiredWidth(108).HeightOverride(46)[SNew(SBorder).BorderImage(Art->Brush("T_Key", .36f)).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(FMargin(14, 0, 14, 5))
				[SNew(STextBlock).Text(FText::FromString(Key)).Font(FCoreStyle::GetDefaultFontStyle("Black", 13)).ColorAndOpacity(FLinearColor(.06f, .025f, .012f))]]]
			+ SHorizontalBox::Slot().VAlign(VAlign_Center).Padding(14, 0, 0, 4)[SNew(STextBlock).Text(FText::FromString(What)).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(Cream)];
	};
	auto Controls = [&](const TCHAR* Title, EIcon Icon, FLinearColor Color, const TCHAR* Goal, TArray<TPair<const TCHAR*, const TCHAR*>> Lines)
	{
		TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[SNew(SImage).Image(Art->Icon(Icon, 64.f, Color))]
				+ SHorizontalBox::Slot().VAlign(VAlign_Center).Padding(14, 0, 0, 0)[Text(Title, 24, Color)]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 14)[SNew(SBox).WidthOverride(400)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(Goal)).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(Tan)]];
		for (const auto& L : Lines) Box->AddSlot().AutoHeight().Padding(0, 3)[Control(L.Key, L.Value)];
		return Box;
	};
	auto Board = [&](TSharedRef<SWidget> Inside) { return SNew(SBorder).BorderImage(Art->Brush("T_Panel", .24f)).Padding(FMargin(46, 40))[Inside]; };
	auto Toggle = [this](TSharedPtr<SWidget>& Show)
	{
		const bool bOpen = Show->GetVisibility() == EVisibility::Visible;
		for (TSharedPtr<SWidget>* P : {&JoinBoard, &HelpBoard}) (*P)->SetVisibility(EVisibility::Collapsed);
		if (!bOpen) Show->SetVisibility(EVisibility::Visible);
	};

	JoinBoard = Board(
		SNew(SBox).WidthOverride(480)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Text(TEXT("Join a friend"), 26, Cream)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 16)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("Your friend picks \"Host a game\". Type the address that shows in their lobby."))).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(Tan)]
			+ SVerticalBox::Slot().AutoHeight()[SAssignNew(Address, SEditableTextBox).Font(FCoreStyle::GetDefaultFontStyle("Bold", 20)).HintText(FText::FromString(TEXT("192.168.1.20"))).Padding(FMargin(16, 12))]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 6)[Button(TEXT("Join"), EIcon::Friends, [this] {
				const FString To = Address->GetText().ToString().TrimStartAndEnd();
				if (To.IsEmpty()) { Status->SetText(FText::FromString(TEXT("Type an address first."))); return; }
				Status->SetText(FText::FromString(TEXT("Connecting...")));
				ClientTravel(To, TRAVEL_Absolute);
			})]
			+ SVerticalBox::Slot().AutoHeight()[SAssignNew(Status, STextBlock).Font(Fat(15)).ColorAndOpacity(Orange)]
		]);
	HelpBoard = Board(
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 50, 0)[Controls(TEXT("Hunters"), EIcon::Hunter, Orange, TEXT("Put deer to sleep with two darts, then carry them off to the cages. Stay near your team."), {
			{TEXT("Click"), TEXT("Fire a dart")}, {TEXT("R. click"), TEXT("Look through the scope")}, {TEXT("Q"), TEXT("Lay a net trap")}, {TEXT("E"), TEXT("Hold to catch a sleeping deer")}, {TEXT("Shift"), TEXT("Run")}, {TEXT("Ctrl"), TEXT("Sneak")}})]
		+ SHorizontalBox::Slot().AutoWidth()[Controls(TEXT("Animals"), EIcon::Deer, Green, TEXT("Keep at least half the herd free until time runs out. Gang up on hunters who wander off alone."), {
			{TEXT("Click"), TEXT("Headbutt")}, {TEXT("Space"), TEXT("Leap, or jump out of a tree")}, {TEXT("Q"), TEXT("Your silly trick this round")}, {TEXT("E"), TEXT("Climb a tree, or pick a cage lock")}, {TEXT("Shift"), TEXT("Run")}, {TEXT("Ctrl"), TEXT("Lie low")}})]);
	JoinBoard->SetVisibility(EVisibility::Collapsed);
	HelpBoard->SetVisibility(FParse::Param(FCommandLine::Get(), TEXT("HuntHelp")) ? EVisibility::Visible : EVisibility::Collapsed);

	Menu = SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(90, 0, 0, 0)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 26)[SNew(SBox).WidthOverride(640).HeightOverride(329)[SNew(SImage).Image(Art->Brush("T_Logo"))]]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 5)[Button(TEXT("Play with computers"), EIcon::Paw, [this] { Open(TEXT("/Game/Maps/Forest")); })]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 5)[Button(TEXT("Host a game for friends"), EIcon::Star, [this] { Open(TEXT("/Game/Maps/Forest?listen")); })]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 5)[Button(TEXT("Join a friend"), EIcon::Friends, [this, Toggle] { Toggle(JoinBoard); })]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 5)[Button(TEXT("How to play"), EIcon::Eye, [this, Toggle] { Toggle(HelpBoard); })]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 5)[Button(TEXT("Quit"), EIcon::Bounce, [this] { UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false); })]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0, 0, 90, 0)[JoinBoard.ToSharedRef()]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0, 0, 90, 0)[HelpBoard.ToSharedRef()]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 24, 16)[Text(TEXT("Early test version 3"), 12, Tan)];
	GEngine->GameViewport->AddViewportWidgetContent(Menu.ToSharedRef(), 10);
	bShowMouseCursor = true;
	SetInputMode(FInputModeUIOnly());
}

void AMenuPlayerController::Open(const FString& Url)
{
	FString Map, Options;
	if (!Url.Split(TEXT("?"), &Map, &Options)) Map = Url;
	UGameplayStatics::OpenLevel(this, *Map, true, Options);
}

void AMenuPlayerController::PlayerTick(float Dt)
{
	Super::PlayerTick(Dt);
	AActor* View = AForestWorld::Get(this);
	if (View && GetViewTarget() != View) SetViewTarget(View);
}

void AMenuPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Menu && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
	Menu.Reset(); JoinBoard.Reset(); HelpBoard.Reset();
	Super::EndPlay(Reason);
}
