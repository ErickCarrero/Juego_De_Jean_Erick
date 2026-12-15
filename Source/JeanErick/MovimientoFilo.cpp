#include "MovimientoFilo.h"

#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Character.h"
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
		Mov->MaxWalkSpeed = VelTrote;
		Mov->MaxAcceleration = Aceleracion;
		Mov->BrakingDecelerationWalking = Frenado;
		// Frenado parejo (sin friccion extra): asi frena igual que la animacion de frenar.
		Mov->bUseSeparateBrakingFriction = true;
		Mov->BrakingFriction = 0.f;
		Mov->GroundFriction = 8.f;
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
	Super::EndPlay(EndPlayReason);
}

FVector UMovimientoFilo::DireccionPedida() const
{
	const ACharacter* C = Cast<ACharacter>(GetOwner());
	const FVector A = C ? C->GetCharacterMovement()->GetCurrentAcceleration() : FVector::ZeroVector;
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
	const FVector Acc = Mov->GetCurrentAcceleration();
	const bool bMueve = Acc.SizeSquared2D() > 1.f;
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
	bSprint = bSprintPedido && bMueve && (FMath::Abs(Angulo) <= 70.f || bPruebaSprint) && FactorVelocidad > 0.5f;

	// El tope de velocidad no salta: al entrar en sprint sube de a poco (el cuerpo se inclina y la zancada se
	// alarga con la velocidad real) y al soltar baja de a poco hasta el trote. Lo demas (caminar, guardia) es directo.
	const float VelObj = (bSprint ? VelSprint : (bCaminar ? VelCaminar : VelTrote)) * FactorVelocidad;
	if (VelMaxActual < 0.f)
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
	Mov->MaxAcceleration = Aceleracion;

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
	Mov->BrakingDecelerationWalking = Frenado * Escala;

	// Giro: mira hacia la camara; en sprint, hacia donde corre; con el giro bloqueado, se queda como esta.
	GiroBloqueado = FMath::Max(0.f, GiroBloqueado - DeltaTime);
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
