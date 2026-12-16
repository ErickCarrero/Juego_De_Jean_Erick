#include "ComponenteCombateJE.h"
#include "SubsistemaCombateJE.h"
#include "AtributosJE.h"
#include "DanoJE.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraShakeBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "Misc/PackageName.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

UComponenteCombateJE::UComponenteCombateJE()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

ACharacter* UComponenteCombateJE::Personaje() const
{
	return Cast<ACharacter>(GetOwner());
}

UAnimInstance* UComponenteCombateJE::Animacion() const
{
	const ACharacter* C = Personaje();
	return C && C->GetMesh() ? C->GetMesh()->GetAnimInstance() : nullptr;
}

const TArray<FPasoAtaqueJE>* UComponenteCombateJE::Lista(ESerieAtaqueJE S) const
{
	if (!Arma)
	{
		return nullptr;
	}
	switch (S)
	{
	case ESerieAtaqueJE::Ligero: return &Arma->ComboLigero;
	case ESerieAtaqueJE::Pesado: return &Arma->ComboPesado;
	case ESerieAtaqueJE::Aereo:  return &Arma->AtaqueAereo;
	default:                     return &Arma->AtaqueAtras;
	}
}

const FPasoAtaqueJE* UComponenteCombateJE::PasoEnCurso() const
{
	const TArray<FPasoAtaqueJE>* L = Lista(Serie);
	return L && L->IsValidIndex(Indice) ? &(*L)[Indice] : nullptr;
}

float UComponenteCombateJE::Carga() const
{
	const FPasoAtaqueJE* P = PasoEnCurso();
	if (!P || P->CargaMaxima <= 0.f)
	{
		return 0.f;
	}
	return bCargando ? FMath::Clamp(CargaT / P->CargaMaxima, 0.f, 1.f) : CargaUsada;
}

namespace
{
	bool RegistrarPrueba()
	{
		static const bool bSi = FParse::Param(FCommandLine::Get(), TEXT("PruebaFilo")) || FParse::Param(FCommandLine::Get(), TEXT("PruebaCombate")) || FParse::Param(FCommandLine::Get(), TEXT("PruebaPicada"));
		return bSi;
	}
}

float UComponenteCombateJE::Ritmo() const
{
	const FPasoAtaqueJE* P = PasoEnCurso();
	float R = (P ? P->Velocidad : 1.f) * (Arma ? Arma->VelocidadAtaque : 1.f);
	if (const UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner()))
	{
		if (ASC->GetSet<UAtributosJE>())
		{
			R *= ASC->GetNumericAttribute(UAtributosJE::GetVelocidadAtaqueAttribute());
		}
	}
	return FMath::Max(0.1f, R);
}

void UComponenteCombateJE::AplicarRitmo()
{
	UAnimInstance* Anim = Animacion();
	if (Anim && MontajeEnCurso && Anim->Montage_IsPlaying(MontajeEnCurso))
	{
		const bool bDetenido = Pausa > 0.f || bCargando || bEsperandoPiso;
		Anim->Montage_SetPlayRate(MontajeEnCurso, bDetenido ? 0.f : RitmoBase);
	}
}

void UComponenteCombateJE::SoltarMontaje()
{
	UAnimInstance* Anim = Animacion();
	if (Anim && MontajeEnCurso && Anim->Montage_IsPlaying(MontajeEnCurso) && Anim->Montage_GetPlayRate(MontajeEnCurso) <= KINDA_SMALL_NUMBER)
	{
		Anim->Montage_Stop(0.2f, MontajeEnCurso);
	}
}

// =====================================================================
// Controles
// =====================================================================

