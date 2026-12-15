#include "KitFilo.h"
#include "FiloAnimInstance.h"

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
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimSequence.h"
#include "UObject/ConstructorHelpers.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Widgets/Text/STextBlock.h"

// =====================================================================
// Efectos: tajo en media luna y nube de niebla
// =====================================================================

namespace
{
	TArray<TWeakObjectPtr<UKitFilo>> GKits;

	// Colores de Filo: tajos rojo vivo con centro blanco, final dorado, espaditas de acero palido.
	const FLinearColor ColorTajo(1.0f, 0.30f, 0.20f);
	const FLinearColor ColorTajoClaro(1.0f, 0.75f, 0.65f);
	const FLinearColor ColorDorado(1.0f, 0.68f, 0.28f);
	const FLinearColor ColorEspadita(0.75f, 0.85f, 1.0f);

	const TCHAR* RutaTajo = TEXT("/Game/Personajes/Filo/Efectos/SM_Tajo.SM_Tajo");
	const TCHAR* RutaMatTajo = TEXT("/Game/Personajes/Filo/Efectos/M_Filo_Tajo.M_Filo_Tajo");
	const TCHAR* RutaEspadita = TEXT("/Game/Personajes/Filo/Efectos/SM_Espadita.SM_Espadita");
	const TCHAR* RutaAnillo = TEXT("/Game/Personajes/Filo/Efectos/SM_Anillo.SM_Anillo");
	const TCHAR* RutaMatBrillo = TEXT("/Game/Personajes/Filo/Efectos/M_Filo_Brillo.M_Filo_Brillo");
	const TCHAR* RutaMatNiebla = TEXT("/Game/Personajes/Filo/Efectos/M_Filo_Niebla.M_Filo_Niebla");

	float SalidaSuave(float T)
	{
		T = FMath::Clamp(T, 0.f, 1.f);
		return 1.f - (1.f - T) * (1.f - T);
	}
}

AEfectoTajo::AEfectoTajo()
{
	PrimaryActorTick.bCanEverTick = true;
	Hoja = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Hoja"));
	SetRootComponent(Hoja);
	Hoja->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Hoja->SetCastShadow(false);
	Hoja->SetMobility(EComponentMobility::Movable);
}

AEfectoTajo* AEfectoTajo::Crear(UWorld* World, const FVector& Centro, const FRotator& Giro, float InRadio, const FLinearColor& Color,
	float InVida, bool bInInvertir, float InBrillo)
{
	if (!World)
	{
		return nullptr;
	}
	UStaticMesh* Malla = LoadObject<UStaticMesh>(nullptr, RutaTajo);
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, RutaMatTajo);
	if (!Malla || !Material)
	{
		return nullptr;
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEfectoTajo* E = World->SpawnActor<AEfectoTajo>(AEfectoTajo::StaticClass(), Centro, Giro, P);
	if (!E)
	{
		return nullptr;
	}
	E->Hoja->SetStaticMesh(Malla);
	E->Mat = UMaterialInstanceDynamic::Create(Material, E);
	E->Mat->SetVectorParameterValue(TEXT("Color"), Color);
	E->Hoja->SetMaterial(0, E->Mat);
	E->Radio = InRadio;
	E->Vida = FMath::Max(0.05f, InVida);
	E->Brillo = InBrillo;
	E->bInvertir = bInInvertir;
	E->Tick(0.f);
	return E;
}

void AEfectoTajo::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Edad += DeltaSeconds;
	const float T = FMath::Clamp(Edad / Vida, 0.f, 1.f);
	// La cabeza recorre la media luna en el primer tercio; despues la estela se va apagando detras.
	const float Avance = 1.75f * SalidaSuave(T);
	const float Fuerza = Brillo * (1.f - T * T * T);
	const float S = Radio / 100.f * (0.94f + 0.1f * SalidaSuave(T));
	Hoja->SetRelativeScale3D(FVector(S, bInvertir ? -S : S, S));
	if (Mat)
	{
		Mat->SetScalarParameterValue(TEXT("Avance"), Avance);
		Mat->SetScalarParameterValue(TEXT("Fuerza"), Fuerza);
	}
	if (Edad >= Vida)
	{
		Destroy();
	}
}

AEfectoNiebla::AEfectoNiebla()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Raiz")));
}

