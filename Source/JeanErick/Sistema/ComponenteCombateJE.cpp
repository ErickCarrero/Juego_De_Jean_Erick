#include "ComponenteCombateJE.h"
#include "AudioJE.h"
#include "KitFilo.h"
#include "EnemigoJE.h"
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
#include "EfectosFab.h"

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
		static const bool bSi = FParse::Param(FCommandLine::Get(), TEXT("PruebaFilo")) || FParse::Param(FCommandLine::Get(), TEXT("PruebaCombate")) || FParse::Param(FCommandLine::Get(), TEXT("PruebaPicada")) || FParse::Param(FCommandLine::Get(), TEXT("PruebaCargaF"));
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
	if (Anim && MontajeEnCurso && Anim->Montage_IsActive(MontajeEnCurso))
	{
		const bool bDetenido = Pausa > 0.f || bCargando || bEsperandoPiso;
		// Detenido con Montage_Pause y no con ritmo 0: con ritmo 0 un buen rato (la carga de la F, la espera de la
		// picada) el motor despues saltaba de golpe al final del montaje y aplicaba todo su movimiento de raiz en
		// un cuadro (Filo salia lanzado a cientos de m/s y la animacion del corte no se veia).
		if (bDetenido)
		{
			Anim->Montage_Pause(MontajeEnCurso);
		}
		else
		{
			Anim->Montage_SetPlayRate(MontajeEnCurso, RitmoBase);
			Anim->Montage_Resume(MontajeEnCurso);
		}
	}
}

