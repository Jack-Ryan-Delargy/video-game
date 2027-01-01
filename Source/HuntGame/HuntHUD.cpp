#include "HuntHUD.h"
#include "HuntLooks.h"
#include "HuntLesson.h"
#include "HuntEscape.h"
#include "HideShow.h"
#include "AnimalCharacter.h"
#include "WildWorld.h"
#include "HunterCharacter.h"
#include "HuntItems.h"
#include "HuntCamp.h"
#include "HuntPlayerController.h"
#include "HuntState.h"
#include "HuntGameMode.h"
#include "HuntKeys.h"
#include "LowPoly.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

static const FLinearColor HudCream(1.f, .87f, .66f), HuntOrange(1.f, .24f, .03f), DeerGreen(.36f, .74f, .12f), Blue(.12f, .68f, .9f), HudDim(.56f, .44f, .31f), Gold(1.f, .58f, .06f), Ink(.012f, .006f, .004f);
/** How far the compass pushes down what is in the middle at the top. */
static constexpr float Under = 72.f;

AHuntHUD::AHuntHUD()
{
	static ConstructorHelpers::FObjectFinder<UFont> Found(TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	BaseFont = Found.Object;
}

/** The icon of the animal on this map. */
static FString KeyFor(EAct Act) { return HuntKeys::Name(Act); }
static EIcon Beast() { return WildRig::Species(AWildWorld::Kind).Icon; }
static EIcon Face(const AAnimalCharacter* A) { return A ? A->Species().Icon : Beast(); }

// ---- Drawing tools. All positions are for a screen 1080 high.

static FSlateFontInfo FontFor(float Pixels, bool bBold) { return FCoreStyle::GetDefaultFontStyle(bBold ? "Black" : "Bold", FMath::Max(6, FMath::RoundToInt32(Pixels))); }

FString HuntWords(const UObject* Context, const FString& Str)
{
	if (AWildWorld::Kind != EWild::Ruins) return Str;
	static const TPair<const TCHAR*, const TCHAR*> Pairs[] = {{TEXT("An animal"), TEXT("A dragon")}, {TEXT("Animal"), TEXT("Dragon")}, {TEXT("animal"), TEXT("dragon")}, {TEXT("Hunter"), TEXT("Wizard")}, {TEXT("hunter"), TEXT("wizard")}, {TEXT("dart gun"), TEXT("magic staff")}, {TEXT("Dart"), TEXT("Spell")}, {TEXT("dart"), TEXT("spell")}, {TEXT("Net trap"), TEXT("Teleport")}, {TEXT("Extra trap"), TEXT("Extra teleport")}, {TEXT("Throw gun"), TEXT("Throw staff")}};
	const AGameStateBase* GS = Context->GetWorld()->GetGameState();
	FString Out = Str;
	for (const auto& P : Pairs)
	{
		if (!Out.Contains(P.Key, ESearchCase::CaseSensitive)) continue;
		bool bName = false;   // somebody may be called Hunter
		if (GS) for (const APlayerState* Who : GS->PlayerArray) bName |= Who && Who->GetPlayerName().Contains(P.Key, ESearchCase::CaseSensitive) && Str.Contains(Who->GetPlayerName().Left(22));
		if (!bName) Out.ReplaceInline(P.Key, P.Value, ESearchCase::CaseSensitive);
	}
	return Out;
}

float AHuntHUD::Wide(const FString& Str, float Size, bool bBold) const
{
	return FSlateApplication::IsInitialized() ? FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Words(Str), FontFor(Size * S, bBold)).X / S : 0.f;
}

