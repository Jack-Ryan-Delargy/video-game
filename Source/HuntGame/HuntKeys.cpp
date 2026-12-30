#include "HuntKeys.h"
#include "HuntGame.h"
#include "HuntPrefs.h"
#include "LowPoly.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SViewport.h"
#include "GameFramework/InputSettings.h"
#include "GameFramework/PlayerInput.h"
#include "Misc/ConfigCacheIni.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

struct FKeyRow { const TCHAR* Id; const TCHAR* What; const TCHAR* Input; float Axis; FKey Usual; };
static constexpr int32 ActCount = int32(EAct::Count);

/** In the order of EAct. Axis is 0 for things that are pressed. */
static const FKeyRow& KeyRow(int32 i)
{
	static const FKeyRow Rows[ActCount] = {
		{TEXT("Forward"), TEXT("Walk forward"), TEXT("Forward"), 1.f, EKeys::W}, {TEXT("Back"), TEXT("Walk back"), TEXT("Forward"), -1.f, EKeys::S},
		{TEXT("Left"), TEXT("Walk left"), TEXT("Right"), -1.f, EKeys::A}, {TEXT("Right"), TEXT("Walk right"), TEXT("Right"), 1.f, EKeys::D},
		{TEXT("Jump"), TEXT("Jump, swing or glide"), TEXT("Jump"), 0.f, EKeys::SpaceBar}, {TEXT("Sprint"), TEXT("Run"), TEXT("Sprint"), 0.f, EKeys::LeftShift},
		{TEXT("Sneak"), TEXT("Sneak, lie low or dive"), TEXT("Sneak"), 0.f, EKeys::LeftControl}, {TEXT("Interact"), TEXT("Catch, climb, pick locks"), TEXT("Interact"), 0.f, EKeys::E},
		{TEXT("Fire"), TEXT("Shoot or shove"), TEXT("Fire"), 0.f, EKeys::LeftMouseButton}, {TEXT("Zoom"), TEXT("Scope"), TEXT("Zoom"), 0.f, EKeys::RightMouseButton},
		{TEXT("Trick"), TEXT("Trick, trap or teleport"), TEXT("Trick"), 0.f, EKeys::Q}, {TEXT("Special"), TEXT("Freeze lava, or swap trick"), TEXT("SwitchTrick"), 0.f, EKeys::R},
		{TEXT("Taunt"), TEXT("Taunt, or smoke bomb"), TEXT("Taunt"), 0.f, EKeys::G}, {TEXT("Spectate"), TEXT("Watch others when caged"), TEXT("Spectate"), 0.f, EKeys::F},
		{TEXT("Shop"), TEXT("Open the shop"), TEXT("Shop"), 0.f, EKeys::CapsLock}, {TEXT("Scores"), TEXT("Scores"), TEXT("Scores"), 0.f, EKeys::Tab},
		{TEXT("Team"), TEXT("Choose a team"), TEXT("SwitchTeam"), 0.f, EKeys::T}, {TEXT("Swap"), TEXT("Swap guns"), TEXT("SwapGun"), 0.f, EKeys::X},
		{TEXT("Item1"), TEXT("Use what is in slot 1"), TEXT("Item1"), 0.f, EKeys::One}, {TEXT("Item2"), TEXT("Use what is in slot 2"), TEXT("Item2"), 0.f, EKeys::Two}, {TEXT("Item3"), TEXT("Use what is in slot 3"), TEXT("Item3"), 0.f, EKeys::Three}};
	return Rows[i];
}

static FKey MyKeys[ActCount];
static bool bKeysRead = false;

