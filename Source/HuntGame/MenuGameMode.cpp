#include "MenuGameMode.h"
#include "WildWorld.h"
#include "LowPoly.h"
#include "HuntSteam.h"
#include "HuntGameMode.h"
#include "HuntKeys.h"
#include "HuntGraphics.h"
#include "HuntLooks.h"
#include "HuntPrefs.h"
#include "HuntOptions.h"
#include "AnimalCharacter.h"
#include "HunterCharacter.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HuntGame.h"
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
#include "Widgets/Input/SSlider.h"
#include "HuntPlayerController.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Text/STextBlock.h"

static const FLinearColor MenuInk(.02f, .01f, .006f), MenuCream(1.f, .87f, .66f), Tan(.72f, .52f, .34f), MenuOrange(1.f, .3f, .05f), MenuGreen(.36f, .72f, .14f);

static FSlateFontInfo Fat(int32 Size, int32 Outline = 2)
{
	FSlateFontInfo F = FCoreStyle::GetDefaultFontStyle("Black", Size);
	F.OutlineSettings = FFontOutlineSettings(Outline, MenuInk);
	return F;
}

AMenuGameMode::AMenuGameMode()
{
	PlayerControllerClass = AMenuPlayerController::StaticClass();
	DefaultPawnClass = nullptr;
	SpectatorClass = nullptr;
	HUDClass = nullptr;
}

static FButtonStyle Style;   // widgets keep a pointer to it
static FSliderStyle Slider;

void AMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();
	UHuntArt* Art = UHuntArt::Get(this);
	if (!IsLocalController() || !Art || !GEngine || !GEngine->GameViewport) return;

	HuntSteam::WatchForProblems();
	AHuntGameMode::Forget();
	HuntKeys::Load();
	HuntGraphics::Begin();
	HuntSteam::SetHosting(TEXT(""));
	const bool bSteam = HuntSteam::Ready();
	Style = FButtonStyle().SetNormal(*Art->Brush("T_Button", .34f)).SetHovered(*Art->Brush("T_ButtonHover", .34f)).SetPressed(*Art->Brush("T_ButtonDown", .34f))
		.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0, 3, 0, 0));
	FSlateBrush Knob = *Art->Brush("T_Key", .36f), Track = *Art->Brush("T_BarFrame", .25f);
	Knob.ImageSize = FVector2D(34, 40);
	Slider = FSliderStyle().SetNormalThumbImage(Knob).SetHoveredThumbImage(Knob).SetNormalBarImage(Track).SetHoveredBarImage(Track).SetBarThickness(24.f);
	auto Text = [](const TCHAR* S, int32 Size, FLinearColor Color) { return SNew(STextBlock).Text(FText::FromString(S)).Font(Fat(Size)).ColorAndOpacity(Color); };
	auto Button = [&](const TCHAR* Label, EIcon Icon, TFunction<void()> Do)
	{
		return SNew(SBox).HeightOverride(72).WidthOverride(470)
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
				[SNew(STextBlock).Text_Lambda([K = FString(Key)] { return FText::FromString(HuntKeys::Fill(K)); }).Font(FCoreStyle::GetDefaultFontStyle("Black", 13)).ColorAndOpacity(FLinearColor(.06f, .025f, .012f))]]]
			+ SHorizontalBox::Slot().VAlign(VAlign_Center).Padding(14, 0, 0, 4)[SNew(STextBlock).Text(FText::FromString(What)).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(MenuCream)];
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
		for (TSharedPtr<SWidget>* P : {&JoinBoard, &HelpBoard, &MapBoard, &SettingsBoard, &CreditsBoard, &Wardrobe}) (*P)->SetVisibility(EVisibility::Collapsed);
		if (!bOpen) Show->SetVisibility(EVisibility::Visible);
		Buttons->SetVisibility(Wardrobe->GetVisibility() == EVisibility::Visible ? EVisibility::Collapsed : EVisibility::Visible);
	};

	// Somebody who never played gets the tutorial offered first.
	const bool bNew = !HuntPrefs::GetInt(TEXT("Learned"), 0) && !HuntLooks::Fame();
	JoinBoard = Board(
		SNew(SBox).WidthOverride(480)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Text(TEXT("Join a friend"), 26, MenuCream)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 16)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(bSteam ? TEXT("Steam friends who are hosting show up here by themselves. You can also type the code from the host's lobby.") : TEXT("Steam is not open. Start Steam, sign in, and then open this game again."))).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(Tan)]
			+ SVerticalBox::Slot().AutoHeight()[SAssignNew(Hosts, SVerticalBox)]
			+ SVerticalBox::Slot().AutoHeight()[SAssignNew(Address, SEditableTextBox).Font(FCoreStyle::GetDefaultFontStyle("Bold", 20)).HintText(FText::FromString(TEXT("ABCD-2345"))).Padding(FMargin(16, 12))]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 6)[Button(TEXT("Join"), EIcon::Friends, [this] { Join(Address->GetText().ToString()); })]
			+ SVerticalBox::Slot().AutoHeight()[SAssignNew(Status, STextBlock).AutoWrapText(true).Font(Fat(15)).ColorAndOpacity(MenuOrange)]
		]);
	HelpBoard = Board(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 22)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Play the tutorial"), EIcon::Star, [this] { Open(TEXT("/Game/Maps/Forest?Lesson")); })]
			+ SHorizontalBox::Slot().VAlign(VAlign_Center).Padding(24, 0, 0, 0)[SNew(SBox).WidthOverride(360)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(bNew ? TEXT("New here? This takes about five minutes, and it earns you your first outfit.") : TEXT("About five minutes: first as a hunter, then as a deer."))).Font(FCoreStyle::GetDefaultFontStyle("Bold", 15)).ColorAndOpacity(MenuCream)]]
		]
		+ SVerticalBox::Slot().AutoHeight()[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 50, 0)[Controls(TEXT("Hunters"), EIcon::Hunter, MenuOrange, TEXT("A dart in the head puts an animal to sleep, in the body it takes two. Caged animals earn you coins. Carry one to the pot to get rid of it."), {
			{TEXT("{Fire}"), TEXT("Fire a dart")}, {TEXT("{Zoom}"), TEXT("Look through the scope")}, {TEXT("{Trick}"), TEXT("Lay a trap, or teleport")}, {TEXT("{Interact}"), TEXT("Hold to catch, carry and cook")}, {TEXT("{Special}"), TEXT("Freeze lava, or board up a hole")}, {TEXT("{Shop}"), TEXT("Open the team's shop")}, {TEXT("{Item1}"), TEXT("Use slot 1. Slots 2 and 3 have their own keys")}, {TEXT("{Sprint}"), TEXT("Run")}, {TEXT("{Sneak}"), TEXT("Sneak")}})]
		+ SHorizontalBox::Slot().AutoWidth()[Controls(TEXT("Animals"), EIcon::Deer, MenuGreen, TEXT("Stay free until time runs out, or fix the hunters' truck and drive off. Eat food and steal lunch for coins, gang up on lone hunters, fill the beast meter, and save friends from the pot."), {
			{TEXT("{Fire}"), TEXT("Shove a hunter")}, {TEXT("{Jump}"), TEXT("Leap, swing or hold to glide")}, {TEXT("{Trick}"), TEXT("Your animal's silly trick")}, {TEXT("{Interact}"), TEXT("Climb, pick a lock, tip the pot")}, {TEXT("{Spectate}"), TEXT("Watch the others when caged")}, {TEXT("{Shop}"), TEXT("Open the team's shop")}, {TEXT("{Sprint}"), TEXT("Run")}, {TEXT("{Item1}"), TEXT("Use slot 1. Slots 2 and 3 have their own keys")}, {TEXT("{Sneak}"), TEXT("Lie low, graze or dive")}})]]);
	JoinBoard->SetVisibility(EVisibility::Collapsed);
	SettingsBoard = Board(
		SNew(SBox).WidthOverride(810)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Text(TEXT("Settings"), 26, MenuCream)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 22, 0, 8)[SNew(STextBlock).Font(Fat(18)).ColorAndOpacity(MenuCream).Text_Lambda([] { return FText::FromString(FString::Printf(TEXT("Mouse speed: %.2f"), AHuntPlayerController::Sensitivity())); })]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox).HeightOverride(44)
				[
					SNew(SSlider).Style(&Slider).MinValue(AHuntPlayerController::MinSensitivity).MaxValue(AHuntPlayerController::MaxSensitivity).StepSize(.05f).IndentHandle(false)
					.Value_Lambda([] { return AHuntPlayerController::Sensitivity(); }).OnValueChanged_Lambda([](float V) { AHuntPlayerController::SetSensitivity(V); })
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 16, 0, 0)[SNew(SHuntOptions, Art, nullptr)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 20, 0, 6)[Text(TEXT("Keys"), 20, MenuCream)]
			+ SVerticalBox::Slot().AutoHeight()[SNew(SHuntKeys, Art, false)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 0)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("In a game, press Esc to change these."))).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(Tan)]
		]);
	SettingsBoard->SetVisibility(FParse::Param(FCommandLine::Get(), TEXT("HuntSettings")) ? EVisibility::Visible : EVisibility::Collapsed);

	// Who and what made the game. Epic's licence asks for the words about Unreal.
	TSharedRef<SVerticalBox> Thanks = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[Text(TEXT("Credits"), 26, MenuCream)];
	const TPair<const TCHAR*, const TCHAR*> Credits[] = {
		{TEXT("A game by"), TEXT("The Wildly Unfair team")},
		{TEXT("Code, models, pictures and sounds"), TEXT("Made for this game with the help of AI (Claude, by Anthropic)")},
		{TEXT("Thank you"), TEXT("To every friend who was shot, roasted, slapped with a fish or hit by a flying gun while testing")},
		{TEXT("Font"), TEXT("Roboto, by Google, under the Apache License 2.0")},
		{TEXT("Unreal Engine"), TEXT("Wildly Unfair uses Unreal\u00AE Engine. Unreal\u00AE is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal\u00AE Engine, Copyright 1998 \u2013 2026, Epic Games, Inc. All rights reserved.")},
		{TEXT("Everything else inside"), TEXT("All license texts are in the file THIRD-PARTY NOTICES.txt, next to the game.")}};
	for (const auto& C : Credits)
	{
		Thanks->AddSlot().AutoHeight().Padding(0, 14, 0, 2)[Text(C.Key, 16, MenuOrange)];
		Thanks->AddSlot().AutoHeight()[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(C.Value)).Font(FCoreStyle::GetDefaultFontStyle("Bold", 15)).ColorAndOpacity(MenuCream)];
	}
	CreditsBoard = Board(SNew(SBox).WidthOverride(680)[Thanks]);
	CreditsBoard->SetVisibility(FParse::Param(FCommandLine::Get(), TEXT("HuntCredits")) ? EVisibility::Visible : EVisibility::Collapsed);

	// One card for each map: its picture, its name and its animal.
	TSharedRef<SVerticalBox> Cards = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[SAssignNew(MapTitle, STextBlock).Font(Fat(26)).ColorAndOpacity(MenuCream)];
	for (int32 i = 0; i < WildCount; ++i)
	{
		const FSpecies& Sp = WildRig::Species(EWild(i));
		const FString Map = Sp.Map;
		Cards->AddSlot().AutoHeight().Padding(0, 3)
		[
			SNew(SBox).HeightOverride(112).WidthOverride(720)
			[
				SNew(SButton).ButtonStyle(&Style).ContentPadding(FMargin(44, 8, 20, 8)).VAlign(VAlign_Center).OnClicked_Lambda([this, Map] { Open(TEXT("/Game/Maps/") + Map + (!bHosting ? TEXT("") : bLan ? TEXT("?listen?bIsLanMatch=1") : TEXT("?listen"))); return FReply::Handled(); })
				.OnHovered_Lambda([this] { if (UHuntArt* A = UHuntArt::Get(this)) A->Play2D(this, "S_Tick", .25f); })
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(171).HeightOverride(96)[SNew(SImage).Image(Art->Brush(*(TEXT("T_Map") + Map)))]]
					+ SHorizontalBox::Slot().VAlign(VAlign_Center).Padding(20, 0, 8, 6)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[Text(Sp.MapTitle, 20, FLinearColor(1.f, .95f, .84f))]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(Sp.Blurb)).Font(FCoreStyle::GetDefaultFontStyle("Bold", 13)).ColorAndOpacity(FLinearColor(1.f, .86f, .66f))]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SImage).Image(Art->Icon(Sp.Icon, 82.f))]
				]
			]
		];
	}
	MapBoard = Board(Cards);
	MapBoard->SetVisibility(EVisibility::Collapsed);
	if (FParse::Param(FCommandLine::Get(), TEXT("HuntMaps"))) PickMap(false, Toggle);
	HelpBoard->SetVisibility(FParse::Param(FCommandLine::Get(), TEXT("HuntHelp")) || (bNew && !FString(FCommandLine::Get()).Contains(TEXT("-Hunt"))) ? EVisibility::Visible : EVisibility::Collapsed);

	Wardrobe = Board(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[SNew(SHuntWardrobe, Art)] + SVerticalBox::Slot().AutoHeight().Padding(0, 16, 0, 0).HAlign(HAlign_Left)[Button(TEXT("Back"), EIcon::Paw, [this, Toggle] { Toggle(Wardrobe); })]);
	const bool bDressing = FParse::Param(FCommandLine::Get(), TEXT("HuntWardrobe"));
	Wardrobe->SetVisibility(bDressing ? EVisibility::Visible : EVisibility::Collapsed);
	Menu = SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(90, 0, 0, 0)
		[
			SAssignNew(Buttons, SVerticalBox).Visibility(bDressing ? EVisibility::Collapsed : EVisibility::Visible)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 16)[SNew(SBox).WidthOverride(520).HeightOverride(267)[SNew(SImage).Image(Art->Brush("T_Logo"))]]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4)[Button(TEXT("Play with computers"), EIcon::Paw, [this, Toggle] { PickMap(false, Toggle); })]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4)[Button(TEXT("Host a game for friends"), EIcon::Star, [this, Toggle] { PickMap(true, Toggle); })]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4)[Button(TEXT("Join a friend"), EIcon::Friends, [this, Toggle] { Toggle(JoinBoard); })]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4)[Button(TEXT("Wardrobe"), EIcon::Hunter, [this, Toggle] { Toggle(Wardrobe); })]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4)[Button(TEXT("Learn to play"), EIcon::Eye, [this, Toggle] { Toggle(HelpBoard); })]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4)[Button(TEXT("Settings"), EIcon::Aim, [this, Toggle] { Toggle(SettingsBoard); })]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4)[Button(TEXT("Credits"), EIcon::Star, [this, Toggle] { Toggle(CreditsBoard); })]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4)[Button(TEXT("Quit"), EIcon::Drop, [this] { UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false); })]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0, 0, 90, 0)[JoinBoard.ToSharedRef()]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0, 0, 90, 0)[HelpBoard.ToSharedRef()]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0, 0, 90, 0)[SettingsBoard.ToSharedRef()]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0, 0, 90, 0)[CreditsBoard.ToSharedRef()]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0, 0, 40, 0)[Wardrobe.ToSharedRef()]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0, 0, 60, 0)[MapBoard.ToSharedRef()]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 24, 16)[Text(TEXT("Early test version 14.1"), 12, Tan)];
	GEngine->GameViewport->AddViewportWidgetContent(Menu.ToSharedRef(), 10);
	const FString Problem = HuntSteam::TakeProblem();
	static FString Straight;   // -HuntJoin=CODE joins a friend at once
	if (Straight.IsEmpty() && FParse::Value(FCommandLine::Get(), TEXT("HuntJoin="), Straight)) { Toggle(JoinBoard); Join(Straight); }
	if (!Problem.IsEmpty()) { Toggle(JoinBoard); Status->SetText(FText::FromString(Problem)); }
	bShowMouseCursor = true;
	SetInputMode(FInputModeUIOnly());
}