void UComponenteCombateJE::PedirLigero()
{
	ACharacter* C = Personaje();
	if (!Arma || !C || Arma->ComboLigero.Num() == 0)
	{
		return;
	}
	if (Atacando() && !bCancelable)
	{
		Buffer = EBuffer::Ligero;
		BufferRestante = TiempoBuffer;
		return;
	}
	const bool bAire = C->GetCharacterMovement() && C->GetCharacterMovement()->IsFalling();
	if (bAire && Arma->AtaqueAereo.Num() > 0)
	{
		if (!(Atacando() && Serie == ESerieAtaqueJE::Aereo))
		{
			Empezar(ESerieAtaqueJE::Aereo, 0);
		}
		return;
	}
	const int32 N = Arma->ComboLigero.Num();
	int32 Sig = 0;
	if (Atacando() && Serie == ESerieAtaqueJE::Ligero)
	{
		Sig = (Indice + 1) % N;
	}
	else if (!Atacando() && VentanaCombo > 0.f && UltimoLigero >= 0)
	{
		Sig = (UltimoLigero + 1) % N;
	}
	// Abriendo combo con el control hacia atras: corte en retirada.
	if (Sig == 0 && !bAire && Arma->AtaqueAtras.Num() > 0 && DireccionPedida && C->GetController())
	{
		const FVector D = DireccionPedida().GetSafeNormal2D();
		const FVector Vista = FRotator(0.f, C->GetController()->GetControlRotation().Yaw, 0.f).Vector();
		if (!D.IsNearlyZero() && FVector::DotProduct(D, Vista) < -0.6f)
		{
			Empezar(ESerieAtaqueJE::Atras, 0);
			return;
		}
	}
	Empezar(ESerieAtaqueJE::Ligero, Sig);
}

void UComponenteCombateJE::PedirPesado()
{
	ACharacter* C = Personaje();
	if (!Arma || !C || Arma->ComboPesado.Num() == 0)
	{
		return;
	}
	if (Atacando() && !bCancelable)
	{
		Buffer = EBuffer::Pesado;
		BufferRestante = TiempoBuffer;
		return;
	}
	if (C->GetCharacterMovement() && C->GetCharacterMovement()->IsFalling())
	{
		return;
	}
	Empezar(ESerieAtaqueJE::Pesado, 0);
}

void UComponenteCombateJE::ContinuarCombo(int32 Paso)
{
	if (Arma && !Atacando() && Arma->ComboLigero.IsValidIndex(Paso))
	{
		UltimoLigero = Paso;
		VentanaCombo = Arma->VentanaCombo;
	}
}

bool UComponenteCombateJE::PuedeCancelarCon(EAccionJE Accion) const
{
	switch (FaseActual)
	{
	case EFaseAtaqueJE::Libre:
		return true;
	case EFaseAtaqueJE::Golpe:
		return false;
	default:
		break;
	}
	if (bCancelable && !bCargando)
	{
		return true;
	}
	return Accion == EAccionJE::Esquivar;
}

void UComponenteCombateJE::Interrumpir()
{
	if (!Atacando())
	{
		return;
	}
	SoltarMontaje();
	FaseActual = EFaseAtaqueJE::Libre;
	VentanaCombo = 0.f;
	UltimoLigero = -1;
	Buffer = EBuffer::Nada;
	bCargando = false;
	bEsperandoPiso = false;
	MontajeEnCurso = nullptr;
}

bool UComponenteCombateJE::Empezar(ESerieAtaqueJE S, int32 i)
{
	const TArray<FPasoAtaqueJE>* L = Lista(S);
	ACharacter* C = Personaje();
	if (!L || !L->IsValidIndex(i) || !C)
	{
		return false;
	}
	const FPasoAtaqueJE& P = (*L)[i];
	if (RegistrarPrueba())
	{
		UE_LOG(LogTemp, Display, TEXT("COMBATE_INICIO serie=%d paso=%d t=%.2f (cortando serie=%d fase=%d)"), (int32)S, i, GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f,
			(int32)Serie, (int32)FaseActual);
	}
	if (AntesDeAtacar)
	{
		AntesDeAtacar(P, S);
	}
	Serie = S;
	Indice = i;
	T = 0.f;
	TiempoReal = 0.f;
	FaseActual = EFaseAtaqueJE::Anticipacion;
	bCancelable = false;
	bEfectoHecho = false;
	bAvanceHecho = false;
	bGolpeAbierto = false;
	Golpeados.Reset();
	Buffer = EBuffer::Nada;
	VentanaCombo = 0.f;
	bCargando = false;
	bCargaLista = false;
	CargaT = 0.f;
	CargaUsada = 0.f;
	bEsperandoPiso = false;
	EsperaPiso = 0.f;
	if (S == ESerieAtaqueJE::Ligero)
	{
		UltimoLigero = i;
	}
	RitmoBase = Ritmo();

	MontajeEnCurso = nullptr;
	if (UAnimInstance* Anim = Animacion())
	{
		if (P.Montaje && Anim->Montage_Play(P.Montaje, RitmoBase) > 0.f)
		{
			MontajeEnCurso = P.Montaje;
			if (!P.Seccion.IsNone())
			{
				Anim->Montage_JumpToSection(P.Seccion, P.Montaje);
			}
		}
	}
	const FVector Fwd = C->GetActorForwardVector();
	if (P.Retroceso > 0.f)
	{
		C->LaunchCharacter(-Fwd * P.Retroceso + FVector(0.f, 0.f, 180.f), true, true);
	}
	if (S == ESerieAtaqueJE::Aereo)
	{
		// Picada: cae rapido hacia donde mira.
		C->LaunchCharacter(Fwd * 300.f + FVector(0.f, 0.f, -1600.f), true, true);
	}
	return true;
}

