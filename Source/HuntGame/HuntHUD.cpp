#include "HuntHUD.h"
#include "DeerCharacter.h"
#include "HunterCharacter.h"
#include "HuntItems.h"
#include "HuntPlayerController.h"
#include "HuntState.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

static const FLinearColor Cream(1.f, .93f, .8f), HuntOrange(1.f, .42f, .1f), DeerGreen(.55f, .9f, .4f), Blue(.3f, .85f, .95f), Dim(.75f, .7f, .62f);

AHuntHUD::AHuntHUD()
{
	static ConstructorHelpers::FObjectFinder<UFont> Found(TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	BaseFont = Found.Object;
}

void AHuntHUD::Text(const FString& Str, float X, float Y, float Size, FLinearColor Color, bool bCenter, bool bBold)
{
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", FMath::Max(6, FMath::RoundToInt(Size * S)));
	if (bCenter && FSlateApplication::IsInitialized())
		X -= FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Str, Font).X * .5f / S;
	FCanvasTextItem Item(FVector2D(X * S, Y * S), FText::FromString(Str), BaseFont, Color);
	Item.SlateFontInfo = Font;   // the exact size, instead of a scaled one
	Item.EnableShadow(FLinearColor(0, 0, 0, .7f), FVector2D(1.5f, 1.5f));
	Canvas->DrawItem(Item);
}

void AHuntHUD::Panel(float X, float Y, float Wide, float High, float Alpha)
{
	FCanvasTileItem T(FVector2D(X, Y) * S, FVector2D(Wide, High) * S, FLinearColor(.03f, .02f, .015f, Alpha));
	T.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(T);
}

void AHuntHUD::Bar(float X, float Y, float Wide, float High, float Fraction, FLinearColor Color)
{
	Panel(X - 2, Y - 2, Wide + 4, High + 4);
	FCanvasTileItem T(FVector2D(X, Y) * S, FVector2D(Wide * FMath::Clamp(Fraction, 0.f, 1.f), High) * S, Color);
	Canvas->DrawItem(T);
}

void AHuntHUD::DrawHUD()
{
	Super::DrawHUD();
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	const AHuntPlayerController* PC = Cast<AHuntPlayerController>(PlayerOwner);
	static const bool bPhotos = FParse::Param(FCommandLine::Get(), TEXT("HuntPhotos"));
	if (!Canvas || !GS || !PC || bPhotos) return;
	S = Canvas->SizeY / 1080.f;
	W = Canvas->SizeX / S;
	H = 1080.f;

	if (GS->Phase == EHuntPhase::Lobby) DrawLobby(); else DrawRound();
	float Y = 150.f;
	const float Now = GetWorld()->GetTimeSeconds();
	if (GS->Phase != EHuntPhase::Lobby)
		for (const AHuntGameState::FLine& L : GS->Feed)
		{
			const float Age = Now - L.Time;
			if (Age > 7.f) continue;
			Text(L.Text, W * .5f, Y, 20, Cream.CopyWithNewOpacity(FMath::Clamp(7.f - Age, 0.f, 1.f)), true);
			Y += 34.f;
		}
	if (PC->bShowScores && GS->Phase != EHuntPhase::Lobby && GS->Phase != EHuntPhase::Results) DrawScores(300);
	if (PC->bAskLeave)
	{
		Panel(W * .5f - 330, 480, 660, 100, .85f);
		Text(TEXT("Leave the game?   Y: leave    Esc: stay"), W * .5f, 512, 24, Cream, true);
	}
}

void AHuntHUD::DrawScores(float Y)
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	TArray<AHuntPlayerState*> All;
	for (APlayerState* P : GS->PlayerArray) if (AHuntPlayerState* H1 = Cast<AHuntPlayerState>(P)) All.Add(H1);
	All.Sort([](const AHuntPlayerState& A, const AHuntPlayerState& B) { return A.Points > B.Points; });
	const float X = W * .5f - 380.f;
	Panel(X - 20, Y, 800, 60 + All.Num() * 36);
	Text(TEXT("Player"), X, Y + 12, 16, Dim); Text(TEXT("Team"), X + 380, Y + 12, 16, Dim);
	Text(TEXT("Catches"), X + 500, Y + 12, 16, Dim); Text(TEXT("Rescues"), X + 595, Y + 12, 16, Dim); Text(TEXT("Points"), X + 695, Y + 12, 16, Dim);
	Y += 46;
	for (const AHuntPlayerState* P : All)
	{
		const bool bHunter = P->Team == EHuntTeam::Hunters;
		Text(P->GetPlayerName() + (P->bOut ? TEXT("  (out)") : TEXT("")), X, Y, 18, P == PlayerOwner->PlayerState ? FLinearColor::White : Cream, false, P == PlayerOwner->PlayerState);
		if (P->Team != EHuntTeam::None) Text(bHunter ? TEXT("Hunter") : TEXT("Deer"), X + 380, Y, 18, bHunter ? HuntOrange : DeerGreen);
		Text(FString::FromInt(P->Catches), X + 520, Y, 18, Cream); Text(FString::FromInt(P->Rescues), X + 615, Y, 18, Cream); Text(FString::FromInt(P->Points), X + 710, Y, 18, Cream);
		Y += 36;
	}
}

