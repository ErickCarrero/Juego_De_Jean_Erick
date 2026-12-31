#include "MovimientoFilo.h"
#include "AudioJE.h"
#include "KitFilo.h"
#include "PlanetaSaldo.h"
#include "IdiomaJE.h"
#include "CarretillaJE.h"

#include "EnhancedInputSubsystems.h"
#include "GameFramework/SpringArmComponent.h"
#include "InterfazJE.h"
#include "Materials/MaterialInterface.h"
#include "EnhancedPlayerInput.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "AtributosJE.h"

namespace
{
	const TCHAR* SeccionTeclas()
	{
		return FParse::Param(FCommandLine::Get(),TEXT("PruebaTeclas")) ? TEXT("JeanErick.PruebaTeclas") : TEXT("JeanErick.Controles");
	}

	UEnhancedInputLocalPlayerSubsystem* SubsistemaDe(const APawn* Pawn)
	{
		const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
		const ULocalPlayer* LP = PC ? PC->GetLocalPlayer() : nullptr;
		return LP ? LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	}
}

UMovimientoFilo::UMovimientoFilo()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Antes que el movimiento del personaje, para que la velocidad y el giro de este cuadro ya cuenten.
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

UInputAction* UMovimientoFilo::CargarAccion(const TCHAR* Nombre)
{
	return LoadObject<UInputAction>(nullptr, *FString::Printf(TEXT("/Game/Input/Filo/%s.%s"), Nombre, Nombre));
}

UInputAction* UMovimientoFilo::CargarAccionBase(const TCHAR* Nombre)
{
	return LoadObject<UInputAction>(nullptr, *FString::Printf(TEXT("/Game/Input/Actions/%s.%s"), Nombre, Nombre));
}

bool UMovimientoFilo::Pulsada(const APawn* Pawn, const UInputAction* Accion)
{
	UEnhancedInputLocalPlayerSubsystem* S = Accion ? SubsistemaDe(Pawn) : nullptr;
	UEnhancedPlayerInput* Entrada = S ? S->GetPlayerInput() : nullptr;
	return Entrada && Entrada->GetActionValue(Accion).Get<bool>();
}