void UComponenteCombateJE::Terminar(bool bSoltar)
{
	const bool bEraLigero = Serie == ESerieAtaqueJE::Ligero;
	const FPasoAtaqueJE* P = PasoEnCurso();
	UAnimInstance* Anim = Animacion();
	// En las pruebas automaticas queda registrado cuanto dura cada ataque en tiempo real.
	if (RegistrarPrueba())
	{
		UE_LOG(LogTemp, Display, TEXT("COMBATE_FIN serie=%d paso=%d real=%.2fs anim=%.2fs ritmo=%.2f %s"), (int32)Serie, Indice, TiempoReal, T, RitmoBase,
			P && P->SalidaMovimiento >= 0.f && T < P->Duracion ? TEXT("salida_movimiento") : TEXT("completo"));
	}
	if (bSoltar && P && Anim && MontajeEnCurso && Anim->Montage_IsPlaying(MontajeEnCurso))
	{
		// La cola de la animacion (volver a la guardia) ya no hace falta: mezcla hacia la locomocion.
		Anim->Montage_Stop(P->MezclaSalida, MontajeEnCurso);
	}
	SoltarMontaje();
	FaseActual = EFaseAtaqueJE::Libre;
	MontajeEnCurso = nullptr;
	bCargando = false;
	bEsperandoPiso = false;
	VentanaCombo = bEraLigero && Arma ? Arma->VentanaCombo : 0.f;
	if (!bEraLigero)
	{
		UltimoLigero = -1;
	}
}

// =====================================================================
// Tick
// =====================================================================

