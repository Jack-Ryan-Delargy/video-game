#include "HuntSteam.h"
#include "HuntGame.h"
#include "Engine/Engine.h"
#include "OnlineSubsystem.h"
#include "SocketSubsystem.h"
#include "Sockets.h"

#pragma warning(push)
#pragma warning(disable: 4996)
#include "steam/steam_api.h"
#include "steam/steam_gameserver.h"
#pragma warning(pop)

static const char* HostKey = "huntgame_host";
static const TCHAR* Letters = TEXT("23456789ABCDEFGHJKLMNPQRSTUVWXYZ");   // without 0, 1, I and O, which look alike
static FString Trouble;

/** A small sum over the account number, to catch typing mistakes. */
static uint64 Check(uint32 Account) { uint32 H = Account * 2654435761u; H ^= H >> 15; return (H * 31u >> 11) & 0xFF; }

bool HuntSteam::Ready()
{
	// The engine loads Steam. Without it, none of the Steam functions may be called.
	return IOnlineSubsystem::Get("Steam") && SteamUser() && SteamFriends() && SteamUser()->GetSteamID().IsValid();
}

FString HuntSteam::MyName() { return Ready() ? FString(UTF8_TO_TCHAR(SteamFriends()->GetPersonaName())) : FString(); }

FString HuntSteam::MyCode()
{
	if (!Ready()) return FString();
	const uint32 Account = SteamUser()->GetSteamID().GetAccountID();
	uint64 V = (uint64(Account) << 8) | Check(Account);
	FString Code;
	for (int32 i = 0; i < 8; ++i, V >>= 5) Code = FString::Chr(Letters[V & 31]) + (i == 4 ? TEXT("-") : TEXT("")) + Code;
	return Code;
}

FString HuntSteam::Address(const FString& Typed)
{
	const FString Clean = Typed.TrimStartAndEnd();
	if (Clean.Contains(TEXT(".")) || Clean == TEXT("localhost")) return Clean;   // a network address
	uint64 V = 0;
	int32 Count = 0;
	for (const TCHAR C : Clean.ToUpper())
	{
		if (C == '-' || C == ' ') continue;
		const TCHAR* At = FCString::Strchr(Letters, C);
		if (!At || !C) return FString();
		V = (V << 5) | uint64(At - Letters);
		++Count;
	}
	const uint32 Account = uint32(V >> 8);
	if (Count != 8 || Check(Account) != (V & 0xFF)) return FString();
	return FString::Printf(TEXT("steam.%llu"), CSteamID(Account, k_EUniversePublic, k_EAccountTypeIndividual).ConvertToUint64());
}

TArray<HuntSteam::FHost> HuntSteam::FriendsHosting()
{
	TArray<FHost> Found;
	if (!Ready()) return Found;
	ISteamFriends* S = SteamFriends();
	const int32 Count = S->GetFriendCount(k_EFriendFlagImmediate);
	for (int32 i = 0; i < Count; ++i)
	{
		const CSteamID Id = S->GetFriendByIndex(i, k_EFriendFlagImmediate);
		FriendGameInfo_t Game;
		if (!S->GetFriendGamePlayed(Id, &Game) || Game.m_gameID.AppID() != SteamUtils()->GetAppID()) continue;
		S->RequestFriendRichPresence(Id);   // the answer is there the next time we look
		const FString Map = UTF8_TO_TCHAR(S->GetFriendRichPresence(Id, HostKey));
		if (!Map.IsEmpty()) Found.Add({UTF8_TO_TCHAR(S->GetFriendPersonaName(Id)), FString::Printf(TEXT("steam.%llu"), Id.ConvertToUint64()), Map.Left(24)});
	}
	return Found;
}

/** Lets friends in. The engine only does this for games that it lists on Steam, which ours are not, and it drops everyone else without a word. */
class FDoorman
{
public:
	TAtomic<bool> bOpen{false};
	FDoorman() : OnKnock(this, &FDoorman::Knock) {}
private:
	STEAM_CALLBACK(FDoorman, Knock, P2PSessionRequest_t, OnKnock);   // comes in on the engine's Steam thread
};

void FDoorman::Knock(P2PSessionRequest_t* Request)
{
	if (!bOpen || !SteamNetworking()) return;
	const bool bIn = SteamNetworking()->AcceptP2PSessionWithUser(Request->m_steamIDRemote);
	UE_LOG(LogHunt, Log, TEXT("Somebody is connecting through Steam: %s"), bIn ? TEXT("let in") : TEXT("refused by Steam"));
}