void AHuntHUD::DrawLobby()
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	const AHuntPlayerState* Me = PlayerOwner->GetPlayerState<AHuntPlayerState>();
	const bool bHost = PlayerOwner->HasAuthority();
	Text(TEXT("Hunters vs Animals"), W * .5f, 90, 52, Cream, true);
	Text(TEXT("Autumn forest"), W * .5f, 170, 24, HuntOrange, true);
	Panel(80, 260, 560, 480);
	Text(TEXT("In the lobby"), 110, 280, 24, HuntOrange);
	float Y = 330;
	for (APlayerState* P : GS->PlayerArray)
	{
		const AHuntPlayerState* HP = Cast<AHuntPlayerState>(P);
		if (!HP || HP->IsABot()) continue;
		const FString Wish = HP->Wish == EHuntTeam::Hunters ? TEXT("wants to hunt") : HP->Wish == EHuntTeam::Animals ? TEXT("wants to be a deer") : TEXT("either team");
		Text(HP->GetPlayerName().Left(20), 110, Y, 20, Cream); Text(Wish, 400, Y + 2, 16, Dim, false, false);
		Y += 38;
	}
	if (!GS->HostAddress.IsEmpty()) Text(TEXT("Friends on your network can join at ") + GS->HostAddress, 110, 700, 15, Blue, false, false);
	Panel(80, 770, 560, 190);
	const TCHAR* Wish = !Me || Me->Wish == EHuntTeam::None ? TEXT("either") : Me->Wish == EHuntTeam::Hunters ? TEXT("hunter") : TEXT("deer");
	Text(bHost ? TEXT("Enter   Start the round") : TEXT("Waiting for the host to start"), 110, 790, 22, Cream);
	Text(FString::Printf(TEXT("T   Your team next round: %s"), Wish), 110, 835, 20, Cream);
	Text(FString::Printf(TEXT("%sComputer players: %s"), bHost ? TEXT("B   ") : TEXT(""), GS->bBots ? TEXT("on") : TEXT("off")), 110, 875, 20, Cream);
	Text(TEXT("Esc   Leave"), 110, 915, 20, Cream);
}

