#include "MonstruoPrueba.h"
#include "SubsistemaCombateJE.h"

#include "KitFilo.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AMonstruoPrueba::AMonstruoPrueba()
{
	PrimaryActorTick.bCanEverTick = true;

	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Esf(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Con(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Piel(TEXT("/Game/Nave/Materiales/MI_Nave_FrascoMorado.MI_Nave_FrascoMorado"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Hueso(TEXT("/Game/Nave/Materiales/MI_Nave_Papel.MI_Nave_Papel"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Brillo(TEXT("/Game/Nave/Materiales/MI_Nave_Lampara.MI_Nave_Lampara"));

	auto Pieza = [this](const TCHAR* Nombre, UStaticMesh* Malla, UMaterialInterface* Mat, const FVector& Pos, const FVector& Escala, const FRotator& Giro = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Nombre);
		C->SetupAttachment(Raiz);
		C->SetStaticMesh(Malla);
		C->SetMaterial(0, Mat);
		C->SetRelativeLocation(Pos);
		C->SetRelativeRotation(Giro);
		C->SetRelativeScale3D(Escala);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return C;
	};
	// Bicho redondo y gordo, con cuernos de hueso y ojos que brillan.
	Cuerpo = Pieza(TEXT("Cuerpo"), Esf.Object, Piel.Object, FVector(0.f, 0.f, 75.f), FVector(1.6f, 1.4f, 1.3f));
	Cabeza = Pieza(TEXT("Cabeza"), Esf.Object, Piel.Object, FVector(55.f, 0.f, 120.f), FVector(0.85f));
	CuernoIzq = Pieza(TEXT("CuernoIzq"), Con.Object, Hueso.Object, FVector(55.f, -28.f, 165.f), FVector(0.2f, 0.2f, 0.5f), FRotator(20.f, 0.f, -25.f));
	CuernoDer = Pieza(TEXT("CuernoDer"), Con.Object, Hueso.Object, FVector(55.f, 28.f, 165.f), FVector(0.2f, 0.2f, 0.5f), FRotator(20.f, 0.f, 25.f));
	OjoIzq = Pieza(TEXT("OjoIzq"), Esf.Object, Brillo.Object, FVector(92.f, -16.f, 130.f), FVector(0.13f));
	OjoDer = Pieza(TEXT("OjoDer"), Esf.Object, Brillo.Object, FVector(92.f, 16.f, 130.f), FVector(0.13f));
	for (int32 i = 0; i < 3; ++i)
	{
		UStaticMeshComponent* E = Pieza(*FString::Printf(TEXT("Estrella%d"), i), Esf.Object, Brillo.Object, FVector(0.f, 0.f, 200.f), FVector(0.1f));
		E->SetVisibility(false);
		Estrellas.Add(E);
	}

	Barra = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Barra"));
	Barra->SetupAttachment(Raiz);
	Barra->SetRelativeLocation(FVector(0.f, 0.f, 215.f));
	Barra->SetHorizontalAlignment(EHTA_Center);
	Barra->SetVerticalAlignment(EVRTA_TextCenter);
	Barra->SetWorldSize(22.f);
	Barra->SetTextRenderColor(FColor(255, 90, 90));
}

void AMonstruoPrueba::BeginPlay()
{
	Super::BeginPlay();
	PegarAlSuelo();
	Casa = GetActorLocation();
	Vida = VidaMax;
	Reloj = FMath::FRandRange(0.f, 1.f);
	ActualizarBarra();
	if (USubsistemaCombateJE* Sub = USubsistemaCombateJE::De(this))
	{
		Sub->Registrar(this);
	}
}

void AMonstruoPrueba::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USubsistemaCombateJE* Sub = USubsistemaCombateJE::De(this))
	{
		Sub->Quitar(this);
	}
	Super::EndPlay(EndPlayReason);
}

void AMonstruoPrueba::PegarAlSuelo()
{
	FHitResult Hit;
	const FVector P = GetActorLocation();
	FCollisionQueryParams Q;
	Q.AddIgnoredActor(this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, P + FVector(0.f, 0.f, 200.f), P - FVector(0.f, 0.f, 2000.f), ECC_Visibility, Q))
	{
		SetActorLocation(Hit.Location);
	}
}

void AMonstruoPrueba::ActualizarBarra()
{
	const int32 Llenas = FMath::CeilToInt(10.f * FMath::Max(Vida, 0.f) / VidaMax);
	FString Texto;
	for (int32 i = 0; i < 10; ++i)
	{
		Texto += i < Llenas ? TEXT("|") : TEXT(".");
	}
	Barra->SetText(FText::FromString(Texto));
}

void AMonstruoPrueba::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Tiempo += DeltaSeconds;
	Reloj -= DeltaSeconds;
	Golpeado = FMath::Max(0.f, Golpeado - DeltaSeconds);

	if (APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		FVector Dir = Cam->GetCameraLocation() - Barra->GetComponentLocation();
		Dir.Z = 0.f;
		Barra->SetWorldRotation(Dir.Rotation());
	}

	// Empuje de los golpes (se va frenando).
	if (!Empuje.IsNearlyZero())
	{
		SetActorLocation(GetActorLocation() + Empuje * DeltaSeconds);
		Empuje = FMath::VInterpTo(Empuje, FVector::ZeroVector, DeltaSeconds, 8.f);
	}

	APawn* Jugador = UGameplayStatics::GetPlayerPawn(this, 0);
	FVector Hacia = Jugador ? Jugador->GetActorLocation() - GetActorLocation() : FVector::ZeroVector;
	Hacia.Z = 0.f;
	const float Dist = Hacia.Size();

	float Inflado = 1.f;
	switch (Estado)
	{
	case EEstado::Quieto:
		if (Jugador && Dist < 1400.f)
		{
			Estado = EEstado::Persiguiendo;
		}
		break;

	case EEstado::Persiguiendo:
		if (!Jugador || Dist > 2200.f)
		{
			Estado = EEstado::Quieto;
			break;
		}
		if (Dist > 1.f)
		{
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), Hacia.Rotation(), DeltaSeconds, 6.f));
		}
		if (Dist > 190.f)
		{
			SetActorLocation(GetActorLocation() + Hacia / Dist * FMath::Min(260.f * DeltaSeconds, Dist - 190.f));
		}
		else if (Reloj <= 0.f)
		{
			// Se prepara para pegar: el aviso visible, y el Instinto de Filo.
			Estado = EEstado::Preparando;
			Reloj = TiempoPreparar;
			for (UKitFilo* Kit : UKitFilo::Kits())
			{
				Kit->AvisoDeAtaque(this, TiempoPreparar);
			}
		}
		break;

	case EEstado::Preparando:
		Inflado = 1.f + 0.25f * (1.f - Reloj / TiempoPreparar);
		if (Reloj <= 0.f)
		{
			Golpear();
			Estado = EEstado::Recuperando;
			Reloj = 1.1f;
		}
		break;

	case EEstado::Recuperando:
		if (Reloj <= 0.f)
		{
			Estado = EEstado::Persiguiendo;
			Reloj = FMath::FRandRange(0.4f, 1.0f);
		}
		break;

	case EEstado::Aturdido:
		if (Reloj <= 0.f)
		{
			Estado = EEstado::Persiguiendo;
			Reloj = 0.6f;
		}
		break;

	case EEstado::Muerto:
		Inflado = FMath::Max(0.01f, Reloj / 5.f);
		if (Reloj <= 0.f)
		{
			Reaparecer();
		}
		break;
	}

	// Cuerpo: respira, se infla al preparar el golpe y tiembla cuando lo golpean.
	const float Resp = 1.f + FMath::Sin(Tiempo * 3.f) * 0.03f;
	const FVector Temblor = Golpeado > 0.f ? FVector(FMath::FRandRange(-6.f, 6.f), FMath::FRandRange(-6.f, 6.f), 0.f) : FVector::ZeroVector;
	Cuerpo->SetRelativeScale3D(FVector(1.6f, 1.4f, 1.3f * Resp) * Inflado);
	Cuerpo->SetRelativeLocation(FVector(0.f, 0.f, 75.f) + Temblor);
	Cabeza->SetRelativeLocation(FVector(55.f * Inflado, 0.f, 120.f * Inflado) + Temblor);
	const float Ojo = Estado == EEstado::Preparando ? 0.22f : 0.13f;
	OjoIzq->SetRelativeScale3D(FVector(Ojo));
	OjoDer->SetRelativeScale3D(FVector(Ojo));

	// Estrellitas girando cuando esta aturdido.
	const bool bEstrellas = Estado == EEstado::Aturdido;
	for (int32 i = 0; i < Estrellas.Num(); ++i)
	{
		Estrellas[i]->SetVisibility(bEstrellas);
		if (bEstrellas)
		{
			const float A = Tiempo * 5.f + i * 2.094f;
			Estrellas[i]->SetRelativeLocation(FVector(FMath::Cos(A) * 45.f, FMath::Sin(A) * 45.f, 190.f));
		}
	}
}

