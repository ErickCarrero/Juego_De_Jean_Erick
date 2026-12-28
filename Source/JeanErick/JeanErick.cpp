// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "JeanErick.h"
#include "Modules/ModuleManager.h"
#include "Engine/Engine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/CommandLine.h"
#include "Misc/MessageDialog.h"
#include "Misc/NetworkVersion.h"
#include "Misc/Parse.h"
#include "IdiomaJE.h"

// Subir este numero cada vez que cambie lo que se replica en la patrulla. El motor rechaza al invitado con otro numero.
constexpr uint32 VersionPatrulla=2;

class FJeanErickModulo : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override
	{
		uint32 Version=VersionPatrulla;
#if !UE_BUILD_SHIPPING
		FParse::Value(FCommandLine::Get(),TEXT("VersionRedQA="),Version);
#endif
		FNetworkVersion::SetGameNetworkProtocolVersion(Version);
		FCoreDelegates::OnPostEngineInit.AddLambda([]()
		{
			if(!GEngine) return;
			GEngine->OnNetworkFailure().AddLambda([](UWorld*,UNetDriver*,ENetworkFailure::Type Fallo,const FString&)
			{
				if(Fallo!=ENetworkFailure::OutdatedClient && Fallo!=ENetworkFailure::OutdatedServer) return;
				UE_LOG(LogJeanErick,Warning,TEXT("RED_VERSION distinta"));
				FMessageDialog::Open(EAppMsgType::Ok,IdiomaJE::Texto(TEXT("Los dos jugadores necesitan la misma versión del juego.")));
			});
		});
	}
};

IMPLEMENT_PRIMARY_GAME_MODULE( FJeanErickModulo, JeanErick, "JeanErick" );

DEFINE_LOG_CATEGORY(LogJeanErick)