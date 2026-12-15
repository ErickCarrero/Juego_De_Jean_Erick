#include "KitFilo.h"

#include "MonstruoPrueba.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"

// =====================================================================
// Destello de tajo
// =====================================================================

namespace
{
	TArray<TWeakObjectPtr<UKitFilo>> GKits;
}

AEfectoTajo::AEfectoTajo()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cubo(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Hoja = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Hoja"));
	SetRootComponent(Hoja);
	Hoja->SetStaticMesh(Cubo.Object);
	Hoja->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Hoja->SetCastShadow(false);
}

void AEfectoTajo::Crear(UWorld* World, const FVector& Donde, const FRotator& Giro, float InLargo, bool bDorado, float InVida)
{
	if (!World)
	{
		return;
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AEfectoTajo* E = World->SpawnActor<AEfectoTajo>(AEfectoTajo::StaticClass(), Donde, Giro, P))
	{
		E->Largo = InLargo;
		E->Vida = InVida;
		const TCHAR* Ruta = bDorado ? TEXT("/Game/Nave/Materiales/MI_Nave_Lampara.MI_Nave_Lampara") : TEXT("/Game/Nave/Materiales/MI_Nave_LuzNave.MI_Nave_LuzNave");
		if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, Ruta))
		{
			E->Hoja->SetMaterial(0, M);
		}
		E->Tick(0.f);
	}
}

void AEfectoTajo::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Edad += DeltaSeconds;
	const float T = FMath::Clamp(Edad / Vida, 0.f, 1.f);
	// Sale rapido a todo lo largo y se adelgaza hasta desaparecer.
	const float Crece = FMath::Min(1.f, T * 3.f);
	const float Grosor = 1.f - T;
	Hoja->SetRelativeScale3D(FVector(Largo / 100.f * (0.3f + 0.7f * Crece), 0.09f * Grosor + 0.005f, 0.02f));
	if (Edad >= Vida)
	{
		Destroy();
	}
}

// =====================================================================
// Kit de Filo
// =====================================================================

UKitFilo::UKitFilo()
{
	PrimaryComponentTick.bCanEverTick = true;
}

TArray<UKitFilo*> UKitFilo::Kits()
{
	TArray<UKitFilo*> R;
	for (const TWeakObjectPtr<UKitFilo>& K : GKits)
	{
		if (K.IsValid())
		{
			R.Add(K.Get());
		}
	}
	return R;
}

ACharacter* UKitFilo::Personaje() const
{
	return Cast<ACharacter>(GetOwner());
}