void AMonstruoPrueba::Golpear()
{
	APawn* Jugador = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Jugador)
	{
		return;
	}
	FVector Hacia = Jugador->GetActorLocation() - GetActorLocation();
	Hacia.Z = 0.f;
	if (Hacia.Size() < 290.f && FVector::DotProduct(Hacia.GetSafeNormal(), GetActorForwardVector()) > 0.3f)
	{
		for (UKitFilo* Kit : UKitFilo::Kits())
		{
			if (Kit->GetOwner() == Jugador)
			{
				Kit->RecibirGolpe(this, Dano);
			}
		}
	}
}

void AMonstruoPrueba::RecibirDano(float Cantidad, const FVector& Desde)
{
	if (Estado == EEstado::Muerto)
	{
		return;
	}
	Vida -= Cantidad;
	Golpeado = 0.15f;
	FVector Dir = GetActorLocation() - Desde;
	Dir.Z = 0.f;
	Empuje = Dir.GetSafeNormal() * FMath::Min(600.f, 150.f + Cantidad * 8.f);
	ActualizarBarra();
	if (Vida <= 0.f)
	{
		Estado = EEstado::Muerto;
		Reloj = 5.f;
		Barra->SetText(FText::FromString(TEXT("")));
	}
	else if (Estado == EEstado::Quieto)
	{
		Estado = EEstado::Persiguiendo;
	}
}

