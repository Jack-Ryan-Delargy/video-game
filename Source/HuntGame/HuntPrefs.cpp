#include "HuntPrefs.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"

static const TCHAR* PrefPart = TEXT("HuntGame");

const FString& HuntPrefs::File()
{
	static const FString Path = []() -> FString
	{
#if WITH_EDITOR
		return GGameUserSettingsIni;
#else
		if (FString(FCommandLine::Get()).Contains(TEXT("-Hunt"))) return GGameUserSettingsIni;   // tests leave the player's own settings alone
		FString Mine = FPaths::Combine(FPlatformProcess::UserSettingsDir(), TEXT("WildlyUnfair"), TEXT("Settings.ini"));
		FPaths::NormalizeFilename(Mine);
		if (!FPaths::FileExists(Mine))
		{
			IFileManager::Get().MakeDirectory(*FPaths::GetPath(Mine), true);
			for (const TCHAR* Part : {TEXT("HuntGame"), TEXT("HuntKeys")})   // from older versions, which kept them in the game's folder
			{
				GConfig->SetString(Part, TEXT("Made"), TEXT("14"), Mine);
				if (const FConfigSection* Old = GConfig->GetSectionPrivate(Part, false, true, GGameUserSettingsIni))
					for (const auto& Row : *Old) GConfig->SetString(Part, *Row.Key.ToString(), *Row.Value.GetValue(), Mine);
			}
			GConfig->Flush(false, Mine);
		}
		return Mine;
#endif
	}();
	return Path;
}

float HuntPrefs::Get(const TCHAR* Name, float Usual) { float V = Usual; GConfig->GetFloat(PrefPart, Name, V, HuntPrefs::File()); return V; }
int32 HuntPrefs::GetInt(const TCHAR* Name, int32 Usual) { int32 V = Usual; GConfig->GetInt(PrefPart, Name, V, HuntPrefs::File()); return V; }
void HuntPrefs::Set(const TCHAR* Name, float Value) { GConfig->SetFloat(PrefPart, Name, Value, HuntPrefs::File()); }
void HuntPrefs::SetInt(const TCHAR* Name, int32 Value) { GConfig->SetInt(PrefPart, Name, Value, HuntPrefs::File()); Save(); }
void HuntPrefs::Save() { GConfig->Flush(false, HuntPrefs::File()); }