void UKitFilo::BeginPlay()
{
	Super::BeginPlay();
	GKits.Add(this);
	Vida = VidaMax;

	MontajeCombo = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/Variant_Combat/Anims/AM_ComboAttack.AM_ComboAttack"));
	MontajeCargado = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/Variant_Combat/Anims/AM_ChargedAttack.AM_ChargedAttack"));

	if (ACharacter* C = Personaje())
	{
		// Rapido y agil: corre mas, acelera al instante, doble salto y buen control en el aire.
		UCharacterMovementComponent* Mov = C->GetCharacterMovement();
		Mov->MaxWalkSpeed = 780.f;
		Mov->MaxAcceleration = 4200.f;
		Mov->BrakingDecelerationWalking = 3000.f;
		Mov->JumpZVelocity = 780.f;
		Mov->AirControl = 0.75f;
		C->JumpMaxCount = 2;
		VelocidadNormal = Mov->MaxWalkSpeed;

		// Modelo de Filo (Ronin de humo): usa el esqueleto del maniqui, asi sirven las mismas animaciones.
		if (USkeletalMesh* Modelo = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Personajes/Filo/SKM_Filo.SKM_Filo")))
		{
			C->GetMesh()->SetSkeletalMeshAsset(Modelo);
			C->GetMesh()->EmptyOverrideMaterials();
		}

		// Escudo de la guardia (un disco de luz al frente) y el anillo del Circulo de filos.
		UStaticMesh* Cil = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		UStaticMesh* Cubo = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		UMaterialInterface* Luz = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Nave/Materiales/MI_Nave_LuzNave.MI_Nave_LuzNave"));
		Escudo = NewObject<UStaticMeshComponent>(C, TEXT("EscudoGuardia"));
		Escudo->SetupAttachment(C->GetRootComponent());
		Escudo->SetStaticMesh(Cil);
		Escudo->SetMaterial(0, Luz);
		Escudo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Escudo->SetCastShadow(false);
		Escudo->SetRelativeLocation(FVector(70.f, 0.f, 10.f));
		Escudo->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
		Escudo->SetRelativeScale3D(FVector(1.1f, 1.1f, 0.02f));
		Escudo->SetVisibility(false);
		Escudo->RegisterComponent();
		for (int32 i = 0; i < 28; ++i)
		{
			UStaticMeshComponent* A = NewObject<UStaticMeshComponent>(C, *FString::Printf(TEXT("AnilloFilo%d"), i));
			A->SetStaticMesh(Cubo);
			A->SetMaterial(0, Luz);
			A->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			A->SetCastShadow(false);
			A->SetUsingAbsoluteLocation(true);
			A->SetUsingAbsoluteRotation(true);
			A->SetUsingAbsoluteScale(true);
			A->SetupAttachment(C->GetRootComponent());
			A->SetVisibility(false);
			A->RegisterComponent();
			Anillo.Add(A);
		}
	}
	CrearHud();
}

void UKitFilo::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GKits.Remove(this);
	if (Hud.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Hud.ToSharedRef());
	}
	Hud.Reset();
	Super::EndPlay(EndPlayReason);
}

void UKitFilo::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	ACharacter* C = Personaje();
	APlayerController* PC = C ? Cast<APlayerController>(C->GetController()) : nullptr;
	if (!PC)
	{
		return;
	}
	Reloj += DeltaTime;
	Ocupado = FMath::Max(0.f, Ocupado - DeltaTime);
	VentanaCombo = FMath::Max(0.f, VentanaCombo - DeltaTime);
	CdPaso = FMath::Max(0.f, CdPaso - DeltaTime);
	CdCirculo = FMath::Max(0.f, CdCirculo - DeltaTime);
	AvisoRestante = FMath::Max(0.f, AvisoRestante - DeltaTime);
	MensajeRestante = FMath::Max(0.f, MensajeRestante - DeltaTime);
	SinDano += DeltaTime;
	if (SinDano > 4.f)
	{
		Vida = FMath::Min(VidaMax, Vida + 8.f * DeltaTime); // se recupera si no le pegan
	}

	// Golpe del combo: llega un instante despues del clic, cuando la espada ya va pasando.
	if (GolpePendiente >= 0.f)
	{
		GolpePendiente -= DeltaTime;
		if (GolpePendiente < 0.f)
		{
			const bool bUltimo = GolpeCombo == 2;
			PegarEnArco(bUltimo ? 270.f : 230.f, bUltimo ? 35.f : 20.f, bUltimo ? 1.2f : 0.f);
		}
	}

	// Teclas (flancos). Con la terminal abierta no se lee nada.
	const bool bLibre = !(Bloqueado && Bloqueado());
	const bool bIzqAhora = bLibre && PC->IsInputKeyDown(EKeys::LeftMouseButton);
	const bool bDerAhora = bLibre && PC->IsInputKeyDown(EKeys::RightMouseButton);
	const bool bQAhora = bLibre && PC->IsInputKeyDown(EKeys::Q);
	const bool bRAhora = bLibre && PC->IsInputKeyDown(EKeys::R);

	const bool bEnCirculo = TiempoCirculo > 0.f;
	if (bEnCirculo)
	{
		ActualizarCirculo(DeltaTime);
	}
	else
	{
		if (bIzqAhora && !bIzq && !bGuardia)
		{
			Combo();
		}
		if (bQAhora && !bQ)
		{
			PasoFantasma();
		}
		if (bRAhora && !bR)
		{
			EmpezarCirculo();
		}
		// Guardia: mientras mantienes el clic derecho.
		if (bDerAhora && !bGuardia)
		{
			bGuardia = true;
			InicioGuardia = Reloj;
			MirarComoLaCamara();
		}
		else if (!bDerAhora && bGuardia)
		{
			bGuardia = false;
		}
		C->GetCharacterMovement()->MaxWalkSpeed = bGuardia ? 260.f : VelocidadNormal;
		if (Escudo)
		{
			Escudo->SetVisibility(bGuardia);
			const float Pulso = (Reloj - InicioGuardia) < VentanaParry ? 1.35f : 1.f; // brilla mas en la ventana de parry
			Escudo->SetRelativeScale3D(FVector(1.1f * Pulso, 1.1f * Pulso, 0.02f));
		}
	}
	bIzq = bIzqAhora;
	bDer = bDerAhora;
	bQ = bQAhora;
	bR = bRAhora;
}

