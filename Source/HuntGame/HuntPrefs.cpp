#include "HuntPrefs.h"
#include "Misc/ConfigCacheIni.h"

static const TCHAR* Part = TEXT("HuntGame");

float HuntPrefs::Get(const TCHAR* Name, float Usual) { float V = Usual; GConfig->GetFloat(Part, Name, V, GGameUserSettingsIni); return V; }
int32 HuntPrefs::GetInt(const TCHAR* Name, int32 Usual) { int32 V = Usual; GConfig->GetInt(Part, Name, V, GGameUserSettingsIni); return V; }
void HuntPrefs::Set(const TCHAR* Name, float Value) { GConfig->SetFloat(Part, Name, Value, GGameUserSettingsIni); }
void HuntPrefs::SetInt(const TCHAR* Name, int32 Value) { GConfig->SetInt(Part, Name, Value, GGameUserSettingsIni); Save(); }
void HuntPrefs::Save() { GConfig->Flush(false, GGameUserSettingsIni); }