void UMovimientoFilo::BeginPlay()
{
	Super::BeginPlay();
	AccionSprint = CargarAccion(TEXT("IA_Filo_Sprint"));
	AccionCaminar = CargarAccion(TEXT("IA_Filo_Caminar"));
	if (auto* Plantilla = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/Filo/IMC_Filo.IMC_Filo")))
	{
		// Cada jugador modifica su copia. Las acciones siguen siendo las del proyecto.
		Mapa = DuplicateObject<UInputMappingContext>(Plantilla, this);
		for (int32 I=0; I<Mapa->GetMappings().Num(); ++I)
		{
			FKey TeclaBase=Mapa->GetMappings()[I].Key;
			if(TeclaBase==EKeys::LeftControl) TeclaBase=EKeys::Q;
			else if(TeclaBase==EKeys::Q) TeclaBase=EKeys::C;
			Originales.Add(TeclaBase); FuenteFila.Add(0); IndiceFila.Add(I);
			Mapeo(I)->Key=TeclaBase;
		}
	}
	else UE_LOG(LogTemp,Error,TEXT("No se encontró /Game/Input/Filo/IMC_Filo"));
	// Moverse y saltar estan en el mapa de la plantilla (lo pone el PlayerController). Se usa una copia propia para
	// poder cambiar sus teclas; la original se quita en el Tick y vuelve en EndPlay.
	MapaBaseOriginal = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/IMC_Default.IMC_Default"));
	if (MapaBaseOriginal)
	{
		MapaBase = DuplicateObject<UInputMappingContext>(MapaBaseOriginal, this);
		for (int32 I=0; I<MapaBase->GetMappings().Num(); ++I)
		{
			Originales.Add(MapaBase->GetMappings()[I].Key); FuenteFila.Add(1); IndiceFila.Add(I);
		}
	}
	else UE_LOG(LogTemp,Error,TEXT("No se encontró /Game/Input/IMC_Default"));
	for (int32 I=0; I<Originales.Num(); ++I)
	{
		FString Valor;
		if(Originales[I].IsAnalog()) continue;
		if(!GConfig->GetString(SeccionTeclas(), *ClaveIni(I), Valor, GGameUserSettingsIni))
		{
			// Antes se guardaban por tecla de fábrica. Mantener las personalizaciones.
			const FKey Anterior=Originales[I]==EKeys::C ? EKeys::LeftShift :
				Originales[I]==EKeys::LeftShift ? EKeys::LeftControl : FKey();
			if(!Anterior.IsValid() || FuenteFila[I]!=0 ||
				!GConfig->GetString(SeccionTeclas(),*Anterior.ToString(),Valor,GGameUserSettingsIni)) continue;
			if(Valor==Anterior.ToString()) continue;
		}
		{
			const FKey K{FName(*Valor)};
			if (K.IsValid() && !K.IsAnalog() && K.IsGamepadKey()==Originales[I].IsGamepadKey()) Mapeo(I)->Key=K;
		}
	}

	// Si C ya pertenecía a una acción personalizada, buscar una tecla libre para el nuevo predeterminado.
	for(FKey Nueva : {EKeys::C,EKeys::LeftShift})
	{
		const int32 I=Originales.IndexOfByKey(Nueva);
		if(I==INDEX_NONE || Tecla(I)!=Nueva) continue;
		TSet<FKey> Usadas;
		for(int32 J=0;J<Originales.Num();++J) if(J!=I) Usadas.Add(Tecla(J));
		if(Usadas.Contains(Nueva))
		{
			for(FKey Alternativa : {EKeys::LeftControl,EKeys::LeftShift,EKeys::C})
				if(!Usadas.Contains(Alternativa)) { Mapeo(I)->Key=Alternativa; break; }
		}
	}
	if (ACharacter* C = Cast<ACharacter>(GetOwner()))
	{
		UCharacterMovementComponent* Mov = C->GetCharacterMovement();
		BrazoCamara = C->FindComponentByClass<USpringArmComponent>();
		Mov->MaxWalkSpeed = VelTrote;
		Mov->MaxAcceleration = Aceleracion;
		Mov->BrakingDecelerationWalking = Frenado;
		// Frenado parejo (sin friccion extra): asi frena igual que la animacion de frenar.
		Mov->bUseSeparateBrakingFriction = true;
		Mov->BrakingFriction = 0.f;
		Mov->GroundFriction = 7.2f;
		// Pasos cortos junto a esquinas y bordes incluso a baja tasa de cuadros.
		Mov->MaxSimulationTimeStep = 1.f / 60.f;
		Mov->MaxSimulationIterations = 10;
		Mov->BrakingSubStepTime = 1.f / 60.f;
		Mov->bAlwaysCheckFloor = true;
		Mov->PerchAdditionalHeight = 10.f;
		Mov->InitialPushForceFactor = 35.f;
		Mov->PushForceFactor = 8500.f;
		Mov->StandingDownwardForceScale = 0.35f;
		Mov->MinAnalogWalkSpeed = 60.f;
		Mov->JumpZVelocity = 780.f;
		Mov->AirControl = 0.75f;
		Mov->BrakingDecelerationFalling = 600.f;
		Mov->RotationRate = FRotator(0.f, GiroPorSegundo, 0.f);
		Mov->bOrientRotationToMovement = false;
		Mov->bUseControllerDesiredRotation = true;
		C->bUseControllerRotationYaw = false;
		C->JumpMaxCount = 2;
	}
}

FEnhancedActionKeyMapping* UMovimientoFilo::Mapeo(int32 I) const
{
	if (!Originales.IsValidIndex(I)) return nullptr;
	UInputMappingContext* Ctx = FuenteFila[I]==0 ? Mapa.Get() : MapaBase.Get();
	return Ctx && Ctx->GetMappings().IsValidIndex(IndiceFila[I]) ? &Ctx->GetMapping(IndiceFila[I]) : nullptr;
}

FString UMovimientoFilo::ClaveIni(int32 I) const
{
	// Las de IMC_Filo conservan el nombre de antes, asi no se pierde lo que ya estaba guardado.
	if(FuenteFila[I]==0 && Originales[I]==EKeys::LeftShift) return TEXT("Sprint");
	if(FuenteFila[I]==0 && Originales[I]==EKeys::C) return TEXT("PasoFantasma");
	return FuenteFila[I]==0 ? Originales[I].ToString() : TEXT("Base_") + Originales[I].ToString();
}

TArray<int32> UMovimientoFilo::Asignaciones(const UInputAction* Accion, bool Mando) const
{
	TArray<int32> Resultado;
	if (Accion)
		for (int32 I=0; I<Originales.Num(); ++I)
			if (const FEnhancedActionKeyMapping* M = Mapeo(I))
				if (M->Action==Accion && !Originales[I].IsAnalog() && Originales[I].IsGamepadKey()==Mando)
					Resultado.Add(I);
	return Resultado;
}

TArray<int32> UMovimientoFilo::AsignacionesMover(int32 Direccion, bool Mando) const
{
	static const TArray<FKey> Direcciones[4] = { {EKeys::W, EKeys::Up}, {EKeys::S, EKeys::Down}, {EKeys::A, EKeys::Left}, {EKeys::D, EKeys::Right} };
	TArray<int32> Resultado;
	if (Direccion<0 || Direccion>3) return Resultado;
	const UInputAction* Mover = CargarAccionBase(TEXT("IA_Move"));
	for (int32 I : Asignaciones(Mover, Mando))
		if (Direcciones[Direccion].Contains(Originales[I]))
			Resultado.Add(I);
	return Resultado;
}

FKey UMovimientoFilo::Tecla(int32 I) const
{
	const FEnhancedActionKeyMapping* M = Mapeo(I);
	return M ? M->Key : FKey();
}

bool UMovimientoFilo::UsaBoton(const FKey& Boton) const
{
	for(int32 I=0; I<Originales.Num(); ++I)
		if(Tecla(I)==Boton) return true;
	return false;
}

void UMovimientoFilo::AplicarTeclas()
{
	if (auto* S=SubsistemaDe(Cast<APawn>(GetOwner())))
	{
		FModifyContextOptions Opciones;
		Opciones.bForceImmediately=true;
		Opciones.bIgnoreAllPressedKeysUntilRelease=true;
		S->RequestRebuildControlMappings(Opciones,EInputMappingRebuildType::RebuildWithFlush);
	}
	for (int32 I=0; I<Originales.Num(); ++I)
		if (!Originales[I].IsAnalog())
			GConfig->SetString(SeccionTeclas(),*ClaveIni(I),*Tecla(I).ToString(),GGameUserSettingsIni);
	GConfig->Flush(false,GGameUserSettingsIni);
}

FString UMovimientoFilo::Reasignar(int32 I,FKey Nueva,int32* Intercambiada)
{
	if (Intercambiada) *Intercambiada=INDEX_NONE;
	if (!Mapeo(I) || Originales[I].IsAnalog() || !Nueva.IsValid() || Nueva.IsAnalog() || Nueva.IsGamepadKey()!=Originales[I].IsGamepadKey())
		return IdiomaJE::Tr(TEXT("Elige un botón del dispositivo indicado."));
	// Estas las lee el juego directo (usar, soltar, objetos, pausa): no se pueden ocupar.
	static const TSet<FKey> Reservadas={EKeys::E,EKeys::G,EKeys::P,EKeys::Escape,EKeys::Tab,
		EKeys::Gamepad_Special_Left,EKeys::Gamepad_Special_Right};
	if (Reservadas.Contains(Nueva)) return IdiomaJE::Tr(TEXT("Esa tecla la usa el juego (E, G, P, Esc o Tab). Elige otra."));
	const FKey Anterior=Tecla(I);
	if (Anterior==Nueva) return FString();
	// Si otra fila ya la tenia, se intercambian: asi se pueden cruzar dos teclas sin pasar por una libre.
	for (int32 J=0; J<Originales.Num(); ++J)
		if (I!=J && !Originales[J].IsAnalog() && Tecla(J)==Nueva)
		{
			Mapeo(J)->Key=Anterior;
			if (Intercambiada) *Intercambiada=J;
		}
	Mapeo(I)->Key=Nueva;
	AplicarTeclas();
	return FString();
}

void UMovimientoFilo::RestaurarTeclas()
{
	for (int32 I=0; I<Originales.Num(); ++I)
		if (FEnhancedActionKeyMapping* M = Mapeo(I)) M->Key=Originales[I];
	AplicarTeclas();
}

void UMovimientoFilo::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bMapaPuesto)
	{
		if (UEnhancedInputLocalPlayerSubsystem* S = SubsistemaDe(Cast<APawn>(GetOwner())))
		{
			if (Mapa) S->RemoveMappingContext(Mapa);
			if (MapaBase) S->RemoveMappingContext(MapaBase);
			// Devuelve el mapa de la plantilla para que el jugador se siga moviendo sin Filo.
			int32 Prioridad = 0;
			if (MapaBaseOriginal && !S->HasMappingContext(MapaBaseOriginal, Prioridad)) S->AddMappingContext(MapaBaseOriginal, 0);
		}
	}

	Super::EndPlay(EndPlayReason);
}