static void ApplyKeys()
{
	UInputSettings* In = UInputSettings::GetInputSettings();
	if (!In) return;
	auto Used = [](const FKey& K) { for (const FKey& M : MyKeys) if (M == K) return true; return false; };
	for (int32 i = 0; i < ActCount; ++i)
	{
		const FKeyRow& R = KeyRow(i);
		const FName Name(R.Input);
		if (R.Axis)
		{
			TArray<FInputAxisKeyMapping> Old;
			In->GetAxisMappingByName(Name, Old);
			for (const FInputAxisKeyMapping& M : Old) if (!M.Key.IsGamepadKey() && M.Scale * R.Axis > 0.f) In->RemoveAxisMapping(M, false);
			In->AddAxisMapping(FInputAxisKeyMapping(Name, MyKeys[i], R.Axis), false);
		}
		else
		{
			TArray<FInputActionKeyMapping> Old;
			In->GetActionMappingByName(Name, Old);
			for (const FInputActionKeyMapping& M : Old) if (!M.Key.IsGamepadKey()) In->RemoveActionMapping(M, false);
			In->AddActionMapping(FInputActionKeyMapping(Name, MyKeys[i]), false);
		}
	}
	// Second keys, for as long as nobody wants them for something else.
	struct FSpare { const TCHAR* Input; FKey Key; };
	for (const FSpare& S : {FSpare{TEXT("Sneak"), EKeys::C}, FSpare{TEXT("SwapGun"), EKeys::MouseScrollUp}, FSpare{TEXT("SwapGun"), EKeys::MouseScrollDown}, FSpare{TEXT("TurnSlower"), EKeys::Left}, FSpare{TEXT("TurnSlower"), EKeys::LeftBracket}, FSpare{TEXT("TurnFaster"), EKeys::Right}, FSpare{TEXT("TurnFaster"), EKeys::RightBracket}})
	{
		const FInputActionKeyMapping M(FName(S.Input), S.Key);
		In->RemoveActionMapping(M, false);
		if (!Used(S.Key)) In->AddActionMapping(M, false);
	}
	In->ForceRebuildKeymaps();
}

void HuntKeys::Load()
{
	if (!bKeysRead)
	{
		bKeysRead = true;
		for (int32 i = 0; i < ActCount; ++i)
		{
			FString Saved;
			MyKeys[i] = KeyRow(i).Usual;
			if (GConfig->GetString(TEXT("HuntKeys"), KeyRow(i).Id, Saved, HuntPrefs::File()) && FKey(*Saved).IsValid() && Allowed(FKey(*Saved))) MyKeys[i] = FKey(*Saved);
		}
		ApplyKeys();
	}
}

static void SaveKeys()
{
	for (int32 i = 0; i < ActCount; ++i) GConfig->SetString(TEXT("HuntKeys"), KeyRow(i).Id, *MyKeys[i].ToString(), HuntPrefs::File());
	GConfig->Flush(false, HuntPrefs::File());
	ApplyKeys();
}

FKey HuntKeys::Get(EAct Act) { Load(); return MyKeys[int32(Act)]; }
bool HuntKeys::Allowed(FKey Key) { return Key.IsValid() && !Key.IsGamepadKey() && !Key.IsAxis1D() && Key != EKeys::Escape && Key != EKeys::Enter && Key != EKeys::LeftCommand && Key != EKeys::RightCommand; }

void HuntKeys::Set(EAct Act, FKey Key)
{
	Load();
	if (!Allowed(Key)) return;
	FKey& Mine = MyKeys[int32(Act)];
	for (FKey& Other : MyKeys) if (Other == Key) Other = Mine;
	Mine = Key;
	SaveKeys();
}

void HuntKeys::Reset()
{
	Load();
	for (int32 i = 0; i < ActCount; ++i) MyKeys[i] = KeyRow(i).Usual;
	SaveKeys();
}

