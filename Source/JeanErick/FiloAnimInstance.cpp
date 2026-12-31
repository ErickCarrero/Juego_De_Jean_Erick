#include "FiloAnimInstance.h"
#include "PoseSearch/AnimNode_MotionMatching.h"

#include "CuerpoJE.h"
#include "MovimientoFilo.h"
#include "KitFilo.h"
#include "EquipoJE.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
	const FName EstQuieto(TEXT("Quieto"));
	const FName EstArrancarCorrer(TEXT("ArrancarCorrer"));
	const FName EstArrancarCaminar(TEXT("ArrancarCaminar"));
	const FName EstFrenar(TEXT("Frenar"));
	const FName EstGirarIzq(TEXT("GirarIzq"));
	const FName EstGirarDer(TEXT("GirarDer"));
	const FName EstGirar180Izq(TEXT("Girar180Izq"));
	const FName EstGirar180Der(TEXT("Girar180Der"));
	const FName EstSprint(TEXT("Sprint"));
	const FName MaquinaLocomocion(TEXT("Locomocion"));

	/** Interpola un angulo (grados) por el camino mas corto. */
	float AnguloHacia(float Actual, float Objetivo, float Dt, float Velocidad)
	{
		const float D = FMath::FindDeltaAngleDegrees(Actual, Objetivo);
		return FRotator::NormalizeAxis(Actual + D * FMath::Clamp(Dt * Velocidad, 0.f, 1.f));
	}
}

void UFiloAnimInstance::FDistanciaRaiz::Cargar(const TCHAR* Nombre)
{
	Dist.Reset();
	Largo = 0.f;
	const UAnimSequence* A = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Personajes/Filo/Anims/%s.%s"), Nombre, Nombre));
	if (!A)
	{
		return;
	}
	Largo = A->GetPlayLength();
	const int32 N = FMath::Max(2, FMath::CeilToInt(Largo / Paso) + 1);
	FVector Previa = A->ExtractRootTrackTransform(FAnimExtractContext(0.0), nullptr).GetTranslation();
	float Acumulada = 0.f;
	for (int32 i = 0; i < N; ++i)
	{
		const FVector P = A->ExtractRootTrackTransform(FAnimExtractContext(FMath::Min<double>(i * Paso, Largo)), nullptr).GetTranslation();
		Acumulada += FVector::Dist2D(P, Previa);
		Previa = P;
		Dist.Add(Acumulada);
	}
}

float UFiloAnimInstance::FDistanciaRaiz::En(float T) const
{
	if (!Dist.Num())
	{
		return 0.f;
	}
	const float I = FMath::Clamp(T / Paso, 0.f, float(Dist.Num() - 1));
	const int32 A = FMath::FloorToInt(I);
	const int32 B = FMath::Min(A + 1, Dist.Num() - 1);
	return FMath::Lerp(Dist[A], Dist[B], I - A);
}

float UFiloAnimInstance::FDistanciaRaiz::TiempoPara(float D) const
{
	if (!Dist.Num() || D <= Dist[0])
	{
		return 0.f;
	}
	for (int32 i = 1; i < Dist.Num(); ++i)
	{
		if (Dist[i] >= D)
		{
			const float Tramo = Dist[i] - Dist[i - 1];
			const float F = Tramo > KINDA_SMALL_NUMBER ? (D - Dist[i - 1]) / Tramo : 0.f;
			return FMath::Min((i - 1 + F) * Paso, Largo);
		}
	}
	return Largo;
}

void UFiloAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	bBusquedaActiva = !FParse::Param(FCommandLine::Get(),TEXT("FiloClasico"));
	UltimoClip = NAME_None;
	bYawListo = false;
	OffsetRaiz = 0.f;
	Estado = NAME_None;
	DistArrancarCorrer.Cargar(TEXT("Filo_ArrancarCorrer"));
	DistArrancarCaminar.Cargar(TEXT("Filo_ArrancarCaminar"));
	DistFrenar.Cargar(TEXT("Filo_FrenarCorrer"));
	if (const APawn* P = TryGetPawnOwner())
	{
		PosPrevia = P->GetActorLocation();
	}
}