void AMenuPlayerController::PickMap(bool bHost, TFunction<void(TSharedPtr<SWidget>&)> Toggle)
{
	// The two buttons share one board: a second press on the same button closes it.
	if (MapBoard->GetVisibility() != EVisibility::Visible || bHosting == bHost) Toggle(MapBoard);
	bHosting = bHost;
	bLan = !HuntSteam::Ready();
	MapTitle->SetText(FText::FromString(!bHost ? TEXT("Play on which map?") : bLan ? TEXT("Host on this Wi-Fi (Steam is not open)") : TEXT("Host on which map?")));
}

void AMenuPlayerController::Join(const FString& Typed)
{
	const FString To = HuntSteam::Address(Typed);
	const bool bNeedsSteam = To.StartsWith(TEXT("steam."));
	const TCHAR* Say = Typed.TrimStartAndEnd().IsEmpty() ? TEXT("Type the code first.") : To.IsEmpty() ? TEXT("That code is not right. Check it with the host.")
		: bNeedsSteam && !HuntSteam::Ready() ? TEXT("Start Steam first, then open this game again.") : To == HuntSteam::Address(HuntSteam::MyCode()) && !FParse::Param(FCommandLine::Get(), TEXT("HuntSelf")) ? TEXT("That is your own code. Send it to your friends.") : TEXT("Connecting. This can take half a minute...");
	Status->SetText(FText::FromString(Say));
	if (FCString::Strncmp(Say, TEXT("Connecting"), 10) != 0) return;
	UE_LOG(LogHunt, Log, TEXT("Joining %s"), bNeedsSteam ? TEXT("through Steam") : *To);
	ClientTravel(To, TRAVEL_Absolute);
}