void AHuntHUD::DrawRound()
{
	const AHuntGameState* GS = GetWorld()->GetGameState<AHuntGameState>();
	const AHuntPlayerController* PC = Cast<AHuntPlayerController>(PlayerOwner);
	const AHuntPlayerState* PS = PlayerOwner->GetPlayerState<AHuntPlayerState>();
	const AHunterCharacter* Hunter = Cast<AHunterCharacter>(PlayerOwner->GetPawn());
	const ADeerCharacter* Deer = Cast<ADeerCharacter>(PlayerOwner->GetPawn());
	const float Mid = W * .5f;

	if (GS->Phase == EHuntPhase::Results)
	{
		const bool bHunters = GS->Winner == EHuntTeam::Hunters;
		Panel(0, 210, W, 130, .5f);
		Text(bHunters ? TEXT("Hunters win!") : TEXT("Animals win!"), Mid, 230, 54, bHunters ? HuntOrange : DeerGreen, true);
		DrawScores(380);
		Text(FString::Printf(TEXT("Next round in %d"), FMath::CeilToInt(GS->SecondsLeft())), Mid, 960, 22, Cream, true);
		return;
	}

	// Clock and how many animals are still free
	const int32 Left = FMath::Max(0, FMath::CeilToInt((GS->Phase == EHuntPhase::Hide ? GS->PhaseEnds : GS->RoundEnds) - GS->GetServerWorldTimeSeconds()));
	const bool bFinal = GS->Phase == EHuntPhase::FinalPush;
	Panel(Mid - 150, 20, 300, 112);
	Text(FString::Printf(TEXT("%d:%02d"), Left / 60, Left % 60), Mid, 24, 40, bFinal ? HuntOrange : Cream, true);
	Text(GS->Phase == EHuntPhase::Hide ? TEXT("Animals are hiding") : bFinal ? TEXT("Final push") : TEXT("Hunt"), Mid, 96, 16, Dim, true);
	Panel(Mid + 165, 20, 190, 54);
	Text(FString::Printf(TEXT("Free: %d / %d"), GS->AnimalsFree, GS->AnimalsTotal), Mid + 260, 32, 20, DeerGreen, true);

	const AHuntCharacter* Me = Hunter ? static_cast<const AHuntCharacter*>(Hunter) : Deer;
	if (!Me)
	{
		Panel(Mid - 330, 960, 660, 60);
		const AHuntCharacter* Watched = Cast<AHuntCharacter>(PC->Watching);
		Text((PS && PS->bOut ? FString(TEXT("You are out this round.  ")) : FString()) + (Watched ? FString::Printf(TEXT("Watching %s   Space: next"), *Watched->PlayerLabel()) : FString()), Mid, 974, 20, Cream, true);
		return;
	}

	Text(Hunter ? TEXT("You are a hunter") : TEXT("You are a deer"), 40, 940, 24, Hunter ? HuntOrange : DeerGreen);
	Bar(40, 985, 300, 14, Me->Stamina, Me->bExhausted ? FLinearColor(.8f, .2f, .1f) : FLinearColor(.95f, .8f, .35f));
	Text(TEXT("Stamina (hold Shift to run)"), 40, 1006, 14, Dim, false, false);
	Text(Hunter ? TEXT("Left mouse: fire    Right mouse: zoom    Q: place net    Ctrl: sneak    E: catch") : TEXT("Left mouse: headbutt    Space: leap    Q: trick    Ctrl: lie low    E: climb a tree or pick a lock"), 40, 1032, 14, Dim, false, false);

	if (Hunter)
	{
		if (GS->Phase == EHuntPhase::Hide)
		{
			Panel(0, 0, W, H, .82f);
			Text(TEXT("The animals are hiding"), Mid, 420, 40, Cream, true);
			Text(FString::Printf(TEXT("You can hunt in %d"), Left), Mid, 490, 28, HuntOrange, true);
			Text(TEXT("Two darts put a deer to sleep. Then reach it and hold E."), Mid, 560, 20, Dim, true, false);
			return;
		}
		if (Hunter->IsDazed())
		{
			Panel(0, 0, W, H, .45f);
			Text(TEXT("Knocked down!"), Mid, 420, 44, HuntOrange, true);
			Text(TEXT("You dropped your things. Find them when you get up."), Mid, 490, 22, Cream, true);
			return;
		}
		Text(FString::Printf(TEXT("Nets: %d"), Hunter->Traps), 40, 905, 20, Cream);
		for (TActorIterator<ADroppedItem> It(GetWorld()); It; ++It)
		{
			const FVector P = Project(It->GetActorLocation() + FVector(0, 0, 90));
			if (P.Z > 0) Text(FString::Printf(TEXT("%s  %dm"), It->Item == EHuntItem::Rifle ? TEXT("Dart gun") : TEXT("Net"), FMath::RoundToInt(FVector::Dist(It->GetActorLocation(), Hunter->GetActorLocation()) / 100.f)), P.X / S, P.Y / S, 15, Blue, true);
		}
		if (!Hunter->bArmed) { Text(TEXT("Your dart gun is on the ground!"), Mid, 760, 26, HuntOrange, true); return; }
		const float R = Hunter->ReloadFraction(), Gap = Hunter->IsZoomed() ? 5.f : 9.f;
		const FLinearColor C = R < 1.f ? Dim.CopyWithNewOpacity(.5f) : Cream;
		for (const FVector2D& D : {FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1)})
		{
			const FVector2D A = (FVector2D(Mid, H * .5f) + D * Gap) * S, B = (FVector2D(Mid, H * .5f) + D * (Gap + 10)) * S;
			FCanvasLineItem L(A, B);
			L.SetColor(C); L.LineThickness = 2.f;
			Canvas->DrawItem(L);
		}
		if (R < 1.f) { Bar(Mid - 60, H * .5f + 42, 120, 7, R, Blue); Text(TEXT("Reloading"), Mid, H * .5f + 54, 13, Dim, true); }
	}
	else
	{
		const FVector Eye = PlayerOwner->PlayerCameraManager->GetCameraLocation();
		for (TActorIterator<ADeerCharacter> It(GetWorld()); It; ++It)
		{
			if (*It == Deer || It->bDecoy) continue;
			const FVector P = Project(It->GetActorLocation() + FVector(0, 0, 130));
			if (P.Z <= 0) continue;
			const bool bCaged = It->State == EAnimalState::Caged;
			Text(FString::Printf(TEXT("%s%s  %dm"), *It->PlayerLabel().Left(12), bCaged ? TEXT(" (caged)") : It->State == EAnimalState::Asleep ? TEXT(" (asleep)") : TEXT(""), FMath::RoundToInt(FVector::Dist(Eye, It->GetActorLocation()) / 100.f)), P.X / S, P.Y / S, 13, bCaged ? HuntOrange : DeerGreen, true);
		}
		static const TCHAR* Tricks[] = {TEXT("bush costume"), TEXT("mega bounce"), TEXT("fake deer")};
		Text(FString::Printf(TEXT("Q: %s"), Deer->bBush ? TEXT("drop the costume") : Tricks[int32(Deer->Trick)]), 40, 880, 20, Cream);
		Bar(40, 915, 180, 10, Deer->bBush ? 1.f : Deer->TrickFraction(), Blue);
		if (Deer->bPicking) DrawLock(Deer);
		if (Deer->State == EAnimalState::Free && Deer->IsTangled()) Text(TEXT("Tangled in a net! Tap Space fast to get out"), Mid, 700, 30, HuntOrange, true);
		if (Deer->bInTree) Text(TEXT("Hiding in a tree. Space: jump out, onto a hunter if you can"), Mid, 860, 20, Cream, true);
		else if (!Deer->bPicking && !Deer->FindInteractTarget() && Deer->CanClimb()) Text(TEXT("E: climb this tree"), Mid, 860, 20, Cream, true);
		if (Deer->State == EAnimalState::Asleep) { Panel(0, 0, W, H, .6f); Text(FString::Printf(TEXT("Asleep. Waking up in %d"), FMath::Max(0, FMath::CeilToInt(Deer->WakeAt - Deer->ServerNow()))), Mid, 480, 34, Blue, true); }
		else if (Deer->State == EAnimalState::Caged) Text(bFinal ? TEXT("Caged until the end of the round") : TEXT("You are caged. A free friend can let you out."), Mid, 760, 26, HuntOrange, true);
		else if (Deer->IsSlowed()) Text(TEXT("Hit by a dart! One more and you fall asleep."), Mid, 760, 26, Blue, true);
	}
	if (Me->InteractProgress > 0.f) Bar(Mid - 130, 660, 260, 16, Me->InteractProgress, Hunter ? HuntOrange : DeerGreen);
	const AHuntCharacter* T = Deer && Deer->bPicking ? nullptr : Me->FindInteractTarget();
	if (T)
		Text(Hunter ? FString::Printf(TEXT("Hold E to catch %s"), *T->PlayerLabel()) : FString::Printf(TEXT("E: pick the lock to free %s"), *T->PlayerLabel()), Mid, 620, 24, Cream, true);
}