FString HuntKeys::Name(EAct Act)
{
	const FKey K = Get(Act);
	static const TMap<FKey, FString> Short = {{EKeys::LeftMouseButton, TEXT("Click")}, {EKeys::RightMouseButton, TEXT("R. click")}, {EKeys::MiddleMouseButton, TEXT("M. click")}, {EKeys::ThumbMouseButton, TEXT("Mouse 4")}, {EKeys::ThumbMouseButton2, TEXT("Mouse 5")},
		{EKeys::MouseScrollUp, TEXT("Wheel up")}, {EKeys::MouseScrollDown, TEXT("Wheel dn")}, {EKeys::SpaceBar, TEXT("Space")}, {EKeys::LeftShift, TEXT("Shift")}, {EKeys::RightShift, TEXT("R. Shift")}, {EKeys::LeftControl, TEXT("Ctrl")}, {EKeys::RightControl, TEXT("R. Ctrl")},
		{EKeys::LeftAlt, TEXT("Alt")}, {EKeys::RightAlt, TEXT("R. Alt")}, {EKeys::CapsLock, TEXT("Caps")}, {EKeys::BackSpace, TEXT("Back")}, {EKeys::PageUp, TEXT("Pg up")}, {EKeys::PageDown, TEXT("Pg dn")}};
	if (const FString* S = Short.Find(K)) return *S;
	return K.GetDisplayName(false).ToString().Left(9);
}

const TCHAR* HuntKeys::What(EAct Act) { return KeyRow(int32(Act)).What; }

FString HuntKeys::Fill(const FString& Text)
{
	if (!Text.Contains(TEXT("{"))) return Text;
	FString Out = Text;
	for (int32 i = 0; i < ActCount; ++i) Out.ReplaceInline(*FString::Printf(TEXT("{%s}"), KeyRow(i).Id), *Name(EAct(i)), ESearchCase::CaseSensitive);
	return Out;
}

void HuntKeys::TestClicks(UWorld* World)
{
	static TArray<FString> Steps;
	static bool bRead = false;
	if (!bRead)
	{
		bRead = true;
		FString Line;
		if (FParse::Value(FCommandLine::Get(), TEXT("HuntClicks="), Line)) Line.ParseIntoArray(Steps, TEXT("+"));
	}
	if (!Steps.Num() || !GEngine->GameViewport || !GEngine->GameViewport->GetGameViewportWidget()) return;
	TArray<FString> P;
	Steps[0].ParseIntoArray(P, TEXT("_"));
	if (P.Num() < 3 || World->GetTimeSeconds() < FCString::Atof(*P[0])) return;
	FSlateApplication& App = FSlateApplication::Get();
	const FGeometry View = GEngine->GameViewport->GetGameViewportWidget()->GetCachedGeometry();
	auto At = [&](int32 i) { return FVector2D(View.LocalToAbsolute(View.GetLocalSize() * FVector2D(FCString::Atof(*P[i]), FCString::Atof(*P[i + 1])))); };
	static FVector2D Last(0, 0);
	auto Event = [&](FVector2D To, bool bDown, FKey Key) { FPointerEvent E(0, To, Last, bDown ? TSet<FKey>{EKeys::LeftMouseButton} : TSet<FKey>{}, Key, 0.f, FModifierKeysState()); Last = To; return E; };
	if (P[1] == TEXT("k"))
	{
		const FKeyEvent E(FKey(*P[2]), FModifierKeysState(), 0, false, 0, 0);
		App.ProcessKeyDownEvent(E);
		App.ProcessKeyUpEvent(E);
	}
	else if (P.Num() >= 4)
	{
		App.ProcessMouseMoveEvent(Event(At(2), false, EKeys::Invalid));
		App.ProcessMouseButtonDownEvent(nullptr, Event(At(2), true, EKeys::LeftMouseButton));
		if (P.Num() >= 6) for (int32 i = 1; i <= 8; ++i) App.ProcessMouseMoveEvent(Event(FMath::Lerp(At(2), At(4), i / 8.), true, EKeys::Invalid));
		App.ProcessMouseButtonUpEvent(Event(Last, false, EKeys::LeftMouseButton));
	}
	UE_LOG(LogHunt, Log, TEXT("Test click %s"), *Steps[0]);
	Steps.RemoveAt(0);
}

// ---- The board

static FButtonStyle KeyButton, KeyWaiting;   // widgets keep a pointer to these