void AMenuPlayerController::ListHosts()
{
	const TArray<HuntSteam::FHost> Found = HuntSteam::FriendsHosting();
	FString Now;
	for (const HuntSteam::FHost& H : Found) Now += H.Name + H.Address + H.Map;
	UHuntArt* Art = UHuntArt::Get(this);
	if (Now == ShownHosts || !Art) return;
	ShownHosts = Now;
	Hosts->ClearChildren();
	for (const HuntSteam::FHost& H : Found)
		Hosts->AddSlot().AutoHeight().Padding(0, 0, 0, 12)
		[
			SNew(SBox).HeightOverride(82).WidthOverride(500)
			[
				SNew(SButton).ButtonStyle(&Style).ContentPadding(FMargin(26, 0)).VAlign(VAlign_Center).OnClicked_Lambda([this, To = H.Address] { Join(To); return FReply::Handled(); })
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SImage).Image(Art->Icon(EIcon::Star, 46.f))]
					+ SHorizontalBox::Slot().VAlign(VAlign_Center).Padding(14, 0, 0, 4)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("Join ") + H.Name.Left(18))).Font(Fat(18)).ColorAndOpacity(FLinearColor(1.f, .95f, .84f))]
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(H.Map)).Font(FCoreStyle::GetDefaultFontStyle("Bold", 12)).ColorAndOpacity(FLinearColor(1.f, .86f, .66f))]
					]
				]
			]
		];
}