void AHuntHUD::Text(const FString& Str, float X, float Y, float Size, FLinearColor Color, bool bCenter, bool bBold, bool bOutline)
{
	FSlateFontInfo Font = FontFor(Size * S, bBold);
	if (bCenter) X -= Wide(Str, Size, bBold) * .5f;
	if (bOutline) Font.OutlineSettings = FFontOutlineSettings(FMath::Max(1, FMath::RoundToInt32(Size * S * .11f)), Ink.CopyWithNewOpacity(Color.A));
	FCanvasTextItem Item(FVector2D(X * S, Y * S), FText::FromString(Words(Str)), BaseFont, Color);
	Item.SlateFontInfo = Font;   // the exact size, instead of a scaled one
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void AHuntHUD::Shade(float X, float Y, float W1, float H1, FLinearColor Color)
{
	FCanvasTileItem T(FVector2D(X, Y) * S, FVector2D(W1, H1) * S, Color);
	T.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(T);
}

void AHuntHUD::Picture(FName Name, float X, float Y, float W1, float H1, FLinearColor Color, FVector2D UV0, FVector2D UV1)
{
	const UTexture2D* T = UHuntArt::Get(this)->Picture(Name);
	if (!T || !T->GetResource()) return;
	FCanvasTileItem Item(FVector2D(X, Y) * S, T->GetResource(), FVector2D(W1, H1) * S, UV0, UV1, Color);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void AHuntHUD::Box(FName Name, float X, float Y, float W1, float H1, float Corner, float Border, FLinearColor Color)
{
	Corner = FMath::Min3(Corner, W1 * .5f, H1 * .5f);
	const float Xs[] = {X, X + Corner, X + W1 - Corner, X + W1}, Ys[] = {Y, Y + Corner, Y + H1 - Corner, Y + H1};
	const UTexture2D* T = UHuntArt::Get(this)->Picture(Name);
	const float Tall = T ? FMath::Min(.5f, Border * T->GetSizeX() / T->GetSizeY()) : Border;
	const float U[] = {0, Border, 1 - Border, 1}, V[] = {0, Tall, 1 - Tall, 1};
	for (int32 i = 0; i < 3; ++i) for (int32 j = 0; j < 3; ++j)
		if (Xs[i + 1] - Xs[i] > .5f && Ys[j + 1] - Ys[j] > .5f) Picture(Name, Xs[i], Ys[j], Xs[i + 1] - Xs[i], Ys[j + 1] - Ys[j], Color, FVector2D(U[i], V[j]), FVector2D(U[i + 1], V[j + 1]));
}

void AHuntHUD::Board(float X, float Y, float W1, float H1) { Box("T_Panel", X, Y, W1, H1, 46.f, .24f); }
void AHuntHUD::Pill(float X, float Y, float W1, float H1, float Alpha) { Box("T_Pill", X, Y, W1, H1, H1 * .5f, .25f, FLinearColor(1, 1, 1, Alpha)); }

void AHuntHUD::Icon(EIcon Which, float X, float Y, float Size, FLinearColor Color)
{
	if (AWildWorld::Kind == EWild::Ruins) Which = Which == EIcon::Hunter ? EIcon::Wizard : Which == EIcon::Dart ? EIcon::Spell : Which == EIcon::Net ? EIcon::Blink : Which;
	const int32 N = int32(Which);
	Picture("T_Icons", X - Size * .5f, Y - Size * .5f, Size, Size, Color, FVector2D(N % 4 * .25f, float(N / 4) / IconRows), FVector2D((N % 4 + 1) * .25f, float(N / 4 + 1) / IconRows));
}

void AHuntHUD::Bar(float X, float Y, float W1, float H1, float Fraction, FLinearColor Color)
{
	Box("T_BarFrame", X, Y, W1, H1, H1 * .5f, .25f);
	const float Edge = H1 * .19f, Long = FMath::Max(H1 - Edge * 2, (W1 - Edge * 2) * FMath::Clamp(Fraction, 0.f, 1.f));
	if (Fraction > .01f) Box("T_BarFill", X + Edge, Y + Edge, Long, H1 - Edge * 2, H1 * .5f - Edge, .25f, Color);
}

float AHuntHUD::Key(const FString& Label, float X, float Y, float Size)
{
	const float Long = FMath::Max(Size, Wide(Label, Size * .38f, true) + Size * .56f);
	Box("T_Key", X, Y, Long, Size, Size * .36f, .36f);
	Text(Label, X + Long * .5f, Y + Size * .17f, Size * .38f, FLinearColor(.045f, .018f, .009f), true, true, false);
	return Long;
}

void AHuntHUD::Prompt(const FString& KeyName, const FString& Str, float Y, FLinearColor Color)
{
	const float KeyWide = FMath::Max(50.f, Wide(KeyName, 19.f, true) + 28.f), Long = KeyWide + 16.f + Wide(Str, 20.f, true), X = (W - Long) * .5f;
	Pill(X - 26, Y - 8, Long + 56, 66, 1.f);
	Key(KeyName, X, Y, 50);
	Text(Str, X + KeyWide + 16, Y + 8, 20, Color);
}

void AHuntHUD::Banner(const FString& Str, float Y, float Size, FLinearColor Color, EIcon Which)
{
	const float Long = Wide(Str, Size, true), High = Size * 2.3f;
	Pill(W * .5f - Long * .5f - High, Y, Long + High * 1.6f, High, 1.f);
	Icon(Which, W * .5f - Long * .5f - High * .42f, Y + High * .5f, High * .8f, Color);
	Text(Str, W * .5f - Long * .5f + High * .08f, Y + High * .5f - Size * .78f, Size, Color);
}

/** A square with what a button does, darkened from the top while it recharges. */
void AHuntHUD::Slot(float X, float Y, EIcon Which, const FString& KeyName, const FString& Label, float Ready, FLinearColor Color, int32 Count)
{
	Box("T_Panel", X, Y, 112, 112, 34, .24f);
	const bool bReady = Ready >= 1.f && Count != 0;
	Icon(Which, X + (Count < 0 ? 56 : 46), Y + (Count < 0 ? 53 : 46), Count < 0 ? 76 : 60, bReady ? Color : FLinearColor(.17f, .13f, .11f));
	if (Ready < 1.f) Bar(X + 14, Y + 82, 84, 18, Ready, Blue);
	if (Count >= 0) Text(FString::Printf(TEXT("x%d"), Count), X + 66, Y + 62, 19, HudCream);
	Text(Label, X + 56, Y - 30, 14, bReady ? HudCream : HudDim, true);
	const float Long = FMath::Max(40.f, Wide(KeyName, 15.2f, true) + 22.4f);
	Key(KeyName, X + 56 - Long * .5f, Y + 100, 40);
}

// ---- Screens

void AHuntHUD::DrawHUD()
{
	Super::DrawHUD();
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	const AHuntPlayerController* PC = Cast<AHuntPlayerController>(PlayerOwner);
	static const bool bPhotos = FParse::Param(FCommandLine::Get(), TEXT("HuntPhotos"));
	if (!Canvas || !GS || !PC || bPhotos || !UHuntArt::Get(this)) return;
	S = Canvas->SizeY / 1080.f;
	W = Canvas->SizeX / S;
	H = 1080.f;

	if (GS->Phase == EHuntPhase::Lobby) DrawLobby(); else DrawRound();
	if (GS->IsRoundRunning()) DrawFeel(Cast<AHuntCharacter>(PC->GetPawn()));
	float Y = GS->Phase == EHuntPhase::Hide && Cast<AHunterCharacter>(PC->GetPawn()) ? 28.f : 122.f + Under;   // below the beast meter
	if (const AHuntGameMode* GM = GetWorld()->GetAuthGameMode<AHuntGameMode>()) if (GM->Lesson) Y = 250.f;
	const float Now = GetWorld()->GetTimeSeconds();
	if (GS->Phase != EHuntPhase::Lobby && GS->Phase != EHuntPhase::Results)
		for (const AHuntGameState::FLine& L : GS->Feed)   // news, top right
		{
			const float Age = Now - L.Time;
			if (Age > 7.f) continue;
			const float Fade = FMath::Clamp(7.f - Age, 0.f, 1.f), Long = Wide(L.Text, 16, true), Slide = FMath::Square(FMath::Clamp(1.f - Age * 5.f, 0.f, 1.f)) * 80.f;
			Pill(W - Long - 74 + Slide, Y, Long + 48, 46, Fade);
			Text(L.Text, W - Long - 50 + Slide, Y + 9, 16, HudCream.CopyWithNewOpacity(Fade));
			Y += 52.f;
		}
	if (PC->bShowScores && GS->Phase != EHuntPhase::Lobby && GS->Phase != EHuntPhase::Results) DrawScores(340);
	if (PC->bAskLeave) DrawPause();
	else if (Now - PC->NoteAt < 2.2f) Text(PC->Note, W * .5f, 700, 22, Gold.CopyWithNewOpacity(FMath::Clamp((2.2f - (Now - PC->NoteAt)) * 2.f, 0.f, 1.f)), true);
	if (!PC->bAskLeave && Now - PC->SensitivityShown < 2.f) { Board(W * .5f - 320, 420, 640, 150); DrawTurning(462); }
}

void AHuntHUD::DrawTurning(float Y)
{
	const float Now = AHuntPlayerController::Sensitivity(), Low = AHuntPlayerController::MinSensitivity, High = AHuntPlayerController::MaxSensitivity;
	Text(TEXT("Mouse speed"), W * .5f, Y - 4, 20, HudCream, true);
	Key(TEXT("<"), W * .5f - 262, Y + 32, 46);
	Bar(W * .5f - 200, Y + 36, 330, 38, (Now - Low) / (High - Low), Blue);
	Text(FString::Printf(TEXT("%.2f"), Now), W * .5f + 168, Y + 38, 21, HudCream, true);
	Key(TEXT(">"), W * .5f + 212, Y + 32, 46);
}

void AHuntHUD::DrawPause()
{
	const bool bHost = PlayerOwner->HasAuthority();
	Shade(0, 0, W, H, FLinearColor(.02f, .01f, .005f, .6f));
	if (Cast<AHuntPlayerController>(PlayerOwner)->bKeys) return;
	const float Y = bHost ? 8 : 380, X = W * .5f - 340;
	Board(X - 60, Y, 800, bHost ? 632 : 310);
	Text(TEXT("The game goes on while this is open"), W * .5f, Y + 34, 16, HudDim, true);
	DrawTurning(Y + 78);
	float Y1 = Y + (bHost ? 192 : 204);
	if (bHost)
	{
		Text(TEXT("Go to another map now. Your friends come along."), W * .5f, Y1 - 6, 20, HudCream, true);
		for (int32 i = 0; i < WildCount; ++i)
		{
			const FSpecies& Sp = WildRig::Species(EWild(i));
			const bool bHere = EWild(i) == AWildWorld::Kind;
			const float X1 = X + 10 + (i % 2) * 350, Y2 = Y1 + 38 + (i / 2) * 76;
			Key(FString::FromInt(i + 1), X1, Y2, 50);
			Icon(Sp.Icon, X1 + 86, Y2 + 25, 52, bHere ? HudDim : DeerGreen);
			Text(Sp.MapTitle, X1 + 120, Y2 + 10, 19, HudCream);
		}
		Y1 += 38 + (WildCount + 1) / 2 * 76 + 2;
	}
	float X1 = X - 6;
	X1 += Key(TEXT("Y"), X1, Y1 + 12, 52) + 12; Text(TEXT("Leave the game"), X1, Y1 + 21, 19, HuntOrange);
	X1 = X + 258;
	X1 += Key(TEXT("K"), X1, Y1 + 12, 52) + 12; Text(TEXT("Change keys"), X1, Y1 + 21, 19, HudCream);
	X1 = X + 474;
	X1 += Key(TEXT("Esc"), X1, Y1 + 12, 52) + 12; Text(TEXT("Keep playing"), X1, Y1 + 21, 19, DeerGreen);
}

void AHuntHUD::Marker(const FVector& Where, EIcon Which, const FString& Name, FLinearColor Color)
{
	FVector Eye; FRotator Look;
	PlayerOwner->GetPlayerViewPoint(Eye, Look);
	const FVector P = Project(Where);
	float X = P.X / S, Y = P.Y / S;
	const bool bAhead = ((Where - Eye) | Look.Vector()) > 0.f;
	if (!bAhead || X < 70 || X > W - 70)
	{
		X = FRotator::NormalizeAxis((Where - Eye).Rotation().Yaw - Look.Yaw) < 0.f ? 70.f : W - 70.f;
		if (!bAhead) Y = H * .45f;
	}
	Y = FMath::Clamp(Y, 230.f + Under, H - 260.f);
	Icon(Which, X, Y - 26, 50, Color);
	Text(FString::Printf(TEXT("%s  %dm"), *Name, FMath::RoundToInt32(FVector::Dist2D(Eye, Where) / 100.f)), FMath::Clamp(X, 110.f, W - 110.f), Y, 15, Color, true);
}

void AHuntHUD::DrawScores(float Y)
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	TArray<AHuntPlayerState*> All;
	for (APlayerState* P : GS->PlayerArray) if (AHuntPlayerState* H1 = Cast<AHuntPlayerState>(P)) All.Add(H1);
	All.Sort([](const AHuntPlayerState& A, const AHuntPlayerState& B) { return A.Points > B.Points; });
	const float X = W * .5f - 410.f;
	const float Row = FMath::Min(50.f, 400.f / FMath::Max(1, All.Num())), Fit = Row / 50.f, Size = FMath::Max(14.f, 19.f * Fit);   // twelve still fit above the text at the bottom
	Board(X - 50, Y, 920, 130 + All.Num() * Row);
	Text(TEXT("Player"), X + 52, Y + 36, 16, HudDim);
	Text(TEXT("Catches"), X + 480, Y + 36, 16, HudDim, true); Text(TEXT("Rescues"), X + 610, Y + 36, 16, HudDim, true); Text(TEXT("Points"), X + 740, Y + 36, 16, HudDim, true);
	Y += 78;
	for (const AHuntPlayerState* P : All)
	{
		const bool bHunter = P->Team == EHuntTeam::Hunters, bMe = P == PlayerOwner->PlayerState;
		if (bMe) Pill(X - 16, Y - 3 * Fit, 850, 46 * Fit, 1.f);
		const FLinearColor Side = bHunter ? HuntOrange : DeerGreen;
		if (P->Team != EHuntTeam::None) Icon(bHunter ? EIcon::Hunter : Beast(), X + 20, Y + 20 * Fit, 44 * Fit, P->bOut ? HudDim : Side);
		Text(P->GetPlayerName().Left(22) + (P->bOut ? FString(P->bSoup ? TEXT("  (soup)") : TEXT("  (out)")) : FString()), X + 52, Y + 5 * Fit, Size, bMe ? FLinearColor::White : HudCream);
		Text(FString::FromInt(P->Catches), X + 480, Y + 5 * Fit, Size, HudCream, true); Text(FString::FromInt(P->Rescues), X + 610, Y + 5 * Fit, Size, HudCream, true); Text(FString::FromInt(P->Points), X + 740, Y + 5 * Fit, Size, Gold, true);
		Y += Row;
	}
}

void AHuntHUD::DrawLobby()
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	const AHuntPlayerState* Me = PlayerOwner->GetPlayerState<AHuntPlayerState>();
	const bool bHost = PlayerOwner->HasAuthority();
	if (GS->StartsAt < 0.f)   // between two rounds of a playlist: straight on, with no waiting screen
	{
		int32 Here = 0;
		for (const APlayerState* P : GS->PlayerArray) Here += !P->IsABot();
		Shade(0, 0, W, H, FLinearColor(.012f, .007f, .005f));
		Icon(Beast(), W * .5f, 380, 190, DeerGreen);
		Text(WildRig::Species(AWildWorld::Kind).MapTitle, W * .5f, 500, 58, HudCream, true);
		if (GS->Playlist.Num()) Text(FString::Printf(TEXT("Round %d of %d"), GS->PlayPos + 1, GS->Playlist.Num()), W * .5f, 596, 27, Gold, true);
		Text(FString::Printf(TEXT("Starting as soon as everyone is here (%d so far)"), Here), W * .5f, 660, 20, HudDim, true);
		return;
	}
	const float Logo = FMath::Min(600.f, W - 1380.f);
	if (Logo > 200.f) Picture("T_Logo", (W - Logo) * .5f, 30, Logo, Logo * .513f);

	Board(70, 34, 600, 560);
	Icon(EIcon::Friends, 130, 94, 60, HudCream);
	Text(TEXT("In the camp"), 172, 70, 28, HudCream);
	float Y = 152;
	int32 InCamp = 0, Seat = 0;
	for (const APlayerState* P : GS->PlayerArray) InCamp += Cast<AHuntPlayerState>(P) && !P->IsABot();
	Text(FString::Printf(TEXT("%d of 12"), InCamp), 640 - Wide(TEXT("12 of 12"), 19, true), 78, 19, HudDim);
	for (APlayerState* P : GS->PlayerArray)
	{
		const AHuntPlayerState* HP = Cast<AHuntPlayerState>(P);
		if (!HP || HP->IsABot()) continue;
		if (InCamp > 6)   // a big group: two columns
		{
			const float X = Seat / 6 ? 374.f : 94.f, Y2 = 152.f + Seat % 6 * 48.f;
			++Seat;
			if (HP == Me) Pill(X, Y2 - 6, 272, 50, 1.f);
			if (HP->Wish == EHuntTeam::None) { Icon(EIcon::Hunter, X + 24, Y2 + 19, 32, HuntOrange); Icon(Beast(), X + 54, Y2 + 19, 32, DeerGreen); }
			else Icon(HP->Wish == EHuntTeam::Hunters ? EIcon::Hunter : Beast(), X + 39, Y2 + 19, 42, HP->Wish == EHuntTeam::Hunters ? HuntOrange : DeerGreen);
			const FString Name = HP->GetPlayerName().Left(18);
			const float Size = FMath::Clamp(18.f * 178.f / FMath::Max(1.f, Wide(Name, 18, true)), 11.f, 18.f);
			Text(Name, X + 78, Y2 + 18 - Size * .72f, Size, HudCream);
			continue;
		}
		if (HP == Me) Pill(98, Y - 6, 544, 50, 1.f);
		if (HP->Wish == EHuntTeam::None) { Icon(EIcon::Hunter, 128, Y + 19, 36, HuntOrange); Icon(Beast(), 162, Y + 19, 36, DeerGreen); }
		else Icon(HP->Wish == EHuntTeam::Hunters ? EIcon::Hunter : Beast(), 145, Y + 19, 46, HP->Wish == EHuntTeam::Hunters ? HuntOrange : DeerGreen);
		Text(HP->GetPlayerName().Left(20), 194, Y + 4, 20, HudCream);
		Text(HP->Wish == EHuntTeam::Hunters ? TEXT("Hunter") : HP->Wish == EHuntTeam::Animals ? TEXT("Animal") : TEXT("Either"), 530, Y + 6, 17, HudDim);
		Y += 48;
	}
	const int32 Total = GS->NextPlayers(), Hunt = GS->HuntersFor(Total);
	Text(FString::Printf(TEXT("Next round: %d %s against %d %s"), Hunt, Hunt == 1 ? TEXT("hunter") : TEXT("hunters"), Total - Hunt, Total - Hunt == 1 ? TEXT("animal") : TEXT("animals")), 370, 446, 17, Gold, true);
	if (!GS->HostAddress.IsEmpty())
	{
		Text(GS->HostAddress.Contains(TEXT(".")) ? TEXT("Friends on the same Wi-Fi can join at") : TEXT("Friends can join with this code"), 370, 490, 15, HudDim, true);
		Text(GS->HostAddress, 370, 512, GS->HostAddress.Contains(TEXT(".")) ? 20 : 28, Blue, true);
	}

	Board(W - 670, 34, 600, 560);
	const FSpecies& Here = WildRig::Species(AWildWorld::Kind);
	Icon(Here.Icon, W - 590, 102, 74, DeerGreen);
	Text(Here.MapTitle, W - 540, 68, 27, HudCream); Text(Here.Name, W - 538, 106, 17, HudDim);
	const TCHAR* Wish = !Me || Me->Wish == EHuntTeam::None ? TEXT("Either team") : Me->Wish == EHuntTeam::Hunters ? TEXT("Hunters") : TEXT("Animals");
	const float X = W - 620, KeyCol = 130;
	const bool bList = GS->Playlist.Num() > 0;
	if (GS->StartsAt)
	{
		const int32 Left = FMath::CeilToInt32(GS->StartsAt - GS->GetServerWorldTimeSeconds());
		Text(FString::Printf(TEXT("Round %d of %d in %d"), GS->PlayPos + 1, GS->Playlist.Num(), FMath::Max(0, Left)), X, 154, 23, Gold);
	}
	if (bHost) { Key(TEXT("Enter"), X, 196, 58); Text(GS->StartsAt ? TEXT("Start now") : bList ? TEXT("Start the playlist") : TEXT("Start the round"), X + KeyCol, 206, 25, HuntOrange); }
	else if (!GS->StartsAt) Text(TEXT("Waiting for the host to start"), X, 206, 23, HuntOrange);
	float Y1 = 274;
	Key(KeyFor(EAct::Team), X, Y1, 54); Text(TEXT("Play as"), X + KeyCol, Y1 + 10, 20, HudCream); Text(Wish, X + 290, Y1 + 10, 20, !Me || Me->Wish == EHuntTeam::None ? HudDim : Me->Wish == EHuntTeam::Hunters ? HuntOrange : DeerGreen);
	if (bHost && !bList) { Key(TEXT("M"), W - 172, 74, 54); Text(TEXT("Next map"), W - 145, 130, 13, HudDim, true); }
	Y1 += 66;
	if (AWildWorld::Kind == EWild::Forest)
	{
		const bool bBush = !Me || Me->DeerTrick == ETrick::Bush;
		Key(KeyFor(EAct::Special), X, Y1, 54); Text(TEXT("Deer trick"), X + KeyCol, Y1 + 10, 20, HudCream); Text(bBush ? TEXT("Bush costume") : TEXT("Mega bounce"), X + 290, Y1 + 10, 20, DeerGreen);
		Y1 += 66;
	}
	if (bHost) Key(TEXT("B"), X, Y1, 54);
	Text(TEXT("Computers"), X + KeyCol, Y1 + 10, 20, HudCream); Text(GS->bBots ? TEXT("On") : TEXT("Off"), X + 290, Y1 + 10, 20, GS->bBots ? DeerGreen : HudDim);
	Y1 += 66;
	Key(TEXT("Esc"), X, Y1, 54); Text(TEXT("Back to the menu"), X + KeyCol, Y1 + 10, 20, HudCream);
}