void UKitFilo::MirarHacia(const FVector& Punto)
{
	if (ACharacter* C = Personaje())
	{
		FVector D = Punto - C->GetActorLocation();
		D.Z = 0.f;
		if (!D.IsNearlyZero())
		{
			C->SetActorRotation(D.Rotation());
		}
	}
}

void UKitFilo::MirarComoLaCamara()
{
	ACharacter* C = Personaje();
	if (C && C->GetController())
	{
		C->SetActorRotation(FRotator(0.f, C->GetController()->GetControlRotation().Yaw, 0.f));
	}
}

void UKitFilo::TocarSeccion(UAnimMontage* Montaje, FName Seccion, float Velocidad)
{
	ACharacter* C = Personaje();
	UAnimInstance* Anim = C && C->GetMesh() ? C->GetMesh()->GetAnimInstance() : nullptr;
	if (!Anim || !Montaje)
	{
		return;
	}
	Anim->Montage_Play(Montaje, Velocidad);
	Anim->Montage_JumpToSection(Seccion, Montaje);
	Anim->Montage_SetNextSection(Seccion, NAME_None, Montaje);
}

void UKitFilo::Combo()
{
	if (Ocupado > 0.f)
	{
		return;
	}
	ACharacter* C = Personaje();
	PasoCombo = VentanaCombo > 0.f ? (PasoCombo + 1) % 3 : 0;
	GolpeCombo = PasoCombo;
	MirarComoLaCamara();
	static const FName Secciones[] = { TEXT("Melee01"), TEXT("Melee02"), TEXT("Melee03") };
	TocarSeccion(MontajeCombo, Secciones[PasoCombo], 1.5f);
	// Se lanza un poco hacia adelante en cada corte (mas en el ultimo).
	C->LaunchCharacter(C->GetActorForwardVector() * (PasoCombo == 2 ? 900.f : 550.f), true, false);
	GolpePendiente = 0.12f;
	Ocupado = PasoCombo == 2 ? 0.45f : 0.28f;
	VentanaCombo = 0.9f;
}

void UKitFilo::PegarEnArco(float Alcance, float Dano, float Aturde, float Ancho)
{
	ACharacter* C = Personaje();
	if (!C)
	{
		return;
	}
	const FVector Pos = C->GetActorLocation();
	const FVector Fwd = C->GetActorForwardVector();
	// Destello del corte, cruzado y un poco inclinado (alterna el lado en cada golpe).
	const float Roll = GolpeCombo == 0 ? 25.f : (GolpeCombo == 1 ? -25.f : 0.f);
	AEfectoTajo::Crear(GetWorld(), Pos + Fwd * 110.f + FVector(0.f, 0.f, 20.f),
		FRotator(0.f, C->GetActorRotation().Yaw + 90.f, Roll), Alcance * 1.1f, false, 0.16f);

	for (TActorIterator<AMonstruoPrueba> It(GetWorld()); It; ++It)
	{
		if (!It->EstaVivo())
		{
			continue;
		}
		FVector D = It->GetActorLocation() - Pos;
		D.Z = 0.f;
		if (D.Size() < Alcance + 60.f && FVector::DotProduct(D.GetSafeNormal(), Fwd) > Ancho)
		{
			It->RecibirDano(Dano, Pos);
			if (Aturde > 0.f)
			{
				It->Aturdir(Aturde);
			}
		}
	}
}