void HuntSteam::SetHosting(const FString& Map)
{
	if (!Ready()) return;
	static FDoorman* Doorman = new FDoorman();   // stays for as long as the game runs
	Doorman->bOpen = !Map.IsEmpty();
	SteamFriends()->SetRichPresence(HostKey, Map.IsEmpty() ? nullptr : TCHAR_TO_UTF8(*Map));
}

/** Passes everything between a game on this PC (port 7790) and a host on Steam, so that one PC can test joining a host for real. */
static void Bridge(const FString& Code)
{
	static FSocket* Local = nullptr;
	static TSharedPtr<FInternetAddr> Guest;
	static int32 Out = 0, In = 0;
	ISocketSubsystem* Sockets = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	if (!Local)
	{
		Local = Sockets->CreateSocket(NAME_DGram, TEXT("HuntBridge"), false);
		const TSharedRef<FInternetAddr> At = Sockets->CreateInternetAddr();
		bool bValid = false;
		At->SetIp(TEXT("127.0.0.1"), bValid);
		At->SetPort(7790);
		Local->SetNonBlocking(true);
		UE_LOG(LogHunt, Log, TEXT("Bridge is %s"), Local->Bind(*At) ? TEXT("open") : TEXT("broken"));
		Guest = Sockets->CreateInternetAddr();
	}
	const CSteamID Host(FCString::Strtoui64(*HuntSteam::Address(Code).RightChop(6), nullptr, 10));
	uint8 Data[2048];
	int32 Size = 0;
	while (Local->RecvFrom(Data, sizeof(Data), Size, *Guest) && Size > 0)
	{
		SteamGameServerNetworking()->SendP2PPacket(Host, Data, Size, k_EP2PSendUnreliableNoDelay, 7777);
		if (++Out == 1) UE_LOG(LogHunt, Log, TEXT("Bridge: first packet to the host"));
	}
	uint32 Got = 0;
	CSteamID From;
	while (SteamGameServerNetworking()->ReadP2PPacket(Data, sizeof(Data), &Got, &From, 7777))
	{
		if (Guest->IsValid()) Local->SendTo(Data, Got, Size, *Guest);
		if (++In == 1) UE_LOG(LogHunt, Log, TEXT("Bridge: first packet back from the host"));
	}
}

void HuntSteam::TestServer()
{
	static int32 Step = 0;
	FString Code;
	if (Step == 2 && FParse::Value(FCommandLine::Get(), TEXT("HuntBridge="), Code)) Bridge(Code);
	ISteamGameServer* Server = Step < 2 && IOnlineSubsystem::Get("Steam") ? SteamGameServer() : nullptr;
	if (!Server) return;
	if (Step == 0)
	{
		Step = 1;
		Server->SetProduct("huntgame_test");
		Server->SetGameDescription("test");
		Server->SetDedicatedServer(true);
		Server->LogOnAnonymous();
	}
	else if (Server->BLoggedOn() && Server->GetSteamID().IsValid())
	{
		Step = 2;
		UE_LOG(LogHunt, Log, TEXT("Test server is steam.%llu"), Server->GetSteamID().ConvertToUint64());
	}
}

void HuntSteam::WatchForProblems()
{
	static bool bWatching = false;
	if (bWatching || !GEngine) return;
	bWatching = true;
	GEngine->OnNetworkFailure().AddLambda([](UWorld*, UNetDriver*, ENetworkFailure::Type Type, const FString& Why)
	{
		UE_LOG(LogHunt, Warning, TEXT("Connection problem %s: %s"), ENetworkFailure::ToString(Type), *Why);
		switch (Type)
		{
		case ENetworkFailure::OutdatedClient:
		case ENetworkFailure::OutdatedServer: Trouble = TEXT("You and the host have different versions of the game. Everyone needs the same download."); break;
		case ENetworkFailure::ConnectionLost: Trouble = TEXT("The host closed the game, or the connection dropped."); break;
		case ENetworkFailure::PendingConnectionFailure: Trouble = Why.Contains(TEXT("full")) ? TEXT("That game is full.") : TEXT("Could not reach the host. Is their game open and in the lobby?"); break;
		default: Trouble = TEXT("Could not reach the host. Check the code, and that their game is open."); break;
		}
	});
	GEngine->OnTravelFailure().AddLambda([](UWorld*, ETravelFailure::Type Type, const FString& Why)
	{
		UE_LOG(LogHunt, Warning, TEXT("Travel problem %s: %s"), ETravelFailure::ToString(Type), *Why);
		if (Trouble.IsEmpty()) Trouble = TEXT("Could not join that game.");
	});
}

FString HuntSteam::TakeProblem() { FString P = MoveTemp(Trouble); Trouble.Reset(); return P; }
