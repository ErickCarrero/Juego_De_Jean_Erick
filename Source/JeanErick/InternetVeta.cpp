#include "InternetVeta.h"
#include "OnlineSubsystem.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Engine/Engine.h"
#include "Engine/NetDriver.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/PlatformApplicationMisc.h"
#include "IPAddress.h"
#include "Widgets/Text/STextBlock.h"

namespace InternetVeta
{
	static bool Hex(const FString& S,int N)
	{
		if(S.Len()!=N) return false;
		for(TCHAR C:S) if(!FChar::IsHexDigit(C)) return false;
		return true;
	}

	static bool Leer(const FString& Codigo,FString& Destino)
	{
		FString Id,Clave;
		if(!Codigo.TrimStartAndEnd().Split(TEXT("/"),&Id,&Clave) ||
			!Id.RemoveFromStart(TEXT("V9-")) || !Hex(Id,32) || !Hex(Clave,24)) return false;
		Destino=TEXT("[EOS:")+Id.ToLower()+TEXT("]?Clave=")+Clave.ToLower();
		return true;
	}

	void Copiar(UWorld* Mundo)
	{
		auto* Driver=Mundo?Mundo->GetNetDriver():nullptr;
		if(!Driver || Mundo->GetNetMode()!=NM_ListenServer) return;
		const auto Addr=Driver->GetLocalAddr();
		FString Id=Addr.IsValid()?Addr->ToString(false):FString(),Clave;
		if(!Id.RemoveFromStart(TEXT("EOS:")) || !Hex(Id,32) ||
			!FParse::Value(FCommandLine::Get(),TEXT("ClaveVeta="),Clave) || !Hex(Clave,24)) return;
		FPlatformApplicationMisc::ClipboardCopy(*(TEXT("V9-")+Id+TEXT("/")+Clave));
		GEngine->AddOnScreenDebugMessage(-1,9.f,FColor::Cyan,TEXT("VETA-9  |  Invitación copiada / Invite copied"));
	}

	void Conectar(APlayerController* PC,TSharedRef<STextBlock> Texto,bool EN,bool Host,
		const FString& Nombre,const FString& Codigo,int Slot,bool Archer)
	{
		auto Aviso=[Weak=TWeakPtr<STextBlock>(Texto)](const TCHAR* T)
		{
			if(auto W=Weak.Pin()) W->SetText(FText::FromString(T));
		};
		FString Url;
		if(!Host && !Leer(Codigo,Url))
			return Aviso(EN?TEXT("Paste the entire V9- invitation."):TEXT("Pega la invitación completa que empieza por V9-."));
		auto* OSS=IOnlineSubsystem::Get();
		if(!PC || !OSS || OSS->GetSubsystemName()!=FName(TEXT("EOS")) || !OSS->GetIdentityInterface().IsValid())
			return Aviso(EN?TEXT("Epic is not set up on this PC. Switch to LAN."):TEXT("Falta configurar Epic en este equipo. Puedes cambiar a LAN."));
		auto Identidad=OSS->GetIdentityInterface();
		auto Viajar=[Weak=TWeakObjectPtr<APlayerController>(PC),Panel=TWeakPtr<STextBlock>(Texto),Aviso,EN,Host,Nombre,Slot,Url,Archer]()
		{
			auto* Jugador=Weak.Get();
			if(!Jugador || !Panel.IsValid()) return;
			auto* Def=GEngine->NetDriverDefinitions.FindByPredicate([](const FNetDriverDefinition& D){return D.DefName==NAME_GameNetDriver;});
			const TCHAR* Ruta=TEXT("/Script/SocketSubsystemEOS.NetDriverEOS");
			auto* Clase=LoadClass<UNetDriver>(nullptr,Ruta);
			if(!Def || !Clase || !Clase->GetDefaultObject<UNetDriver>()->IsAvailable())
				return Aviso(EN?TEXT("Epic P2P unavailable."):TEXT("El transporte P2P de Epic no está disponible."));
			Def->DriverClassName=Def->DriverClassNameFallback=FName(Ruta);
			const FString Opciones=Nombre+TEXT("?ClaseVeta=")+(Archer?TEXT("Archer"):TEXT("Filo"));
			FString Flags=TEXT(" -RedVeta -SinMenu -VetaEOS");
			if(Host) Flags+=FString::Printf(TEXT(" -ClaveVeta=%s -RanuraVeta=%d"),*FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(24).ToLower(),Slot);
			FCommandLine::Append(*Flags);
			UGameplayStatics::SetGamePaused(Jugador,false);
			if(Host)
				UGameplayStatics::OpenLevel(Jugador,TEXT("/Game/ThirdPerson/Lvl_ThirdPerson"),true,
					TEXT("listen?game=/Script/JeanErick.PartidaVeta?Piloto=")+Opciones);
			else Jugador->ClientTravel(Url+TEXT("?Piloto=")+Opciones,TRAVEL_Absolute);
		};
		if(Identidad->GetLoginStatus(0)==ELoginStatus::LoggedIn) return Viajar();
		static bool Pendiente=false;
		if(Pendiente) return Aviso(EN?TEXT("Waiting for Epic…"):TEXT("Esperando a Epic…"));
		Pendiente=true;
		Aviso(EN?TEXT("Sign in through Epic to continue."):TEXT("Inicia sesión en Epic para continuar."));
		auto Handle=MakeShared<FDelegateHandle>();
		*Handle=Identidad->AddOnLoginCompleteDelegate_Handle(0,FOnLoginCompleteDelegate::CreateLambda(
			[Handle,Aviso,EN,Viajar](int32 Num,bool Ok,const FUniqueNetId&,const FString&)
			{
				// Desregistrar el delegado puede destruir sus capturas durante el callback.
				auto Continuar=Viajar;
				auto Informar=Aviso;
				const bool Ingles=EN;
				FDelegateHandle Registro=*Handle;
				Pendiente=false;
				if(auto* S=IOnlineSubsystem::Get();S && S->GetIdentityInterface().IsValid())
					S->GetIdentityInterface()->ClearOnLoginCompleteDelegate_Handle(Num,Registro);
				if(Ok) Continuar();
				else Informar(Ingles?TEXT("Epic sign-in cancelled or failed."):TEXT("Inicio de sesión cancelado o fallido."));
			}));
		if(!Identidad->Login(0,FOnlineAccountCredentials(TEXT("accountportal"),TEXT(""),TEXT(""))) && Pendiente)
		{
			Pendiente=false;
			Identidad->ClearOnLoginCompleteDelegate_Handle(0,*Handle);
			Aviso(EN?TEXT("Epic sign-in unavailable."):TEXT("No se pudo iniciar sesión con Epic."));
		}
	}

#if !UE_BUILD_SHIPPING
	bool Probar()
	{
		const FString Id=TEXT("0123456789abcdef0123456789abcdef");
		const FString Entrada=TEXT("V9-")+Id+TEXT("/0123456789abcdef01234567");
		FString Url;
		if(!Leer(Entrada,Url)) return false;
		FURL Ruta(nullptr,*Url,TRAVEL_Absolute);
		return Ruta.Valid && Ruta.Host==TEXT("EOS:")+Id && Ruta.HasOption(TEXT("Clave=0123456789abcdef01234567"))
			&& !Leer(Entrada+TEXT("?listen"),Url) && !Leer(TEXT("127.0.0.1/abc"),Url) && !Leer(Entrada.LeftChop(1),Url);
	}
#endif
}