FVector UMovimientoFilo::DireccionPedida() const
{
	const ACharacter* C = Cast<ACharacter>(GetOwner());
	const FVector A = C ? C->GetPendingMovementInputVector() : FVector::ZeroVector;
	return FVector(A.X, A.Y, 0.f).GetSafeNormal();
}

void UMovimientoFilo::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	ACharacter* C = Cast<ACharacter>(GetOwner());
	if (!C || !C->GetController())
	{
		return;
	}
	UCharacterMovementComponent* Mov = C->GetCharacterMovement();
	if (!bMapaPuesto && (Mapa || MapaBase))
	{
		if (UEnhancedInputLocalPlayerSubsystem* S = SubsistemaDe(C))
		{
			if (Mapa) S->AddMappingContext(Mapa, 1);
			if (MapaBase) S->AddMappingContext(MapaBase, 0);
			bMapaPuesto = true;
		}
	}
	// Si el PlayerController (re)pone el IMC_Default original, se quita: si no, W A S D y Espacio seguirian
	// funcionando aunque el jugador las haya cambiado.
	if (bMapaPuesto && MapaBase && MapaBaseOriginal)
	{
		int32 Prioridad = 0;
		UEnhancedInputLocalPlayerSubsystem* S = SubsistemaDe(C);
		if (S && S->HasMappingContext(MapaBaseOriginal, Prioridad)) S->RemoveMappingContext(MapaBaseOriginal);
	}

	// Distancia real y apoyo de la cápsula, independientes de los FPS.
	const float Rapidez = C->GetVelocity().Size2D();
	if (C->JumpCurrentCount>SaltosPrevios && Mov->IsFalling() && C->GetVelocity().Z>0)
		AudioJE::Local(C,TEXT("Jugador_Saltar"));
	SaltosPrevios=C->JumpCurrentCount;
	if (Mov->IsFalling()) Caida=FMath::Max(Caida,float(-C->GetVelocity().Z));
	else if (Mov->IsMovingOnGround())
	{
		// El paso suena cuando un pie de la animacion toca el piso (tambien en ataques, giros y frenadas); si la malla
		// no tiene pies, por distancia como antes. Caer de alto siempre suena.
		const bool bPieIzq = PieToca(C, 0, DeltaTime);
		const bool bPieDer = PieToca(C, 1, DeltaTime);
		if (Caida>320.f) AudioJE::Local(C,TEXT("Jugador_Caer"));
		if (Caida>620.f)
			if (auto* Kit=C->FindComponentByClass<UKitFilo>())
			{
				const float P=FMath::SmoothStep(500.f,1500.f,Caida);
				Kit->Vibrar(.2f+.6f*P,.15f,.08f+.12f*P);
			}
		bool bPaso = Caida > 320.f;
		if (bPaso)
		{
			ImpactoSuelo = 5.f * FMath::SmoothStep(360.f, 1450.f, Caida);
			TiempoApoyo = 0.f;
		}
		if (bPisoPieListo)
		{
			// Un pie no puede volver a sonar antes de 0.22 s, ni dos pasos en 0.1 s (los pies que arrastran al
			// caminar de lado rebotan cerca del piso).
			const double Ahora = C->GetWorld()->GetTimeSeconds();
			const bool bIzqVale = bPieIzq && Ahora - UltimoPie[0] > 0.22;
			const bool bDerVale = bPieDer && Ahora - UltimoPie[1] > 0.22;
			if ((bIzqVale || bDerVale) && Rapidez > 20.f && Ahora - UltimoPaso > 0.1)
			{
				bPaso = true;
				UltimoPaso = Ahora;
				UltimoPie[bIzqVale ? 0 : 1] = Ahora;
			}
		}
		else
		{
			Recorrido += Rapidez*FMath::Min(DeltaTime,0.06f);
			const float Zancada=FMath::GetMappedRangeValueClamped(FVector2D(80,800),FVector2D(70,188),Rapidez);
			bPaso = bPaso || (Rapidez>75.f && Recorrido>=Zancada);
		}
		if (bPaso)
		{
			static const bool bPrueba = FParse::Param(FCommandLine::Get(), TEXT("PruebaFilo"));
			if (bPrueba)
			{
				UE_LOG(LogTemp, Display, TEXT("PRUEBA_SONIDO_PASO t=%.2f pie=%s v=%.0f"), C->GetWorld()->GetTimeSeconds(),
					bPieIzq ? TEXT("izq") : bPieDer ? TEXT("der") : TEXT("-"), Rapidez);
			}
			if (FOpcionesJE::Get().bPasos && C->IsLocallyControlled() && !UInterfazJE::HayMenu(this))
				Apoyo(C, Caida>320.f ? 1.25f : FMath::Clamp(Rapidez/710.f,.35f,1.f));
			Recorrido=0.f;
		}
		if (Rapidez<25.f) Recorrido=0.f;
		Caida=0.f;
	}
	const auto* KitCarga=C->FindComponentByClass<UKitFilo>();
	const bool Empujando=KitCarga && KitCarga->bEmpujaCarga;
	EncuadreCarga=FMath::FInterpTo(EncuadreCarga,Empujando?1.f:0.f,DeltaTime,7.f);
	if (USpringArmComponent* Brazo=BrazoCamara.Get(); Brazo && Brazo->bEnableCameraLag)
	{
		const FVector Delta = C->GetVelocity().GetSafeNormal2D()*FMath::Clamp((Rapidez-320.f)*.062f,0.f,30.f);
		const float Respuesta = FVector::DotProduct(Adelanto,Delta) <= 0. ? 12.f : 6.f;
		Adelanto = FMath::Lerp(Adelanto,Delta,1.f-FMath::Exp(-Respuesta*DeltaTime));
		TiempoApoyo = FMath::Min(1.f,TiempoApoyo+DeltaTime);
		const float T = TiempoApoyo * 23.f;
		Brazo->TargetOffset = Adelanto + (C->GetActorRightVector()*90.f+FVector(0,0,55))*EncuadreCarga - FVector(0,0,ImpactoSuelo*T*FMath::Exp(1.f-T));
		TiempoBlink = FMath::Min(1.f,TiempoBlink+DeltaTime/.11f);
		Brazo->TargetOffset += DesfaseBlink*FMath::Square(1.f-TiempoBlink);
	}

	const bool bLibre = !Empujando && !(Bloqueado && Bloqueado());
	// Alternar al pulsar. Detenerse o atacar cancela la carrera.
	const bool bTecla = bLibre && Pulsada(C, AccionSprint);
	if (!bTecla)
	{
		bSprintCortado = false;
	}
	if (!bLibre || bSprintCortado) bSprintPedido=false;
	else if(bTecla && !bSprintTecla) bSprintPedido=!bSprintPedido;
	bSprintTecla = bTecla;
	bCaminar = Empujando || (bLibre && Pulsada(C, AccionCaminar)) || bPruebaCaminar;
	if (bPruebaSprint || (bFondo && bLibre))
	{
		bSprintPedido = true;
	}

	// Hacia donde se pide moverse, respecto a la camara.
	// La cápsula aún no consumió la entrada de este cuadro.
	const FVector Acc = C->GetPendingMovementInputVector();
	const bool bMueve = Acc.SizeSquared2D() > .0001f;
	float Angulo = 0.f;
	if (bMueve)
	{
		const FRotator Vista(0.f, C->GetControlRotation().Yaw, 0.f);
		const FVector L = Vista.UnrotateVector(Acc);
		Angulo = FMath::RadiansToDegrees(FMath::Atan2(L.Y, L.X));
	}
	if (!bMueve || bCaminar)
	{
		bSprintPedido = false; // como en Risk of Rain 2: al parar se acaba el sprint
	}
	const float UmbralSprint = bSprint ? 77.f : 67.f;
	bSprint = bSprintPedido && bMueve && (FMath::Abs(Angulo) <= UmbralSprint || bPruebaSprint) && FactorVelocidad > 0.5f;

	// El tope de velocidad no salta: al entrar en sprint sube de a poco (el cuerpo se inclina y la zancada se
	// alarga con la velocidad real) y al soltar vuelve al trote y CharacterMovement absorbe el frenado. Lo demas (caminar, guardia) es directo.
	if(C->HasAuthority() && !C->IsLocallyControlled() && KitCarga && C->GetNetMode()==NM_ListenServer)
		bSprint=bLibre && KitCarga->SprintRed() && FactorVelocidad>.5f;
	const float VelObj = (bSprint ? VelSprint : (bCaminar ? VelCaminar : VelTrote)) * FactorVelocidad;
	if (VelMaxActual < 0.f || (!bSprint && !bTecla && VelMaxActual > VelObj))
	{
		VelMaxActual = VelObj;
	}
	else if (bSprint && VelObj > VelMaxActual)
	{
		const float T = FMath::Clamp((VelMaxActual - VelTrote) / FMath::Max(VelSprint - VelTrote, 1.f), 0.f, 1.f);
		VelMaxActual = FMath::Min(VelObj, VelMaxActual + SubidaSprint * (bFondo ? 3.f : 1.f) * (0.55f + 0.9f * T * (1.f - T) + 0.25f * T) * DeltaTime);
	}
	else if (!bSprint && VelObj < VelMaxActual && VelMaxActual > VelTrote * FactorVelocidad && !bCaminar && FactorVelocidad > 0.5f)
	{
		VelMaxActual = FMath::Max(VelObj, VelMaxActual - BajadaSprint * DeltaTime);
	}
	else
	{
		VelMaxActual = VelObj;
	}
	// Velocidad y salto de los atributos (mejoras, reliquias, cartas): 1 = lo normal de Filo.
	float MultVel = 1.f;
	float MultSalto = 1.f;
	if (const UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(C))
	{
		if (ASC->GetSet<UAtributosJE>())
		{
			MultVel = ASC->GetNumericAttribute(UAtributosJE::GetVelocidadMovAttribute());
			MultSalto = ASC->GetNumericAttribute(UAtributosJE::GetMultSaltoAttribute());
		}
	}
	const bool EnVia=Empujando && KitCarga->VagonGuiado.IsValid() && KitCarga->VagonGuiado->SobreVia();
	Mov->MaxWalkSpeed = Empujando ? FMath::Min(210.f,VelMaxActual*MultVel)*(EnVia?3.f:1.f) : VelMaxActual * MultVel;
	ImpulsoSalto = MultSalto;
	if(!KitCarga || !KitCarga->EsBrasa()) Mov->JumpZVelocity = 780.f * MultSalto;
	// Suavizar el primer apoyo sin demorar un cambio de dirección.
	#if JE_PANEL_PRUEBAS
	if(KitCarga && !Empujando && !KitCarga->bPasajero)
	{
		Mov->MaxWalkSpeed*=KitCarga->RapidezLab;
		if(KitCarga->VueloLab && Mov->IsFlying())
		{
			const auto* PC=Cast<APlayerController>(C->GetController());
			const FRotator R=C->GetControlRotation();
			const FVector Local=FRotator(0,R.Yaw,0).UnrotateVector(Acc);
			FVector Dir=R.Vector()*Local.X+FRotator(0,R.Yaw,0).RotateVector(FVector(0,Local.Y,0));
			auto Tecla=[PC](const FKey& K){return PC && PC->IsInputKeyDown(K);};
			Dir.Z+=int32(Tecla(EKeys::PageUp) || Tecla(EKeys::SpaceBar))-int32(Tecla(EKeys::PageDown) || Tecla(EKeys::LeftControl));
			Mov->MaxFlySpeed=950.f*KitCarga->RapidezLab*(Tecla(EKeys::LeftShift)?2.5f:1.f);
			// Arranca y frena en curva, sin tirones.
			const FVector Deseo=Dir.GetClampedToMaxSize(1.)*Mov->MaxFlySpeed;
			Mov->Velocity=FMath::VInterpTo(VelocidadVuelo,Deseo,DeltaTime,Deseo.IsNearlyZero()?8.f:5.5f);
			VelocidadVuelo=Mov->Velocity;
		}
		else VelocidadVuelo=FVector::ZeroVector;
	}
