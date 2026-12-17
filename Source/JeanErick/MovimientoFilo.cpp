#include "MovimientoFilo.h"

#include "EnhancedInputSubsystems.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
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
	Mapa = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/Filo/IMC_Filo.IMC_Filo"));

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

void UMovimientoFilo::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bMapaPuesto && Mapa)
	{
		if (UEnhancedInputLocalPlayerSubsystem* S = SubsistemaDe(Cast<APawn>(GetOwner())))
		{
			S->RemoveMappingContext(Mapa);
		}
	}
	if (CanalPaso) CanalPaso->DestroyComponent();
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
	if (!bMapaPuesto && Mapa)
	{
		if (UEnhancedInputLocalPlayerSubsystem* S = SubsistemaDe(C))
		{
			S->AddMappingContext(Mapa, 1);
			bMapaPuesto = true;
		}
	}

	// Distancia real y apoyo de la cápsula, independientes de los FPS.
	const float Rapidez = C->GetVelocity().Size2D();
	if (Mov->IsFalling()) Caida=FMath::Max(Caida,float(-C->GetVelocity().Z));
	else if (Mov->IsMovingOnGround())
	{
		// El paso suena cuando un pie de la animacion toca el piso (tambien en ataques, giros y frenadas); si la malla
		// no tiene pies, por distancia como antes. Caer de alto siempre suena.
		const bool bPieIzq = PieToca(C, 0, DeltaTime);
		const bool bPieDer = PieToca(C, 1, DeltaTime);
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
	if (CanalPaso && CanalPaso->IsPlaying() && OndaPaso && OndaPaso->GetAvailableAudioByteCount()==0)
		CanalPaso->Stop();
	if (USpringArmComponent* Brazo=BrazoCamara.Get(); Brazo && Brazo->bEnableCameraLag)
	{
		const FVector Delta = C->GetVelocity().GetSafeNormal2D()*FMath::Clamp((Rapidez-320.f)*.062f,0.f,30.f);
		const float Respuesta = FVector::DotProduct(Adelanto,Delta) <= 0. ? 12.f : 6.f;
		Adelanto = FMath::Lerp(Adelanto,Delta,1.f-FMath::Exp(-Respuesta*DeltaTime));
		TiempoApoyo = FMath::Min(1.f,TiempoApoyo+DeltaTime);
		const float T = TiempoApoyo * 23.f;
		Brazo->TargetOffset = Adelanto - FVector(0,0,ImpactoSuelo*T*FMath::Exp(1.f-T));
	}

	const bool bLibre = !(Bloqueado && Bloqueado());
	// Sprint mientras se mantiene Shift.
	const bool bTecla = bLibre && Pulsada(C, AccionSprint);
	if (!bTecla)
	{
		bSprintCortado = false;
	}
	bSprintPedido = bTecla && !bSprintCortado;
	bSprintTecla = bTecla;
	bCaminar = (bLibre && Pulsada(C, AccionCaminar)) || bPruebaCaminar;
	if (bPruebaSprint)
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
	const float VelObj = (bSprint ? VelSprint : (bCaminar ? VelCaminar : VelTrote)) * FactorVelocidad;
	if (VelMaxActual < 0.f || (!bSprint && !bTecla && VelMaxActual > VelObj))
	{
		VelMaxActual = VelObj;
	}
	else if (bSprint && VelObj > VelMaxActual)
	{
		const float T = FMath::Clamp((VelMaxActual - VelTrote) / FMath::Max(VelSprint - VelTrote, 1.f), 0.f, 1.f);
		VelMaxActual = FMath::Min(VelObj, VelMaxActual + SubidaSprint * (0.55f + 0.9f * T * (1.f - T) + 0.25f * T) * DeltaTime);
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
	Mov->MaxWalkSpeed = VelMaxActual * MultVel;
	Mov->JumpZVelocity = 780.f * MultSalto;
	// Suavizar el primer apoyo sin demorar un cambio de dirección.
	const float Apoyo = FMath::Clamp(float(Mov->Velocity.Size2D()) / 165.f, 0.f, 1.f);
	const float Oposicion = -FVector::DotProduct(Acc.GetSafeNormal2D(),Mov->Velocity.GetSafeNormal2D());
	const float Pivote = Mov->IsMovingOnGround() && !C->IsPlayingRootMotion()
		? FMath::SmoothStep(.12f,.92f,Oposicion)*FMath::SmoothStep(65.f,320.f,Rapidez) : 0.f;
	Mov->GroundFriction = 7.2f + Pivote * 4.f;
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
	const auto* Suelo=C->GetCharacterMovement()->CurrentFloor.HitResult.GetComponent();
	const auto* Mat=Suelo ? Suelo->GetMaterial(0):nullptr;
	const FString Piso=(Mat ? Mat->GetPathName() : FString()) + (Suelo ? Suelo->GetName() : FString());
	const bool Nave=Suelo && Suelo->GetOwner() && Suelo->GetOwner()->GetClass()->GetName().Contains(TEXT("NaveBase"));
	const bool Metal=Nave || Piso.Contains(TEXT("PisoNave")) || Piso.Contains(TEXT("Metal")) || Piso.Contains(TEXT("Casco"));
	const bool Madera=Piso.Contains(TEXT("Suelo")) || Piso.Contains(TEXT("Madera"));
	constexpr int32 Hz=24000;
	if (!CanalPaso)
	{
		OndaPaso=NewObject<USoundWaveProcedural>(this);
		OndaPaso->SetSampleRate(Hz);
		OndaPaso->NumChannels=1;
		OndaPaso->Duration=INDEFINITELY_LOOPING_DURATION;
		CanalPaso=NewObject<UAudioComponent>(C);
		CanalPaso->bAutoActivate=false;
		CanalPaso->bOverrideAttenuation=true;
		CanalPaso->AttenuationOverrides.bSpatialize=true;
		CanalPaso->AttenuationOverrides.AttenuationShapeExtents=FVector(480,0,0);
		CanalPaso->AttenuationOverrides.FalloffDistance=750.f;
		CanalPaso->SetSound(OndaPaso);
		CanalPaso->RegisterComponent();
	}
	CanalPaso->Stop();
	OndaPaso->ResetAudio();
	FRandomStream Azar(77 + (++PasoActual));
	const float HzBase=(Metal?182.f:(Madera?109.f:84.f))*Azar.FRandRange(.94f,1.06f);
	TArray<int16> Datos;
	Datos.Reserve(4320);
	float Ruido=0;
	for (int32 I=0;I<4320;++I)
	{
		const float T=float(I)/Hz;
		Ruido=FMath::Lerp(Ruido,Azar.FRandRange(-1.f,1.f),Metal?.7f:.37f);
		const float A=2*PI*HzBase*T;
		const float Sonido=(.52f*FMath::Sin(A)+Ruido)*FMath::Exp(-34*T)
			+ (Metal?.18f:.09f)*FMath::Sin(A*(Metal?5.7f:2.6f))*FMath::Exp(-25*T);
		Datos.Add(int16(8600*Sonido*Fuerza*FMath::Min(1.f,T*800)));
	}
	OndaPaso->QueueAudio(reinterpret_cast<const uint8*>(Datos.GetData()),Datos.Num()*sizeof(int16));
	CanalPaso->SetWorldLocation(C->GetActorLocation()-FVector(0,0,C->GetSimpleCollisionHalfHeight()) + C->GetActorRightVector()*(PasoActual%2?14:-14));
	CanalPaso->Play();
	if (PasoActual==1) UE_LOG(LogTemp,Display,TEXT("ORBITAL inicio de pasos sobre %s"),*Piso);
}
