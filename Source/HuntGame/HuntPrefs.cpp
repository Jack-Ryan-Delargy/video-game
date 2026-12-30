#include "HuntPrefs.h"
#include "Misc/ConfigCacheIni.h"

static const TCHAR* PrefPart = TEXT("HuntGame");

float HuntPrefs::Get(const TCHAR* Name, float Usual) { float V = Usual; GConfig->GetFloat(PrefPart, Name, V, GGameUserSettingsIni); return V; }
int32 HuntPrefs::GetInt(const TCHAR* Name, int32 Usual) { int32 V = Usual; GConfig->GetInt(PrefPart, Name, V, GGameUserSettingsIni); return V; }
void HuntPrefs::Set(const TCHAR* Name, float Value) { GConfig->SetFloat(PrefPart, Name, Value, GGameUserSettingsIni); }
void HuntPrefs::SetInt(const TCHAR* Name, int32 Value) { GConfig->SetInt(PrefPart, Name, Value, GGameUserSettingsIni); Save(); }
void HuntPrefs::Save() { GConfig->Flush(false, GGameUserSettingsIni); }