void AHuntHUD::DrawFeel(const AHuntCharacter* Me)
{
	const AHuntCameraManager* View = HuntFeel::Mine(this);
	const float Hurt = View ? View->Hurt() * FMath::Lerp(.35f, 1.f, HuntFeel::Amount()) : 0.f;
	if (Hurt > 0.f)
	{
		const float Side = FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(float(View->GetCameraRotation().Yaw), View->HurtYaw)), X = FMath::Sin(Side), Y = FMath::Cos(Side);
		constexpr int32 Steps = 14;
		const float Wide1 = 200.f / Steps;
		for (int32 i = 0; i < Steps; ++i)
		{
			const float A = Hurt * .42f * FMath::Square(1.f - float(i) / Steps);
			auto Red = [A](float Way) { return FLinearColor(.75f, .03f, .01f, A * (.35f + .65f * FMath::Max(0.f, Way))); };
			Shade(i * Wide1, 0, Wide1, H, Red(-X)); Shade(W - (i + 1) * Wide1, 0, Wide1, H, Red(X));
			Shade(0, i * Wide1 * .6f, W, Wide1 * .6f, Red(Y)); Shade(0, H - (i + 1) * Wide1 * .6f, W, Wide1 * .6f, Red(-Y));
		}
	}
	const float Hit = Me ? Me->LandedMarker() : 0.f;
	if (Hit <= 0.f) return;
	const FVector2D Middle(W * .5f, H * .5f);
	const float In = 12 + 16 * FMath::Square(1 - Hit), Long = Me->bLandedHard ? 24 : 15;
	for (const FVector2D& D : {FVector2D(1, 1), FVector2D(-1, 1), FVector2D(1, -1), FVector2D(-1, -1)})
		for (const bool bBack : {true, false})
		{
			FCanvasLineItem L((Middle + D * (In - bBack * 1.5f)) * S, (Middle + D * (In + Long + bBack * 1.5f)) * S);
			L.SetColor((bBack ? Ink : Me->bLandedHard ? Gold : FLinearColor(1, .95f, .85f)).CopyWithNewOpacity(FMath::Min(1.f, Hit * 1.6f))); L.LineThickness = (bBack ? 10.f : 5.5f) * S; L.BlendMode = SE_BLEND_Translucent;
			Canvas->DrawItem(L);
		}
}

void AHuntHUD::DrawAim(const AHunterCharacter* Hunter)
{
	const float Mid = W * .5f, MidY = H * .5f, R = Hunter->InHand == EGun::Rifle ? Hunter->ReloadFraction() : 1.f;
	auto Line = [&](FVector2D A, FVector2D B, float Thick, FLinearColor C)
	{
		FCanvasLineItem L(A * S, B * S);
		L.SetColor(C); L.LineThickness = Thick * S; L.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(L);
	};
	const FVector2D Middle(Mid, MidY);
	if (Hunter->IsZoomed() && Hunter->InHand == EGun::Rifle)
	{
		Picture("T_Scope", Mid - H * .5f, 0, H, H);
		Shade(0, 0, Mid - H * .5f + 1, H, FLinearColor(.0024f, .0015f, .0012f)); Shade(Mid + H * .5f - 1, 0, Mid - H * .5f + 1, H, FLinearColor(.0024f, .0015f, .0012f));
	}
	else
	{
		const FLinearColor C = R < 1.f ? HudDim.CopyWithNewOpacity(.55f) : FLinearColor(1, 1, 1, .95f);
		for (const FVector2D& D : {FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1)})
		{
			Line(Middle + D * 8, Middle + D * 21, 5.5f, FLinearColor(.01f, .006f, .004f, C.A * .8f));
			Line(Middle + D * 9, Middle + D * 20, 2.5f, C);
		}
		Shade(Mid - 2.5f, MidY - 2.5f, 5, 5, FLinearColor(.01f, .006f, .004f, .8f));
		Shade(Mid - 1.5f, MidY - 1.5f, 3, 3, C);
	}
	if (R < 1.f) Bar(Mid - 70, MidY + 44, 140, 22, R, Blue);
	if (const float Head = Hunter->HeadMarker()) Text(TEXT("Headshot!"), Mid, MidY - 100 - (1 - Head) * 30, 34, Gold.CopyWithNewOpacity(FMath::Min(1.f, Head * 2)), true);
}

