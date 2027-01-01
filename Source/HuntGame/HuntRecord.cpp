#include "HuntRecord.h"
#include "HuntGame.h"
#include "HuntPrefs.h"
#include "HAL/FileManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

void HuntRecord::Write(const FRound& R)
{
	FString Folder = FPaths::GetPath(HuntPrefs::File());   // next to the player's settings
	if (Folder.IsEmpty()) Folder = FPaths::ProjectSavedDir();   // in tests
	const FString Path = FPaths::Combine(Folder, TEXT("Rounds.csv"));
	FString Version, Text;
	GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Version, GGameIni);
	if (!FPaths::FileExists(Path)) Text = TEXT("When,Version,Map,Winner,How,Hunters,Animals,Of those computer players,Animals still free,Coins hunters earned,Coins animals earned,Seconds played,Time limit\r\n");
	Text += FString::Printf(TEXT("%s,%s,%s,%s,\"%s\",%d,%d,%d,%d,%d,%d,%d,%d\r\n"), *FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M")), *Version, *R.Map, *R.Winner, *R.Why.Replace(TEXT("\""), TEXT("'")),
		R.Hunters, R.Animals, R.Bots, R.Free, R.HunterCoins, R.AnimalCoins, R.Lasted, R.Limit);
	const bool bSaved = FFileHelper::SaveStringToFile(Text, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
	UE_LOG(LogHunt, Log, TEXT("This round %s Rounds.csv"), bSaved ? TEXT("is in") : TEXT("could not be written to"));
}