/** A hunter and an animal in front of the camera, wearing what the wardrobe says. They turn slowly. */
void AMenuPlayerController::DressStands()
{
	const bool bOpen = Wardrobe && Wardrobe->GetVisibility() == EVisibility::Visible && PlayerCameraManager;
	const EWild Kind = EWild(SHuntWardrobe::Animal);
	if (!bOpen || StandShows != SHuntWardrobe::Animal) { for (TObjectPtr<AHuntCharacter>& C : Stands) if (C) { C->Destroy(); C = nullptr; } StandShows = -1; }
	if (!bOpen) return;
	const FRotator Way(0, PlayerCameraManager->GetCameraRotation().Yaw, 0);
	const FVector Eye = PlayerCameraManager->GetCameraLocation(), Ahead = Way.Vector(), Right = FRotationMatrix(Way).GetUnitAxis(EAxis::Y);
	const FSpecies& Sp = WildRig::Species(Kind);
	for (int32 i = 0; i < 2; ++i)
	{
		const float Half = i ? Sp.Half : 92.f, Far = i ? 640.f + Sp.Radius : 600.f;
		FVector At = Eye + Ahead * Far - Right * (i ? 210.f : 440.f);
		At.Z = AWildWorld::Height(At.X, At.Y) + Half + 2.f;
		if (!Stands[i])
		{
			FActorSpawnParameters P;
			P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Stands[i] = GetWorld()->SpawnActor<AHuntCharacter>(i ? AAnimalCharacter::ClassFor(Kind) : AHunterCharacter::StaticClass(), At, FRotator::ZeroRotator, P);
			if (!Stands[i]) continue;
			Stands[i]->GetCharacterMovement()->DisableMovement();
			Stands[i]->SetActorEnableCollision(false);
		}
		const int32 Look = i ? HuntLooks::MyFur(Kind) : HuntLooks::MyOutfit();
		if (Stands[i]->LookNow() != Look) Stands[i]->SetLook(Look);
		Stands[i]->SetActorLocationAndRotation(At, FRotator(0, Way.Yaw + 180.f + 50.f * FMath::Sin(GetWorld()->GetTimeSeconds() * .7f + i), 0));
	}
	StandShows = SHuntWardrobe::Animal;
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
	if (Hosts && GetWorld()->GetRealTimeSeconds() > NextList) { NextList = GetWorld()->GetRealTimeSeconds() + 2.f; ListHosts(); }
	DressStands();
	AActor* View = AWildWorld::Get(this);
	if (View && GetViewTarget() != View) SetViewTarget(View);
}

void AMenuPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Menu && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
	Menu.Reset(); Wardrobe.Reset(); Buttons.Reset(); JoinBoard.Reset(); HelpBoard.Reset(); MapBoard.Reset(); MapTitle.Reset(); Hosts.Reset();
	Super::EndPlay(Reason);
}