void AHuntHUD::DrawRound()
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	const AHuntPlayerController* PC = Cast<AHuntPlayerController>(PlayerOwner);
	const AHuntPlayerState* PS = PlayerOwner->GetPlayerState<AHuntPlayerState>();
	const AHunterCharacter* Hunter = Cast<AHunterCharacter>(PlayerOwner->GetPawn());
	const AAnimalCharacter* Deer = Cast<AAnimalCharacter>(PlayerOwner->GetPawn());
	const float Mid = W * .5f;

	if (GS->Phase == EHuntPhase::Results)
	{
		const bool bHunters = GS->Winner == EHuntTeam::Hunters;
		if (PC->Podium && !PC->bShowScores) { DrawAwards(); DrawFame(true); return; }
		Shade(0, 0, W, H, FLinearColor(.02f, .01f, .005f, .35f));
		Icon(bHunters ? EIcon::Hunter : Beast(), Mid, 120, 180, bHunters ? HuntOrange : DeerGreen);
		Text(bHunters ? TEXT("Hunters win!") : TEXT("Animals win!"), Mid, 205, 64, bHunters ? HuntOrange : DeerGreen, true);
		DrawScores(340);
		DrawFame(false);
		const int32 Next = GS->NextUp(), In = FMath::CeilToInt32(GS->SecondsLeft());
		Banner(Next == AHuntGameState::SameMap ? FString::Printf(TEXT("Next round in %d"), In) : Next == AHuntGameState::WaitingScreen ? FString::Printf(TEXT("Back to the waiting screen in %d"), In)
			: FString::Printf(TEXT("Next map: %s, in %d"), WildRig::Species(EWild(Next)).MapTitle, In), 980, 22, HudCream, EIcon::Clock);
		if (PS) Prompt(KeyFor(EAct::Team), FString::Printf(TEXT("Next round you play as: %s"), PS->Wish == EHuntTeam::Hunters ? TEXT("hunter") : PS->Wish == EHuntTeam::Animals ? TEXT("animal") : TEXT("either")), 900);
		return;
	}

	const AHuntCharacter* Me = Hunter ? static_cast<const AHuntCharacter*>(Hunter) : Deer;
	const int32 Left = FMath::Max(0, FMath::CeilToInt32((GS->Phase == EHuntPhase::Hide ? GS->PhaseEnds : GS->RoundEnds) - GS->GetServerWorldTimeSeconds()));
	const bool bFinal = GS->Phase == EHuntPhase::FinalPush;
	if (Hunter)
	{
		if (GS->Phase == EHuntPhase::Hide)
		{
			Shade(0, 0, W, 84, FLinearColor(.008f, .004f, .003f)); Shade(0, 830, W, H - 830, FLinearColor(.008f, .004f, .003f));
			Text(TEXT("The animals are hiding"), Mid, 850, 40, HudCream, true);
			Text(AHideShow::Title, Mid, 28, 27, HudDim, true);
			Text(FString::FromInt(Left), Mid, 906, 74, HuntOrange, true);
			Text(TEXT("Head: asleep in one dart.  Body: two darts.  Foot: a limp.  Carry caged animals to the pot!"), Mid, 1022, 19, HudDim, true);
			return;
		}
		if (Hunter->ShotsOf(Hunter->InHand) > 0 && !Hunter->Carried && !Hunter->IsDazed()) DrawAim(Hunter);
		DrawSplat(Hunter);
		DrawUav(Hunter);
	}

	const AHuntGameMode* Rules = GetWorld()->GetAuthGameMode<AHuntGameMode>();
	const AHuntLesson* Lesson = Rules ? Rules->Lesson.Get() : nullptr;
	if (Lesson) DrawLesson(Lesson);
	else
	{
		// Clock, and one deer for each animal: green while it is free
		DrawCompass(Me);
		Board(Mid - 135, 12 + Under, 270, 106);
		Icon(EIcon::Clock, Mid - 76, 60 + Under, 62, bFinal ? HuntOrange : HudCream);
		Text(FString::Printf(TEXT("%d:%02d"), Left / 60, Left % 60), Mid + 34, 27 + Under, 38, bFinal ? HuntOrange : HudCream, true);
		if (GS->Phase == EHuntPhase::Hide) Banner(TEXT("Hide!"), 170 + Under, 21, DeerGreen, EIcon::Bush); else if (bFinal) Banner(TEXT("Final push: cages locked"), 170 + Under, 19, HuntOrange, EIcon::Lock);
		for (int32 i = 0; i < GS->AnimalsTotal; ++i)
			Icon(Beast(), Mid + (i - (GS->AnimalsTotal - 1) * .5f) * 52, 146 + Under, 54, i < GS->AnimalsFree ? DeerGreen : FLinearColor(.13f, .1f, .085f, .9f));
		DrawBeast(Me, Deer);
	}
	if (!Me || PC->bSpectate) { DrawWatch(Deer); return; }

	if (!Lesson) DrawObjective(Me);
	// Who you are, and stamina
	const FLinearColor Side = Hunter ? HuntOrange : DeerGreen;
	if (Hunter ? !Hunter->IsDazed() && !Hunter->HeldBy : Deer->State == EAnimalState::Free && !Deer->IsBeast()) DrawShop(Me);
	Picture("T_Badge", 34, 916, 130, 130, Side);
	Icon(Hunter ? EIcon::Hunter : Face(Deer), 99, 979, 84, Side);
	Text(Hunter ? TEXT("Hunter") : Deer->Species().Name, 178, 936, 26, Side);
	Bar(172, 986, 330, 36, Me->Stamina, Me->bExhausted ? FLinearColor(.7f, .04f, .02f) : Gold);
	Icon(EIcon::Bolt, 512, 1003, 50, Me->bExhausted ? FLinearColor(.7f, .04f, .02f) : Gold);
	if (Me->GetGameTimeSinceCreation() < 40.f)   // reminders for the first part of the round
	{
		float X = 178, Y = 866;
		for (const TPair<FString, const TCHAR*>& K : {TPair<FString, const TCHAR*>(KeyFor(EAct::Sprint), TEXT("Run")), TPair<FString, const TCHAR*>(KeyFor(EAct::Sneak), Hunter ? TEXT("Sneak") : Deer->Species().Low), TPair<FString, const TCHAR*>(KeyFor(EAct::Scores), TEXT("Scores"))})
		{
			if (!*K.Value) continue;   // a beast cannot sneak
			X += Key(K.Key, X, Y, 42) + 9;
			Text(K.Value, X, Y + 8, 16, HudCream);
			X += Wide(K.Value, 16, true) + 26;
		}
	}

	const ALunch* Lunch = ALunch::Get(GetWorld());
	const bool bBroken = GS->IsPotBroken();
	if (Hunter)
	{
		if (Hunter->IsDazed())
		{
			Shade(0, 0, W, H, FLinearColor(.016f, .008f, .005f, .55f));
			Icon(EIcon::Star, Mid, 340, 130, Gold);
			Text(TEXT("Knocked down!"), Mid, 410, 52, HuntOrange, true);
			Text(TEXT("You dropped your things. Find them when you get up."), Mid, 500, 23, HudCream, true);
			return;
		}
		if (Hunter->InHand == EGun::Rifle) Slot(W - 300, 904, EIcon::Dart, KeyFor(EAct::Fire), TEXT("Dart"), Hunter->bArmed ? Hunter->ReloadFraction() : 0.f, Blue);
		else
		{
			static const EIcon Guns[] = {EIcon::Dart, EIcon::Aim, EIcon::Flame, EIcon::Star};
			static const TCHAR* Names[] = {TEXT("Dart"), TEXT("Net gun"), TEXT("RPG"), TEXT("Dynamite")};
			Slot(W - 300, 904, Guns[int32(Hunter->InHand)], KeyFor(EAct::Fire), Names[int32(Hunter->InHand)], 1.f, HuntOrange, Hunter->ShotsOf(Hunter->InHand));
		}
		int32 Others = 0;
		for (int32 i = 0; i < 4; ++i) Others += EGun(i) != Hunter->InHand && Hunter->ShotsOf(EGun(i)) > 0;
		if (Others) { const float KeyLong = Key(KeyFor(EAct::Swap), W - 296, 822, 38); Text(TEXT("Swap"), W - 288 + KeyLong, 829, 15, HudCream); }
		if (Hunter->CanFixPot()) Prompt(KeyFor(EAct::Interact), TEXT("Hold to fix the pot"), 620);
		if (PS && PS->Anger >= 2) Banner(FString::Printf(TEXT("You shot %d wild animals. At %d they come for you!"), PS->Anger, AHuntGameMode::WildLimit), 250 + Under, 18, HuntOrange, Beast());
		Slot(W - 160, 904, EIcon::Net, KeyFor(EAct::Trick), TEXT("Net trap"), 1.f, HudCream, Hunter->Traps);
		if (AWildWorld::HasLava())
		{
			FVector Spot = FVector::ZeroVector;
			const bool bSpot = Hunter->bArmed && !Hunter->Carried && Hunter->FreezeSpot(Spot);
			Slot(W - 440, 904, EIcon::Freeze, KeyFor(EAct::Special), TEXT("Freeze lava"), Hunter->bArmed ? Hunter->FreezeFraction() : 0.f, bSpot ? Blue : HudCream);
			if (bSpot && Hunter->FreezeFraction() >= 1.f)
			{
				const FVector P = Project(Spot);
				if (P.Z > 0) Icon(EIcon::Freeze, P.X / S, P.Y / S, 46, Blue.CopyWithNewOpacity(.75f));
			}
			if (Hunter->IsBurning())
			{
				const float Beat = .16f + .05f * FMath::Sin(GetWorld()->GetTimeSeconds() * 21.f);
				Shade(0, 0, W, H, FLinearColor(1.f, .2f, .02f, Beat));
				for (int32 i = 0; i < 13; ++i) Icon(EIcon::Flame, W * (i + .5f) / 13.f, H - 40 - 46 * FMath::Abs(FMath::Sin(GetWorld()->GetTimeSeconds() * (5.f + i % 4) + i * 1.7f)), 230, FLinearColor(1.f, i % 2 ? .22f : .38f, .02f, .8f));
				Banner(TEXT("Your robes are on fire!"), 600, 30, HuntOrange, EIcon::Flame);
			}
		}
		if (AWildWorld::Kind == EWild::Burrow)
		{
			const int32 Hole = Hunter->PlugSpot();
			Slot(W - 440, 904, EIcon::Dig, KeyFor(EAct::Special), TEXT("Board up hole"), Hunter->FreezeFraction(), Hole >= 0 ? Blue : HudCream);
			if (Hole >= 0 && !Hunter->Carried && Hunter->FreezeFraction() >= 1.f) Prompt(KeyFor(EAct::Special), TEXT("Board up this hole"), 760);
			FVector Way;
			const bool bAim = Hunter->SmokeSpot(Way);
			Slot(W - 580, 904, EIcon::Smoke, KeyFor(EAct::Taunt), TEXT("Smoke out"), Hunter->SmokeFraction(), bAim ? Blue : HudCream);
			if (bAim && !Hunter->Carried && Hunter->SmokeFraction() >= 1.f) Prompt(KeyFor(EAct::Taunt), TEXT("Throw smoke into this small tunnel"), 700);
		}
		if (const AWildWorld* World = AWildWorld::Get(this))
		{
			int32 Caged = 0;
			for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) Caged += It->State == EAnimalState::Caged;
			Marker(World->CageSpot(3) + FVector(0, 0, 330), EIcon::Lock, Caged ? FString::Printf(TEXT("Cages (%d)"), Caged) : FString(TEXT("Cages")), Gold);
			for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
				if (Hunter->ServerNow() < It->YelpUntil) Marker(FVector(It->YelpAt) + FVector(0, 0, 90), EIcon::Taunt, It->Cough > 0.f ? TEXT("Cough!") : TEXT("Yelp!"), HuntOrange);
		}
		for (TActorIterator<ADroppedItem> It(GetWorld()); It; ++It)
		{
			const FVector P = Project(It->GetActorLocation() + FVector(0, 0, 90));
			if (P.Z <= 0) continue;
			Icon(It->Item == EHuntItem::Rifle ? EIcon::Aim : EIcon::Net, P.X / S, P.Y / S - 26, 46, Blue);
			Text(FString::Printf(TEXT("%dm"), FMath::RoundToInt32(FVector::Dist(It->GetActorLocation(), Hunter->GetActorLocation()) / 100.f)), P.X / S, P.Y / S, 15, Blue, true);
		}
		if (Lunch && Lunch->Thief) Marker(Lunch->GetActorLocation() + FVector(0, 0, 90), EIcon::Food, TEXT("Lunch thief!"), HuntOrange);
		const AAnimalCharacter* Thief = nullptr;
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		{
			if (!It->Gun) continue;
			Thief = *It;
			const FVector P = Project(It->GetActorLocation() + FVector(0, 0, 150));
			if (P.Z > 0) { Icon(EIcon::Aim, P.X / S, P.Y / S - 26, 50, HuntOrange); Text(TEXT("Has a gun!"), P.X / S, P.Y / S, 15, HuntOrange, true); }
		}
		if (Hunter->IsWoozy()) Banner(TEXT("You feel very strange"), 680, 26, Gold, EIcon::Star);
		if (!Hunter->bArmed && !Hunter->HeldBy) Banner(Thief ? TEXT("An animal has a dart gun! Watch out") : TEXT("Your dart gun is on the ground!"), 740, 24, HuntOrange, EIcon::Aim);
	}
	else
	{
		const FVector Eye = PlayerOwner->PlayerCameraManager->GetCameraLocation();
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		{
			if (*It == Deer || It->bDecoy) continue;
			const FVector P = Project(It->GetActorLocation() + FVector(0, 0, 130));
			if (P.Z <= 0) continue;
			if (It->State == EAnimalState::Cooking) continue;   // has a marker of its own
			const bool bCaged = It->IsHeld();
			const FLinearColor C = bCaged ? HuntOrange : It->State == EAnimalState::Asleep ? Blue : DeerGreen;
			Icon(bCaged ? EIcon::Lock : Face(*It), P.X / S, P.Y / S - 20, It->IsBeast() ? 52 : 34, C);
			Text(FString::Printf(TEXT("%s  %dm"), *It->PlayerLabel().Replace(TEXT(" (computer)"), TEXT("")).Left(12), FMath::RoundToInt32(FVector::Dist(Eye, It->GetActorLocation()) / 100.f)), P.X / S, P.Y / S - 2, 13, C, true);
		}
		if (!GS->IsFull(PS) && !Deer->IsBeast()) for (TActorIterator<AFood> It(GetWorld()); It; ++It)
		{
			const FVector P = Project(It->GetActorLocation() + FVector(0, 0, 95));
			const float Away = FVector::Dist(Eye, It->GetActorLocation());
			if (P.Z <= 0 || Away > (It->bBest ? 9000.f : 4500.f)) continue;
			const FLinearColor C = It->bBest ? Gold : HudCream;
			Icon(EIcon::Food, P.X / S, P.Y / S - 14, It->bBest ? 40 : 30, C);
			Text(FString::Printf(TEXT("+%d"), It->Worth), P.X / S, P.Y / S, 13, C, true);
		}
		if (Deer->State == EAnimalState::Asleep) Shade(0, 0, W, H, FLinearColor(.02f, .03f, .06f, .62f));
		static const TCHAR* Tricks[] = {TEXT("Bush costume"), TEXT("Mega bounce"), TEXT("Drop kick"), TEXT("Ram"), TEXT("Fish slap"), TEXT("Throw poop"), TEXT("Breathe smoke"), TEXT("Dig"), TEXT("Charge!"), TEXT("Roar"), TEXT("Snowball"), TEXT("Grab"), TEXT("Grab"), TEXT("Snatch"), TEXT("Big tunnel")};
		static const EIcon TrickIcons[] = {EIcon::Bush, EIcon::Bounce, EIcon::Kick, EIcon::Ram, EIcon::Fish, EIcon::Poop, EIcon::Smoke, EIcon::Dig, EIcon::Ram, EIcon::Taunt, EIcon::Freeze, EIcon::Claw, EIcon::Friends, EIcon::Claw, EIcon::Dig};
		if (Deer->Gun) Slot(W - 300, 904, EIcon::Aim, KeyFor(EAct::Fire), Deer->Gun == 2 ? TEXT("Fire!") : TEXT("Throw gun!"), 1.f, HuntOrange);
		else Slot(W - 300, 904, EIcon::Star, KeyFor(EAct::Fire), Deer->Species().Shove, Deer->ButtFraction(), HuntOrange);
		if (Deer->Kind == EWild::Lion) Slot(W - 440, 904, EIcon::Claw, KeyFor(EAct::Interact), TEXT("Pounce"), Deer->TrickFraction(), DeerGreen);
		else Slot(W - 440, 904, EIcon::Taunt, KeyFor(EAct::Taunt), TEXT("Taunt"), Deer->TauntFraction(), Gold);
		if (!Deer->Gun && !Deer->IsBeast()) for (TActorIterator<ADroppedItem> It(GetWorld()); It; ++It)
		{
			const FVector P = Project(It->GetActorLocation() + FVector(0, 0, 90));
			if (It->Item != EHuntItem::Rifle || !It->bCanSteal || P.Z <= 0 || FVector::Dist(Eye, It->GetActorLocation()) > 6000.f) continue;
			Icon(EIcon::Aim, P.X / S, P.Y / S - 26, 46, HuntOrange);
			Text(TEXT("Steal it!"), P.X / S, P.Y / S, 15, HuntOrange, true);
		}
		if (Deer->Kind == EWild::Ruins && Deer->GetCharacterMovement()->IsFalling() && Deer->CanAct() && !Deer->IsHurt() && Deer->GlideLeft > 0.f && Deer->WingsWait() <= 0.f) { Prompt(KeyFor(EAct::Jump), TEXT("Hold to glide"), 800); Bar(Mid - 110, 868, 220, 24, Deer->GlideLeft / AAnimalCharacter::GlideSeconds, DeerGreen); }
		else if (Deer->Kind == EWild::Ruins && Deer->WingsWait() > 0.f && Deer->State == EAnimalState::Free) { Text(TEXT("Your wings are resting"), Mid, 840, 15, HudDim, true); Bar(Mid - 110, 868, 220, 24, 1.f - Deer->WingsWait() / FMath::Max(1.f, Deer->WingsRest), Blue); }
		if (Deer->IsDressed()) Banner(TEXT("Wrong costume! You are stuck in it for a moment."), 660, 24, HuntOrange, EIcon::Hunter);
		else if (Deer->Gun) Banner(FString::Printf(TEXT("%s (%d)"), Deer->Gun == 2 ? TEXT("You have a dart gun! One shot, and it kicks") : TEXT("Empty! Throw it at a hunter"), FMath::Max(0, FMath::CeilToInt32(Deer->GunSlipsAt - Deer->ServerNow()))), 660, 24, HuntOrange, EIcon::Aim);
		if (GS->Phase == EHuntPhase::Hide && Deer->Kind == EWild::Forest) Prompt(KeyFor(EAct::Special), Deer->Trick == ETrick::Bush ? TEXT("Swap your trick for the mega bounce") : TEXT("Swap your trick for the bush costume"), 300 + Under);
		Slot(W - 160, 904, TrickIcons[int32(Deer->Trick)], KeyFor(EAct::Trick), Deer->bBush ? TEXT("Take it off") : Deer->IsDigging() ? TEXT("Pop up!") : Deer->Prey ? (Deer->Kind == EWild::Gorilla ? TEXT("Throw!") : TEXT("Let go")) : Tricks[int32(Deer->Trick)], Deer->bBush || Deer->IsDigging() || Deer->Prey ? 1.f : Deer->TrickFraction(), DeerGreen);
		if (Deer->bPicking) DrawLock(Deer);
		if (Deer->State == EAnimalState::Free && Deer->Cough > .02f)
		{
			Banner(FString::Printf(TEXT("Smoke! Get out of this tunnel: %d"), FMath::CeilToInt32((1.f - Deer->Cough) * AAnimalCharacter::CoughSeconds)), 740, 24, HuntOrange, EIcon::Smoke);
			Bar(Mid - 150, 782, 300, 26, Deer->Cough, HuntOrange);
		}
		else if (Deer->State == EAnimalState::Free && Deer->IsDizzy()) Banner(Deer->IsBeast() ? TEXT("Frozen wings! You can fly again in a moment") : TEXT("Smoked out, and very dizzy!"), 740, 24, HuntOrange, EIcon::Smoke);
		if (Deer->IsDigging()) Prompt(KeyFor(EAct::Trick), TEXT("Pop up. Do it under a hunter!"), 830);
		else if (const AEscapePart* Part = Deer->Loot || Deer->bPicking || Deer->FindInteractTarget() || Deer->CanSabotage() ? nullptr : Deer->LootHere()) Prompt(KeyFor(EAct::Interact), FString::Printf(TEXT("Pick up the %s"), AEscapePart::Name(Part->Sort)), 830);
		else if (const int32 Hole = Deer->bPicking || Deer->FindInteractTarget() || Deer->CanSabotage() ? -1 : Deer->HoleHere(); Hole >= 0)
		{
			if (GS->IsPlugged(Hole)) Banner(TEXT("Boarded up! Try another hole"), 830, 22, HuntOrange, EIcon::Lock);
			else if (Deer->ServerNow() < Deer->HoleReady) Banner(FString::Printf(TEXT("Catching your breath: %d"), FMath::CeilToInt32(Deer->HoleReady - Deer->ServerNow())), 830, 22, HudCream, EIcon::Dig);
			else if (!Deer->IsHurt()) Prompt(KeyFor(EAct::Interact), TEXT("Dive into the hole"), 830);
		}
		const bool bWantsCoins = !GS->IsFull(PS);
		if (Lunch && Lunch->Thief == Deer) Banner(FString::Printf(TEXT("You have the lunch, and the hunters see you! Get %d m farther away"), FMath::Max(1, FMath::CeilToInt32((ALunch::SafeDistance - FVector2D::Distance(FVector2D(Deer->GetActorLocation()), AWildWorld::Camp)) / 100.f))), 660, 22, Gold, EIcon::Food);
		else if (Deer->State == EAnimalState::Free && !Deer->IsBeast() && bWantsCoins && (GS->Phase == EHuntPhase::Hunt || bFinal))
		{
			if (Lunch && Lunch->bServed && !Lunch->Thief) Marker(ALunch::Table() + FVector(0, 0, 130), EIcon::Food, FString::Printf(TEXT("Steal lunch  +%d"), FMath::RoundToInt32(AHuntGameState::LunchPays * GS->FoodRate)), Gold);
		}
		if (Deer->State == EAnimalState::Free && Deer->IsTangled()) Prompt(KeyFor(EAct::Jump), Deer->bStone ? TEXT("Frozen solid! Tap fast to break out") : TEXT("Tangled in a net! Tap fast to get out"), 700, HuntOrange);
		else if (Deer->State == EAnimalState::Free && Deer->IsHot()) Banner(TEXT("Your tail is on fire! Wizards can follow your glowing prints"), 700, 22, HuntOrange, EIcon::Flame);
		if (Deer->Heat > .02f && Deer->State == EAnimalState::Free)
		{
			const bool bHotter = Deer->IsInLava();
			const float Beat = Deer->Heat > .7f && bHotter ? .5f + .5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 14.f) : 1.f;
			Icon(EIcon::Flame, Mid - 178, 778, 60, FMath::Lerp(HudCream, HuntOrange, Beat));
			Bar(Mid - 140, 762, 300, 32, Deer->Heat, FMath::Lerp(Gold, FLinearColor(1.f, .07f, .01f), Deer->Heat));
			if (bHotter) Banner(FString::Printf(TEXT("Too hot in %d"), FMath::CeilToInt32((1.f - Deer->Heat) * AAnimalCharacter::HeatSeconds)), 826, 22, HudCream, EIcon::Flame);
		}
		if (Deer->bInTree && Deer->Kind == EWild::Jungle)
		{
			Prompt(KeyFor(EAct::Jump), Deer->CanSwing() ? FString::Printf(TEXT("Swing to the next tree (%d left)"), AAnimalCharacter::MaxSwings - Deer->Swings) : FString(Deer->Swings >= AAnimalCharacter::MaxSwings ? TEXT("Your arms are tired! Leap") : TEXT("Leap out of the tree")), 800);
			Prompt(KeyFor(EAct::Sneak), TEXT("Let go"), 872);
		}
		else if (Deer->bInTree) Prompt(KeyFor(EAct::Jump), TEXT("Jump out, onto a hunter if you can"), 830);
		else if (Deer->IsDiving()) Prompt(KeyFor(EAct::Sneak), TEXT("Holding your breath. Darts still hit, so keep moving"), 830, Blue);
		else if (Deer->IsSwimming() && !Deer->IsBeast() && Deer->State == EAnimalState::Free && !Deer->bPicking) Prompt(KeyFor(EAct::Sneak), TEXT("Dive under water"), 830);
		else if (!Deer->bPicking && !Deer->FindInteractTarget() && Deer->CanClimb()) Prompt(KeyFor(EAct::Interact), TEXT("Climb this tree"), 830);
		if (Deer->State == EAnimalState::Asleep) { Text(TEXT("Asleep"), Mid, 430, 50, Blue, true); Text(FString::Printf(TEXT("Waking up in %d"), FMath::Max(0, FMath::CeilToInt32(Deer->WakeAt - Deer->ServerNow()))), Mid, 515, 26, HudCream, true); }
		else if (Deer->State == EAnimalState::Carried)
		{
			Banner(TEXT("You are being carried to the pot!"), 640, 24, HuntOrange, EIcon::Food);
			Text(TEXT("Hope for a friend: one hit on the hunter gets you out"), Mid, 724, 20, HudCream, true);
		}
		else if (Deer->State == EAnimalState::Cooking) Banner(FString::Printf(TEXT("You are soup in %d! Only a friend can get you out"), FMath::Max(0, FMath::CeilToInt32(Deer->CookedAt - Deer->ServerNow()))), 740, 24, HuntOrange, EIcon::Food);
		else if (Deer->State == EAnimalState::Caged && Deer->CanLoosen()) DrawCage(Deer);
		else if (Deer->State == EAnimalState::Caged) Banner(bFinal ? TEXT("Caged until the end of the round") : TEXT("You are caged. A free friend can let you out."), 740, 22, HuntOrange, EIcon::Lock);
		if (PC->CanSpectate()) Prompt(KeyFor(EAct::Spectate), TEXT("Watch the others"), 822, DeerGreen);
		else if (Deer->State == EAnimalState::Free && Deer->IsSlowed() && !Deer->bPicking) Banner(TEXT("Hit by a dart! One more and you fall asleep."), 740, 22, Blue, EIcon::Dart);
		else if (Deer->State == EAnimalState::Free && Deer->IsLimping() && !Deer->bPicking) Banner(TEXT("A dart in the foot! You can only limp for a while."), 740, 22, Blue, EIcon::Paw);
	}
	if (!Lesson && AWildWorld::Get(this) && AWildWorld::Get(this)->Weather() > .3f) Banner(AWildWorld::WeatherName(), 204 + Under, 17, Blue, EIcon::Eye);
	if (const AWildWorld* World = AWildWorld::Get(this))
	{
		const FVector Pot = World->PotSpot() + FVector(0, 0, 300);
		const AAnimalCharacter* Soup = nullptr;
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It) if (It->State == EAnimalState::Cooking) Soup = *It;
		if (Soup && Soup != Deer) Marker(Pot, EIcon::Food, FString::Printf(TEXT("%s %d:%02d"), Hunter ? TEXT("Soup in") : TEXT("Save your friend!"), FMath::Max(0, FMath::CeilToInt32(Soup->CookedAt - Me->ServerNow())) / 60, FMath::Max(0, FMath::CeilToInt32(Soup->CookedAt - Me->ServerNow())) % 60), HuntOrange);
		else if (Hunter && !Soup) Marker(Pot, EIcon::Food, bBroken ? FString::Printf(TEXT("Broken (%d)"), FMath::CeilToInt32(GS->PotFixedAt - Me->ServerNow())) : FString(TEXT("Pot")), Hunter->Carried ? HuntOrange : HudDim);
		if (Deer && !Soup && !bBroken && Deer->State == EAnimalState::Free && !Deer->bPicking && !Deer->IsBeast() && (GS->Phase == EHuntPhase::Hunt || bFinal) && Deer->ServerNow() > GS->PotFixedAt + AHuntGameState::PotRest)
		{
			if (Deer->CanSabotage()) Prompt(KeyFor(EAct::Interact), TEXT("Knock over the cooking pot"), 620);
			else if (!GS->IsFull(PS) && (!Lunch || !Lunch->bServed || Lunch->Thief || FVector::Dist2D(World->PotSpot(), Deer->GetActorLocation()) < 4000.f)) Marker(Pot, EIcon::Food, FString::Printf(TEXT("Break the pot  +%d"), FMath::RoundToInt32(AHuntGameState::PotPays * GS->FoodRate)), HudDim);
		}
		if (Hunter && Hunter->Carried && bBroken) Banner(FString::Printf(TEXT("An animal broke the pot! Fix it, or wait %d"), FMath::CeilToInt32(GS->PotFixedAt - Me->ServerNow())), 740, 22, HuntOrange, EIcon::Food);
		else if (Hunter && Hunter->Carried && !Me->FindInteractTarget()) Banner(Soup ? TEXT("The pot is full. Wait for it!") : TEXT("Take it to the pot. One hit and it gets away!"), 740, 22, Gold, EIcon::Food);
	}
	const AHuntCharacter* T = Deer && Deer->bPicking ? nullptr : Me->FindInteractTarget();
	if (const AAnimalCharacter* A = Cast<AAnimalCharacter>(T))
	{
		const TCHAR* What = Deer ? (A->State == EAnimalState::Cooking ? TEXT("Get %s out of the pot") : TEXT("Pick the lock to free %s")) : A->State == EAnimalState::Carried ? TEXT("Hold to put %s in the pot") : A->State == EAnimalState::Caged ? TEXT("Hold to carry %s to the pot") : TEXT("Hold to catch %s");
		Prompt(KeyFor(EAct::Interact), FString(What).Replace(TEXT("%s"), *T->PlayerLabel()), 620);
	}
	if (Me->InteractProgress > 0.f) Bar(Mid - 160, 694, 320, 34, Me->InteractProgress, Side);
}

