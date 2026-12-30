#include "HuntGraphics.h"
#include "HuntGame.h"
#include "HuntPrefs.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "RHI.h"
#include "Scalability.h"

static int32 Level = 3, Wanted = HuntGraphics::Auto;
static bool bBegun = false, bFixed = false;
static double Sum = 0., Quiet = 0.;
static int32 Frames = 0, Slow = 0;

const TCHAR* HuntGraphics::Name(int32 L)
{
	static const TCHAR* Names[Levels] = {TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Best")};
	return Names[FMath::Clamp(L, 0, Levels - 1)];
}

int32 HuntGraphics::Choice() { return Wanted; }
int32 HuntGraphics::Now() { return Level; }

static void Use(int32 L)
{
	Level = FMath::Clamp(L, 0, HuntGraphics::Levels - 1);
	static const float Sharp[] = {62.f, 80.f, 100.f, 100.f};
	Scalability::FQualityLevels Q;
	Q.SetFromSingleQualityLevel(Level);
	Q.ResolutionQuality = Sharp[Level];
	Q.ViewDistanceQuality = 3;                          // bushes and grass must not end earlier for anybody
	Q.FoliageQuality = 3;
	Q.ShadowQuality = FMath::Max(1, Level);             // a shadow gives an animal away, so everybody has them
	Q.TextureQuality = 3;                               // the game has almost no textures
	Scalability::SetQualityLevels(Q, true);
	Sum = 0.; Frames = Slow = 0; Quiet = 4.;
	UE_LOG(LogHunt, Log, TEXT("Graphics: %s%s"), HuntGraphics::Name(Level), Wanted == HuntGraphics::Auto ? TEXT(", chosen by itself") : TEXT(""));
}

void HuntGraphics::Begin()
{
	if (bBegun) return;
	bBegun = true;
	int32 Test = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("HuntQuality="), Test)) { bFixed = true; Wanted = Test; Use(Test); return; }
	if (FApp::IsUnattended() || FParse::Param(FCommandLine::Get(), TEXT("RenderOffscreen")) || !FApp::CanEverRender()) { bFixed = true; return; }   // test pictures always look the same
	Wanted = FMath::Clamp(HuntPrefs::GetInt(TEXT("Graphics"), Auto), Auto, Levels - 1);
	if (Wanted != Auto) { Use(Wanted); return; }
	// A new graphics card starts from scratch.
	const int32 Card = int32(GetTypeHash(GRHIAdapterName) & 0x7fffffff);
	int32 Found = HuntPrefs::GetInt(TEXT("GraphicsAuto"), -1);
	if (Found < 0 || HuntPrefs::GetInt(TEXT("GraphicsCard"), 0) != Card)
	{
		Scalability::FQualityLevels Q = Scalability::BenchmarkQualityLevels();
		Found = FMath::Clamp(FMath::Min3(Q.ShadowQuality, Q.PostProcessQuality, Q.EffectsQuality), 0, Levels - 1);
		UE_LOG(LogHunt, Log, TEXT("Graphics test on %s: level %d, CPU %.0f, GPU %.0f"), *GRHIAdapterName, Found, Q.CPUBenchmarkResults, Q.GPUBenchmarkResults);
		HuntPrefs::SetInt(TEXT("GraphicsCard"), Card);
		HuntPrefs::SetInt(TEXT("GraphicsAuto"), Found);
	}
	Use(Found);
}

void HuntGraphics::Choose(int32 L)
{
	Wanted = FMath::Clamp(L, Auto, Levels - 1);
	HuntPrefs::SetInt(TEXT("Graphics"), Wanted);
	if (Wanted == Auto) { HuntPrefs::SetInt(TEXT("GraphicsAuto"), -1); bBegun = bFixed = false; Begin(); }
	else Use(Wanted);
}

void HuntGraphics::Watch(float Dt, bool bCounts)
{
	if (bFixed || Wanted != Auto || Level <= 0) return;
	if (!bCounts || !FApp::HasFocus()) { Quiet = 4.; Sum = 0.; Frames = 0; return; }
	if (Quiet > 0.) { Quiet -= Dt; return; }   // loading and switching always stutter
	Sum += Dt; ++Frames;
	if (Sum < 8.) return;
	const float Rate = Frames / Sum;
	Sum = 0.; Frames = 0;
	Slow = Rate < 48.f ? Slow + 1 : 0;
	if (Slow < 2) return;   // for 16 seconds in a row
	UE_LOG(LogHunt, Log, TEXT("Graphics: only %.0f pictures a second"), Rate);
	Use(Level - 1);
	HuntPrefs::SetInt(TEXT("GraphicsAuto"), Level);
}