void SHuntKeys::Construct(const FArguments& Args, UHuntArt* Art, bool bInGame)
{
	bGame = bInGame;
	const FLinearColor Dark(.045f, .018f, .009f), Cream(1.f, .87f, .66f);
	KeyButton = FButtonStyle().SetNormal(*Art->Brush("T_Key", .36f)).SetHovered(*Art->Brush("T_Key", .36f, FLinearColor(1.f, .8f, .35f))).SetPressed(*Art->Brush("T_Key", .36f, FLinearColor(.75f, .5f, .2f))).SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
	KeyWaiting = KeyButton;
	KeyWaiting.SetNormal(*Art->Brush("T_Key", .36f, FLinearColor(1.f, .45f, .1f)));
	KeyWaiting.SetHovered(KeyWaiting.Normal);
	TSharedRef<SHorizontalBox> Columns = SNew(SHorizontalBox);
	const int32 Rows = (ActCount + 1) / 2;
	for (int32 c = 0; c < 2; ++c)
	{
		TSharedRef<SVerticalBox> Column = SNew(SVerticalBox);
		for (int32 i = c * Rows; i < FMath::Min(ActCount, (c + 1) * Rows); ++i)
		{
			const EAct Act = EAct(i);
			Column->AddSlot().AutoHeight().Padding(0, 4)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride(124).HeightOverride(42)
					[
						SNew(SButton).ButtonStyle(&KeyButton).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(4, 0, 4, 3))
						.OnClicked_Lambda([this, Act] { Waiting = Act; return FReply::Handled().SetUserFocus(AsShared(), EFocusCause::SetDirectly); })
						[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Black", 13)).ColorAndOpacity_Lambda([this, Act, Dark] { return FSlateColor(Waiting == Act ? FLinearColor(.75f, .12f, .01f) : Dark); })
							.Text_Lambda([this, Act] { return FText::FromString(Waiting == Act ? FString(TEXT("Press a key")) : HuntKeys::Name(Act)); })]
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14, 0, 0, 3)[SNew(SBox).WidthOverride(c ? 270 : 260)[SNew(STextBlock).Text(FText::FromString(HuntKeys::What(Act))).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(Cream)]]
			];
		}
		if (c) Column->AddSlot().AutoHeight().Padding(0, 4).HAlign(HAlign_Left)
		[
			SNew(SBox).HeightOverride(42)
			[
				SNew(SButton).ButtonStyle(&KeyButton).IsFocusable(false).VAlign(VAlign_Center).ContentPadding(FMargin(16, 0, 16, 3)).OnClicked_Lambda([this] { Waiting = EAct::Count; HuntKeys::Reset(); return FReply::Handled(); })
				[SNew(STextBlock).Text(FText::FromString(TEXT("Put the usual keys back"))).Font(FCoreStyle::GetDefaultFontStyle("Black", 13)).ColorAndOpacity(Dark)]
			]
		];
		Columns->AddSlot().AutoWidth()[Column];
	}
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[SNew(STextBlock).Text(FText::FromString(TEXT("Click a key, then press the new one. Two actions that want the same key swap."))).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(FLinearColor(.72f, .52f, .34f))]
		+ SVerticalBox::Slot().AutoHeight()[Columns]
	];
}

FReply SHuntKeys::Take(FKey Key)
{
	if (Key != EKeys::Escape && !HuntKeys::Allowed(Key)) return FReply::Handled();
	if (Key != EKeys::Escape) HuntKeys::Set(Waiting, Key);
	Waiting = EAct::Count;
	if (bGame) FSlateApplication::Get().SetAllUserFocusToGameViewport();
	return FReply::Handled();
}

FReply SHuntKeys::OnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) { return IsWaiting() ? Take(Event.GetKey()) : FReply::Unhandled(); }
FReply SHuntKeys::OnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) { return IsWaiting() ? Take(Event.GetEffectingButton()) : FReply::Unhandled(); }