void UFiloAnimInstance::NativeUpdateAnimation(float Dt)
{
	Super::NativeUpdateAnimation(Dt);
	ACharacter* C = Cast<ACharacter>(TryGetPawnOwner());
	UCharacterMovementComponent* Mov = C ? C->GetCharacterMovement() : nullptr;
	if (!Mov || Dt <= 0.f)
	{
		return;
	}
	const UMovimientoFilo* MF = C->FindComponentByClass<UMovimientoFilo>();
	static const bool bMedirBusqueda = FParse::Param(FCommandLine::Get(),TEXT("PruebaFilo")) ||
		FParse::Param(FCommandLine::Get(),TEXT("MedirBusqueda")) || FParse::Param(FCommandLine::Get(),TEXT("PruebaBusqueda"));
	if (bMedirBusqueda && bBusquedaActiva)
	{
		for (TFieldIterator<FStructProperty> It(GetClass());It;++It)
		{
			if (It->Struct != FAnimNode_MotionMatching::StaticStruct()) continue;
			const auto* Nodo=It->ContainerPtrToValuePtr<FAnimNode_MotionMatching>(this);
			if (auto* Clip=Nodo->GetAnimAsset(); Clip && Nodo->GetCachedBlendWeight()>.5f && Clip->GetFName()!=UltimoClip)
			{
				UltimoClip=Clip->GetFName();
				UE_LOG(LogTemp,Display,TEXT("FILO_MM t=%.2f clip=%s fase=%.3f vel=%.0f dir=%.0f"),
					GetWorld()->GetTimeSeconds(),*Clip->GetName(),Nodo->GetCurrentAssetTime(),Velocidad,Direccion);
			}
		}
	}

	// ---------------------------------------------------------------- estado actual de la maquina
	const int32 Maquina = GetStateMachineIndex(MaquinaLocomocion);
	const FName Ahora = Maquina != INDEX_NONE ? GetCurrentStateName(Maquina) : NAME_None;
	if (Ahora != Estado)
	{
		Estado = Ahora;
		TiempoEstado = 0.f;
	}
	else
	{
		TiempoEstado += Dt;
	}

	// ---------------------------------------------------------------- velocidad y direccion
	const FVector V = C->GetVelocity();
	const FRotator Rot = C->GetActorRotation();
	Velocidad = V.Size2D();
	const float ZAnterior=VelocidadVertical;
	VelocidadVertical = V.Z;
	if (Velocidad > 15.f)
	{
		const FVector L = Rot.UnrotateVector(FVector(V.X, V.Y, 0.f));
		const float Rumbo = FMath::RadiansToDegrees(FMath::Atan2(L.Y, L.X));
		// Al cruzar por velocidad cero, cambiar de zancada sin barrer las poses laterales.
		const bool bInversion = FMath::Abs(FMath::FindDeltaAngleDegrees(Direccion,Rumbo)) > 115.f;
		Direccion = bInversion || VelPrevia.SizeSquared2D()<225. ? Rumbo : AnguloHacia(Direccion,Rumbo,Dt,18.f);
	}
	bEnSuelo = !Mov->IsFalling();
	// El proxy simulado recibe velocidad, pero no el eje de entrada del dueño.
	const bool Proxy=C->GetLocalRole()==ROLE_SimulatedProxy;
	if(Proxy) bBusquedaActiva=false; // Blend space por velocidad, sin trayectoria predicha local.
	const FVector Acc = Proxy ? (Velocidad>18.f ? V.GetSafeNormal2D()*Mov->GetMaxAcceleration()*
		FMath::Clamp(Velocidad/FMath::Max(1.f,Mov->GetMaxSpeed()),.1f,1.f) : FVector::ZeroVector) : Mov->GetCurrentAcceleration();
	const bool bVeniaMoviendose = bQuiereMoverse;
	bQuiereMoverse = Acc.SizeSquared2D() > 1.f;
	float DirPedido = 0.f;
	if (bQuiereMoverse)
	{
		const FVector L = Rot.UnrotateVector(Acc);
		DirPedido = FMath::RadiansToDegrees(FMath::Atan2(L.Y, L.X));
	}
	const bool bPedidoAdelante = bQuiereMoverse && FMath::Abs(DirPedido) < 40.f;
	const float Analogo = Mov->GetMaxAcceleration() > 0.f ? FMath::Clamp(Acc.Size() / Mov->GetMaxAcceleration(), 0.f, 1.f) : 1.f;
	const float VelObjetivo = Mov->GetMaxSpeed() * Analogo;
	const bool bCaminando = VelObjetivo < 420.f;
	bSprint = Proxy ? Velocidad>705.f : MF && MF->EnSprint();
	const bool bMontaje = IsAnyMontagePlaying();
	// El grafo arranca de frente con un clip dedicado. De lado el blend space
	// arranca con ambas suelas bajas. Transferir el apoyo al pie interior.
	if (bEnSuelo && !bMontaje && !bVeniaMoviendose && bQuiereMoverse &&
		VelPrevia.SizeSquared2D()<40.f*40.f && FMath::Abs(DirPedido)>48.f && FMath::Abs(DirPedido)<135.f)
	{
		bPasoDerecho = DirPedido>0.f;
		PasoLateral = 0.f;
	}
	PasoLateral = !bEnSuelo || bMontaje ? 1.f : FMath::Min(1.f,PasoLateral+Dt/.24f);

	// ---------------------------------------------------------------- salto, doble salto y caida
	const int32 Saltos = !Proxy ? C->JumpCurrentCount : bEnSuelo ? 0 :
		(VelocidadVertical>100 && (SaltosPrevios==0 || ZAnterior<=0)) ? FMath::Min(2,SaltosPrevios+1) : SaltosPrevios;
	if (!bEnSuelo)
	{
		TiempoAire += Dt;
		VelZAire = FMath::Min(VelZAire, VelocidadVertical);
	}
	bool bSaltoNuevo = false;
	bool bDobleNuevo = false;
	if (Saltos > SaltosPrevios)
	{
		if (Saltos >= 2 && TiempoAire > 0.05f)
		{
			bDobleNuevo = true;
		}
		else
		{
			bSaltoNuevo = true;
		}
	}
	SaltosPrevios = Saltos;
	SaltoRestante = bSaltoNuevo ? 0.25f : SaltoRestante - Dt;
	DobleSaltoRestante = bDobleNuevo ? 0.2f : DobleSaltoRestante - Dt;
	const bool bCaidaFuerte = VelZAire < -550.f;

	bR_Saltar = !bEnSuelo && SaltoRestante > 0.f && VelocidadVertical > 0.f;
	bR_Caer = !bEnSuelo && SaltoRestante <= 0.f && DobleSaltoRestante <= 0.f && (TiempoAire > 0.15f || VelocidadVertical < -250.f);
	bR_SaltoBucle = TiempoEstado > 0.3f && VelocidadVertical > 0.f;
	bR_HaciaCaida = VelocidadVertical < -100.f;
	bR_DobleSalto = DobleSaltoRestante > 0.f;
	bR_DobleSaltoCaida = TiempoEstado > 0.5f;
	// No insertar un apoyo estático entre la caída y una zancada lanzada.
	// La compresión de pelvis conserva el peso del aterrizaje en carrera.
	const bool bRecibirEnMarcha = bBusquedaActiva && bQuiereMoverse && Velocidad > 320.f;
	bR_Aterrizar = bEnSuelo && bCaidaFuerte && !bRecibirEnMarcha;
	bR_AterrizarSuaveMover = bEnSuelo && (!bCaidaFuerte || bRecibirEnMarcha) && bQuiereMoverse;
	bR_AterrizarSuaveQuieto = bEnSuelo && !bCaidaFuerte && !bQuiereMoverse;
	// A velocidad de carrera la pose de aterrizaje estático arrastra ambos pies.
	bR_AterrizajeMover = bQuiereMoverse && TiempoEstado > FMath::Lerp(.06f,.026f,FMath::SmoothStep(260.f,600.f,Velocidad));
	bR_AterrizajeQuieto = TiempoEstado > 0.4f;
	if (bEnSuelo)
	{
		TiempoAire = 0.f;
		if (Estado != FName(TEXT("Aterrizar")))
		{
			VelZAire = 0.f;
		}
	}

	// ---------------------------------------------------------------- arrancar, moverse, frenar, sprint
	// Arrancar con distance matching: la animacion avanza lo mismo que avanza el personaje (no un tiempo fijo), asi
	// el pie de apoyo no patina aunque el personaje acelere distinto que la animacion.
	const FVector Pos = C->GetActorLocation();
	// Fisica de bufanda, cinta y pelo: al aparecer (la pose todavia no es la de la animacion) y en un salto de
	// posicion (teletransporte, Paso fantasma, reaparecer) se reinicia en la pose actual, si no sale volando.
	TiempoVivo += Dt;
	if (TiempoVivo < 0.6f || FVector::Dist(Pos, PosPrevia) > 150.f)
	{
		ResetDynamics(ETeleportType::ResetPhysics);
	}
	const float Avance = FVector::Dist2D(Pos, PosPrevia);
	PosPrevia = Pos;
	const bool bArrancando = Estado == EstArrancarCorrer || Estado == EstArrancarCaminar;
	if (bArrancando)
	{
		bArranqueCaminando = Estado == EstArrancarCaminar;
	}
	const FDistanciaRaiz& DistArranque = bArranqueCaminando ? DistArrancarCaminar : DistArrancarCorrer;
	// Sigue igual mientras la animacion de arrancar se mezcla con la siguiente (si no, patina en la mezcla).
	if (bArrancando || (TiempoArranque > 0.f && TiempoArranque < DistArranque.Largo && TiempoEstado < 0.3f))
	{
		if (bArrancando && TiempoEstado <= 0.f)
		{
			TiempoArranque = 0.f;
		}
		RitmoArranque = 1.f;
		if (DistArranque.Valida())
		{
			const float Destino = DistArranque.TiempoPara(DistArranque.En(TiempoArranque) + Avance);
			RitmoArranque = FMath::Clamp((Destino - TiempoArranque) / Dt, 0.6f, 1.8f);
		}
		TiempoArranque += RitmoArranque * Dt;
	}
	else
	{
		RitmoArranque = 1.f;
		TiempoArranque = 0.f;
	}
	bR_ArrancarCorrer = bEnSuelo && bPedidoAdelante && !bCaminando && Velocidad < 200.f;
	bR_ArrancarCaminar = bEnSuelo && bPedidoAdelante && bCaminando && Velocidad < 150.f;
	bR_QuietoMover = bEnSuelo && ((bQuiereMoverse && !bPedidoAdelante) || Velocidad > 220.f);
	const float LargoArranque = DistArranque.Largo > 0.f ? DistArranque.Largo : 0.4f;
	bR_ArranqueMover = TiempoArranque > LargoArranque - 0.12f || !bQuiereMoverse || (!bPedidoAdelante && TiempoEstado > 0.08f)
		|| (TiempoEstado > 0.15f && Velocidad > 0.95f * VelObjetivo);
	bR_MoverQuieto = !bQuiereMoverse && Velocidad < 40.f;
	// Solo al soltar trotando o en sprint: la animacion de frenar es de carrera (al caminar, 18 cm de frenada, el pie
	// de esa animacion patinaba ~50 cm); caminando se para con la mezcla normal hacia quieto.
	bR_Frenar = bEnSuelo && !bQuiereMoverse && Velocidad > 420.f && FMath::Abs(Direccion) < 50.f;
	bR_FrenarMover = bQuiereMoverse;
	// El sprint empieza desde el trote (las dos mezclas arrancan con el mismo trote) y no se sale hasta volver a
	// velocidad de trote: la mezcla del sprint baja sola de la zancada ninja al trote mientras frena.
	bR_Sprint = bSprint && bQuiereMoverse && Velocidad > 540.f;
	bR_SalirSprint = !bSprint && bQuiereMoverse;

	// Frenar con distance matching: con frenado parejo al personaje le faltan v^2/(2*frenado) cm para parar; se busca
	// el cuadro de la animacion al que le falta lo mismo. Sirve para cualquier velocidad y cualquier frenado.
	if (bEnSuelo && !bQuiereMoverse)
	{
		if (Velocidad > 5.f && DistFrenar.Valida())
		{
			const float Freno = FMath::Max(Mov->BrakingDecelerationWalking, 1.f);
			// CharacterMovement integra con la velocidad ya frenada.
			const float Paso = FMath::Min(Dt,Mov->MaxSimulationTimeStep);
			const float Falta = FMath::Max(0.f, FMath::Square(Velocidad)/(2.f*Freno) - .5f*Velocidad*Paso);
			TiempoFrenar = FMath::Max(TiempoFrenar, DistFrenar.TiempoPara(DistFrenar.Total() - Falta));
		}
		else
		{
			TiempoFrenar += Dt;
		}
	}
	else
	{
		TiempoFrenar = 0.f;
	}
	const float LargoFrenar = DistFrenar.Largo > 0.f ? DistFrenar.Largo : 0.6f;
	TiempoFrenar = FMath::Clamp(TiempoFrenar, 0.f, LargoFrenar);
	bR_FrenarQuieto = !bQuiereMoverse && Velocidad < 5.f && TiempoFrenar > LargoFrenar - 0.1f;
	// La animacion de frenar arranca con el pie derecho adelante (por apoyar) y el izquierdo atras: si cuando empieza a
	// frenar va adelante el izquierdo, se usa en espejo.
	if (Estado != EstFrenar)
	{
		const USkeletalMeshComponent* Malla = GetSkelMeshComponent();
		const FVector Frente = C->GetActorForwardVector();
		const float Izq = FVector::DotProduct(Malla->GetSocketLocation(TEXT("ball_l")) - Pos, Frente);
		const float Der = FVector::DotProduct(Malla->GetSocketLocation(TEXT("ball_r")) - Pos, Frente);
		bFrenarEspejo = Izq > Der;
	}

	// ---------------------------------------------------------------- giro en el sitio
	// Quieto, el personaje gira con la camara pero las piernas se quedan: el hueso root gira al reves
	// (OffsetRaiz) y el torso mira hacia la camara. Pasados 70 grados da dos pasos (GirarIzq/GirarDer).
	const float Yaw = Rot.Yaw;
	if (!bYawListo)
	{
		YawPrevio = Yaw;
		bYawListo = true;
	}
	const float DeltaYaw = FMath::FindDeltaAngleDegrees(YawPrevio, Yaw);
	YawPrevio = Yaw;
	const bool bMediaVuelta = Estado == EstGirar180Izq || Estado == EstGirar180Der;
	const bool bEnGiro = bMediaVuelta || Estado == EstGirarIzq || Estado == EstGirarDer;
	const bool bQuietoEnSitio = bEnSuelo && !bQuiereMoverse && Velocidad < 20.f && !bMontaje && (Estado == EstQuieto || bEnGiro);
	if (bQuietoEnSitio)
	{
		OffsetRaiz -= DeltaYaw;
		if (bEnGiro)
		{
			OffsetRaiz = FMath::FInterpTo(OffsetRaiz, 0.f, Dt, 5.f);
		}
	}
	else
	{
		OffsetRaiz = FMath::FInterpTo(OffsetRaiz, 0.f, Dt, bMontaje ? 18.f : 9.f);
	}
	OffsetRaiz = FMath::Clamp(OffsetRaiz, -178.f, 178.f);
	bR_GirarIzq = false;
	bR_GirarDer = false;
	bR_Girar180Izq = false;
	bR_Girar180Der = false;
	if (Estado == EstQuieto && bQuietoEnSitio && TiempoEstado > 0.1f)
	{
		// La animacion de giro empieza con el cuerpo girado 90 grados: el offset se corre lo mismo en este cuadro.
		// Mientras la camara sigue girando rapido se espera: puede terminar en media vuelta.
		const bool bSigueGirando = FMath::Abs(DeltaYaw) > 240.f * Dt;
		if (OffsetRaiz < -140.f)
		{
			OffsetRaiz += 180.f;
			bR_Girar180Der = true;
		}
		else if (OffsetRaiz > 140.f)
		{
			OffsetRaiz -= 180.f;
			bR_Girar180Izq = true;
		}
		else if (OffsetRaiz < -70.f && !bSigueGirando)
		{
			OffsetRaiz += 90.f;
			bR_GirarDer = true;
		}
		else if (OffsetRaiz > 70.f && !bSigueGirando)
		{
			OffsetRaiz -= 90.f;
			bR_GirarIzq = true;
		}
	}
	// 16 cuadros el de 90 y 22 el de 180, menos la mezcla de salida.
	bR_GiroQuieto = TiempoEstado > (bMediaVuelta ? .58f : .38f);
	bR_GiroMover = bQuiereMoverse;

	// ---------------------------------------------------------------- inclinacion (curvas, arranques y frenadas)
	const FVector VelPlano(V.X, V.Y, 0.f);
	const FVector Acel = (VelPlano - VelPrevia) / Dt;
	VelPrevia = VelPlano;
	AcelSuave = Avance > 150.f ? FVector::ZeroVector :
		FMath::Lerp(AcelSuave,Acel.GetClampedToMaxSize(5400.f),1.f-FMath::Exp(-10.f*Dt));
	const FVector AcelLocal = Rot.UnrotateVector(AcelSuave);
	const float Factor = bEnSuelo ? FMath::Clamp(Velocidad / 600.f, 0.f, 1.3f) : 0.f;
	const bool bAnimConInclinacion = Estado == EstFrenar || Estado == EstArrancarCorrer || Estado == EstArrancarCaminar;
	const float LadoObj = FMath::Clamp(AcelLocal.Y / 2400.f * 11.f, -13.f, 13.f) * Factor;
	// En sprint la inclinacion por acelerar va al torso (InclinacionSprint), no a todo el cuerpo.
	const float FrenteObj = FMath::Clamp(AcelLocal.X / 2400.f * 6.f, -6.f, 6.f) * Factor * (bAnimConInclinacion ? 0.25f : 1.f)
		* (1.f - IntensidadSprint);
	const float IntensidadObj = bSprint ? FMath::SmoothStep(540.f, 800.f, Velocidad) : 0.f;
	IntensidadSprint = FMath::Lerp(IntensidadSprint, IntensidadObj, 1.f-FMath::Exp(-(bSprint ? 11.f : 19.f)*Dt));
	const bool bEnEstadoSprint = Estado == EstSprint;
	const float InclSprintObj = bEnEstadoSprint ? FMath::Clamp(AcelLocal.X / 600.f * 4.f, -4.f, 5.f) * FMath::Max(IntensidadSprint, 0.3f) : 0.f;
	InclinacionSprint = FMath::FInterpTo(InclinacionSprint, InclSprintObj, Dt, 5.f);
	PesoBrazoSprint = 0.9f * (1.f - FMath::SmoothStep(0.f, 0.7f, IntensidadSprint));
	InclinaLado = FMath::FInterpTo(InclinaLado, LadoObj, Dt, 8.f);
	InclinaFrente = FMath::FInterpTo(InclinaFrente, FrenteObj, Dt, 8.f);
	// Espacio de la malla: +Y adelante, +X izquierda, +Z arriba.
	const FQuat QGiro(FVector::UpVector, FMath::DegreesToRadians(OffsetRaiz));
	const FQuat QLado(FVector(0.f, 1.f, 0.f), FMath::DegreesToRadians(-InclinaLado));
	const FQuat QFrente(FVector(1.f, 0.f, 0.f), FMath::DegreesToRadians(-InclinaFrente));
	GiroRaiz = (QGiro * QLado * QFrente).Rotator();
	// Se aplica en dos huesos de la columna: cada uno lleva la mitad de la inclinacion del sprint.
	GiroTorso = (FQuat(FVector::UpVector, FMath::DegreesToRadians(-OffsetRaiz * 0.3f))
		* FQuat(FVector(1.f, 0.f, 0.f), FMath::DegreesToRadians(-InclinacionSprint * 0.5f))).Rotator();

	// ---------------------------------------------------------------- capa de ataques
	// Moviendose o en el aire, los ataques solo usan el torso; quieto (o con un ataque con root motion) todo el cuerpo.
	bRaizMontaje = RootMotionMode == ERootMotionMode::RootMotionFromMontagesOnly && GetRootMotionMontageInstance() != nullptr;
	const UKitFilo* Kit = C->FindComponentByClass<UKitFilo>();
	// Con la hoja fuera Filo corre rápido con la espada atrás. La postura ninja entera es solo con la katana guardada.
	const auto* EquipoNinja = Kit && Kit->EsFilo() ? C->FindComponentByClass<UComponenteEquipoJE>() : nullptr;
	const bool bNinja = EquipoNinja && EquipoNinja->EstaEnvainada() && !Kit->Trabajo.bPlato;
	PesoNinja = FMath::Lerp(PesoNinja, bNinja ? 1.f : 0.f, 1.f-FMath::Exp(-9.f*Dt));
	const bool bFilo = Kit && Kit->EsFilo();
	// Filo corre con sus dos carreras completas (ninja o katana en la mano). Archer conserva la busqueda.
	bBusquedaSprint = bBusquedaActiva && !bFilo;
	PesoDosManos = bFilo ? 1.f : 0.f;
	const float Alerta = Kit && Kit->EnArmas() && bEnSuelo ? 1.f : 0.f;
	// La postura ninja ocupa todo el cuerpo: las capas de torso se retiran mientras dura. Archer conserva las suyas.
	const float SinNinja = 1.f-(bFilo && !Kit->Trabajo.bPlato && !Kit->ManosOcupadas() ? 1.f : PesoNinja)*FMath::SmoothStep(.1f,.8f,IntensidadSprint);
	const float Carrera = FMath::SmoothStep(190.f, 730.f, Velocidad);
	const float Tasa = Alerta > 0.f ? 17.f : 10.f;
	PesoEnArmas = FMath::Lerp(PesoEnArmas, Alerta*(1.f-.78f*Carrera)*SinNinja,1.f-FMath::Exp(-Tasa*Dt));
	const float Plantado = (bQuiereMoverse || !bEnSuelo || (bFilo && bEnGiro)) ? 0.f : 1.f-FMath::SmoothStep(10.f,85.f,Velocidad);
	PesoBaseCombate = FMath::Lerp(PesoBaseCombate,Alerta*Plantado,1.f-FMath::Exp(-(Plantado>0.f?12.f:28.f)*Dt));
	const float Vaina = Kit ? Kit->GestoVaina() : 0.f;
	// Base del torso antes de los slots. Los montajes entran y salen sobre
	// la carrera sin obligar al brazo a pasar por la pose desarmada.
	const auto* Equipo=Kit && Kit->EsFilo() && Kit->EnArmas() ? C->FindComponentByClass<UComponenteEquipoJE>() : nullptr;
	const bool PuedeLlevar=Equipo && !Equipo->EstaEnvainada() && !Kit->bEmpujaCarga && !Kit->ManosOcupadas()
		&& !Kit->EnGuardia() && !Kit->EnCirculo();
	const float Frente=FVector::DotProduct(V.GetSafeNormal2D(),C->GetActorForwardVector());
	const float Meta=PuedeLlevar && Mov->IsMovingOnGround() ? FMath::SmoothStep(260.f,540.f,Velocidad)
		*FMath::SmoothStep(.05f,.65f,Frente)*(1.f-Vaina)*SinNinja : 0.f;
	CarreraKatana=Equipo ? FMath::Lerp(CarreraKatana,Meta,1.f-FMath::Exp(-19.f*Dt)) : 0.f;
	PesoVaina = FMath::Lerp(PesoVaina,Vaina,1.f-FMath::Exp(-32.f*Dt));
	// En carrera sin katana alinear hasta la última falange, sin tocar el agarre al atacar.
	const bool bOcupadas = bMontaje || (Kit && Kit->EnArmas());
	const float Libre = bEnSuelo ? FMath::SmoothStep(340.f,735.f,Velocidad)*(1.f-PesoVaina) : 0.f;
	ManosLibres = bOcupadas ? 0.f : FMath::Lerp(ManosLibres,Libre,1.f-FMath::Exp(-18.f*Dt));
	// Al soltar el control durante un corte, terminar de frenar antes de plantar los pies.
	const bool bEnteroGiro = Kit && (Kit->CuerpoEnteroGiro() || Kit->CuerpoEnteroBrasa());
	const float PesoObj = bRaizMontaje || bEnteroGiro ? 0.f : (bQuiereMoverse || !bEnSuelo ? 1.f : FMath::SmoothStep(25.f,125.f,Velocidad));
	// Liberar las piernas antes del primer contacto al arrancar durante un corte.
	const bool bCorteMovil=bMontaje && !bRaizMontaje && Kit && Kit->EsFilo();
	const float Respuesta=bEnteroGiro ? 45.f : PesoObj>PesoSoloTorso ? (bCorteMovil ? 32.f : 17.f) : (bCorteMovil ? 14.f : 10.f);
	PesoSoloTorso=FMath::Lerp(PesoSoloTorso,PesoObj,1.f-FMath::Exp(-Respuesta*Dt));

	// ---------------------------------------------------------------- Foot IK
	// Se mide el piso debajo de cada pie: si un pie queda mas abajo (escalon, rampa) baja la cadera y la pierna
	// se estira; si queda mas arriba, la pierna se dobla. En el aire se apaga.
	USkeletalMeshComponent* Malla = GetSkelMeshComponent();
	UWorld* Mundo = GetWorld();
	if (Malla && Mundo)
	{
		const float BaseZ = Malla->GetComponentLocation().Z;
		// En una rampa el pie apoyado cruza alturas muy deprisa respecto al cuerpo. La pendiente se sigue sin retraso y solo se
		// suaviza lo que se aparta de ella (escalones, piedras).
		const FHitResult& Bajo = C->GetCharacterMovement()->CurrentFloor.HitResult;
		const FVector NormalMeta = FCuerpoJE::Encendida() && bEnSuelo && C->GetCharacterMovement()->CurrentFloor.IsWalkableFloor() ? FVector(Bajo.ImpactNormal) : FVector::UpVector;
		NormalCuerpo = FMath::Lerp(NormalCuerpo, NormalMeta, 1.f-FMath::Exp(-20.f*Dt)).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		const FVector Centro = Malla->GetComponentLocation();
		auto Medir = [&](FName Hueso, float& Z, float& Resto, FVector& Normal)
		{
			const FVector P = Malla->GetSocketLocation(Hueso);
			float Obj = 0.f;
			Normal = FVector::UpVector;
			FHitResult Golpe;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(PiesFilo), false, C);
			// Apoyar en superficies transitables. Evitar que el pie suba a un objeto suelto.
			if (bEnSuelo && Mundo->LineTraceSingleByChannel(Golpe, FVector(P.X, P.Y, BaseZ + 45.f), FVector(P.X, P.Y, BaseZ - 60.f), ECC_Pawn, Q)
				&& C->GetCharacterMovement()->IsWalkable(Golpe) && Golpe.GetComponent()
				&& Golpe.GetComponent()->CanCharacterStepUp(C))
			{
				// Limitar el alcance de la pierna al borde de un desnivel.
				const float Altura = float(Golpe.ImpactPoint.Z - BaseZ);
				Normal = Golpe.ImpactNormal;
				Obj = FMath::Abs(Altura) < .65f ? 0.f : FMath::Clamp(Altura, -26.f, 29.f);
			}
			const float Plano = NormalCuerpo.Z > .5f && NormalCuerpo.Z < .999f && bEnSuelo ?
				FMath::Clamp(float(-(NormalCuerpo.X*(P.X-Centro.X) + NormalCuerpo.Y*(P.Y-Centro.Y))/NormalCuerpo.Z), -26.f, 29.f) : 0.f;
			Obj -= Plano;
			Resto = FMath::Lerp(Resto,Obj,1.f-FMath::Exp(-(Obj>Resto ? 27.f : 16.f)*Dt));
			Z = Plano + Resto;
		};
		PuntoPie[0] = Malla->GetSocketLocation(TEXT("foot_l"));
		PuntoPie[1] = Malla->GetSocketLocation(TEXT("foot_r"));
		Medir(TEXT("foot_l"), IzqZ, RestoPie[0], NormalPie[0]);
		Medir(TEXT("foot_r"), DerZ, RestoPie[1], NormalPie[1]);
		// Cuanto falta para tocar el suelo: las piernas se preparan justo antes.
		TiempoSuelo = 1.f;
		const bool bCuerpo = FCuerpoJE::Encendida();
		if (bCuerpo && !bEnSuelo && VelocidadVertical < -120.f)
		{
			FHitResult Suelo;
			const float Alcance = FMath::Min(520.f, -VelocidadVertical * .26f + 20.f);
			const FVector Desde = C->GetActorLocation() - FVector(0.f, 0.f, C->GetSimpleCollisionHalfHeight() - 10.f);
			if (Mundo->LineTraceSingleByChannel(Suelo, Desde, Desde - FVector(0.f, 0.f, Alcance), ECC_Pawn, FCollisionQueryParams(SCENE_QUERY_STAT(LlegadaCuerpo), false, C)))
			{
				TiempoSuelo = FMath::Max(0.f, float(Suelo.Distance) - 10.f) / -VelocidadVertical;
			}
		}
		const float Compresion = bEnSuelo && !bMontaje ? FMath::SmoothStep(430.f,1250.f,-VelPreviaZ) : 0.f;
		Amortiguacion = FMath::Max(Compresion,Amortiguacion*FMath::Exp(-13.f*Dt));
		VelPreviaZ = VelocidadVertical;
		PelvisZ = FMath::Lerp(PelvisZ, FMath::Max(-17.f,FMath::Min3(IzqZ, DerZ, 0.f)), 1.f-FMath::Exp(-16.f*Dt));
		// Dos apoyos sucesivos. El pie de arrastre se despega al transferir el peso.
		const float Primero = PasoLateral<.41f ? FMath::Sin(PI*PasoLateral/.41f)*6.f : 0.f;
		const float Segundo = PasoLateral>.41f && PasoLateral<1.f ?
			FMath::Sin(PI*(PasoLateral-.41f)/.59f)*9.f : 0.f;
		PieIzqIK = FVector(0.f, 0.f, IzqZ + (bPasoDerecho ? Segundo : Primero));
		PieDerIK = FVector(0.f, 0.f, DerZ + (bPasoDerecho ? Primero : Segundo));
		// En los cortes la cadera baja y avanza con la hoja: las piernas cargan el golpe en vez de quedar rigidas.
		// Sale de la velocidad de la mano, asi coincide con el barrido a cualquier ritmo de ataque.
		const FVector ManoArma = Malla->GetSocketTransform(TEXT("hand_r"),RTS_Component).GetLocation();
		const float VelMano = FMath::Min(3000.f,float(FVector::Dist(ManoArma,ManoPrevia))/Dt);
		ManoPrevia = ManoArma;
		const UAnimMontage* Golpe = GetCurrentActiveMontage();
		const bool bCorte = bEnSuelo && Golpe && Kit && Kit->EnArmas() && (Kit->EsFilo() || Golpe->GetName().Contains(TEXT("Daga")));
		// Los clips de Arte/Katana ya traen la cadera baja en el contacto.
		const float MetaGolpe = bCorte && !bRaizMontaje ? FMath::SmoothStep(260.f,1050.f,VelMano)*(1.f-.5f*FMath::SmoothStep(60.f,300.f,Velocidad)) : 0.f;
		PesoGolpe = FMath::Lerp(PesoGolpe,MetaGolpe,1.f-FMath::Exp(-(MetaGolpe>PesoGolpe ? 24.f : 5.5f)*Dt));
		// El hundimiento al caer lo pone FCuerpoJE segun el impacto.
		PelvisIK = FVector(0.f, 8.f*PesoGolpe, PelvisZ - (bCuerpo ? 0.f : 5.f)*Amortiguacion - 10.f*PesoGolpe);
		// Los desniveles se miden en el mundo y el grafo los suma en el espacio de la malla (la de Giro va a escala).
		if (const float Talla = Malla->GetRelativeScale3D().Z; Talla > .1f && Talla != 1.f)
		{
			PieIzqIK.Z = float(PieIzqIK.Z)/Talla;
			PieDerIK.Z = float(PieDerIK.Z)/Talla;
			PelvisIK /= Talla;
		}
	}
	AlfaPiesIK = FMath::Lerp(AlfaPiesIK, bEnSuelo ? 1.f : 0.f, 1.f-FMath::Exp(-(bEnSuelo ? (FCuerpoJE::Encendida() ? 40.f : 22.f) : 15.f)*Dt));
	const FName Activo = GetCurrentActiveMontage() ? GetCurrentActiveMontage()->GetFName() : NAME_None;
	bBloquearPies = bEnSuelo && (!bRaizMontaje || Activo==TEXT("AM_Filo_Fuerte") || Activo==TEXT("AM_Katana_Combo") || Activo==TEXT("AM_Filo_Herida"));
	bAjustarApoyos = bQuietoEnSitio && !bEnGiro && TiempoEstado>.03f && FMath::Abs(DeltaYaw)<1.f;
}