#endif
	const float Apoyo = FMath::Clamp(float(Mov->Velocity.Size2D()) / 165.f, 0.f, 1.f);
	const float Oposicion = -FVector::DotProduct(Acc.GetSafeNormal2D(),Mov->Velocity.GetSafeNormal2D());
	const float Pivote = Mov->IsMovingOnGround() && !C->IsPlayingRootMotion()
		? FMath::SmoothStep(.12f,.92f,Oposicion)*FMath::SmoothStep(65.f,320.f,Rapidez) : 0.f;
	Mov->GroundFriction = EnVia ? 34.f : 7.2f + Pivote * 4.f;
	Mov->MaxAcceleration = Aceleracion * (Mov->IsMovingOnGround() ? FMath::Lerp(1.2f,1.f,Apoyo) + .72f*Pivote : 1.f);

	// Al soltar desde mas rapido que el trote, frena mas fuerte: para en la misma distancia que la animacion.
	if (!bMueve)
	{
		if (!bFrenando)
		{
			bFrenando = true;
			VelAlSoltar = C->GetVelocity().Size2D();
		}
	}
	else
	{
		bFrenando = false;
	}
	const float Escala = (bFrenando && VelAlSoltar > VelTrote) ? FMath::Square(VelAlSoltar / VelTrote) : 1.f;
	Mov->BrakingDecelerationWalking = Frenado * Escala * (bFrenando ? 1.23f : 1.f);

	// Giro: mira hacia la camara; en sprint, hacia donde corre; con el giro bloqueado, se queda como esta.
	GiroBloqueado = FMath::Max(0.f, GiroBloqueado - DeltaTime);
	if (GiroRestante > 0.f)
	{
		// Giro pedido (un ataque que se orienta al objetivo): reparte lo que falta en el tiempo que queda.
		const float Actual = C->GetActorRotation().Yaw;
		const float Falta = FMath::FindDeltaAngleDegrees(Actual, GiroObjetivo);
		const float Parte = FMath::Min(1.f, DeltaTime / GiroRestante);
		C->SetActorRotation(FRotator(0.f, Actual + Falta * Parte, 0.f));
		GiroRestante = Parte >= 1.f ? 0.f : GiroRestante - DeltaTime;
	}
	Mov->RotationRate = FRotator(0.f, GiroPorSegundo, 0.f);
	if (GiroBloqueado > 0.f)
	{
		Mov->bOrientRotationToMovement = false;
		Mov->bUseControllerDesiredRotation = false;
	}
	else if (bSprint || bPruebaOrientar)
	{
		Mov->bOrientRotationToMovement = true;
		Mov->bUseControllerDesiredRotation = false;
	}
	else
	{
		Mov->bOrientRotationToMovement = false;
		Mov->bUseControllerDesiredRotation = true;
	}
}