void AHuntHUD::DrawObjective(const AHuntCharacter* Me)
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	const AHunterCharacter* Hunter = Cast<AHunterCharacter>(Me);
	const AAnimalCharacter* Deer = Cast<AAnimalCharacter>(Me);
	const float Now = GS->GetServerWorldTimeSeconds();
	const FVector Truck = FVector(GS->ExitSpot) + FVector(0, 0, 330);
	const bool bParts = GS->Escape == EEscape::Parts, bHold = GS->Escape == EEscape::Hold, bHeld = bHold && GS->Holders > 0;
	FString Main, More;
	float Done = -1.f;
	if (Deer)
	{
		if (GS->Phase == EHuntPhase::Hide) { Main = TEXT("Find a place to hide"); More = TEXT("The hunters are coming soon"); }
		else if (Deer->Loot) { Main = FString::Printf(TEXT("Take the %s to the truck"), AEscapePart::Name(Deer->Loot->Sort)); More = TEXT("Get caught, and it stays there"); }
		else if (bParts) { Main = TEXT("Fix the hunters' truck"); More = FString::Printf(TEXT("Parts in the truck: %d of %d"), GS->PartsIn, AHuntGameState::EscapeParts); Done = float(GS->PartsIn) / AHuntGameState::EscapeParts; }
		else if (bHold) { Main = TEXT("Hold the truck!"); More = GS->Holders ? FString::Printf(TEXT("%d of you there. More is faster"), GS->Holders) : FString(TEXT("Stand beside it to start it")); Done = GS->EscapeHeld; }
		else { Main = TEXT("Do not get caught"); const int32 In = FMath::Max(0, FMath::CeilToInt32(GS->EscapeOpens - Now)); More = FString::Printf(TEXT("A way to escape opens in %d:%02d"), In / 60, In % 60); }
		if (Deer->State == EAnimalState::Free && !Deer->IsBeast())
		{
			if (bParts || bHold) Marker(Truck, EIcon::Key, bHold ? TEXT("Hold the truck") : TEXT("Truck"), bHold ? HuntOrange : Gold);
			if (bParts && !Deer->Loot) for (TActorIterator<AEscapePart> It(GetWorld()); It; ++It) if (It->IsFree()) Marker(FVector(It->Rest) + FVector(0, 0, 140), EIcon::Star, AEscapePart::Name(It->Sort), DeerGreen);
		}
	}
	else
	{
		if (bHold) { Main = bHeld ? TEXT("Get them off your truck!") : TEXT("Guard your truck"); More = bHeld ? TEXT("They are about to drive away") : TEXT("The animals fixed it"); Done = GS->EscapeHeld; }
		else { Main = TEXT("Catch every animal"); More = bParts ? FString::Printf(TEXT("They fix your truck: %d of %d parts"), GS->PartsIn, AHuntGameState::EscapeParts) : FString(TEXT("If one stays free, they win")); if (bParts) Done = float(GS->PartsIn) / AHuntGameState::EscapeParts; }
		if (bHold) Marker(Truck, EIcon::Key, bHeld ? TEXT("Alarm!") : TEXT("Your truck"), bHeld ? HuntOrange : Gold);
		if (bParts) for (TActorIterator<AEscapePart> It(GetWorld()); It; ++It)
			if (FVector::Dist2D(It->GetActorLocation(), Me->GetActorLocation()) < AEscapePart::SeenFrom && !(IsValid(It->Carrier) && (It->Carrier->IsInHole() || It->Carrier->IsDigging() || It->Carrier->IsDiving()))) Marker(It->GetActorLocation() + FVector(0, 0, 140), EIcon::Star, It->IsFree() ? TEXT("Truck part") : TEXT("Part thief!"), It->IsFree() ? HudDim : HuntOrange);
	}
	const float Beat = bHeld ? .5f + .5f * FMath::Sin(Now * 9.f) : 0.f, X = 34, Y = 12, Room = 340.f;
	Board(X, Y, 452, Done >= 0.f ? 156 : 124);
	Icon(bHold || bParts ? EIcon::Key : Hunter ? EIcon::Aim : EIcon::Bush, X + 50, Y + 60, 62, FMath::Lerp(Gold, HuntOrange, Beat));
	Text(TEXT("Objective"), X + 92, Y + 18, 13, HudDim);
	Text(Main, X + 92, Y + 37, FMath::Clamp(22.f * Room / FMath::Max(1.f, Wide(Main, 22, true)), 14.f, 22.f), FMath::Lerp(HudCream, HuntOrange, Beat));
	Text(More, X + 92, Y + 74, FMath::Clamp(15.f * Room / FMath::Max(1.f, Wide(More, 15, true)), 11.f, 15.f), HudDim);
	if (Done >= 0.f) Bar(X + 92, Y + 106, Room - 10.f, 26, Done, Hunter ? HuntOrange : DeerGreen);
}

