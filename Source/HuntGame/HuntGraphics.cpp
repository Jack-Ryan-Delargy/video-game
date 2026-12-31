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

static int32 GfxLevel = 3, GfxWanted = HuntGraphics::Auto;
static bool bGfxBegun = false, bGfxFixed = false;
static double GfxSum = 0., GfxQuiet = 0.;
static int32 GfxFrames = 0, GfxSlow = 0;

const TCHAR* HuntGraphics::Name(int32 L)
{
	static const TCHAR* Names[Levels] = {TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Best")};
	return Names[FMath::Clamp(L, 0, Levels - 1)];
}

int32 HuntGraphics::Choice() { return GfxWanted; }
int32 HuntGraphics::Now() { return GfxLevel; }

static void GfxUse(int32 L)
{
	GfxLevel = FMath::Clamp(L, 0, HuntGraphics::Levels - 1);
	static const float Sharp[] = {62.f, 80.f, 100.f, 100.f};
	Scalability::FQualityLevels Q;
	Q.SetFromSingleQualityLevel(GfxLevel);
	Q.ResolutionQuality = Sharp[GfxLevel];
	Q.ViewDistanceQuality = 3;                          // bushes and grass must not end earlier for anybody
	Q.FoliageQuality = 3;
	Q.ShadowQuality = FMath::Max(1, GfxLevel);             // a shadow gives an animal away, so everybody has them
	Q.TextureQuality = 3;                               // the game has almost no textures
	Scalability::SetQualityLevels(Q, true);
	// Finishing touches that a weak PC is better off without. They hide and reveal nobody.
	for (const TCHAR* Name : {TEXT("r.ContactShadows"), TEXT("r.LightShaftQuality")})
		if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name)) V->Set(GfxLevel >= 2 ? 1 : 0, ECVF_SetByCode);
	GfxSum = 0.; GfxFrames = GfxSlow = 0; GfxQuiet = 4.;
	UE_LOG(LogHunt, Log, TEXT("Graphics: %s%s"), HuntGraphics::Name(GfxLevel), GfxWanted == HuntGraphics::Auto ? TEXT(", chosen by itself") : TEXT(""));
}

void HuntGraphics::Begin()
{
	if (bGfxBegun) return;
	bGfxBegun = true;
	int32 Test = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("HuntQuality="), Test)) { bGfxFixed = true; GfxWanted = Test; GfxUse(Test); return; }
	if (FApp::IsUnattended() || FParse::Param(FCommandLine::Get(), TEXT("RenderOffscreen")) || !FApp::CanEverRender()) { bGfxFixed = true; return; }   // test pictures always look the same
	GfxWanted = FMath::Clamp(HuntPrefs::GetInt(TEXT("Graphics"), Auto), Auto, Levels - 1);
	if (GfxWanted != Auto) { GfxUse(GfxWanted); return; }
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
	GfxUse(Found);
}

void HuntGraphics::Choose(int32 L)
{
	GfxWanted = FMath::Clamp(L, Auto, Levels - 1);
	HuntPrefs::SetInt(TEXT("Graphics"), GfxWanted);
	if (GfxWanted == Auto) { HuntPrefs::SetInt(TEXT("GraphicsAuto"), -1); bGfxBegun = bGfxFixed = false; Begin(); }
	else GfxUse(GfxWanted);
}

void HuntGraphics::Watch(float Dt, bool bCounts)
{
	if (bGfxFixed || GfxWanted != Auto || GfxLevel <= 0) return;
	if (!bCounts || !FApp::HasFocus()) { GfxQuiet = 4.; GfxSum = 0.; GfxFrames = 0; return; }
	if (GfxQuiet > 0.) { GfxQuiet -= Dt; return; }   // loading and switching always stutter
	GfxSum += Dt; ++GfxFrames;
	if (GfxSum < 8.) return;
	const float Rate = GfxFrames / GfxSum;
	GfxSum = 0.; GfxFrames = 0;
	GfxSlow = Rate < 48.f ? GfxSlow + 1 : 0;
	if (GfxSlow < 2) return;   // for 16 seconds in a row
	UE_LOG(LogHunt, Log, TEXT("Graphics: only %.0f pictures a second"), Rate);
	GfxUse(GfxLevel - 1);
	HuntPrefs::SetInt(TEXT("GraphicsAuto"), GfxLevel);
}