void AHuntHUD::DrawLock(const ADeerCharacter* Deer)
{
	const float Mid = W * .5f, Wide = 520.f, X = Mid - Wide * .5f, Y = 640.f;
	const float SinceMiss = GetWorld()->GetTimeSeconds() - Deer->PickFlash;
	Panel(X - 30, Y - 80, Wide + 60, 190, .75f);
	Text(SinceMiss < .7f ? TEXT("Clang! The hunters heard that") : TEXT("Press E when the marker is in the green"), Mid, Y - 66, 20, SinceMiss < .7f ? HuntOrange : Cream, true);
	Bar(X, Y, Wide, 30, 1.f, FLinearColor(.1f, .09f, .08f));
	Bar(X + (Deer->PickZone - Deer->PickWidth() * .5f) * Wide, Y, Deer->PickWidth() * Wide, 30, 1.f, DeerGreen);
	Bar(X + Deer->PickMarker() * Wide - 3, Y - 8, 6, 46, 1.f, FLinearColor::White);
	for (int32 i = 0; i < ADeerCharacter::Pins; ++i) Bar(Mid - 75 + i * 55, Y + 56, 40, 14, 1.f, i < Deer->Pin ? DeerGreen : FLinearColor(.3f, .27f, .24f));
	Text(TEXT("Space: stop"), Mid, Y + 80, 14, Dim, true, false);
}