void UComponenteCombateJE::SoltarMontaje()
{
	UAnimInstance* Anim = Animacion();
	if (Anim && MontajeEnCurso && Anim->Montage_IsActive(MontajeEnCurso) && !Anim->Montage_IsPlaying(MontajeEnCurso))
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
	// En el aire el clic hace el mismo combo de cortes (la picada es la habilidad especial de la F en el aire).
	const bool bAire = C->GetCharacterMovement() && C->GetCharacterMovement()->IsFalling();
	if (bAire && Atacando() && Serie == ESerieAtaqueJE::Aereo)
	{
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

bool UComponenteCombateJE::PedirPicada()
{
	ACharacter* C = Personaje();
	if (!Arma || !C || Arma->AtaqueAereo.Num() == 0 || !C->GetCharacterMovement() || !C->GetCharacterMovement()->IsFalling())
	{
		return false;
	}
	if (Atacando() && Serie == ESerieAtaqueJE::Aereo)
	{
		return false;
	}
	// Corta lo que estuviera haciendo en el aire (un corte del combo) salvo en sus cuadros de golpe.
	if (Atacando() && FaseActual == EFaseAtaqueJE::Golpe)
	{
		return false;
	}
	if (Atacando())
	{
		Terminar(true);
	}
	return Empezar(ESerieAtaqueJE::Aereo, 0);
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

bool UComponenteCombateJE::PisaConRaiz(const ACharacter* C) const
{
	const UCharacterMovementComponent* Mov = C ? C->GetCharacterMovement() : nullptr;
	if (!Mov || !Mov->IsMovingOnGround())
	{
		return false;
	}
	// El servidor no ve el control de un jugador remoto: usa la aceleracion que llega con su movimiento.
	FVector Pedido = DireccionPedida ? DireccionPedida() : FVector::ZeroVector;
	if (Pedido.IsNearlyZero() && !C->IsLocallyControlled())
	{
		Pedido = Mov->GetCurrentAcceleration().GetSafeNormal2D();
	}
	if (Pedido.IsNearlyZero())
	{
		return true;
	}
	const AActor* Obj = ObjetivoAtaque.Get();
	const FVector Hacia = Obj ? Obj->GetActorLocation() - C->GetActorLocation() : FVector::ZeroVector;
	return Obj && Hacia.SizeSquared2D() < FMath::Square(420.f) && FVector::DotProduct(Pedido, Hacia.GetSafeNormal2D()) > .5f;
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
	bHojaPrevia = false;
	bHojaActual = false;
	bPasoActivo = false;
	DistanciaPaso = -1.f;
	if (S == ESerieAtaqueJE::Ligero)
	{
		UltimoLigero = i;
	}
	RitmoBase = Ritmo();

	MontajeEnCurso = nullptr;
	if (UAnimInstance* Anim = Animacion())
	{
		Anim->SetRootMotionMode(!P.bAvanceRaiz || PisaConRaiz(C) ? ERootMotionMode::RootMotionFromMontagesOnly : ERootMotionMode::IgnoreRootMotion);
		FAlphaBlendArgs Mezcla;
		Mezcla.BlendOption=EAlphaBlendOption::Cubic;
		Mezcla.BlendTime=FMath::Clamp(.092f/RitmoBase,.035f,.085f);
		if (P.Montaje && (S==ESerieAtaqueJE::Ligero
			? Anim->Montage_PlayWithBlendIn(P.Montaje,Mezcla,RitmoBase)
			: Anim->Montage_Play(P.Montaje,RitmoBase)) > 0.f)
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
	else if (S == ESerieAtaqueJE::Ligero && C->GetCharacterMovement() && C->GetCharacterMovement()->IsFalling())
	{
		// Conservar el salto al atacar en carrera. Frenar sólo cuando se suelta el control.
		UCharacterMovementComponent* Mov = C->GetCharacterMovement();
		if (GolpesAire < GolpesAireMaximos)
		{
			const float Sosten = GolpesAire == 0 ? 260.f : 160.f;
			const float Inercia=DireccionPedida && !DireccionPedida().IsNearlyZero() ? .96f : .54f;
			Mov->Velocity = FVector(Mov->Velocity.X * Inercia, Mov->Velocity.Y * Inercia, FMath::Max(Mov->Velocity.Z, Sosten));
		}
		++GolpesAire;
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
	if (bSoltar && P && Anim && MontajeEnCurso && Anim->Montage_IsActive(MontajeEnCurso))
	{
		// La cola de la animacion (volver a la guardia) ya no hace falta: mezcla hacia la locomocion.
		Anim->Montage_Stop(P->MezclaSalida, MontajeEnCurso);
	}
	SoltarMontaje();
	if (ACharacter* CT = Personaje())
	{
		if (UCharacterMovementComponent* MovT = CT->GetCharacterMovement())
		{
			const FVector Tope = FVector(MovT->Velocity.X, MovT->Velocity.Y, 0.f).GetClampedToMaxSize(VelocidadMaximaAtacando);
			MovT->Velocity = FVector(Tope.X, Tope.Y, MovT->Velocity.Z);
		}
	}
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
	if (const ACharacter* Ch = Personaje())
	{
		if (Ch->GetCharacterMovement() && Ch->GetCharacterMovement()->IsMovingOnGround())
		{
			GolpesAire = 0;
		}
	}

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

	// Red de seguridad: ningun ataque lanza a Filo mas rapido que esto por el piso (la picada solo cae).
	if (UCharacterMovementComponent* MovL = C->GetCharacterMovement())
	{
		const FVector Plano(MovL->Velocity.X, MovL->Velocity.Y, 0.f);
		if (Plano.SizeSquared() > FMath::Square(VelocidadMaximaAtacando))
		{
			const FVector Tope = Plano.GetClampedToMaxSize(VelocidadMaximaAtacando);
			MovL->Velocity = FVector(Tope.X, Tope.Y, MovL->Velocity.Z);
		}
	}
	const float TAntes = T;
	T += Avanza;

	if (!P->bAvanceRaiz && (P->PasoAdelante > 0.f || P->PasoMaximo > 0.f))
	{
		TickPaso(C, *P, TAntes);
	}
	else if (!bAvanceHecho && P->Avance > 0.f && T >= P->TiempoEfecto * 0.6f)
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

	// Donde esta el filo ahora (la pose del ultimo cuadro); el golpe barre desde donde estaba el cuadro anterior.
	bHojaActual = LineaHoja && LineaHoja(HojaBaseActual, HojaPuntaActual);
	ON_SCOPE_EXIT
	{
		bHojaPrevia = bHojaActual;
		HojaBasePrevia = HojaBaseActual;
		HojaPuntaPrevia = HojaPuntaActual;
	};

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
	// La tolerancia mide velocidad, no centímetros por cuadro.
	Frenado = Bajo < 120.f * DeltaTime ? Frenado + DeltaTime : 0.f;

	// Justo debajo de los pies hay un personaje (monstruo): golpea ahi, antes de quedar empujando contra el.
	if (const UCapsuleComponent* Capsula = C->GetCapsuleComponent())
	{
		const float Radio = Capsula->GetScaledCapsuleRadius() * 0.8f;
		const FVector Pies = C->GetActorLocation() - FVector(0.f, 0.f, Capsula->GetScaledCapsuleHalfHeight() - Radio);
		FCollisionQueryParams Q(SCENE_QUERY_STAT(PicadaApoyada), false, C);
		FHitResult Hit;
		if (GetWorld()->SweepSingleByChannel(Hit, Pies, Pies - FVector(0.f, 0.f, 25.f), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(Radio), Q)
			&& (Cast<APawn>(Hit.GetActor()) || Cast<IObjetivoDanoJE>(Hit.GetActor())))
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
	const bool bArea = P.AnchoArco <= -1.f;
	if (!bArea && bHojaActual)
	{
		// Golpe por la hoja: pega lo que el filo toco entre el cuadro anterior y este (cada objetivo una vez).
		for (AActor* A : Sub->EnArco(C->GetActorLocation(), C->GetActorForwardVector(), 600.f, -1.f, C))
		{
			FVector Contacto;
			if (!Golpeados.Contains(A) && HojaToca(A, HojaBaseActual, HojaPuntaActual, P.RadioHoja, Contacto))
			{
				PegarA(A, P, &Contacto);
			}
		}
		return;
	}
	for (AActor* A : Sub->EnArco(C->GetActorLocation(), C->GetActorForwardVector(), Alcance, P.AnchoArco, C))
	{
		if (!Golpeados.Contains(A))
		{
			PegarA(A, P, nullptr);
		}
	}
}

void UComponenteCombateJE::PegarA(AActor* A, const FPasoAtaqueJE& P, const FVector* Contacto)
{
	ACharacter* C = Personaje();
	// La hoja animada puede atravesar un tabique. Comprobar el cuerpo antes
	// de consumir el impacto permite acertar si el rival sale de cobertura.
	const FVector Desde = C->GetActorLocation();
	FVector Destino = A->GetActorLocation() + FVector(0, 0, 80);
	FVector Base, Punta;
	float Radio = 0.f;
	const auto* Cuerpo = Cast<IObjetivoDanoJE>(A);
	if (Cuerpo && Cuerpo->CuerpoGolpeJE(Base, Punta, Radio))
		Destino = FMath::ClosestPointOnSegment(Desde, Base, Punta);

	// Sin barrido de hoja, la preselección por arco solo comprobó el plano XY.
	if (!Contacto)
	{
		const float Alcance = P.Alcance > 0.f ? P.Alcance : Arma->Alcance;
		if (FMath::Abs(Destino.Z - Desde.Z) > Alcance + Radio) return;
	}
	FCollisionQueryParams Q(SCENE_QUERY_STAT(CoberturaHojaJE), false, C);
	Q.AddIgnoredActor(A);
	if (GetWorld()->LineTraceTestByChannel(Desde, Destino, ECC_Visibility, Q)) return;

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
		if (RegistrarPrueba())
		{
			UE_LOG(LogTemp, Display, TEXT("COMBATE_GOLPE serie=%d paso=%d t_anim=%.3f %s"), (int32)Serie, Indice, T,
				Contacto ? TEXT("hoja") : TEXT("arco"));
		}
		Impacto(A, Info, P, Contacto);
	}
}

bool UComponenteCombateJE::HojaToca(AActor* A, const FVector& Base, const FVector& Punta, float Radio, FVector& Contacto) const
{
	// Cuerpo del objetivo: su capsula, o una columna comun alrededor del actor.
	FVector CuerpoA, CuerpoB;
	float RadioCuerpo = 45.f;
	const IObjetivoDanoJE* Obj = Cast<IObjetivoDanoJE>(A);
	if (!Obj || !Obj->CuerpoGolpeJE(CuerpoA, CuerpoB, RadioCuerpo))
	{
		CuerpoA = A->GetActorLocation() + FVector(0.f, 0.f, 40.f);
		CuerpoB = A->GetActorLocation() + FVector(0.f, 0.f, 150.f);
	}
	const FVector BaseAntes = bHojaPrevia ? HojaBasePrevia : Base;
	const FVector PuntaAntes = bHojaPrevia ? HojaPuntaPrevia : Punta;
	// La hoja barre un abanico entre los dos cuadros: se revisan cortes intermedios cada ~12 cm de la punta.
	const float Recorrido = FMath::Max(FVector::Dist(PuntaAntes, Punta), FVector::Dist(BaseAntes, Base));
	const int32 N = FMath::Clamp(FMath::CeilToInt(Recorrido / 12.f), 1, 16);
	const float Alcance = RadioCuerpo + Radio;
	for (int32 k = 0; k <= N; ++k)
	{
		const float S = float(k) / N;
		const FVector B = FMath::Lerp(BaseAntes, Base, S);
		const FVector Pt = FMath::Lerp(PuntaAntes, Punta, S);
		FVector EnHoja, EnCuerpo;
		FMath::SegmentDistToSegmentSafe(B, Pt, CuerpoA, CuerpoB, EnHoja, EnCuerpo);
		if (FVector::DistSquared(EnHoja, EnCuerpo) <= FMath::Square(Alcance))
		{
			// El impacto se ve en la superficie del cuerpo, del lado de la hoja.
			const FVector Afuera = (EnHoja - EnCuerpo).GetSafeNormal();
			Contacto = EnCuerpo + Afuera * FMath::Min(RadioCuerpo, FVector::Dist(EnHoja, EnCuerpo));
			return true;
		}
	}
	return false;
}

void UComponenteCombateJE::TickPaso(ACharacter* C, const FPasoAtaqueJE& P, float TAntes)
{
	if (P.FinPaso <= P.InicioPaso || T <= P.InicioPaso || TAntes >= P.FinPaso)
	{
		return;
	}
	UCharacterMovementComponent* Mov = C->GetCharacterMovement();
	if (DistanciaPaso < 0.f)
	{
		// Se decide al empezar el paso (el giro hacia el objetivo ya termino). Corriendo no hay paso: las piernas
		// siguen su camino. En el aire tampoco.
		DistanciaPaso = 0.f;
		const bool bQuieto = !DireccionPedida || DireccionPedida().IsNearlyZero();
		if (bQuieto && Mov && Mov->IsMovingOnGround())
		{
			DireccionPaso = C->GetActorForwardVector().GetSafeNormal2D();
			DistanciaPaso = P.PasoAdelante;
			if (AActor* Obj = ObjetivoAtaque.Get())
			{
				// Quedar a distancia de hoja del cuerpo del objetivo: ni lejos (no llega) ni encima (lo atraviesa).
				FVector A, B;
				float Radio = 45.f;
				const IObjetivoDanoJE* I = Cast<IObjetivoDanoJE>(Obj);
				if (!I || !I->CuerpoGolpeJE(A, B, Radio))
				{
					A = Obj->GetActorLocation();
				}
				FVector Hacia = A - C->GetActorLocation();
				Hacia.Z = 0.f;
				const float Separacion = Hacia.Size() - Radio - C->GetSimpleCollisionRadius() - 75.f;
				// El paso va derecho al objetivo (el giro hacia el puede no haber terminado todavia).
				DireccionPaso = Hacia.GetSafeNormal();
				DistanciaPaso = Separacion < P.PasoAdelante ? FMath::Max(0.f, Separacion) : FMath::Min(Separacion, FMath::Max(P.PasoAdelante, P.PasoMaximo));
			}
			bPasoActivo = DistanciaPaso > 0.5f;
		}
	}
	if (!bPasoActivo || Pausa > 0.f)
	{
		return;
	}
	// Curva suave (empieza y termina despacio) en el tiempo de la animacion: avanza al ritmo del pie.
	auto Avance = [&P](float t) { return FMath::SmoothStep(0.f, 1.f, FMath::Clamp((t - P.InicioPaso) / (P.FinPaso - P.InicioPaso), 0.f, 1.f)); };
	const float Delta = DistanciaPaso * (Avance(T) - Avance(TAntes));
	if (Delta > 0.f)
	{
		FHitResult Choque;
		C->AddActorWorldOffset(DireccionPaso * Delta, true, &Choque);
	}
}

float UComponenteCombateJE::GolpeDirecto(AActor* Objetivo, float DanoBase, FGameplayTag Tipo, float Aturdir, float Empuje,
	const FImpactoJE& ImpactoHab, const FVector& Desde, bool bFeedback, const FVector* Contacto)
{
	ACharacter* C = Personaje();
	if (!C || !Objetivo)
	{
		return 0.f;
	}
	FInfoDanoJE Info = ULibreriaCombateJE::CalcularDano(C, DanoBase, Tipo, Desde);
	Info.Aturdir = Aturdir;
	Info.Empuje = Empuje;
	const float Hecho = ULibreriaCombateJE::AplicarDano(Objetivo, Info);
	if (Hecho > 0.f)
	{
		FPasoAtaqueJE Paso;
		Paso.Tipo = Tipo;
		Paso.Impacto = ImpactoHab;
		Impacto(Objetivo, Info, Paso, Contacto, bFeedback);
	}
	return Hecho;
}

void UComponenteCombateJE::Impacto(AActor* Objetivo, const FInfoDanoJE& Info, const FPasoAtaqueJE& P, const FVector* Contacto, bool bFeedback)
{
	ACharacter* C = Personaje();
	if (!C || !Objetivo)
	{
		return;
	}
	const FImpactoJE& I = P.Impacto;
	const FImpactoJE& D = Arma ? Arma->Impacto : P.Impacto;
	FVector Donde = Objetivo->GetActorLocation() + FVector(0.f, 0.f, 90.f);
	FVector CuerpoA, CuerpoB;
	float RadioCuerpo = 0.f;
	if (Contacto)
	{
		Donde = *Contacto;
	}
	else if (const IObjetivoDanoJE* Obj = Cast<IObjetivoDanoJE>(Objetivo); Obj && Obj->CuerpoGolpeJE(CuerpoA, CuerpoB, RadioCuerpo))
	{
		// En la superficie del cuerpo, hacia el que pega, a la altura del pecho de Filo.
		const FVector Pecho = C->GetActorLocation() + FVector(0.f, 0.f, 30.f);
		const FVector Eje = FMath::ClosestPointOnSegment(Pecho, CuerpoA, CuerpoB);
		Donde = Eje + (Pecho - Eje).GetSafeNormal() * RadioCuerpo;
	}
	else if (const UPrimitiveComponent* Forma = Cast<UPrimitiveComponent>(Objetivo->GetRootComponent()))
	{
		FVector Punto;
		if (Forma->GetClosestPointOnCollision(C->GetActorLocation(),Punto)>0.f) Donde=Punto;
	}

	if (bFeedback)
	{
		// Pausa de golpe: corta, mas larga en pesados cargados y criticos, nunca exagerada.
		float PausaS = (I.PausaGolpe > 0.f ? I.PausaGolpe : D.PausaGolpe) * (1.f + 0.6f * CargaUsada) + (Info.bCritico ? 0.015f : 0.f);
		// En carrera se pausa el montaje del torso, no la zancada ni la cámara.
		bPausaMovil=Atacando() && Serie==ESerieAtaqueJE::Ligero && DireccionPedida &&
			!DireccionPedida().IsNearlyZero() && C->GetVelocity().SizeSquared2D()>FMath::Square(230.f);
		if (bPausaMovil) PausaS*=.65f;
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
	}

	const auto* KitAudio=GetOwner()->FindComponentByClass<UKitFilo>();
	if (bFeedback)
	{
		const auto* Rival=Cast<AEnemigoJE>(Objetivo);
		if(KitAudio && Rival)
		{
			const bool Blindado=Rival->TieneCoraza() || Rival->Tipo()!=ETipoEnemigoJE::Normal;
			const bool Pesado=I.Sonido.ToSoftObjectPath().GetAssetName()==TEXT("S_Impacto_Pesado");
			const TCHAR* Evento=KitAudio->EsArcher() ? (Blindado ? TEXT("Archer_Coraza") : TEXT("Archer_Carne")) :
				Blindado ? TEXT("Filo_Coraza") : Pesado ? TEXT("Filo_Martillo") : TEXT("Filo_Corte");
			AudioJE::Mundo(this,Evento,Donde,Pesado?.78f:.69f);
		}
		else Sonar(I.Sonido.IsNull() ? D.Sonido : I.Sonido, Donde);
		if(Info.bCritico) AudioJE::Mundo(this,TEXT("Filo_Critico"),Donde,.39f);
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
		Pausados.FindOrAdd(Objetivo,Objetivo->CustomTimeDilation);
		Objetivo->CustomTimeDilation = FMath::Min(.05f,Objetivo->CustomTimeDilation);
	}
	// Detener la cápsula cuando la pose congelada incluye las piernas.
	if (ACharacter* C = Personaje(); C && !bPausaMovil)
	{
		if (UCharacterMovementComponent* Mov = C->GetCharacterMovement(); Mov && Mov->IsMovingOnGround())
		{
			if (VelocidadAntesPausa.IsZero())
			{
				VelocidadAntesPausa = Mov->Velocity;
			}
			Mov->Velocity = FVector(0.f, 0.f, Mov->Velocity.Z);
		}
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
	ACharacter* C = Personaje();
	UCharacterMovementComponent* Mov = C ? C->GetCharacterMovement() : nullptr;
	if (!bPausaMovil && Pausa > 0.f && Mov && Mov->IsMovingOnGround())
	{
		Mov->Velocity = FVector(0.f, 0.f, Mov->Velocity.Z);
	}
	if (Pausa <= 0.f)
	{
		Pausa = 0.f;
		bPausaMovil=false;
		if (Mov && !VelocidadAntesPausa.IsZero() && Mov->IsMovingOnGround())
		{
			// No devolver inercia anterior si se soltó el control o se invirtió en la pausa.
			const FVector Pedido = C->GetPendingMovementInputVector().GetSafeNormal2D();
			const float Impulso = FMath::Clamp(float(FVector::DotProduct(Pedido,VelocidadAntesPausa)),0.f,Mov->GetMaxSpeed());
			Mov->Velocity = Pedido*Impulso + FVector(0,0,Mov->Velocity.Z);
		}
		VelocidadAntesPausa = FVector::ZeroVector;
		RestaurarPausa();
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
	// Una direccion por golpe, casi vertical (un golpe "pesa" hacia abajo), en vez de temblor al azar cada cuadro.
	DirSacudida = FVector(FMath::FRandRange(-0.35f, 0.35f), FMath::FRandRange(-0.35f, 0.35f), 1.f).GetSafeNormal();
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
	// Oscilacion amortiguada (~17 Hz) en la direccion del golpe: rebota y se apaga.
	const float Pasado = SacudidaDur - SacudidaRestante;
	Cam->SetRelativeLocation(CamaraBase + DirSacudida * SacudidaAmp * K * K * FMath::Cos(2.f * PI * 17.f * Pasado));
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
		const FString Id=S->GetName();
		const TCHAR* Evento = Id==TEXT("S_Parry") ? TEXT("Filo_Parry") : Id==TEXT("S_Bloqueo") ? TEXT("Filo_Bloqueo")
			: Id==TEXT("S_CargaLista") ? TEXT("Filo_Carga") : Id==TEXT("S_Aire_Ligero") ? TEXT("Filo_Ligero") : Id==TEXT("S_Aire_Pesado") ? TEXT("Filo_Pesado")
			: Id==TEXT("S_Impacto_Corte") ? TEXT("Filo_Acero") : Id==TEXT("S_Impacto_Pesado") ? TEXT("Filo_Martillo") : nullptr;
		if (Evento) AudioJE::Mundo(this,Evento,Donde,Volumen*Ganancia*.61f);
		else AudioJE::Original(this,S,Donde,Volumen*Ganancia);
	}
}

void UComponenteCombateJE::RestaurarPausa()
{
	for (const auto& Par : Pausados)
	{
		if (AActor* A = Par.Key.Get(); A && A->CustomTimeDilation == FMath::Min(.05f,Par.Value))
			A->CustomTimeDilation = Par.Value;
	}
	Pausados.Reset();
}

void UComponenteCombateJE::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RestaurarPausa();
	Super::EndPlay(EndPlayReason);
}