bool UMovimientoFilo::PieToca(ACharacter* C, int32 I, float Dt)
{
	static const FName Pies[2] = { TEXT("ball_l"), TEXT("ball_r") };
	const USkeletalMeshComponent* Malla = C->GetMesh();
	if (!Malla || !Malla->DoesSocketExist(Pies[I]))
	{
		bPisoPieListo = false;
		return false;
	}
	// Altura sobre la base de la capsula; el "piso" de cada pie es lo mas bajo que llego hace poco (sube despacio).
	const float Alto = Malla->GetSocketLocation(Pies[I]).Z - (C->GetActorLocation().Z - C->GetSimpleCollisionHalfHeight());
	if (!bPisoPieListo)
	{
		PisoPie[0] = PisoPie[1] = Alto;
		bPisoPieListo = true;
	}
	PisoPie[I] = Alto < PisoPie[I] ? Alto : PisoPie[I] + (Alto - PisoPie[I]) * FMath::Min(1.f, Dt * 0.5f);
	if (Alto > PisoPie[I] + 8.f)
	{
		bPieArriba[I] = true;
	}
	else if (bPieArriba[I] && Alto < PisoPie[I] + 3.f)
	{
		bPieArriba[I] = false;
		return true;
	}
	return false;
}

// Una voz reutilizable. Golpe grave y roce corto, con resonancia propia de cada piso.
void UMovimientoFilo::Apoyo(ACharacter* C,float Fuerza)
{
	if (!GetWorld()->GetAudioDeviceRaw()) return;
	const auto& H=C->GetCharacterMovement()->CurrentFloor.HitResult;
	const auto* Suelo=H.GetComponent();
	const auto* Mat=Suelo ? Suelo->GetMaterial(0):nullptr;
	const FString Piso=GetNameSafe(Suelo)+TEXT(" ")+GetNameSafe(Mat);
	const auto* Kit=C->FindComponentByClass<UKitFilo>();
	const auto Zona=Kit && Kit->Zona ? Kit->Zona() : UKitFilo::EZona::Tienda;
	const bool Madera=Piso.Contains(TEXT("Madera")) || Piso.Contains(TEXT("Tablon")) || Piso.Contains(TEXT("Wood"));
	const bool Metal=Piso.Contains(TEXT("Metal")) || Piso.Contains(TEXT("Casco")) || Piso.Contains(TEXT("Acero"))
		|| Piso.Contains(TEXT("MallaPozo")) || Piso.Contains(TEXT("MallaIndustria")) || Piso.Contains(TEXT("Rampa"))
		|| Piso.Contains(TEXT("Pasarela")) || Piso.Contains(TEXT("Rejilla")) || Piso.Contains(TEXT("Plataforma"));
	const bool Gruta=Piso.Contains(TEXT("Gruta")) || Piso.Contains(TEXT("Cueva")) || Piso.Contains(TEXT("Losa"));
	const bool Roca=Piso.Contains(TEXT("Roca")) || Piso.Contains(TEXT("Explanada")) || Piso.Contains(TEXT("Colonia"));
	const TCHAR* Material=Madera ? TEXT("Madera") : Metal ? TEXT("Metal") : Gruta ? TEXT("Gruta") :
		Zona==UKitFilo::EZona::Veta && APlanetaSaldo::De(C) ? TEXT("Metal") :
		Roca || Zona==UKitFilo::EZona::Veta ? TEXT("Roca") : Zona==UKitFilo::EZona::Sala ? TEXT("Madera") : TEXT("Metal");
	const TCHAR* Ritmo=bSprint ? TEXT("Sprint") : C->GetVelocity().Size2D()>VelCaminar+35 ? TEXT("Correr") : TEXT("Andar");
	const FVector Pie=C->GetActorLocation()-FVector(0,0,C->GetSimpleCollisionHalfHeight())+C->GetActorRightVector()*(++PasoActual%2 ? 14 : -14);
	AudioJE::Mundo(this,FString::Printf(TEXT("Pies_%s%s"),Ritmo,Material),Pie,.135f*Fuerza);
}
