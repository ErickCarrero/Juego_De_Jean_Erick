#include "InterfazJE.h"
#include "RedVeta.h"
#include "ArcoVisualJE.h"
#include "Sistema/DificultadJE.h"
#include "HAL/IConsoleManager.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "InternetVeta.h"
#include "AudioJE.h"
#include "MovimientoFilo.h"
#include "Misc/FileHelper.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "ViajeNave.h"
#include "PlanetaMinas.h"
#include "PlanetaSaldo.h"
#include "InputKeyEventArgs.h"

#include "AudioDevice.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "ComponenteCombateJE.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/UserInterfaceSettings.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HudFilo.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "PoseVado.h"
#include "KitFilo.h"
#include "FiloAnimInstance.h"
#include "Giro.h"
#include "MuestraVendible.h"
#include "Components/PoseableMeshComponent.h"
#include "DagasGiro.h"
#include "Engine/StaticMeshSocket.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Components/CapsuleComponent.h"
#include "IdiomaJE.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Sistema/EquipoJE.h"
#include "Sistema/PartidaJE.h"
#include "Sistema/ComponenteProgresionJE.h"
#include "Sistema/AtributosJE.h"
#include "AracnidoVeta.h"
#include "MenuJuego.h"
#include "CreativoJE.h"
#include "Sistema/AjustesEnemigoJE.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "NaveBase.h"
#include "SalaEntrenamiento.h"
#include "MonstruoPrueba.h"
#include "Components/BoxComponent.h"
#include "PartidaJE.h"
#include "SangreJE.h"
#include "Sound/SoundBase.h"
#include "UnrealClient.h"
#include "Widgets/SWeakWidget.h"

// =====================================================================
// Opciones
// =====================================================================

namespace
{
	const TCHAR* SeccionOpciones = TEXT("JeanErick.Opciones");

	/** "Reiniciar" recarga el mapa y entra directo, sin pasar por el menu principal. */
	bool GSaltarMenuUnaVez = false;

	/** Cuantas veces se cargo el mapa en la prueba: 0 normal, 1 tras "Reiniciar", 2 tras "Menu principal". */
	int32 GVueltaPrueba = 0;

	bool HayParametro(const TCHAR* P)
	{
		return FParse::Param(FCommandLine::Get(), P);
	}

	/** Pruebas automaticas: ni menu ni opciones del jugador, para que midan siempre lo mismo. */
	bool EnPruebaAutomatica()
	{
		static const bool b = HayParametro(TEXT("PruebaMercado")) || HayParametro(TEXT("PruebaFilo")) || HayParametro(TEXT("PruebaCombate")) || HayParametro(TEXT("PruebaPicada"))
			|| HayParametro(TEXT("PruebaTecho")) || HayParametro(TEXT("PruebaEquipo")) || HayParametro(TEXT("PruebaVistas")) || HayParametro(TEXT("FotosNave")) || HayParametro(TEXT("FotosViaje"));
		return b;
	}

	bool EnPruebaInterfaz()
	{
		static const bool b = HayParametro(TEXT("PruebaInterfaz"));
		return b;
	}
}

FOpcionesJE& FOpcionesJE::Get()
{
	static FOpcionesJE O;
	static bool bCargadas = false;
	if (!bCargadas)
	{
		bCargadas = true;
#if !UE_BUILD_SHIPPING
		if(FParse::Param(FCommandLine::Get(),TEXT("IdiomaEN")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir="))) O.bIngles=true;
#endif
		if (!EnPruebaAutomatica() && GConfig)
		{
			GConfig->GetFloat(SeccionOpciones, TEXT("Volumen"), O.Volumen, GGameUserSettingsIni);
			GConfig->GetFloat(SeccionOpciones, TEXT("Ambiente"), O.Ambiente, GGameUserSettingsIni);
			GConfig->GetFloat(SeccionOpciones, TEXT("Interfaz"), O.Interfaz, GGameUserSettingsIni);
			GConfig->GetFloat(SeccionOpciones, TEXT("Efectos"), O.Efectos, GGameUserSettingsIni);
			GConfig->GetFloat(SeccionOpciones, TEXT("Musica"), O.Musica, GGameUserSettingsIni);
			GConfig->GetFloat(SeccionOpciones, TEXT("Sensibilidad"), O.Sensibilidad, GGameUserSettingsIni);
			GConfig->GetBool(SeccionOpciones, TEXT("InvertirY"), O.bInvertirY, GGameUserSettingsIni);
			GConfig->GetFloat(SeccionOpciones, TEXT("CampoVision"), O.CampoVision, GGameUserSettingsIni);
			GConfig->GetBool(SeccionOpciones,TEXT("MostrarDano"),O.MostrarDano,GGameUserSettingsIni);
			GConfig->GetFloat(SeccionOpciones, TEXT("Sacudida"), O.Sacudida, GGameUserSettingsIni);
			GConfig->GetFloat(SeccionOpciones, TEXT("Vibracion"), O.Vibracion, GGameUserSettingsIni);
			O.Vibracion = FMath::Clamp(O.Vibracion, 0.f, 1.f);
			GConfig->GetBool(SeccionOpciones, TEXT("Sangre"), O.bSangre, GGameUserSettingsIni);
			GConfig->GetInt(SeccionOpciones,TEXT("PerfilLuz"),O.PerfilLuz,GGameUserSettingsIni);
			GConfig->GetBool(SeccionOpciones,TEXT("Pasos"),O.bPasos,GGameUserSettingsIni);
			GConfig->GetBool(SeccionOpciones,TEXT("Ingles"),O.bIngles,GGameUserSettingsIni);
			GConfig->GetFloat(SeccionOpciones,TEXT("TamanoTexto"),O.TamanoTexto,GGameUserSettingsIni);
			GConfig->GetInt(SeccionOpciones,TEXT("Dificultad"),O.Dificultad,GGameUserSettingsIni);
			O.TamanoTexto = FMath::Clamp(O.TamanoTexto, 1.f, 1.3f);
			O.PerfilLuz = FMath::Clamp(O.PerfilLuz,0,2);
			O.Volumen = FMath::Clamp(O.Volumen, 0.f, 1.f);
			O.Sensibilidad = FMath::Clamp(O.Sensibilidad, 0.1f, 3.f);
			O.CampoVision = FMath::Clamp(O.CampoVision, 70.f, 120.f);
			O.Sacudida = FMath::Clamp(O.Sacudida, 0.f, 1.f);
		}
	}
	return O;
}

void FOpcionesJE::Guardar() const
{
	if (!GConfig)
	{
		return;
	}
	GConfig->SetFloat(SeccionOpciones, TEXT("Volumen"), Volumen, GGameUserSettingsIni);
	GConfig->SetFloat(SeccionOpciones, TEXT("Ambiente"), Ambiente, GGameUserSettingsIni);
	GConfig->SetFloat(SeccionOpciones, TEXT("Interfaz"), Interfaz, GGameUserSettingsIni);
	GConfig->SetFloat(SeccionOpciones, TEXT("Efectos"), Efectos, GGameUserSettingsIni);
	GConfig->SetFloat(SeccionOpciones, TEXT("Musica"), Musica, GGameUserSettingsIni);
	GConfig->SetFloat(SeccionOpciones, TEXT("Sensibilidad"), Sensibilidad, GGameUserSettingsIni);
	GConfig->SetBool(SeccionOpciones, TEXT("InvertirY"), bInvertirY, GGameUserSettingsIni);
	GConfig->SetFloat(SeccionOpciones, TEXT("CampoVision"), CampoVision, GGameUserSettingsIni);
	GConfig->SetBool(SeccionOpciones,TEXT("MostrarDano"),MostrarDano,GGameUserSettingsIni);
	GConfig->SetFloat(SeccionOpciones, TEXT("Sacudida"), Sacudida, GGameUserSettingsIni);
	GConfig->SetFloat(SeccionOpciones, TEXT("Vibracion"), Vibracion, GGameUserSettingsIni);
	GConfig->SetBool(SeccionOpciones, TEXT("Sangre"), bSangre, GGameUserSettingsIni);
	GConfig->SetInt(SeccionOpciones,TEXT("PerfilLuz"),PerfilLuz,GGameUserSettingsIni);
	GConfig->SetBool(SeccionOpciones,TEXT("Pasos"),bPasos,GGameUserSettingsIni);
	GConfig->SetBool(SeccionOpciones,TEXT("Ingles"),bIngles,GGameUserSettingsIni);
	GConfig->SetFloat(SeccionOpciones,TEXT("TamanoTexto"),TamanoTexto,GGameUserSettingsIni);
	GConfig->SetInt(SeccionOpciones,TEXT("Dificultad"),Dificultad,GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

// Sol del nivel con penumbra: nítida junto al objeto y más blanda al alejarse.
static void SombrasSuaves(UWorld* Mundo,bool bSuaves)
{
	if(auto* Filtro=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.FilterMethod")))
		Filtro->Set(bSuaves?1:0,ECVF_SetByGameSetting);
	int32 Soles=0;
	for(TActorIterator<ADirectionalLight> It(Mundo);It;++It)
	{
		auto* Sol=Cast<UDirectionalLightComponent>(It->GetLightComponent());
		if(!Sol) continue;
		Sol->SetLightSourceAngle(bSuaves?2.4f:.5357f);
		Sol->ContactShadowLength=bSuaves?.03f:0.f;
		Sol->MarkRenderStateDirty();
		++Soles;
	}
	UE_LOG(LogTemp,Display,TEXT("SOMBRAS_SUAVES activas=%d soles=%d"),bSuaves,Soles);
}

void UInterfazJE::AplicarOpciones()
{
	const FOpcionesJE& O = FOpcionesJE::Get();
	// Dentro del editor no se toca: es un ajuste del proyecto.
	if (!GIsEditor) GetMutableDefault<UUserInterfaceSettings>()->ApplicationScale = O.TamanoTexto;
	if (FAudioDevice* Audio = GetWorld()->GetAudioDeviceRaw())
	{
		Audio->SetTransientPrimaryVolume(O.Volumen);
		AudioJE::Mezclar(this);
	}
	if (UKitFilo* K = KitActual.Get())
	{
		if (UComponenteCombateJE* C = K->DatosCombate())
		{
			C->IntensidadSacudida = GetDefault<UComponenteCombateJE>()->IntensidadSacudida * O.Sacudida;
		}
		if (UCameraComponent* Cam = K->GetOwner() ? K->GetOwner()->FindComponentByClass<UCameraComponent>() : nullptr)
		{
			Cam->SetFieldOfView(O.CampoVision);
			auto& P = Cam->PostProcessSettings;
			const bool Rapido = O.PerfilLuz==0;
			const bool Alto = O.PerfilLuz==2;
			const bool Lumen = Alto && GetWorld()->GetFeatureLevel() >= ERHIFeatureLevel::SM6;
			P.bOverride_DynamicGlobalIlluminationMethod = true;
			P.DynamicGlobalIlluminationMethod = Lumen ? EDynamicGlobalIlluminationMethod::Lumen :
				(Alto ? EDynamicGlobalIlluminationMethod::ScreenSpace : EDynamicGlobalIlluminationMethod::None);
			P.bOverride_ReflectionMethod = true;
			P.ReflectionMethod = Lumen ? EReflectionMethod::Lumen : (Rapido ? EReflectionMethod::None : EReflectionMethod::ScreenSpace);
			P.bOverride_ScreenSpaceReflectionQuality=true; P.ScreenSpaceReflectionQuality=Alto?80.f:44.f;
			P.bOverride_ScreenSpaceReflectionIntensity=true; P.ScreenSpaceReflectionIntensity=Alto?74.f:48.f;
			P.bOverride_ScreenSpaceReflectionMaxRoughness=true; P.ScreenSpaceReflectionMaxRoughness=Alto?.68f:.44f;
			P.bOverride_AmbientOcclusionIntensity=true; P.AmbientOcclusionIntensity=Rapido?.4f:.9f;
			P.bOverride_AmbientOcclusionRadius=true; P.AmbientOcclusionRadius=72.f;
			P.bOverride_AmbientOcclusionRadiusInWS=true; P.AmbientOcclusionRadiusInWS=true;
			P.bOverride_AmbientOcclusionQuality=true; P.AmbientOcclusionQuality=Rapido?20.f:(Alto?85.f:52.f);
			// El umbral deja el halo a lámparas, cristales y hologramas, sin velar las paredes claras.
			P.bOverride_BloomIntensity=true; P.BloomIntensity=Rapido?.24f:(Alto?.88f:.68f);
			P.bOverride_BloomThreshold=true; P.BloomThreshold=.9f;
			P.bOverride_BloomSizeScale=true; P.BloomSizeScale=Alto?5.f:4.4f;
			P.bOverride_FilmGrainIntensity=true; P.FilmGrainIntensity=Alto?.055f:0.f;
			P.bOverride_WhiteTemp=true; P.WhiteTemp=6250.f;
			P.bOverride_FilmSlope=true; P.FilmSlope=.86f;
			P.bOverride_ColorGainShadows=true; P.ColorGainShadows=FVector4(.98,1.03,1.12,1);
			P.bOverride_ColorGainHighlights=true; P.ColorGainHighlights=FVector4(1.05,1.015,.955,1);
			P.bOverride_AutoExposureSpeedUp=true; P.AutoExposureSpeedUp=3.2f;
			P.bOverride_AutoExposureSpeedDown=true; P.AutoExposureSpeedDown=1.65f;
			P.bOverride_LensFlareIntensity=true; P.LensFlareIntensity=Alto?.13f:0.f;
			UE_LOG(LogTemp,Display,TEXT("ORBITAL perfil=%d GI=%d reflejos=%d"),O.PerfilLuz,int32(P.DynamicGlobalIlluminationMethod),int32(P.ReflectionMethod));
			SombrasSuaves(GetWorld(),!Rapido);
		}
	}
}

// =====================================================================
// Subsistema
// =====================================================================

bool UInterfazJE::DoesSupportWorldType(const EWorldType::Type Tipo) const
{
	return Tipo == EWorldType::Game || Tipo == EWorldType::PIE;
}

TStatId UInterfazJE::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UInterfazJE, STATGROUP_Tickables);
}

void UInterfazJE::Deinitialize()
{
	if (MenuEnPantalla.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(MenuEnPantalla.ToSharedRef());
	}
	MenuEnPantalla.Reset();
	Menu.Reset();
	if (PanelLabEnPantalla.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(PanelLabEnPantalla.ToSharedRef());
	}
	PanelLabEnPantalla.Reset();
	PanelLab.Reset();
	AEnemigoJE::bTodosQuietos=false;
	// En el editor el volumen no debe quedar cambiado al parar de jugar.
	if (GIsEditor && GetWorld())
	{
		if (FAudioDevice* Audio = GetWorld()->GetAudioDeviceRaw())
		{
			Audio->SetTransientPrimaryVolume(1.f);
		}
	}
	Super::Deinitialize();
}

bool UInterfazJE::HayMenu(const UObject* Contexto)
{
	const UWorld* W = Contexto ? Contexto->GetWorld() : nullptr;
	const UInterfazJE* I = W ? W->GetSubsystem<UInterfazJE>() : nullptr;
	return I && (I->Menu.IsValid() || UCreativoJE::Activo(Contexto));
}

APlayerController* UInterfazJE::Jugador() const
{
	return GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
}

void UInterfazJE::ActualizarMusica(float Dt)
{
	EsperaMusica-=Dt;
	if(EsperaMusica>0 || !KitActual.IsValid()) return;
	EsperaMusica=.25f;
	UKitFilo* K=KitActual.Get();
	auto* P=Cast<APawn>(K->GetOwner());
	if(!P) return;
	bool EnMina=false;
	FName Nuevo(TEXT("Tienda"));
	FName Fondo=NAME_None;
	if(Menu.IsValid()) Nuevo=TEXT("Menu");
	else if(K->EstaMuerto()) Nuevo=TEXT("Derrota");
	else
	{
		using EZona=UKitFilo::EZona;
		const auto Lugar=K->Zona ? K->Zona() : EZona::Tienda;
		Fondo=TEXT("Tienda");
		if(Lugar==EZona::Nave) Nuevo=Fondo=TEXT("Nave");
		if(Lugar==EZona::Veta)
		{
			const bool Centro=APlanetaSaldo::De(P)!=nullptr;
			EnMina=!Centro;
			Nuevo=Fondo=Centro ? TEXT("Saldo") : TEXT("Mina");
			if(!Centro) for(TActorIterator<APlanetaMinas> It(GetWorld());It;++It)
			{
				const FVector Local=It->GetActorTransform().InverseTransformPosition(P->GetActorLocation());
				// Medir desde la colonia. Margen para no cambiar de mezcla al cruzar el umbral.
				if(Local.X>3600+It->DesfaseGruta().X && Local.Z<-300)
					Nuevo=Fondo=TEXT("Gruta");
				else if(Local.X>(Entorno==TEXT("Pozo") ? 3500 : 3850))
					Fondo=TEXT("Pozo");
			}
		}
		if(EnMina) Tension.Escuchar(P,.25f);
		if(Lugar==EZona::Sala || Lugar==EZona::Veta)
		{
			ColaCombate-=.25f;
			for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
				if(It->EstaVivo() && It->ApuntaA(P)) { ColaCombate=3; break; }
			if(EnMina && Tension.bPerseguido) ColaCombate=3;
			if(ColaCombate>0) Nuevo=TEXT("Combate");
		}
		else ColaCombate=0;
		for(TActorIterator<AViajeNave> It(GetWorld());It;++It)
			if(It->EnCurso()) { Nuevo=TEXT("Viaje"); Fondo=NAME_None; }
	}
	if(!EnMina) Tension.Olvidar();
	// Una cama estereo por oyente, independiente del tema y del combate.
	if(Entorno!=Fondo)
	{
		if(AireActivo.IsValid()) AireActivo->FadeOut(2.f,0.f);
		AireActivo.Reset();
		Entorno=Fondo;
		AirePuesto=1;
		if(!Fondo.IsNone())
		{
			const FString Id=TEXT("AMB_")+Fondo.ToString();
			const FString Archivo=TEXT("/Game/Audio/Entornos/")+Id+TEXT(".")+Id;
			if(auto* W=LoadObject<USoundWave>(nullptr,*Archivo))
			{
				AireActivo=UGameplayStatics::CreateSound2D(this,W);
				if(AireActivo.IsValid())
				{
					AireActivo->bIsUISound=false;
					AireActivo->FadeIn(2.8f,Fondo==TEXT("Nave")?.075f:.115f,FMath::FRandRange(0.f,W->Duration*.8f));
					UE_LOG(LogTemp,Display,TEXT("ENTORNO_JE %s"),*Id);
				}
			}
		}
	}
	else if(AireActivo.IsValid() && !FMath::IsNearlyEqual(AirePuesto,Tension.Aire,.04f))
	{
		// Se apaga de golpe en el primer encuentro y despacio al acercarse; vuelve sin prisa.
		AireActivo->AdjustVolume(Tension.Silencio>0 ? .12f : Tension.Aire<AirePuesto ? .9f : 2.4f,
			(Fondo==TEXT("Nave")?.075f:.115f)*FMath::Max(.02f,Tension.Aire));
		AirePuesto=Tension.Aire;
	}
	if(Tension.Silencio>0)
	{
		// Un respiro sin nada antes de que entre la música de combate.
		if(MusicaActiva.IsValid()) MusicaActiva->FadeOut(.15f,0.f);
		MusicaActiva.Reset();
		Tema=NAME_None;
		return;
	}
	const double Ahora=GetWorld()->GetRealTimeSeconds();
	const bool Calma=Nuevo==TEXT("Tienda") || Nuevo==TEXT("Mina") || Nuevo==TEXT("Gruta") || Nuevo==TEXT("Saldo") || Nuevo==TEXT("Nave") || Nuevo==TEXT("Menu");
	if(Tema!=Nuevo)
	{
		if(MusicaActiva.IsValid()) MusicaActiva->FadeOut(1.2f,0.f);
		MusicaActiva.Reset();
		Tema=Nuevo;
		FinFrase=0;
		ProximaFrase=Ahora+(Calma && Nuevo!=TEXT("Menu") ? 9. : 0.);
	}
	if(FinFrase>0 && Ahora>=FinFrase)
	{
		if(MusicaActiva.IsValid()) MusicaActiva->FadeOut(2.5f,0.f);
		MusicaActiva.Reset();
		FinFrase=0;
		ProximaFrase=Ahora+FMath::FRandRange(54.f,96.f);
	}
	if(Ahora<ProximaFrase || MusicaActiva.IsValid()) return;
	ProximaFrase=Ahora+10.;
	const FString Nombre=TEXT("MUS_")+Tema.ToString();
	const FString Ruta=TEXT("/Game/Audio/Musica/")+Nombre+TEXT(".")+Nombre;
	auto* Onda=LoadObject<USoundWave>(nullptr,*Ruta);
	if(!Onda) return;
	MusicaActiva=UGameplayStatics::CreateSound2D(this,Onda);
	if(MusicaActiva.IsValid())
	{
		MusicaActiva->bIsUISound=true;
		MusicaActiva->FadeIn(Calma ? 3.f : 1.25f,Calma ? .065f : .26f);
		if(Calma) FinFrase=Ahora+FMath::Max(3.f,Onda->Duration-2.6f);
		UE_LOG(LogTemp,Display,TEXT("MUSICA_VETA %s"),*Nombre);
	}
}

void UInterfazJE::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	ActualizarMusica(DeltaTime);

	// Lo que pidio un boton en el cuadro anterior.
	if (Pendiente)
	{
		TFunction<void()> Que = MoveTemp(Pendiente);
		Pendiente = nullptr;
		Que();
	}

	if (!KitActual.IsValid())
	{
		for (UKitFilo* K : UKitFilo::Kits())
		{
			if (K->GetWorld() == GetWorld() &&
				(GetWorld()->GetNetMode()==NM_Standalone || (Jugador() && Jugador()->GetPawn()==K->GetOwner())))
			{
				KitActual = K;
				AlEncontrarKit();
				break;
			}
		}
		return;
	}

	if (Pasos.Num() > 0)
	{
		RelojPrueba += FMath::Min(DeltaTime, 0.1f);
		while (Pasos.Num() > 0 && Pasos[0].Cuando <= RelojPrueba)
		{
			TFunction<void()> Que = MoveTemp(Pasos[0].Que);
			Pasos.RemoveAt(0);
			Que();
		}
	}

	if (Menu.IsValid())
	{
		if (bPrincipal)
		{
			MoverCamaraMenu(DeltaTime);
		}
		return;
	}
	EsperaTecla = FMath::Max(0.f, EsperaTecla - DeltaTime);
	if (UCreativoJE::Activo(this))
	{
		EsperaTecla = .2f;
		return;
	}
	const APlayerController* PC = Jugador();
	// Con la terminal de la nave abierta, Esc es de la terminal.
	#if JE_PANEL_PRUEBAS
	if(PC) TickLab();
	// La terminal y otras pantallas ponen su propio modo de entrada: el panel se aparta.
	if(PanelLab.IsValid() && KitActual->ControlBloqueado())
	{
		bLabCursor=false;
		CerrarLab();
	}
	if (PC && EsperaTecla<=0.f && !KitActual->ControlBloqueado() && PC->WasInputKeyJustPressed(EKeys::F7))
	{
		if(PanelLab.IsValid()) CursorLab(!bLabCursor);
		else AbrirLab();
		return;
	}
	// Con el panel a la vista, Esc lo cierra tambien mientras se juega. La pausa queda para el siguiente Esc.
	if (PC && PanelLab.IsValid() && PC->WasInputKeyJustPressed(EKeys::Escape))
	{
		CerrarLab();
		return;
	}
#endif
	if (PC && EsperaTecla <= 0.f && !KitActual->ControlBloqueado() && (PC->WasInputKeyJustPressed(EKeys::Escape)
		|| PC->WasInputKeyJustPressed(EKeys::P) || PC->WasInputKeyJustPressed(EKeys::Gamepad_Special_Right)))
	{
		AbrirMenu(false);
	}
}

void UInterfazJE::AlEncontrarKit()
{
	if (EnPruebaAutomatica())
	{
		return;
	}
	if (EnPruebaInterfaz()) FOpcionesJE::Get().PerfilLuz=1;
	// La de una patrulla anterior no sigue en la partida propia.
	if (!HayParametro(TEXT("RedVeta"))) DificultadJE::FijarSala(-1);
	AplicarOpciones();
	const bool bSaltar = GSaltarMenuUnaVez || HayParametro(TEXT("SinMenu"));
	GSaltarMenuUnaVez = false;
	if (!bSaltar)
	{
		AbrirMenu(true);
	}
	if (EnPruebaInterfaz())
	{
		PrepararPrueba();
		Pasos.StableSort([](const FPasoPrueba& A,const FPasoPrueba& B){return A.Cuando<B.Cuando;});
	}
}

void UInterfazJE::AbrirMenu(bool bEsPrincipal)
{
	APlayerController* PC = Jugador();
	if (Menu.IsValid() || !PC || !GEngine || !GEngine->GameViewport)
	{
		return;
	}
#if JE_PANEL_PRUEBAS
	bLabCursor = false;
#endif
	bPrincipal = bEsPrincipal;
	SAssignNew(Menu, SMenuJuego, this, bPrincipal);
	MenuEnPantalla = SNew(SWeakWidget).PossiblyNullContent(Menu);
	GEngine->GameViewport->AddViewportWidgetContent(MenuEnPantalla.ToSharedRef(), 100);

	PC->SetShowMouseCursor(true);
	FInputModeUIOnly Modo;
	Modo.SetWidgetToFocus(Menu);
	Modo.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PC->SetInputMode(Modo);
	PC->FlushPressedKeys();

	if (bPrincipal)
	{
		// De fondo, el puente de la nave con la camara moviendose despacio. Sin nave, la vista del jugador.
		RelojMenu = 0.f;
		for (TActorIterator<ANaveBase> It(GetWorld()); It; ++It)
		{
			VistaMenu = It->VistaTerminal();
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Camara = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), VistaMenu, Params);
			if (Camara)
			{
				Camara->GetCameraComponent()->SetFieldOfView(80.f);
				Camara->GetCameraComponent()->bConstrainAspectRatio = false;
				PC->SetViewTarget(Camara);
			}
			break;
		}
	}
	else
	{
		// En red solo se abre la interfaz local.
		if(GetWorld()->GetNetMode()==NM_Standalone) UGameplayStatics::SetGamePaused(this, true);
		Sonar(TEXT("S_Nave_Abrir"));
	}
	UE_LOG(LogTemp, Display, TEXT("INTERFAZ menu=%s pausado=%d"), bPrincipal ? TEXT("principal") : TEXT("pausa"), GetWorld()->IsPaused() ? 1 : 0);
}