float AMonstruoPrueba::RecibirDanoJE(const FInfoDanoJE& Info)
{
	if (!EstaVivo() || Info.Cantidad <= 0.f)
	{
		return 0.f;
	}
	RecibirDano(Info.Cantidad, Info.Origen);
	if (Info.Empuje > 0.f)
	{
		// Golpes con empuje propio (pesados): lo mandan mas lejos y tiembla mas.
		FVector Dir = GetActorLocation() - Info.Origen;
		Dir.Z = 0.f;
		Empuje = Dir.GetSafeNormal() * Info.Empuje;
		Golpeado = FMath::Max(Golpeado, 0.15f + Info.Empuje / 4000.f);
	}
	if (Info.Aturdir > 0.f && EstaVivo())
	{
		Aturdir(Info.Aturdir);
	}
	return Info.Cantidad;
}

void AMonstruoPrueba::Aturdir(float Segundos)
{
	if (Estado == EEstado::Muerto)
	{
		return;
	}
	if (Estado != EEstado::Aturdido || Reloj < Segundos)
	{
		Reloj = Segundos;
	}
	Estado = EEstado::Aturdido;
}

void AMonstruoPrueba::Reaparecer()
{
	SetActorLocation(Casa);
	Vida = VidaMax;
	Estado = EEstado::Quieto;
	Reloj = 1.f;
	ActualizarBarra();
}