void UComponenteCombateJE::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	TickPausa(DeltaTime);
	TickCamara(DeltaTime);

	// Aceptar una entrada vigente al inicio del cuadro aunque este cruce el final de la ventana.
	const bool Vigente = BufferRestante > 0.f;
	BufferRestante -= DeltaTime;
	if (!Vigente)
	{
		Buffer = EBuffer::Nada;
	}
	auto UsarBuffer = [this]()
	{
		const EBuffer B = Buffer;
		Buffer = EBuffer::Nada;
		if (B == EBuffer::Ligero)
		{
			PedirLigero();
		}
		else if (B == EBuffer::Pesado)
		{
			PedirPesado();
		}
	};

	if (!Atacando())
	{
		VentanaCombo = FMath::Max(0.f, VentanaCombo - DeltaTime);
		if (Buffer != EBuffer::Nada)
		{
			UsarBuffer();
		}
		return;
	}
	const FPasoAtaqueJE* P = PasoEnCurso();
	ACharacter* C = Personaje();
	if (!P || !C)
	{
		Terminar();
		return;
	}

	// Seguro: ningun ataque dura mas que su animacion + la carga + la espera de la picada + un margen.
	TiempoReal += DeltaTime;
	if (TiempoReal > P->Duracion / FMath::Max(RitmoBase, 0.1f) + P->CargaMaxima + EsperaPisoMaxima + 1.f)
	{
		if (RegistrarPrueba())
		{
			UE_LOG(LogTemp, Warning, TEXT("COMBATE_SEGURO serie=%d paso=%d real=%.2fs: el ataque se corto por tiempo"), (int32)Serie, Indice, TiempoReal);
		}
		Interrumpir();
		return;
	}

	float Avanza = (Pausa > 0.f || bCargando || bEsperandoPiso) ? 0.f : DeltaTime * RitmoBase;

	// Carga del pesado: se queda en la pose de anticipacion mientras se mantiene el boton.
	if (Serie == ESerieAtaqueJE::Pesado && P->CargaInicio >= 0.f && !bCargando && CargaT <= 0.f && T + Avanza >= P->CargaInicio && bPesadoMantenido)
	{
		T = P->CargaInicio;
		Avanza = 0.f;
		bCargando = true;
		CargaT = KINDA_SMALL_NUMBER;
		AplicarRitmo();
	}
	if (bCargando)
	{
		CargaT += DeltaTime;
		if (!bCargaLista && CargaT >= P->CargaMaxima)
		{
			bCargaLista = true;
			Sonar(Arma->Sonidos.CargaLista, C->GetActorLocation());
			if (AlCargaLista)
			{
				AlCargaLista();
			}
		}
		// Se suelta al soltar el boton, o sola un rato despues de la carga completa.
		if (!bPesadoMantenido || CargaT >= P->CargaMaxima + 0.35f)
		{
			CargaUsada = FMath::Clamp(CargaT / FMath::Max(P->CargaMaxima, 0.01f), 0.f, 1.f);
			bCargando = false;
			AplicarRitmo();
		}
	}

	// Picada: en el momento del golpe, si sigue en el aire, espera en pose hasta tocar el piso.
	// Si cae encima de un monstruo (o algo la frena sin dejarla "parada"), golpea ahi mismo: antes seguia
	// empujando hacia abajo contra el monstruo y quedaba trabada en la pose sin poder hacer nada.
	// (Ojo: mientras espera NO abre el golpe. Antes el golpe se abria en el aire, la espera ya no se revisaba
	// nunca mas y el ataque quedaba congelado en el piso sin poder esquivar ni atacar.)
	if (Serie == ESerieAtaqueJE::Aereo && (bEsperandoPiso || (!bGolpeAbierto && T + Avanza >= P->InicioGolpe)))
	{
		const bool bCayendo = C->GetCharacterMovement() && C->GetCharacterMovement()->IsFalling();
		const bool bApoyada = bEsperandoPiso && PicadaApoyada(C, DeltaTime);
		if (bCayendo && !bApoyada && EsperaPiso < EsperaPisoMaxima)
		{
			if (!bEsperandoPiso)
			{
				bEsperandoPiso = true;
				T = P->InicioGolpe;
				AlturaEspera = C->GetActorLocation().Z;
				Frenado = 0.f;
				ApoyoPicada.Reset();
				AplicarRitmo();
			}
			Avanza = 0.f;
			EsperaPiso += DeltaTime;
			// La picada se compromete: saltar (o el doble salto) no la frena, sigue bajando y acelera,
			// asi desde un salto alto (resortes) llega igual de rapido al piso.
			C->StopJumping();
			UCharacterMovementComponent* Mov = C->GetCharacterMovement();
			const float Bajada = FMath::Max(-6000.f, -2000.f - 6000.f * EsperaPiso);
			if (Mov->Velocity.Z > Bajada)
			{
				Mov->Velocity.Z = Bajada;
			}
			// En pose, justo antes del golpe: todavia no corta a nadie.
			FaseActual = EFaseAtaqueJE::Anticipacion;
			bCancelable = false;
			return;
		}
		else if (bEsperandoPiso)
		{
			if (RegistrarPrueba())
			{
				UE_LOG(LogTemp, Display, TEXT("PICADA_ATERRIZA espera=%.2fs %s"), EsperaPiso,
					!bCayendo ? TEXT("piso") : bApoyada ? TEXT("frenada (encima de algo)") : TEXT("tiempo maximo"));
			}
			bEsperandoPiso = false;
			AplicarRitmo();
			if (bCayendo)
			{
				// Sigue "en el aire" apoyada en algo: sin el empuje hacia abajo, que caiga sola y se baje del monstruo.
				UCharacterMovementComponent* Mov = C->GetCharacterMovement();
				Mov->Velocity = FVector(Mov->Velocity.X, Mov->Velocity.Y, FMath::Max(Mov->Velocity.Z, -300.f));
				if (ApoyoPicada.IsValid())
				{
					// Encima de un monstruo: rebota hacia afuera para caer al piso y poder seguir peleando.
					FVector Fuera = C->GetActorLocation() - ApoyoPicada->GetActorLocation();
					Fuera.Z = 0.f;
					Fuera = Fuera.IsNearlyZero() ? -C->GetActorForwardVector() : Fuera.GetSafeNormal();
					C->LaunchCharacter(Fuera * 500.f + FVector(0.f, 0.f, 200.f), true, true);
				}
			}
		}
	}

	T += Avanza;

	if (!bAvanceHecho && P->Avance > 0.f && T >= P->TiempoEfecto * 0.6f)
	{
		bAvanceHecho = true;
		// Solo quieto: corriendo, las piernas siguen su camino.
		const bool bQuieto = !DireccionPedida || DireccionPedida().IsNearlyZero();
		if (bQuieto)
		{
			C->LaunchCharacter(C->GetActorForwardVector() * P->Avance, true, false);
		}
	}
	if (!bEfectoHecho && T >= P->TiempoEfecto)
	{
		bEfectoHecho = true;
		Sonar(P->SonidoAire, C->GetActorLocation(), 0.8f);
		if (AlEfecto)
		{
			AlEfecto(*P, Serie);
		}
	}

	if (T < P->InicioGolpe)
	{
		FaseActual = EFaseAtaqueJE::Anticipacion;
	}
	else if (T <= P->FinGolpe || !bGolpeAbierto)
	{
		// (Si un cuadro largo salto toda la ventana, igual se busca una vez.)
		FaseActual = EFaseAtaqueJE::Golpe;
		if (!bGolpeAbierto)
		{
			bGolpeAbierto = true;
			if (AlAbrirGolpe)
			{
				AlAbrirGolpe(*P, Serie);
			}
		}
		BuscarGolpes(*P);
	}
	else
	{
		FaseActual = EFaseAtaqueJE::Recuperacion;
	}

	bCancelable = T >= P->Cancelable && FaseActual != EFaseAtaqueJE::Golpe;
	if (bCancelable && Buffer != EBuffer::Nada)
	{
		UsarBuffer();
		return;
	}
	// Salida por movimiento: en la recuperacion, mover el control suelta el ataque (no espera la cola).
	if (FaseActual == EFaseAtaqueJE::Recuperacion && P->SalidaMovimiento >= 0.f && T >= P->SalidaMovimiento
		&& DireccionPedida && !DireccionPedida().IsNearlyZero())
	{
		Terminar(true);
		return;
	}
	if (T >= P->Duracion)
	{
		Terminar(true);
	}
}