/** The beast meter beside the clock, for both teams, and everything about the beast itself. */
void AHuntHUD::DrawBeast(const AHuntCharacter* Me, const AAnimalCharacter* Deer)
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	const AHuntPlayerController* PC = Cast<AHuntPlayerController>(PlayerOwner);
	if (GS->Phase == EHuntPhase::Results) return;
	const FSpecies& Sp = WildRig::Species(BeastOf(AWildWorld::Kind));
	const FString Name = Sp.Name;
	const float Now = GS->GetServerWorldTimeSeconds(), Mid = W * .5f, Beat = .5f + .5f * FMath::Sin(Now * 7.f);
	const FLinearColor Red(1.f, .07f, .02f);
	AAnimalCharacter* It = nullptr;
	for (TActorIterator<AAnimalCharacter> A(GetWorld()); A; ++A) if (A->IsBeast()) It = *A;
	const float X = Mid + 150, Y = 18 + Under;
	const bool bLoose = GS->BeastStage == EBeast::Loose && It, bFull = GS->BeastMeter >= 1.f;
	Board(X, Y, 310, 94);
	Icon(Sp.Icon, X + 52, Y + 47, 72, GS->BeastStage == EBeast::Done ? HudDim : bLoose ? FMath::Lerp(HuntOrange, Red, Beat) : bFull ? FMath::Lerp(Gold, HuntOrange, Beat) : HudCream);
	if (bLoose)
	{
		Text(It->State == EAnimalState::Asleep ? FString(TEXT("Asleep!")) : FString::Printf(TEXT("%s: %d"), *Name, FMath::Max(0, FMath::CeilToInt32(It->BeastEnds - Now))), X + 94, Y + 14, 19, HuntOrange);
		Bar(X + 94, Y + 46, 190, 28, It->DartsAll ? float(It->DartsLeft) / It->DartsAll : 0.f, Red);
	}
	else if (GS->BeastStage == EBeast::Filling && GS->BeastCount && Now < GS->BeastFrom) { Text(Name, X + 94, Y + 14, 19, HudDim); Text(FString::Printf(TEXT("Once more, from %d s on"), FMath::CeilToInt32(GS->BeastFrom - Now)), X + 94, Y + 46, 15, HudDim); }
	else if (GS->BeastStage == EBeast::Done) { Text(Name, X + 94, Y + 14, 19, HudDim); Text(TEXT("Gone for this round"), X + 94, Y + 46, 15, HudDim); }
	else
	{
		Text(GS->BeastStage == EBeast::Choosing ? TEXT("Waking up...") : TEXT("Beast meter"), X + 94, Y + 14, 19, bFull ? Gold : HudCream);
		Bar(X + 94, Y + 46, 190, 28, GS->BeastMeter, FMath::Lerp(DeerGreen, HuntOrange, GS->BeastMeter));
	}
	if (!Me) return;
	const AHunterCharacter* Hunter = Cast<AHunterCharacter>(Me);
	if (PC->MayBeBeast() && !PC->bSpectate)
	{
		const int32 Left = FMath::Max(0, FMath::CeilToInt32(GS->BeastChoiceEnds - Now));
		Board(Mid - 340, 300 + Under, 680, 252);
		Icon(Sp.Icon, Mid - 236, 412 + Under, 150, FMath::Lerp(Gold, HuntOrange, Beat));
		Text(TEXT("The beast meter is full!"), Mid - 130, 336 + Under, 27, HudCream);
		float K = Key(KeyFor(EAct::Special), Mid - 130, 388 + Under, 50);
		Text(FString::Printf(TEXT("Become the %s (%d)"), *Name.ToLower(), Left), Mid - 114 + K, 396 + Under, 22, Gold);
		K = Key(KeyFor(EAct::Team), Mid - 130, 452 + Under, 50);
		Text(TEXT("Leave it to a friend"), Mid - 114 + K, 460 + Under, 22, HudCream);
	}
	else if (GS->BeastStage == EBeast::Choosing && Deer && GS->BeastWho) Banner(FString::Printf(TEXT("%s may become the %s"), *GS->BeastWho->GetPlayerName().Left(18), *Name.ToLower()), 250 + Under, 18, Gold, Sp.Icon);
	if (Deer && Deer->IsBeast() && Deer->State == EAnimalState::Free)
	{
		static const TCHAR* How[] = {TEXT("Charge knocks down everybody in your way"), TEXT("Roar and they drop their guns. Pounce to knock them down"), TEXT("Throw giant snowballs"), TEXT("Grab a hunter and drag them into the water"), TEXT("Grab a hunter, aim, and throw"), TEXT("Hold jump to fly. Snatch a wizard and drop them anywhere"), TEXT("Look at a wall and dig right through the hill")};
		const float Age = Deer->GetGameTimeSinceCreation();
		if (Age < 9.f) { Banner(FString::Printf(TEXT("You are the %s!"), *Name.ToLower()), 236 + Under, 30, HuntOrange, Sp.Icon); Banner(How[int32(AWildWorld::Kind)], 322 + Under, 20, HudCream, EIcon::Claw); }
		else if (Deer->Prey) { Banner(Deer->Kind == EWild::Gator ? TEXT("Drag them into the water!") : Deer->Kind == EWild::Gorilla ? TEXT("Aim and throw!") : TEXT("Drop them somewhere nasty"), 700, 24, HuntOrange, EIcon::Claw); Bar(Mid - 150, 770, 300, 26, 1.f - Deer->Prey->Shake, HuntOrange); }
		if (Deer->Kind == EWild::Phoenix) Bar(Mid - 130, 868, 260, 26, Deer->GlideLeft / AAnimalCharacter::FlySeconds, Gold);
		if (!Deer->bSmashed && GS->Phase == EHuntPhase::Hunt && GS->AnimalsFree < GS->AnimalsTotal) if (const AWildWorld* World = AWildWorld::Get(this))
			for (TActorIterator<AAnimalCharacter> A(GetWorld()); A; ++A) if (A->State == EAnimalState::Caged) { Marker(World->CageSpot(3) + FVector(0, 0, 330), EIcon::Lock, TEXT("Smash a cage open"), Gold); break; }
	}
	if (Hunter && It && It != Deer)
	{
		if (Hunter->HeldBy)
		{
			Banner(FString::Printf(TEXT("The %s has you!"), *Name.ToLower()), 600, 30, HuntOrange, Sp.Icon);
			Prompt(KeyFor(EAct::Jump), TEXT("Tap fast to shake loose"), 700);
			Bar(Mid - 160, 780, 320, 34, Hunter->Shake, Gold);
		}
		const FVector P = Project(It->GetActorLocation() + FVector(0, 0, It->Species().Half + 90.f));
		if (P.Z > 0 && FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()) < 4000.f)
		{
			Icon(Sp.Icon, P.X / S, P.Y / S - 40, 50, Red);
			Bar(P.X / S - 60, P.Y / S - 12, 120, 20, It->DartsAll ? float(It->DartsLeft) / It->DartsAll : 0.f, Red);
			if (It->State == EAnimalState::Asleep) Text(TEXT("Catch it!"), P.X / S, P.Y / S + 10, 18, Gold, true);
		}
	}
}