AEfectoNiebla* AEfectoNiebla::Crear(UWorld* World, const FVector& Donde, float InTam, float InVida, int32 NumBolas)
{
	if (!World)
	{
		return nullptr;
	}
	UStaticMesh* Esfera = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, RutaMatNiebla);
	if (!Esfera || !Material)
	{
		return nullptr;
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEfectoNiebla* E = World->SpawnActor<AEfectoNiebla>(AEfectoNiebla::StaticClass(), Donde, FRotator::ZeroRotator, P);
	if (!E)
	{
		return nullptr;
	}
	E->Tam = InTam;
	E->Vida = FMath::Max(0.1f, InVida);
	for (int32 i = 0; i < NumBolas; ++i)
	{
		UStaticMeshComponent* B = NewObject<UStaticMeshComponent>(E);
		B->SetStaticMesh(Esfera);
		B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		B->SetCastShadow(false);
		B->SetupAttachment(E->GetRootComponent());
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Material, B);
		// Humo oscuro; algunas bolas con un toque rojizo (el brillo de Filo dentro de la niebla).
		const float Tono = FMath::FRandRange(0.f, 1.f);
		M->SetVectorParameterValue(TEXT("Color"), Tono > 0.8f ? FLinearColor(0.22f, 0.05f, 0.05f) : FLinearColor(0.07f + 0.04f * Tono, 0.07f + 0.04f * Tono, 0.1f + 0.05f * Tono));
		M->SetScalarParameterValue(TEXT("Fuerza"), 0.f);
		B->SetMaterial(0, M);
		B->RegisterComponent();
		E->Bolas.Add(B);
		E->Mats.Add(M);
		// Salen hacia los lados (mas que hacia arriba), desde el cuerpo.
		FVector D = FMath::VRand();
		D.Z = FMath::Abs(D.Z) * 0.5f;
		E->Salida.Add(D.GetSafeNormal() * FMath::FRandRange(40.f, 110.f) * InTam + FVector(0.f, 0.f, FMath::FRandRange(-60.f, 60.f) * InTam));
		E->Escala.Add(FMath::FRandRange(0.7f, 1.25f));
		E->Retraso.Add(FMath::FRandRange(0.f, 0.12f));
	}
	E->Tick(0.f);
	return E;
}