bool UComponenteCombateJE::PicadaApoyada(ACharacter* C, float DeltaTime)
{
	// Bajando a toda velocidad, si en un cuadro casi no bajo es que algo la esta frenando.
	const float Z = C->GetActorLocation().Z;
	const float Bajo = AlturaEspera - Z;
	AlturaEspera = Z;
	Frenado = Bajo < 2.f ? Frenado + DeltaTime : 0.f;

	// Justo debajo de los pies hay un personaje (monstruo): golpea ahi, antes de quedar empujando contra el.
	if (const UCapsuleComponent* Capsula = C->GetCapsuleComponent())
	{
		const float Radio = Capsula->GetScaledCapsuleRadius() * 0.8f;
		const FVector Pies = C->GetActorLocation() - FVector(0.f, 0.f, Capsula->GetScaledCapsuleHalfHeight() - Radio);
		FCollisionQueryParams Q(SCENE_QUERY_STAT(PicadaApoyada), false, C);
		FHitResult Hit;
		if (GetWorld()->SweepSingleByChannel(Hit, Pies, Pies - FVector(0.f, 0.f, 25.f), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(Radio), Q)
			&& Cast<APawn>(Hit.GetActor()))
		{
			ApoyoPicada = Hit.GetActor();
			return true;
		}
	}
	return Frenado >= 0.05f;
}

// =====================================================================
// Golpes e impacto
// =====================================================================