void AHuntHUD::DrawWatch(const AAnimalCharacter* Mine)
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	const AHuntPlayerController* PC = Cast<AHuntPlayerController>(PlayerOwner);
	const AHuntPlayerState* PS = PlayerOwner->GetPlayerState<AHuntPlayerState>();
	const FVector Eye = PlayerOwner->PlayerCameraManager->GetCameraLocation();
	const AAnimalCharacter* Soup = nullptr;
	for (TActorIterator<AHuntCharacter> It(GetWorld()); It; ++It)
	{
		const AAnimalCharacter* A = Cast<AAnimalCharacter>(*It);
		if (A && A->bDecoy) continue;
		if (A && A->State == EAnimalState::Cooking) { Soup = A; continue; }   // has a marker of its own
		const FVector P = Project(It->GetActorLocation() + FVector(0, 0, 140));
		if (P.Z <= 0) continue;
		const FLinearColor C = !A || A->IsHeld() ? HuntOrange : A->State == EAnimalState::Asleep ? Blue : DeerGreen;
		Icon(!A ? EIcon::Hunter : A->IsHeld() ? EIcon::Lock : Face(A), P.X / S, P.Y / S - 20, *It == PC->Watching ? 44 : 34, C);
		Text(FString::Printf(TEXT("%s  %dm"), *It->PlayerLabel().Replace(TEXT(" (computer)"), TEXT("")).Left(12), FMath::RoundToInt32(FVector::Dist(Eye, It->GetActorLocation()) / 100.f)), P.X / S, P.Y / S - 2, 13, C, true);
	}
	const float Now = GS->GetServerWorldTimeSeconds();
	const int32 Left = Soup ? FMath::Max(0, FMath::CeilToInt32(Soup->CookedAt - Now)) : 0;
	if (Soup) if (const AWildWorld* World = AWildWorld::Get(this)) Marker(World->PotSpot() + FVector(0, 0, 300), EIcon::Food, FString::Printf(TEXT("Soup in %d:%02d"), Left / 60, Left % 60), HuntOrange);

	if (const AHuntCharacter* Watched = Cast<AHuntCharacter>(PC->Watching))
	{
		const bool bHunter = Watched->IsA<AHunterCharacter>();
		const FString Name = Watched->PlayerLabel();
		const float Long = FMath::Max(330.f, Wide(Name, 26, true) + 150.f), X = W * .5f - Long * .5f;
		Board(X - 40, 900, Long + 80, 124);
		Icon(bHunter ? EIcon::Hunter : Face(Cast<AAnimalCharacter>(Watched)), X + 40, 962, 74, bHunter ? HuntOrange : DeerGreen);
		Text(TEXT("Watching"), X + 94, 922, 15, HudDim);
		Text(Name, X + 94, 944, 26, HudCream);
		float X1 = W * .5f - 212;
		X1 += Key(KeyFor(EAct::Fire), X1, 1032, 40) + 10; Text(TEXT("Next"), X1, 1039, 16, HudCream); X1 += 80;
		X1 += Key(KeyFor(EAct::Zoom), X1, 1032, 40) + 10; Text(TEXT("Previous"), X1, 1039, 16, HudCream);
	}
	if (Mine)
	{
		const bool bPot = Mine->State == EAnimalState::Cooking;
		const int32 Mins = FMath::Max(0, FMath::CeilToInt32(Mine->CookedAt - Now));
		Banner(bPot ? FString::Printf(TEXT("You are soup in %d! Only a friend can get you out"), Mins) : FString(GS->Phase == EHuntPhase::FinalPush ? TEXT("Caged until the end of the round") : TEXT("You are caged. A free friend can let you out.")), 770, 20, HuntOrange, bPot ? EIcon::Food : EIcon::Lock);
		Prompt(KeyFor(EAct::Spectate), bPot ? TEXT("Back to the pot") : TEXT("Back to your cage"), 832);
	}
	else if (PS && PS->bOut) Banner(PS->bSoup ? TEXT("You were turned into soup! You are out until the next round") : TEXT("You are out until the next round"), 836, 20, HuntOrange, PS->bSoup ? EIcon::Food : EIcon::Lock);
}

void AHuntHUD::DrawShop(const AHuntCharacter* Me)
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	const AHunterCharacter* Hunter = Cast<AHunterCharacter>(Me);
	const AAnimalCharacter* Animal = Cast<AAnimalCharacter>(Me);
	const float Now = GetWorld()->GetTimeSeconds();
	const int32 Coins = GS->CoinsOf(Me->GetPlayerState());
	if (CoinsSeen >= 0 && Coins > CoinsSeen)
	{
		CoinsMore = Coins - CoinsSeen + (Now - CoinsAt < .6f ? CoinsMore : 0);
		CoinsAt = Now;
		if (UHuntArt* Art = UHuntArt::Get(this)) Art->Play2D(this, "S_Coin", .45f);
	}
	CoinsSeen = Coins;
	const FString Count = FString::FromInt(Coins);
	const float Y = 1000.f, KeyWide = FMath::Max(48.f, Wide(KeyFor(EAct::Shop), 18.f, true) + 27.f), Long = 70.f + Wide(Count, 27, true) + 26.f + KeyWide + 12.f + Wide(TEXT("Shop"), 19, true);
	float X = W * .5f - (Long + 330.f) * .5f;
	const float BagX = X + Long + 62.f;
	Pill(X - 22, Y - 7, Long + 52, 64, 1.f);
	Icon(EIcon::Coin, X + 30, Y + 25, 56, Gold);
	Text(Count, X + 66, Y + 4, 27, Gold);
	const float Since = Now - CoinsAt;
	if (Since < 1.6f) Text(FString::Printf(TEXT("+%d"), CoinsMore), X + 40, Y - 44 - Since * 22.f, 26, Gold.CopyWithNewOpacity(FMath::Clamp((1.6f - Since) * 2.f, 0.f, 1.f)), true);
	X += 70.f + Wide(Count, 27, true) + 26.f;
	X += Key(KeyFor(EAct::Shop), X, Y + 1, 48) + 12.f;
	Text(TEXT("Shop"), X, Y + 10, 19, HudCream);
	if (GS->IsFull(Me->GetPlayerState()) && Since > 1.6f) Text(GS->bOwnCoins ? TEXT("Your purse is full. Buy something to earn more") : TEXT("Your team's purse is full. Buy something to earn more"), W * .5f - 165, Y - 86, 15, HudCream, true);
	// Bought and waiting: three slots beside the purse
	if (const AHuntPlayerState* P = Me->GetPlayerState<AHuntPlayerState>()) if (!Animal || !Animal->IsBeast())
		for (int32 i = 0; i < AHuntPlayerState::BagSlots; ++i)
		{
			const int32 What = P->InBag(i);
			const float X1 = BagX + i * 92.f, Y1 = 962.f;
			Box("T_Panel", X1, Y1, 84, 84, 22, .24f, What < 0 ? FLinearColor(1, 1, 1, .45f) : FLinearColor::White);
			if (What >= 0) Icon(AWildWorld::Kind == EWild::Ruins && Ware(Hunter != nullptr, What).Icon == EIcon::Net ? EIcon::Blink : Ware(Hunter != nullptr, What).Icon, X1 + 42, Y1 + 42, 58, FLinearColor::White);
			Key(KeyFor(EAct(int32(EAct::Item1) + i)), X1 + 24, Y1 + 66, 36);
			if (What >= 0) Text(Ware(Hunter != nullptr, What).Name, X1 + 42, Y1 - 24, 13, HudCream, true);
		}
	// Bought and working: with the time that is left
	float On[MostWares] = {};
	if (Hunter) { On[int32(EHunterWare::Reload)] = (Hunter->QuickUntil - Hunter->ServerNow()) / AHunterCharacter::QuickSeconds; On[int32(EHunterWare::Uav)] = (GS->UavUntil - Hunter->ServerNow()) / AHuntGameState::UavSeconds; }
	if (Animal) { On[int32(EAnimalWare::Boost)] = (Animal->BoostUntil - Animal->ServerNow()) / AAnimalCharacter::BoostSeconds; On[int32(EAnimalWare::Key)] = Animal->bMasterKey; }
	int32 Shown = 0;
	for (int32 i = 0; i < WareCount(Hunter != nullptr); ++i)
	{
		if (On[i] <= 0.f) continue;
		const float X1 = BagX + 80.f + 112.f * Shown++;
		Icon(Ware(Hunter != nullptr, i).Icon, X1 + 52, 868, 58, DeerGreen);
		Bar(X1 + 6, 896, 92, 18, On[i], DeerGreen);
	}
}

void AHuntHUD::DrawUav(const AHunterCharacter* Hunter)
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	const float Left = GS->UavUntil - Hunter->ServerNow();
	if (Left <= 0.f) return;
	const float Size = 420.f, X = 50.f, Y = 210.f, In = 34.f, Fit = (Size - In * 2) / (AWildWorld::PlayHalfSize * 2);
	auto At = [&](const FVector& P) { return FVector2D(X + Size * .5f + P.Y * Fit, Y + Size * .5f - P.X * Fit); };
	Board(X, Y, Size, Size);
	const float Sweep = FMath::Frac(GetWorld()->GetTimeSeconds() * .8f);
	Shade(X + In, Y + In + Sweep * (Size - In * 2), Size - In * 2, 3, Blue.CopyWithNewOpacity(.5f));
	Text(FString::Printf(TEXT("UAV  %d"), FMath::CeilToInt32(Left)), X + Size * .5f, Y - 34, 20, Blue, true);
	const FVector2D Cages = At(FVector(AWildWorld::Camp, 0));
	Icon(EIcon::Lock, Cages.X, Cages.Y, 34, Gold);
	for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		if (!It->IsHeld()) { const FVector2D P = At(It->GetActorLocation()); Icon(Beast(), P.X, P.Y, 40, It->State == EAnimalState::Asleep ? Blue : DeerGreen); }
	for (TActorIterator<AHunterCharacter> It(GetWorld()); It; ++It)
	{
		const FVector2D P = At(It->GetActorLocation());
		Icon(EIcon::Hunter, P.X, P.Y, *It == Hunter ? 38 : 30, *It == Hunter ? HuntOrange : HudCream);
		if (*It != Hunter) continue;
		const FVector Look = FRotator(0, Hunter->GetControlRotation().Yaw, 0).Vector();   // which way we are looking
		FCanvasLineItem L((P + FVector2D(Look.Y, -Look.X) * 22) * S, (P + FVector2D(Look.Y, -Look.X) * 46) * S);
		L.SetColor(HuntOrange); L.LineThickness = 5 * S;
		Canvas->DrawItem(L);
	}
}

void AHuntHUD::DrawCompass(const AHuntCharacter* Me)
{
	FVector Eye; FRotator Look;
	PlayerOwner->GetPlayerViewPoint(Eye, Look);
	const float Mid = W * .5f, Half = FMath::Clamp(Mid - 535.f, 140.f, 380.f), PerDegree = Half / 90.f, Y = 8.f, High = 48.f;
	for (int32 i = 0; i < 2; ++i) Pill(Mid - Half - 34, Y, Half * 2 + 68, High, 1.f);   // twice: it has to be easy to read before a bright sky
	static const TCHAR* Names[] = {TEXT("N"), TEXT("NE"), TEXT("E"), TEXT("SE"), TEXT("S"), TEXT("SW"), TEXT("W"), TEXT("NW")};
	for (int32 i = 0; i < 24; ++i)   // a mark every 15 degrees; north is up on the UAV's map
	{
		const float Off = FRotator::NormalizeAxis(i * 15.f - Look.Yaw);
		if (FMath::Abs(Off) > 88.f) continue;
		const float X = Mid + Off * PerDegree, Fade = FMath::Clamp((90.f - FMath::Abs(Off)) / 22.f, 0.f, 1.f);
		if (i % 3) Shade(X - 1, Y + 19, 2, 10, HudDim.CopyWithNewOpacity(Fade * .8f));
		else if (i % 6) Text(Names[i / 3], X, Y + 14, 12, HudDim.CopyWithNewOpacity(Fade), true);
		else Text(Names[i / 3], X, Y + 7, 20, (i ? HudCream : HuntOrange).CopyWithNewOpacity(Fade), true);
	}
	Shade(Mid - 1.5f, Y + 3, 3, 9, Gold);

	// The most urgent first: it keeps its words when two are close together
	struct FPoint { FVector Where; EIcon Which; FString Name; FLinearColor Color; };
	TArray<FPoint> Points;
	if (Cast<AHunterCharacter>(Me)) Points.Add({FVector(AWildWorld::Camp, 0), EIcon::Flame, TEXT("Camp"), Gold});
	else
	{
		int32 Caged = 0;
		FVector Cages = FVector::ZeroVector;
		for (TActorIterator<AAnimalCharacter> It(GetWorld()); It; ++It)
		{
			if (*It == Me || It->bDecoy || !It->IsHeld()) continue;
			if (It->State == EAnimalState::Caged) { ++Caged; Cages += It->GetActorLocation(); }
			else if (It->State == EAnimalState::Cooking) Points.Insert({It->GetActorLocation(), EIcon::Food, TEXT("In the pot!"), HuntOrange}, 0);
			else Points.Add({It->GetActorLocation(), EIcon::Net, TEXT("Carried"), HuntOrange});
		}
		if (Caged) Points.Add({Cages / Caged, EIcon::Lock, Caged > 1 ? FString::Printf(TEXT("%d friends"), Caged) : FString(TEXT("Friend")), Gold});
	}
	TArray<float> Used, Worded;
	for (const FPoint& P : Points)
	{
		const float Off = FRotator::NormalizeAxis((P.Where - Eye).Rotation().Yaw - Look.Yaw);
		const bool bSide = FMath::Abs(Off) > 90.f;   // behind us: it waits at the end of the strip on the shorter way round
		float X = Mid + FMath::Clamp(Off, -90.f, 90.f) * PerDegree;
		for (const float U : Used) if (FMath::Abs(X - U) < 42.f) X = U + (X < U || U > Mid + Half - 42.f ? -42.f : 42.f);
		Used.Add(X);
		const FLinearColor Color = P.Color.CopyWithNewOpacity(bSide ? .6f : 1.f);
		Icon(P.Which, X, Y + High * .5f, bSide ? 40 : 50, Color);
		const FString Words = FString::Printf(TEXT("%s  %dm"), *P.Name, FMath::RoundToInt32(FVector::Dist2D(Eye, P.Where) / 100.f));
		if (Worded.ContainsByPredicate([&](float U) { return FMath::Abs(X - U) < 150.f; })) continue;
		Worded.Add(X);
		const float Long = Wide(Words, 14, true);
		for (int32 i = 0; i < 2; ++i) Pill(X - Long * .5f - 12, Y + High - 2, Long + 24, 25, 1.f);
		Text(Words, X, Y + High - 1, 14, P.Color, true);
	}
}