AMonstruoPrueba* UKitFilo::ObjetivoApuntado() const
{
	ACharacter* C = Personaje();
	APlayerController* PC = C ? Cast<APlayerController>(C->GetController()) : nullptr;
	if (!PC || !PC->PlayerCameraManager)
	{
		return nullptr;
	}
	const FVector Cam = PC->PlayerCameraManager->GetCameraLocation();
	const FVector Mira = PC->PlayerCameraManager->GetCameraRotation().Vector();
	AMonstruoPrueba* Mejor = nullptr;
	float MejorPuntos = -1.f;
	for (TActorIterator<AMonstruoPrueba> It(GetWorld()); It; ++It)
	{
		if (!It->EstaVivo())
		{
			continue;
		}
		const float Dist = FVector::Dist(It->GetActorLocation(), C->GetActorLocation());
		if (Dist > 1600.f)
		{
			continue;
		}
		const float Cos = FVector::DotProduct((It->GetActorLocation() + FVector(0.f, 0.f, 80.f) - Cam).GetSafeNormal(), Mira);
		if (Cos < 0.8f && Dist > 500.f)
		{
			continue;
		}
		const float Puntos = Cos * 2.f - Dist / 1600.f;
		if (Puntos > MejorPuntos)
		{
			MejorPuntos = Puntos;
			Mejor = *It;
		}
	}
	return Mejor;
}

void UKitFilo::PasoFantasma()
{
	ACharacter* C = Personaje();
	if (!C || CdPaso > 0.f)
	{
		return;
	}
	AMonstruoPrueba* M = ObjetivoApuntado();
	if (!M)
	{
		Mensaje(TEXT("Sin objetivo"), FLinearColor(0.7f, 0.7f, 0.7f), 0.8f);
		return;
	}
	// Rastro de luz donde estabas, y apareces detras del monstruo.
	const FVector Antes = C->GetActorLocation();
	FVector Hacia = M->GetActorLocation() - Antes;
	Hacia.Z = 0.f;
	const FVector Dir = Hacia.GetSafeNormal();
	for (int32 i = 0; i < 5; ++i)
	{
		const FVector P = FMath::Lerp(Antes, M->GetActorLocation(), i / 5.f);
		AEfectoTajo::Crear(GetWorld(), P, FRotator(0.f, Dir.Rotation().Yaw, 90.f), 140.f, false, 0.25f + i * 0.04f);
	}
	const FVector Detras = M->GetActorLocation() + Dir * 170.f;
	C->TeleportTo(FVector(Detras.X, Detras.Y, M->GetActorLocation().Z + C->GetDefaultHalfHeight() + 5.f), (-Dir).Rotation());
	C->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	MirarHacia(M->GetActorLocation());
	TocarSeccion(MontajeCombo, TEXT("Melee03"), 1.6f);
	M->RecibirDano(30.f, C->GetActorLocation());
	M->Aturdir(2.f);
	AEfectoTajo::Crear(GetWorld(), M->GetActorLocation() + FVector(0.f, 0.f, 90.f), FRotator(0.f, Dir.Rotation().Yaw + 90.f, 40.f), 260.f, false, 0.22f);
	AEfectoTajo::Crear(GetWorld(), M->GetActorLocation() + FVector(0.f, 0.f, 90.f), FRotator(0.f, Dir.Rotation().Yaw + 90.f, -40.f), 260.f, false, 0.26f);
	CdPaso = EsperaPaso;
	Ocupado = 0.3f;
}