void AEfectoNiebla::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Edad += DeltaSeconds;
	for (int32 i = 0; i < Bolas.Num(); ++i)
	{
		const float T = FMath::Clamp((Edad - Retraso[i]) / (Vida - Retraso[i]), 0.f, 1.f);
		const float Sale = SalidaSuave(T);
		Bolas[i]->SetRelativeLocation(Salida[i] * Sale + FVector(0.f, 0.f, 45.f * Tam * T));
		Bolas[i]->SetRelativeScale3D(FVector(Tam * Escala[i] * (0.3f + 0.85f * Sale)));
		// Aparece de golpe y se desvanece despacio.
		const float Opacidad = 0.6f * FMath::Min(1.f, T * 10.f) * FMath::Pow(1.f - T, 1.5f);
		Mats[i]->SetScalarParameterValue(TEXT("Fuerza"), Edad < Retraso[i] ? 0.f : Opacidad);
	}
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
	auto Anim = [](const TCHAR* Nombre)
	{
		return LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Personajes/Filo/Anims/%s.%s"), Nombre, Nombre));
	};
	AnimCortes = { Anim(TEXT("Filo_Corte1")), Anim(TEXT("Filo_Corte2")), Anim(TEXT("Filo_Corte3")) };
	AnimPaso = Anim(TEXT("Filo_Paso"));
	AnimCirculoCarga = Anim(TEXT("Filo_CirculoCarga"));
	AnimCirculoFinal = Anim(TEXT("Filo_CirculoFinal"));
	AnimGuardia = Anim(TEXT("Filo_Guardia"));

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

		// Camara de tercera persona estilo Risk of Rain 2: detras y un poco arriba del personaje,
		// que queda abajo de la mira; mas cerca y con un poco de retraso suave al moverse.
		if (USpringArmComponent* Brazo = C->FindComponentByClass<USpringArmComponent>())
		{
			Brazo->TargetArmLength = 380.f;
			Brazo->SocketOffset = FVector(0.f, 0.f, 75.f);
			Brazo->bEnableCameraLag = true;
			Brazo->CameraLagSpeed = 16.f;
		}
		if (UCameraComponent* Cam = C->FindComponentByClass<UCameraComponent>())
		{
			Cam->SetFieldOfView(95.f);
			Cam->SetRelativeRotation(FRotator(-6.f, 0.f, 0.f));
		}

		// Modelo de Filo (Ronin de humo): usa el esqueleto del maniqui, asi sirven las mismas animaciones.
		if (USkeletalMesh* Modelo = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Personajes/Filo/SKM_Filo.SKM_Filo")))
		{
			C->GetMesh()->SetSkeletalMeshAsset(Modelo);
			C->GetMesh()->EmptyOverrideMaterials();
			// Animacion propia de Filo (quieto, correr, saltar, voltereta...) con los ataques encima.
			C->GetMesh()->SetAnimInstanceClass(UFiloAnimInstance::StaticClass());
		}

		// Anillo del Circulo de filos.
		UStaticMesh* Cubo = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		UMaterialInterface* Luz = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Nave/Materiales/MI_Nave_LuzNave.MI_Nave_LuzNave"));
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

		// Burbuja de filos: espaditas de luz que orbitan dentro del circulo, en orbitas inclinadas.
		UStaticMesh* MallaEspadita = LoadObject<UStaticMesh>(nullptr, RutaEspadita);
		UMaterialInterface* Brillo = LoadObject<UMaterialInterface>(nullptr, RutaMatBrillo);
		if (MallaEspadita && Brillo)
		{
			for (int32 i = 0; i < 22; ++i)
			{
				UStaticMeshComponent* E = NewObject<UStaticMeshComponent>(C, *FString::Printf(TEXT("EspaditaFilo%d"), i));
				E->SetStaticMesh(MallaEspadita);
				UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Brillo, E);
				M->SetVectorParameterValue(TEXT("Color"), i % 4 == 0 ? ColorTajo : ColorEspadita);
				E->SetMaterial(0, M);
				E->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				E->SetCastShadow(false);
				E->SetUsingAbsoluteLocation(true);
				E->SetUsingAbsoluteRotation(true);
				E->SetUsingAbsoluteScale(true);
				E->SetupAttachment(C->GetRootComponent());
				E->SetVisibility(false);
				E->RegisterComponent();
				Espaditas.Add(E);
				MatEspaditas.Add(M);
				FOrbitaFilo O;
				O.Radio = FMath::FRandRange(0.4f, 0.85f);
				O.Alto = FMath::FRandRange(50.f, 300.f);
				O.Vel = FMath::FRandRange(2.2f, 3.6f) * (i % 2 == 0 ? 1.f : -1.f);
				O.Fase = FMath::FRandRange(0.f, 2.f * PI);
				O.Inclina = FMath::FRandRange(-30.f, 30.f);
				O.GiroInclina = FMath::FRandRange(0.f, 360.f);
				Orbitas.Add(O);
			}
		}
		UStaticMesh* MallaAnillo = LoadObject<UStaticMesh>(nullptr, RutaAnillo);
		if (MallaAnillo && Brillo)
		{
			AroPiso = NewObject<UStaticMeshComponent>(C, TEXT("AroPisoFilo"));
			AroPiso->SetStaticMesh(MallaAnillo);
			MatAro = UMaterialInstanceDynamic::Create(Brillo, AroPiso);
			MatAro->SetVectorParameterValue(TEXT("Color"), ColorTajo);
			AroPiso->SetMaterial(0, MatAro);
			AroPiso->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			AroPiso->SetCastShadow(false);
			AroPiso->SetUsingAbsoluteLocation(true);
			AroPiso->SetUsingAbsoluteRotation(true);
			AroPiso->SetUsingAbsoluteScale(true);
			AroPiso->SetupAttachment(C->GetRootComponent());
			AroPiso->SetVisibility(false);
			AroPiso->RegisterComponent();
		}
	}
	CrearHud();

	// Prueba automatica (UnrealEditor.exe JeanErick.uproject -game -FotoFilo): saca fotos de Filo quieto,
	// corriendo, saltando y en la voltereta, y cierra el juego. Sirve para revisar colores y animaciones.
	if (FParse::Param(FCommandLine::Get(), TEXT("FotoFilo")))
	{
		auto Foto = [this]()
		{
			ACharacter* C = Personaje();
			if (APlayerController* PC = C ? Cast<APlayerController>(C->GetController()) : nullptr)
			{
				PC->ConsoleCommand(TEXT("HighResShot 1"));
			}
		};
		Despues(3.f, [this]()
		{
			ACharacter* C = Personaje();
			if (APlayerController* PC = C ? Cast<APlayerController>(C->GetController()) : nullptr)
			{
				PC->SetControlRotation(FRotator(-12.f, C->GetActorRotation().Yaw + 150.f, 0.f));
			}
		});
		Despues(4.f, Foto);
		Despues(4.5f, [this]()
		{
			ACharacter* C = Personaje();
			APlayerController* PC = C ? Cast<APlayerController>(C->GetController()) : nullptr;
			if (PC)
			{
				DirPrueba = -FRotator(0.f, PC->GetControlRotation().Yaw - 25.f, 0.f).Vector();
				CorrerPrueba = 3.f;
			}
		});
		Despues(5.6f, Foto);
		Despues(6.0f, [this]() { if (ACharacter* C = Personaje()) { C->Jump(); } });
		Despues(6.25f, Foto);
		Despues(6.4f, [this]() { if (ACharacter* C = Personaje()) { C->StopJumping(); } });
		Despues(6.55f, [this]() { if (ACharacter* C = Personaje()) { C->Jump(); } });
		Despues(6.72f, Foto);
		Despues(6.9f, [this]() { if (ACharacter* C = Personaje()) { C->StopJumping(); } });
		Despues(9.f, [this]() { GEngine->Exec(GetWorld(), TEXT("quit")); });
	}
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
	if (CorrerPrueba > 0.f)
	{
		CorrerPrueba -= DeltaTime;
		C->AddMovementInput(DirPrueba);
	}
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

	// Lo que estaba esperando su momento (tajos y golpes que llegan cuando la espada ya va pasando).
	for (int32 i = 0; i < Pendientes.Num();)
	{
		Pendientes[i].Falta -= DeltaTime;
		if (Pendientes[i].Falta <= 0.f)
		{
			TFunction<void()> Que = MoveTemp(Pendientes[i].Que);
			Pendientes.RemoveAt(i);
			if (Que)
			{
				Que();
			}
		}
		else
		{
			++i;
		}
	}
	if (FinBurbuja > 0.f)
	{
		ActualizarBurbuja(DeltaTime);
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
		// Guardia: mientras mantienes el clic derecho pone la katana de frente y se planta.
		if (bDerAhora && !bGuardia && Ocupado <= 0.f)
		{
			bGuardia = true;
			InicioGuardia = Reloj;
			MirarComoLaCamara();
			TocarAnim(AnimGuardia, 1.f, 0.07f, 0.15f, 1000);
			// Destello a lo largo de la hoja: la ventana del parry.
			AEfectoTajo::Crear(GetWorld(), PuntoDeGuardia() - C->GetActorForwardVector() * 40.f, FRotator(0.f, C->GetActorRotation().Yaw, 0.f), 60.f, ColorDorado, VentanaParry, true, 4.f);
		}
		else if (!bDerAhora && bGuardia)
		{
			bGuardia = false;
			if (UAnimInstance* Anim = C->GetMesh() ? C->GetMesh()->GetAnimInstance() : nullptr)
			{
				Anim->StopSlotAnimation(0.15f, TEXT("DefaultSlot"));
			}
		}
		C->GetCharacterMovement()->MaxWalkSpeed = bGuardia ? 0.f : VelocidadNormal;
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

bool UKitFilo::TocarAnim(UAnimSequence* Seq, float Velocidad, float Entrada, float Salida, int32 Vueltas)
{
	ACharacter* C = Personaje();
	UAnimInstance* Anim = C && C->GetMesh() ? C->GetMesh()->GetAnimInstance() : nullptr;
	if (!Anim || !Seq)
	{
		return false;
	}
	return Anim->PlaySlotAnimationAsDynamicMontage(Seq, TEXT("DefaultSlot"), Entrada, Salida, Velocidad, Vueltas) != nullptr;
}

void UKitFilo::Despues(float Segundos, TFunction<void()> Que)
{
	FPendienteFilo P;
	P.Falta = Segundos;
	P.Que = MoveTemp(Que);
	Pendientes.Add(MoveTemp(P));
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
	// Cada corte tiene su animacion de katana; el tajo de luz sale cuando la espada empieza a pasar
	// y el golpe llega a la mitad del corte.
	static const FName Secciones[] = { TEXT("Melee01"), TEXT("Melee02"), TEXT("Melee03") };
	const float Vel = 1.3f;
	const bool bConAnim = AnimCortes.IsValidIndex(PasoCombo) && TocarAnim(AnimCortes[PasoCombo], Vel, 0.05f, 0.22f);
	if (!bConAnim)
	{
		TocarSeccion(MontajeCombo, Secciones[PasoCombo], 1.5f);
	}
	// Cuadros (a 30 por segundo) donde la espada empieza a cortar y donde pasa por el centro.
	static const float CuadroTajo[] = { 4.f, 4.f, 7.f };
	static const float CuadroGolpe[] = { 7.f, 8.f, 10.f };
	const int32 Paso = PasoCombo;
	const float TTajo = bConAnim ? CuadroTajo[Paso] / 30.f / Vel : 0.06f;
	const float TGolpe = bConAnim ? CuadroGolpe[Paso] / 30.f / Vel : 0.12f;
	// Se lanza un poco hacia adelante en cada corte (mas en el ultimo, justo cuando baja la espada).
	Despues(TTajo * 0.6f, [this, Paso]()
	{
		if (ACharacter* Ch = Personaje())
		{
			Ch->LaunchCharacter(Ch->GetActorForwardVector() * (Paso == 2 ? 850.f : 500.f), true, false);
		}
	});
	Despues(TTajo, [this, Paso]() { TajoDelCombo(Paso); });
	Despues(TGolpe, [this, Paso]()
	{
		const bool bUltimo = Paso == 2;
		PegarEnArco(bUltimo ? 280.f : 240.f, bUltimo ? 35.f : 20.f, bUltimo ? 1.2f : 0.f);
		if (bUltimo)
		{
			// El golpe de arriba abajo levanta polvo de niebla al frente.
			if (ACharacter* Ch = Personaje())
			{
				AEfectoNiebla::Crear(GetWorld(), Ch->GetActorLocation() + Ch->GetActorForwardVector() * 130.f - FVector(0.f, 0.f, 70.f), 0.7f, 0.6f, 7);
			}
		}
	});
	Ocupado = Paso == 2 ? 0.5f : TGolpe + 0.08f;
	VentanaCombo = 0.9f;
}

void UKitFilo::TajoDelCombo(int32 Paso)
{
	ACharacter* C = Personaje();
	if (!C)
	{
		return;
	}
	const FVector Pos = C->GetActorLocation();
	const FVector Fwd = C->GetActorForwardVector();
	const float Yaw = C->GetActorRotation().Yaw;
	// Corte 1: horizontal, de derecha a izquierda. Corte 2: diagonal hacia arriba, de abajo-izquierda
	// a arriba-derecha. Corte 3: vertical, de arriba abajo, mas grande.
	switch (Paso)
	{
	case 0:
		AEfectoTajo::Crear(GetWorld(), Pos - Fwd * 30.f + FVector(0.f, 0.f, 25.f), FRotator(-4.f, Yaw, -12.f), 200.f, ColorTajo, 0.24f, true, 7.f);
		AEfectoTajo::Crear(GetWorld(), Pos - Fwd * 20.f + FVector(0.f, 0.f, 25.f), FRotator(-4.f, Yaw, -12.f), 170.f, ColorTajoClaro, 0.2f, true, 4.f);
		break;
	case 1:
		AEfectoTajo::Crear(GetWorld(), Pos - Fwd * 30.f + FVector(0.f, 0.f, 30.f), FRotator(0.f, Yaw, -38.f), 200.f, ColorTajo, 0.24f, false, 7.f);
		AEfectoTajo::Crear(GetWorld(), Pos - Fwd * 20.f + FVector(0.f, 0.f, 30.f), FRotator(0.f, Yaw, -38.f), 170.f, ColorTajoClaro, 0.2f, false, 4.f);
		break;
	default:
		AEfectoTajo::Crear(GetWorld(), Pos - Fwd * 10.f + FVector(0.f, 0.f, 10.f), FRotator(0.f, Yaw, 90.f), 230.f, ColorTajo, 0.3f, false, 9.f);
		AEfectoTajo::Crear(GetWorld(), Pos + FVector(0.f, 0.f, 10.f), FRotator(0.f, Yaw, 90.f), 195.f, ColorDorado, 0.26f, false, 5.f);
		break;
	}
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
			// Chispa del impacto: un tajo chico cruzado sobre el monstruo.
			AEfectoTajo::Crear(GetWorld(), It->GetActorLocation() + FVector(0.f, 0.f, FMath::FRandRange(70.f, 120.f)),
				FRotator(FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(0.f, 360.f), FMath::FRandRange(0.f, 180.f)), 70.f, ColorTajoClaro, 0.16f, false, 5.f);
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
	// Se deshace en niebla donde estaba, deja un rastro de humo y reaparece detras del monstruo
	// saliendo de otra nube, con un corte desde la cadera.
	const FVector Antes = C->GetActorLocation();
	FVector Hacia = M->GetActorLocation() - Antes;
	Hacia.Z = 0.f;
	const FVector Dir = Hacia.GetSafeNormal();
	AEfectoNiebla::Crear(GetWorld(), Antes, 1.15f, 1.0f, 12);
	const int32 Rastro = 5;
	for (int32 i = 1; i < Rastro; ++i)
	{
		const FVector P = FMath::Lerp(Antes, M->GetActorLocation(), i / float(Rastro)) + FVector(0.f, 0.f, -20.f);
		AEfectoNiebla::Crear(GetWorld(), P, 0.45f, 0.45f + i * 0.06f, 4);
	}
	const FVector Detras = M->GetActorLocation() + Dir * 170.f;
	const FVector Llegada(Detras.X, Detras.Y, M->GetActorLocation().Z + C->GetDefaultHalfHeight() + 5.f);
	C->TeleportTo(Llegada, (-Dir).Rotation());
	C->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	MirarHacia(M->GetActorLocation());
	AEfectoNiebla::Crear(GetWorld(), Llegada, 1.0f, 0.85f, 10);
	const float Vel = 1.15f;
	const bool bConAnim = TocarAnim(AnimPaso, Vel, 0.02f, 0.25f);
	if (!bConAnim)
	{
		TocarSeccion(MontajeCombo, TEXT("Melee03"), 1.6f);
	}
	TWeakObjectPtr<AMonstruoPrueba> Objetivo(M);
	// Iai: de la cadera izquierda hacia arriba a la derecha (cuadros 1 a 6 de la animacion).
	Despues(1.f / 30.f / Vel, [this]()
	{
		if (ACharacter* Ch = Personaje())
		{
			const float Yaw = Ch->GetActorRotation().Yaw;
			AEfectoTajo::Crear(GetWorld(), Ch->GetActorLocation() + FVector(0.f, 0.f, 10.f), FRotator(0.f, Yaw, -16.f), 210.f, ColorTajo, 0.26f, false, 8.f);
			AEfectoTajo::Crear(GetWorld(), Ch->GetActorLocation() + FVector(0.f, 0.f, 10.f), FRotator(0.f, Yaw, -16.f), 180.f, ColorTajoClaro, 0.22f, false, 4.f);
		}
	});
	Despues(4.f / 30.f / Vel, [this, Objetivo, Dir]()
	{
		ACharacter* Ch = Personaje();
		if (!Ch || !Objetivo.IsValid())
		{
			return;
		}
		Objetivo->RecibirDano(30.f, Ch->GetActorLocation());
		Objetivo->Aturdir(2.f);
		// Una X de tajos sobre el monstruo.
		const FVector Sobre = Objetivo->GetActorLocation() + FVector(0.f, 0.f, 90.f) + Dir * 60.f;
		AEfectoTajo::Crear(GetWorld(), Sobre, FRotator(0.f, Dir.Rotation().Yaw + 180.f, 40.f), 130.f, ColorTajoClaro, 0.22f, false, 6.f);
		AEfectoTajo::Crear(GetWorld(), Sobre, FRotator(0.f, Dir.Rotation().Yaw + 180.f, -40.f), 130.f, ColorTajo, 0.26f, true, 6.f);
	});
	CdPaso = EsperaPaso;
	Ocupado = 0.35f;
}

FVector UKitFilo::PuntoDeGuardia() const
{
	ACharacter* C = Personaje();
	if (!C)
	{
		return FVector::ZeroVector;
	}
	// La katana va horizontal al frente, a la altura del pecho, un poco hacia la izquierda.
	return C->GetActorLocation() + C->GetActorForwardVector() * 50.f - C->GetActorRightVector() * 15.f + FVector(0.f, 0.f, 40.f);
}

void UKitFilo::MostrarBurbuja(bool bVisible)
{
	for (UStaticMeshComponent* E : Espaditas)
	{
		E->SetVisibility(bVisible);
	}
	if (AroPiso)
	{
		AroPiso->SetVisibility(bVisible);
	}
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
	TiempoBurbuja = 0.f;
	FinBurbuja = 0.f;
	TicTajos = 0.f;
	bGuardia = false;
	C->GetCharacterMovement()->StopMovementImmediately();
	C->GetCharacterMovement()->DisableMovement();
	// Pose de carga (espada en vertical frente a la cara), respirando mientras dura el circulo.
	if (!TocarAnim(AnimCirculoCarga, 1.f, 0.15f, 0.1f, 1000))
	{
		TocarSeccion(MontajeCargado, TEXT("Charge"), 1.f);
		if (UAnimInstance* Anim = C->GetMesh() ? C->GetMesh()->GetAnimInstance() : nullptr)
		{
			Anim->Montage_SetNextSection(TEXT("Charge"), TEXT("Charge"), MontajeCargado); // se queda en la pose
		}
	}
	CentroCirculo = C->GetActorLocation() - FVector(0.f, 0.f, C->GetDefaultHalfHeight() - 3.f);
	for (int32 i = 0; i < Anillo.Num(); ++i)
	{
		Anillo[i]->SetVisibility(true);
		Anillo[i]->SetWorldLocation(CentroCirculo);
	}
	MostrarBurbuja(true);
	ActualizarBurbuja(0.f);
	AEfectoNiebla::Crear(GetWorld(), CentroCirculo + FVector(0.f, 0.f, 30.f), 1.4f, 0.8f, 12);
	Mensaje(TEXT("Circulo de filos"), FLinearColor(1.f, 0.55f, 0.45f), 1.f);
}

void UKitFilo::ActualizarBurbuja(float Dt)
{
	TiempoBurbuja += Dt;
	// Aparece creciendo en 0.3 s; al final las espaditas salen volando hacia afuera y se apagan.
	const bool bTerminando = FinBurbuja > 0.f;
	float Fuera = 0.f;
	if (bTerminando)
	{
		FinBurbuja = FMath::Max(0.f, FinBurbuja - Dt);
		Fuera = 1.f - FinBurbuja / 0.35f;
		if (FinBurbuja <= 0.f)
		{
			MostrarBurbuja(false);
			return;
		}
	}
	const float Crece = SalidaSuave(TiempoBurbuja / 0.3f);
	const float Luz = Crece * (1.f - Fuera);
	for (int32 i = 0; i < Espaditas.Num(); ++i)
	{
		const FOrbitaFilo& O = Orbitas[i];
		const float A = O.Fase + TiempoBurbuja * O.Vel;
		const float R = RadioCirculo * O.Radio * (0.35f + 0.65f * Crece) * (1.f + 0.6f * Fuera);
		// Punto en un circulo inclinado (asi forman una burbuja, no un anillo plano).
		const FQuat Inclinacion = FQuat(FVector::UpVector, FMath::DegreesToRadians(O.GiroInclina)) * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(O.Inclina));
		const FVector Local(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.f);
		const FVector Tangente = Inclinacion.RotateVector(FVector(-FMath::Sin(A), FMath::Cos(A), 0.f) * FMath::Sign(O.Vel));
		const FVector P = CentroCirculo + FVector(0.f, 0.f, O.Alto) + Inclinacion.RotateVector(Local);
		Espaditas[i]->SetWorldLocation(P);
		// Vuelan de punta, girando sobre su hoja.
		const FRotator Giro = FRotationMatrix::MakeFromXZ(Tangente, FVector::UpVector).Rotator() + FRotator(0.f, 0.f, TiempoBurbuja * 400.f + i * 37.f);
		Espaditas[i]->SetWorldRotation(Giro);
		Espaditas[i]->SetWorldScale3D(FVector(1.6f * FMath::Max(0.05f, Crece)));
		MatEspaditas[i]->SetScalarParameterValue(TEXT("Fuerza"), 3.f * Luz);
	}
	if (AroPiso)
	{
		AroPiso->SetWorldLocation(CentroCirculo + FVector(0.f, 0.f, 2.f));
		AroPiso->SetWorldRotation(FRotator(0.f, TiempoBurbuja * 30.f, 0.f));
		AroPiso->SetWorldScale3D(FVector(RadioCirculo / 100.f * (0.6f + 0.4f * Crece) * (1.f + 0.15f * Fuera), RadioCirculo / 100.f * (0.6f + 0.4f * Crece) * (1.f + 0.15f * Fuera), 1.f));
		if (MatAro)
		{
			MatAro->SetScalarParameterValue(TEXT("Fuerza"), (2.5f + 1.f * FMath::Sin(TiempoBurbuja * 9.f)) * Luz);
		}
	}
}

