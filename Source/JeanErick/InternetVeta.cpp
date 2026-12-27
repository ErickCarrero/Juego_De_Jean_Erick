#include "InternetVeta.h"
#include "IdiomaJE.h"
#include "Sistema/DificultadJE.h"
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
	static TOptional<TPair<FName,FName>> TransporteAnterior;

	void SalirDePatrulla()
	{
		// El viewport y los argumentos de arranque sobreviven a OpenLevel.
		// Mantener las comillas originales de rutas y las opciones ajenas a la sala.
		const TCHAR* Cursor=FCommandLine::Get();
		FString Limpia,Token;
		while(*Cursor)
		{
			const TCHAR* Inicio=Cursor;
			FParse::Token(Cursor,Token,false);
			if(Cursor==Inicio) break;
			if(Token.Equals(TEXT("-RedVeta"),ESearchCase::IgnoreCase) ||
			   Token.Equals(TEXT("-SinMenu"),ESearchCase::IgnoreCase) ||
			   Token.Equals(TEXT("-VetaEOS"),ESearchCase::IgnoreCase) ||
			   Token.StartsWith(TEXT("-ClaveVeta=")) || Token.StartsWith(TEXT("-RanuraVeta="))) continue;
			Limpia.AppendChars(Inicio,int32(Cursor-Inicio));
		}
		FCommandLine::Set(*Limpia);
		if(TransporteAnterior.IsSet() && GEngine)
		{
			if(auto* Def=GEngine->NetDriverDefinitions.FindByPredicate([](const FNetDriverDefinition& D){return D.DefName==NAME_GameNetDriver;}))
			{
				Def->DriverClassName=TransporteAnterior->Key;
				Def->DriverClassNameFallback=TransporteAnterior->Value;
			}
			TransporteAnterior.Reset();
		}
	}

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
			!Id.RemoveFromStart(TEXT("SG-")) || !Hex(Id,32) || !Hex(Clave,24)) return false;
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
		FPlatformApplicationMisc::ClipboardCopy(*(TEXT("SG-")+Id+TEXT("/")+Clave));
		GEngine->AddOnScreenDebugMessage(-1,9.f,FColor::Cyan,IdiomaJE::Ingles()?TEXT("Suspicious Goods  |  Invite copied"):TEXT("Suspicious Goods  |  Invitación copiada"));
	}

	// Una sola autenticación para el usuario local. El panel que pidió viajar
	// puede haberse cerrado y vuelto a abrir mientras Epic responde.
	static TFunction<void(bool)> AlTerminar;
	bool Esperando() { return !!AlTerminar; }
	const TCHAR* Indicacion(bool EN)
	{
		return EN ? TEXT("Checking your Epic session. If prompted, use Alt+Tab to sign in through your browser.")
			: TEXT("Comprobando tu sesión de Epic. Si te pide autorización, usa Alt+Tab para entrar desde el navegador.");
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
			return Aviso(EN?TEXT("Paste the entire SG- invitation."):TEXT("Pega la invitación completa que empieza por SG-."));
		auto* OSS=IOnlineSubsystem::Get();
		if(!PC || !OSS || OSS->GetSubsystemName()!=FName(TEXT("EOS")) || !OSS->GetIdentityInterface().IsValid())
			return Aviso(EN?TEXT("Epic is not set up on this PC. Switch to LAN."):TEXT("Falta configurar Epic en este equipo. Puedes cambiar a LAN."));
		auto Identidad=OSS->GetIdentityInterface();
		auto Viajar=[Weak=TWeakObjectPtr<APlayerController>(PC),Panel=TWeakPtr<STextBlock>(Texto),Aviso,EN,Host,Nombre,Slot,Url,Archer]()
		{
			auto* Jugador=Weak.Get();
			if(!Jugador || !Panel.IsValid()) return;
#if !UE_BUILD_SHIPPING
			if(FParse::Param(FCommandLine::Get(),TEXT("SesionEpicQA")) && FParse::Param(FCommandLine::Get(),TEXT("MenuRedQA")))
			{
				UE_LOG(LogTemp,Display,TEXT("SESION_EPIC_QA autenticado=1"));
				Aviso(EN?TEXT("Epic account connected."):TEXT("Cuenta de Epic conectada."));
				return;
			}
#endif
			auto* Def=GEngine->NetDriverDefinitions.FindByPredicate([](const FNetDriverDefinition& D){return D.DefName==NAME_GameNetDriver;});
			const TCHAR* Ruta=TEXT("/Script/SocketSubsystemEOS.NetDriverEOS");
			auto* Clase=LoadClass<UNetDriver>(nullptr,Ruta);
			if(!Def || !Clase || !Clase->GetDefaultObject<UNetDriver>()->IsAvailable())
				return Aviso(EN?TEXT("Epic P2P unavailable."):TEXT("El transporte P2P de Epic no está disponible."));
			if(!TransporteAnterior.IsSet()) TransporteAnterior.Emplace(Def->DriverClassName,Def->DriverClassNameFallback);
			Def->DriverClassName=Def->DriverClassNameFallback=FName(Ruta);
			const FString Opciones=Nombre+TEXT("?ClaseVeta=")+(Archer?TEXT("Archer"):TEXT("Filo"));
			FString Flags=TEXT(" -RedVeta -SinMenu -VetaEOS");
			if(Host) Flags+=FString::Printf(TEXT(" -ClaveVeta=%s -RanuraVeta=%d"),*FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(24).ToLower(),Slot);
			FCommandLine::Append(*Flags);
			// El viewport sobrevive al viaje y conserva UIOnly si se sale desde el menú.
			Jugador->SetInputMode(FInputModeGameOnly());
			Jugador->SetShowMouseCursor(false);
			Jugador->FlushPressedKeys();
			UGameplayStatics::SetGamePaused(Jugador,false);
			if(Host)
				UGameplayStatics::OpenLevel(Jugador,TEXT("/Game/ThirdPerson/Lvl_ThirdPerson"),true,
					TEXT("listen?game=/Script/JeanErick.PartidaVeta?Piloto=")+Opciones+FString::Printf(TEXT("?Dificultad=%d"),DificultadJE::Elegida()));
			else Jugador->ClientTravel(Url+TEXT("?Piloto=")+Opciones,TRAVEL_Absolute);
		};
		if(Identidad->GetLoginStatus(0)==ELoginStatus::LoggedIn) return Viajar();
		const bool EnCurso=Esperando();
		AlTerminar=[Viajar,Aviso,EN](bool Ok)
		{
			if(Ok) Viajar();
			else Aviso(EN?TEXT("Epic sign-in cancelled or expired. Try again."):TEXT("Inicio de sesión cancelado o caducado. Vuelve a intentarlo."));
		};
		Aviso(Indicacion(EN));
		if(EnCurso) return;
		auto Handle=MakeShared<FDelegateHandle>();
		*Handle=Identidad->AddOnLoginCompleteDelegate_Handle(0,FOnLoginCompleteDelegate::CreateLambda(
			[Handle](int32 Num,bool Ok,const FUniqueNetId&,const FString&)
			{
				FDelegateHandle Registro=*Handle;
				if(auto* S=IOnlineSubsystem::Get();S && S->GetIdentityInterface().IsValid())
					S->GetIdentityInterface()->ClearOnLoginCompleteDelegate_Handle(Num,Registro);
				auto Continuar=MoveTemp(AlTerminar);
				AlTerminar=nullptr;
				if(Continuar) Continuar(Ok);
			}));
		// EOS intenta la sesión persistente y abre Account Portal si necesita autorización.
		if(!Identidad->AutoLogin(0) && Esperando())
		{
			AlTerminar=nullptr;
			Identidad->ClearOnLoginCompleteDelegate_Handle(0,*Handle);
			Aviso(EN?TEXT("Epic sign-in unavailable."):TEXT("No se pudo iniciar sesión con Epic."));
		}
	}

#if !UE_BUILD_SHIPPING
	bool Probar()
	{
		const FString Id=TEXT("0123456789abcdef0123456789abcdef");
		const FString Entrada=TEXT("SG-")+Id+TEXT("/0123456789abcdef01234567");
		FString Url;
		if(!Leer(Entrada,Url)) return false;
		FURL Ruta(nullptr,*Url,TRAVEL_Absolute);
		return Ruta.Valid && Ruta.Host==TEXT("EOS:")+Id && Ruta.HasOption(TEXT("Clave=0123456789abcdef01234567"))
			&& !Leer(Entrada+TEXT("?listen"),Url) && !Leer(TEXT("127.0.0.1/abc"),Url) && !Leer(Entrada.LeftChop(1),Url);
	}
#endif
}