void UComponenteCombateJE::BuscarGolpes(const FPasoAtaqueJE& P)
{
	ACharacter* C = Personaje();
	USubsistemaCombateJE* Sub = USubsistemaCombateJE::De(this);
	if (!C || !Sub || !Arma)
	{
		return;
	}
	const float Alcance = P.Alcance > 0.f ? P.Alcance : Arma->Alcance;
	for (AActor* A : Sub->EnArco(C->GetActorLocation(), C->GetActorForwardVector(), Alcance, P.AnchoArco, C))
	{
		if (Golpeados.Contains(A))
		{
			continue;
		}
		Golpeados.Add(A);
		float Mult = P.MultDano;
		if (CargaUsada > 0.f)
		{
			Mult *= FMath::Lerp(1.f, P.MultDanoCarga, CargaUsada);
		}
		FInfoDanoJE Info = ULibreriaCombateJE::CalcularDano(C, Arma->DanoBase * Mult, P.Tipo, C->GetActorLocation());
		Info.Aturdir = P.Aturdir;
		Info.Empuje = P.Empuje * (1.f + 0.5f * CargaUsada);
		if (ULibreriaCombateJE::AplicarDano(A, Info) > 0.f)
		{
			Impacto(A, Info, P);
		}
	}
}

void UComponenteCombateJE::Impacto(AActor* Objetivo, const FInfoDanoJE& Info, const FPasoAtaqueJE& P)
{
	ACharacter* C = Personaje();
	if (!C || !Objetivo)
	{
		return;
	}
	const FImpactoJE& I = P.Impacto;
	const FImpactoJE& D = Arma->Impacto;
	FVector Donde = Objetivo->GetActorLocation() + FVector(0.f, 0.f, 90.f);
	if (const UPrimitiveComponent* Forma = Cast<UPrimitiveComponent>(Objetivo->GetRootComponent()))
	{
		FVector Punto;
		if (Forma->GetClosestPointOnCollision(C->GetActorLocation(),Punto)>0.f) Donde=Punto;
	}

	// Pausa de golpe: corta, mas larga en pesados cargados y criticos, nunca exagerada.
	float PausaS = (I.PausaGolpe > 0.f ? I.PausaGolpe : D.PausaGolpe) * (1.f + 0.6f * CargaUsada) + (Info.bCritico ? 0.015f : 0.f);
	PausaGolpe(Objetivo, FMath::Min(PausaS, PausaMaxima));

	// Sacudida: la clase del arma si tiene; si no, la propia (EscalaSacudida = cm).
	const bool bPropia = I.Sacudida != nullptr || I.EscalaSacudida > 0.f;
	const TSubclassOf<UCameraShakeBase> Clase = bPropia ? I.Sacudida : D.Sacudida;
	const float Escala = (bPropia ? I.EscalaSacudida : D.EscalaSacudida) * (1.f + 0.6f * CargaUsada) * (Info.bCritico ? 1.3f : 1.f);
	if (Clase)
	{
		if (APlayerController* PC = Cast<APlayerController>(C->GetController()))
		{
			PC->ClientStartCameraShake(Clase, Escala);
		}
	}
	else if (Escala > 0.f)
	{
		Sacudir(Escala, 0.1f + 0.05f * Escala / 3.f);
	}

	Sonar(I.Sonido.IsNull() ? D.Sonido : I.Sonido, Donde);
	if (Info.bCritico)
	{
		Sonar(Arma->Sonidos.Critico, Donde, 0.8f);
	}
	const TSoftObjectPtr<UNiagaraSystem>& Part = I.Particulas.IsNull() ? D.Particulas : I.Particulas;
	if (UNiagaraSystem* Sis = Part.LoadSynchronous())
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), Sis, Donde, (C->GetActorLocation() - Donde).Rotation());
	}
	if (AlImpactar)
	{
		AlImpactar(Objetivo, Info, P, Donde);
	}
}

// =====================================================================
// Feedback
// =====================================================================

void UComponenteCombateJE::PausaGolpe(AActor* Objetivo, float Segundos)
{
	if (Segundos <= 0.f)
	{
		return;
	}
	Pausa = FMath::Max(Pausa, Segundos);
	if (RegistrarPrueba())
	{
		UE_LOG(LogTemp, Display, TEXT("FEEDBACK pausa=%.3fs"), Segundos);
	}
	if (Objetivo)
	{
		Objetivo->CustomTimeDilation = 0.05f;
		Pausados.AddUnique(Objetivo);
	}
	AplicarRitmo();
}