void UKitFilo::ActualizarCirculo(float Dt)
{
	TiempoCirculo -= Dt;
	TicCirculo -= Dt;
	TicTajos -= Dt;
	const FVector Centro = CentroCirculo;

	// El anillo gira despacio en el piso.
	for (int32 i = 0; i < Anillo.Num(); ++i)
	{
		const float A = (i / float(Anillo.Num())) * 2.f * PI + Reloj * 0.8f;
		const FVector P = Centro + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * RadioCirculo;
		Anillo[i]->SetWorldLocation(P);
		Anillo[i]->SetWorldRotation(FRotator(0.f, FMath::RadiansToDegrees(A) + 90.f, 0.f));
		Anillo[i]->SetWorldScale3D(FVector(0.8f, 0.06f, 0.03f));
	}
	ActualizarBurbuja(Dt);

	// Burbuja de tajos: medias lunas que aparecen por todo el aire dentro del circulo, sin parar.
	while (TicTajos <= 0.f)
	{
		TicTajos += 0.04f;
		FVector D = FMath::VRand();
		D.Z = FMath::Abs(D.Z);
		const float Dist = RadioCirculo * FMath::FRandRange(0.3f, 0.85f);
		FVector P = Centro + D * Dist;
		P.Z = Centro.Z + FMath::Clamp(P.Z - Centro.Z, 40.f, 330.f);
		const bool bRojo = FMath::FRand() < 0.6f;
		AEfectoTajo::Crear(GetWorld(), P, FRotator(FMath::FRandRange(-50.f, 50.f), FMath::FRandRange(0.f, 360.f), FMath::FRandRange(0.f, 180.f)),
			FMath::FRandRange(60.f, 130.f), bRojo ? ColorTajo : ColorEspadita, FMath::FRandRange(0.18f, 0.28f), FMath::RandBool(), bRojo ? 6.f : 4.f);
	}

	// Cada 0.25 s, todo lo que este dentro recibe un tajo.
	if (TicCirculo <= 0.f)
	{
		TicCirculo = 0.25f;
		for (TActorIterator<AMonstruoPrueba> It(GetWorld()); It; ++It)
		{
			if (It->EstaVivo() && FVector::Dist2D(It->GetActorLocation(), Centro) < RadioCirculo)
			{
				It->RecibirDano(10.f, Centro);
				It->Aturdir(0.4f);
				AEfectoTajo::Crear(GetWorld(), It->GetActorLocation() + FVector(0.f, 0.f, FMath::FRandRange(60.f, 130.f)),
					FRotator(FMath::FRandRange(-40.f, 40.f), FMath::FRandRange(0.f, 360.f), FMath::FRandRange(0.f, 180.f)), 90.f, ColorTajoClaro, 0.18f, FMath::RandBool(), 7.f);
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
	FinBurbuja = 0.35f;
	for (UStaticMeshComponent* A : Anillo)
	{
		A->SetVisibility(false);
	}
	if (!C)
	{
		return;
	}
	C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	// Corte final de abajo hacia arriba (cuadros 3 a 10 de la animacion): una media luna grande al
	// frente y un anillo de tajos que suben del piso por todo el circulo.
	const float Vel = 1.1f;
	if (!TocarAnim(AnimCirculoFinal, Vel, 0.05f, 0.25f))
	{
		TocarSeccion(MontajeCargado, TEXT("Attack"), 1.2f);
	}
	const FVector Centro = C->GetActorLocation();
	const float Yaw0 = C->GetActorRotation().Yaw;
	Despues(4.f / 30.f / Vel, [this, Centro, Yaw0]()
	{
		const FVector Fwd = FRotator(0.f, Yaw0, 0.f).Vector();
		AEfectoTajo::Crear(GetWorld(), Centro + Fwd * 10.f + FVector(0.f, 0.f, 20.f), FRotator(0.f, Yaw0, -110.f), 250.f, ColorTajo, 0.32f, false, 9.f);
		AEfectoTajo::Crear(GetWorld(), Centro + Fwd * 20.f + FVector(0.f, 0.f, 20.f), FRotator(0.f, Yaw0, -110.f), 215.f, ColorDorado, 0.28f, false, 6.f);
		for (int32 i = 0; i < 10; ++i)
		{
			const float Yaw = Yaw0 + i * 36.f;
			const FVector Dir = FRotator(0.f, Yaw, 0.f).Vector();
			Despues(i * 0.015f, [this, Centro, Dir, Yaw, i]()
			{
				AEfectoTajo::Crear(GetWorld(), Centro + Dir * RadioCirculo * 0.55f - FVector(0.f, 0.f, 40.f), FRotator(0.f, Yaw, -90.f),
					170.f, i % 2 == 0 ? ColorTajo : ColorDorado, 0.3f, false, 7.f);
			});
		}
	});
	// Golpe fuerte a todo lo que quedo adentro, justo cuando sube la espada.
	Despues(7.f / 30.f / Vel, [this, Centro]()
	{
		for (TActorIterator<AMonstruoPrueba> It(GetWorld()); It; ++It)
		{
			if (It->EstaVivo() && FVector::Dist2D(It->GetActorLocation(), Centro) < RadioCirculo)
			{
				It->RecibirDano(30.f, Centro);
				It->Aturdir(0.8f);
			}
		}
	});
	Ocupado = 0.6f;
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
		// El golpe cae en la hoja: chispas doradas y un poco de humo donde choca.
		const FVector Choque = PuntoDeGuardia();
		const float YawC = C->GetActorRotation().Yaw;
		AEfectoTajo::Crear(GetWorld(), Choque, FRotator(FMath::FRandRange(-20.f, 20.f), YawC + 180.f, 60.f), 55.f, ColorDorado, 0.18f, false, 9.f);
		AEfectoTajo::Crear(GetWorld(), Choque, FRotator(FMath::FRandRange(-20.f, 20.f), YawC + 180.f, -60.f), 55.f, ColorTajoClaro, 0.2f, true, 7.f);
		AEfectoNiebla::Crear(GetWorld(), Choque, 0.35f, 0.45f, 5);
		if (Reloj - InicioGuardia <= VentanaParry)
		{
			// Parry: desvias el golpe y contraatacas (y sueltas la guardia).
			bGuardia = false;
			Ocupado = 0.45f;
			Monstruo->Aturdir(2.5f);
			Monstruo->RecibirDano(40.f, C->GetActorLocation());
			MirarHacia(Monstruo->GetActorLocation());
			// Contraataque con el corte de reves (diagonal hacia arriba).
			if (!(AnimCortes.IsValidIndex(1) && TocarAnim(AnimCortes[1], 1.6f, 0.03f, 0.22f)))
			{
				TocarSeccion(MontajeCombo, TEXT("Melee02"), 1.8f);
			}
			GolpeCombo = 1;
			Despues(0.06f, [this]() { TajoDelCombo(1); });
			const FVector Sobre = Monstruo->GetActorLocation() + FVector(0.f, 0.f, 100.f);
			AEfectoTajo::Crear(GetWorld(), Sobre, FRotator(0.f, Hacia.Rotation().Yaw + 180.f, 35.f), 120.f, ColorDorado, 0.3f, false, 8.f);
			AEfectoTajo::Crear(GetWorld(), Sobre, FRotator(0.f, Hacia.Rotation().Yaw + 180.f, -35.f), 120.f, ColorDorado, 0.34f, true, 8.f);
			Mensaje(TEXT("PARRY!"), FLinearColor(1.f, 0.8f, 0.3f), 1.f);
		}
		else
		{
			C->LaunchCharacter(-Hacia.GetSafeNormal() * 380.f, true, false);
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

		// Mira al centro de la pantalla (camara estilo Risk of Rain 2).
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(6.f)
			.HeightOverride(6.f)
			.Visibility_Lambda([Yo]() { return Yo.IsValid() && !(Yo->Bloqueado && Yo->Bloqueado()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.85f))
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