void UInterfazJE::CerrarMenu()
{
	if (MenuEnPantalla.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(MenuEnPantalla.ToSharedRef());
	}
	MenuEnPantalla.Reset();
	Menu.Reset();
	EsperaTecla = 0.2f;
	if(GetWorld()->GetNetMode()==NM_Standalone) UGameplayStatics::SetGamePaused(this, false);
	if (APlayerController* PC = Jugador())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
		if (Camara)
		{
			PC->SetViewTarget(PC->GetPawn());
			if (PC->PlayerCameraManager)
			{
				PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, 0.8f, FLinearColor::Black);
			}
			Camara->Destroy();
			Camara = nullptr;
		}
	}
	UE_LOG(LogTemp, Display, TEXT("INTERFAZ menu=cerrado pausado=%d"), GetWorld()->IsPaused() ? 1 : 0);
}

void UInterfazJE::MoverCamaraMenu(float Dt)
{
	RelojMenu += Dt;
	if (Camara)
	{
		const FVector Mueve(0.f, 28.f * FMath::Sin(RelojMenu * 0.22f), 10.f * FMath::Sin(RelojMenu * 0.31f));
		const FRotator Gira(0.f, 2.5f * FMath::Sin(RelojMenu * 0.17f), 0.f);
		Camara->SetActorLocationAndRotation(VistaMenu.TransformPosition(Mueve), VistaMenu.Rotator() + Gira);
	}
}

void UInterfazJE::Recargar(bool bConMenu)
{
	if(HayParametro(TEXT("RedVeta")))
	{
		InternetVeta::SalirDePatrulla();
		bConMenu=true;
	}
	GSaltarMenuUnaVez = !bConMenu;
	UGameplayStatics::SetGamePaused(this, false);
	const FString Mapa = UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName());
	UE_LOG(LogTemp, Display, TEXT("INTERFAZ recargar mapa=%s menu=%d"), *Mapa, bConMenu ? 1 : 0);
	UGameplayStatics::OpenLevel(this, FName(*Mapa));
}

void UInterfazJE::PedirJugar()         { Pendiente = [this]() { CerrarMenu(); }; }
void UInterfazJE::PedirReanudar()      { Pendiente = [this]() { CerrarMenu(); }; }
void UInterfazJE::PedirPausa()         { Pendiente = [this]() { AbrirMenu(false); }; }
void UInterfazJE::PedirReiniciar()     { Pendiente = [this]() { CerrarMenu(); Recargar(false); }; }
void UInterfazJE::PedirMenuPrincipal() { Pendiente = [this]() { CerrarMenu(); Recargar(true); }; }
void UInterfazJE::PedirCierre(FCierreJE Datos)
{
	Pendiente = [this, Datos = MoveTemp(Datos)]()
	{
		DatosCierre = Datos;
		AbrirMenu(false);
		if (Menu.IsValid() && !bPrincipal) Menu->Mostrar(EPantallaMenu::Cierre);
		UE_LOG(LogTemp, Display, TEXT("INTERFAZ_CIERRE %s"), *DatosCierre.Titulo);
	};
}
void UInterfazJE::PedirSalir()
{
	Pendiente = [this]() { UKismetSystemLibrary::QuitGame(this, Jugador(), EQuitPreference::Quit, false); };
}

void UInterfazJE::Sonar(const TCHAR* Nombre) const
{
	const FString Id(Nombre);
	AudioJE::Interfaz(this,Id.EndsWith(TEXT("Mover")) ? TEXT("Mover") : Id.EndsWith(TEXT("Volver")) ? TEXT("Volver") : TEXT("Confirmar"));

}

// =====================================================================
// Prueba automatica de la interfaz (-PruebaInterfaz)
// =====================================================================