void UKitFilo::EmpezarCirculo()
{
	ACharacter* C = Personaje();
	if (!C || CdCirculo > 0.f)
	{
		return;
	}
	TiempoCirculo = DuracionCirculo;
	TicCirculo = 0.f;
	bGuardia = false;
	if (Escudo)
	{
		Escudo->SetVisibility(false);
	}
	C->GetCharacterMovement()->StopMovementImmediately();
	C->GetCharacterMovement()->DisableMovement();
	TocarSeccion(MontajeCargado, TEXT("Charge"), 1.f);
	if (UAnimInstance* Anim = C->GetMesh() ? C->GetMesh()->GetAnimInstance() : nullptr)
	{
		Anim->Montage_SetNextSection(TEXT("Charge"), TEXT("Charge"), MontajeCargado); // se queda en la pose
	}
	const FVector Centro = C->GetActorLocation() - FVector(0.f, 0.f, C->GetDefaultHalfHeight() - 3.f);
	for (int32 i = 0; i < Anillo.Num(); ++i)
	{
		Anillo[i]->SetVisibility(true);
		Anillo[i]->SetWorldLocation(Centro);
	}
	Mensaje(TEXT("Circulo de filos"), FLinearColor(0.5f, 0.9f, 1.f), 1.f);
}

void UKitFilo::ActualizarCirculo(float Dt)
{
	ACharacter* C = Personaje();
	TiempoCirculo -= Dt;
	TicCirculo -= Dt;
	const FVector Centro = C->GetActorLocation() - FVector(0.f, 0.f, C->GetDefaultHalfHeight() - 3.f);

	// El anillo gira despacio en el piso.
	for (int32 i = 0; i < Anillo.Num(); ++i)
	{
		const float A = (i / float(Anillo.Num())) * 2.f * PI + Reloj * 0.8f;
		const FVector P = Centro + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * RadioCirculo;
		Anillo[i]->SetWorldLocation(P);
		Anillo[i]->SetWorldRotation(FRotator(0.f, FMath::RadiansToDegrees(A) + 90.f, 0.f));
		Anillo[i]->SetWorldScale3D(FVector(0.8f, 0.06f, 0.03f));
	}

	// Cada 0.25 s, todo lo que este dentro recibe un tajo desde un angulo al azar.
	if (TicCirculo <= 0.f)
	{
		TicCirculo = 0.25f;
		for (TActorIterator<AMonstruoPrueba> It(GetWorld()); It; ++It)
		{
			if (It->EstaVivo() && FVector::Dist2D(It->GetActorLocation(), Centro) < RadioCirculo)
			{
				It->RecibirDano(10.f, Centro);
				It->Aturdir(0.4f);
				AEfectoTajo::Crear(GetWorld(), It->GetActorLocation() + FVector(0.f, 0.f, FMath::FRandRange(50.f, 140.f)),
					FRotator(0.f, FMath::FRandRange(0.f, 360.f), FMath::FRandRange(-60.f, 60.f)), 230.f, false, 0.14f);
			}
		}
	}
	if (TiempoCirculo <= 0.f)
	{
		TerminarCirculo();
	}
}

void UKitFilo::TerminarCirculo()
{
	ACharacter* C = Personaje();
	TiempoCirculo = 0.f;
	CdCirculo = EsperaCirculo;
	for (UStaticMeshComponent* A : Anillo)
	{
		A->SetVisibility(false);
	}
	if (C)
	{
		C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		TocarSeccion(MontajeCargado, TEXT("Attack"), 1.2f);
		// Corte final: todo lo que quedo adentro recibe un golpe fuerte.
		const FVector Centro = C->GetActorLocation();
		for (TActorIterator<AMonstruoPrueba> It(GetWorld()); It; ++It)
		{
			if (It->EstaVivo() && FVector::Dist2D(It->GetActorLocation(), Centro) < RadioCirculo)
			{
				It->RecibirDano(30.f, Centro);
			}
		}
		for (int32 i = 0; i < 6; ++i)
		{
			AEfectoTajo::Crear(GetWorld(), Centro + FVector(0.f, 0.f, 20.f), FRotator(0.f, i * 30.f, 0.f), RadioCirculo * 2.f, false, 0.25f);
		}
	}
}