void UComponenteCombateJE::TickPausa(float Dt)
{
	if (Pausa <= 0.f)
	{
		return;
	}
	Pausa -= Dt;
	if (Pausa <= 0.f)
	{
		Pausa = 0.f;
		for (const TWeakObjectPtr<AActor>& A : Pausados)
		{
			if (A.IsValid())
			{
				A->CustomTimeDilation = 1.f;
			}
		}
		Pausados.Reset();
		AplicarRitmo();
	}
}

void UComponenteCombateJE::Sacudir(float Amplitud, float Segundos)
{
	ACharacter* C = Personaje();
	// Poca sacudida: se siente el golpe sin marear (todas pasan por aqui, tambien las de las habilidades).
	Amplitud = FMath::Min(Amplitud * IntensidadSacudida, SacudidaMaxima);
	if (RegistrarPrueba())
	{
		UE_LOG(LogTemp, Display, TEXT("FEEDBACK sacudida=%.2fcm %.2fs"), Amplitud, Segundos);
	}
	if (!C || !C->IsLocallyControlled() || Amplitud <= 0.f)
	{
		return;
	}
	UCameraComponent* Cam = C->FindComponentByClass<UCameraComponent>();
	if (!Cam)
	{
		return;
	}
	if (SacudidaRestante <= 0.f || Camara.Get() != Cam)
	{
		Camara = Cam;
		CamaraBase = Cam->GetRelativeLocation();
		SacudidaAmp = 0.f;
	}
	SacudidaAmp = FMath::Max(SacudidaAmp * (SacudidaRestante / FMath::Max(SacudidaDur, 0.01f)), Amplitud);
	SacudidaRestante = SacudidaDur = FMath::Max(0.03f, Segundos);
}

void UComponenteCombateJE::TickCamara(float Dt)
{
	if (SacudidaRestante <= 0.f)
	{
		return;
	}
	UCameraComponent* Cam = Camara.Get();
	SacudidaRestante -= Dt;
	if (!Cam)
	{
		SacudidaRestante = 0.f;
		return;
	}
	if (SacudidaRestante <= 0.f)
	{
		SacudidaRestante = 0.f;
		Cam->SetRelativeLocation(CamaraBase);
		return;
	}
	const float K = SacudidaRestante / SacudidaDur;
	Cam->SetRelativeLocation(CamaraBase + FMath::VRand() * SacudidaAmp * K * K);
}

void UComponenteCombateJE::Sonar(const TSoftObjectPtr<USoundBase>& Sonido, const FVector& Donde, float Volumen)
{
	// Los que no existen (sonidos sin importar todavia) se recuerdan para no intentar cargarlos en cada golpe.
	static TSet<FSoftObjectPath> Faltan;
	if (Sonido.IsNull() || Faltan.Contains(Sonido.ToSoftObjectPath()))
	{
		return;
	}
	USoundBase* S = Sonido.Get();
	if (!S)
	{
		if (!FPackageName::DoesPackageExist(Sonido.ToSoftObjectPath().GetLongPackageName()))
		{
			Faltan.Add(Sonido.ToSoftObjectPath());
			return;
		}
		S = Sonido.LoadSynchronous();
	}
	if (S)
	{
		// Evitar duplicar una muestra por objetivo en un mismo cuadro.
		const double Ahora = GetWorld()->GetTimeSeconds();
		double& Anterior = UltimaVoz.FindOrAdd(Sonido.ToSoftObjectPath(), -1.0);
		const float Separacion = float(Ahora-Anterior);
		if (Separacion >= 0.f && Separacion < .021f) return;
		Anterior = Ahora;
		const float Ganancia = FMath::Lerp(.48f,1.f,FMath::SmoothStep(.021f,.105f,Separacion));
		UGameplayStatics::PlaySoundAtLocation(this, S, Donde, Volumen*Ganancia, FMath::FRandRange(.97f, 1.03f));
	}
}

void UComponenteCombateJE::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (const TWeakObjectPtr<AActor>& A : Pausados)
	{
		if (A.IsValid())
		{
			A->CustomTimeDilation = 1.f;
		}
	}
	Pausados.Reset();
	Super::EndPlay(EndPlayReason);
}
