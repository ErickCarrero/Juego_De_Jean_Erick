#include "NaveTiendaBlockout.h"
#include "InterfazJE.h"
#include "KitFilo.h"
#include "PlanetaMinas.h"
#include "CarretillaJE.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Sockets.h"
#include "SocketSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "UnrealClient.h"

// Paquetes de bucle local. Nunca se interpreta texto ni una tecla elegida por el cliente.
namespace
{
	const FKey TeclasWeb[] = {EKeys::W,EKeys::S,EKeys::A,EKeys::D,EKeys::SpaceBar,EKeys::LeftShift,
		EKeys::LeftMouseButton,EKeys::RightMouseButton,EKeys::F,EKeys::Q,EKeys::C,EKeys::R,
		EKeys::Gamepad_DPad_Up,EKeys::Gamepad_DPad_Right};
}
void ANaveTiendaBlockout::CerrarEnlace()
{
	if(CanalWeb)
	{
		CanalWeb->Close();
		ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(CanalWeb);
		CanalWeb=nullptr;
	}
	TeclasPreviasWeb=0;
}

void ANaveTiendaBlockout::EntradaWeb(APlayerController* Segundo)
{
	if(!Segundo || !Segundo->IsLocalController()) return;
	if(!CanalWeb)
	{
		if(IntentoWeb) return;
		IntentoWeb=true;
		FString Codigo;
		int32 Puerto=0;
		if(!FParse::Value(FCommandLine::Get(),TEXT("EnlaceLocal="),Codigo) || Codigo.Len()!=32 ||
			!FParse::Value(FCommandLine::Get(),TEXT("PuertoDuo="),Puerto) || Puerto<1024 || Puerto>65535) return;
		FTCHARToUTF8 UTF(*Codigo);
		if(UTF.Length()!=32) return;
		FMemory::Memcpy(ClaveWeb,UTF.Get(),32);
		auto* Red=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
		auto Destino=Red->CreateInternetAddr();
		bool Valida=false;
		Destino->SetIp(TEXT("127.0.0.1"),Valida);
		Destino->SetPort(Puerto);
		CanalWeb=Red->CreateSocket(NAME_DGram,TEXT("Enlace local J2"),Destino->GetProtocolType());
		if(!Valida || !CanalWeb || !CanalWeb->SetNonBlocking(true) || !CanalWeb->Bind(*Destino))
		{
			UE_LOG(LogTemp,Warning,TEXT("ENLACE sin puerto local"));
			CerrarEnlace();
			return;
		}
		if(auto* C=Segundo->GetCharacter())
			if(auto* K=C->FindComponentByClass<UKitFilo>()) K->bEnlaceWeb=true;
		UE_LOG(LogTemp,Display,TEXT("ENLACE listo"));
	}
	const double Ahora=FPlatformTime::Seconds();
	int32 DX=0,DY=0;
	for(int32 I=0; I<64; ++I)
	{
		uint8 Datos[39];
		int32 Leidos=0;
		if(!CanalWeb->Recv(Datos,sizeof(Datos),Leidos)) break;
		if(Leidos!=38 || FMemory::Memcmp(Datos,ClaveWeb,32)!=0) continue;
		RecibidoWeb=Ahora;
		MascaraWeb=(Datos[32]|(Datos[33]<<8))&0x3fff;
		DX+=int16(Datos[34]|(Datos[35]<<8));
		DY+=int16(Datos[36]|(Datos[37]<<8));
	}
	if(Ahora-RecibidoWeb>.38 || UInterfazJE::HayMenu(this) || Viajando())
	{
		MascaraWeb=0;
		DX=DY=0;
	}
	if(DX || DY)
	{
		auto Vista=Segundo->GetControlRotation();
		Vista.Yaw+=.16f*FMath::Clamp(DX,-600,600);
		Vista.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Vista.Pitch)-.16f*FMath::Clamp(DY,-490,490),-79.,76.);
		Segundo->SetControlRotation(Vista);
	}
	for(int32 I=0; I<UE_ARRAY_COUNT(TeclasWeb); ++I)
	{
		const uint16 Bit=1<<I;
		if(!((MascaraWeb^TeclasPreviasWeb)&Bit)) continue;
		const bool Baja=(MascaraWeb&Bit)!=0;
		Segundo->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(1),TeclasWeb[I],
			Baja?IE_Pressed:IE_Released,Baja?1.f:0.f,false,FPlatformTime::Cycles64()));
	}
	TeclasPreviasWeb=MascaraWeb;
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("EnlaceQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		if(!InicioWebQA) InicioWebQA=Ahora;
		if(Ahora-InicioWebQA>55) { GEngine->Exec(GetWorld(),TEXT("quit")); return; }
		if(RecibidoWeb>0 && Ahora>=FotoWebQA)
		{
			FotoWebQA=Ahora+.6;
			auto* C=Segundo->GetCharacter();
			if(C && Planeta.IsValid())
			{
				UE_LOG(LogTemp,Display,TEXT("ENLACE_QA estado=%d posicion=%s velocidad=%.1f yaw=%.1f"),MascaraWeb,
					*Planeta->GetActorTransform().InverseTransformPosition(C->GetActorLocation()).ToString(),
					C->GetVelocity().Size2D(),Segundo->GetControlRotation().Yaw);
				if(++NumeroWebQA==4 || NumeroWebQA==9)
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Enlace%d.png"),NumeroWebQA),true,false);
				if(NumeroWebQA>12) GEngine->Exec(GetWorld(),TEXT("quit"));
			}
		}
	}
#endif
}