void UKitFilo::AvisoDeAtaque(AMonstruoPrueba* Monstruo, float Segundos)
{
	ACharacter* C = Personaje();
	if (!C || !Monstruo)
	{
		return;
	}
	// Instinto: avisa solo si el golpe va contigo (el monstruo esta cerca).
	if (FVector::Dist2D(C->GetActorLocation(), Monstruo->GetActorLocation()) < 500.f)
	{
		AvisoDe = Monstruo;
		AvisoRestante = Segundos;
	}
}

void UKitFilo::RecibirGolpe(AMonstruoPrueba* Monstruo, float Dano)
{
	ACharacter* C = Personaje();
	if (!C || !Monstruo)
	{
		return;
	}
	AvisoRestante = 0.f;
	FVector Hacia = Monstruo->GetActorLocation() - C->GetActorLocation();
	Hacia.Z = 0.f;
	const bool bDeFrente = FVector::DotProduct(Hacia.GetSafeNormal(), C->GetActorForwardVector()) > 0.f;

	if (TiempoCirculo > 0.f)
	{
		return; // en el circulo nadie llega a pegarte bien
	}
	if (bGuardia && bDeFrente)
	{
		if (Reloj - InicioGuardia <= VentanaParry)
		{
			// Parry: desvias el golpe y contraatacas.
			Monstruo->Aturdir(2.5f);
			Monstruo->RecibirDano(40.f, C->GetActorLocation());
			MirarHacia(Monstruo->GetActorLocation());
			TocarSeccion(MontajeCombo, TEXT("Melee02"), 1.8f);
			AEfectoTajo::Crear(GetWorld(), Monstruo->GetActorLocation() + FVector(0.f, 0.f, 100.f), FRotator(0.f, Hacia.Rotation().Yaw + 90.f, 30.f), 280.f, true, 0.3f);
			AEfectoTajo::Crear(GetWorld(), Monstruo->GetActorLocation() + FVector(0.f, 0.f, 100.f), FRotator(0.f, Hacia.Rotation().Yaw + 90.f, -30.f), 280.f, true, 0.34f);
			Mensaje(TEXT("PARRY!"), FLinearColor(1.f, 0.8f, 0.3f), 1.f);
		}
		else
		{
			C->LaunchCharacter(-Hacia.GetSafeNormal() * 500.f, true, false);
			Mensaje(TEXT("Bloqueado"), FLinearColor(0.5f, 0.9f, 1.f), 0.7f);
		}
		return;
	}

	Vida -= Dano;
	SinDano = 0.f;
	C->LaunchCharacter(-Hacia.GetSafeNormal() * 700.f + FVector(0.f, 0.f, 200.f), true, true);
	if (Vida <= 0.f)
	{
		Vida = VidaMax;
		if (PuntoReaparecer)
		{
			C->TeleportTo(PuntoReaparecer(), C->GetActorRotation());
		}
		Mensaje(TEXT("Caiste... vuelves a la tienda"), FLinearColor(1.f, 0.4f, 0.4f), 2.f);
	}
}

void UKitFilo::Mensaje(const FString& Texto, const FLinearColor& Color, float Segundos)
{
	TextoMensaje = Texto;
	ColorMensaje = Color;
	MensajeRestante = Segundos;
}