/** Fresh blobs that slowly slide down and thin out. */
void AHuntHUD::DrawSplat(const AHunterCharacter* Hunter)
{
	const float Left = Hunter->SplatUntil - Hunter->ServerNow(), Age = AHunterCharacter::SplatSeconds - Left;
	if (Left <= 0.f) return;
	const float Fade = FMath::Clamp(Left / 2.2f, 0.f, 1.f), Pop = 1.f + .35f * FMath::Exp(-Age * 9.f);
	struct FBlot { float X, Y, Size, Slide; };
	static const FBlot Blots[] = {{.5f, .44f, 860, 26}, {.24f, .3f, 520, 34}, {.77f, .34f, 560, 30}, {.34f, .76f, 470, 16}, {.69f, .78f, 500, 18}, {.08f, .62f, 380, 24}, {.93f, .66f, 400, 22}};
	for (int32 i = 0; i < 7; ++i)
	{
		const FBlot& B = Blots[i];
		const float Size = B.Size * Pop * FMath::Lerp(.72f, 1.f, Fade), Down = B.Slide * Age;
		const FVector2D Flip(i & 1, (i >> 1) & 1);
		Picture("T_Splat", W * .5f + (B.X - .5f) * 1920.f - Size * .5f, B.Y * H - Size * .5f + Down, Size, Size * (1.f + Age * .03f), AWildWorld::Kind == EWild::Ruins ? FLinearColor(.1f, .08f, .1f, Fade) : FLinearColor(1, 1, 1, Fade), Flip, FVector2D(1, 1) - Flip);
	}
}

void AHuntHUD::DrawCage(const AAnimalCharacter* Deer)
{
	const float Mid = W * .5f, Y = 270.f, Now = GetWorld()->GetTimeSeconds(), Since = Now - Deer->MoveFlash;
	const bool bMissed = Since < .7f;
	const float Shake = bMissed ? FMath::Sin(Since * 60.f) * 10.f * (1.f - Since / .7f) : 0.f;
	const int32 N = Deer->Moves.Num();
	Board(Mid - 400 + Shake, Y - 40, 800, 280);
	Text(FString::Printf(TEXT("Your one chance to break out! %d seconds"), FMath::CeilToInt32(Deer->ChanceEnds - Deer->ServerNow())), Mid + Shake, Y, 22, HuntOrange, true);
	if (!N) Text(TEXT("A bolt came loose!"), Mid, Y + 74, 26, DeerGreen, true);
	float X = Mid - (N - 1) * 45.f + Shake;
	for (int32 i = 0; i < N; ++i, X += 90.f)
	{
		const bool bDone = i < Deer->MoveAt, bNext = i == Deer->MoveAt;
		if (bNext) Pill(X - 40, Y + 52, 80, 80, 1.f);
		if (bDone) Icon(EIcon::Star, X, Y + 92, 50, DeerGreen);
		else { const FString Name = KeyFor(EAct(int32(EAct::Forward) + Deer->Moves[i])); Key(Name, X - FMath::Max(48.f, Wide(Name, 18.f, true) + 27.f) * .5f, Y + 68, 48); }
	}
	if (Deer->MoveAt > 0) Bar(Mid - 160, Y + 142, 320, 24, FMath::Clamp((Deer->MovesEnd - Now) / AAnimalCharacter::MovesSeconds, 0.f, 1.f), Gold);
	else Text(bMissed ? TEXT("Clang! Start again") : TEXT("Press these keys in order"), Mid + Shake, Y + 144, 17, bMissed ? HuntOrange : HudDim, true);
	const int32 All = AAnimalCharacter::BoltsAlone;
	for (int32 i = 0; i < All; ++i) Icon(EIcon::Lock, Mid + (i - (All - 1) * .5f) * 56, Y + 200, 48, i < Deer->Bolts ? DeerGreen : FLinearColor(.17f, .13f, .1f));
}

/** What the round brought, and how far the next look is. */
void AHuntHUD::DrawFame(bool bPodium)
{
	const AHuntPlayerController* PC = CastChecked<AHuntPlayerController>(PlayerOwner);
	if (!PC->FameWon) return;
	const int32 Next = HuntLooks::NextNeeds(), Have = HuntLooks::Fame(), Lines = PC->NewLooks.Num();
	const float High = 112 + Lines * 38, X = W - 60 - 440, Y = bPodium ? H - 60 - High : 30.f;
	Board(X, Y, 440, High);
	Text(FString::Printf(TEXT("+%d fame"), PC->FameWon), X + 30, Y + 18, 22, Gold);
	for (int32 i = 0; i < Lines; ++i) Text(PC->NewLooks[i], X + 30, Y + 54 + i * 38, 18, DeerGreen);
	Text(Next ? FString::Printf(TEXT("Next look: %d of %d"), Have, Next) : FString(TEXT("You have every look")), X + 30, Y + High - 50, 15, HudDim);
}

/** What the tutorial wants now, and where. */
void AHuntHUD::DrawLesson(const AHuntLesson* Lesson)
{
	const AHuntLesson::FTask& Task = Lesson->Now();
	const float Long = 1060.f, X = W * .5f - Long * .5f, Y = 16.f;
	// Two or three lines, broken between words
	TArray<FString> Words, Lines;
	HuntKeys::Fill(Task.Text).ParseIntoArrayWS(Words);
	for (const FString& Word : Words)
	{
		if (Lines.Num() && Wide(Lines.Last() + TEXT(" ") + Word, 20, true) < Long - 190.f) Lines.Last() += TEXT(" ") + Word;
		else Lines.Add(Word);
	}
	const float High = 136.f + Lines.Num() * 32.f, Done = Lesson->SinceDone();
	const FLinearColor Side = Task.bHunter ? HuntOrange : DeerGreen;
	Board(X, Y, Long, High);
	Icon(Task.bHunter ? EIcon::Hunter : EIcon::Deer, X + 78, Y + High * .5f, 92, Side);
	Text(Task.Title, X + 146, Y + 26, 28, Side);
	for (int32 i = 0; i < Lines.Num(); ++i) Text(Lines[i], X + 146, Y + 70 + i * 32, 20, HudCream);
	Text(Lesson->IsOver() ? TEXT("Press Enter to go back to the menu") : TEXT("Enter: skip this"), X + 146, Y + High - 44, 15, Lesson->IsOver() ? Gold : HudDim);
	Text(FString::Printf(TEXT("%d of %d"), Lesson->At + 1, AHuntLesson::Tasks().Num()), X + Long - 110, Y + 32, 16, HudDim);
	if (Done < 1.1f) { const float Pop = 1.f + .5f * FMath::Square(FMath::Max(0.f, 1.f - Done * 4.f)); Icon(EIcon::Star, W * .5f, 330, 120 * Pop, Gold); Text(TEXT("Done!"), W * .5f, 396, 34 * Pop, Gold, true); return; }
	FVector Where;
	if (Lesson->Spot(Where)) Marker(Where, EIcon::Star, TEXT("Here"), Gold);
}

void AHuntHUD::DrawAwards()
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	const APodium* Podium = CastChecked<AHuntPlayerController>(PlayerOwner)->Podium;
	const bool bHunters = GS->Winner == EHuntTeam::Hunters;
	const TCHAR* Result = bHunters ? TEXT("Hunters win!") : TEXT("Animals win!");
	Board(W * .5f - Wide(Result, 50, true) * .5f - 70, 20, Wide(Result, 50, true) + 140, 124);
	Text(Result, W * .5f, 48, 50, bHunters ? HuntOrange : DeerGreen, true);
	for (int32 i = 0; i < GS->Podium.Num(); ++i)
	{
		const FVector P = Project(Podium->NameSpot(i));
		if (P.Z <= 0) continue;
		const FString Name = GS->Podium[i].Who.Replace(TEXT(" (computer)"), TEXT("")).Left(14);
		const float Long = FMath::Max(Wide(Name, i ? 20 : 26, true), 110.f) + 56.f;
		Pill(P.X / S - Long * .5f, P.Y / S - 14, Long, 72, 1.f);
		Text(Name, P.X / S, P.Y / S - 6, i ? 20 : 26, i ? HudCream : Gold, true);
		Text(GS->Podium[i].Detail, P.X / S, P.Y / S + (i ? 22 : 30), 15, HudDim, true);
	}
	// One award after the other
	const float Age = APodium::Seconds - (GS->SecondsLeft() - 9.f);
	for (int32 i = 0; i < GS->Awards.Num(); ++i)
	{
		const float In = FMath::Clamp((Age - .8f - i * 1.1f) * 4.f, 0.f, 1.f);
		if (In <= 0.f) break;
		const FHuntAward& A = GS->Awards[i];
		const float X = 60.f - (1.f - In) * 620.f, Y = 190.f + i * 168.f;
		Board(X, Y, 600, 156);
		Icon(A.bHunter ? EIcon::Hunter : Beast(), X + 82, Y + 78, 80, A.bHunter ? HuntOrange : DeerGreen);
		Text(A.Title, X + 140, Y + 26, 25, Gold);
		Text(A.Who.Left(24), X + 140, Y + 66, 20, HudCream);
		Text(A.Detail, X + 140, Y + 100, 15, HudDim);
	}
}

void AHuntHUD::DrawLock(const AAnimalCharacter* Deer)
{
	const float Mid = W * .5f, Long = 540.f, X = Mid - Long * .5f, Y = 640.f;
	const float SinceMiss = GetWorld()->GetTimeSeconds() - Deer->PickFlash;
	const bool bMissed = SinceMiss < .7f;
	const float Shake = bMissed ? FMath::Sin(SinceMiss * 60.f) * 10.f * (1.f - SinceMiss / .7f) : 0.f;
	Board(X - 60 + Shake, Y - 110, Long + 120, 270);
	Text(bMissed ? FString(TEXT("Clang! The hunters heard that")) : HuntKeys::Fill(TEXT("Press {Interact} when the marker is in the green")), Mid + Shake, Y - 72, 20, bMissed ? HuntOrange : HudCream, true);
	Bar(X, Y - 6, Long, 48, 0.f, HudCream);
	Box("T_BarFill", X + (Deer->PickZone - Deer->PickWidth() * .5f) * Long, Y + 3, Deer->PickWidth() * Long, 30, 12, .25f, DeerGreen);
	Box("T_BarFill", X + Deer->PickMarker() * Long - 7, Y - 14, 14, 64, 7, .25f, FLinearColor::White);
	for (int32 i = 0; i < Deer->PinsNeeded(); ++i) Icon(EIcon::Lock, Mid - (Deer->PinsNeeded() - 1) * 30 + i * 60, Y + 84, 54, i < Deer->Pin ? DeerGreen : FLinearColor(.17f, .13f, .1f));
	Key(KeyFor(EAct::Jump), X + Long - 96, Y + 66, 38); Text(TEXT("Stop"), X + Long - 148, Y + 72, 15, HudDim);
}