void UInterfazJE::PrepararPrueba()
{
	auto En = [this](float T, TFunction<void()> Que)
	{
		FPasoPrueba& P = Pasos.AddDefaulted_GetRef();
		P.Cuando = T;
		P.Que = MoveTemp(Que);
	};
	auto Foto = [](const TCHAR* Nombre)
	{
#if WITH_EDITOR
		if(HayParametro(TEXT("PerfilSinFotos"))) return;
#endif
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Vistas") / FString::Printf(TEXT("interfaz_%s.png"), Nombre), true, false);
		UE_LOG(LogTemp, Display, TEXT("INTERFAZ_FOTO %s"), Nombre);
	};
	auto Ver = [this](EPantallaMenu P) { if (Menu.IsValid()) { Menu->Mostrar(P); } };
	auto Kit = [this]() { return KitActual.Get(); };

	// Teclas de verdad, por el mismo camino que las del jugador.
	auto Tecla = [](const FKey& K)
	{
		FSlateApplication& S = FSlateApplication::Get();
		const FKeyEvent E(K, FModifierKeysState(), S.GetUserIndexForKeyboard(), false, 0, 0);
		S.ProcessKeyDownEvent(E);
		S.ProcessKeyUpEvent(E);
	};
	#if !UE_BUILD_SHIPPING
	#if !UE_BUILD_TEST
	if(HayParametro(TEXT("PruebaCatalogo")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		En(2.f,[this](){PedirJugar();});
		En(3.f,[this](){AbrirMenu(false);});
		for(int32 G=0;G<7;++G)
		{
			En(3.5f+G,[this,G](){if(Menu.IsValid()) Menu->VerCatalogoQA(G);});
			En(4.f+G,[Foto,G](){Foto(*FString::Printf(TEXT("Catalogo%d"),G));});
		}
		En(10.6f,[this](){if(Menu.IsValid()) Menu->VerCatalogoQA(0);});
		En(11.f,[Tecla](){Tecla(EKeys::Right);});
		En(11.4f,[Tecla](){Tecla(EKeys::Down);});
		En(11.8f,[Tecla](){Tecla(EKeys::Enter);});
		En(12.3f,[Foto](){Foto(TEXT("Seleccion"));});
		En(13.f,[Kit](){
			auto* G=Kit()?Kit()->DatosPartida():nullptr;
			if(!G) return;
			for(auto* D:ULibreriaPartidaJE::ObjetosDePartida())
				if(D && D->IsA<UDatosReliquiaJE>()) G->Ganar(D);
			G->Ganar(UComponenteEquipoJE::PiezaVeta(0));
			G->Ganar(UComponenteEquipoJE::PiezaVeta(UComponenteEquipoJE::CorazaNahra));
			UE_LOG(LogTemp,Display,TEXT("CATALOGO_QA objetos=%d"),G->Objetos().Num());
		});
		En(13.6f,[Ver](){Ver(EPantallaMenu::Objetos);});
		En(14.3f,[Foto](){Foto(TEXT("Mochila"));});
		En(15.f,[this](){PedirReanudar();});
		En(15.5f,[Foto](){Foto(TEXT("ReliquiasHUD"));});
		En(16.f,[this](){PedirSalir();});
		return;
	}
	// -PruebaInterfaz -PruebaEnvio -UserDir=<perfil> -AjustesEnemigos=<ini> -RepoAjustes=<carpeta con un remoto DE PRACTICA>
	if(HayParametro(TEXT("PruebaEnvio")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")) && FString(FCommandLine::Get()).Contains(TEXT("-RepoAjustes=")) && FString(FCommandLine::Get()).Contains(TEXT("-AjustesEnemigos=")))
	{
		namespace Aj=AjustesEnemigoJE;
		auto Guardar=[this](FName Tipo,const TCHAR* Clave,float V){ for(const auto& P:Aj::Parametros(Tipo)) if(P.Clave==Clave) Aj::Fijar(GetWorld(),Tipo,P,V); UE_LOG(LogTemp,Display,TEXT("ENVIO_QA guarda=%d"),Aj::Guardar()); };
		En(2.f,[this](){PedirJugar();});
		En(3.f,[Tecla](){Tecla(EKeys::F7);});
		En(3.5f,[this](){PedirLab();});
		En(4.5f,[this,Guardar](){PaginaLab=int32(ELab::Fauna);EnemigoLab=TEXT("Iria");if(PanelLab.IsValid()) PanelLab->Mostrar(EPantallaMenu::Pruebas);Guardar(TEXT("Iria"),TEXT("VidaMax"),5500);Guardar(TEXT("Iria"),TEXT("Defensa"),70);});
		En(5.f,[Foto](){Foto(TEXT("ENVIO_1"));});
		En(17.f,[Foto](){UE_LOG(LogTemp,Display,TEXT("ENVIO_QA %s"),*Aj::EstadoEnvio(false));Foto(TEXT("ENVIO_2"));});
		En(18.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
		return;
	}
	// -PruebaInterfaz -PruebaDificultad -UserDir=<perfil>: la elige con teclas. Busca DIFICULTAD_FIN ok=1.
	if(HayParametro(TEXT("PruebaDificultad")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		static float Antes=0;
		auto Vida=[this](){ for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It) if(It->EstaVivo() && It->Tipo()==ETipoEnemigoJE::Normal) return FVector2f(It->VidaActual(),It->VidaMaxima()); return FVector2f(-1,-1); };
		En(2.f,[Tecla,Vida](){ Antes=Vida().Y; DificultadJE::Elegir(DificultadJE::Normal); Tecla(EKeys::Enter); });
		En(3.f,[Foto](){ Foto(TEXT("DIF_1_menu")); });
		En(3.6f,[Tecla](){ Tecla(EKeys::Down); });
		En(4.f,[Foto](){ Foto(TEXT("DIF_2_dura")); });
		En(4.6f,[Tecla](){ Tecla(EKeys::Enter); });
		En(7.f,[this,Foto,Vida]()
		{
			const FVector2f V=Vida();
			const bool Ok=!Menu.IsValid() && DificultadJE::Indice()==2 && V.X>0 && FMath::IsNearlyEqual(V.X,V.Y,1.f) && V.Y>Antes*1.3f;
			UE_LOG(LogTemp,Display,TEXT("DIFICULTAD_FIN ok=%d indice=%d vida=%.0f/%.0f antes=%.0f menu=%d"),Ok,DificultadJE::Indice(),V.X,V.Y,Antes,Menu.IsValid());
			Foto(TEXT("DIF_3_jugando"));
		});
		En(7.6f,[this](){ PedirPausa(); });
		En(8.f,[this](){ if(Menu.IsValid()) Menu->Mostrar(EPantallaMenu::Red); });
		En(8.8f,[Foto](){ Foto(TEXT("DIF_4_red")); });
		En(10.f,[this](){ GEngine->Exec(GetWorld(),TEXT("quit")); });
		return;
	}
	if(HayParametro(TEXT("PruebaDebugJE")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		En(2.f,[this](){PedirJugar();});
		En(3.f,[this](){AbrirMenu(false);});
		En(3.5f,[Tecla](){Tecla(EKeys::F7);});
		En(4.f,[Foto](){Foto(TEXT("debug"));});
		En(5.f,[this,Kit](){
			if(!Kit() || !PanelLab.IsValid()) return;
			UE_LOG(LogTemp,Display,TEXT("LAB_VIVO cursor=%d pausado=%d menu=%d"),bLabCursor,GetWorld()->IsPaused(),HayMenu(this));
			if(GetWorld()->GetNetMode()!=NM_Standalone)
			{
				const float Antes=Kit()->VidaActual();
				Probar(EPrueba::Herir);
				UE_LOG(LogTemp,Display,TEXT("DEBUG_JE redProtegida=%d"),Antes==Kit()->VidaActual());
				return;
			}
			Probar(EPrueba::Herir);
			const bool Baja=FMath::IsNearlyEqual(Kit()->VidaActual(),Kit()->VidaMaxima()*.25f);
			Probar(EPrueba::Curar);
			Kit()->CdPaso=4;
			Probar(EPrueba::Recargar);
			Probar(EPrueba::Marcar);
			Probar(EPrueba::Inicio);
			Probar(EPrueba::Volver);
			for(TActorIterator<APlanetaMinas> It(GetWorld());It;++It)
			{
				const bool Antes=It->Pacifico();
				Probar(EPrueba::Pacifico);
				const bool Alterna=Antes!=It->Pacifico();
				Probar(EPrueba::Pacifico);
				UE_LOG(LogTemp,Display,TEXT("DEBUG_JE pacifico=%d"),Alterna && Antes==It->Pacifico());
				break;
			}
			UE_LOG(LogTemp,Display,TEXT("DEBUG_JE vida=%d recarga=%d marca=%d"),Baja && Kit()->VidaActual()==Kit()->VidaMaxima(),Kit()->CdPaso==0,MarcaPrueba.IsSet() && Kit()->Personaje()->GetActorLocation().Equals(MarcaPrueba->GetLocation(),1.f));
		});
		if(GetWorld()->GetNetMode()==NM_Standalone)
		{
			for(int32 J=1;J<=7;++J)
			{
				En(5.f+2*J,[this,J](){if(PanelLab.IsValid()){ResultadoPrueba.Reset();
					if(J==5) AjustarLab(ELab::Fauna,0,12.f);
					if(J==5) ProbarCatalogo(ELab::Fauna,0);
					if(J==6) ProbarCatalogo(ELab::Fauna,8);
					VerPercepcion=J==5;
					PaginaLab=J;PanelLab->Mostrar(EPantallaMenu::Pruebas);}});
				En(6.f+2*J,[Foto,J](){Foto(*FString::Printf(TEXT("lab%d"),J));});
			}
			En(17.2f,[this](){
				if(PanelLab.IsValid() && PanelLab->EntradaLab.IsValid()) FSlateApplication::Get().SetKeyboardFocus(PanelLab->EntradaLab.Pin(),EFocusCause::SetDirectly);
			});
			En(17.45f,[Tecla](){
				auto& Slate=FSlateApplication::Get();
				for(TCHAR Ch:FString(TEXT("2.35"))) Slate.ProcessKeyCharEvent(FCharacterEvent(Ch,FModifierKeysState(),Slate.GetUserIndexForKeyboard(),false));
				Tecla(EKeys::Enter);
			});
			En(21.f,[this,Kit](){
				auto* K=Kit();
				if(!K || !K->DatosProgresion() || !K->DatosPartida()) return;
				auto* G=K->DatosProgresion();
				AjustarLab(ELab::Fauna,0,1);
				const bool Vel=FMath::IsNearlyEqual(ValorLab(ELab::Viaje,0),2.35f);
				UE_LOG(LogTemp,Display,TEXT("LAB_JE keyboard=%.2f"),ValorLab(ELab::Viaje,0));
				AjustarLab(ELab::Viaje,0,ValorLab(ELab::Viaje,0,true));
				AjustarLab(ELab::Atributos,1,2.1f);
				AjustarLab(ELab::Atributos,1,ValorLab(ELab::Atributos,1,true));
				UE_LOG(LogTemp,Display,TEXT("LAB_UI speed=%d reset=%d"),Vel,ValorLab(ELab::Viaje,0)==1 && BasesPrueba.IsEmpty());
				const float Base=K->VidaMaxima();
				for(int32 J=0;J<9;++J) ProbarCatalogo(ELab::Atributos,J);
				const bool Sube=K->VidaMaxima()>Base;
				ProbarCatalogo(ELab::Atributos,9);
				UE_LOG(LogTemp,Display,TEXT("LAB_JE stats=%d"),Sube && K->VidaMaxima()==Base);
				TActorIterator<APlanetaMinas> M(GetWorld());
				if(M)
				{
					const int32 Antes=M->NumeroLlaves(2);
					ProbarCatalogo(ELab::Llaves,3);
					const bool Suma=M->NumeroLlaves(2)==Antes+5;
					ProbarCatalogo(ELab::Llaves,4);
					UE_LOG(LogTemp,Display,TEXT("LAB_JE llaves=%d"),Suma && M->NumeroLlaves(2)==Antes);
				}
				for(bool Equipo:{true,false}) for(auto* D:ULibreriaPartidaJE::ObjetosDePartida())
				{
					if(D->IsA<UDatosEquipoJE>()!=Equipo) continue;
					ProbarCatalogo(Equipo?ELab::Equipo:ELab::Reliquias,0,D);
					UE_LOG(LogTemp,Display,TEXT("LAB_JE equipo=%d resultado=%s copias=%d"),Equipo,*ResultadoPrueba,G->Copias(D));
					break;
				}
				ProbarCatalogo(ELab::Equipo,0,UComponenteEquipoJE::PiezaVeta(0));
				UE_LOG(LogTemp,Display,TEXT("LAB_JE veta=%s"),*ResultadoPrueba);
				for(int32 J:{0,1,2,3,4,5,9,10})
				{
					ProbarCatalogo(ELab::Fauna,J);
					UE_LOG(LogTemp,Display,TEXT("LAB_JE tipo=%d cantidad=%d"),J,FaunaPrueba.Num());
					ProbarCatalogo(ELab::Fauna,8);
				}
				// Un ajuste llega al enemigo vivo y al siguiente que aparece; deshacer lo devuelve.
				namespace Aj=AjustesEnemigoJE;
				int32 Bien=0,Total=0;
				for(const auto& T:Aj::Tipos()) for(const auto& P:Aj::Parametros(T.Clave))
				{
					++Total;
					const float F=Aj::Fabrica(T.Clave,P);
					Bien+=F>=P.Min-.001f && F<=P.Max+.001f;
				}
				UE_LOG(LogTemp,Display,TEXT("AJUSTES rangos=%d/%d"),Bien,Total);
				const auto& Vel2=*Aj::Parametros(TEXT("Acechador")).FindByPredicate([](const auto& P){return P.Clave==TEXT("Velocidad");});
				ProbarCatalogo(ELab::Fauna,0);
				if(!FaunaPrueba.IsEmpty() && FaunaPrueba[0].IsValid() && FString(FCommandLine::Get()).Contains(TEXT("-AjustesEnemigos=")))
				{
					const float Antes=Aj::Fabrica(TEXT("Acechador"),Vel2);
					Aj::Fijar(GetWorld(),TEXT("Acechador"),Vel2,Antes+100);
					const bool Vivo=FMath::IsNearlyEqual(Vel2.Leer(*FaunaPrueba[0]->DatosVivos()),Antes+100,.01f);
					const bool Guarda=Aj::SinGuardar()>0 && Aj::Guardar() && Aj::SinGuardar()==0;
					Aj::Restaurar(GetWorld(),TEXT("Acechador"));
					const bool Vuelve=Vel2.Leer(*FaunaPrueba[0]->DatosVivos())==Antes;
					Aj::Descartar(GetWorld());
					UE_LOG(LogTemp,Display,TEXT("AJUSTES vivo=%d guarda=%d restaura=%d descarta=%d"),Vivo,Guarda,Vuelve,FMath::IsNearlyEqual(Vel2.Leer(*FaunaPrueba[0]->DatosVivos()),Antes+100,.01f));
				}
				ProbarCatalogo(ELab::Fauna,8);
			});
		}
		En(22.f,[Tecla](){Tecla(EKeys::F7);});
		if(GetWorld()->GetNetMode()==NM_Standalone)
		{
			En(23.f,[this](){
				ProbarCatalogo(ELab::Viaje,0);
				AjustarLab(ELab::Viaje,0,2.35f);
				ProbarCatalogo(ELab::Monitor,0);
				ProbarCatalogo(ELab::Monitor,1);
				const float HP=KitActual->VidaActual();
				KitActual->RecibirVeneno(8);
				KitActual->RecibirGolpe(nullptr,12,true);
				UE_LOG(LogTemp,Display,TEXT("LAB_JE god=%d"),KitActual->VidaActual()==HP);
				KitActual->CdPaso=5.f;
				Jugador()->SetControlRotation(FRotator(40,0,0));
			});
			for(int32 J=0;J<35;++J) En(23.1f+J*.016f,[this](){
				if(APawn* C=Jugador()->GetPawn()) C->AddMovementInput(FVector::ForwardVector,1.f,true);
			});
			En(23.8f,[this,Foto](){
				const FVector Delta=Jugador()->GetPawn()->GetActorLocation()-DespegueLab.GetLocation();
				UE_LOG(LogTemp,Display,TEXT("LAB_JE flight=%d dz=%.1f dx=%.1f cd=%.1f"),KitActual->VueloLab,Delta.Z,Delta.X,KitActual->CdPaso);
				Foto(TEXT("vuelo"));
			});
			En(24.2f,[this](){
				ProbarCatalogo(ELab::Viaje,1);
				AjustarLab(ELab::Monitor,0,.28f);
				const bool Lento=UGameplayStatics::GetGlobalTimeDilation(this)<.3f;
				ProbarCatalogo(ELab::Monitor,9);
				UE_LOG(LogTemp,Display,TEXT("LAB_JE return=%d reset=%d"),Jugador()->GetPawn()->GetActorLocation().Equals(DespegueLab.GetLocation(),2),
					Lento && !KitActual->VueloLab && !KitActual->InmortalLab && !KitActual->SinRecargaLab && KitActual->RapidezLab==1 && UGameplayStatics::GetGlobalTimeDilation(this)==1);
			});
		}
		En(22.5f,[this](){UE_LOG(LogTemp,Display,TEXT("LAB_VIVO jugando=%d"),PanelLab.IsValid() && !bLabCursor && !GetWorld()->IsPaused());});
		En(25.f,[Tecla](){Tecla(EKeys::F7);});
		En(25.2f,[this](){
			if(GetWorld()->GetNetMode()!=NM_Standalone) return;
			VerPercepcion=true;
			Jugador()->SetControlRotation(FRotator(-28,Jugador()->GetControlRotation().Yaw,0));
			ProbarCatalogo(ELab::Fauna,0);
			ProbarCatalogo(ELab::Monitor,6);
			ProbarCatalogo(ELab::Monitor,8);
		});
		En(25.4f,[this,Tecla](){UE_LOG(LogTemp,Display,TEXT("LAB_VIVO vuelve=%d"),bLabCursor);Tecla(EKeys::Escape);});
		En(25.6f,[Foto](){Foto(TEXT("visual_cerrado"));});
		En(25.95f,[this](){
			if(GetWorld()->GetNetMode()!=NM_Standalone) return;
			UE_LOG(LogTemp,Display,TEXT("LAB_VISUAL cerrado=%d radios=%d telemetria=%d colisiones=%d"),!PanelLab.IsValid(),VerPercepcion,TelemetriaLab,ColisionLab);
			VerPercepcion=false;
			ProbarCatalogo(ELab::Monitor,6);
			ProbarCatalogo(ELab::Monitor,8);
			ProbarCatalogo(ELab::Fauna,8);
		});
		En(26.f,[this,Tecla](){UE_LOG(LogTemp,Display,TEXT("DEBUG_JE cerrado=%d"),!Menu.IsValid() && !PanelLab.IsValid());Tecla(EKeys::F7);});
		// Jugando con el panel a la vista: Esc lo cierra sin abrir la pausa.
		En(26.5f,[this,Tecla](){UE_LOG(LogTemp,Display,TEXT("LAB_VIVO reabre=%d"),bLabCursor);Tecla(EKeys::F7);});
		En(27.f,[Tecla](){Tecla(EKeys::Escape);});
		En(27.5f,[this,Tecla](){
			UE_LOG(LogTemp,Display,TEXT("LAB_VIVO escJugando=%d"),!PanelLab.IsValid() && !Menu.IsValid());
			Tecla(EKeys::F7);});
		// Pausa con el panel a la vista y volver a pedirlo desde ahi.
		En(28.f,[Tecla](){Tecla(EKeys::F7);});
		En(28.5f,[this](){AbrirMenu(false);});
		En(29.f,[Tecla](){Tecla(EKeys::F7);});
		auto Donde=MakeShared<FVector>();
		auto Yo=MakeShared<FVector>();
		En(29.5f,[this,Donde](){
			const auto Raton=FSlateApplication::Get().GetUser(0);
			UE_LOG(LogTemp,Display,TEXT("LAB_VIVO desdePausa=%d raton=%d"),bLabCursor && PanelLab.IsValid() && !Menu.IsValid(),Raton.IsValid() && !Raton->HasAnyCapture());
			ProbarCatalogo(ELab::Fauna,0);
			if(!FaunaPrueba.IsEmpty() && FaunaPrueba.Last().IsValid()) FaunaPrueba.Last()->SetActorLocation(FaunaPrueba.Last()->GetActorLocation()+Jugador()->GetPawn()->GetActorForwardVector()*500);
		});
		// Quietos con el jugador andando; al soltarlos persiguen.
		En(30.f,[this,Donde,Yo](){if(!FaunaPrueba.IsEmpty() && FaunaPrueba.Last().IsValid()) *Donde=FaunaPrueba.Last()->GetActorLocation();*Yo=Jugador()->GetPawn()->GetActorLocation();});
		auto Mantener=[](bool Baja){
			FSlateApplication& S=FSlateApplication::Get();
			const FKeyEvent E(EKeys::S,FModifierKeysState(),S.GetUserIndexForKeyboard(),false,0,0);
			if(Baja) S.ProcessKeyDownEvent(E); else S.ProcessKeyUpEvent(E);
		};
		En(30.05f,[Mantener](){Mantener(true);});
		En(31.f,[Mantener](){Mantener(false);});
		En(31.5f,[this,Donde,Yo](){
			const bool Hay=!FaunaPrueba.IsEmpty() && FaunaPrueba.Last().IsValid();
			UE_LOG(LogTemp,Display,TEXT("LAB_VIVO quietos=%d jugadorAnduvo=%.0f"),Hay && FVector::Dist(*Donde,FaunaPrueba.Last()->GetActorLocation())<1,FVector::Dist(*Yo,Jugador()->GetPawn()->GetActorLocation()));
			CongelarLab();
		});
		En(34.f,[this,Donde](){
			const bool Hay=!FaunaPrueba.IsEmpty() && FaunaPrueba.Last().IsValid();
			UE_LOG(LogTemp,Display,TEXT("LAB_VIVO sueltos=%.0f"),Hay?FVector::Dist(*Donde,FaunaPrueba.Last()->GetActorLocation()):-1.f);
			// Al morir no vuelven, tampoco con los enemigos congelados.
			FInfoDanoJE G;
			G.Cantidad=99999;
			if(Hay) FaunaPrueba.Last()->RecibirDanoJE(G);
			UE_LOG(LogTemp,Display,TEXT("LAB_VIVO muere=%d"),Hay && !FaunaPrueba.Last()->EstaVivo());
			CongelarLab();
		});
		En(41.f,[this](){
			UE_LOG(LogTemp,Display,TEXT("LAB_VIVO noVuelve=%d"),!FaunaPrueba.IsEmpty() && !FaunaPrueba.Last().IsValid());
			ProbarCatalogo(ELab::Monitor,0);
			CongelarLab();
		});
		// Todos los del panel aparecen, van a por el jugador y mueren de verdad.
		auto Vivos=MakeShared<TArray<TWeakObjectPtr<AEnemigoJE>>>();
		const auto& Todos=AjustesEnemigoJE::Tipos();
		for(int32 J=0;J<Todos.Num();++J)
		{
			const auto T=Todos[J];
			En(41.5f+J*1.6f,[this,T](){ProbarCatalogo(ELab::Fauna,T.Invocar);});
			En(42.9f+J*1.6f,[this,T,Vivos](){
				AEnemigoJE* E=FaunaPrueba.IsEmpty()?nullptr:FaunaPrueba.Last().Get();
				const bool Bien=E && E->ClaveAjustes()==T.Clave && E->EstaVivo();
				const bool Va=Bien && (E->Mente()==AEnemigoJE::EMente::Persigue || E->Mente()==AEnemigoJE::EMente::Ataca);
				FInfoDanoJE G;
				G.Cantidad=9999999;
				if(Bien) { E->RecibirDanoJE(G); Vivos->Add(E); }
				UE_LOG(LogTemp,Display,TEXT("LAB_TODOS %s aparece=%d persigue=%d muere=%d %s"),*T.Clave.ToString(),Bien,Va,Bien && !E->EstaVivo(),*ResultadoPrueba);
			});
		}
		En(61.f,[this,Vivos](){
			int32 Quedan=0;
			for(const auto& E:*Vivos) Quedan+=E.IsValid();
			UE_LOG(LogTemp,Display,TEXT("LAB_TODOS total=%d vuelven=%d"),Vivos->Num(),Quedan);
			auto Contar=[this](){int32 N=0;for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It) ++N;return N;};
			ProbarCatalogo(ELab::Fauna,0);
			const int32 Antes=Contar();
			ProbarCatalogo(ELab::Fauna,11);
			TActorIterator<APlanetaMinas> M(GetWorld());
			UE_LOG(LogTemp,Display,TEXT("LAB_VACIAR antes=%d despues=%d sinNuevos=%d"),Antes,Contar(),M && M->bSinNuevos);
			ProbarCatalogo(ELab::Fauna,1);
			ProbarCatalogo(ELab::Fauna,2);
			EnemigoLab=TEXT("Nahra");
			VerPercepcion=true;
		});
		En(61.5f,[Foto](){Foto(TEXT("radios_todos"));});
		En(62.5f,[this](){PedirSalir();});
		return;
	}
#endif
	if(HayParametro(TEXT("RetornoRedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		static int PasoRed=0;
		const int Paso=PasoRed++;
		const bool Sala=Paso%2!=0;
		const bool Correcto=Sala ? GetWorld()->GetNetMode()==NM_ListenServer && !Menu.IsValid() :
			GetWorld()->GetNetMode()==NM_Standalone && Menu.IsValid() && bPrincipal &&
			!HayParametro(TEXT("RedVeta")) && !HayParametro(TEXT("SinMenu")) && !HayParametro(TEXT("VetaEOS")) &&
			!FString(FCommandLine::Get()).Contains(TEXT("-ClaveVeta=")) && !FString(FCommandLine::Get()).Contains(TEXT("-RanuraVeta="));
		UE_LOG(LogTemp,Display,TEXT("RETORNO_RED paso=%d sala=%d correcto=%d"),Paso,Sala,Correcto);
		En(1.5f,[Foto,Paso](){Foto(*FString::Printf(TEXT("retorno%d"),Paso));});
		if(!Correcto || Paso>=4) En(3.f,[this](){PedirSalir();});
		else if(Sala)
		{
			En(2.f,[this](){AbrirMenu(false);});
			En(3.f,[this](){PedirMenuPrincipal();});
		}
		else En(3.f,[this,Paso](){
			CerrarMenu();
			FCommandLine::Append(*FString::Printf(TEXT(" -RedVeta -SinMenu -ClaveVeta=%s -RanuraVeta=0"),*FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(24)));
			UGameplayStatics::OpenLevel(this,TEXT("/Game/ThirdPerson/Lvl_ThirdPerson"),true,
				FString(TEXT("listen?game=/Script/JeanErick.PartidaVeta?ClaseVeta="))+(Paso==0?TEXT("Archer"):TEXT("Filo")));
		});
		return;
	}
	if(HayParametro(TEXT("MenuRedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		En(3.f,[Foto](){Foto(TEXT("inicio"));});
		En(4.f,[Ver](){Ver(EPantallaMenu::Red);});
		if(HayParametro(TEXT("SesionEpicQA")))
		{
			En(13.f,[Foto](){Foto(TEXT("sesion"));});
			En(14.f,[this](){PedirSalir();});
			return;
		}
		En(5.f,[Foto](){Foto(TEXT("alojar"));});
		En(6.f,[Tecla](){Tecla(EKeys::Enter);});
		En(7.f,[Foto](){Foto(TEXT("entrar"));});
		En(8.f,[this](){PedirSalir();});
		return;
	}
#endif

	auto Anotar = [this](const TCHAR* Que)
	{
		UE_LOG(LogTemp, Display, TEXT("INTERFAZ_TECLA %s -> menu=%d pantalla=%d pausado=%d"), Que, Menu.IsValid() ? 1 : 0,
			Menu.IsValid() ? static_cast<int32>(Menu->PantallaActual()) : -1, GetWorld()->IsPaused() ? 1 : 0);
	};
	if (GVueltaPrueba > 0)
	{
		UE_LOG(LogTemp, Display, TEXT("INTERFAZ_PRUEBA vuelta=%d menu=%d (1 = reiniciar, sin menu; 2 = menu principal, con menu)"), GVueltaPrueba, Menu.IsValid() ? 1 : 0);
		if (GVueltaPrueba++ == 1)
		{
			En(2.0f, [this]() { PedirMenuPrincipal(); });
		}
		else
		{
			En(2.0f, [this]() { UE_LOG(LogTemp, Display, TEXT("INTERFAZ_FIN")); PedirSalir(); });
		}
		return;
	}

#if WITH_EDITOR
	if(HayParametro(TEXT("SelectorRed")) && HayParametro(TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		En(3.f,[this](){AbrirMenu(false);});
		En(3.4f,[Ver](){Ver(EPantallaMenu::Personajes);});
		En(5.f,[Foto](){Foto(TEXT("Patrulla"));});
		En(5.5f,[this](){PedirJugar();});
		return;
	}
	if(HayParametro(TEXT("PruebaIdioma")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		const bool Inicio=FOpcionesJE::Get().bIngles;
		En(1.2f,[Foto,Inicio](){Foto(Inicio ? TEXT("InicioEN") : TEXT("InicioES"));});
		En(1.7f,[Ver](){Ver(EPantallaMenu::Opciones);});
		En(2.3f,[Tecla](){Tecla(EKeys::Right);});
		En(2.9f,[Foto](){Foto(TEXT("Idioma"));});
		En(3.3f,[Ver](){Ver(EPantallaMenu::Principal);});
		En(3.9f,[Foto](){Foto(TEXT("Portada"));});
		En(4.2f,[Ver](){Ver(EPantallaMenu::Personajes);});
		En(4.58f,[Foto](){Foto(TEXT("Entrada"));});
		En(6.2f,[Foto](){Foto(TEXT("Filo"));});
		En(6.5f,[Kit,Ver](){if(Kit()) Kit()->ElegirArcher(true); Ver(EPantallaMenu::Personajes);});
		En(8.6f,[Foto](){Foto(TEXT("Habilidades"));});
		// Arrastre en el viewport de la prueba, sin mover el ratón del escritorio.
		En(8.9f,[this](){
			if(!Menu.IsValid()) return;
			const FGeometry G=Menu->GetCachedGeometry();
			auto& S=FSlateApplication::Get();
			const FVector2D A=G.LocalToAbsolute(G.GetLocalSize()*FVector2f(.52f,.5f));
			const FVector2D B=A+FVector2D(129.,0.);
			const TSet<FKey> Pulsado{EKeys::LeftMouseButton};
			S.ProcessMouseButtonDownEvent(nullptr,FPointerEvent(0,A,A,Pulsado,EKeys::LeftMouseButton,0,FModifierKeysState()));
			S.ProcessMouseMoveEvent(FPointerEvent(0,B,A,Pulsado,EKeys::Invalid,0,FModifierKeysState()));
			S.ProcessMouseButtonUpEvent(FPointerEvent(0,B,B,TSet<FKey>{},EKeys::LeftMouseButton,0,FModifierKeysState()));
		});
		En(9.4f,[Foto](){Foto(TEXT("Giro"));});
		En(9.8f,[Ver](){Ver(EPantallaMenu::Controles);});
		En(10.3f,[Foto](){Foto(TEXT("Controles"));});
		En(10.8f,[this](){PedirJugar();});
		En(11.8f,[Foto](){Foto(TEXT("Hud"));});
		auto Frontal=[this](){
			if(auto* PC=Jugador()) for(bool Presionada:{true,false})
				PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
					EKeys::V,Presionada?IE_Pressed:IE_Released,Presionada?1.f:0.f,false,FPlatformTime::Cycles64()));
		};
		En(12.f,Frontal);
		En(13.2f,[Foto](){Foto(TEXT("ArcherJuego"));});
		En(13.6f,[Kit](){if(Kit()) Kit()->ElegirArcher(false);});
		En(16.7f,[Foto](){Foto(TEXT("FiloJuego"));});
		En(17.1f,[this,Inicio](){
			UE_LOG(LogTemp,Display,TEXT("IDIOMA_FIN inicioEN=%d finalEN=%d cambio=%d"),Inicio,FOpcionesJE::Get().bIngles,Inicio!=FOpcionesJE::Get().bIngles);
			PedirSalir();
		});
		return;
	}
#endif

	if(HayParametro(TEXT("PruebaTeclas")))
	{
		auto Informe=MakeShared<FString>();
		auto Mov=[Kit](){return Kit() ? Kit()->Personaje()->FindComponentByClass<UMovimientoFilo>() : nullptr;};
		auto Entrada=[this](FKey K,bool Abajo){
			if(auto* PC=Jugador()) PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),K,
				Abajo ? IE_Pressed : IE_Released,Abajo ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
		};
		const bool Segunda=HayParametro(TEXT("Segunda"));
		En(.8f,[Mov,Ver,Informe,Segunda](){
			if(auto* M=Mov())
			{
				if(!Segunda) M->RestaurarTeclas();
				for(const TCHAR* Nombre : {TEXT("Sprint"),TEXT("Caminar"),TEXT("AtaqueLigero"),TEXT("AtaqueFuerte"),TEXT("Guardia"),TEXT("Esquivar"),TEXT("PasoFantasma"),TEXT("Circulo")})
				{
					auto* A=UMovimientoFilo::CargarAccion(*(FString(TEXT("IA_Filo_"))+Nombre));
					*Informe+=FString::Printf(TEXT("%s=%d "),Nombre,M->Asignaciones(A,false).Num());
				}
			}
			Ver(EPantallaMenu::Controles);
		});
		En(1.4f,[Foto](){Foto(TEXT("teclas"));});
		En(1.7f,[this](){PedirJugar();});
		En(2.f,[Entrada,Segunda](){Entrada(EKeys::W,true); Entrada(Segunda ? EKeys::J : EKeys::LeftShift,true);});
		En(2.7f,[Mov,Informe,Entrada,Segunda](){
			*Informe+=FString::Printf(TEXT("sprintReal=%d "),Mov() && Mov()->EnSprint());
			Entrada(Segunda ? EKeys::J : EKeys::LeftShift,false); Entrada(EKeys::W,false);
		});
		En(3.f,[Entrada](){Entrada(EKeys::C,true);});
		En(3.15f,[Entrada,Informe,Kit](){
			*Informe+=FString::Printf(TEXT("pasoReal=%d "),Kit() && Kit()->CdPaso>0);
			Entrada(EKeys::C,false);
		});
		En(3.5f,[Mov,Informe,Segunda](){
			if(auto* M=Mov())
			{
				const auto Filas=M->Asignaciones(UMovimientoFilo::CargarAccion(TEXT("IA_Filo_Sprint")),false);
				if(!Filas.IsEmpty())
				{
					*Informe+=M->Tecla(Filas[0]).ToString();
					if(Segunda) M->RestaurarTeclas();
					else *Informe+=M->Reasignar(Filas[0],EKeys::J);
				}
			}
			FFileHelper::SaveStringToFile(*Informe,*(FPaths::ProjectSavedDir()/(Segunda?TEXT("Teclas2.txt"):TEXT("Teclas1.txt"))));
		});
		En(3.9f,[this](){PedirSalir();});
		return;
	}
	if(HayParametro(TEXT("PruebaPulido")))
	{
		using EZona = UKitFilo::EZona;
		const float Inicio = HayParametro(TEXT("EsperaReal")) ? 121.f : 3.f;
		En(2.f,[Foto](){ Foto(TEXT("P00_menu")); });
		En(Inicio,[this,Kit](){
			if(Kit()) UE_LOG(LogTemp,Display,TEXT("PULIDO_MENU tiempo=%.3f"),Kit()->DatosPartida()->Tiempo());
			PedirJugar();
		});
		auto Shift = MakeShared<int32>(0);
		for(int i=0;i<12;++i)
		{
			const EZona Z=static_cast<EZona>(i/3);
			const float T=Inicio+1+i*4.3f;
			En(T,[Kit,Z,i,Shift](){
				if(!Kit()) return;
				auto* K=Kit();
				auto* C=K->Personaje();
				if(i%3==0) C->SetActorTransform(K->PuntoReaparicion(Z),false,nullptr,ETeleportType::TeleportPhysics);
				if(i==6)
				{
					K->ElegirArcher(false);
					K->DatosPartida()->Ganar(ULibreriaPartidaJE::Buscar(TEXT("Nodachi")));
				}
				if(i==9) UE_LOG(LogTemp,Display,TEXT("PULIDO_SALIDA tiempo=%.3f"),K->DatosPartida()->Tiempo());
				*Shift=K->DatosPartida()->Numero();
				C->GetController()->SetControlRotation(FRotator(15,180,0));
			});
			En(T+.45f,[Kit](){ if(Kit()) Kit()->Morir(); });
			En(T+1.f,[Foto,i](){ if(i%3==0) Foto(*FString::Printf(TEXT("P%02d_muerte"),i+1)); });
			En(T+3.93f,[Kit,Foto,Z,i,Shift](){
				if(!Kit()) return;
				auto* K=Kit();
				auto* C=K->Personaje();
				auto* PC=CastChecked<APlayerController>(C->GetController());
				const float Dist=FVector::Dist(C->GetActorLocation(),PC->PlayerCameraManager->GetCameraLocation());
				const bool Sala=Z==EZona::Sala;
				const bool Ok=K->Zona()==Z && K->ZonaMuerte==Z && Dist>180 && !K->EstaMuerto()
					&& K->DatosPartida()->Numero()==*Shift+(Sala ? 0 : 1) && K->DatosPartida()->Resumen().Contains(TEXT("Nodachi"))==Sala;
				UE_LOG(LogTemp,Display,TEXT("PULIDO_REVIVIR i=%d zona=%d cam=%.0f tiempo=%.2f ok=%d"),i,int(K->Zona()),Dist,K->DatosPartida()->Tiempo(),int(Ok));
				Foto(*FString::Printf(TEXT("P%02d_vivo"),i+1));
			});
		}
		En(Inicio+53,[Kit](){
			if(!Kit()) return;
			auto* K=Kit();
			K->ElegirArcher(true);
			K->CdCirculo=0;
			auto* C=K->Personaje();
			auto* PC=CastChecked<APlayerController>(C->GetController());
			PC->SetControlRotation(FRotator(0,180,0));
			C->SetActorTransform(K->PuntoReaparicion(EZona::Tienda),false,nullptr,ETeleportType::TeleportPhysics);
		});
		En(Inicio+53.5f,[Kit](){
			if(!Kit()) return;
			auto* K=Kit();
			K->ForjaUmbral(false,true,false);
			UE_LOG(LogTemp,Display,TEXT("PULIDO_R agrupa=%d cd=%.2f"),K->Saetas.Num(),K->CdCirculo);
		});
		En(Inicio+54,[this](){UE_LOG(LogTemp,Display,TEXT("PULIDO_FIN"));PedirSalir();});
		return;
	}
	if(HayParametro(TEXT("PruebaArsenal")))
	{
		auto Estado=[Kit](const TCHAR* Paso){
			auto* E=Kit()?Kit()->DatosEquipo():nullptr;
			if(!E) return;
			int32 Visibles=0;
			for(int32 I=0;I<E->TotalVeta;++I) Visibles+=int(E->VisibleVeta(I));
			UE_LOG(LogTemp,Display,TEXT("ARSENAL_QA %s coleccion=%d seleccion=%d visibles=%d piezas=%s"),Paso,E->ColeccionVeta,E->SeleccionVeta,Visibles,*E->Resumen());
		};
		En(.8f,[Estado](){Estado(TEXT("inicio"));});
		En(1.f,[Kit,Estado](){
			if(!Kit() || !Kit()->DatosEquipo()) return;
			auto* E=Kit()->DatosEquipo();
			Kit()->ElegirArcher(false);
			for(int32 I=0;I<E->TotalVeta;++I)
			{
				E->ObtenerVeta(I);
				if(!E->Lleva(I)) E->AlternarPieza(I);
				UE_LOG(LogTemp,Display,TEXT("ARSENAL_PIEZA id=%d visible=%d duplicada=%d"),I,int(E->VisibleVeta(I)),int(E->ObtenerVeta(I)));
			}
			Estado(TEXT("completo"));
		});
		En(1.25f,[this](){PedirJugar();});
		En(1.7f,[Kit](){
			if(!Kit()) return;
			auto* C=Kit()->Personaje();
			auto* Cam=C->GetWorld()->SpawnActor<ACameraActor>();
			Cam->SetActorLocationAndRotation(C->GetActorLocation()+C->GetActorRotation().RotateVector(FVector(229,110,30)),FRotator(-6,C->GetActorRotation().Yaw+206,0));
			CastChecked<APlayerController>(C->GetController())->SetViewTarget(Cam);
		});
		En(2.35f,[Foto](){Foto(TEXT("ArsenalFilo"));});
		En(2.6f,[Kit,Estado](){if(Kit()) Kit()->ElegirArcher(true); Estado(TEXT("archer"));});
		En(3.25f,[Foto](){Foto(TEXT("ArsenalArcher"));});
		En(3.5f,[this](){AbrirMenu(false);});
		En(3.7f,[Ver](){Ver(EPantallaMenu::Arsenal);});
		En(4.f,[Foto](){Foto(TEXT("Arsenal"));});
		En(4.25f,[Tecla](){Tecla(EKeys::Enter);});
		En(4.48f,[Estado](){Estado(TEXT("cambio"));});
		En(4.6f,[Tecla](){Tecla(EKeys::Enter);});
		En(4.9f,[Estado](){Estado(TEXT("retirada"));});
		En(5.3f,[this](){PedirSalir();});
		return;
	}
#if !UE_BUILD_SHIPPING
	const bool HojaQA=HayParametro(TEXT("PruebaHoja"));
	if((HojaQA || HayParametro(TEXT("PruebaCirculo"))) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		auto Blancos=MakeShared<TArray<TWeakObjectPtr<AMonstruoPrueba>>>();
		auto Vidas=MakeShared<TArray<float>>();
		En(2.f,[this](){ PedirJugar(); });
		auto Barrera=MakeShared<TWeakObjectPtr<UBoxComponent>>();
		En(4.f,[this,Kit,Blancos,Vidas,HojaQA,Barrera](){
			if(!Kit()) return;
			Kit()->ElegirArcher(false);
			Kit()->Invulnerable=12.f;
			for(TActorIterator<AMonstruoPrueba> Otro(GetWorld()); Otro; ++Otro)
				Otro->SetActorTickEnabled(false);
			auto* C=Kit()->Personaje();
			for(TActorIterator<ASalaEntrenamiento> It(GetWorld()); It; ++It)
			{
				const FTransform Base=It->GetActorTransform();
				const FVector Suelo=Base.TransformPosition(FVector(-870,-50,0));
				C->SetActorLocationAndRotation(Suelo+FVector(0,0,104),It->GetActorRotation());
				C->GetController()->SetControlRotation(It->GetActorRotation()+FRotator(-16,0,0));
				auto* Muro=NewObject<UBoxComponent>(GetWorld()->SpawnActor<AActor>());
				Muro->SetBoxExtent(FVector(12,85,225));
				Muro->SetCollisionProfileName(TEXT("BlockAll"));
				Muro->SetWorldLocationAndRotation(Suelo+Base.TransformVectorNoScale(FVector(140,110,210)),It->GetActorRotation());
				if(HojaQA)
				{
					Muro->SetBoxExtent(FVector(6,145,225));
					Muro->SetWorldLocation(Suelo+Base.TransformVectorNoScale(FVector(75,0,210)));
				}
				Muro->RegisterComponent();
				*Barrera=Muro;
				TArray<FVector> Posiciones={FVector(280,-220,0),FVector(280,220,0),FVector(0,0,900),FVector(0,0,-230),FVector(-500,0,0)};
				if(HojaQA) Posiciones={FVector(155,0,0)};
				for(FVector Delta : Posiciones)
				{
					auto* Rival=GetWorld()->SpawnActor<AMonstruoPrueba>(Suelo+Base.TransformVectorNoScale(Delta),It->GetActorRotation()+FRotator(0,180,0));
					if(!Rival) continue;
					Rival->SetActorTickEnabled(false);
					Rival->SetActorLocation(Suelo+Base.TransformVectorNoScale(Delta));
					Blancos->Add(Rival);
					Vidas->Add(Rival->VidaActual());
				}
				break;
			}
		});
		if(HojaQA)
		{
			const bool Fuerte=HayParametro(TEXT("HojaFuerte"));
			auto Corte=[Kit,Fuerte](bool Pulsar){
				if(!Kit()) return;
				if(Fuerte) Kit()->bPruebaMantenerF=Pulsar;
				else Kit()->bPruebaLigero=Pulsar;
			};
			auto Revisar=[Barrera,Blancos,Vidas](bool Libre){
				if(!Barrera->IsValid() || Blancos->Num()!=1 || !(*Blancos)[0].IsValid())
				{
					UE_LOG(LogTemp,Display,TEXT("HOJA_QA sin escenario ok=0"));
					return;
				}
				const float Vida=(*Blancos)[0]->VidaActual();
				const float Dano=(*Vidas)[0]-Vida;
				UE_LOG(LogTemp,Display,TEXT("HOJA_QA libre=%d dano=%.1f ok=%d"),int(Libre),Dano,int(Libre ? Dano>0 : Dano==0));
				(*Vidas)[0]=Vida;
				if(!Libre) Barrera->Get()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			};
			En(4.6f,[Corte](){ Corte(true); });
			En(Fuerte ? 6.6f : 4.73f,[Corte](){ Corte(false); });
			En(Fuerte ? 7.f : 5.1f,[Foto](){ Foto(TEXT("ConMuro")); });
			En(Fuerte ? 8.f : 6.f,[Revisar](){ Revisar(false); });
			En(Fuerte ? 8.5f : 6.3f,[Corte](){ Corte(true); });
			En(Fuerte ? 10.5f : 6.43f,[Corte](){ Corte(false); });
			En(Fuerte ? 10.9f : 6.8f,[Foto](){ Foto(TEXT("SinMuro")); });
			En(Fuerte ? 11.9f : 7.7f,[Revisar](){ Revisar(true); });
			En(Fuerte ? 12.2f : 8.f,[this](){ PedirSalir(); });
			return;
		}
		En(4.5f,[Kit](){ if(Kit()){ Kit()->EmpezarCirculo(); Kit()->TiempoCirculo=1.f; } });
		auto MedirCirculo=[Blancos,Vidas](bool Final){
			bool Ok=Blancos->Num()==5;
			for(int32 I=0;I<Blancos->Num();++I)
			{
				auto* Rival=(*Blancos)[I].Get();
				if(!Rival){ Ok=false; continue; }
				float Dano=(*Vidas)[I]-Rival->VidaActual();
				Ok &= I==0 ? Dano>0 : Dano==0 && !Rival->EstaAturdido();
				UE_LOG(LogTemp,Display,TEXT("CIRCULO final=%d blanco=%d dano=%.1f aturdido=%d"),int(Final),I,Dano,int(Rival->EstaAturdido()));
				(*Vidas)[I]=Rival->VidaActual();
			}
			UE_LOG(LogTemp,Display,TEXT("CIRCULO_FIN final=%d ok=%d"),int(Final),int(Ok));
		};
		En(5.25f,[Foto](){ Foto(TEXT("Circulo")); });
		En(5.62f,[MedirCirculo](){ MedirCirculo(false); });
		En(6.15f,[MedirCirculo](){ MedirCirculo(true); });
		En(8.6f,[this](){ PedirSalir(); });
		return;
	}
#endif
#if !UE_BUILD_SHIPPING
#include "PruebaVado.inl"
#include "PruebaGiro.inl"
#include "PruebaCarrera.inl"
#include "PruebaTalla.inl"
#include "PruebaCuerpo.inl"
#include "PruebaBrasa.inl"
#endif
	if(HayParametro(TEXT("PruebaArcher")))
	{
		En(1.6f,[Ver](){ Ver(EPantallaMenu::Personajes); });
		En(1.94f,[Foto](){Foto(TEXT("A00_filo"));});
		En(2.2f,[Kit,Ver](){ if(Kit()) Kit()->ElegirArcher(true); Ver(EPantallaMenu::Personajes); });
		En(2.65f,[Kit](){
			if(!Kit()) return;
			auto* Arma=ULibreriaPartidaJE::Buscar(TEXT("Nodachi"));
			const bool Universal=Arma && Kit()->EsArcher() && Kit()->DatosPartida()->Ganar(Arma);
			UE_LOG(LogTemp,Display,TEXT("PULIDO_NODACHI universal=%d"),int(Universal));
		});
		En(2.8f,[Foto](){ Foto(TEXT("A01_seleccion")); });
		En(3.1f,[this](){PedirJugar();});
		if(HayParametro(TEXT("PruebaLineaArcher")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
		{
			auto Poste=MakeShared<TWeakObjectPtr<UBoxComponent>>();
			auto Medir=[Kit,Foto](bool Esperado){
				if(!Kit()) return;
				FVector2D B(-1,-1),E(-1,-1);
				bool L=false,T=false;
				const bool Activa=Kit()->IndicadoresArcher(B,E,L,T);
				UE_LOG(LogTemp,Display,TEXT("LINEA_QA tapado=%d ok=%d"),int(T),int(Activa && T==Esperado && Kit()->TensionArco()>0));
				Foto(Esperado?TEXT("Poste"):TEXT("Libre"));
			};
			En(3.8f,[Kit,Poste,this](){
				if(!Kit()) return;
				auto* C=Kit()->Personaje();
				auto* Caja=NewObject<UBoxComponent>(GetWorld()->SpawnActor<AActor>());
				Caja->SetBoxExtent(FVector(8,165,180));
				Caja->SetCollisionProfileName(TEXT("BlockAll"));
				Caja->SetWorldLocationAndRotation(C->GetActorLocation()+C->GetActorForwardVector()*135,C->GetActorRotation());
				Caja->RegisterComponent();
				*Poste=Caja;
				Kit()->bPruebaLigero=true;
			});
			En(4.8f,[Medir](){Medir(true);});
			En(5.2f,[Poste](){if(Poste->IsValid()) Poste->Get()->SetCollisionEnabled(ECollisionEnabled::NoCollision);});
			En(5.6f,[Medir](){Medir(false);});
			En(6.f,[Kit](){if(Kit()) Kit()->bPruebaLigero=false;});
			En(6.7f,[this](){PedirSalir();});
			return;
		}
		if(HayParametro(TEXT("PruebaCarcaj")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
		{
			auto Pulsar=[this](bool Abajo){
				if(auto* PC=Jugador()) PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,
					FInputDeviceId::CreateFromInternalId(0),EKeys::Q,Abajo?IE_Pressed:IE_Released,Abajo?1.f:0.f,false,FPlatformTime::Cycles64()));
			};
			for(int32 I=0;I<3;++I)
			{
				En(4.f+I,[Kit,Foto,I](){
					UE_LOG(LogTemp,Display,TEXT("CARCAJ_QA paso=%d fuego=%d"),I,Kit()?int(Kit()->UsaFuego()):-1);
					Foto(*FString::Printf(TEXT("Carcaj%d"),I));
				});
				if(I==2) break;
				En(4.3f+I,[Pulsar](){Pulsar(true);});
				En(4.6f+I,[Pulsar](){Pulsar(false);});
			}
			En(6.6f,[this](){PedirSalir();});
			return;
		}
		auto Puerto=MakeShared<FTransform>(FTransform::Identity);
		En(3.7f,[Foto,Kit,Puerto](){
			if(Kit()) *Puerto=Kit()->Personaje()->GetActorTransform();
			Foto(TEXT("A02_archer"));
		});
		En(4.f,[Kit](){
			if(!Kit()) return;
			auto* C=Kit()->Personaje();
			auto* Cam=C->GetWorld()->SpawnActor<ACameraActor>();
			Cam->SetActorLocationAndRotation(C->GetActorLocation()+C->GetActorRotation().RotateVector(FVector(220,118,32)),FRotator(-4,C->GetActorRotation().Yaw+208,0));
			CastChecked<APlayerController>(C->GetController())->SetViewTarget(Cam);
		});
		En(4.6f,[Foto](){Foto(TEXT("A03_retrato"));});
		En(4.65f,[Kit](){
			if(!Kit())return;
			auto* C=Kit()->Personaje();
			auto* Cam=CastChecked<APlayerController>(C->GetController())->GetViewTarget();
			Cam->SetActorLocationAndRotation(C->GetActorLocation()+C->GetActorRotation().RotateVector(FVector(155,-201,33)),FRotator(0,C->GetActorRotation().Yaw+124,0));
		});
		En(5.f,[this,Kit](){
			if(!Kit()) return;
			auto* C=Kit()->Personaje();
			auto* PC=CastChecked<APlayerController>(C->GetController());
			PC->SetViewTarget(C);
			for(TActorIterator<ASalaEntrenamiento> It(GetWorld()); It; ++It)
			{
				C->SetActorLocationAndRotation(It->GetActorTransform().TransformPosition(FVector(-870,-50,110)),It->GetActorRotation());
				PC->SetControlRotation(It->GetActorRotation()+FRotator(-.8,7.6,0)); break;
			}
		});
		auto Medir=[this,Kit](){
			if(!Kit()) return;
			for(TActorIterator<AMonstruoPrueba> It(GetWorld());It;++It)
				if(FVector::Dist(It->GetActorLocation(),Kit()->GetOwner()->GetActorLocation())<2350)
					UE_LOG(LogTemp,Display,TEXT("VETA_TEST %s %s"),*It->GetName(),*It->GetActorLocation().ToString());
		};
		auto Entrada=[Kit](FKey K,bool Abajo)
		{
			if(!Kit()) return;
			auto* PC=CastChecked<APlayerController>(Kit()->Personaje()->GetController());
			PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),K,
				Abajo ? IE_Pressed : IE_Released,Abajo ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
		};
#if !UE_BUILD_SHIPPING
#include "PruebaTempestad.inl"
#endif
		if(HayParametro(TEXT("PruebaPunteria")))
		{
			En(5.25f,[Kit,Entrada](){
				if(Kit()) Kit()->Invulnerable=5.f;
				Entrada(EKeys::LeftMouseButton,true);
			});
			for(int Pitch : {-32,0,28})
			{
				const float T=Pitch<0 ? 6.1f : Pitch==0 ? 7.1f : 8.1f;
				En(T,[Kit,Pitch](){
					if(!Kit()) return;
					auto* PC=Kit()->Personaje()->GetController();
					PC->SetControlRotation(FRotator(Pitch,PC->GetControlRotation().Yaw,0));
				});
				En(T+.75f,[Foto,Kit,Pitch](){
					FVector Meta;
					if(!Kit() || !Kit()->BlancoVisual(Meta)) return;
					auto* M=Kit()->Personaje()->GetMesh();
					const FVector A=ArcoVisualJE::Empunadura(*M);
					const FVector D=(A-M->GetSocketLocation(TEXT("middle_01_r"))).GetSafeNormal();
					UE_LOG(LogTemp,Display,TEXT("PUNTERIA %d real=%.2f meta=%.2f error=%.2f"),Pitch,D.Rotation().Pitch,(Meta-A).Rotation().Pitch,FMath::RadiansToDegrees(FMath::Acos(D.Dot((Meta-A).GetSafeNormal()))));
					Foto(*FString::Printf(TEXT("Mira%d"),Pitch));
				});
			}
			En(9.f,[Entrada](){Entrada(EKeys::LeftMouseButton,false);});
			En(9.8f,[this](){PedirSalir();});
			return;
		}
		if(HayParametro(TEXT("CodoPuerto")))
		{
			En(3.21f,[Entrada](){Entrada(EKeys::LeftMouseButton,true);});
			En(3.93f,[Foto](){Foto(TEXT("CodoPuerto"));});
			En(3.98f,[Entrada](){Entrada(EKeys::LeftMouseButton,false);});
		}
		if(HayParametro(TEXT("PruebaTension")))
		{
			En(4.7f,[Entrada](){Entrada(EKeys::LeftMouseButton,true);});
			En(14.68f,[Kit](){if(Kit()) UE_LOG(LogTemp,Display,TEXT("TENSION_10s %.2f"),Kit()->TensionArco());});
			En(14.7f,[Entrada](){Entrada(EKeys::LeftMouseButton,false);});
			En(15.6f,[this](){PedirSalir();});
			return;
		}
		En(4.67f,[Entrada](){Entrada(EKeys::LeftMouseButton,true);});
		En(4.95f,[Foto](){Foto(TEXT("A13_perfil"));});
		En(5.2f,[Foto](){Foto(TEXT("FocoParcial"));});
		En(5.52f,[Foto](){Foto(TEXT("FocoListo"));});

		En(5.82f,[Entrada](){Entrada(EKeys::LeftMouseButton,false);});
		En(5.89f,[Foto](){Foto(TEXT("A11_flecha"));});
		En(6.54f,[Entrada](){Entrada(EKeys::R,true);});
		En(6.65f,[Entrada](){Entrada(EKeys::R,false);});
		En(6.88f,[Foto](){Foto(TEXT("A12_lluvia"));});
		En(8.06f,[this,Kit](){
			if(!Kit()) return;
			auto* C=Kit()->Personaje();
			for(TActorIterator<AFundidorVeta> It(GetWorld());It;++It)
			{
				if(FVector::Dist(It->GetActorLocation(),C->GetActorLocation())>1800) continue;
				C->SetActorLocationAndRotation(It->GetActorLocation()+FVector(-123,0,98),FRotator::ZeroRotator);
				C->GetController()->SetControlRotation(FRotator(-10,0,0));
				break;
			}
		});
		En(8.21f,[Entrada](){Entrada(EKeys::F,true);});
		En(8.55f,[Entrada](){Entrada(EKeys::F,false);});
		En(8.78f,[Entrada](){Entrada(EKeys::C,true);});
		En(8.9f,[Entrada](){Entrada(EKeys::C,false);});
		En(5.1f,Medir); En(6.6f,Medir); En(8.5f,Medir);
		En(5.67f,[Foto](){Foto(TEXT("A04_arco"));});
		En(7.1f,[Foto](){Foto(TEXT("A05_veta"));});
		En(8.29f,[Foto](){Foto(TEXT("DagaCarga"));});
		En(8.36f,[Foto](){Foto(TEXT("DagaContacto"));});
		En(8.4f,[Foto](){Foto(TEXT("A06_daga"));});
		En(8.49f,[Foto](){Foto(TEXT("DagaSalida"));});
		En(9.1f,[this](){AbrirMenu(false);});
		En(9.15f,[Ver](){Ver(EPantallaMenu::Personajes);});
		En(9.5f,[Foto](){Foto(TEXT("A08_pausa"));});
		En(9.65f,[this](){PedirReanudar();});
		En(9.8f,[Kit](){ if(Kit()) Kit()->ElegirArcher(false); });
		En(10.7f,[Foto](){Foto(TEXT("A07_filo"));});
		auto Criatura=[this,Kit](bool Aire){
			if(!Kit()) return;
			auto* C=Kit()->Personaje();
			for(TActorIterator<AMonstruoPrueba> It(GetWorld());It;++It)
			{
				if(FVector::Dist(It->GetActorLocation(),C->GetActorLocation())>2100 || !(Aire ? It->IsA<APolillaVeta>() : It->IsA<AFundidorVeta>())) continue;
				auto* Cam=GetWorld()->SpawnActor<ACameraActor>();
				Cam->AttachToActor(*It,FAttachmentTransformRules::KeepRelativeTransform);
				Cam->SetActorRelativeLocation(FVector(191,-153,92));
				Cam->SetActorRelativeRotation(FRotator(-8,141,0));
				CastChecked<APlayerController>(C->GetController())->SetViewTarget(Cam);
				break;
			}
		};
		En(11.f,[Criatura](){Criatura(true);});
		En(11.4f,[Foto](){Foto(TEXT("A09_polilla"));});
		En(11.7f,[Criatura](){Criatura(false);});
		En(12.2f,[Foto](){Foto(TEXT("A10_fundidor"));});
		// Termina el combate en el dojo antes de fotografiar el humo y Cénit.
		En(12.6f,[Kit,Puerto](){
			if(!Kit())return;
			auto* C=Kit()->Personaje();
			CastChecked<APlayerController>(C->GetController())->SetViewTarget(C);
			C->SetActorTransform(*Puerto,false,nullptr,ETeleportType::TeleportPhysics);
			C->GetController()->SetControlRotation(Puerto->Rotator());
			Kit()->ElegirArcher(true);
		});
		En(13.91f,[Foto](){Foto(TEXT("MiraTensa"));});
		En(12.95f,[Entrada](){Entrada(EKeys::LeftMouseButton,true);});
		En(14.37f,[Entrada](){Entrada(EKeys::LeftMouseButton,false);});
		En(14.85f,[Entrada](){Entrada(EKeys::LeftMouseButton,true);});
		En(14.92f,[Entrada](){Entrada(EKeys::LeftMouseButton,false);});
		En(15.4f,[Kit](){if(Kit()) Kit()->Personaje()->LaunchCharacter(FVector(0,0,510),false,true);});
		En(15.6f,[Entrada](){Entrada(EKeys::F,true);});
		if(HayParametro(TEXT("PruebaSuspension")))
		{
			auto Inicio=MakeShared<FVector>(FVector::ZeroVector);
			En(15.64f,[Kit,Inicio](){if(auto* K=Kit()){K->Invulnerable=7;*Inicio=K->Personaje()->GetActorLocation();}});
			En(16.3f,[Foto](){Foto(TEXT("CenitAire"));});
			En(18.f,[Entrada](){Entrada(EKeys::W,true);});
			En(19.5f,[Entrada](){Entrada(EKeys::W,false);});
			En(20.52f,[Kit,Inicio,Foto](){
				if(auto* K=Kit())
				{
					UE_LOG(LogTemp,Display,TEXT("SUSPENSION activa=%d deriva=%.3f capa=%.2f"),int(K->FinCenit>0),FVector::Dist(*Inicio,K->Personaje()->GetActorLocation()),K->Personaje()->GetMesh()->GetMorphTarget(TEXT("Vuelo")));
					Foto(TEXT("CenitLimite"));
				}
			});
			En(20.84f,[Entrada](){Entrada(EKeys::F,false);});
			En(21.6f,[this,Kit](){if(auto* K=Kit()) UE_LOG(LogTemp,Display,TEXT("SUSPENSION fin=%d"),int(K->FinCenit==0)); PedirSalir();});
			return;
		}
		En(15.71f,[Entrada](){Entrada(EKeys::F,false);});
		En(15.84f,[Foto](){Foto(TEXT("CenitCarga"));});
		En(15.97f,[Foto](){Foto(TEXT("CenitImpacto"));});
		En(8.96f,[Foto](){Foto(TEXT("Repliegue"));});
		En(6.78f,[Foto](){Foto(TEXT("Invocacion"));});
		// La ronda anterior termina con Filo: el humo es de Archer.
		En(16.45f,[Kit](){if(auto* K=Kit()) K->ElegirArcher(true);});
		En(16.8f,[Entrada](){Entrada(EKeys::RightMouseButton,true);});
		auto VerHumo=[Kit](bool Activo)
		{
			auto* K=Kit();
			const bool Ok=K && K->EnHumo()==Activo && !K->EnGuardia() && K->Personaje()->GetMesh()->IsVisible()
				&& K->VeloHumo && (K->Personaje()->GetMesh()->GetMaterial(0)==K->VeloHumo.Get())==Activo
				&& K->CdHumo>0 && (!Activo || !K->ArmasArcher.ContainsByPredicate([](const auto& A){return A && A->IsVisible();}));
			UE_LOG(LogTemp,Display,TEXT("PRUEBA_HUMO activo=%d ok=%d"),int(Activo),int(Ok));
		};
		En(17.08f,[Entrada](){Entrada(EKeys::RightMouseButton,false);});
		En(16.99f,[Foto,Kit](){
			auto* K=Kit();
			const bool Ok=K && K->FrascoHumo && K->FrascoHumo->IsVisible() &&
				K->FrascoHumo->GetComponentLocation().Equals(K->Personaje()->GetMesh()->GetSocketLocation(TEXT("middle_01_r")),20.);
			UE_LOG(LogTemp,Display,TEXT("PRUEBA_FRASCO mano=%d"),int(Ok));
			Foto(TEXT("A16_prepara"));
		});
		En(17.72f,[Foto](){Foto(TEXT("NubePlena"));});
		En(17.48f,[Foto,VerHumo](){VerHumo(true); Foto(TEXT("A17_nube"));});
		En(17.16f,[Foto,VerHumo](){VerHumo(false); Foto(TEXT("A14_humo"));});
		En(18.72f,[VerHumo](){VerHumo(true);});
		En(18.92f,[VerHumo](){VerHumo(true);});
		En(19.f,[Entrada](){Entrada(EKeys::RightMouseButton,true);});
		En(19.14f,[Entrada](){Entrada(EKeys::RightMouseButton,false);});
		En(19.45f,[VerHumo,Foto](){VerHumo(false); Foto(TEXT("A15_visible"));});
		En(19.66f,[Kit](){
			auto* K=Kit();
			if(!K || !K->EsArcher()) return;
			const FVector P=K->Personaje()->GetActorLocation()+K->Personaje()->GetActorForwardVector()*210.;
			for(int I=0;I<12;++I)
			{
				const FVector A=P+K->Personaje()->GetActorRightVector()*(I-6)*20.;
				K->CrearSaeta(A,A-FVector(0,0,200),0,2300,200,0,false);
			}
		});
		En(20.4f,[Kit,Foto](){
			if(auto* K=Kit())
			{
				int32 Num=0;
				for(auto M:K->Clavadas) if(M.IsValid() && M->GetAttachParent() && M->GetCollisionEnabled()==ECollisionEnabled::NoCollision) ++Num;
				UE_LOG(LogTemp,Display,TEXT("PRUEBA_CLAVADAS validas=%d"),Num);
				Foto(TEXT("FlechasSuelo"));
			}
		});
		En(20.85f,[this](){UE_LOG(LogTemp,Display,TEXT("PRUEBA_ARCHER_FIN"));PedirSalir();});
		return;
	}

	En(5.0f, [Foto]() { Foto(TEXT("01_principal")); });
	En(5.3f, [Ver]() { Ver(EPantallaMenu::Opciones); });
	En(6.0f, [Foto]() { Foto(TEXT("02_opciones")); });
	En(6.3f, [Ver]() { Ver(EPantallaMenu::Controles); });
	En(7.0f, [Foto]() { Foto(TEXT("03_controles")); });
	En(7.3f, [this]() { PedirJugar(); });
	// Sangre: un monstruo delante, un golpe ligero, uno critico y el que lo mata.
	auto Golpear = [this](float Dano, float Empuje, bool bCritico)
	{
		const APawn* Yo = Jugador() ? Jugador()->GetPawn() : nullptr;
		if (Yo && MonstruoDePrueba.IsValid())
		{
			FInfoDanoJE Info;
			Info.Cantidad = Dano;
			Info.Empuje = Empuje;
			Info.bCritico = bCritico;
			Info.Origen = Yo->GetActorLocation();
			const float Hecho = MonstruoDePrueba->RecibirDanoJE(Info);
			int32 Salpicaduras = 0;
			for (TActorIterator<ASangreJE> It(GetWorld()); It; ++It)
			{
				++Salpicaduras;
			}
			UE_LOG(LogTemp, Display, TEXT("INTERFAZ_SANGRE dano=%.0f salpicaduras=%d"), Hecho, Salpicaduras);
		}
	};
	En(8.2f, [this]()
	{
		if (const ACharacter* Yo = Jugador() ? Cast<ACharacter>(Jugador()->GetPawn()) : nullptr)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			const FVector Pies = Yo->GetActorLocation() - FVector(0.f, 0.f, Yo->GetSimpleCollisionHalfHeight());
			const FRotator Vista(0.f, Jugador()->GetControlRotation().Yaw, 0.f);
			MonstruoDePrueba = GetWorld()->SpawnActor<AMonstruoPrueba>(Pies + Vista.RotateVector(FVector(280.f, 190.f, 0.f)), Vista + FRotator(0.f, 215.f, 0.f), Params);
		}
	});
	En(7.5f,[this](){ FOpcionesJE::Get().PerfilLuz=0; AplicarOpciones(); });
	En(7.95f,[Foto](){ Foto(TEXT("15_rapido")); });
	En(8.f,[this](){ FOpcionesJE::Get().PerfilLuz=2; AplicarOpciones(); });
	En(9.6f,[this](){ FOpcionesJE::Get().PerfilLuz=1; AplicarOpciones(); });
	En(8.5f, [Golpear]() { Golpear(20.f, 0.f, false); });
	En(8.6f, [Foto]() { Foto(TEXT("12_sangre_golpe")); });
	En(8.9f, [Golpear]() { Golpear(60.f, 500.f, true); });
	En(9.0f, [Foto]() { Foto(TEXT("13_sangre_critico")); });
	En(9.2f, [Golpear]() { Golpear(5000.f, 300.f, false); });
	En(9.32f, [Foto]() { Foto(TEXT("14_sangre_muerte")); });
	En(10.2f, [Foto]() { Foto(TEXT("04_hud")); });
	En(10.5f, [this]() { if (MonstruoDePrueba.IsValid()) { MonstruoDePrueba->Destroy(); } });
	En(10.8f, [Kit]()
	{
		if (UComponentePartidaJE* P = Kit() ? Kit()->DatosPartida() : nullptr)
		{
			for (const TCHAR* N : { TEXT("Botas"), TEXT("Botas"), TEXT("Resortes"), TEXT("Afilador"), TEXT("Reloj") })
			{
				P->Ganar(ULibreriaPartidaJE::Buscar(N));
			}
		}
	});
	En(11.0f, [Kit]()
	{
		if (UKitFilo* K = Kit())
		{
			K->CdPaso = K->Enfriamiento(K->EsperaPaso);
			K->CdCirculo = K->Enfriamiento(K->EsperaCirculo);
			K->FijarVida(24.f);
			K->SinDano = 0.f;
			K->Destello = 1.f;
		}
	});
	En(11.4f, [Foto]() { Foto(TEXT("05_hud_objetos_dano")); });
	En(11.8f, [Foto]() { Foto(TEXT("05b_aviso")); });
	En(12.0f, [Kit]() { if (Kit() && Kit()->Hud.IsValid()) { Kit()->Hud->bForzarPanel = true; } });
	En(12.6f, [Foto]() { Foto(TEXT("06_panel_objetos")); });
	En(12.9f, [Kit]() { if (Kit() && Kit()->Hud.IsValid()) { Kit()->Hud->bForzarPanel = false; } });
	En(13.1f, [this]() { PedirPausa(); });
	En(13.8f, [this, Foto, Kit]()
	{
		Foto(TEXT("07_pausa"));
		UE_LOG(LogTemp, Display, TEXT("INTERFAZ_PRUEBA pausado=%d enfriamiento=%.2f"), GetWorld()->IsPaused() ? 1 : 0, Kit() ? Kit()->CdCirculo : -1.f);
	});
	En(14.1f, [Ver]() { Ver(EPantallaMenu::Objetos); });
	En(14.8f, [Foto, Kit]()
	{
		Foto(TEXT("08_pausa_objetos"));
		UE_LOG(LogTemp, Display, TEXT("INTERFAZ_PRUEBA enfriamiento=%.2f (igual que antes: en pausa no corre)"), Kit() ? Kit()->CdCirculo : -1.f);
	});
	En(14.9f, [Ver]() { Ver(EPantallaMenu::Estadisticas); });
	En(15.05f, [Foto]() { Foto(TEXT("08b_pausa_estadisticas")); });
	En(15.1f, [Ver]() { Ver(EPantallaMenu::ConfirmarReinicio); });
	En(15.8f, [Foto]() { Foto(TEXT("09_confirmar")); });
	En(16.1f, [this]() { PedirReanudar(); });
	En(16.6f, [Kit]()
	{
		if (UKitFilo* K = Kit())
		{
			K->FijarVida(0.f);
			K->Morir();
		}
	});
	En(17.8f, [Foto]() { Foto(TEXT("10_muerte")); });
	En(20.5f, [Foto, Kit]()
	{
		Foto(TEXT("11_despues_de_morir"));
		const UKitFilo* K = Kit();
		UE_LOG(LogTemp, Display, TEXT("INTERFAZ_PRUEBA tras morir: vida=%.0f objetos=%d"), K ? K->VidaActual() : -1.f,
			K && K->DatosPartida() ? K->DatosPartida()->Objetos().Num() : -1);
	});
	En(21.0f, [Tecla]() { Tecla(EKeys::Escape); });
	En(21.2f, [Anotar, Tecla]() { Anotar(TEXT("Esc (abre pausa: 1, 1, 1)")); Tecla(EKeys::E); });
	En(21.3f, [Anotar, Tecla]() { Anotar(TEXT("E (pestana items: 1, 4, 1)")); Tecla(EKeys::Q); });
	En(21.4f, [Anotar, Tecla]() { Anotar(TEXT("Q (pausa: 1, 1, 1)")); Tecla(EKeys::Tab); });
	En(21.5f, [Anotar, Tecla]() { Anotar(TEXT("Tab (items: 1, 4, 1)")); Tecla(EKeys::Tab); });
	En(21.6f, [Anotar]() { Anotar(TEXT("Tab (pausa: 1, 1, 1)")); });
	En(21.8f, [Tecla]() { Tecla(EKeys::Down); });
	En(22.0f, [Tecla]() { Tecla(EKeys::Enter); });
	En(22.2f, [Anotar, Tecla]() { Anotar(TEXT("Abajo + Enter (confirmar reinicio: 1, 5, 1)")); Tecla(EKeys::Escape); });
	En(22.6f, [Anotar, Tecla]() { Anotar(TEXT("Esc (vuelve a pausa: 1, 1, 1)")); Tecla(EKeys::Escape); });
	En(23.1f, [Anotar, Tecla]() { Anotar(TEXT("Esc (cierra: 0, -1, 0)")); Tecla(EKeys::P); });
	En(23.6f, [Anotar]() { Anotar(TEXT("P (abre pausa: 1, 1, 1)")); });
	En(23.8f, [this]() { GVueltaPrueba = 1; PedirReiniciar(); });
}

#if JE_PANEL_PRUEBAS
void UInterfazJE::PedirLab()       { Pendiente = [this]() { CerrarMenu(); AbrirLab(); }; }
void UInterfazJE::PedirCerrarLab() { Pendiente = [this]() { CerrarLab(); }; }

void UInterfazJE::PedirCreativo()
{
	Pendiente=[this](){
		FinVueloLab();
		CerrarLab();
		auto* Modo=GetWorld()->GetSubsystem<UCreativoJE>();
		if(Modo && Modo->Entrar()) return;
		AbrirLab();
		ResultadoPrueba=IdiomaJE::Ingles()?TEXT("Creative mode needs a solo game with your character free"):TEXT("El modo creativo necesita una partida en solitario y el personaje libre");
	};
}

void UInterfazJE::AbrirLab()
{
	if(PanelLab.IsValid() && !Menu.IsValid())
	{
		// Ya estaba a la vista, jugando: devolverle el raton.
		CursorLab(true);
		return;
	}
	if(Menu.IsValid() || !Jugador() || !GEngine || !GEngine->GameViewport) return;
	ResultadoPrueba.Reset();
	SAssignNew(PanelLab,SMenuJuego,this,false).Lab(true);
	TWeakObjectPtr<UInterfazJE> Yo(this);
	// Jugando se ve pero no estorba al raton. Con un menu encima se esconde.
	PanelLab->SetVisibility(TAttribute<EVisibility>::CreateLambda([Yo](){
		return !Yo.IsValid() || Yo->Menu.IsValid() ? EVisibility::Collapsed : Yo->bLabCursor ? EVisibility::Visible : EVisibility::HitTestInvisible;}));
	PanelLabEnPantalla=SNew(SWeakWidget).PossiblyNullContent(PanelLab);
	GEngine->GameViewport->AddViewportWidgetContent(PanelLabEnPantalla.ToSharedRef(),90);
	Sonar(TEXT("S_Nave_Abrir"));
	CursorLab(true);
	if(GetWorld()->GetNetMode()==NM_Standalone) AEnemigoJE::bTodosQuietos=true;
	UE_LOG(LogTemp,Display,TEXT("LAB abierto pausado=%d"),GetWorld()->IsPaused());
}

void UInterfazJE::CursorLab(bool Si)
{
	auto* PC=Jugador();
	if(!PC || !PanelLab.IsValid() || Menu.IsValid()) return;
	bLabCursor=Si;
	PC->FlushPressedKeys();
	PC->SetShowMouseCursor(Si);
	if(Si)
	{
		// Juego e interfaz a la vez: las teclas que el panel no usa siguen moviendo al personaje.
		FInputModeGameAndUI Modo;
		Modo.SetWidgetToFocus(PanelLab);
		Modo.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Modo.SetHideCursorDuringCapture(false);
		PC->SetInputMode(Modo);
	}
	else
	{
		PC->SetInputMode(FInputModeGameOnly());
	}
	EsperaTecla=.12f;
}

void UInterfazJE::CongelarLab()
{
	if(GetWorld()->GetNetMode()==NM_Standalone) AEnemigoJE::bTodosQuietos=!AEnemigoJE::bTodosQuietos;
	else if(auto* K=Kit(); K && K->Explorador.IsValid()) K->Explorador->ProbarRed(ELabRed::Congelar,0,NAME_None);
}

void UInterfazJE::CerrarLab()
{
	if(!PanelLab.IsValid()) return;
	if(bLabCursor) CursorLab(false);
	if(PanelLabEnPantalla.IsValid() && GEngine && GEngine->GameViewport)
		GEngine->GameViewport->RemoveViewportWidgetContent(PanelLabEnPantalla.ToSharedRef());
	PanelLabEnPantalla.Reset();
	PanelLab.Reset();
	bLabCursor=false;
	if(GetWorld()->GetNetMode()==NM_Standalone) AEnemigoJE::bTodosQuietos=false;
	// Lo visual (radios, telemetria, colisiones, FPS) se queda como lo dejo el jugador.
	EsperaTecla=.2f;
}

void UInterfazJE::FinVueloLab()
{
	auto* K=Kit();
	if(!K || !K->VueloLab) return;
	K->VueloLab=false;
	if(auto* C=K->Personaje())
	{
		auto* M=C->GetCharacterMovement();
		M->MaxFlySpeed=VelOriginalLab;
		M->StopMovementImmediately();
		if(M->IsFlying()) M->SetMovementMode(MOVE_Falling);
	}
}

void UInterfazJE::TickLab()
{
	auto* K=Kit();
	auto* PC=Jugador();
	auto* C=K->Personaje();
	if(!C || PC->GetPawn()!=C) return;
	if(VerPercepcion)
		for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
			It->DibujarPercepcion();
	if(!K->EnPatrulla() && K->VueloLab && (K->EstaMuerto() || K->bPasajero || !C->GetCharacterMovement()->IsFlying() || (K->Zona && int32(K->Zona())!=ZonaDespegue))) FinVueloLab();
	if(K->ControlBloqueado() || K->EstaMuerto()) return;
	const bool F9=PC->WasInputKeyJustPressed(EKeys::F9);
	const bool F10=PC->WasInputKeyJustPressed(EKeys::F10);
	if(F9) ProbarCatalogo(ELab::Viaje,0);
	if(F10) ProbarCatalogo(ELab::Viaje,K->RapidezLab<1?3:K->RapidezLab<2?4:K->RapidezLab<4?5:K->RapidezLab<8?6:2);
	if(GEngine && (F9 || F10)) GEngine->AddOnScreenDebugMessage(741927,2.f,FColor::Cyan,ResultadoPrueba);
	if(TelemetriaLab && GEngine)
	{
		const FVector X=C->GetActorLocation();
		GEngine->AddOnScreenDebugMessage(741928,.08f,FColor::Cyan,FString::Printf(TEXT("LAB   X %.0f   Y %.0f   Z %.0f   |   %.1f m/s   |   %.0f HP   |   x%.2f"),
			X.X,X.Y,X.Z,C->GetVelocity().Size()/100.,K->VidaActual(),UGameplayStatics::GetGlobalTimeDilation(this)));
	}
}

void UInterfazJE::HerramientaLab(ELab Tipo,int32 Id)
{
	auto* PC=Jugador();
	auto* K=Kit();
	auto* C=K->Personaje();
	auto* M=C->GetCharacterMovement();
	const bool EN=IdiomaJE::Ingles();
	if(Tipo==ELab::Monitor)
	{
		if(Id==0) K->InmortalLab=!K->InmortalLab;
		if(Id==1) K->SinRecargaLab=!K->SinRecargaLab;
		if(Id>=2 && Id<=5)
		{
			if(!TiempoOriginalLab) TiempoOriginalLab=UGameplayStatics::GetGlobalTimeDilation(this);
			const float Tasas[]={.25f,.5f,1.f,2.f};
			UGameplayStatics::SetGlobalTimeDilation(this,Tasas[Id-2]);
		}
		if(Id==6) TelemetriaLab=!TelemetriaLab;
		if(Id==7)
		{
			const FString Reporte=GetWorld()->GetMapName()+TEXT(" | ")+Diagnostico().ToString()+TEXT(" | ")+PC->GetControlRotation().ToString();
			FPlatformApplicationMisc::ClipboardCopy(*Reporte);
			ResultadoPrueba=EN?TEXT("Location and camera copied"):TEXT("Ubicación y cámara copiadas");
			return;
		}
		if(Id==8 || (Id==9 && ColisionLab))
		{
			PC->ConsoleCommand(TEXT("show collision"));
			ColisionLab=!ColisionLab;
		}
		if(Id==9)
		{
			if(TiempoOriginalLab>0) UGameplayStatics::SetGlobalTimeDilation(this,TiempoOriginalLab);
			TiempoOriginalLab=0;
			K->InmortalLab=K->SinRecargaLab=TelemetriaLab=false;
			K->RapidezLab=1;
			if(K->VueloLab) HerramientaLab(ELab::Viaje,0);
			if(K->VueloLab) return;
		}
		ResultadoPrueba=JE_FORMATO("Tiempo x%.2f    /    Telemetría %s    /    Colisiones %s","Time x%.2f    /    Telemetry %s    /    Collisions %s",
			UGameplayStatics::GetGlobalTimeDilation(this),TelemetriaLab?TEXT("ON"):TEXT("OFF"),ColisionLab?TEXT("ON"):TEXT("OFF"));
		return;
	}
	if(Id>=2 && Id<=6)
	{
		K->RapidezLab=.5f*(1<<(Id-2));
		ResultadoPrueba=JE_FORMATO("Velocidad x%.1f","Speed x%.1f",K->RapidezLab);
		return;
	}
	if(!K->Zona || K->bPasajero || K->bEmpujaCarga || C->GetAttachParentActor() || K->CargaManual.IsValid() || K->VagonGuiado.IsValid()) return;
	const int32 Zona=int32(K->Zona());
	if(Id==8 || Id==9){Probar(Id==8?EPrueba::Marcar:EPrueba::Volver);return;}
	if(Id==0 && !K->VueloLab)
	{
		if(!M->IsMovingOnGround() && !M->IsFalling()){ResultadoPrueba=EN?TEXT("Take off from solid ground"):TEXT("Despega desde suelo firme");return;}
		DespegueLab=C->GetActorTransform();
		ZonaDespegue=Zona;
		VelOriginalLab=M->MaxFlySpeed;
		M->StopMovementImmediately();
		M->SetMovementMode(MOVE_Flying);
		K->VueloLab=true;
		ResultadoPrueba=EN?TEXT("Flight   /   WASD + Space / Ctrl"):TEXT("Vuelo   /   WASD + Espacio / Ctrl");
		return;
	}
	FVector Punto;
	if(Id==1)
	{
		if(Zona!=ZonaDespegue){ResultadoPrueba=EN?TEXT("No takeoff here"):TEXT("No hay despegue en esta zona");return;}
		Punto=DespegueLab.GetLocation();
	}
	else
	{
		FVector Desde=C->GetActorLocation(),Hasta=Desde-FVector(0,0,50000);
		if(Id==7)
		{
			FRotator Vista;
			PC->GetPlayerViewPoint(Desde,Vista);
			Hasta=Desde+Vista.Vector()*30000;
		}
		FCollisionQueryParams Q(SCENE_QUERY_STAT(SueloLab),false,C);
		FHitResult H;
		if(!GetWorld()->LineTraceSingleByChannel(H,Desde,Hasta,ECC_Visibility,Q) || !M->IsWalkable(H))
		{
			ResultadoPrueba=EN?TEXT("No floor. Use return to takeoff."):TEXT("Sin suelo. Usa Regresar al despegue.");
			return;
		}
		Punto=H.ImpactPoint+FVector(0,0,C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3);
	}
	if(!C->TeleportTo(Punto,C->GetActorRotation())) return;
	FinVueloLab();
	M->StopMovementImmediately();
	ResultadoPrueba=EN?TEXT("Landed"):TEXT("En tierra");
}

static const auto& TablaLab()
{
	using A=UAtributosJE;
		struct FAjuste { FGameplayAttribute Campo; float Paso,Tope; };
		static const FAjuste AjustesDeLaboratorio[]={
			{A::GetVidaMaxAttribute(),50,5000},{A::GetMultDanoAttribute(),.25f,20},{A::GetDefensaAttribute(),10,500},
			{A::GetProbCriticoAttribute(),.1f,1},{A::GetVelocidadAtaqueAttribute(),.1f,A::TopeVelocidadAtaque},
			{A::GetVelocidadMovAttribute(),.1f,A::TopeVelocidadMov},{A::GetMultSaltoAttribute(),.1f,A::TopeMultSalto},
			{A::GetReduccionEnfriamientoAttribute(),.1f,A::TopeReduccionEnfriamiento},{A::GetRegeneracionAttribute(),2,100}};
	return AjustesDeLaboratorio;
}

float UInterfazJE::ValorLab(ELab Pag,int32 Id,bool Original) const
{
	auto* K=Kit();
	if(!K) return 0;
	switch(Pag)
	{
	case ELab::Viaje: return Original?1.f:K->RapidezLab;
	case ELab::Monitor: return Original?1.f:UGameplayStatics::GetGlobalTimeDilation(this);
	case ELab::Fauna: return Original?1.f:NivelPrueba;
	case ELab::Campo: return Original?100.f:100.f*K->VidaActual()/FMath::Max(1.f,K->VidaMaxima());
	case ELab::Llaves:
		if(!Original && K->Explorador.IsValid() && Id>=0 && Id<3) return K->Explorador->Claves[Id];
		if(!Original && Id>=0 && Id<3)
			for(TActorIterator<APlanetaMinas> M(GetWorld());M;++M) return M->LlavesPrueba[Id];
		break;
	case ELab::Atributos:
		if(auto* G=K->DatosProgresion(); G && Id>=0 && Id<9)
		{
			if(Original && K->Explorador.IsValid() && K->Explorador->BasesLab.Contains(Id)) return K->Explorador->BasesLab[Id];
			if(Original && BasesPrueba.Contains(Id)) return BasesPrueba[Id];
			return G->Base(TablaLab()[Id].Campo);
		}
		break;
	default: break;
	}
	return 0;
}

void UInterfazJE::AjustarLab(ELab Pag,int32 Id,float Valor)
{
	auto* K=Kit();
	auto* PC=Jugador();
	if(!FMath::IsFinite(Valor) || !PC || !PC->IsLocalController() ||
		!K || K->EstaMuerto() || !K->Personaje() || K->Personaje()!=PC->GetPawn()) return;
	ResultadoPrueba.Reset();
	if(GetWorld()->GetNetMode()!=NM_Standalone && Pag!=ELab::Fauna)
	{
		auto* R=K->Explorador.Get();
		if(!R) return;
		const int32 V=FMath::RoundToInt(FMath::Clamp(Valor,0.f,5000.f)*100);
		switch(Pag)
		{
		case ELab::Viaje: R->ProbarRed(ELabRed::Rapidez,V,NAME_None);break;
		case ELab::Campo: R->ProbarRed(ELabRed::Vida,V,NAME_None);break;
		case ELab::Llaves: R->ProbarRed(ELabRed::FijarLlave,Id*1000+FMath::Clamp(FMath::RoundToInt(V*.01f),0,999),NAME_None);break;
		case ELab::Atributos: R->ProbarRed(ELabRed::Atributo,Id*1000000+V,NAME_None);break;
		default: break;
		}
		return;
	}
	switch(Pag)
	{
	case ELab::Viaje: K->RapidezLab=FMath::Clamp(Valor,.5f,8.f);break;
	case ELab::Fauna: NivelPrueba=FMath::RoundToInt(FMath::Clamp(Valor,1.f,50.f));break;
	case ELab::Monitor:
		if(!TiempoOriginalLab) TiempoOriginalLab=UGameplayStatics::GetGlobalTimeDilation(this);
		UGameplayStatics::SetGlobalTimeDilation(this,FMath::Clamp(Valor,.25f,2.f));break;
	case ELab::Campo: K->FijarVida(FMath::Clamp(Valor,1.f,100.f)*.01f*K->VidaMaxima());break;
	case ELab::Llaves:
		if(Id>=0 && Id<3) for(TActorIterator<APlanetaMinas> M(GetWorld());M;++M)
		{
			M->LlavesPrueba[Id]=FMath::RoundToInt(FMath::Clamp(Valor,0.f,999.f));
			return;
		}
		ResultadoPrueba=IdiomaJE::Ingles()?TEXT("Load Nadir first"):TEXT("Primero carga Nadir");
		break;
	case ELab::Atributos: AjustarBaseLab(K,BasesPrueba,Id,Valor);
		break;
	default: break;
	}
}

void UInterfazJE::AjustarBaseLab(UKitFilo* K,TMap<int32,float>& Bases,int32 Id,float Valor)
{
	if(Id==9)
	{
		if(auto* G=K->DatosProgresion()) for(const auto& Par:Bases) G->FijarBase(TablaLab()[Par.Key].Campo,Par.Value);
		Bases.Reset();
		return;
	}
		if(auto* G=K->DatosProgresion(); G && Id>=0 && Id<9)
		{
			const auto& T=TablaLab()[Id];
			const float Base=Bases.Contains(Id)?Bases[Id]:G->Base(T.Campo);
			const float Min=Id==0?1.f:(Id==1 || (Id>=4 && Id<=6))?.1f:0.f;
			const float V=FMath::Clamp(Valor,FMath::Min(Min,Base),FMath::Max(T.Tope,Base));
			if(!Bases.Contains(Id)) Bases.Add(Id,Base);
			G->FijarBase(T.Campo,V);
			if(FMath::IsNearlyEqual(V,Base)) Bases.Remove(Id);
		}
}

void UInterfazJE::ProbarCatalogo(ELab Tipo,int32 Id,UDatosObjetoJE* Objeto)
{
	auto* K=Kit();
	auto* PC=Jugador();
	if(!PC || !PC->IsLocalController() || !K) return;
	const bool EN=IdiomaJE::Ingles();
	ResultadoPrueba=EN?TEXT("Unavailable right now"):TEXT("No disponible ahora");
	auto* C=K->Personaje();
	if(!C || C!=PC->GetPawn() || K->EstaMuerto()) return;
	if(GetWorld()->GetNetMode()!=NM_Standalone)
	{
		auto* R=K->Explorador.Get();
		if(!R) return;
		using B=ELabRed;
		switch(Tipo)
		{
		case ELab::Monitor:
			if(Id==0 || Id==1) R->ProbarRed(Id?B::Recargas:B::Inmortal,0,NAME_None);
			if(Id>=6 && Id<=8) HerramientaLab(Tipo,Id);
			if(Id==9){TelemetriaLab=false;if(ColisionLab) HerramientaLab(Tipo,8);R->ProbarRed(B::Reset,0,NAME_None);}
			break;
		case ELab::Viaje:
			if(Id>=2 && Id<=6) AjustarLab(Tipo,0,.5f*(1<<(Id-2)));
			else R->ProbarRed(Id==10?B::Iris:B::Viajar,Id,NAME_None);
			break;
		case ELab::Equipo:
		case ELab::Reliquias: if(IsValid(Objeto)) R->ProbarRed(B::Premio,0,Objeto->GetFName()); break;
		case ELab::Llaves: R->ProbarRed(B::Llaves,Id,NAME_None); break;
		case ELab::Fauna: R->ProbarRed(Id==13?B::Oleadas:B::Crear,NivelPrueba*100+Id,NAME_None); break;
		case ELab::Atributos: if(Id==9) R->ProbarRed(B::Atributo,9000000,NAME_None); break;
		default: break;
		}
		return;
	}
	if(Tipo==ELab::Viaje || Tipo==ELab::Monitor){HerramientaLab(Tipo,Id);return;}
	auto* P=K->DatosPartida();
	auto* G=K->DatosProgresion();
	TActorIterator<APlanetaMinas> Mina(GetWorld());
	if((Tipo==ELab::Equipo || Tipo==ELab::Reliquias) && IsValid(Objeto) && P)
	{
		const FString Nombre=IdiomaJE::Tr(Objeto->Nombre.ToString());
		if(!P->Ganar(Objeto)) ResultadoPrueba=EN?TEXT("Limit reached or incompatible"):TEXT("Límite alcanzado o pieza incompatible");
		else ResultadoPrueba=Nombre+(Tipo==ELab::Equipo?(EN?TEXT("   /   Equipped"):TEXT("   /   Equipado")):FString::Printf(TEXT("   x%d"),P->Copias(Objeto)));
	}
	if(Tipo==ELab::Llaves && Mina && Id>=0 && Id<=4)
	{
		for(int32 J=0;J<3;++J)
		{
			int32& N=Mina->LlavesPrueba[J];
			N=Id==4?0:FMath::Min(999,N+(Id==3?5:int32(J==Id)));
		}
		ResultadoPrueba=JE_FORMATO("Común %d    Rara %d    Épica %d","Common %d    Rare %d    Epic %d",Mina->NumeroLlaves(0),Mina->NumeroLlaves(1),Mina->NumeroLlaves(2));
	}
	if(Tipo==ELab::Atributos && G && Id>=0 && Id<=9)
	{
		const auto& AjustesDeLaboratorio=TablaLab();
		if(Id==UE_ARRAY_COUNT(AjustesDeLaboratorio))
		{
			for(const auto& Par:BasesPrueba) G->FijarBase(AjustesDeLaboratorio[Par.Key].Campo,Par.Value);
			BasesPrueba.Reset();
			ResultadoPrueba=EN?TEXT("Base stats restored"):TEXT("Atributos base restaurados");
			return;
		}
		const auto& T=AjustesDeLaboratorio[Id];
		const float Base=G->Base(T.Campo);
		if(Base>=T.Tope-KINDA_SMALL_NUMBER){ResultadoPrueba=EN?TEXT("Limit reached"):TEXT("Límite alcanzado");return;}
		if(!BasesPrueba.Contains(Id)) BasesPrueba.Add(Id,Base);
		G->FijarBase(T.Campo,FMath::Min(Base+T.Paso,T.Tope));
		ResultadoPrueba=FString::Printf(TEXT("Base   %.2f   >   %.2f      /      Total   %.2f"),Base,G->Base(T.Campo),G->Valor(T.Campo));
	}
	if(Tipo!=ELab::Fauna || Id<0 || Id>12) return;
	if(Id==6 || Id==7){NivelPrueba=FMath::Clamp(NivelPrueba+(Id==6?-1:1),1,50);return;}
	FaunaLab(GetWorld(),C,PC,Id,NivelPrueba,FaunaPrueba,ResultadoPrueba);
}

void UInterfazJE::FaunaLab(UWorld* Mundo,ACharacter* C,APlayerController* PC,int32 Id,int32 Nivel,TArray<TWeakObjectPtr<AEnemigoJE>>& Lista,FString& Mensaje)
{
	const bool EN=IdiomaJE::Ingles();
	TActorIterator<APlanetaMinas> Mina(Mundo);
	const bool Coloso=Id==9 || Id==10; // 9 Centinela, 10 Iria
	Lista.RemoveAll([](const auto& E){return !E.IsValid();});
	if(Id==11)
	{
		// Se quitan sin premio. Las oleadas se cortan para que el mapa siga vacio.
		int32 N=0;
		for(TActorIterator<AEnemigoJE> It(Mundo);It;++It) { It->Destroy(); ++N; }
		Lista.Reset();
		if(Mina) Mina->bSinNuevos=true;
		Mensaje=JE_FORMATO("%d enemigos quitados del mapa","%d enemies cleared from the map",N);
		return;
	}
	if(Id==8)
	{
		for(auto& E:Lista) if(E.IsValid()) E->Destroy();
		Lista.Reset();
		Mensaje=EN?TEXT("Test enemies cleared"):TEXT("Enemigos de prueba retirados");
		return;
	}
	if(Lista.Num()>=12){Mensaje=EN?TEXT("Clear test enemies first"):TEXT("Retira primero los enemigos de prueba");return;}
	const FVector Origen=C->GetActorLocation();
	const FVector Eje=FRotator(0,PC->GetControlRotation().Yaw,0).Vector();
	FCollisionQueryParams Q(SCENE_QUERY_STAT(LaboratorioJE),false,C);
	const float Radio=Id==5?165.f:Id==10?105.f:Coloso?88.f:62.f;
	// Primero lejos y delante; si no cabe, mas cerca y luego hacia atras.
	for(float Lejos:{1.f,.72f,.5f})
	for(float Angulo:{0.f,-30.f,30.f,-60.f,60.f,-90.f,90.f,-135.f,135.f,180.f})
	{
		const FVector Destino=Origen+Eje.RotateAngleAxis(Angulo,FVector::UpVector)*(Id==5?760:450)*Lejos;
		FHitResult H;
		if(Mundo->LineTraceTestByChannel(Origen,Destino,ECC_Visibility,Q) ||
			!Mundo->LineTraceSingleByChannel(H,Destino+FVector(0,0,60),Destino-FVector(0,0,220),ECC_Visibility,Q) || H.ImpactNormal.Z<.75f) continue;
		const FVector Suelo=H.ImpactPoint;
		const float Alto=Id==5?200.f:Id==10?165.f:Id==2?155.f:Coloso?145.f:100.f;
		if(Mundo->OverlapBlockingTestByChannel(Suelo+FVector(0,0,Alto+6),FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(Radio,Alto),Q)) continue;
		const FTransform T(FRotator(0,(Origen-Suelo).Rotation().Yaw,0),Suelo+FVector(0,0,40),FVector(Id==10?1.85f:Id==9?1.45f:1.f)); // los guardianes miden lo mismo que en la mina
		UClass* Clases[]={AMonstruoPrueba::StaticClass(),AFundidorVeta::StaticClass(),APolillaVeta::StaticClass(),AAracnidoVeta::StaticClass(),ACriaIria::StaticClass()};
		auto* E=Mundo->SpawnActorDeferred<AEnemigoJE>(Clases[Coloso ? 0 : Id==12 ? 4 : FMath::Min(Id,3)],T,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if(!E) continue;
		if(auto* Ara=Cast<AAracnidoVeta>(E)) Ara->Casta=static_cast<AAracnidoVeta::ECasta>(Id-3);
		if(Coloso) CastChecked<AMonstruoPrueba>(E)->RangoVeta=Id==10?ETipoEnemigoJE::Jefe:ETipoEnemigoJE::MiniJefe;
		E->bNavegaSiempre=true; // que se comporten igual que los de la mina
		E->bUnaVida=true;
		E->FinishSpawning(T);
		if(!IsValid(E)) continue;
		E->EscalarNivel(Nivel);
		if(Mina && Mina->Pacifico()) E->PausarHostilidad(true);
		Lista.Add(E);
		Mensaje=JE_FORMATO("Nivel %d    /    Enemigos de prueba %d de 12","Level %d    /    Test enemies %d of 12",Nivel,Lista.Num());
		return;
	}
	Mensaje=EN?TEXT("Find more open ground"):TEXT("Busca un espacio más amplio");
}

FText UInterfazJE::Diagnostico() const
{
	const UKitFilo* K=Kit();
	if(!K || !Jugador() || !Jugador()->GetPawn()) return FText::GetEmpty();
	const bool EN=IdiomaJE::Ingles();
	const FVector P=Jugador()->GetPawn()->GetActorLocation();
	const TCHAR* Lugar=TEXT("-");
	if(K->Zona) switch(K->Zona())
	{
		case UKitFilo::EZona::Sala: Lugar=TEXT("Dojo"); break;
		case UKitFilo::EZona::Nave: Lugar=EN?TEXT("Ship"):TEXT("Nave"); break;
		case UKitFilo::EZona::Tienda: Lugar=EN?TEXT("Shop"):TEXT("Tienda"); break;
		case UKitFilo::EZona::Veta: Lugar=APlanetaSaldo::De(K->GetOwner()) ? TEXT("Saldo Final") : TEXT("Nadir"); break;
	}
	const FString Estado=GetWorld()->GetNetMode()==NM_Standalone?JE_FORMATO("\n%s x%.2f    /    Daño recibido %s    /    Recargas %s    /    Tiempo x%.2f","\n%s x%.2f    /    Damage taken %s    /    Cooldowns %s    /    Time x%.2f",
		K->VueloLab?(EN?TEXT("Flight"):TEXT("Vuelo")):(EN?TEXT("Ground"):TEXT("Suelo")),K->RapidezLab,K->InmortalLab?TEXT("OFF"):TEXT("ON"),K->SinRecargaLab?TEXT("OFF"):TEXT("ON"),UGameplayStatics::GetGlobalTimeDilation(this)):FString();
	return FText::FromString(FString::Printf(TEXT("%s    /    %s    /    %.0f / %.0f HP       ·       X %.0f    Y %.0f    Z %.0f\n%s     ·     C  %.1fs      R  %.1fs      F  %.1fs"),
		K->EsArcher()?TEXT("Archer"):TEXT("Filo"),Lugar,K->VidaActual(),K->VidaMaxima(),P.X,P.Y,P.Z,
		EN?TEXT("Cooldowns"):TEXT("Recargas"),K->CdPaso,K->CdCirculo,K->CdPicada)+Estado);
}

void UInterfazJE::Probar(EPrueba Accion)
{
	auto* PC=Jugador();
	if(!PC || !PC->IsLocalController()) return;
	if(Accion==EPrueba::FPS){PC->ConsoleCommand(TEXT("stat fps"));ResultadoPrueba.Reset();return;}
	auto* K=Kit();
	if(GetWorld()->GetNetMode()!=NM_Standalone)
	{
		if(!K || !K->Explorador.IsValid()) return;
		using B=ELabRed;
		const auto Orden=Accion==EPrueba::Recargar?B::Recargar:Accion==EPrueba::Pacifico?B::Paz:
			Accion==EPrueba::Herir?B::Herir:Accion==EPrueba::Curar?B::Curar:B::Viajar;
		K->Explorador->ProbarRed(Orden,Accion==EPrueba::Marcar?8:Accion==EPrueba::Volver?9:11,NAME_None);
		return;
	}
	auto* C=Cast<ACharacter>(PC->GetPawn());
	const bool EN=IdiomaJE::Ingles();
	ResultadoPrueba=EN?TEXT("Unavailable right now"):TEXT("No disponible en este momento");
	if(!K || !C || K->EstaMuerto() || K->Personaje()!=C) return;
	switch(Accion)
	{
	case EPrueba::Herir: K->FijarVida(K->VidaMaxima()*.25f);break;
	case EPrueba::Curar: K->FijarVida(K->VidaMaxima());break;
	case EPrueba::Recargar:
		K->CdPaso=K->CdPicada=K->CdHumo=K->CdCirculo=K->CdEsquivar=0;
		break;
	case EPrueba::Pacifico:
		for(TActorIterator<APlanetaMinas> It(GetWorld());It;++It)
		{
			It->FijarPacifico(!It->Pacifico());
			ResultadoPrueba=It->Pacifico()?(EN?TEXT("Peaceful mode on"):TEXT("Modo pacífico activo")):(EN?TEXT("Peaceful mode off"):TEXT("Modo pacífico desactivado"));
			return;
		}
		ResultadoPrueba=EN?TEXT("Load Nadir first"):TEXT("Primero carga Nadir");
		return;
	case EPrueba::Marcar:
	case EPrueba::Inicio:
	case EPrueba::Volver:
	{
		if(!K->Zona || K->bEmpujaCarga || K->VagonGuiado.IsValid() || C->GetAttachParentActor()) return;
		const auto Zona=K->Zona();
		if(Accion==EPrueba::Marcar)
		{
			if(!C->GetCharacterMovement()->IsMovingOnGround()){ResultadoPrueba=EN?TEXT("Stand on the ground"):TEXT("Pisa el suelo para marcar");return;}
			MarcaPrueba=C->GetActorTransform();
			ZonaPrueba=int32(Zona);
			VistaPrueba=PC->GetControlRotation();
			ResultadoPrueba=EN?TEXT("Position marked in this area"):TEXT("Posición marcada en esta zona");
			return;
		}
		const bool Inicio=Accion==EPrueba::Inicio;
		if(Inicio && !K->PuntoReaparicion) return;
		if(!Inicio && (!MarcaPrueba.IsSet() || ZonaPrueba!=int32(Zona)))
		{
			ResultadoPrueba=EN?TEXT("Mark a position in this area first"):TEXT("Primero marca una posición en esta zona");
			return;
		}
		const FTransform Meta=Inicio?K->PuntoReaparicion(Zona):MarcaPrueba.GetValue();
		if(!C->TeleportTo(Meta.GetLocation(),Meta.Rotator())) return;
		FinVueloLab();
		C->GetCharacterMovement()->StopMovementImmediately();
		PC->SetControlRotation(Inicio?Meta.Rotator():VistaPrueba);
		break;
	}
	}
	ResultadoPrueba=EN?TEXT("Applied    /    F7 to resume"):TEXT("Aplicado    /    F7 para continuar");
}
#endif