FString UKitFilo::TextoAviso() const
{
	// De donde viene el golpe, visto desde la camara.
	ACharacter* C = Personaje();
	APlayerController* PC = C ? Cast<APlayerController>(C->GetController()) : nullptr;
	if (!AvisoDe.IsValid() || !PC)
	{
		return TEXT("!");
	}
	FVector D = AvisoDe->GetActorLocation() - C->GetActorLocation();
	D.Z = 0.f;
	const float Yaw = FRotator::NormalizeAxis(D.Rotation().Yaw - PC->GetControlRotation().Yaw);
	if (FMath::Abs(Yaw) < 45.f) return TEXT("!  ATAQUE AL FRENTE  !");
	if (FMath::Abs(Yaw) > 135.f) return TEXT("!  ATAQUE POR DETRAS  !");
	return Yaw > 0.f ? TEXT("!  ATAQUE POR LA DERECHA  >>") : TEXT("<<  ATAQUE POR LA IZQUIERDA  !");
}

FString UKitFilo::TextoHabilidades() const
{
	auto Cd = [](float T) { return T > 0.f ? FString::Printf(TEXT("%.0fs"), FMath::CeilToFloat(T)) : FString(TEXT("listo")); };
	return FString::Printf(TEXT("FILO   Vida %d/%d\n[Clic izq] Combo   [Clic der] Guardia   [Q] Paso fantasma: %s   [R] Circulo de filos: %s"),
		FMath::CeilToInt(Vida), FMath::RoundToInt(VidaMax), *Cd(CdPaso), *Cd(CdCirculo));
}

void UKitFilo::CrearHud()
{
	if (!GEngine || !GEngine->GameViewport || Hud.IsValid())
	{
		return;
	}
	TWeakObjectPtr<UKitFilo> Yo(this);
	Hud = SNew(SOverlay)
		.Visibility(EVisibility::HitTestInvisible)

		// Habilidades y vida, abajo a la izquierda.
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(20.f, 0.f, 0.f, 20.f))
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.02f, 0.03f, 0.05f, 0.7f))
			.Padding(FMargin(10.f, 6.f))
			.Visibility_Lambda([Yo]() { return Yo.IsValid() && !(Yo->Bloqueado && Yo->Bloqueado()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
				.ColorAndOpacity(FLinearColor(0.75f, 0.92f, 1.f))
				.Text_Lambda([Yo]() { return Yo.IsValid() ? FText::FromString(Yo->TextoHabilidades()) : FText::GetEmpty(); })
			]
		]

		// Pasiva Instinto: aviso rojo arriba al centro.
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.f, 150.f, 0.f, 0.f))
		[
			SNew(STextBlock)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 30))
			.ColorAndOpacity_Lambda([Yo]()
			{
				const float A = Yo.IsValid() ? 0.6f + 0.4f * FMath::Abs(FMath::Sin(Yo->Reloj * 20.f)) : 1.f;
				return FSlateColor(FLinearColor(1.f, 0.2f, 0.15f, A));
			})
			.Visibility_Lambda([Yo]() { return Yo.IsValid() && Yo->AvisoRestante > 0.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			.Text_Lambda([Yo]() { return Yo.IsValid() ? FText::FromString(Yo->TextoAviso()) : FText::GetEmpty(); })
		]

		// Mensajes cortos (Parry, Bloqueado...), al centro un poco abajo.
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.Padding(FMargin(0.f, 160.f, 0.f, 0.f))
		[
			SNew(STextBlock)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 24))
			.ColorAndOpacity_Lambda([Yo]() { return Yo.IsValid() ? FSlateColor(Yo->ColorMensaje) : FSlateColor(FLinearColor::White); })
			.Visibility_Lambda([Yo]() { return Yo.IsValid() && Yo->MensajeRestante > 0.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			.Text_Lambda([Yo]() { return Yo.IsValid() ? FText::FromString(Yo->TextoMensaje) : FText::GetEmpty(); })
		];
	GEngine->GameViewport->AddViewportWidgetContent(Hud.ToSharedRef(), 5);
}
