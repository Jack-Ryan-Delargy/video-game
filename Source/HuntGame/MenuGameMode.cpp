#include "MenuGameMode.h"
#include "ForestWorld.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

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
	if (!IsLocalController() || !GEngine || !GEngine->GameViewport) return;
	auto Font = [](const char* Weight, int32 Size) { return FCoreStyle::GetDefaultFontStyle(Weight, Size); };
	const FLinearColor Cream(1.f, .93f, .8f);
	auto Button = [&](const TCHAR* Label, TFunction<void()> Do)
	{
		return SNew(SButton).ContentPadding(FMargin(20, 12)).ButtonColorAndOpacity(FLinearColor(.75f, .27f, .06f))
			.OnClicked_Lambda([Do] { Do(); return FReply::Handled(); })
			[SNew(STextBlock).Text(FText::FromString(Label)).Font(Font("Bold", 18)).ColorAndOpacity(Cream)];
	};
	Menu = SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(FMargin(90, 0))
	[
		SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.03f, .02f, .015f, .8f)).Padding(FMargin(40, 34))
		[
			SNew(SBox).WidthOverride(430)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("Hunters vs Animals"))).Font(Font("Bold", 32)).ColorAndOpacity(Cream)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 26)[SNew(STextBlock).Text(FText::FromString(TEXT("First chase: early test version"))).Font(Font("Regular", 14)).ColorAndOpacity(FLinearColor(.75f, .7f, .62f))]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)[Button(TEXT("Play alone with computer players"), [this] { Open(TEXT("/Game/Maps/Forest")); })]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)[Button(TEXT("Host a game for friends"), [this] { Open(TEXT("/Game/Maps/Forest?listen")); })]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 24, 0, 6)[SNew(STextBlock).Text(FText::FromString(TEXT("Join a friend: type the address on their screen"))).Font(Font("Regular", 14)).ColorAndOpacity(Cream)]
				+ SVerticalBox::Slot().AutoHeight()[SAssignNew(Address, SEditableTextBox).Font(Font("Regular", 18)).HintText(FText::FromString(TEXT("192.168.1.20"))).Padding(FMargin(10, 8))]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)[Button(TEXT("Join"), [this] {
					const FString To = Address->GetText().ToString().TrimStartAndEnd();
					if (To.IsEmpty()) { Status->SetText(FText::FromString(TEXT("Type an address first."))); return; }
					Status->SetText(FText::FromString(TEXT("Connecting...")));
					ClientTravel(To, TRAVEL_Absolute);
				})]
				+ SVerticalBox::Slot().AutoHeight()[SAssignNew(Status, STextBlock).Font(Font("Regular", 14)).ColorAndOpacity(FLinearColor(1.f, .6f, .3f))]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 24, 0, 0)[Button(TEXT("Quit"), [this] { UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false); })]
			]
		]
	];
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
	Menu.Reset();
	Super::EndPlay(Reason);
}
