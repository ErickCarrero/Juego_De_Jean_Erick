#include "KitFilo.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "IdiomaJE.h"
#include "Tempestad.h"
#include "Vado.h"
#include "Giro.h"
#include "DagasGiro.h"
#include "Brasa.h"
#include "Components/CapsuleComponent.h"
#include "EfectosFab.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "CarretillaJE.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/RootMotionSource.h"
#include "Curves/CurveFloat.h"
#include "MuestraVendible.h"
#include "Components/PoseableMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"
#include "AudioJE.h"
#include "PlanetaMinas.h"
#include "PlanetaSaldo.h"
#include "Components/AudioComponent.h"
#include "TimerManager.h"
#include "Distrito.h"
#include "ArcoVisualJE.h"
#include "Forja.h"
#include "Components/PointLightComponent.h"
#include "Misc/ConfigCacheIni.h"
#include "HudFilo.h"
#include "InterfazJE.h"
#include "FiloAnimInstance.h"
#include "MovimientoFilo.h"
#include "MotionWarpingComponent.h"

#include "EnemigoJE.h"
#include "MonstruoPrueba.h"
#include "ComponenteProgresionJE.h"
#include "PartidaJE.h"
#include "RedVeta.h"
#include "EquipoJE.h"
#include "AtributosJE.h"
#include "EtiquetasJE.h"
#include "DanoJE.h"
#include "ComponenteCombateJE.h"
#include "DatosJE.h"
#include "Misc/PackageName.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "JeanErickCharacter.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "NaveExterior.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "CamaraVeta.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimSequence.h"
#include "SangreJE.h"
#include "GolpeJE.h"
#include "GameFramework/InputDeviceSubsystem.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraActor.h"

// =====================================================================
// Efectos: tajo en media luna y nube de niebla
// =====================================================================

namespace
{
	TArray<TWeakObjectPtr<UKitFilo>> GKits;

	// Colores de Filo: tajos turquesa con centro blanco, final dorado, espaditas de acero palido.
	const FLinearColor ColorTajo(0.035f, 0.94f, 0.72f);
	const FLinearColor ColorTajoClaro(0.67f, 1.0f, 0.9f);
	const FLinearColor ColorDorado(1.0f, 0.48f, 0.105f);

	const TCHAR* RutaTajo = TEXT("/Game/Personajes/Filo/Efectos/SM_Tajo.SM_Tajo");
	const TCHAR* RutaMatTajo = TEXT("/Game/Personajes/Filo/Efectos/M_Filo_Tajo.M_Filo_Tajo");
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
	// Arrastrar la cabeza del corte con el torso y dejar la cola en el mundo.
	if (AActor* C=Portador.Get())
	{
		const FVector Delta=C->GetActorLocation()-OrigenPortador;
		if (Delta.SizeSquared()>FMath::Square(180.f)) Portador.Reset();
		else AddActorWorldOffset(Delta*(1.f-FMath::SmoothStep(.22f,.65f,T)));
		OrigenPortador=C->GetActorLocation();
	}
	// La punta cruza durante el contacto. La cola se extingue antes del siguiente golpe.
	const float Avance = Portador.IsValid() ? 1.45f*SalidaSuave(T) : 1.75f*SalidaSuave(FMath::Min(1.f,T*1.16f));
	const float Fuerza = Brillo * (1.f+.22f*(1.f-FMath::SmoothStep(.03f,.19f,T))) * (1.f - FMath::SmoothStep(.19f, .96f, T));
	const float S = Radio / 100.f * (0.78f + 0.29f * SalidaSuave(T));
	Hoja->SetRelativeScale3D(FVector(S, bInvertir ? -S : S, S*(1.f-.72f*FMath::SmoothStep(.18f,1.f,T))));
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

AEfectoNiebla* AEfectoNiebla::Crear(UWorld* World, const FVector& Donde, float InTam, float InVida, int32 NumBolas, bool Eclipse)
{
	if (!World)
	{
		return nullptr;
	}
	UStaticMesh* Bruma = LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Personajes/Eclipse/SM_Bruma.SM_Bruma"));
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, RutaMatNiebla);
	if (!Bruma || !Material)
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
		B->SetStaticMesh(Bruma);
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
		if(Eclipse)
		{
			B->SetRelativeRotation(FRotator(0,Tono*360,30*Tono));
			M->SetVectorParameterValue(TEXT("Color"),FLinearColor(.048+.12*Tono,.022+.06*Tono,.092+.21*Tono));
			E->Salida.Last().Z=FMath::Abs(E->Salida.Last().Z)+18;
		}
		else B->SetRelativeRotation(FRotator(12*Tono,360*Tono,55*Tono));
		E->Retraso.Add(FMath::FRandRange(0.f,FMath::Min(E->Vida*.32f,Eclipse ? .04f : .12f)));
	}
	E->Tick(0.f);
	return E;
}

// Una sola estela entre los dos extremos reales, alineada también en pendientes.
// Tres velos de bruma y cinco filamentos usan la misma malla pintada por la luz.
void AEfectoNiebla::EstelaPaso(UWorld* World,const FVector& Inicio,const FVector& Fin)
{
	const FVector Tramo=Fin-Inicio;
	if(Tramo.SizeSquared()<60.*60.) return;
	auto* E=Crear(World,(Inicio+Fin)*.5,1.f,.5f,8);
	if(!E) return;
	E->LongitudPaso=Tramo.Size();
	E->SetActorRotation(Tramo.Rotation());
	for(int32 I=0;I<E->Bolas.Num();++I)
	{
		const bool Velo=I<3;
		const float Lado=(I%2)?1.f:-1.f;
		E->Bolas[I]->SetRelativeRotation(FRotator(Lado*(I+1)*.42f,Lado*1.2f,I*41.f));
		E->Mats[I]->SetVectorParameterValue(TEXT("Color"),Velo ? FLinearColor(.014f,.085f,.105f) :
			(I==5 ? ColorTajoClaro : ColorTajo));
		E->Retraso[I]=.007f*I;
	}
}

void AEfectoNiebla::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Edad += DeltaSeconds;
	for (int32 i = 0; i < Bolas.Num(); ++i)
	{
		const float T = FMath::Clamp((Edad - Retraso[i]) / (Vida - Retraso[i]), 0.f, 1.f);
		const float Sale = SalidaSuave(T);
		if(LongitudPaso>0.)
		{
			const bool Velo=i<3;
			const float Signo=i%2?1.f:-1.f;
			const float Fade=1.f-T;
			const float Radio=Velo ? .28f+.25f*Sale : (.051f+.014f*(i%3))*Fade;
			const float Largo=(Velo ? .98f : .88f+.07f*(i%4))*(1.f-.47f*T);
			Bolas[i]->SetRelativeLocation(FVector(LongitudPaso*(.19f*T-.012f*(i%4)),
				Signo*(4.f+Sale*(4+i)), -20.f+Signo*(i*3.f+13.f*Sale)+26.f*T));
			Bolas[i]->SetRelativeScale3D(FVector(LongitudPaso*Largo/96.f,Radio,Radio));
			Mats[i]->SetScalarParameterValue(TEXT("Fuerza"),FMath::Min(T*18.f,1.f)*Fade*Fade*(Velo?.48f:1.35f));
			continue;
		}
		Bolas[i]->SetRelativeLocation(Salida[i] * Sale + FVector(0.f, 0.f, 64.f * Tam * T));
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

#include "Vado.inl"
#include "Giro.inl"
#include "Brasa.inl"

UKitFilo::UKitFilo()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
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
	AudioJE::Precargar();
	Vida = VidaMax;
	// Atributos de GAS: los valores de siempre de Filo (vida 100, sin regeneración pasiva) quedan como base y
	// las reliquias, cartas y pasivas suman encima.
	Progresion = UComponenteProgresionJE::Asegurar(GetOwner());
	if (Progresion)
	{
		Progresion->EtiquetaPersonaje = EtiquetasJE::Personaje_Filo;
		Progresion->FijarBase(UAtributosJE::GetVidaMaxAttribute(), VidaMax);
		Progresion->FijarBase(UAtributosJE::GetVidaAttribute(), VidaMax);
		Progresion->FijarBase(UAtributosJE::GetRegeneracionAttribute(), 0.f);
		Progresion->FijarBase(UAtributosJE::GetDefensaAttribute(), DefensaFilo);
	}
	// Partida: los objetos ganados suman a los atributos; al morir se pierden y Filo vuelve a su base.
	Partida = UComponentePartidaJE::Asegurar(GetOwner());

	MontajeCombo = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/Variant_Combat/Anims/AM_ComboAttack.AM_ComboAttack"));
	MontajeCargado = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/Variant_Combat/Anims/AM_ChargedAttack.AM_ChargedAttack"));
	auto Anim = [](const TCHAR* Nombre)
	{
		return LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Personajes/Filo/Anims/%s.%s"), Nombre, Nombre));
	};
	AnimCortes = { Anim(TEXT("Filo_Corte1")), Anim(TEXT("Filo_Corte2")), Anim(TEXT("Filo_Corte3")) };
	AnimPaso = Anim(TEXT("Filo_Paso"));
	RecursosCorte.Add(LoadObject<UStaticMesh>(nullptr,RutaTajo));
	RecursosCorte.Add(LoadObject<UMaterialInterface>(nullptr,RutaMatTajo));
	RecursosCorte.Add(LoadObject<UMaterialInterface>(nullptr,RutaMatNiebla));
	AnimCirculoCarga = Anim(TEXT("Filo_CirculoCarga"));
	AnimCirculoFinal = Anim(TEXT("Filo_CirculoFinal"));
	AnimGuardia = Anim(TEXT("Filo_GuardiaAlta"));
	AnimDesvio = Anim(TEXT("Filo_Desvio"));
	auto Montaje = [](const TCHAR* Nombre)
	{
		return LoadObject<UAnimMontage>(nullptr, *FString::Printf(TEXT("/Game/Personajes/Filo/Montajes/%s.%s"), Nombre, Nombre));
	};
	AMCombo = Montaje(TEXT("AM_Filo_Combo"));
	AMFuerte = Montaje(TEXT("AM_Filo_Fuerte"));
	AMEsquivar = Montaje(TEXT("AM_Filo_Esquivar"));
	AMGolpe = Montaje(TEXT("AM_Filo_Golpe"));
	AMDash = Montaje(TEXT("AM_Filo_Dash"));
	AMHerida = Montaje(TEXT("AM_Filo_Herida"));
	AMMuerte = Montaje(TEXT("AM_Filo_Muerte"));
	FisicaCuerpo = LoadObject<UPhysicsAsset>(nullptr, TEXT("/Game/Characters/Mannequins/Rigs/PA_Mannequin.PA_Mannequin"));
	IALigero = UMovimientoFilo::CargarAccion(TEXT("IA_Filo_AtaqueLigero"));
	IAFuerte = UMovimientoFilo::CargarAccion(TEXT("IA_Filo_AtaqueFuerte"));
	IAGuardia = UMovimientoFilo::CargarAccion(TEXT("IA_Filo_Guardia"));
	IAPaso = UMovimientoFilo::CargarAccion(TEXT("IA_Filo_PasoFantasma"));
	IACirculo = UMovimientoFilo::CargarAccion(TEXT("IA_Filo_Circulo"));
	IAEsquivar = UMovimientoFilo::CargarAccion(TEXT("IA_Filo_Esquivar"));

	if (ACharacter* C = Personaje())
	{
		// Movimiento (C++ con Enhanced Input): mira a la camara, trote, caminar, sprint, doble salto.
		Movimiento = C->FindComponentByClass<UMovimientoFilo>();
		if (!Movimiento)
		{
			Movimiento = NewObject<UMovimientoFilo>(C, TEXT("MovimientoFilo"));
			Movimiento->RegisterComponent();
		}
		TWeakObjectPtr<UKitFilo> Yo(this);
		Movimiento->Bloqueado = [Yo]() { return Yo.IsValid() && ((Yo->Bloqueado && Yo->Bloqueado()) || Yo->Muerto > 0.f || Yo->bPasajero); };
		// Motion Warping: ajusta el root motion del ataque fuerte para llegar al monstruo.
		Warping = C->FindComponentByClass<UMotionWarpingComponent>();
		if (!Warping)
		{
			Warping = NewObject<UMotionWarpingComponent>(C, TEXT("MotionWarpingFilo"));
			Warping->RegisterComponent();
		}
		PrepararCombate(C);

		// Camara de tercera persona estilo Risk of Rain 2: detras y un poco arriba del personaje,
		// que queda abajo de la mira; mas cerca y con un poco de retraso suave al moverse.
		if (USpringArmComponent* Brazo = C->FindComponentByClass<USpringArmComponent>())
		{
			Brazo->TargetArmLength = 380.f;
			Brazo->SocketOffset = FVector(0.f, 0.f, 75.f);
			Brazo->bEnableCameraLag = true;
			Brazo->CameraLagSpeed = 13.f;
			Brazo->bUseCameraLagSubstepping = true;
			Brazo->CameraLagMaxTimeStep = 1.f/90.f;
			Brazo->CameraLagMaxDistance = 48.f;
			Brazo->ProbeSize = 14.f;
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
			// Animation Blueprint de Filo (maquina de estados, Blend Spaces, capa de ataques, Foot IK...).
			// Su clase base es UFiloAnimInstance; lo arma Tools/ConstruirAnimFilo.py.
			if (UClass* ABP = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Personajes/Filo/Animacion/ABP_Filo.ABP_Filo_C")))
			{
				C->GetMesh()->SetAnimInstanceClass(ABP);
			}
			else
			{
				UE_LOG(LogTemp, Error, TEXT("Filo: falta ABP_Filo (corre Tools/ConstruirAnimFilo.py)"));
			}
		}
		// Equipo visible: si estan importados el cuerpo sin katana y la katana aparte, la katana pasa a ser una
		// malla que sigue la pose (asi se puede cambiar de arma); si no, Filo queda como siempre.
		Equipo = UComponenteEquipoJE::Asegurar(C, TEXT("/Game/Personajes/Filo/Equipo/SKM_Filo_Cuerpo.SKM_Filo_Cuerpo"),
			TEXT("/Game/Personajes/Filo/Equipo/SKM_Arma_Katana.SKM_Arma_Katana"));
		if (FParse::Param(FCommandLine::Get(),TEXT("Isamu"))) PrepararIsamu(C);

		// Solo una referencia tenue de alcance a ras del suelo.
		auto CrearVelo = [C](const TCHAR* Forma, const TCHAR* Ruta) -> UStaticMeshComponent*
		{
			UStaticMesh* Malla = LoadObject<UStaticMesh>(nullptr,Forma);
			UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr,Ruta);
			if (!Malla || !M) return nullptr;
			auto* V = NewObject<UStaticMeshComponent>(C);
			V->SetStaticMesh(Malla);
			V->SetMaterial(0,M);
			V->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			V->SetCastShadow(false);
			V->SetAbsolute(true,true,true);
			V->SetupAttachment(C->GetRootComponent());
			V->SetVisibility(false);
			V->RegisterComponent();
			return V;
		};
		AroPiso=CrearVelo(TEXT("/Engine/BasicShapes/Plane.Plane"),TEXT("/Game/Personajes/Filo/Efectos/M_VientoFilo.M_VientoFilo"));
		if (AroPiso) MatAro=AroPiso->CreateDynamicMaterialInstance(0);
	}
	bool Preferencia=false;
	if(!Isamu && !FParse::Param(FCommandLine::Get(),TEXT("PruebaInterfaz")) && !FParse::Param(FCommandLine::Get(),TEXT("PruebaCombate"))
		&& GConfig->GetBool(TEXT("JeanErick.Personaje"),TEXT("Archer"),Preferencia,GGameUserSettingsIni) && Preferencia) ElegirArcher(true);
	Preferencia=false;
	if(!Isamu && !bArcher && GetNetMode()==NM_Standalone && !FString(FCommandLine::Get()).Contains(TEXT("-Prueba"))
		&& GConfig->GetBool(TEXT("JeanErick.Personaje"),TEXT("Vado"),Preferencia,GGameUserSettingsIni) && Preferencia) ElegirPersonaje(2);
	Preferencia=false;
	if(!Isamu && EsFilo() && GetNetMode()==NM_Standalone && !FString(FCommandLine::Get()).Contains(TEXT("-Prueba"))
		&& GConfig->GetBool(TEXT("JeanErick.Personaje"),TEXT("Giro"),Preferencia,GGameUserSettingsIni) && Preferencia) ElegirPersonaje(4);
	Preferencia=false;
	if(!Isamu && EsFilo() && GetNetMode()==NM_Standalone && !FString(FCommandLine::Get()).Contains(TEXT("-Prueba"))
		&& GConfig->GetBool(TEXT("JeanErick.Personaje"),TEXT("Brasa"),Preferencia,GGameUserSettingsIni) && Preferencia) ElegirPersonaje(3);
	if(!Isamu && FParse::Param(FCommandLine::Get(),TEXT("ArcherQA"))) ElegirArcher(true);
	if(!Isamu && FParse::Param(FCommandLine::Get(),TEXT("VadoQA"))) ElegirPersonaje(2);
	if(!Isamu && FParse::Param(FCommandLine::Get(),TEXT("GiroQA"))) ElegirPersonaje(4);
	if(!Isamu && FParse::Param(FCommandLine::Get(),TEXT("BrasaQA"))) ElegirPersonaje(3);
	if(Personaje() && Personaje()->IsLocallyControlled()) CrearHud();

	// Prueba automatica (UnrealEditor.exe JeanErick.uproject -game -PruebaFilo): camina, corre, frena, gira,
	// salta, esquiva y ataca solo, anota en el log el estado de la animacion y cuanto patinan los pies, y cierra.
	if (FParse::Param(FCommandLine::Get(), TEXT("PruebaFilo")))
	{
		PrepararPrueba();
	}
	else if (FParse::Param(FCommandLine::Get(), TEXT("PruebaVistas")))
	{
		PrepararVistas();
	}
	else if (FParse::Param(FCommandLine::Get(), TEXT("PruebaCombate")) || FParse::Param(FCommandLine::Get(), TEXT("PruebaPicada")) || FParse::Param(FCommandLine::Get(), TEXT("PruebaCargaF")))
	{
		PrepararPruebaCombate();
	}
	else if (FParse::Param(FCommandLine::Get(), TEXT("PruebaTecho")))
	{
		PrepararPruebaTecho();
	}
	else if (FParse::Param(FCommandLine::Get(), TEXT("PruebaEquipo")))
	{
		PrepararPruebaEquipo();
	}
}

void UKitFilo::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	TerminarCenit(false);
	if(Vado) Vado->Recoger();
	if(EstadoGiro) EstadoGiro->Recoger();
	for(auto& O:Orlas) if(O.M.IsValid()) O.M->DestroyComponent();
	auto* Control=Personaje()?Cast<APlayerController>(Personaje()->GetController()):nullptr;
	CerrarRueda(Control);
	CerrarRetrato(Control);
	if(EnlaceArco.IsValid() && Personaje() && Personaje()->GetMesh())
		Personaje()->GetMesh()->UnregisterOnBoneTransformsFinalizedDelegate(EnlaceArco);
	GKits.Remove(this);
	if (Hud.IsValid() && GEngine && GEngine->GameViewport)
	{
		if(JugadorHud.IsValid()) GEngine->GameViewport->RemoveViewportWidgetForPlayer(JugadorHud.Get(),Hud.ToSharedRef());
		else GEngine->GameViewport->RemoveViewportWidgetContent(Hud.ToSharedRef());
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
		// El companero que se ve desde el invitado no tiene control: aqui solo avanzan los efectos de Vado y de Giro.
		if(((bVado && Vado) || (bGiro && EstadoGiro) || (bBrasa && EstadoBrasa)) && Explorador.IsValid() && C && C->GetLocalRole()==ROLE_SimulatedProxy)
		{
			Reloj+=DeltaTime;
			if(bVado) Vado->Avanzar(DeltaTime);
			else if(bBrasa) EstadoBrasa->AvanzarAjeno(DeltaTime);
			else EstadoGiro->AvanzarAjeno(DeltaTime);
		}
		TerminarCenit(false);
		return;
	}
	if(PC->IsLocalController() && PC->PlayerCameraManager &&
		!PC->PlayerCameraManager->FindCameraModifierByClass(UCamaraVeta::StaticClass()))
		PC->PlayerCameraManager->AddNewCameraModifier(UCamaraVeta::StaticClass());
	Reloj += DeltaTime;
	MoverManto(DeltaTime);
	if(Orlas.Num()) AnimarOrlas(DeltaTime);
	if (auto Paso=ImpulsoLibre.Pin())
	{
		// La caída y las rampas cambian Z. El límite de velocidad de la fuente
		// se calcula en 3D antes de ignorar Z, por eso nivelamos el trayecto.
		Paso->StartLocation.Z=Paso->TargetLocation.Z=C->GetActorLocation().Z;
	}
	if (bPrueba)
	{
		MedirPrueba(DeltaTime);
	}
	if (bVistas)
	{
		static const bool bMedirBrazos = FParse::Param(FCommandLine::Get(), TEXT("MedirBrazos"));
		if (bMedirBrazos)
		{
			for (const TCHAR* Lado : { TEXT("l"), TEXT("r") })
			{
				auto H = [&](const TCHAR* Nombre) { return C->GetMesh()->GetSocketTransform(FName(*(FString(Nombre)+Lado)), RTS_Component); };
				const FTransform A = H(TEXT("upperarm_")), B = H(TEXT("lowerarm_")), M = H(TEXT("hand_"));
				const FVector U = (B.GetLocation()-A.GetLocation()).GetSafeNormal(), V = (M.GetLocation()-B.GetLocation()).GetSafeNormal();
				UE_LOG(LogTemp, Display, TEXT("BRAZO %s %.4f %.2f %s %s %s %s"), Lado, Reloj, FMath::RadiansToDegrees(FMath::Acos(U|V)), *A.GetRotation().ToString(), *B.GetRotation().ToString(), *M.GetRotation().ToString(), *M.GetLocation().ToString());
			}
		}
		if (bVistasMover)
		{
			C->AddMovementInput(FVector::ForwardVector, 1.f);
		}
		PC->SetControlRotation(FRotator(-4.f, YawVista, 0.f));
	}
	Ocupado = FMath::Max(0.f, Ocupado - DeltaTime);
	VentanaCombo = FMath::Max(0.f, VentanaCombo - DeltaTime);
	CdPaso = FMath::Max(0.f, CdPaso - DeltaTime);
	CdHumo=FMath::Max(0.f,CdHumo-DeltaTime);
	if(HumoRestante>0.f)
	{
		HumoRestante=EstaMuerto() ? 0.f : FMath::Max(0.f,HumoRestante-DeltaTime);
		if(HumoRestante<=0.f)
		{
			MostrarVelo(false);
			ColocarArco();
			if(!EstaMuerto()) AudioJE::Local(C,TEXT("Eclipse_Retorno"),.37f);
			if(!EstaMuerto()) AEfectoNiebla::Crear(GetWorld(),C->GetActorLocation()-FVector(0,0,52),.62f,.36f,5);
		}
	}
	// El frasco toca el suelo en el fotograma 27. Primero la nube, después el velo.
	if(PreparacionHumo>0.f)
	{
		const float Antes=PreparacionHumo;
		PreparacionHumo=FMath::Max(0.f,Antes-DeltaTime);
		if(EstaMuerto() || !bArcher)
		{
			PreparacionHumo=0.f;
			GestoHumo.Reset();
			if(FrascoHumo) FrascoHumo->SetVisibility(false);
		}
		else if(Antes>.06f && PreparacionHumo<=.06f)
		{
			if(FrascoHumo) FrascoHumo->SetVisibility(false);
			const FVector Punto=C->GetActorLocation()+C->GetActorForwardVector()*9.-FVector(0,0,C->GetSimpleCollisionHalfHeight()-4.);
			AudioJE::Mundo(C,TEXT("Eclipse_Cortina"),Punto,.88f);
			Orla(Punto,FVector::UpVector,184,.23f);
			for(int32 J=0;J<6;++J)
			{
				const FVector L=FVector(64,0,17).RotateAngleAxis(60*J,FVector::UpVector);
				AEfectoNiebla::Crear(GetWorld(),Punto+L,1.42f,.97f,4,true);
			}
			AEfectoNiebla::Crear(GetWorld(),Punto,1.88f,1.3f,15,true);
			AEfectoNiebla::Crear(GetWorld(),Punto+FVector(0,0,66),1.55f,.91f,9,true);
			PreparacionHumo=.06f;
		}
		else if(PreparacionHumo<=0.f)
		{
			HumoRestante=2.f;
			MostrarVelo(true);
		}
	}
	CdCirculo = FMath::Max(0.f, CdCirculo - DeltaTime);
#if JE_PANEL_PRUEBAS
	if(SinRecargaLab) CdCirculo=CdPicada=CdHumo=CdPaso=CdEsquivar=0;
#endif
	CdEsquivar = FMath::Max(0.f, CdEsquivar - DeltaTime);
	CdPicada = FMath::Max(0.f, CdPicada - DeltaTime);
	Invulnerable = FMath::Max(0.f, Invulnerable - DeltaTime);
	if(BlinkCargas<2 && Reloj-UltimoBlink>=Tempestad::BlinkRecarga)
	{
		BlinkCargas=2;
		if(bArcher && !EstaMuerto() && C->IsLocallyControlled())
		{
			FinAvisoBlink=Reloj+.35f;
			AudioJE::Local(C,TEXT("Archer_BlinkListo"),.42f);
		}
	}
	MensajeRestante = FMath::Max(0.f, MensajeRestante - DeltaTime);
	PulsoVeneno=FMath::Max(0.f,PulsoVeneno-DeltaTime);
	SinDano += DeltaTime;
	Destello = FMath::Max(0.f, Destello - DeltaTime * 2.5f);
	Gracia = FMath::Max(0.f, Gracia - DeltaTime);
	if (Partida && !EnPatrulla() && !EstaMuerto() && !GetWorld()->IsPaused() && !(Bloqueado && Bloqueado()) && Zona && Zona()==EZona::Veta)
		Partida->AvanzarExpedicion(DeltaTime);
	if (!EstaMuerto() && SinDano > 4.f)
	{
		// Solo las bonificaciones de recuperación curan tras cuatro segundos sin daño.
		const float Regen = Progresion ? Progresion->Valor(UAtributosJE::GetRegeneracionAttribute()) : 0.f;
		if (Regen > 0.f && VidaActual() < VidaMaxima())
		{
			FijarVida(FMath::Min(VidaMaxima(), VidaActual() + Regen * DeltaTime));
		}
	}
	if (Muerto > 0.f)
	{
		Muerto -= DeltaTime;
		if (Muerto <= 0.f)
		{
			// Fin de la partida: se pierde lo ganado y vuelve a la tienda con la vida llena (de su base).
			if (Partida && ZonaMuerte!=EZona::Sala)
			{
				const bool bTenia = !Partida->Resumen().IsEmpty();
				Partida->EmpezarPartida();
				if (bTenia)
				{
					Mensaje(TEXT("Partida perdida · Tu arsenal se conserva"), FLinearColor(1.f, 0.45f, 0.35f), 2.5f);
				}
			}
			FijarVida(VidaMaxima());
			if (UAnimInstance* Anim = C->GetMesh() ? C->GetMesh()->GetAnimInstance() : nullptr)
			{
				Anim->Montage_Stop(0.2f);
			}
			C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			Gracia = 1.6f;
			if (PuntoReaparicion)
			{
				const FTransform Meta = PuntoReaparicion(ZonaMuerte);
				const FRotator Giro = Meta.Rotator();
				C->GetCharacterMovement()->StopMovementImmediately();
				C->SetActorLocationAndRotation(Meta.GetLocation(), Giro, false, nullptr, ETeleportType::TeleportPhysics);
				// En el cuadro del traslado la escucha aún puede estar en la zona anterior.
				GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(C,[C]()
				{
					AudioJE::Local(C,TEXT("Jugador_Revivir"));
				}));
				YawVista = Giro.Yaw;
				PC->SetControlRotation(FRotator(-9.f, Giro.Yaw, 0.f));
				PC->SetViewTarget(C);
				if (PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
			}
			if (Movimiento)
			{
				Movimiento->FactorVelocidad = 1.f;
			}
		}
	}

	CaidaCuerpo.Avanzar(C, FisicaCuerpo, EstaMuerto(), FRotator(0.f, YawHerida, 0.f).Vector() * -140.f, DeltaTime);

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

	// Controles de Enhanced Input (Content/Input/Filo/IMC_Filo), leidos por flancos. Con la terminal abierta
	// o muerto no se lee nada.
	// Al comprimirse la cámara contra una pared, despejar la mira solo para el dueño.
	if(auto* Cam=C->FindComponentByClass<UCameraComponent>(); Cam && C->IsLocallyControlled())
	{
		const FVector Ojo=PC->PlayerCameraManager && PC->GetViewTarget()==C ?
			PC->PlayerCameraManager->GetCameraLocation() : Cam->GetComponentLocation();
		const double Dist=FVector::Dist(Ojo,C->GetActorLocation());
		const bool Ocultar=!Retrato.IsValid() && Dist<(C->GetMesh()->bOwnerNoSee ? 139. : 114.);
		if(C->GetMesh()->bOwnerNoSee!=Ocultar)
		{
			TInlineComponentArray<USkeletalMeshComponent*> Partes(C);
			for(auto* M:Partes) M->SetOwnerNoSee(Ocultar);
		}
		for(auto Arma:ArmasArcher) if(Arma && Arma->bOwnerNoSee!=Ocultar) Arma->SetOwnerNoSee(Ocultar);
		if(FocoUmbral) FocoUmbral->SetOwnerNoSee(Ocultar);
	}
	const int32 Manos=ManosOcupadas();
	ActualizarGestos(C,PC,!bEmpujaCarga && !bPasajero);
	const bool EnInterfaz=C->IsLocallyControlled() ? UInterfazJE::HayMenu(this) : SuspenderEntradaRed;
	const bool bLibre = !EnInterfaz && !RuedaSocial && !bPasajero && !bEmpujaCarga && !(Bloqueado && Bloqueado()) && Muerto <= 0.f;
	if (!bLibre)
	{
		EsquivaHasta = -1.f;
		AccionGuardada = EAccionGuardadaFilo::Nada;
	}
	// Conservar el estado físico de las teclas durante los menús evita flancos al cerrar.
	// La lectura directa del mando debe respetar el mismo bloqueo que el envío al servidor.
	const auto PulsadaLocal=[&](const UInputAction* Accion,uint8 Bit)
	{
		return !(EsperandoSoltarRed & Bit) && UMovimientoFilo::Pulsada(C,Accion);
	};
	const bool bIzqAhora = (PulsadaLocal(IALigero, 1) || (EntradaRed & 1)) || bPruebaLigero;
	// Recordar la pulsación incluso con carga. Liberar las manos no debe disparar la bomba.
	const bool DerPulsada = PulsadaLocal(IAGuardia, 2) || (EntradaRed & 2);
	const bool bDerAhora = bLibre && !Manos && DerPulsada;
	const bool bQAhora = (PulsadaLocal(IAPaso, 8) || (EntradaRed & 8));
	const bool bRAhora = (PulsadaLocal(IACirculo, 16) || (EntradaRed & 16));
	const bool bFAhora = (PulsadaLocal(IAFuerte, 4) || (EntradaRed & 4)) || bPruebaMantenerF;
	if (!PruebaMover.IsNearlyZero())
	{
		C->AddMovementInput(PruebaMover);
	}
	const bool TeclaQ=PulsadaLocal(IAEsquivar, 32) || (!bArcher && (EntradaRed&32));
	const bool bEsqAhora=!bArcher && TeclaQ;
	// Salir antes de resolver el primer ataque, incluso si se dispara sin caminar.
	// El bit 32 de Archer selecciona munición y se mantiene activo con fuego.
	if(bLibre && EsperandoSalida() && (bIzqAhora || bDerAhora || bQAhora || bRAhora || bFAhora || bEsqAhora))
		Explorador->IniciarMarcha();
	if(bArcher && C->IsLocallyControlled() && bLibre && TeclaQ && !bEsq)
	{
		bFuego=!bFuego;
		AudioJE::Local(C,TEXT("Archer_Lista"),.46f);
	}
	if(!Heridas.IsEmpty()) ActualizarHeridas();

	if(!Saetas.IsEmpty()) VolarSaetas(DeltaTime);
	if(bArcher)
	{
		if(FinCenit>0)
		{
			const float Tiempo=Reloj-FinCenit+5.f;
			ActualizarAura(Tiempo);
			SoltarCenit|=!bFAhora;
			// Una corrección del salto anterior puede llegar al invitado después de iniciar Cenit.
			// Solo cubrir el viaje de ida y vuelta inicial. El servidor conserva la autoridad.
			auto* MovimientoAereo=C->GetCharacterMovement();
			if(bLibre && !Manos && Tiempo<.45f && C->GetLocalRole()==ROLE_AutonomousProxy && MovimientoAereo->IsFalling())
			{
				MovimientoAereo->StopMovementImmediately();
				MovimientoAereo->DisableMovement();
#if !UE_BUILD_SHIPPING
				if(FParse::Param(FCommandLine::Get(),TEXT("RedCenitQA")))
					UE_LOG(LogTemp,Display,TEXT("CENIT_CORRECCION tiempo=%.3f"),Tiempo);
#endif
			}
			if(!bLibre || Manos || bEsqAhora || EstaMuerto() || MovimientoAereo->MovementMode!=MOVE_None)
				TerminarCenit(false);
			else
			{
				MirarComoLaCamara();
				Ocupado=.15f;
				if(auto* A=C->GetMesh()->GetAnimInstance(); A && GestoCenit.IsValid() && A->Montage_GetPosition(GestoCenit.Get())>=.28f)
				{
					A->Montage_SetPosition(GestoCenit.Get(),.28f);
					A->Montage_Pause(GestoCenit.Get());
				}
				if(Tiempo>=.28f && (SoltarCenit || Reloj>=FinCenit-0.0001f)) TerminarCenit(true);
				else if(Tiempo>.12f+PulsoCenit*.46f)
				{
					++PulsoCenit;
					const FVector D=C->GetControlRotation().Vector();
					Orla(C->GetMesh()->GetSocketLocation(TEXT("middle_01_l"))+D*45.,D,76,.4f,true,PulsoCenit%2 ? 1 : -1);
					if(PulsoCenit==10) AudioJE::Local(C,TEXT("Archer_Lista"),.45f);
				}
			}
		}
		const bool Aereo=bFAhora && !bF && C->GetCharacterMovement()->IsFalling() && !EnHumo();
		const bool Paso=bQAhora && !bQ, Lluvia=bRAhora && !bR;
		const bool LanzarHumo=bDerAhora && !bDer && CdHumo<=0 && Ocupado<=0 && TiempoCirculo<=0 &&
			!bEsqAhora && !Paso && !Lluvia && !Aereo && !(Combate && Combate->Ocupado());
		if(LanzarHumo)
		{
			PreparacionHumo=.51f;
			CdHumo=RecargaHumo();
			if(auto* Anim=C->GetMesh()->GetAnimInstance(); Anim && LanzamientoHumo)
				GestoHumo=Anim->PlaySlotAnimationAsDynamicMontage(LanzamientoHumo,TEXT("DefaultSlot"),.045f,.11f,1.f);
			for(auto Arma:ArmasArcher) if(Arma) Arma->SetVisibility(false);
			if(ResplandorArco) ResplandorArco->SetVisibility(false);
			if(FocoUmbral) FocoUmbral->SetVisibility(false);
			const FVector Base=C->GetActorLocation()-FVector(0,0,74);
			Ocupado=.51f;
			AudioJE::Mundo(C,TEXT("Eclipse_Frasco"),Base,.65f);
		}
		// Recoger cancela la tensión, sin convertir la descarga en otra pulsación.
		bEsperarSoltarArco=bIzqAhora && (bEsperarSoltarArco || Manos>0 || bPasajero || bEmpujaCarga);
		AccionesArcher(DeltaTime,bLibre && Manos<2,bIzqAhora && !bEsperarSoltarArco,bFAhora && !C->GetCharacterMovement()->IsFalling(),LanzarHumo || bEsqAhora || Paso || Lluvia || Aereo);
		if(bLibre && !Manos && !bEsqAhora && (Paso || Lluvia || Aereo)) ForjaUmbral(Paso,Lluvia,Aereo);
	}
	if(bVado && Vado)
	{
		Vado->Avanzar(DeltaTime);
		if(!EstaMuerto()) Vado->Acciones(bLibre && !(bEsqAhora && !bEsq),Manos,bIzqAhora,bIzqAhora && !bIzq,bFAhora && !bF,
			bDerAhora && !bDer,bQAhora && !bQ,bRAhora && !bR);
	}
	if(bGiro && EstadoGiro)
	{
		EstadoGiro->Avanzar(DeltaTime);
		if(!EstaMuerto()) EstadoGiro->Acciones(bLibre && !(bEsqAhora && !bEsq),Manos,bIzqAhora,bIzqAhora && !bIzq,bFAhora && !bF,
			bDerAhora && !bDer,bQAhora && !bQ,bRAhora && !bR);
	}
	if(bBrasa && EstadoBrasa)
	{
		EstadoBrasa->Avanzar(DeltaTime);
		if(!EstaMuerto()) EstadoBrasa->Acciones(bLibre && !(bEsqAhora && !bEsq),Manos,bIzqAhora,bIzqAhora && !bIzq,bFAhora && !bF,
			bDerAhora,bQAhora && !bQ,bRAhora && !bR);
	}
	// Un flanco válido inicia la serie. No rearmar el botón al cerrar un menú o soltar carga.
	if (!bLibre || !EsFilo() || Manos || !bIzqAhora || bDerAhora || bFAhora || bEsqAhora ||
		(bQAhora && !bQ) || (bRAhora && !bR) || TiempoCirculo>0.f)
		bRepetirCortes=false;
	else if (!bIzq && !bGuardia && Reloj>EsquivaHasta)
		bRepetirCortes=true;
	const bool bEnCirculo = TiempoCirculo > 0.f;
	if (bEnCirculo)
	{
		ActualizarCirculo(DeltaTime);
	}
	else if (Muerto <= 0.f)
	{
		// Esquivar corta cualquier ataque (menos el circulo), salvo en los cuadros del golpe: ahi espera a que
		// el golpe termine (el ataque se compromete) y sale solo.
		if (Combate)
		{
			Combate->FijarPesadoMantenido(bLibre && !Manos && EsFilo() && bFAhora);
		}
		// Esquivar tiene prioridad: borra lo que estuviera guardado.
		if (bLibre && bEsqAhora && !bEsq) PedirEsquiva();
		const bool bPrioridad = Reloj <= EsquivaHasta;
		const bool bAceptar = bLibre && Manos<2 && EsFilo() && !bPrioridad;
		if (!bArcher && bPrioridad && CdEsquivar <= 0.f && Ocupado <= 0.f && C->GetCharacterMovement()->IsMovingOnGround()
			&& (!Combate || Combate->PuedeCancelarCon(EAccionJE::Esquivar)))
		{
			Esquivar();
			EsquivaHasta = -1.f;
		}
		if (bAceptar && bIzqAhora && !bIzq && !bGuardia)
		{
			GuardarAccion(EAccionGuardadaFilo::Ligero);
		}
		if (bAceptar && !Manos && bFAhora && !bF && !bGuardia)
		{
			GuardarAccion(EAccionGuardadaFilo::Pesado);
		}
		if (bAceptar && !Manos && bQAhora && !bQ)
		{
			GuardarAccion(EAccionGuardadaFilo::Paso);
		}
		if (bAceptar && !Manos && bRAhora && !bR)
		{
			GuardarAccion(EAccionGuardadaFilo::Circulo);
		}
		// Mantener no deja otro golpe en la cola al soltar. Una pulsación explícita siempre gana.
		if (bAceptar && bRepetirCortes && bIzq && !bGuardia && Ocupado<=0.f &&
			AccionGuardada==EAccionGuardadaFilo::Nada && Combate && Combate->PuedeCancelarCon(EAccionJE::Ligero))
			Combo();
		if (bAceptar) IntentarAccionGuardada(DeltaTime);
		// Guardia móvil. El primer instante abre la defensa perfecta.
		if (EsFilo() && !bPrioridad && bDerAhora && !bGuardia && Ocupado <= 0.f && !(Combate && Combate->Ocupado()))
		{
			bGuardia = true;
			if (Combate)
			{
				Combate->Interrumpir();
			}
			InicioGuardia = Reloj;
			if (Movimiento)
			{
				Movimiento->CortarSprint();
			}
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
		if (Movimiento)
		{
			const bool Ataca=Combate && Combate->Atacando();
			const bool Ligero=Ataca && Combate->SerieActual()==ESerieAtaqueJE::Ligero;
			float Meta=1.f;
			if (Ligero && C->GetCharacterMovement()->IsMovingOnGround())
				Meta=Combate->PasoActual()==2 ? .74f : .88f;
			MovilidadCorte=FMath::Lerp(MovilidadCorte,Meta,1.f-FMath::Exp(-21.f*DeltaTime));
			Movimiento->FactorVelocidad=DesvioAbierto() ? .6f : bGiro && EstadoGiro ? EstadoGiro->Factor() : bBrasa && EstadoBrasa ? EstadoBrasa->Factor() : bGuardia ? .29f : (Ataca && !Ligero ? FactorAlAtacar : MovilidadCorte);
		}
	}
	if (!bArcher) SoltarReaccion();
	// Katana envainada: sale al atacar (o al ponerse en guardia / el circulo) y vuelve a la vaina despues de un rato.
	if (Equipo)
	{
		const bool bUsa = (Combate && Combate->Atacando()) || bGuardia || TiempoCirculo > 0.f;
		SinUsarKatana = bUsa && EsFilo() ? 0.f : SinUsarKatana + DeltaTime;
		Equipo->Envainar(Manos==2 || !EnArmas() || (Trabajo.bActivo && !bUsa));
	}
	bIzq = bIzqAhora;
	bDer = DerPulsada;
	bQ = bQAhora;
	bR = bRAhora;
	bF = bFAhora;
	bEsq = TeclaQ;
	if (Isamu && !bArcher) ActualizarIsamu(C,DeltaTime);
}

// La malla original sigue evaluando los montajes y el movimiento de raíz.
// El modelo opcional sólo recibe la pose visual y comparte la cápsula del jugador.
void UKitFilo::PrepararIsamu(ACharacter* C)
{
	auto* Mesh = LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Personajes/Isamu/SK_Isamu.SK_Isamu"));
	if (!Mesh) return;
	for (const TCHAR* Nombre : {TEXT("Guardia"),TEXT("Caminar"),TEXT("Correr"),TEXT("Sprint"),TEXT("Esquiva"),
		TEXT("Horizontal"),TEXT("Ascendente"),TEXT("Estocada"),TEXT("Desvio"),TEXT("Impacto")})
	{
		auto* Clip = LoadObject<UAnimSequence>(nullptr,*FString::Printf(TEXT("/Game/Personajes/Isamu/AN_%s.AN_%s"),Nombre,Nombre));
		if (!Clip || Clip->GetSkeleton()!=Mesh->GetSkeleton()) return;
		ClipsIsamu.Add(Clip);
	}
	Isamu=NewObject<UPoseableMeshComponent>(C,TEXT("Isamu"));
	Isamu->SetupAttachment(C->GetRootComponent());
	Isamu->SetRelativeTransform(C->GetMesh()->GetRelativeTransform());
	Isamu->SetSkinnedAssetAndUpdate(Mesh);
	Isamu->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Isamu->SetCanEverAffectNavigation(false);
	Isamu->RegisterComponent();
	C->GetMesh()->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	C->GetMesh()->SetHiddenInGame(true,true);
	ActualizarIsamu(C,0.f);
}

void UKitFilo::ActualizarIsamu(ACharacter* C,float Dt)
{
	auto* Anim=C->GetMesh()->GetAnimInstance();
	auto* Mont=Anim?Anim->GetCurrentActiveMontage():nullptr;
	const float V=C->GetVelocity().Size2D();
	int32 P=V<12.f?0:V<310.f?1:V<705.f?2:3;
	if (Mont && (Mont==AMEsquivar || Mont==AMDash)) P=4;
	else if (Mont && (Mont==AMGolpe || Mont==AMHerida)) P=9;
	else if (Combate && Combate->Atacando()) P=Combate->SerieActual()==ESerieAtaqueJE::Pesado?7:5+Combate->PasoActual()%3;
	else if (bGuardia) P=8;
	auto& Local=Isamu->BoneSpaceTransforms;
	if (Local.IsEmpty()) return;
	if (P!=PoseIsamu)
	{
		InicioIsamu=Local;
		FaseIsamu=PoseIsamu==INDEX_NONE?.15f:0.f;
		PoseIsamu=P;
		UE_LOG(LogTemp,Display,TEXT("ISAMU_POSE %s huesos=%d"),*ClipsIsamu[P]->GetName(),Local.Num());
	}
	FaseIsamu+=Dt;
	const UAnimSequence* Clip=ClipsIsamu[P];
	const float Largo=Clip->GetPlayLength();
	float Tiempo=FMath::Fmod(FaseIsamu,Largo);
	if (P==4 || P==9) Tiempo=Largo*FMath::Clamp(Anim->Montage_GetPosition(Mont)/Mont->GetPlayLength(),0.f,1.f);
	else if (P>=5 && P<=7)
	{
		// Alinear el filo con los cuadros de impacto del kit y respetar la pausa de carga.
		const float Golpe=Combate->SerieActual()==ESerieAtaqueJE::Pesado?14.f:P==5?7.f:P==6?8.f:10.f;
		Tiempo=FMath::Min(Largo,Combate->TiempoAnimado()*(P==5?18.f:P==6?21.f:24.f)/(2.f*Golpe));
	}
	else if (P==8) Tiempo=FMath::Min(.20f,FaseIsamu);
	const FAnimExtractContext Contexto(double(Tiempo),false);
	const float Peso=FMath::SmoothStep(0.f,P>=4?.075f:.14f,FaseIsamu);
	for (int32 I=0;I<Local.Num();++I)
	{
		FTransform Destino;
		Clip->GetBoneTransform(Destino,FSkeletonPoseBoneIndex(I),Contexto,false);
		Local[I].Blend(InicioIsamu[I],Destino,Peso);
	}
	Isamu->MarkRefreshTransformDirty();
}

void UKitFilo::PrepararPruebaCombate()
{
	ACharacter* C = Personaje();
	if (!C)
	{
		return;
	}
	// Build de la prueba (-Build=base|dano|ritmo|movilidad|todo): mismos golpes, distintos objetos de partida.
	FString Build = TEXT("base");
	FParse::Value(FCommandLine::Get(), TEXT("Build="), Build);
	UE_LOG(LogTemp, Display, TEXT("COMBATE_PRUEBA_INICIO build=%s"), *Build);
	// Piso plano lejos del nivel y un monstruo de prueba delante.
	const FVector Centro(0.f, 40000.f, -20000.f);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AStaticMeshActor* Piso = GetWorld()->SpawnActor<AStaticMeshActor>(Centro, FRotator::ZeroRotator, Params))
	{
		Piso->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		Piso->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Piso->SetActorScale3D(FVector(100.f, 100.f, 1.f));
	}
	const FVector Pies = Centro + FVector(0.f, 0.f, 50.f);
	C->TeleportTo(Pies + FVector(-200.f, 0.f, C->GetSimpleCollisionHalfHeight() + 5.f), FRotator::ZeroRotator);
	FString Especie;
	FParse::Value(FCommandLine::Get(), TEXT("Monstruo="), Especie);
	UClass* ClaseRival = Especie == TEXT("Fundidor") ? AFundidorVeta::StaticClass() : Especie == TEXT("Polilla") ? APolillaVeta::StaticClass() : AMonstruoPrueba::StaticClass();
	TWeakObjectPtr<AEnemigoJE> Monstruo = GetWorld()->SpawnActor<AEnemigoJE>(ClaseRival, Pies + FVector(250.f, 0.f, 0.f), FRotator(0.f, 180.f, 0.f), Params);

	// Antes de cada golpe Filo se pone a 1.7 m del monstruo, mirandolo (asi la prueba no depende de por donde
	// lo empujo el golpe anterior).
	auto Colocar = [this, Monstruo]()
	{
		ACharacter* Ch = Personaje();
		APlayerController* PC = Ch ? Cast<APlayerController>(Ch->GetController()) : nullptr;
		if (!Ch || !PC || !Monstruo.IsValid() || !Monstruo->EstaVivo())
		{
			return;
		}
		FVector D = Ch->GetActorLocation() - Monstruo->GetActorLocation();
		D.Z = 0.f;
		D = D.IsNearlyZero() ? FVector(-1.f, 0.f, 0.f) : D.GetSafeNormal();
		const FVector Donde = Monstruo->GetActorLocation() + D * 170.f;
		Ch->TeleportTo(FVector(Donde.X, Donde.Y, Ch->GetActorLocation().Z), (-D).Rotation(), false, true);
		Ch->GetCharacterMovement()->StopMovementImmediately();
		PC->SetControlRotation(FRotator(-10.f, (-D).Rotation().Yaw, 0.f));
	};
	auto Anotar = [this, Monstruo](const TCHAR* Que)
	{
		UE_LOG(LogTemp, Display, TEXT("COMBATE_PRUEBA t=%.2f %s | monstruo vida=%.0f aturdido=%d | Filo vida=%.0f cdQ=%.1f cdR=%.1f"), GetWorld()->GetTimeSeconds(), Que,
			Monstruo.IsValid() ? Monstruo->VidaActual() : -1.f, Monstruo.IsValid() && Monstruo->EstaAturdido() ? 1 : 0, VidaActual(), CdPaso, CdCirculo);
	};

	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaRafaga")))
	{
		C->GetController()->SetControlRotation(FRotator(-20,-17,0));
		auto Hit=[this,Monstruo](float Cantidad,bool Crit){
			if(!Monstruo.IsValid()) return;
			FInfoDanoJE I;
			I.Causante=Personaje(); I.Origen=Personaje()->GetActorLocation();
			I.Cantidad=Cantidad; I.bCritico=Crit; I.Tipo=EtiquetasJE::Ataque_Pesado.GetTag();
			Monstruo->RecibirDanoJE(I);
		};
		Despues(1.2f,[Hit,Monstruo](){
			if(!Monstruo.IsValid()) return;
			const float Antes=Monstruo->VidaActual();
			Hit(14,true); Hit(11,false);
			UE_LOG(LogTemp,Display,TEXT("RAFAGA_QA doble=%d"),int32(Monstruo->GolpesRafaga==2 && Monstruo->CriticoRafaga &&
				FMath::IsNearlyEqual(Monstruo->DanoRafaga,Antes-Monstruo->VidaActual(),.01f)));
		});
		auto Captura=[](const TCHAR* N){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Vistas")/N,true,false); };
		Despues(1.32f,[Captura](){Captura(TEXT("Doble.png"));});
		Despues(2.1f,[Hit,Monstruo](){
			if(!Monstruo.IsValid()) return;
			const float Antes=Monstruo->VidaActual();
			Hit(99999,false);
			UE_LOG(LogTemp,Display,TEXT("RAFAGA_QA final=%d"),int32(Monstruo->GolpesRafaga==1 && !Monstruo->CriticoRafaga && Monstruo->DanoRafaga==Antes && !Monstruo->EstaVivo()));
		});
		Despues(2.68f,[Captura](){Captura(TEXT("Caida.png"));});
		Despues(3.6f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
		return;
	}

	if (FParse::Param(FCommandLine::Get(),TEXT("PruebaFluidez")))
	{
		if (Monstruo.IsValid()) Monstruo->Destroy();
		C->GetController()->SetControlRotation(FRotator(-10,0,0));
		Despues(.4f,[this](){PruebaMover=FVector::ForwardVector; Movimiento->bPruebaSprint=true;});
		Despues(1.f,[this](){ bPruebaLigero=true; });
		Despues(1.92f,[this](){ Personaje()->Jump(); });
		Despues(2.13f,[this](){ Personaje()->StopJumping(); });
		Despues(2.48f,[this](){ bPruebaLigero=false; });
		Despues(3.14f,[this](){ PruebaMover=FVector::ZeroVector; Movimiento->bPruebaSprint=false; });
		Despues(3.5f,[this](){
			UE_LOG(LogTemp,Display,TEXT("FLUIDEZ soltar=%d"),int32(!Combate->Atacando()));
			const FVector Inicio=Personaje()->GetActorLocation();
			PasoFantasma();
			Despues(.45f,[this,Inicio](){
				const float D=FVector::Dist2D(Inicio,Personaje()->GetActorLocation());
				UE_LOG(LogTemp,Display,TEXT("FLUIDEZ paso=%.1f recarga=%.2f"),D,CdPaso);
			});
		});
		int I=0;
		for(float T : {1.19f,1.44f,1.77f,2.09f,2.35f,3.62f})
		{
			Despues(T,[this,N=++I](){
				Foto(FString::Printf(TEXT("Flujo%d"),N));
				UE_LOG(LogTemp,Display,TEXT("FLUIDEZ %d velocidad=%.1f aire=%d corte=%d"),N,
					Personaje()->GetVelocity().Size2D(),int32(Personaje()->GetCharacterMovement()->IsFalling()),Combate->PasoActual());
			});
		}
		Despues(4.1f,[this](){
			auto* Ch=Personaje();
			const FVector Inicio=Ch->GetActorLocation();
			FActorSpawnParameters Datos;
			Datos.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			auto* Muro=GetWorld()->SpawnActor<AStaticMeshActor>(Inicio+FVector(280,0,0),FRotator::ZeroRotator,Datos);
			if(!Muro) return;
			Muro->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Muro->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
			Muro->SetActorScale3D(FVector(.5,8,8));
			CdPaso=0.f;
			PasoFantasma();
			Despues(.45f,[this,Inicio](){
				const float D=FVector::Dist2D(Inicio,Personaje()->GetActorLocation());
				UE_LOG(LogTemp,Display,TEXT("FLUIDEZ muro=%d distancia=%.1f"),int32(D>120 && D<250),D);
			});
		});
		Despues(4.8f,[this](){ GEngine->Exec(GetWorld(),TEXT("quit")); });
		return;
	}

	// -PruebaCombate -PruebaRespuesta. Usa la cola real y el movimiento de la cápsula.
	if (FParse::Param(FCommandLine::Get(), TEXT("PruebaRespuesta")))
	{
		if (Monstruo.IsValid()) Monstruo->SetActorLocation(Pies+FVector(3400,0,0));
		Despues(.6f,[this]()
		{
			Ocupado=.09f;
			Personaje()->AddMovementInput(FVector::RightVector);
			GuardarAccion(EAccionGuardadaFilo::Ligero);
			PedirEsquiva();
		});
		Despues(.765f,[this,Monstruo]()
		{
			if (!Monstruo.IsValid()) return;
			const float Vida = VidaActual(), Cd = CdEsquivar;
			RecibirGolpe(Monstruo.Get(),10.f,false);
			const float Premio = CdEsquivar;
			RecibirGolpe(Monstruo.Get(),10.f,false);
			UE_LOG(LogTemp,Display,TEXT("RESPUESTA esquiva_perfecta=%d"),int32(VidaActual()==Vida && Premio<Cd && CdEsquivar==Premio));
		});
		Despues(.82f,[this]()
		{
			const bool Ok = Invulnerable>0 && Personaje()->GetVelocity().GetSafeNormal2D().Y>.95 &&
				AccionGuardada==EAccionGuardadaFilo::Nada && EsquivaHasta<0;
			UE_LOG(LogTemp,Display,TEXT("RESPUESTA direccion_y_prioridad=%d"),int32(Ok));
		});
		Despues(1.65f,[this](){ Ocupado=.36f; PedirEsquiva(); });
		Despues(2.14f,[this]()
		{
			UE_LOG(LogTemp,Display,TEXT("RESPUESTA caducidad=%d"),int32(EsquivaHasta<Reloj && CdEsquivar<=0.f));
			CdEsquivar=.11f;
			PedirEsquiva();
		});
		Despues(2.4f,[this]()
		{
			UE_LOG(LogTemp,Display,TEXT("RESPUESTA fin_recarga=%d"),int32(Invulnerable>0 && EsquivaHasta<0));
		});
		Despues(3.3f,[this](){ PruebaMover=FVector::ForwardVector; });
		Despues(3.95f,[this](){ PruebaMover=-FVector::ForwardVector; });
		Despues(4.09f,[this]()
		{
			UE_LOG(LogTemp,Display,TEXT("RESPUESTA inversion=%d vx=%.1f"),int32(Personaje()->GetVelocity().X<0),Personaje()->GetVelocity().X);
			PruebaMover=FVector::ZeroVector;
		});
		Despues(4.7f,[this]()
		{
			ACharacter* Ch=Personaje();
			Ch->SetActorLocation(Ch->GetActorLocation()+FVector(0,0,46));
			Ch->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
			Ch->GetCharacterMovement()->Velocity=FVector(0,0,-540);
			PedirEsquiva();
		});
		Despues(4.94f,[this]()
		{
			UE_LOG(LogTemp,Display,TEXT("RESPUESTA aterrizaje=%d"),int32(Invulnerable>0 && EsquivaHasta<0));
		});
		Despues(5.65f,[this,Monstruo]()
		{
			if (Monstruo.IsValid()) Monstruo->SetActorLocation(Personaje()->GetActorLocation()+FVector(165,0,-900));
		});
		Despues(6.14f,[this,Monstruo]()
		{
			if (!Monstruo.IsValid()) return;
			UE_LOG(LogTemp,Display,TEXT("RESPUESTA otro_piso=%d"),int32(!Monstruo->EstaPreparando()));
			Monstruo->SetActorLocation(Personaje()->GetActorLocation()+FVector(165,0,-96));
		});
		Despues(6.65f,[this,Monstruo]()
		{
			UE_LOG(LogTemp,Display,TEXT("RESPUESTA mismo_piso=%d"),int32(Monstruo.IsValid() && Monstruo->EstaPreparando()));
			if(Monstruo.IsValid())
			{
				bPremioEsquiva=false;
				CdEsquivar=.6f;
				const float Antes=VidaActual();
				RecibirGolpe(Monstruo.Get(),10.f,true);
				const float TrasGolpe=VidaActual();
				RecibirGolpe(Monstruo.Get(),10.f,true);
				UE_LOG(LogTemp,Display,TEXT("RESPUESTA impacto_sin_premio=%d"),int32(TrasGolpe<Antes &&
					VidaActual()==TrasGolpe && !Esquivando() && !bPremioEsquiva && CdEsquivar==.6f && PulsoHerida()>0));
			}
			GEngine->Exec(GetWorld(),TEXT("quit"));
		});
		return;
	}

	// -PruebaCargaF: mantiene la F 3 s quieto y 3 s caminando, anotando donde queda Filo.
	if (FParse::Param(FCommandLine::Get(), TEXT("PruebaCargaF")))
	{
		auto Pos = [this](const TCHAR* Que)
		{
			ACharacter* Ch = Personaje();
			if (!Ch) { return; }
			const FVector L = Ch->GetActorLocation();
			UE_LOG(LogTemp, Display, TEXT("CARGAF t=%.2f %s | pos=(%.0f,%.0f,%.0f) vel=%.0f aire=%d atacando=%d fase=%d carga=%.2f"), GetWorld()->GetTimeSeconds(), Que,
				L.X, L.Y, L.Z, Ch->GetVelocity().Size(), Ch->GetCharacterMovement()->IsFalling() ? 1 : 0,
				Combate && Combate->Atacando() ? 1 : 0, Combate ? (int32)Combate->Fase() : -1, Combate ? Combate->Carga() : -1.f);
		};
		if (Monstruo.IsValid()) { Monstruo->Destroy(); }   // sin nadie que lo empuje: solo la F
		Despues(1.5f, [this, Pos]() { Pos(TEXT("antes")); bPruebaMantenerF = true; });
		for (int32 i = 1; i <= 40; ++i) { Despues(1.5f + 0.1f * i, [Pos]() { Pos(TEXT("quieto")); }); }
		Despues(5.6f, [this, Pos]() { bPruebaMantenerF = false; Pos(TEXT("suelta")); });
		Despues(6.5f, [this, Pos]() { Pos(TEXT("antes2")); bPruebaMantenerF = true; if (ACharacter* Ch = Personaje()) { PruebaMover = Ch->GetActorForwardVector(); } });
		for (int32 i = 1; i <= 16; ++i) { Despues(6.5f + 0.25f * i, [Pos]() { Pos(TEXT("caminando")); }); }
		Despues(10.6f, [this, Pos]() { bPruebaMantenerF = false; PruebaMover = FVector::ZeroVector; Pos(TEXT("suelta2")); });
		Despues(11.5f, [Pos]() { Pos(TEXT("final")); });
		// En el aire: salto, tres clics (combo aereo), F (picada); despues otro salto con F: tiene que estar en enfriamiento.
		auto Aire = [this, Pos](const TCHAR* Que)
		{
			Pos(*FString::Printf(TEXT("%s serie=%d cd_picada=%.1f envainada=%d"), Que, Combate ? (int32)Combate->SerieActual() : -1, CdPicada,
				Equipo && Equipo->EstaEnvainada() ? 1 : 0));
		};
		Despues(12.0f, [this, Aire]() { Aire(TEXT("aire_antes")); if (ACharacter* Ch = Personaje()) { Ch->Jump(); } });
		Despues(12.35f, [this, Aire]() { GuardarAccion(EAccionGuardadaFilo::Ligero); Aire(TEXT("aire_clic1")); });
		Despues(12.65f, [this, Aire]() { GuardarAccion(EAccionGuardadaFilo::Ligero); Aire(TEXT("aire_clic2")); });
		Despues(12.95f, [this, Aire]() { GuardarAccion(EAccionGuardadaFilo::Ligero); Aire(TEXT("aire_clic3")); });
		Despues(13.25f, [this, Aire]() { Aire(TEXT("aire_combo")); GuardarAccion(EAccionGuardadaFilo::Pesado); });
		Despues(13.35f, [Aire]() { Aire(TEXT("aire_picada")); });
		Despues(14.6f, [Aire]() { Aire(TEXT("aire_aterrizo")); });
		Despues(15.0f, [this]() { if (ACharacter* Ch = Personaje()) { Ch->Jump(); } });
		Despues(15.3f, [this, Aire]() { GuardarAccion(EAccionGuardadaFilo::Pesado); Aire(TEXT("aire_F_en_enfriamiento")); });
		Despues(15.4f, [Aire]() { Aire(TEXT("aire_F_en_enfriamiento_despues")); });
		Despues(16.f, [Aire]() { Aire(TEXT("aire_en_armas")); });
		Despues(19.8f, [Aire]() { Aire(TEXT("aire_final")); });
		Despues(20.f, [this]() { GEngine->Exec(GetWorld(), TEXT("quit")); });
		return;
	}

	// -PruebaPicada: salta y cae en picada encima del monstruo, en su borde y en el piso; despues de cada una
	// prueba que se pueda esquivar y volver a atacar (antes quedaba trabada en la pose encima del monstruo).
	if (FParse::Param(FCommandLine::Get(), TEXT("PruebaPicada")))
	{
		UE_LOG(LogTemp, Display, TEXT("PICADA_PRUEBA_INICIO"));
		const float PisoZ = Pies.Z;
		auto Estado = [this, PisoZ](const TCHAR* Que)
		{
			ACharacter* Ch = Personaje();
			if (!Ch)
			{
				return;
			}
			UE_LOG(LogTemp, Display, TEXT("PICADA_ESTADO t=%.2f %s | en_aire=%d atacando=%d fase=%d altura=%.0f esquivando=%d"), GetWorld()->GetTimeSeconds(), Que,
				Ch->GetCharacterMovement()->IsFalling() ? 1 : 0, Combate && Combate->Atacando() ? 1 : 0, Combate ? (int32)Combate->Fase() : -1,
				Ch->GetActorLocation().Z - Ch->GetSimpleCollisionHalfHeight() - PisoZ, Ocupado > 0.f ? 1 : 0);
		};
		struct FCaso { const TCHAR* Que; float Lado; float Atras; };
		static const FCaso Casos[] = { { TEXT("encima"), 0.f, 0.f }, { TEXT("borde"), 70.f, 40.f }, { TEXT("piso"), 0.f, 260.f } };
		for (int32 k = 0; k < 3; ++k)
		{
			const float T0 = 1.5f + k * 3.f;
			const FCaso Caso = Casos[k];
			Despues(T0, [this, Monstruo, Caso, Estado]()
			{
				ACharacter* Ch = Personaje();
				if (!Ch || !Monstruo.IsValid())
				{
					return;
				}
				// Bien alto sobre el monstruo (o al lado), asi la picada llega a esperar en el aire antes de tocarlo.
				const FVector M = Monstruo->GetActorLocation();
				const FVector Donde = M + FVector(-Caso.Atras, Caso.Lado, 900.f);
				Ch->TeleportTo(Donde, FRotator::ZeroRotator, false, true);
				Ch->GetCharacterMovement()->StopMovementImmediately();
				Ch->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
				if (Monstruo->EstaVivo() == false)
				{
					UE_LOG(LogTemp, Warning, TEXT("PICADA_PRUEBA monstruo muerto"));
				}
				Estado(*FString::Printf(TEXT("salto %s"), Caso.Que));
			});
			Despues(T0 + 0.1f, [this]() { CdPicada = 0.f; GuardarAccion(EAccionGuardadaFilo::Pesado); });
			Despues(T0 + 0.5f, [Estado]() { Estado(TEXT("cayendo")); });
			Despues(T0 + 1.2f, [Estado]() { Estado(TEXT("despues de la picada")); });
			// Esquivar y volver a atacar: los dos tienen que salir.
			Despues(T0 + 1.3f, [this]() { PedirEsquiva(); });
			Despues(T0 + 1.45f, [Estado]() { Estado(TEXT("esquiva apretada")); });
			Despues(T0 + 2.2f, [this]() { GuardarAccion(EAccionGuardadaFilo::Ligero); });
			Despues(T0 + 2.4f, [Estado]() { Estado(TEXT("ataque apretado")); });
		}
		Despues(10.5f, [this]() { UE_LOG(LogTemp, Display, TEXT("PICADA_PRUEBA_FIN")); GEngine->Exec(GetWorld(), TEXT("quit")); });
		return;
	}

	// Medicion: dano hecho por tipo de ataque, criticos y bajas (llegan como eventos de la progresion).
	struct FMedida
	{
		TMap<FString, float> PorTipo;
		float Total = 0.f;
		int32 Golpes = 0, Criticos = 0, Bajas = 0, Habilidades = 0;
	};
	TSharedRef<FMedida> Medida = MakeShared<FMedida>();
	if (Progresion)
	{
		Progresion->AlEvento.AddLambda([Medida](const FInfoEventoJE& E)
		{
			if (E.Evento.MatchesTagExact(EtiquetasJE::Evento_Golpe.GetTag()))
			{
				Medida->Total += E.Dano.Cantidad;
				Medida->PorTipo.FindOrAdd(E.Dano.Tipo.ToString()) += E.Dano.Cantidad;
				++Medida->Golpes;
			}
			else if (E.Evento.MatchesTagExact(EtiquetasJE::Evento_Critico.GetTag()))
			{
				++Medida->Criticos;
			}
			else if (E.Evento.MatchesTagExact(EtiquetasJE::Evento_Matar.GetTag()))
			{
				++Medida->Bajas;
			}
		});
	}

	// Objetos de la build (copias de PRUEBA) antes de empezar.
	Despues(0.5f, [this, Build]()
	{
		AnotarAtributos(TEXT("base"));
		if (Partida)
		{
			auto Dar = [this](const TCHAR* Que, int32 N) { for (int32 i = 0; i < N; ++i) { Partida->Ganar(ULibreriaPartidaJE::Buscar(Que)); } };
			const bool bTodo = Build == TEXT("todo");
			if (Build == TEXT("dano") || bTodo) { Dar(TEXT("Afilador"), 4); Dar(TEXT("Nodachi"), 1); }
			if (Build == TEXT("ritmo") || bTodo) { Dar(TEXT("Reloj"), 5); }
			if (Build == TEXT("ritmo")) { Dar(TEXT("Afilador"), 1); }   // activa la sinergia "Filo a tiempo"
			if (Build == TEXT("movilidad") || bTodo) { Dar(TEXT("Botas"), 6); Dar(TEXT("Resortes"), 3); Dar(TEXT("Grebas"), 1); }
		}
		AnotarAtributos(*FString::Printf(TEXT("build %s"), *Build));
		UE_LOG(LogTemp, Display, TEXT("COMBATE_PRUEBA critico=%.2f defensa=%.0f"), Progresion ? Progresion->Valor(UAtributosJE::GetProbCriticoAttribute()) : -1.f,
			Progresion ? Progresion->Valor(UAtributosJE::GetDefensaAttribute()) : -1.f);
	});
	Despues(1.0f, [Anotar]() { Anotar(TEXT("listo")); });
	// Ronda fija de 14 s: combo, fuerte, Paso fantasma + combo, Circulo, y combos repetidos mientras se pueda.
	const float Golpe = 0.27f;
	Despues(2.0f, [this, Colocar]() { Colocar(); GuardarAccion(EAccionGuardadaFilo::Ligero); });
	Despues(2.0f + Golpe, [this]() { GuardarAccion(EAccionGuardadaFilo::Ligero); });
	Despues(2.0f + Golpe * 2.f, [this]() { GuardarAccion(EAccionGuardadaFilo::Ligero); });
	Despues(3.6f, [Anotar]() { Anotar(TEXT("despues del combo")); });
	Despues(3.7f, [this, Colocar]() { Colocar(); GuardarAccion(EAccionGuardadaFilo::Pesado); });
	Despues(5.0f, [Anotar]() { Anotar(TEXT("despues del fuerte")); });
	Despues(5.2f, [this, Colocar, Medida]() { Colocar(); ++Medida->Habilidades; GuardarAccion(EAccionGuardadaFilo::Paso); });
	Despues(5.7f, [this]() { GuardarAccion(EAccionGuardadaFilo::Ligero); });
	Despues(5.7f + Golpe, [this]() { GuardarAccion(EAccionGuardadaFilo::Ligero); });
	Despues(6.8f, [Anotar]() { Anotar(TEXT("despues del paso y combo")); });
	Despues(7.0f, [this, Colocar, Anotar, Medida]() { Colocar(); ++Medida->Habilidades; Anotar(TEXT("circulo")); GuardarAccion(EAccionGuardadaFilo::Circulo); });
	// Despues del circulo: combos y Q cada vez que este listo (asi el enfriamiento cuenta en el resultado).
	for (int32 k = 0; k < 7; ++k)
	{
		const float T0 = 10.6f + k * 0.8f;
		Despues(T0, [this, Colocar, Medida]()
		{
			Colocar();
			if (CdPaso <= 0.f)
			{
				++Medida->Habilidades;
				GuardarAccion(EAccionGuardadaFilo::Paso);
			}
			else
			{
				GuardarAccion(EAccionGuardadaFilo::Ligero);
			}
		});
		Despues(T0 + Golpe, [this]() { GuardarAccion(EAccionGuardadaFilo::Ligero); });
	}
	// El resumen y el cierre pertenecen al ensayo. Morir cancela los ataques pendientes.
	FTimerHandle Resumen,FinRonda;
	GetWorld()->GetTimerManager().SetTimer(Resumen,FTimerDelegate::CreateWeakLambda(this,[this, Anotar, Medida, Build]()
	{
		Anotar(TEXT("fin de la ronda"));
		TArray<FString> Partes;
		for (const TPair<FString, float>& P : Medida->PorTipo)
		{
			Partes.Add(FString::Printf(TEXT("%s=%.0f"), *P.Key, P.Value));
		}
		UE_LOG(LogTemp, Display, TEXT("BUILD_RESUMEN build=%s dano_total=%.0f golpes=%d criticos=%d bajas=%d habilidades=%d | %s"), *Build, Medida->Total, Medida->Golpes,
			Medida->Criticos, Medida->Bajas, Medida->Habilidades, *FString::Join(Partes, TEXT(" ")));
		if (Partida)
		{
			Partida->EmpezarPartida();
		}
		AnotarAtributos(TEXT("partida nueva"));
	}),16.4f,false);
	GetWorld()->GetTimerManager().SetTimer(FinRonda,FTimerDelegate::CreateWeakLambda(this,[this](){
		UE_LOG(LogTemp, Display, TEXT("COMBATE_PRUEBA_FIN"));
		GEngine->Exec(GetWorld(),TEXT("quit"));
	}),16.8f,false);
}

void UKitFilo::PrepararPruebaEquipo()
{
	ACharacter* C = Personaje();
	if (!C)
	{
		return;
	}
	UE_LOG(LogTemp, Display, TEXT("EQUIPO_PRUEBA_INICIO arma_separada=%d"), Equipo && Equipo->ArmaSeparada() ? 1 : 0);
	// Quieto en un piso plano; la camara gira alrededor (bVistas fija el giro cada cuadro) y Filo no gira con ella.
	bVistas = true;
	if (Movimiento)
	{
		Movimiento->bPruebaOrientar = true;
	}
	const FVector Centro(0.f, -40000.f, -20000.f);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AStaticMeshActor* Piso = GetWorld()->SpawnActor<AStaticMeshActor>(Centro, FRotator::ZeroRotator, Params))
	{
		Piso->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		Piso->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Piso->SetActorScale3D(FVector(40.f, 40.f, 1.f));
	}
	C->TeleportTo(Centro + FVector(0.f, 0.f, 50.f + C->GetSimpleCollisionHalfHeight() + 5.f), FRotator::ZeroRotator);
	if (USpringArmComponent* Brazo = C->FindComponentByClass<USpringArmComponent>())
	{
		Brazo->TargetArmLength = 420.f;
		Brazo->SocketOffset = FVector(0.f, 0.f, 10.f);
		Brazo->bEnableCameraLag = false;
		Brazo->bEnableCameraRotationLag = false;
	}
	if (UCameraComponent* Cam = C->FindComponentByClass<UCameraComponent>())
	{
		Cam->SetFieldOfView(50.f);
		Cam->SetRelativeRotation(FRotator::ZeroRotator);
	}
	auto Vueltas = [this](const FString& Nombre, float Desde)
	{
		// De frente (camara del lado +X mirando a Filo), de lado y de atras.
		Despues(Desde, [this]() { YawVista = 180.f; });
		Despues(Desde + 0.5f, [this, Nombre]() { Foto(TEXT("equipo_") + Nombre + TEXT("_frente")); });
		Despues(Desde + 0.7f, [this]() { YawVista = 90.f; });
		Despues(Desde + 1.2f, [this, Nombre]() { Foto(TEXT("equipo_") + Nombre + TEXT("_lado")); });
		Despues(Desde + 1.4f, [this]() { YawVista = 0.f; });
		Despues(Desde + 1.9f, [this, Nombre]() { Foto(TEXT("equipo_") + Nombre + TEXT("_atras")); });
	};
	Vueltas(TEXT("1_base"), 1.5f);
	Despues(3.8f, [this]()
	{
		if (Partida)
		{
			for (UDatosObjetoJE* O : UDatosEquipoJE::DePrueba())
			{
				Partida->Ganar(O);
			}
		}
		UE_LOG(LogTemp, Display, TEXT("EQUIPO_PRUEBA puesto: %s | defensa=%.0f dano=%.2f vel_ataque=%.2f mov=%.2f"), Equipo ? *Equipo->Resumen() : TEXT("-"),
			Progresion ? Progresion->Valor(UAtributosJE::GetDefensaAttribute()) : -1.f, Progresion ? Progresion->Valor(UAtributosJE::GetMultDanoAttribute()) : -1.f,
			Progresion ? Progresion->Valor(UAtributosJE::GetVelocidadAtaqueAttribute()) : -1.f, Progresion ? Progresion->Valor(UAtributosJE::GetVelocidadMovAttribute()) : -1.f);
	});
	Vueltas(TEXT("2_equipado"), 4.2f);
	// Un corte con la nodachi puesta (la malla sigue la animacion).
	// (Al atacar Filo mira hacia donde mira la camara: despues se gira la camara para verlo de lado.)
	Despues(6.4f, [this]() { YawVista = 90.f; GuardarAccion(EAccionGuardadaFilo::Ligero); });
	Despues(6.46f, [this]() { YawVista = 0.f; });
	Despues(6.62f, [this]() { Foto(TEXT("equipo_3_corte_nodachi")); });
	Despues(7.4f, [this]()
	{
		if (Partida)
		{
			Partida->EmpezarPartida();
		}
		UE_LOG(LogTemp, Display, TEXT("EQUIPO_PRUEBA partida nueva: equipo='%s' defensa=%.0f"), Equipo ? *Equipo->Resumen() : TEXT("-"),
			Progresion ? Progresion->Valor(UAtributosJE::GetDefensaAttribute()) : -1.f);
	});
	Vueltas(TEXT("4_partida_nueva"), 7.8f);
	Despues(10.2f, [this]() { UE_LOG(LogTemp, Display, TEXT("EQUIPO_PRUEBA_FIN")); GEngine->Exec(GetWorld(), TEXT("quit")); });
}

void UKitFilo::AnotarAtributos(const TCHAR* Cuando) const
{
	if (!Progresion)
	{
		return;
	}
	UE_LOG(LogTemp, Display, TEXT("PARTIDA_ATRIBUTOS %s: mov=%.3f salto=%.3f dano=%.3f enfriamiento=%.3f vel_ataque=%.3f | objetos: %s"), Cuando,
		Progresion->Valor(UAtributosJE::GetVelocidadMovAttribute()), Progresion->Valor(UAtributosJE::GetMultSaltoAttribute()),
		Progresion->Valor(UAtributosJE::GetMultDanoAttribute()), Progresion->Valor(UAtributosJE::GetReduccionEnfriamientoAttribute()),
		Progresion->Valor(UAtributosJE::GetVelocidadAtaqueAttribute()), Partida && !Partida->Resumen().IsEmpty() ? *Partida->Resumen() : TEXT("ninguno"));
}

void UKitFilo::GuardarAccion(EAccionGuardadaFilo Accion)
{
	AccionGuardada = Accion;
	AccionGuardadaRestante = UComponenteCombateJE::TiempoBuffer;
}

void UKitFilo::IntentarAccionGuardada(float DeltaTime)
{
	if (AccionGuardada == EAccionGuardadaFilo::Nada)
	{
		return;
	}
	// Mientras no se pueda, espera (la voltereta no se corta; si hay un ataque, manda la tabla de
	// cancelaciones del combate). En guardia solo se guardan habilidades: los ataques ni se guardan.
	const EAccionJE Tipo = AccionGuardada == EAccionGuardadaFilo::Ligero ? EAccionJE::Ligero
		: AccionGuardada == EAccionGuardadaFilo::Pesado ? EAccionJE::Pesado : EAccionJE::Habilidad;
	const float Cd = AccionGuardada == EAccionGuardadaFilo::Paso ? CdPaso :
		AccionGuardada == EAccionGuardadaFilo::Circulo ? CdCirculo : 0.f;
	if (Ocupado > 0.f || (Cd > 0.f && Cd <= AccionGuardadaRestante) || (Combate && !Combate->PuedeCancelarCon(Tipo)))
	{
		AccionGuardadaRestante -= DeltaTime;
		if (AccionGuardadaRestante <= 0.f)
		{
			AccionGuardada = EAccionGuardadaFilo::Nada;
		}
		return;
	}
	const EAccionGuardadaFilo Accion = AccionGuardada;
	AccionGuardada = EAccionGuardadaFilo::Nada;
	switch (Accion)
	{
	case EAccionGuardadaFilo::Ligero:
		Combo();
		break;
	case EAccionGuardadaFilo::Pesado:
		AtaqueFuerte();
		break;
	case EAccionGuardadaFilo::Paso:
		PasoFantasma();
		break;
	case EAccionGuardadaFilo::Circulo:
		EmpezarCirculo();
		break;
	default:
		break;
	}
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

// =====================================================================
// Combate con la katana (datos del arma + lo visual propio de Filo)
// =====================================================================

void UKitFilo::LlenarKatana(UDatosArmaJE* Arma)
{
	if (!Arma)
	{
		return;
	}
	auto Montaje = [](const TCHAR* Nombre)
	{
		return LoadObject<UAnimMontage>(nullptr, *FString::Printf(TEXT("/Game/Personajes/Filo/Montajes/%s.%s"), Nombre, Nombre));
	};
	auto Sonido = [](const TCHAR* Nombre)
	{
		return TSoftObjectPtr<USoundBase>(FSoftObjectPath(FString::Printf(TEXT("/Game/Audio/Combate/%s.%s"), Nombre, Nombre)));
	};
	UAnimMontage* Combo = Montaje(TEXT("AM_Filo_Combo"));
	UAnimMontage* Katana = Montaje(TEXT("AM_Katana_Combo"));
	UAnimMontage* Fuerte = Montaje(TEXT("AM_Filo_Fuerte"));
	const float F = 1.f / 30.f; // las animaciones de Filo estan a 30 cuadros por segundo

	Arma->Nombre = FText::FromString(TEXT("Katana de Filo"));
	Arma->Descripcion = FText::FromString(TEXT("Hoja rapida: combo de tres cortes, corte fuerte cargable, corte en retirada y picada desde el aire."));
	Arma->DanoBase = CorteBase;
	Arma->VelocidadAtaque = 1.f;
	Arma->Alcance = 240.f;
	Arma->VentanaCombo = 0.9f;
	Arma->Impacto.Sonido = Sonido(TEXT("S_Impacto_Corte"));
	Arma->Impacto.PausaGolpe = 0.03f;
	Arma->Impacto.EscalaSacudida = 1.5f;
	Arma->Sonidos.Critico = Sonido(TEXT("S_Critico"));
	Arma->Sonidos.CargaLista = Sonido(TEXT("S_CargaLista"));
	Arma->Sonidos.Bloqueo = Sonido(TEXT("S_Bloqueo"));
	Arma->Sonidos.Parry = Sonido(TEXT("S_Parry"));

	// Combo ligero: mismos cuadros que antes (tajo en 4/4/7, golpe en 7/8/10), ahora con ventana de golpe,
	// punto de cancelacion y recuperacion. Recuperacion corta: se encadena 0.07 s despues del golpe, moverse
	// suelta el ataque un poco despues y la cola de la animacion se mezcla con la locomocion.
	// Golpe por la hoja: la ventana cubre el recorrido real del filo por delante (de donde entra a donde sale en
	// la animacion), y el golpe sale en el cuadro en que la hoja toca el cuerpo, no en uno fijo.
	auto Corte = [&](FName Seccion, float CuadroTajo, float CuadroGolpe, float Cancelar, float Dur, float MultDano, float Alcance, float Aturdir, float Avance, int32 Visual,
		float CuadroEntra = -1.f, float CuadroSale = -1.f)
	{
		FPasoAtaqueJE P;
		P.Montaje = Combo;
		P.Seccion = Seccion;
		P.Velocidad = 1.4f;
		P.TiempoEfecto = CuadroTajo * F;
		P.InicioGolpe = CuadroEntra >= 0.f ? CuadroEntra * F : CuadroGolpe * F - 0.03f;
		P.FinGolpe = CuadroSale >= 0.f ? CuadroSale * F : CuadroGolpe * F + 0.06f;
		P.Cancelable = Cancelar;
		P.Duracion = Dur;
		P.SalidaMovimiento = Cancelar + 0.05f;
		P.MezclaSalida = 0.16f;
		P.MultDano = MultDano;
		P.Alcance = Alcance;
		P.AnchoArco = 0.25f;
		P.Aturdir = Aturdir;
		P.Avance = Avance;
		P.Tipo = EtiquetasJE::Ataque_Ligero;
		P.Visual = Visual;
		P.SonidoAire = Sonido(TEXT("S_Aire_Ligero"));
		return P;
	};
	Arma->ComboLigero.Reset();
	// Combo de Arte/Katana: tablas de 24, 26 y 34 cuadros con contacto en el 8, el 9 y el 13. Aqui los tiempos cuentan
	// desde cero (cuadro de la tabla menos uno). A velocidad 1.5 el dano por segundo queda como con el combo anterior.
	// El avance (75, 95 y 145 cm) es root motion; con un enemigo delante Motion Warping lo deja a distancia de hoja.
	auto Pisar = [Katana](FPasoAtaqueJE& P, float Maximo)
	{
		P.Montaje = Katana;
		P.Velocidad = 1.5f;
		P.bAvanceRaiz = true;
		P.PasoMaximo = Maximo;
	};
	FPasoAtaqueJE Corte1 = Corte(TEXT("Attack1"), 5.5f, 7.f, 11.f * F, 23.f * F, 1.f, 240.f, 0.f, 0.f, 0, 5.5f, 9.f);
	Pisar(Corte1, 110.f);
	Arma->ComboLigero.Add(Corte1);
	FPasoAtaqueJE Corte2 = Corte(TEXT("Attack2"), 5.5f, 8.f, 12.f * F, 25.f * F, 1.f, 240.f, 0.f, 0.f, 1, 6.5f, 10.5f);
	Pisar(Corte2, 120.f);
	Arma->ComboLigero.Add(Corte2);
	FPasoAtaqueJE Final = Corte(TEXT("Attack3"), 9.5f, 12.f, 17.f * F, 33.f * F, 1.75f, 280.f, 1.2f, 0.f, 2, 10.5f, 14.5f);
	Pisar(Final, 170.f);
	Final.Empuje = 520.f;

	Final.Impacto.PausaGolpe = 0.05f;
	Final.Impacto.EscalaSacudida = 3.f;
	Final.Impacto.Sonido = Sonido(TEXT("S_Impacto_Pesado"));
	Final.SonidoAire = Sonido(TEXT("S_Aire_Pesado"));
	Arma->ComboLigero.Add(Final);

	// Pesado: salto con corte en diagonal (golpe en el cuadro 14). Mantener el boton lo carga en la pose de
	// anticipacion (cuadro 9): hasta 60% mas de dano, mas empuje y mas peso en el impacto.
	FPasoAtaqueJE Pesado;
	Pesado.Montaje = Fuerte;
	Pesado.Velocidad = 1.2f;
	Pesado.TiempoEfecto = 12.f * F;
	Pesado.InicioGolpe = 12.5f * F;
	Pesado.FinGolpe = 16.f * F;
	// Recuperacion moderada: sigue siendo el ataque lento, pero suelta antes que la animacion completa.
	Pesado.Cancelable = 24.f * F;
	Pesado.Duracion = 1.f;
	Pesado.SalidaMovimiento = 26.f * F;
	Pesado.MezclaSalida = 0.22f;
	Pesado.MultDano = 2.25f;
	Pesado.Alcance = 300.f;
	Pesado.AnchoArco = 0.3f;
	Pesado.Aturdir = 1.5f;
	Pesado.Empuje = 700.f;
	Pesado.Tipo = EtiquetasJE::Ataque_Pesado;
	Pesado.CargaInicio = 9.f * F;
	Pesado.CargaMaxima = 0.8f;
	Pesado.MultDanoCarga = 1.6f;
	Pesado.Visual = 2;
	Pesado.SonidoAire = Sonido(TEXT("S_Aire_Pesado"));
	Pesado.Impacto.PausaGolpe = 0.06f;
	Pesado.Impacto.EscalaSacudida = 4.5f;
	Pesado.Impacto.Sonido = Sonido(TEXT("S_Impacto_Pesado"));
	Arma->ComboPesado.Reset();
	Arma->ComboPesado.Add(Pesado);

	// Corte en retirada (atras + clic): salta hacia atras y corta hacia adelante con el reves.
	FPasoAtaqueJE Atras = Corte(TEXT("Corte2"), 4.f, 8.f, 8.f * F + 0.1f, 0.7f, 1.1f, 230.f, 0.f, 0.f, 1);
	Atras.Retroceso = 750.f;
	Arma->AtaqueAtras.Reset();
	Arma->AtaqueAtras.Add(Atras);

	// Picada (F en el aire, con enfriamiento): baja en picada con el corte vertical y golpea todo alrededor al caer.
	FPasoAtaqueJE Picada = Corte(TEXT("Corte3"), 7.f, 10.f, 0.5f, 0.8f, 1.5f, 260.f, 0.8f, 0.f, 3);
	Picada.AnchoArco = -1.f;
	Picada.Tipo = EtiquetasJE::Ataque_Aereo;
	Picada.Empuje = 600.f;
	Picada.Impacto.PausaGolpe = 0.05f;
	Picada.Impacto.EscalaSacudida = 4.f;
	Picada.Impacto.Sonido = Sonido(TEXT("S_Impacto_Pesado"));
	Picada.SonidoAire = Sonido(TEXT("S_Aire_Pesado"));
	Arma->AtaqueAereo.Reset();
	Arma->AtaqueAereo.Add(Picada);
}

void UKitFilo::PrepararCombate(ACharacter* C)
{
	Combate = C->FindComponentByClass<UComponenteCombateJE>();
	if (!Combate)
	{
		Combate = NewObject<UComponenteCombateJE>(C, TEXT("CombateFilo"));
		Combate->RegisterComponent();
	}
	// El arma editable en el editor si existe; si no, la katana armada en codigo con los mismos valores.
	UDatosArmaJE* Katana = nullptr;
	if (FPackageName::DoesPackageExist(TEXT("/Game/Datos/Armas/DA_Katana_Filo")))
	{
		Katana = LoadObject<UDatosArmaJE>(nullptr, TEXT("/Game/Datos/Armas/DA_Katana_Filo.DA_Katana_Filo"));
	}
	if (!Katana)
	{
		Katana = NewObject<UDatosArmaJE>(this, TEXT("KatanaFilo"));
		LlenarKatana(Katana);
	}
	Combate->Arma = Katana;
	// Primero intención, después estado de combate, límites de marcha y finalmente la cápsula.
	Combate->AddTickPrerequisiteComponent(this);
	Movimiento->AddTickPrerequisiteComponent(Combate);
	C->GetCharacterMovement()->AddTickPrerequisiteComponent(Movimiento);

	TWeakObjectPtr<UKitFilo> Yo(this);
	// La hoja que se ve (el equipo se arma despues del combate: se lee en cada golpe).
	Combate->LineaHoja = [Yo](FVector& Base, FVector& Punta)
	{
		return Yo.IsValid() && Yo->Equipo && Yo->Equipo->LineaHoja(Base, Punta);
	};
	Combate->DireccionPedida = [Yo]()
	{
		return Yo.IsValid() && Yo->Movimiento ? Yo->Movimiento->DireccionPedida() : FVector::ZeroVector;
	};
	Combate->AntesDeAtacar = [Yo](const FPasoAtaqueJE& P, ESerieAtaqueJE S)
	{
		UKitFilo* K = Yo.Get();
		ACharacter* Ch = K ? K->Personaje() : nullptr;
		if (!Ch)
		{
			return;
		}
		// Hacia donde va el corte: al enemigo elegido si hay uno razonable, si no hacia donde mira la camara.
		// Gira en un instante corto (no de golpe) y el giro queda quieto mientras dura el corte.
		AEnemigoJE* Objetivo = S == ESerieAtaqueJE::Atras ? nullptr : K->ObjetivoDelAtaque();
		K->Combate->FijarObjetivo(Objetivo);
		float Yaw = Ch->GetController() ? Ch->GetController()->GetControlRotation().Yaw : Ch->GetActorRotation().Yaw;
		if (Objetivo)
		{
			Yaw = (Objetivo->GetActorLocation() - Ch->GetActorLocation()).GetSafeNormal2D().Rotation().Yaw;
		}
		if (K->Movimiento)
		{
			K->Movimiento->GirarHacia(Yaw, 0.07f);
			K->Movimiento->BloquearGiro(FMath::Max(P.Cancelable, P.InicioGolpe) / FMath::Max(P.Velocidad, 0.1f));
		}
		else
		{
			Ch->SetActorRotation(FRotator(0.f, Yaw, 0.f));
		}
		if (K->Movimiento)
		{
			if (S != ESerieAtaqueJE::Ligero) K->Movimiento->CortarSprint();
			if (S == ESerieAtaqueJE::Pesado)
			{
				K->Movimiento->BloquearGiro(0.85f);
			}
			else if (S == ESerieAtaqueJE::Atras)
			{
				K->Movimiento->BloquearGiro(0.5f);
			}
		}
		// Motion Warping del combo: el contacto queda a distancia de hoja del cuerpo elegido.
		if (P.bAvanceRaiz && K->Warping)
		{
			if (Objetivo)
			{
				FVector A, B;
				float Radio = 45.f;
				if (!Objetivo->CuerpoGolpeJE(A, B, Radio)) A = Objetivo->GetActorLocation();
				FVector Hacia = A - Ch->GetActorLocation();
				Hacia.Z = 0.f;
				// Despues del contacto las tres tablas avanzan 15 cm mas.
				const float Paso = FMath::Clamp(float(Hacia.Size()) - Radio - Ch->GetSimpleCollisionRadius() - 75.f, 0.f, P.PasoMaximo);
				K->Warping->AddOrUpdateWarpTargetFromLocationAndRotation(TEXT("Objetivo"),
					Ch->GetActorLocation() + Hacia.GetSafeNormal() * FMath::Max(1.f, Paso - 15.f), Hacia.Rotation());
			}
			else
			{
				K->Warping->RemoveWarpTarget(TEXT("Objetivo"));
			}
		}
		// Motion Warping del pesado: con un monstruo apuntado a menos de 7 m, el salto termina justo delante de el.
		if (S == ESerieAtaqueJE::Pesado && K->Warping)
		{
			AEnemigoJE* Obj = K->ObjetivoApuntado();
			FVector Hacia = Obj ? Obj->GetActorLocation() - Ch->GetActorLocation() : FVector::ZeroVector;
			Hacia.Z = 0.f;
			if (Obj && Hacia.Size() < 700.f)
			{
				const FVector Donde = Obj->GetActorLocation() - Hacia.GetSafeNormal() * 120.f;
				K->Warping->AddOrUpdateWarpTargetFromLocationAndRotation(TEXT("Objetivo"), FVector(Donde.X, Donde.Y, Ch->GetActorLocation().Z), Hacia.Rotation());
			}
			else
			{
				K->Warping->RemoveWarpTarget(TEXT("Objetivo"));
			}
		}
	};
	Combate->AlEfecto = [Yo](const FPasoAtaqueJE& P, ESerieAtaqueJE S)
	{
		if (UKitFilo* K = Yo.Get())
		{
			const int32 V = FMath::Clamp(P.Visual, 0, 2);
			K->GolpeCombo = V;
			K->TajoDelCombo(V);
		}
	};
	Combate->AlAbrirGolpe = [Yo](const FPasoAtaqueJE& P, ESerieAtaqueJE S)
	{
		UKitFilo* K = Yo.Get();
		ACharacter* Ch = K ? K->Personaje() : nullptr;
		if (!Ch)
		{
			return;
		}
		const FVector Pos = Ch->GetActorLocation();
		const FVector Fwd = Ch->GetActorForwardVector();
		if (S == ESerieAtaqueJE::Aereo)
		{
			// Aterriza: anillo de niebla y tajos que suben del piso alrededor.
			AEfectoNiebla::Crear(K->GetWorld(), Pos - FVector(0.f, 0.f, 80.f), 1.3f, 0.8f, 12);
			for (int32 i = 0; i < 6; ++i)
			{
				const float Yaw = Ch->GetActorRotation().Yaw + i * 60.f;
				AEfectoTajo::Crear(K->GetWorld(), Pos + FRotator(0.f, Yaw, 0.f).Vector() * 140.f - FVector(0.f, 0.f, 60.f), FRotator(0.f, Yaw, -90.f),
					130.f, i % 2 == 0 ? ColorTajo : ColorDorado, 0.26f, false, 6.f);
			}
		}
		else if (S == ESerieAtaqueJE::Pesado)
		{
			AEfectoNiebla::Crear(K->GetWorld(), Pos + Fwd * 140.f - FVector(0.f, 0.f, 70.f), 0.9f + 0.4f * K->Combate->Carga(), 0.7f, 8);
		}
		else if (P.Visual == 2)
		{
			// El golpe de arriba abajo levanta polvo de niebla al frente.
			AEfectoNiebla::Crear(K->GetWorld(), Pos + Fwd * 130.f - FVector(0.f, 0.f, 70.f), 0.7f, 0.6f, 7);
		}
	};
	Combate->AlImpactar = [Yo](AActor* Objetivo, const FInfoDanoJE& Info, const FPasoAtaqueJE& P, const FVector& Sobre)
	{
		UKitFilo* K = Yo.Get();
		if (!K || !Objetivo)
		{
			return;
		}
		// Chispa del impacto: un tajo chico cruzado sobre el objetivo (dorado y doble si es critico o pesado).
		const float Eje=(Objetivo->GetActorLocation()-K->GetOwner()->GetActorLocation()).Rotation().Yaw;
		const bool bFuerte = Info.bCritico || Info.Tipo == EtiquetasJE::Ataque_Pesado.GetTag() || Info.Tipo == EtiquetasJE::Ataque_Aereo.GetTag();
		K->FinContacto = K->Reloj + .155f;
		K->bContactoFuerte = bFuerte;
		if(K->EsArcher())
		{
			// La daga y las proyecciones comparten la firma violeta. Un solo destello por contacto.
			const FLinearColor Tinta(.55f,.12f,2.f);
			AEfectoTajo::Crear(K->GetWorld(),Sobre,FRotator(0,Eje+90,48),bFuerte ? 95.f:64.f,Tinta,.14f,false,5.f);
			AEfectoTajo::Crear(K->GetWorld(),Sobre,FRotator(0,Eje+90,-42),bFuerte ? 78.f:33.f,
				bFuerte ? ColorDorado : FLinearColor(.66f,.49f,1.f),.11f,true,4.f);
			if(Info.bCritico) K->Mensaje(TEXT("CRÍTICO"),ColorDorado,.5f);
			return;
		}
		if (!EfectosFab::Sistema(TEXT("Impacto")))
		{
		AEfectoTajo::Crear(K->GetWorld(), Sobre, FRotator(0.f, Eje+90.f, 44.f),
			bFuerte ? 100.f : 70.f, ColorTajoClaro, 0.16f, false, 5.f);
		if (bFuerte)
		{
			AEfectoTajo::Crear(K->GetWorld(), Sobre, FRotator(0.f, Eje+90.f, -46.f),
				120.f, ColorDorado, 0.2f, true, 6.f);
		}
		// Rayos breves en el punto de contacto. No cambian la ventana de daño.
		const float Fase = FMath::FRandRange(-18.f,18.f);
		for (int32 Rayo = 0; Rayo < (bFuerte ? 4 : 2); ++Rayo)
		{
			const float A = Fase + 90.f * Rayo;
			const FVector D = FRotator(A, K->GetOwner()->GetActorRotation().Yaw + 90.f, 0.f).Vector();
			AEfectoTajo::Crear(K->GetWorld(), Sobre + D * (bFuerte ? 42.f : 26.f), D.Rotation(),
				bFuerte ? 35.f : 21.f, bFuerte ? ColorDorado : ColorTajo, 0.12f + Rayo * 0.018f, Rayo%2 != 0, 3.f);
		}
		}
		if (Info.bCritico)
		{
			K->Mensaje(TEXT("CRÍTICO"), FLinearColor(1.f, 0.8f, 0.3f), 0.5f);
		}
	};
	Combate->AlCargaLista = [Yo]()
	{
		UKitFilo* K = Yo.Get();
		ACharacter* Ch = K ? K->Personaje() : nullptr;
		if (!Ch)
		{
			return;
		}
		// Destello dorado en la hoja: la carga esta completa, suelta para el golpe maximo.
		const FVector Hoja = Ch->GetActorLocation() + FVector(0.f, 0.f, 40.f);
		const float Yaw = Ch->GetActorRotation().Yaw;
		AEfectoTajo::Crear(K->GetWorld(), Hoja, FRotator(0.f, Yaw, 60.f), 70.f, ColorDorado, 0.22f, false, 9.f);
		AEfectoTajo::Crear(K->GetWorld(), Hoja, FRotator(0.f, Yaw, -60.f), 70.f, ColorDorado, 0.22f, true, 9.f);
		K->Combate->Sacudir(1.f, 0.1f);
		K->Vibrar(0.f,.5f,.09f);
	};
}

int32 UKitFilo::ManosOcupadas() const
{
	if(!CargaManual.IsValid() || !CargaManual->EstaCargada() || CargaManual->GetAttachParentActor()!=GetOwner()) return 0;
	return CargaManual->Pesada() ? 2 : 1;
}

float UKitFilo::AlturaRecogida() const
{
	return ManosOcupadas() ? CargaManual->AjusteManos() : 0.f;
}

void UKitFilo::TomarCarga(AMuestraVendible* Objeto)
{
	CargaManual=Objeto;
	AccionGuardada=EAccionGuardadaFilo::Nada;
	if(Combate) Combate->Interrumpir();
	if(Tensando) AccionesArcher(0,false,false,false,true);
	HastaDaga=0;
}

void UKitFilo::CaerAlVacio()
{
#if JE_PANEL_PRUEBAS
	if(InmortalLab) return;
#endif
	if(EstaMuerto()) return;
	FijarVida(VidaActual()-VidaMaxima()*.25f);
	SinDano=0; Destello=1.f; ++GolpesRecibidos;
	if(Combate) Combate->Interrumpir();
	if(VidaActual()<=0) Morir();
	else AudioJE::Local(GetOwner(),TEXT("Jugador_Herida"));
}

void UKitFilo::Combo()
{
	if(ManosOcupadas()==2) return;
	// Los tiempos, el dano y el feedback del combo vienen del arma (LlenarKatana o DA_Katana_Filo).
	if (Ocupado > 0.f || !Combate)
	{
		return;
	}
	Combate->PedirLigero();
}

void UKitFilo::TajoDelCombo(int32 Paso)
{
	if (!bArcher && EfectosFab::Sistema(TEXT("Estela"))) return;
	ACharacter* C = Personaje();
	if (!C)
	{
		return;
	}
	const FVector Pos = C->GetActorLocation();
	const FVector Fwd = C->GetActorForwardVector();
	const float Yaw = C->GetActorRotation().Yaw;
	auto Seguir=[C](AEfectoTajo* E){
		if(E)
		{
			E->Portador=C;
			E->OrigenPortador=C->GetActorLocation();
			E->AddTickPrerequisiteComponent(C->GetCharacterMovement());
			E->Brillo*=1.4f;
		}
	};
	// Corte 1: horizontal, de derecha a izquierda. Corte 2: diagonal hacia arriba, de abajo-izquierda
	// a arriba-derecha. Corte 3: vertical, de arriba abajo, mas grande.
	switch (Paso)
	{
	case 0:
		Seguir(AEfectoTajo::Crear(GetWorld(), Pos - Fwd * 30.f + FVector(0.f, 0.f, 25.f), FRotator(-4.f, Yaw, -12.f), 200.f, ColorTajo, 0.24f, true, 7.f));
		Seguir(AEfectoTajo::Crear(GetWorld(), Pos - Fwd * 20.f + FVector(0.f, 0.f, 25.f), FRotator(-4.f, Yaw, -12.f), 170.f, ColorTajoClaro, 0.2f, true, 4.f));
		break;
	case 1:
		Seguir(AEfectoTajo::Crear(GetWorld(), Pos - Fwd * 30.f + FVector(0.f, 0.f, 30.f), FRotator(0.f, Yaw, -38.f), 200.f, ColorTajo, 0.24f, false, 7.f));
		Seguir(AEfectoTajo::Crear(GetWorld(), Pos - Fwd * 20.f + FVector(0.f, 0.f, 30.f), FRotator(0.f, Yaw, -38.f), 170.f, ColorTajoClaro, 0.2f, false, 4.f));
		break;
	default:
		Seguir(AEfectoTajo::Crear(GetWorld(), Pos - Fwd * 10.f + FVector(0.f, 0.f, 10.f), FRotator(0.f, Yaw, 90.f), 230.f, ColorTajo, 0.3f, false, 9.f));
		Seguir(AEfectoTajo::Crear(GetWorld(), Pos + FVector(0.f, 0.f, 10.f), FRotator(0.f, Yaw, 90.f), 195.f, ColorDorado, 0.26f, false, 5.f));
		break;
	}
}

void UKitFilo::PegarEnArco(float Alcance, float Dano, float Aturde, float Ancho, FGameplayTag Tipo)
{
	ACharacter* C = Personaje();
	if (!C)
	{
		return;
	}
	const FVector Pos = C->GetActorLocation();
	const FVector Fwd = C->GetActorForwardVector();
	for (TActorIterator<AEnemigoJE> It(GetWorld()); It; ++It)
	{
		if (!It->EstaVivo())
		{
			continue;
		}
		FVector D = It->GetActorLocation() - Pos;
		D.Z = 0.f;
		if (D.Size() < Alcance + 60.f && FVector::DotProduct(D.GetSafeNormal(), Fwd) > Ancho)
		{
			Danar(*It, Dano, Pos, Tipo);
			if (Aturde > 0.f && It->EstaVivo())
			{
				It->Aturdir(Aturde);
			}
			// Chispa del impacto: un tajo chico cruzado sobre el monstruo.
			AEfectoTajo::Crear(GetWorld(), It->GetActorLocation() + FVector(0.f, 0.f, FMath::FRandRange(70.f, 120.f)),
				FRotator(FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(0.f, 360.f), FMath::FRandRange(0.f, 180.f)), 70.f, ColorTajoClaro, 0.16f, false, 5.f);
		}
	}
}

void UKitFilo::Golpear(AActor* Objetivo, float DanoBase, const FVector& Desde, FGameplayTag Tipo, const FImpactoJE& Impacto, bool bFeedback)
{
	if (!Objetivo)
	{
		return;
	}
	if (Combate)
	{
		Combate->GolpeDirecto(Objetivo, DanoBase, Tipo, 0.f, 0.f, Impacto, Desde, bFeedback);
		return;
	}
	Danar(Objetivo, DanoBase, Desde, Tipo);
}

void UKitFilo::Danar(AActor* Objetivo, float DanoBase, const FVector& Desde, FGameplayTag Tipo)
{
	if (!Objetivo)
	{
		return;
	}
	ULibreriaCombateJE::AplicarDano(Objetivo, ULibreriaCombateJE::CalcularDano(GetOwner(), DanoBase, Tipo, Desde));
}

float UKitFilo::Enfriamiento(float Base) const
{
	const float Reduccion = Progresion ? FMath::Clamp(Progresion->Valor(UAtributosJE::GetReduccionEnfriamientoAttribute()), 0.f, 0.9f) : 0.f;
	return Base * (1.f - Reduccion);
}

void UKitFilo::Avisar(FGameplayTag Evento)
{
	if (Progresion)
	{
		FInfoEventoJE Info;
		Info.Evento = Evento;
		Info.Dano.Causante = GetOwner();
		Progresion->NotificarEvento(Info);
	}
}

float UKitFilo::VidaActual() const
{
	return Progresion ? Progresion->Valor(UAtributosJE::GetVidaAttribute()) : Vida;
}

float UKitFilo::VidaMaxima() const
{
	return Progresion ? Progresion->Valor(UAtributosJE::GetVidaMaxAttribute()) : VidaMax;
}

void UKitFilo::FijarVida(float Nueva)
{
	Vida = FMath::Clamp(Nueva, 0.f, VidaMaxima());
	if (Progresion)
	{
		Progresion->FijarBase(UAtributosJE::GetVidaAttribute(), Vida);
	}
}

AEnemigoJE* UKitFilo::ObjetivoDelAtaque() const
{
	ACharacter* C = Personaje();
	if (!C)
	{
		return nullptr;
	}
	const float YawCamara = C->GetController() ? C->GetController()->GetControlRotation().Yaw : C->GetActorRotation().Yaw;
	AEnemigoJE* Mejor = nullptr;
	float MejorPuntos = TNumericLimits<float>::Max();
	for (TActorIterator<AEnemigoJE> It(GetWorld()); It; ++It)
	{
		if (!It->EstaVivo())
		{
			continue;
		}
		const FVector Hacia = It->GetActorLocation() - C->GetActorLocation();
		const float Dist = Hacia.Size2D();
		const float Angulo = FMath::Abs(FMath::FindDeltaAngleDegrees(YawCamara, Hacia.Rotation().Yaw));
		// Delante de la camara hasta 4.2 m, o pegado a Filo (2.5 m) aunque este de lado o detras.
		if (!((Dist <= 420.f && Angulo <= 65.f) || Dist <= 250.f) || FMath::Abs(Hacia.Z) > 250.f)
		{
			continue;
		}
		const float Puntos = Dist + Angulo * 3.f;
		if (Puntos < MejorPuntos)
		{
			MejorPuntos = Puntos;
			Mejor = *It;
		}
	}
	return Mejor;
}

AEnemigoJE* UKitFilo::ObjetivoApuntado() const
{
	ACharacter* C = Personaje();
	APlayerController* PC = C ? Cast<APlayerController>(C->GetController()) : nullptr;
	if (!PC || !PC->PlayerCameraManager)
	{
		return nullptr;
	}
	const FVector Cam = PC->PlayerCameraManager->GetCameraLocation();
	const FVector Mira = PC->PlayerCameraManager->GetCameraRotation().Vector();
	AEnemigoJE* Mejor = nullptr;
	float MejorPuntos = -1.f;
	for (TActorIterator<AEnemigoJE> It(GetWorld()); It; ++It)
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
			FCollisionQueryParams Q(SCENE_QUERY_STAT(FiloVisibilidad),false,C);
			Q.AddIgnoredActor(*It);
			if (GetWorld()->LineTraceTestByChannel(C->GetActorLocation(),It->GetActorLocation()+FVector(0,0,80),ECC_Visibility,Q))
				continue;
			MejorPuntos = Puntos;
			Mejor = *It;
		}
	}
	return Mejor;
}

// Sin blanco, Q impulsa la cápsula en la dirección elegida. CharacterMovement
// resuelve muros y pendientes y entrega la velocidad residual al trote.
void UKitFilo::PasoLibre(ACharacter* C)
{
	auto* Mov=C->GetCharacterMovement();
	if (!Mov || !(Mov->IsMovingOnGround() || Mov->IsFalling())) return;
	FVector Dir=Movimiento ? Movimiento->DireccionPedida() : FVector::ZeroVector;
	if (Dir.IsNearlyZero()) Dir=FRotator(0,C->GetControlRotation().Yaw,0).Vector();
	if (Combate) Combate->Interrumpir();
	bGuardia=false;
	constexpr float Duracion=.2f;
	auto Paso=MakeShared<FRootMotionSource_MoveToDynamicForce>();
	Paso->InstanceName=TEXT("FiloPasoLibre");
	Paso->AccumulateMode=ERootMotionAccumulateMode::Override;
	Paso->Priority=650;
	Paso->Duration=Duracion;
	// Distancia acumulada en lugar de integrar velocidad por fotograma.
	Paso->StartLocation=C->GetActorLocation();
	Paso->InitialTargetLocation=Paso->TargetLocation=Paso->StartLocation+Dir*600.f;
	Paso->bRestrictSpeedToExpected=true;
	Paso->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	Paso->FinishVelocityParams.Mode=ERootMotionFinishVelocityMode::ClampVelocity;
	Paso->FinishVelocityParams.ClampVelocity=Movimiento && !Movimiento->DireccionPedida().IsNearlyZero() ? 600.f : 160.f;
	UCurveFloat* Pulso=NewObject<UCurveFloat>(this);
	for(int I=0;I<=16;++I)
	{
		const float U=I/16.f;
		Pulso->FloatCurve.AddKey(U,.2f*U+.8f*U*U*(3.f-2.f*U));
	}
	Paso->TimeMappingCurve=Pulso;
	ImpulsoLibre=Paso;
	Mov->ApplyRootMotionSource(Paso);
	if (Movimiento)
	{
		Movimiento->GirarHacia(Dir.Rotation().Yaw,.055f);
		Movimiento->BloquearGiro(Duracion);
	}
	if(C->HasAuthority() && Explorador.IsValid())
		Explorador->VerDesplazamiento(false,false,C->GetActorLocation(),C->GetActorLocation());
	// En la niebla no se le puede golpear, igual que Archer en su salto umbral.
	Invulnerable=FMath::Max(Invulnerable,.3f);
	bVentanaEsquiva=false;
	TocarAnim(AnimPaso,1.38f,.055f,.14f);
	AudioJE::Local(C,TEXT("Filo_Salida"),.6f);
	AEfectoNiebla::Crear(GetWorld(),C->GetActorLocation(),.78f,.38f,6);
	for(int I=1;I<=3;++I)
		Despues(I*.055f,[this](){
			if(auto* Ch=Personaje(); Ch && Muerto<=0.f)
				AEfectoNiebla::Crear(GetWorld(),Ch->GetActorLocation()-FVector(0,0,26),.42f,.25f,3);
		});
	SinUsarKatana=0.f;
	Ocupado=Duracion+.025f;
	CdPaso=Enfriamiento(EsperaPaso);
	Avisar(EtiquetasJE::Evento_UsarHabilidad);
}

void UKitFilo::CortePasoVisual(float Vel)
{
	const bool bConAnim = TocarAnim(AnimPaso, Vel, 0.02f, 0.25f);
	if (!bConAnim)
	{
		TocarSeccion(MontajeCombo, TEXT("Melee03"), 1.6f);
	}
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
}

void UKitFilo::PasoFantasma()
{
	ACharacter* C = Personaje();
	if (!C)
	{
		return;
	}
	if (CdPaso > 0.f)
	{
		Mensaje(JE_FORMATO("Paso fantasma en %.0fs", "Ghost Step in %.0fs", FMath::CeilToFloat(CdPaso)), FLinearColor(0.7f, 0.7f, 0.7f), 0.6f);
		return;
	}
	AEnemigoJE* M = ObjetivoApuntado();
	if (!M)
	{
		PasoLibre(C);
		return;
	}
	// Se deshace en niebla donde estaba, deja un rastro de humo y reaparece detras del monstruo
	// saliendo de otra nube, con un corte desde la cadera.
	const FVector Antes = C->GetActorLocation();
	const FVector ObjetivoBase = M->GetActorLocation();
	const FVector Hacia = (ObjetivoBase-Antes).GetSafeNormal2D();
	FVector Dir = Hacia.IsNearlyZero() ? C->GetActorForwardVector() : Hacia;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(FiloDestino),false,C);
	Q.AddIgnoredActor(M);
	const float Alto = C->GetSimpleCollisionHalfHeight();
	bool bLlego = false;
	// Si la salida cae en el vacío o dentro de una pared, probar ambos flancos.
	for (float Angulo : {0.f,45.f,-45.f,90.f,-90.f})
	{
		const FVector Lado = Dir.RotateAngleAxis(Angulo,FVector::UpVector);
		const FVector Centro = ObjetivoBase + Lado*170.f;
		FHitResult Suelo;
		if (!GetWorld()->LineTraceSingleByChannel(Suelo,Centro+FVector(0,0,50),Centro-FVector(0,0,85),ECC_Pawn,Q)
			|| !C->GetCharacterMovement()->IsWalkable(Suelo)) continue;
		const FVector Pos = Suelo.ImpactPoint + FVector(0,0,Alto+4.f);
		if (GetWorld()->LineTraceTestByChannel(ObjetivoBase+FVector(0,0,Alto),Pos,ECC_Pawn,Q)) continue;
		if (GetWorld()->OverlapBlockingTestByChannel(Pos,FQuat::Identity,ECC_Pawn,
			FCollisionShape::MakeCapsule(C->GetSimpleCollisionRadius(),Alto),Q)) continue;
		if (C->TeleportTo(Pos,(-Lado).Rotation()))
		{
			Dir = Lado;
			bLlego = true;
			break;
		}
	}
	if (!bLlego)
	{
		Mensaje(TEXT("Sin espacio para el paso"),FLinearColor(1.f,.75f,.34f),.7f);
		return;
	}
	const FVector Llegada = C->GetActorLocation();
	if(C->HasAuthority() && Explorador.IsValid())
		Explorador->VerDesplazamiento(false,true,Antes,Llegada);
	if (Combate) Combate->Interrumpir();
	bGuardia = false;
	AudioJE::Local(C,TEXT("Filo_Salida"),.65f);
	AEfectoNiebla::Crear(GetWorld(), Antes, 1.15f, 1.0f, 12);
	AEfectoNiebla::EstelaPaso(GetWorld(),Antes,Llegada);
	C->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	MirarHacia(M->GetActorLocation());
	AudioJE::Local(C,TEXT("Filo_Llegada"),.65f);
	AEfectoNiebla::Crear(GetWorld(), Llegada, 1.0f, 0.85f, 10);
	const float Vel = 1.32f;
	SinUsarKatana = 0.f;
	CortePasoVisual(Vel);
	TWeakObjectPtr<AEnemigoJE> Objetivo(M);
	Despues(4.f / 30.f / Vel, [this, Objetivo, Dir]()
	{
		ACharacter* Ch = Personaje();
		if (!Ch || !Objetivo.IsValid())
		{
			return;
		}
		AudioJE::Local(Ch,TEXT("Filo_Destello"),.65f);
		// Mismo camino que los cortes (dano, critico, pausa, sacudida, sonido y chispa); valores de antes.
		FImpactoJE Impacto;
		Impacto.PausaGolpe = 0.05f;
		Impacto.EscalaSacudida = 2.5f;
		Golpear(Objetivo.Get(), 30.f, Ch->GetActorLocation(), EtiquetasJE::Ataque_Habilidad, Impacto, true);
		Objetivo->Aturdir(2.f);
		// Una X de tajos sobre el monstruo.
		const FVector Sobre = Objetivo->GetActorLocation() + FVector(0.f, 0.f, 90.f) + Dir * 60.f;
		AEfectoTajo::Crear(GetWorld(), Sobre, FRotator(0.f, Dir.Rotation().Yaw + 180.f, 40.f), 130.f, ColorTajoClaro, 0.22f, false, 6.f);
		AEfectoTajo::Crear(GetWorld(), Sobre, FRotator(0.f, Dir.Rotation().Yaw + 180.f, -40.f), 130.f, ColorTajo, 0.26f, true, 6.f);
	});
	// Aparece pegado al rival: sin esto, el golpe que ya venía lo alcanzaba al llegar.
	Invulnerable = FMath::Max(Invulnerable, .3f);
	bVentanaEsquiva = false;
	CdPaso = Enfriamiento(EsperaPaso);
	Ocupado = 0.26f;
	Avisar(EtiquetasJE::Evento_UsarHabilidad);
	// El corte del paso abre el combo: el siguiente clic sale como segundo corte (y el tercero aturde).
	if (Combate)
	{
		Combate->ContinuarCombo(0);
	}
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
	if (bVisible && EstelasCirculo.IsEmpty())
	{
		if (UNiagaraSystem* Sistema = EfectosFab::Sistema(TEXT("Circulo")))
		{
			for (int32 i=0; i<2; ++i)
			{
				UNiagaraComponent* E = NewObject<UNiagaraComponent>(GetOwner());
				E->SetAutoActivate(false);
				E->SetAsset(Sistema);
				E->SetAbsolute(true,true,true);
				E->RegisterComponent();
				EstelasCirculo.Add(E);
			}
		}
	}
	if (!bVisible)
		for (UNiagaraComponent* E : EstelasCirculo) E->DeactivateImmediate();
	if (AroPiso)
	{
		AroPiso->SetVisibility(bVisible);
	}
}

void UKitFilo::EmpezarCirculo()
{
	ACharacter* C = Personaje();
	if (!C)
	{
		return;
	}
	if (CdCirculo > 0.f)
	{
		Mensaje(JE_FORMATO("Circulo de filos en %.0fs", "Circle of Blades in %.0fs", FMath::CeilToFloat(CdCirculo)), FLinearColor(0.7f, 0.7f, 0.7f), 0.6f);
		return;
	}
	if (Combate)
	{
		Combate->Interrumpir();
	}
	AudioJE::Local(C,TEXT("Filo_AbrirCorte"),.65f);
	TiempoCirculo = DuracionCirculo;
	Avisar(EtiquetasJE::Evento_UsarHabilidad);
	TicCirculo = 0.f;
	TiempoBurbuja = 0.f;
	FinBurbuja = 0.f;
	bGuardia = false;
	C->GetCharacterMovement()->StopMovementImmediately();
	C->GetCharacterMovement()->DisableMovement();
		RumboCortes = FMath::DegreesToRadians(C->GetActorRotation().Yaw);
	CentroCirculo = C->GetActorLocation() - FVector(0.f, 0.f, C->GetDefaultHalfHeight() - 3.f);
	MostrarBurbuja(true);
	ActualizarBurbuja(0.f);
	if (FParse::Param(FCommandLine::Get(), TEXT("FotosFab")))
	{
		UE_LOG(LogTemp, Display, TEXT("FAB_R estelas=%d"), EstelasCirculo.Num());
		for(int32 j=0;j<35;++j)
			Despues(.045f+.10f*j,[this,j](){ Foto(FString::Printf(TEXT("R_Filo_%02d"),j)); });
	}
	Mensaje(TEXT("Circulo de filos"), FLinearColor(1.f, 0.55f, 0.45f), 1.f);
}

void UKitFilo::ActualizarBurbuja(float Dt, bool bVisualRed)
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
	// Dos pulsos de daño por gesto. Los clips visuales no modifican la lógica de impacto.
	constexpr float Periodo=.5f;
	const int32 Corte=FMath::FloorToInt(TiempoBurbuja/Periodo);
	const bool Nuevo=Dt==0.f || Corte!=FMath::FloorToInt((TiempoBurbuja-Dt)/Periodo);
	const float Fase=FMath::Frac(TiempoBurbuja/Periodo);
	if (!bTerminando && Nuevo && (bVisualRed ? DuracionCirculo-TiempoBurbuja : TiempoCirculo)>.12f && !AnimCortes.IsEmpty())
	{
		UAnimSequence* Clip=AnimCortes[Corte%AnimCortes.Num()];
		if(Clip) TocarAnim(Clip,Clip->GetPlayLength()/(Periodo+.06f),.072f,.11f);
		else TocarAnim(AnimCirculoCarga,1.f,.08f,.1f);
	}
	// Si falta el paquete opcional de Niagara, usar el mismo corte de la katana.
	if(EstelasCirculo.IsEmpty())
	{
		const int32 Pulso=FMath::FloorToInt(TiempoBurbuja*4.f);
		const bool Tajo=Dt==0.f || Pulso!=FMath::FloorToInt((TiempoBurbuja-Dt)*4.f);
		const bool Cierre=bTerminando && Fuera*.35f<=Dt+.0001f;
		if(Cierre || (!bTerminando && Tajo && TiempoBurbuja<DuracionCirculo-.04f))
		{
			const float Giro=FMath::RadiansToDegrees(RumboCortes)+Pulso*105.f;
			const FVector Centro=CentroCirculo+FVector(0,0,Cierre ? 72 : 94);
			AEfectoTajo::Crear(GetWorld(),Centro,FRotator(0,Giro,Cierre ? 6 : (Pulso%2 ? -17 : 17)),
				RadioCirculo*(Cierre ? .97f : .55f),ColorTajo,Cierre ? .54f : .62f,Pulso%2!=0,5.f);
			if(Cierre) AEfectoTajo::Crear(GetWorld(),Centro,FRotator(0,Giro+180,-6),
				RadioCirculo*.94f,ColorTajoClaro,.54f,false,4.f);
		}
	}
	if(EstelasCirculo.Num()==2)
	{
		// Primera cinta en el filo real, con el mismo eje que la estela del combo.
		UNiagaraComponent* Hoja=EstelasCirculo[0];
		FVector Base,Punta;
		if(Equipo && Equipo->LineaHoja(Base,Punta))
		{
			Hoja->SetWorldLocationAndRotation(FMath::Lerp(Base,Punta,.65),FRotationMatrix::MakeFromZ(Punta-Base).Rotator());
			if((!bTerminando && Nuevo) || (bTerminando && Fuera*0.35f<=Dt+.0001f)) Hoja->Activate(true);
		}
		else if(Hoja->IsActive()) Hoja->DeactivateImmediate();

		// La onda se abre a los lados y baja al pasar por detras del espadachin.
		UNiagaraComponent* Onda=EstelasCirculo[1];
		const float Avance=bTerminando ? Fuera : Fase;
		const float A=RumboCortes+PI*.5f-2.f*PI*(Avance-.052f*FMath::Sin(2.f*PI*Avance));
		const float Lado=FMath::Sin(A-RumboCortes);
		const float Frente=FMath::Cos(A-RumboCortes);
		const float Alcance=bTerminando ? FMath::Lerp(142.f,RadioCirculo*.89f,SalidaSuave(Fuera))
			: 169.f+57.f*FMath::Sin(PI*Fase)+22.f*FMath::Sin(2*A+TiempoBurbuja);
		const float Altura=79.f+39.f*Frente+Lado*(Corte%2 ? 41.f : -41.f)+Fuera*95.f;
		const FVector Radial(FMath::Cos(A),FMath::Sin(A),0);
		const FVector Direccion=Radial+FVector(0,0,.31f*Lado+.15f*Frente);
		Onda->SetWorldLocationAndRotation(CentroCirculo+Radial*Alcance+FVector(0,0,Altura),FRotationMatrix::MakeFromZ(Direccion).Rotator());
		const bool Pulso=FMath::FloorToInt(TiempoBurbuja*4.f)!=FMath::FloorToInt((TiempoBurbuja-Dt)*4.f);
		if((!bTerminando && (Dt==0.f || Pulso)) || (bTerminando && Fuera*.35f<=Dt+.0001f)) Onda->Activate(true);
	}
	if (AroPiso)
	{
		AroPiso->SetWorldLocation(CentroCirculo + FVector(0.f, 0.f, 2.f));
		const float Diametro=2.24f*RadioCirculo/100.f*(.42f+.58f*Crece);
		AroPiso->SetWorldScale3D(FVector(Diametro,Diametro,1.f));
		if (MatAro) MatAro->SetScalarParameterValue(TEXT("Fuerza"),.19f*Luz);
	}
}

// El aro se dibuja al ras del suelo. Comprobar desde el torso evita que
// un escalón bajo corte el tajo. El centro horizontal sigue siendo el del aro.
static bool AlcanzadoPorCirculoJE(ACharacter* Autor, AEnemigoJE* Rival, const FVector& Centro, float Radio)
{
	if (!Autor || !Rival->EstaVivo() || FVector::Dist2D(Rival->GetActorLocation(), Centro) >= Radio)
		return false;

	FVector A, B;
	float R;
	if (!Rival->CuerpoGolpeJE(A, B, R)) return false;
	const FVector Origen(Centro.X, Centro.Y, Autor->GetActorLocation().Z);
	const FVector Punto = FMath::ClosestPointOnSegment(Origen, A, B);
	if (FVector::Dist(Origen, Punto) >= Radio + R) return false;

	FCollisionQueryParams Q(SCENE_QUERY_STAT(CirculoFilo), false, Autor);
	Q.AddIgnoredActor(Rival);
	return !Autor->GetWorld()->LineTraceTestByChannel(Origen, Punto, ECC_Visibility, Q);
}

void UKitFilo::ActualizarCirculo(float Dt)
{
	TiempoCirculo -= Dt;
	TicCirculo -= Dt;
	const FVector Centro = CentroCirculo;

	ActualizarBurbuja(Dt);

	// Cada 0.25 s, todo lo que este dentro recibe un tajo.
	if (TicCirculo <= 0.f)
	{
		AudioJE::Local(Personaje(),TEXT("Filo_Barrido"),.65f);
		TicCirculo = 0.25f;
		for (TActorIterator<AEnemigoJE> It(GetWorld()); It; ++It)
		{
			if (AlcanzadoPorCirculoJE(Personaje(), *It, Centro, RadioCirculo))
			{
				// Tic del circulo: mismo camino de dano, sin pausa ni sacudida (son muchos y seguidos).
				Golpear(*It, 10.f, Centro, EtiquetasJE::Ataque_Habilidad, FImpactoJE(), false);
				// Sin aturdir en cada tic (lo dejaba trabado todo el circulo): cada tajo solo le da el tiron corto
				// de cualquier golpe. El golpe final sigue aturdiendo.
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
	CdCirculo = Enfriamiento(EsperaCirculo);
	AudioJE::Local(C,TEXT("Filo_Cierre"),.65f);
	FinBurbuja = 0.35f;
	if (!C)
	{
		return;
	}
	C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	// Las estelas se expanden durante el remate.
	const float Vel = 1.1f;
	if (!TocarAnim(AnimCirculoFinal, Vel, 0.05f, 0.25f))
	{
		TocarSeccion(MontajeCargado, TEXT("Attack"), 1.2f);
	}
	const FVector Centro = C->GetActorLocation();
	// Golpe fuerte a todo lo que quedo adentro, justo cuando sube la espada.
	Despues(7.f / 30.f / Vel, [this, Centro]()
	{
		for (TActorIterator<AEnemigoJE> It(GetWorld()); It; ++It)
		{
			if (AlcanzadoPorCirculoJE(Personaje(), *It, Centro, RadioCirculo))
			{
				Golpear(*It, 30.f, Centro, EtiquetasJE::Ataque_Habilidad, FImpactoJE(), false);
				It->Aturdir(0.8f);
			}
		}
		if (Combate)
		{
			Combate->Sacudir(5.f, 0.22f);
			Vibrar(.8f,.5f,.22f);
		}
	});
	Ocupado = 0.6f;
}

float UKitFilo::ProgresoFoco() const
{
	if (bGuardia && VentanaParry > 0.f)
		return FMath::Max(0.f,1.f-(Reloj-InicioGuardia)/VentanaParry);
	return Combate && Combate->Cargando() ? Combate->Carga() : 0.f;
}

bool UKitFilo::EsperandoSalida() const
{
	const auto* E=Explorador.Get();
	return E && E->EnRampaInicial;
}

void UKitFilo::RecibirVeneno(float Dano)
{
	// Una dosis no causa retroceso ni abre otra ventana de parry.
	if(Equipo && Equipo->Lleva(UComponenteEquipoJE::CorazaNahra)) Dano*=.4f;
	#if JE_PANEL_PRUEBAS
	if(InmortalLab) return;
#endif
	if(EnGracia() || Invulnerable>0 || TiempoCirculo>0 || Dano<=0) return;
	const float Defensa=Progresion ? Progresion->Valor(UAtributosJE::GetDefensaAttribute()) : 0.f;
	const float Antes=VidaActual();
	FijarVida(Antes-UAtributosJE::ReducirPorDefensa(Dano,Defensa));
	const float Perdida=Antes-VidaActual();
	if(Perdida<=0) return;
	SinDano=0;
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaSima")))
		UE_LOG(LogTemp,Display,TEXT("SIMA veneno vida=%.1f"),VidaActual());
	if(VidaActual()<=0) Morir();
	else if(auto* C=Personaje(); C && Explorador.IsValid() && C->HasAuthority() && !C->IsLocallyControlled())
		Explorador->AvisarVeneno(Perdida);
	else MostrarVeneno(Perdida);
}

void UKitFilo::MostrarVeneno(float Perdida)
{
	Destello=FMath::Max(Destello,.36f);
	UltimaDosis=Perdida;
	PulsoVeneno=.95f;
}

void UKitFilo::MarcarHerida(float Rumbo)
{
	// Guardar el rumbo del golpe, nunca seguir al enemigo tras el impacto.
	YawHerida=Rumbo;
	FinRumboHerida=Reloj+.72f;
}

void UKitFilo::Vibrar(float Grave, float Agudo, float Segundos)
{
	auto* C=Personaje();
	auto* PC=C && C->IsLocallyControlled() ? Cast<APlayerController>(C->GetController()) : nullptr;
	const float F=FOpcionesJE::Get().Vibracion;
	if(!PC || F<=0.f || Segundos<=0.f) return;
	static const bool Prueba=FCString::Stristr(FCommandLine::Get(),TEXT("-Prueba")) || FParse::Param(FCommandLine::Get(),TEXT("RedQA"));
	if(Prueba) UE_LOG(LogTemp,Display,TEXT("FEEDBACK vibracion=%.2f/%.2f %.2fs"),Grave*F,Agudo*F,Segundos);
	// Con teclado y ratón, un mando conectado sobre la mesa no debe temblar.
	if(const auto* Disp=UInputDeviceSubsystem::Get())
		if(Disp->GetMostRecentlyUsedHardwareDevice(PC->GetPlatformUserId()).PrimaryDeviceType!=EHardwareDevicePrimaryType::Gamepad) return;
	if(Grave>0.f) PC->PlayDynamicForceFeedback(FMath::Min(1.f,Grave*F),Segundos,true,false,true,false);
	if(Agudo>0.f) PC->PlayDynamicForceFeedback(FMath::Min(1.f,Agudo*F),Segundos*.8f,false,true,false,true);
}

void UKitFilo::SentirGolpe(uint8 Marca, float Hecho)
{
	auto* C=Personaje();
	if(!C || !C->IsLocallyControlled()) return;
	using namespace MarcaGolpe;
	// Varios enemigos en un mismo barrido son un solo golpe en la mano.
	const bool Fuerte=(Marca&(Pesado|Mata|Critico))!=0;
	if(Reloj<HastaVibrar && !(Fuerte && !bVibroFuerte)) return;
	HastaVibrar=Reloj+.07f;
	bVibroFuerte=Fuerte;
	float Grave=(Marca&Pesado) ? .62f : .16f, Agudo=(Marca&Coraza) ? .62f : .42f, T=(Marca&Pesado) ? .15f : .075f;
	if(Marca&Critico){ Grave+=.18f; Agudo+=.2f; T+=.03f; }
	if(Marca&Mata){ Grave+=.26f; T+=.06f; }
	Vibrar(Grave,Agudo,T);
	// En el anfitrión y en solitario la sacudida ya la pone el componente de combate.
	if(!C->HasAuthority() && Combate && !EsArcher()) Combate->Sacudir((Marca&Pesado) ? 3.6f : 1.6f,(Marca&Pesado) ? .16f : .12f);
}

void UKitFilo::ChispasGuardia(FVector Choque)
{
	AChispasJE::Crear(GetWorld(),Choque,Personaje()->GetActorForwardVector()*-.35f+FVector::UpVector,FLinearColor(5.f,3.f,1.f),18,1.6f);
	Vibrar(.28f,.75f,.11f);
	const float YawC = Personaje()->GetActorRotation().Yaw;
	AEfectoTajo::Crear(GetWorld(), Choque, FRotator(FMath::FRandRange(-20.f, 20.f), YawC + 180.f, 60.f), 55.f, ColorDorado, 0.18f, false, 9.f);
	AEfectoTajo::Crear(GetWorld(), Choque, FRotator(FMath::FRandRange(-20.f, 20.f), YawC + 180.f, -60.f), 55.f, ColorTajoClaro, 0.2f, true, 7.f);
	AEfectoNiebla::Crear(GetWorld(), Choque, 0.35f, 0.45f, 5);
}

void UKitFilo::CorteRespuesta(FVector Sobre,float Rumbo)
{
	// Desvio: entra en la intercepcion (cuadro 3), se congela un instante con el choque y cede hasta la guardia alta.
	UAnimInstance* Anim = Personaje() && Personaje()->GetMesh() ? Personaje()->GetMesh()->GetAnimInstance() : nullptr;
	if (UAnimMontage* Desvio = Anim && AnimDesvio ? Anim->PlaySlotAnimationAsDynamicMontage(AnimDesvio, TEXT("DefaultSlot"), .02f, .16f, 1.f, 1, -1.f, 2.f/30.f) : nullptr)
	{
		Anim->Montage_SetPlayRate(Desvio, .05f);
		Despues(.06f, [Quien=TWeakObjectPtr<UAnimInstance>(Anim), Cual=TWeakObjectPtr<UAnimMontage>(Desvio)]()
		{
			if (Quien.IsValid() && Cual.IsValid()) Quien->Montage_SetPlayRate(Cual.Get(), 1.f);
		});
	}
	else if (!(AnimCortes.IsValidIndex(1) && TocarAnim(AnimCortes[1], 1.6f, 0.03f, 0.22f)))
	{
		TocarSeccion(MontajeCombo, TEXT("Melee02"), 1.8f);
	}
	Despues(0.06f, [this]() { TajoDelCombo(1); });
	AEfectoTajo::Crear(GetWorld(), Sobre, FRotator(0.f, Rumbo + 180.f, 35.f), 120.f, ColorDorado, 0.3f, false, 8.f);
	AEfectoTajo::Crear(GetWorld(), Sobre, FRotator(0.f, Rumbo + 180.f, -35.f), 120.f, ColorDorado, 0.34f, true, 8.f);
}

void UKitFilo::RecibirGolpe(AEnemigoJE* Monstruo, float Dano, bool bImparable, TOptional<FVector> Epicentro)
{
	ACharacter* C = Personaje();
	if (!C || (!Monstruo && !bImparable)
#if JE_PANEL_PRUEBAS
		|| InmortalLab
#endif
		|| EnGracia())
	{
		return;
	}
	SinUsarKatana = 0.f;
	FVector Hacia = Monstruo ? Monstruo->GetActorLocation() - C->GetActorLocation() : C->GetActorForwardVector();
	if(Epicentro.IsSet())
	{
		Hacia=Epicentro.GetValue()-C->GetActorLocation();
		// Justo encima de la mina solo hay impulso vertical.
		if(Hacia.SizeSquared2D()<1.) Hacia=FVector::ZeroVector;
	}
	Hacia.Z = 0.f;
	const bool bDeFrente = FVector::DotProduct(Hacia.GetSafeNormal(), C->GetActorForwardVector()) > 0.f;

	if (Muerto > 0.f || TiempoCirculo > 0.f)
	{
		return; // en el circulo nadie llega a pegarte bien
	}
	if (Invulnerable > 0.f)
	{
		if (bVentanaEsquiva && !bPremioEsquiva && Invulnerable >= (!EsFilo() ? .29f : .17f))
		{
			bPremioEsquiva = true;
			CdEsquivar = FMath::Max(Ocupado,CdEsquivar-.15f);
			Mensaje(TEXT("Esquiva perfecta"),FLinearColor(.26f,1.f,.87f),.65f);
		}
		return;
	}
	if (!bImparable && FEstadoBrasa::Cubre(this,Monstruo,Dano)) return;
	if (bGuardia && bDeFrente && !bImparable)
	{
		// El golpe cae en la hoja: chispas doradas y un poco de humo donde choca.
		const FVector Choque = PuntoDeGuardia();
		ChispasGuardia(Choque);
		const bool Perfecta=Reloj-InicioGuardia<=VentanaParry;
		if(!bArcher && C->HasAuthority() && Explorador.IsValid())
			Explorador->VerBloqueo(Perfecta,Monstruo->GetActorLocation());
		if (Perfecta)
		{
			// Parry: desvias el golpe y contraatacas (y sueltas la guardia).
			bGuardia = false;
			Ocupado = .06f + 5.f/30.f;   // desde el cuadro 8 ya se puede cortar, desviar o esquivar
			Monstruo->Aturdir(2.5f);
			Golpear(Monstruo, 40.f, C->GetActorLocation(), EtiquetasJE::Ataque_Contraataque, FImpactoJE(), false);
			Avisar(EtiquetasJE::Evento_Parry);
			MirarHacia(Monstruo->GetActorLocation());
			GolpeCombo = 1;
			CorteRespuesta(Monstruo->GetActorLocation()+FVector(0,0,100),Hacia.Rotation().Yaw);
			Mensaje(TEXT("PARRY!"), FLinearColor(1.f, 0.8f, 0.3f), 1.f);
			Vibrar(.85f,.9f,.2f);
			if (Combate)
			{
				Combate->Interrumpir();
				Combate->PausaGolpe(Monstruo, 0.06f);
				Combate->Sacudir(4.f, 0.18f);
				if (Combate->Arma)
				{
					if (bArcher) AudioJE::Mundo(this,TEXT("Archer_Parry"),Choque);
					else Combate->Sonar(Combate->Arma->Sonidos.Parry, Choque);
				}
			}
		}
		else
		{
			C->LaunchCharacter(-Hacia.GetSafeNormal() * 380.f, true, false);
			Mensaje(TEXT("Bloqueado"), FLinearColor(0.5f, 0.9f, 1.f), 0.7f);
			if (Combate)
			{
				Combate->Sacudir(1.5f);
				if (Combate->Arma)
				{
					if (bArcher) AudioJE::Mundo(this,TEXT("Archer_Espejo"),Choque);
					else Combate->Sonar(Combate->Arma->Sonidos.Bloqueo, Choque);
				}
			}
		}
		return;
	}

	// La defensa (atributo) reduce el golpe; sin reliquias es 0 y el dano es el de siempre.
	const float Defensa = Progresion ? Progresion->Valor(UAtributosJE::GetDefensaAttribute()) : 0.f;
	static TAutoConsoleVariable<float> Proteccion(TEXT("je.Proteccion"),.4f,TEXT("Segundos de proteccion tras recibir dano"));
	if(EscudoBrasa>0.f)
	{
		// Escudo del Desafio de Brasa: absorbe antes que la vida.
		const float Para=Reloj<FinEscudoBrasa ? FMath::Min(EscudoBrasa,Dano) : 0.f;
		EscudoBrasa=Reloj<FinEscudoBrasa ? EscudoBrasa-Para : 0.f;
		Dano-=Para;
		if(Para>0.f && Dano<=0.f)
		{
			ChispasGuardia(C->GetActorLocation()+FVector(0,0,30));
			Invulnerable=FMath::Max(Invulnerable,.2f);
			return;
		}
	}
	bVentanaEsquiva=false;
	Invulnerable = FMath::Max(0.f, Proteccion.GetValueOnGameThread());
	const float AnteriorVida = VidaActual();
	FijarVida(VidaActual() - UAtributosJE::ReducirPorDefensa(Dano, Defensa));
	if (VidaActual()>0)
	{
		AudioJE::Local(C,TEXT("Jugador_Herida"));
		const bool Umbral=AnteriorVida>VidaMaxima()*.25f && VidaActual()<=VidaMaxima()*.25f;
		if(Umbral) AudioJE::Local(C,TEXT("Jugador_Pulso"));
		if((Monstruo || Epicentro.IsSet()) && VidaActual()<AnteriorVida)
		{
			const bool ConRumbo=!Hacia.IsNearlyZero();
			if(ConRumbo) MarcarHerida(Hacia.Rotation().Yaw);
			if(Explorador.IsValid() && C->HasAuthority() && !C->IsLocallyControlled())
				Explorador->AvisarHerida(YawHerida,Umbral,ConRumbo);
		}
	}
	if(bPasajero)
		if(auto* Carro=Cast<ACarretillaJE>(C->GetAttachParentActor())) Carro->Bajar(VidaActual()<=0);
	if(bBrasa && EstadoBrasa) EstadoBrasa->Ganar((AnteriorVida-VidaActual())*BrasaJE::PorDano);
	++GolpesRecibidos;
	SinDano = 0.f;
	Destello = 1.f;
	{
		const float Peso=FMath::Clamp((AnteriorVida-VidaActual())/FMath::Max(1.f,VidaMaxima()*.3f),.25f,1.f);
		Vibrar(.4f+.6f*Peso,.3f+.4f*Peso,.14f+.16f*Peso);
	}
	ASangreJE::Crear(C, C->GetActorLocation() + FVector(0.f, 0.f, 25.f), -Hacia, VidaActual() <= 0.f ? 2.5f : 0.9f, FLinearColor(0.32f, 0.004f, 0.006f));
	Avisar(EtiquetasJE::Evento_RecibirDano);
	if (VidaActual() <= 0.f)
	{
		if(!Hacia.IsNearlyZero()) YawHerida=Hacia.Rotation().Yaw;
		Morir();
		return;
	}
	// Sin una salida transitable, mantener la sujecion sin guardar un impulso para el desmontaje.
	if(bPasajero) return;
	// Empujon segun el golpe: uno flojo apenas lo mueve, uno fuerte (o imparable) lo tira como antes (700).
	const float Empujon = (bBrasa && EstadoBrasa ? EstadoBrasa->Peso() : 1.f) * (!Monstruo ? 100.f : bImparable ? 700.f : FMath::GetMappedRangeValueClamped(FVector2D(10.f, 40.f), FVector2D(380.f, 700.f), Dano));
	// Un golpe normal en el piso retrocede 40 cm con la raiz de la animacion. Los imparables y los del aire lanzan. Al
	// jugador remoto lo sigue moviendo el servidor con el empujon: su PC recibe solo la animacion (AvisarHerida).
	const bool bPlantado = EsFilo() && AMHerida && !bImparable && C->IsLocallyControlled() && C->GetCharacterMovement()->IsMovingOnGround();
	if (!bPlantado && Empujon > 0.f)
		C->LaunchCharacter(-Hacia.GetSafeNormal() * Empujon + FVector(0.f, 0.f, Empujon * 0.28f), true, true);
	if (FParse::Param(FCommandLine::Get(), TEXT("PruebaCombate")))
	{
		UE_LOG(LogTemp, Display, TEXT("FILO_GOLPEADO dano=%.1f empujon=%.0f imparable=%d"), Dano, Empujon, bImparable ? 1 : 0);
	}
	// Reaccion al golpe: el torso se sacude (si va corriendo, las piernas siguen). Corta el ataque en curso.
	if (Combate)
	{
		Combate->Interrumpir();
		Combate->Sacudir(3.f, 0.16f);
	}
	if (DolerBrasa()) {}
	else if (!EsFilo() || !AMHerida) TocarMontaje(AMGolpe, 1.f);
	else
	{
		Herirse(Hacia, bPlantado);
		if (bPlantado) Ocupado = FMath::Max(Ocupado, 8.f/30.f);   // media animacion
	}
}

FName UKitFilo::SeccionRumbo(float Frente, float Rumbo)
{
	const int32 Cuarto = FMath::RoundToInt(FMath::FindDeltaAngleDegrees(Frente, Rumbo) / 90.f);
	return Cuarto == 0 ? TEXT("Frente") : Cuarto == 1 ? TEXT("Der") : Cuarto == -1 ? TEXT("Izq") : TEXT("Atras");
}

void UKitFilo::Herirse(const FVector& Hacia, bool bConRaiz)
{
	ACharacter* C = Personaje();
	if (!C || !AMHerida) return;
	TocarMontaje(AMHerida, 1.f, SeccionRumbo(C->GetActorRotation().Yaw, Hacia.Rotation().Yaw));
	if (!bConRaiz)
		if (UAnimInstance* Anim = C->GetMesh()->GetAnimInstance()) Anim->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
}

void UKitFilo::SoltarReaccion()
{
	ACharacter* C = Personaje();
	UAnimInstance* Anim = C && C->GetMesh() ? C->GetMesh()->GetAnimInstance() : nullptr;
	UAnimMontage* M = Anim ? Anim->GetCurrentActiveMontage() : nullptr;
	if (!M || (M != AMDash && M != AMHerida) || C->GetCharacterMovement()->GetCurrentAcceleration().IsNearlyZero()) return;
	const float T = M->GetSectionTimeLeftFromPos(Anim->Montage_GetPosition(M));
	// Dash: los dos pies ya apoyaron (cuadro 12 de 20). Herida: recupera el peso (cuadro 10 de 18).
	if (T <= 8.f/30.f) Anim->Montage_Stop(.16f, M);
}

FText UKitFilo::DestinoMuerte() const
{
	switch (ZonaMuerte)
	{
	case EZona::Sala: return IdiomaJE::Texto(TEXT("Reapareces en entrenamiento con tus objetos y tu Shift"));
	case EZona::Veta: return IdiomaJE::Texto(APlanetaSaldo::De(GetOwner()) ? TEXT("Reapareces en la rampa del estacionamiento") : TEXT("Reapareces en la rampa de la Mina Tragahombres"));
	case EZona::Nave: return IdiomaJE::Texto(TEXT("Reapareces en la nave"));
	default: return IdiomaJE::Texto(TEXT("Reapareces en la tienda"));
	}
}

void UKitFilo::Morir()
{
	ACharacter* C = Personaje();
	if (!C)
	{
		return;
	}
	AudioJE::Local(C,TEXT("Jugador_Morir"),.65f);
	Vibrar(1.f,.55f,.55f);
	Muerto = DuracionMuerte;
	ZonaMuerte = Zona ? Zona() : EZona::Tienda;
	for(TActorIterator<APlanetaMinas> Mina(GetWorld());Mina;++Mina) Mina->PerderLlaves();
	PulsoVeneno = MensajeRestante = Destello = TiempoCirculo = FinBurbuja = Ocupado = CargaArco = 0.f;
	TerminarCenit(false);
	Tensando = false;
		if(CuerdaArco.IsValid()) CuerdaArco->FadeOut(.032f,0.f);
	AccionGuardada = EAccionGuardadaFilo::Nada;
	if (!bPrueba) Pendientes.Reset();
	Heridas.Reset();
	BlancoAturdido.Reset();
	FinConfirmacionAturde=FinConfirmacionEspalda=FinConfirmacionRayo=FinRumboHerida=0;
	MostrarBurbuja(false);
	VolarSaetas(0.f);
	for (TActorIterator<AEnemigoJE> It(GetWorld()); It; ++It)
	{
		It->CancelarProyectil();
		if (It->ApuntaA(C)) It->Aturdir(DuracionMuerte);
	}
	TextoMuerte.Reset();
	if (Partida)
	{
		const FString Perdido = Partida->Resumen();
		TextoMuerte = JE_FORMATO("Bajas de la partida: %d\n%s", "Run kills: %d\n%s", Partida->Bajas(),
			Perdido.IsEmpty() ? TEXT("No llevabas objetos") : *((ZonaMuerte==EZona::Sala ? TEXT("Conservas: ") : TEXT("Perdiste: ")) + Perdido));
	}
	EsquivaHasta = -1.f;
	AccionGuardada = EAccionGuardadaFilo::Nada;
	if (Combate)
	{
		Combate->Interrumpir();
	}
	bGuardia = false;
	VentanaCombo = 0.f;
	if (Movimiento)
	{
		Movimiento->CortarSprint();
		Movimiento->FactorVelocidad = 0.f;
	}
	C->GetCharacterMovement()->StopMovementImmediately();
	TocarMontaje(AMMuerte, 1.f);
}

bool UKitFilo::TocarMontaje(UAnimMontage* Montaje, float Velocidad, FName Seccion)
{
	ACharacter* C = Personaje();
	UAnimInstance* Anim = C && C->GetMesh() ? C->GetMesh()->GetAnimInstance() : nullptr;
	if (!Anim || !Montaje)
	{
		return false;
	}
	Anim->SetRootMotionMode(ERootMotionMode::RootMotionFromMontagesOnly);
	if (Anim->Montage_Play(Montaje, Velocidad) <= 0.f)
	{
		return false;
	}
	if (!Seccion.IsNone())
	{
		Anim->Montage_JumpToSection(Seccion, Montaje);
	}
	return true;
}

void UKitFilo::AtaqueFuerte()
{
	if (Ocupado > 0.f || !Combate)
	{
		return;
	}
	ACharacter* C = Personaje();
	if (C && C->GetCharacterMovement() && C->GetCharacterMovement()->IsFalling())
	{
		// En el aire la F es la picada.
		Picada();
		return;
	}
	Combate->PedirPesado();
}

void UKitFilo::Picada()
{
	if (Ocupado > 0.f || !Combate)
	{
		return;
	}
	if (CdPicada > 0.f)
	{
		Mensaje(JE_FORMATO("Picada en %.0fs", "Plunge in %.0fs", FMath::CeilToFloat(CdPicada)), FLinearColor(0.7f, 0.7f, 0.7f), 0.6f);
		return;
	}
	if (Combate->PedirPicada())
	{
		AudioJE::Local(Personaje(),TEXT("Filo_Picada"),.65f);
		CdPicada = Enfriamiento(EsperaPicada);
	}
}

void UKitFilo::PedirEsquiva()
{
	constexpr float Anticipo = .18f;
	if (CdEsquivar > Anticipo || !AMEsquivar) return;
	EsquivaHasta = Reloj + Anticipo;
	DireccionEsquiva = Movimiento ? Movimiento->DireccionPedida() : FVector::ZeroVector;
	AccionGuardada = EAccionGuardadaFilo::Nada;
}

void UKitFilo::Esquivar()
{
	ACharacter* C = Personaje();
	if (!C || CdEsquivar > 0.f || !AMEsquivar || C->GetCharacterMovement()->IsFalling())
	{
		return;
	}
	// Hacia donde apunta el control; sin control, hacia adelante.
	FVector Dir = Reloj <= EsquivaHasta ? DireccionEsquiva : (Movimiento ? Movimiento->DireccionPedida() : FVector::ZeroVector);
	if (Dir.IsNearlyZero())
	{
		Dir = C->GetActorForwardVector();
	}
	if(bVado && Vado)
	{
		bGuardia=false;
		if(Combate) Combate->Interrumpir();
		Vado->Deshacerse(Dir);
		return;
	}
	if(bGiro && EstadoGiro)
	{
		bGuardia=false;
		if(Combate) Combate->Interrumpir();
		if(!EstadoGiro->Ocupa()) EstadoGiro->Quebrar(Dir);
		return;
	}
	if(bBrasa && EstadoBrasa)
	{
		if(Combate) Combate->Interrumpir();
		EstadoBrasa->Embestir();
		return;
	}
	// Filo sale en la direccion pedida sin dar la espalda: elige la animacion mas cercana y gira solo lo que falta.
	const bool bDash = EsFilo() && AMDash;
	if (bDash) SinUsarKatana = 0.f;   // las cuatro poses llevan la katana en la mano
	const FName Rumbo = bDash ? SeccionRumbo(C->GetActorRotation().Yaw, Dir.Rotation().Yaw) : NAME_None;
	const float Cuarto = Rumbo == TEXT("Der") ? 90.f : Rumbo == TEXT("Izq") ? -90.f : Rumbo == TEXT("Atras") ? 180.f : 0.f;
	C->SetActorRotation(FRotator(0.f, Dir.Rotation().Yaw - Cuarto, 0.f));
	if (Movimiento)
	{
		Movimiento->CortarSprint();
		Movimiento->BloquearGiro(bDash ? .4f : .5f);
	}
	if (bGuardia)
	{
		bGuardia = false;
	}
	if (Combate)
	{
		Combate->Interrumpir();
	}
	if(!bArcher && C->HasAuthority() && Explorador.IsValid())
		Explorador->VerDesplazamiento(true,false,C->GetActorLocation(),C->GetActorLocation()+Dir.GetSafeNormal2D()*250.);
	if (bDash) TocarMontaje(AMDash, 1.f, Rumbo);
	else TocarMontaje(AMEsquivar, 1.2f);
	AudioJE::Local(C,TEXT("Jugador_Esquiva"),.58f);
	if(bArcher)
	{
		AudioJE::Local(C,TEXT("Eclipse_Seda"),.45f);
		Orla(C->GetActorLocation()-FVector(0,0,66),FVector::UpVector,98,.25f);
	}
	Invulnerable = bDash ? .3f : .42f;   // dash: hasta el cuadro 9
	bVentanaEsquiva = true;
	bPremioEsquiva = false;
	CdEsquivar = EsperaEsquivar;
	Avisar(EtiquetasJE::Evento_Esquivar);
	Ocupado = bDash ? .3f : .4f;   // desde el cuadro 10 sale el ataque en carrera
	VentanaCombo = 0.f;
	AEfectoNiebla::Crear(GetWorld(), C->GetActorLocation() - FVector(0.f, 0.f, 75.f), 0.5f, 0.5f, 6);
}

void UKitFilo::PrepararPrueba()
{
	bPrueba = true;
	RelojPrueba = 0.f;
	ACharacter* C = Personaje();
	UE_LOG(LogTemp, Display, TEXT("PRUEBA_INICIO"));
	// Piso de prueba grande y plano, lejos del nivel (sin paredes que frenen al personaje).
	if (C)
	{
		const FVector Centro(0.f, 0.f, -20000.f);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AStaticMeshActor* Piso = GetWorld()->SpawnActor<AStaticMeshActor>(Centro, FRotator::ZeroRotator, Params))
		{
			Piso->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Piso->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			Piso->SetActorScale3D(FVector(400.f, 400.f, 1.f));
		}
		PisoPruebaZ = Centro.Z + 50.f;
		C->TeleportTo(Centro + FVector(0.f, 0.f, 50.f + C->GetSimpleCollisionHalfHeight() + 5.f), FRotator::ZeroRotator);
		if (APlayerController* PC = Cast<APlayerController>(C->GetController()))
		{
			PC->SetControlRotation(FRotator(-10.f, 0.f, 0.f));
		}
	}
	// -PruebaParadas: para caminando y corriendo en dieciseis fases distintas de la zancada, de frente y de lado.
	if (FParse::Param(FCommandLine::Get(), TEXT("PruebaParadas")))
	{
		float T = 1.f;
		for (int32 I = 0; I < 32; ++I)
		{
			const bool bAndar = I < 16;
			const float Andando = .85f + (I % 16) * (bAndar ? .065f : .041f);
			const FVector Dir = FVector(I % 2 ? 1 : -1, 0, 0).RotateAngleAxis(I % 4 > 1 ? 90.f : 0.f, FVector::UpVector);
			Despues(T, [this, Dir, bAndar]() { DirPrueba = Dir; EscalaPrueba = 1.f; if (Movimiento) Movimiento->bPruebaCaminar = bAndar; });
			Despues(T + Andando, [this, I]() { DirPrueba = FVector::ZeroVector; UE_LOG(LogTemp, Display, TEXT("PARADA %d t=%.2f"), I, RelojPrueba); });
			T += Andando + .8f;
		}
		Despues(T, [this]() { GEngine->Exec(GetWorld(), TEXT("quit")); });
		return;
	}
	struct FPaso
	{
		float T;
		FVector Dir;
		float Escala;
		float Giro;
		const TCHAR* Que;
	};
	// Movimiento pedido (respecto a la camara) y giro de camara en cada momento.
	static const FPaso Pasos[] = {
		{ 3.0f, FVector(0, 0, 0), 1.f, 0.f, TEXT("quieto") },
		{ 3.5f, FVector(1, 0, 0), 1.f, 0.f, TEXT("trote adelante (arrancar)") },
		{ 5.0f, FVector(0, 0, 0), 1.f, 0.f, TEXT("soltar (frenar)") },
		{ 6.2f, FVector(0, 1, 0), 1.f, 0.f, TEXT("derecha") },
		{ 7.4f, FVector(-1, 0, 0), 1.f, 0.f, TEXT("atras") },
		{ 8.6f, FVector(-1, -1, 0), 1.f, 0.f, TEXT("atras izquierda") },
		{ 9.6f, FVector(0, 0, 0), 1.f, 0.f, TEXT("soltar") },
		{ 10.2f, FVector(1, 0, 0), 1.f, 0.f, TEXT("caminar adelante (arrancar caminando)") },
		{ 11.6f, FVector(0, 0, 0), 1.f, 0.f, TEXT("soltar") },
		{ 12.2f, FVector(0, 0, 0), 1.f, 260.f, TEXT("camara a la derecha (girar en el sitio)") },
		{ 12.6f, FVector(0, 0, 0), 1.f, 0.f, TEXT("quieto") },
		{ 13.4f, FVector(0, 0, 0), 1.f, -260.f, TEXT("camara a la izquierda") },
		{ 13.8f, FVector(0, 0, 0), 1.f, 0.f, TEXT("quieto") },
		{ 14.6f, FVector(1, 0, 0), 1.f, 0.f, TEXT("trote + sprint") },
		{ 16.0f, FVector(1, 0, 0), 1.f, 90.f, TEXT("sprint en curva") },
		{ 17.0f, FVector(0, 0, 0), 1.f, 0.f, TEXT("soltar desde sprint (frenar)") },
		{ 18.2f, FVector(1, 0, 0), 1.f, 0.f, TEXT("trote y salto (doble)") },
		{ 22.0f, FVector(0, 0, 0), 1.f, 0.f, TEXT("soltar") },
		{ 23.0f, FVector(0, 1, 0), 1.f, 0.f, TEXT("trote a la derecha y esquivar") },
		{ 24.2f, FVector(1, 0, 0), 1.f, 0.f, TEXT("trote y combo") },
		{ 26.4f, FVector(0, 0, 0), 1.f, 0.f, TEXT("soltar y ataque fuerte") },
		{ 28.5f, FVector(0.5f, 0, 0), 0.5f, 0.f, TEXT("palanca a medias (caminar) y golpe") },
		{ 30.5f, FVector(0, 0, 0), 1.f, 0.f, TEXT("fin") },
	};
	for (const FPaso& P : Pasos)
	{
		Despues(P.T, [this, P]()
		{
			DirPrueba = P.Dir.GetSafeNormal();
			EscalaPrueba = P.Escala;
			GiroPrueba = P.Giro;
			UE_LOG(LogTemp, Display, TEXT("PRUEBA_PASO t=%.1f %s"), RelojPrueba, P.Que);
		});
	}
	Despues(10.15f, [this]() { if (Movimiento) { Movimiento->bPruebaCaminar = true; } });
	Despues(11.6f, [this]() { if (Movimiento) { Movimiento->bPruebaCaminar = false; } });
	Despues(15.0f, [this]() { if (Movimiento) { Movimiento->bPruebaSprint = true; } });
	// Suelta el sprint todavia corriendo (16.55): baja de a poco de 900 al trote antes de frenar.
	Despues(16.55f, [this]() { if (Movimiento) { Movimiento->bPruebaSprint = false; } });
	Despues(18.9f, [this]() { if (ACharacter* Ch = Personaje()) { Ch->Jump(); } });
	Despues(19.2f, [this]() { if (ACharacter* Ch = Personaje()) { Ch->StopJumping(); } });
	Despues(19.4f, [this]() { if (ACharacter* Ch = Personaje()) { Ch->Jump(); } });
	Despues(19.6f, [this]() { if (ACharacter* Ch = Personaje()) { Ch->StopJumping(); } });
	Despues(23.4f, [this]() { Esquivar(); });
	Despues(24.6f, [this]() { Combo(); });
	Despues(25.1f, [this]() { Combo(); });
	Despues(25.7f, [this]() { Combo(); });
	Despues(27.0f, [this]() { AtaqueFuerte(); });
	// Buffer: el ligero apretado durante el fuerte espera a su punto de cancelacion (no lo corta antes).
	Despues(27.5f, [this]() { UE_LOG(LogTemp, Display, TEXT("PRUEBA_BUFFER ligero apretado durante el fuerte t=%.2f"), GetWorld()->GetTimeSeconds()); GuardarAccion(EAccionGuardadaFilo::Ligero); });
	Despues(29.4f, [this]() { Herirse(Personaje()->GetActorForwardVector(), true); });
	Despues(31.6f, [this]() { UE_LOG(LogTemp, Display, TEXT("PRUEBA_MUERTE")); Morir(); });
	Despues(35.5f, [this]()
	{
		auto Cuantil = [](TArray<float> V, float Q)
		{
			if (V.Num() == 0)
			{
				return 0.f;
			}
			V.Sort();
			return V[FMath::Clamp(FMath::FloorToInt(Q * (V.Num() - 1)), 0, V.Num() - 1)];
		};
		UE_LOG(LogTemp, Display, TEXT("PRUEBA_ALTOS bola mas baja sobre el piso: p10=%.1f p50=%.1f p90=%.1f; malla sobre el piso: %.1f"), Cuantil(AltosApoyo, 0.1f), Cuantil(AltosApoyo, 0.5f), Cuantil(AltosApoyo, 0.9f),
			Personaje() ? Personaje()->GetMesh()->GetComponentLocation().Z - PisoPruebaZ : 0.f);
		UE_LOG(LogTemp, Display, TEXT("PRUEBA_RESUMEN cuanto se corre el pie en cada apoyo (cm) por estado; raiz: separacion del hueso root (cm); bola del pie mas baja: %.1f cm"), AltoMinimo);
		for (const TPair<FName, TArray<float>>& Par : Desliz)
		{
			const TArray<float>* R = RaizDesvio.Find(Par.Key);
			UE_LOG(LogTemp, Display, TEXT("PRUEBA_PIES %-16s mediana=%5.1f p75=%5.1f p90=%5.1f apoyos=%3d  raiz_mediana=%5.1f raiz_max=%5.1f"), *Par.Key.ToString(),
				Cuantil(Par.Value, 0.5f), Cuantil(Par.Value, 0.75f), Cuantil(Par.Value, 0.9f), Par.Value.Num(),
				R ? Cuantil(*R, 0.5f) : 0.f, R ? Cuantil(*R, 1.f) : 0.f);
		}
		UE_LOG(LogTemp, Display, TEXT("PRUEBA_TELA estirado maximo de un tramo: %.2f cm%s"), TelaEstira, TelaRota ? TEXT(" (HUBO NaN)") : TEXT(""));
		for (const TPair<FString, TArray<FVector>>& Par : TelaPos)
		{
			FVector Media = FVector::ZeroVector;
			for (const FVector& V : Par.Value)
			{
				Media += V;
			}
			Media /= FMath::Max(1, Par.Value.Num());
			const TArray<float>* Vel = TelaVel.Find(Par.Key);
			UE_LOG(LogTemp, Display, TEXT("PRUEBA_TELA %-36s adelante=%6.1f lado=%6.1f arriba=%6.1f  vel_mediana=%5.0f vel_p90=%5.0f cuadros=%d"), *Par.Key,
				Media.X, Media.Y, Media.Z, Vel ? Cuantil(*Vel, 0.5f) : 0.f, Vel ? Cuantil(*Vel, 0.9f) : 0.f, Par.Value.Num());
		}
		UE_LOG(LogTemp, Display, TEXT("PRUEBA_FIN"));
		GEngine->Exec(GetWorld(), TEXT("quit"));
	});
}

void UKitFilo::Foto(const FString& Nombre)
{
	// -SinFotos: para grabar la rutina entera con -dumpmovie sin perder cuadros.
	if (FParse::Param(FCommandLine::Get(), TEXT("SinFotos"))) return;
	FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Vistas") / ((Isamu ? FString(TEXT("Isamu_")) : FString()) + Nombre + TEXT(".png")), false, false);
}

void UKitFilo::PrepararVistas()
{
	ACharacter* C = Personaje();
	if (!C)
	{
		return;
	}
	bVistas = true;
	if (Movimiento)
	{
		Movimiento->bPruebaOrientar = true;
	}
	const FVector Centro(0.f, 0.f, -20000.f);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AStaticMeshActor* Piso = GetWorld()->SpawnActor<AStaticMeshActor>(Centro, FRotator::ZeroRotator, Params))
	{
		Piso->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		Piso->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Piso->SetActorScale3D(FVector(400.f, 400.f, 1.f));
	}
	C->TeleportTo(Centro + FVector(-15000.f, 0.f, 50.f + C->GetSimpleCollisionHalfHeight() + 5.f), FRotator::ZeroRotator);
	if (USpringArmComponent* Brazo = C->FindComponentByClass<USpringArmComponent>())
	{
		Brazo->TargetArmLength = 330.f;
		Brazo->SocketOffset = FVector(0.f, 0.f, 0.f);
		Brazo->bEnableCameraLag = false;
		Brazo->bEnableCameraRotationLag = false;
	}
	if (UCameraComponent* Cam = C->FindComponentByClass<UCameraComponent>())
	{
		Cam->SetFieldOfView(55.f);
		Cam->SetRelativeRotation(FRotator::ZeroRotator);
	}
	auto Serie = [this](const TCHAR* Nombre, float Desde, float Paso, int32 N)
	{
		for (int32 I = 0; I < N; ++I)
		{
			const FString Archivo = FString::Printf(TEXT("%s_%02d"), Nombre, I);
			Despues(Desde + Paso * I, [this, Archivo]() { Foto(Archivo); });
		}
	};
	// -PruebaVistas -PruebaTablas. Dash y golpe en cuatro direcciones, desvío y giros, medidos contra Arte/Katana.
	if (FParse::Param(FCommandLine::Get(),TEXT("PruebaTablas")))
	{
		YawVista = 0.f;
		Movimiento->bPruebaOrientar = false;
		if (auto* Camara = C->FindComponentByClass<USpringArmComponent>())
		{
			Camara->TargetArmLength = 430.f;
			Camara->bUsePawnControlRotation = false;
			Camara->SetUsingAbsoluteRotation(true);
			Camara->SetWorldRotation(FRotator(-8.f,-125.f,0.f));
		}
		auto Medir = [this](const FString& Que, float Desde, float Hasta, TFunction<void()> Accion)
		{
			TSharedPtr<FVector> Antes = MakeShared<FVector>();
			Despues(Desde,[this,Antes,Accion](){ *Antes = Personaje()->GetActorLocation(); Accion(); });
			Despues(Hasta,[this,Antes,Que]()
			{
				const FVector D = Personaje()->GetActorRotation().UnrotateVector(Personaje()->GetActorLocation()-*Antes);
				UE_LOG(LogTemp,Display,TEXT("TABLA %s adelante=%.1f derecha=%.1f yaw=%.1f"),*Que,D.X,D.Y,Personaje()->GetActorRotation().Yaw);
			});
		};
		const TCHAR* Rumbos[] = { TEXT("Frente"), TEXT("Der"), TEXT("Atras"), TEXT("Izq") };
		Despues(.5f,[this](){Combo();});   // katana en la mano
		for (int32 I=0;I<4;++I)
		{
			const FVector Hacia = FRotator(0.f,90.f*I,0.f).Vector();
			const float T = 2.f+I*1.4f;
			Medir(FString(TEXT("dash_"))+Rumbos[I],T,T+.72f,[this,Hacia](){ CdEsquivar=0.f; Ocupado=0.f; DireccionEsquiva=Hacia; EsquivaHasta=Reloj+.1f; Esquivar(); EsquivaHasta=-1.f; });
			Serie(*(FString(TEXT("dash_"))+Rumbos[I]),T+.07f,.13f,3);
			const float H = 8.f+I*1.2f;
			Medir(FString(TEXT("herida_"))+Rumbos[I],H,H+.7f,[this,Hacia](){ SinUsarKatana=0.f; Herirse(Hacia,true); });
			Serie(*(FString(TEXT("herida_"))+Rumbos[I]),H+.09f,.15f,2);
		}
		Despues(13.f,[this](){ SinUsarKatana=0.f; CorteRespuesta(PuntoDeGuardia(),0.f); });
		Serie(TEXT("desvio"),13.03f,.1f,5);
		const float Vistas[] = { 90.f, 0.f, 180.f, 0.f };
		for (int32 I=0;I<4;++I)
		{
			const float T = 14.2f+I*1.4f, Yaw = Vistas[I];
			Medir(FString::Printf(TEXT("giro_%.0f"),Yaw),T,T+1.2f,[this,Yaw](){ YawVista=Yaw; SinUsarKatana=0.f; });
			if (I==0 || I==2) Serie(I ? TEXT("giro180") : TEXT("giro90"),T+.12f,.16f,4);
		}
		Despues(20.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
		return;
	}
	// -PruebaVistas -PruebaAtaques: carrera y ataques de perfil, un cuadro cada 0,05 s.
	if (FParse::Param(FCommandLine::Get(),TEXT("PruebaAtaques")))
	{
		YawVista = 0.f;
		Movimiento->bPruebaOrientar = false;
		if (auto* Camara = C->FindComponentByClass<USpringArmComponent>())
		{
			Camara->TargetArmLength = 380.f;
			Camara->bUsePawnControlRotation = false;
			Camara->SetUsingAbsoluteRotation(true);
			Camara->SetWorldRotation(FRotator(-6.f,-115.f,0.f));
		}
		Despues(.6f,[this](){PruebaMover=FVector::ForwardVector;});
		Serie(TEXT("a_arranque"),.6f,.05f,10);
		Serie(TEXT("b_trote"),1.8f,.05f,12);
		Despues(2.5f,[this](){PruebaMover=FVector::ZeroVector;});
		Serie(TEXT("c_frenar"),2.5f,.05f,12);
		for (int32 I=0;I<3;++I) Despues(4.f+I*.42f,[this](){Combo();});
		Serie(TEXT("d_combo"),4.f,.05f,36);
		Despues(7.f,[this](){AtaqueFuerte();});
		Serie(TEXT("e_fuerte"),7.f,.05f,24);
		Despues(9.f,[this](){PruebaMover=FVector::ForwardVector;});
		for (int32 I=0;I<3;++I) Despues(10.f+I*.42f,[this](){Combo();});
		Serie(TEXT("f_movil"),10.f,.05f,30);
		Despues(12.2f,[this](){PruebaMover=FVector::ZeroVector;});
		Despues(13.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
		return;
	}
	// -PruebaVistas -PruebaBlink -ArcherQA: carrera y dos Blink, un tercero sin cargas, uno tras recuperar, hacia arriba y contra un muro.
	// Sin -ArcherQA comprueba que Filo conserva el doble salto.
	if (FParse::Param(FCommandLine::Get(),TEXT("PruebaBlink")))
	{
		YawVista = 0.f;
		Movimiento->bPruebaOrientar = false;
		float Lado = -90.f;
		FParse::Value(FCommandLine::Get(),TEXT("CarreraYaw="),Lado);
		if (auto* Camara = C->FindComponentByClass<USpringArmComponent>())
		{
			Camara->TargetArmLength = Lado==0.f ? 420.f : 900.f;
			Camara->bUsePawnControlRotation = false;
			Camara->SetUsingAbsoluteRotation(true);
			Camara->SetWorldRotation(FRotator(-6.f,Lado,0.f));
			Camara->bEnableCameraLag = Lado==0.f;
		}
		auto Tocar = [this](){
			if (auto* J=Cast<AJeanErickCharacter>(Personaje())) { J->DoJumpStart(); Despues(.05f,[J](){J->DoJumpEnd();}); }
		};
		auto Anotar = [this](const TCHAR* Que,bool Ok){ UE_LOG(LogTemp,Display,TEXT("BLINK_PRUEBA %s ok=%d"),Que,int32(Ok)); };
		auto Antes = MakeShared<FVector>();
		auto Medir = [this,Antes,Tocar,Anotar](float T,const TCHAR* Que,TFunction<bool(FVector)> Bien){
			Despues(T,[this,Antes,Tocar](){*Antes=Personaje()->GetActorLocation();Tocar();});
			Despues(T+.035f,[this,Antes,Anotar,Que,Bien](){Anotar(Que,Bien(Personaje()->GetActorLocation()-*Antes));});
		};
		if (!bArcher)
		{
			Despues(1.f,Tocar);
			Despues(1.4f,Tocar);
			Despues(1.5f,[this,Anotar](){Anotar(TEXT("filo_doble_salto"),Personaje()->JumpCurrentCount==2 && Personaje()->GetVelocity().Z>500);});
			Despues(3.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		Despues(.8f,[this](){PruebaMover=FVector::ForwardVector;});
		Despues(1.6f,Tocar);
		Serie(TEXT("blink"),1.9f,.034f,24);
		Medir(2.f,TEXT("adelante"),[](FVector D){return D.X>500 && FMath::Abs(D.Z)<25;});
		Medir(2.35f,TEXT("segundo"),[](FVector D){return D.X>500;});
		Medir(2.6f,TEXT("sin_cargas"),[this](FVector D){return D.X<80 && BlinkCargas==0;});
		Despues(4.7f,[this,Anotar](){Anotar(TEXT("recuperadas"),BlinkCargas==2);PruebaMover=FVector::ZeroVector;});
		Despues(5.5f,Tocar);
		Serie(TEXT("arriba"),5.8f,.034f,8);
		Medir(5.9f,TEXT("arriba"),[](FVector D){return D.Z>505 && D.Size2D()<20;});
		Despues(8.4f,[this](){
			auto* Muro=GetWorld()->SpawnActor<AStaticMeshActor>(Personaje()->GetActorLocation()+FVector(300,0,250),FRotator::ZeroRotator);
			Muro->SetMobility(EComponentMobility::Movable);
			Muro->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
			Muro->SetActorScale3D(FVector(.5,8,10));
		});
		Despues(8.6f,Tocar);
		Despues(8.85f,[this](){PruebaMover=FVector::ForwardVector;});
		Medir(8.95f,TEXT("muro"),[](FVector D){return D.X>100 && D.X<250;});
		Serie(TEXT("muro"),8.9f,.034f,6);
		Despues(9.8f,[this](){UE_LOG(LogTemp,Display,TEXT("BLINK_PRUEBA_FIN"));GEngine->Exec(GetWorld(),TEXT("quit"));});
		return;
	}
	// -PruebaVistas -PruebaCarrera (con -ArcherQA para Archer): atacar y salir corriendo, un cuadro cada 0,05 s.
	// CarreraYaw=0 mira desde la espalda, como el jugador. -PruebaModelo: el personaje quieto, girando ante la camara.
	if (FParse::Param(FCommandLine::Get(),TEXT("PruebaCarrera")) || FParse::Param(FCommandLine::Get(),TEXT("PruebaModelo")))
	{
		const bool bModelo = FParse::Param(FCommandLine::Get(),TEXT("PruebaModelo"));
		float Lado = -115.f;
		FParse::Value(FCommandLine::Get(),TEXT("CarreraYaw="),Lado);
		YawVista = 0.f;
		Movimiento->bPruebaOrientar = false;
		auto Mirar = [this](float Yaw, float Pitch, float Largo, float Alto)
		{
			if (auto* Camara = Personaje()->FindComponentByClass<USpringArmComponent>())
			{
				Camara->TargetArmLength = Largo;
				Camara->TargetOffset = FVector(0.f,0.f,Alto);
				Camara->SocketOffset = FVector::ZeroVector;
				Camara->bUsePawnControlRotation = false;
				Camara->SetUsingAbsoluteRotation(true);
				Camara->SetWorldRotation(FRotator(Pitch,Yaw,0.f));
			}
		};
		Mirar(Lado,-6.f,bModelo ? 330.f : 380.f,0.f);
		if (bModelo)
		{
			const bool bAlto = FParse::Param(FCommandLine::Get(),TEXT("VadoQA")); // El humo del casco sube mas que el encuadre de Filo.
			for (int32 I=0;I<6;++I)
			{
				Despues(1.f+I*.3f,[Mirar,I,bAlto](){Mirar(180.f+60.f*I,-5.f,bAlto ? 520.f : 330.f,bAlto ? 30.f : 0.f);});
				Despues(1.2f+I*.3f,[this,I](){Foto(FString::Printf(TEXT("modelo_%d"),I));});
				Despues(3.f+I*.3f,[Mirar,I](){Mirar(180.f+60.f*I,-8.f,170.f,-58.f);});
				Despues(3.2f+I*.3f,[this,I](){Foto(FString::Printf(TEXT("piernas_%d"),I));});
			}
			Despues(5.f,[this,Mirar,bAlto,Lado](){if(bAlto) Mirar(Lado,-6.f,470.f,20.f); else Mirar(-115.f,-8.f,190.f,-50.f); PruebaMover=FVector::ForwardVector;});
			Serie(TEXT("pasos"),5.8f,.06f,12);
			Despues(6.6f,[this](){Movimiento->bPruebaSprint=true;});
			Serie(TEXT("zancada"),7.4f,.06f,12);
			Despues(8.6f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		auto Golpear = [this](){ if (bArcher) AccionesArcher(0.f,true,false,true,false); else Combo(); };
		// Quieto: ataca y arranca; luego acelera con la hoja fuera y sigue hasta guardarla.
		Despues(1.f,Golpear);
		Despues(1.35f,[this](){PruebaMover=FVector::ForwardVector;});
		Serie(TEXT("a_arranca"),1.f,.05f,36);
		Despues(3.f,[this](){Movimiento->bPruebaSprint=true;});
		Serie(TEXT("b_acelera"),3.f,.05f,24);
		Serie(TEXT("c_guarda"),4.9f,.05f,24);
		// En carrera rapida: ataca sin dejar de correr.
		Despues(6.6f,Golpear);
		Serie(TEXT("d_sprint"),6.6f,.05f,36);
		Despues(9.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
		return;
	}
	// -PruebaVistas -PruebaAgarre -ArcherQA: cada pose del arco de frente, desde su izquierda, por detrás y la mano de cerca.
	if (FParse::Param(FCommandLine::Get(),TEXT("PruebaAgarre")))
	{
		YawVista = 0.f;
		Movimiento->bPruebaOrientar = false;
		auto Mirar = [this](int32 V)
		{
			if (auto* Camara = Personaje()->FindComponentByClass<USpringArmComponent>())
			{
				static const float Giro[4]={180.f,90.f,-14.f,138.f};
				Camara->TargetArmLength = V==3 ? 115.f : 400.f;
				Camara->TargetOffset = V==3 ? Personaje()->GetMesh()->GetSocketLocation(TEXT("hand_l"))-Camara->GetComponentLocation() : FVector(0,0,12);
				Camara->SocketOffset = FVector::ZeroVector;
				Camara->bDoCollisionTest = false;
				Camara->bUsePawnControlRotation = false;
				Camara->SetUsingAbsoluteRotation(true);
				Camara->SetWorldRotation(FRotator(-6.f,Giro[V],0.f));
			}
		};
		auto Tecla = [this](FKey K,bool Abajo)
		{
			if (auto* PC=Cast<APlayerController>(Personaje()->GetController()))
				PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),K,
					Abajo ? IE_Pressed : IE_Released,Abajo ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
		};
		auto Pulsar = [this,Tecla](float T,FKey K,float Largo=.1f)
		{
			Despues(T,[Tecla,K](){Tecla(K,true);});
			Despues(T+Largo,[Tecla,K](){Tecla(K,false);});
		};
		// Una pasada por vista: la acción se repite y la cámara cambia.
		for (int32 V=0;V<4;++V)
		{
			const float T=1.f+V*13.f;
			auto Sacar = [this,Mirar,V](float Cuando,const TCHAR* Que)
			{
				Despues(Cuando-.02f,[Mirar,V](){Mirar(V);});
				Despues(Cuando,[this,V,Que](){Foto(FString::Printf(TEXT("agarre_%s_%d"),Que,V));});
			};
			Despues(T,[this,Mirar,V](){PruebaMover=FVector::ZeroVector;Movimiento->bPruebaSprint=false;Personaje()->SetActorRotation(FRotator::ZeroRotator);Mirar(V);});
			Sacar(T+.8f,TEXT("01quieto"));
			Pulsar(T+1.f,EKeys::LeftMouseButton,1.3f);
			Sacar(T+1.2f,TEXT("02alza"));
			Sacar(T+2.1f,TEXT("03tensa"));
			Sacar(T+2.37f,TEXT("04suelta"));
			Sacar(T+2.58f,TEXT("05baja"));
			Sacar(T+3.2f,TEXT("06despues"));
			Pulsar(T+3.5f,EKeys::F);
			Sacar(T+3.6f,TEXT("07daga"));
			Sacar(T+3.68f,TEXT("08daga"));
			Sacar(T+3.8f,TEXT("09daga"));
			Sacar(T+4.4f,TEXT("10daga_fin"));
			Despues(T+4.8f,[this](){PruebaMover=FVector::ForwardVector*.35;});
			Sacar(T+5.7f,TEXT("11anda"));
			Sacar(T+5.95f,TEXT("12anda"));
			Despues(T+6.f,[this](){PruebaMover=FVector::ForwardVector;});
			Sacar(T+6.8f,TEXT("13corre"));
			Sacar(T+6.95f,TEXT("14corre"));
			Despues(T+7.f,[this](){Movimiento->bPruebaSprint=true;});
			Sacar(T+7.9f,TEXT("15sprint"));
			Sacar(T+8.05f,TEXT("16sprint"));
			Despues(T+8.1f,[this](){PruebaMover=FVector::ZeroVector;Movimiento->bPruebaSprint=false;});
			Pulsar(T+9.4f,EKeys::SpaceBar);
			Sacar(T+9.62f,TEXT("17salto"));
			Pulsar(T+9.66f,EKeys::F,.75f);
			Sacar(T+10.25f,TEXT("18cenit"));
			Sacar(T+12.6f,TEXT("19final"));
		}
		Despues(54.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
		return;
	}
	// -PruebaVistas -PruebaBusqueda. Mismo suelo, orientación fija para comprobar las ocho direcciones.
	if (FParse::Param(FCommandLine::Get(),TEXT("PruebaPostura")))
	{
		YawVista = 0.f;
		Movimiento->bPruebaOrientar = false;
		if (auto* Camara = C->FindComponentByClass<USpringArmComponent>())
		{
			Camara->TargetArmLength = 470.f;
			Camara->bUsePawnControlRotation = false;
			Camara->SetUsingAbsoluteRotation(true);
			float Lado=135.f;
			FParse::Value(FCommandLine::Get(),TEXT("PosturaYaw="),Lado);
			Camara->SetWorldRotation(FRotator(-9.f,Lado,0.f));
		}
		auto Ver = [this](const TCHAR* Nombre)
		{
			auto* M = Personaje()->GetMesh();
			const auto* Anim = Cast<UFiloAnimInstance>(M->GetAnimInstance());
			const FVector Mano = M->GetSocketLocation(TEXT("hand_l"));
			const FVector Antebrazo = (Mano-M->GetSocketLocation(TEXT("lowerarm_l"))).GetSafeNormal();
			const FVector Palma = (M->GetSocketLocation(TEXT("middle_01_l"))-Mano).GetSafeNormal();
			const double Angulo = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(Antebrazo,Palma)));
			const FVector Dedos = (M->GetSocketLocation(TEXT("middle_03_l"))-Mano).GetSafeNormal();
			const double Desvio = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(Antebrazo,Dedos)));
			const bool bSprintLibre = FCString::Strcmp(Nombre,TEXT("sprint"))==0;
			FVector Base, Punta;
			if(Equipo && !Equipo->EstaEnvainada() && Equipo->LineaHoja(Base,Punta))
			{
				const auto Actor=Personaje()->GetActorTransform();
				const FVector Hoja=Actor.InverseTransformVectorNoScale((Punta-Base).GetSafeNormal());
				const FVector Der=Actor.InverseTransformPosition(M->GetSocketLocation(TEXT("hand_r")));
				UE_LOG(LogTemp,Display,TEXT("CARRERA_KATANA %s mano=%s hoja=%s atras=%d"),Nombre,*Der.ToString(),*Hoja.ToString(),int32(Der.X<-12 && Hoja.X<-.4 && Hoja.Y<-.35));
			}
			UE_LOG(LogTemp,Display,TEXT("POSTURA %s v=%.0f cadera=%.2f torso=%.2f vaina=%.2f guardia=%d envainada=%d muneca=%.1f dedos=%.1f valida=%d"),
				Nombre,Personaje()->GetVelocity().Size2D(),Anim?Anim->PesoBaseCombate:0.f,Anim?Anim->PesoEnArmas:0.f,Anim?Anim->PesoVaina:0.f,
				int32(bGuardia),int32(Equipo && Equipo->EstaEnvainada()),Angulo,Desvio,int32(Anim && Angulo<(EnArmas() ? 59. : 21.) && (!bSprintLibre || (Desvio<12. && Anim->ManosLibres>.95f))));
			Foto(FString(TEXT("postura_"))+Nombre);
		};
		Despues(.8f,[Ver](){Ver(TEXT("reposo"));});
		Despues(1.f,[this](){Combo();});
		Despues(1.24f,[Ver](){Ver(TEXT("corte"));});
		Despues(2.3f,[Ver](){Ver(TEXT("alerta"));});
		Despues(2.6f,[this](){PruebaMover=FVector::ForwardVector;});
		Despues(3.15f,[Ver](){Ver(TEXT("avance"));});
		Despues(3.25f,[this](){Combo();});
		Despues(3.52f,[Ver](){Ver(TEXT("movil"));});
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaKatana")))
		{
			Despues(3.95f,[this](){Movimiento->bPruebaSprint=true;});
			Despues(4.65f,[Ver](){Ver(TEXT("sprint_armado"));});
			Despues(4.73f,[this](){
				if(auto* Camara=Personaje()->FindComponentByClass<USpringArmComponent>())
					Camara->SetWorldRotation(FRotator(-10.f,0.f,0.f));
			});
			Despues(5.05f,[Ver](){Ver(TEXT("espalda"));});
			Despues(5.35f,[this](){PruebaMover=FVector::ZeroVector; Movimiento->bPruebaSprint=false;});
		}
		else Despues(3.9f,[this](){PruebaMover=FVector::ZeroVector;});
		Despues(5.7f,[Ver](){Ver(TEXT("renovada"));});
		Despues(7.1f,[Ver](){Ver(TEXT("retorno"));});
		Despues(8.55f,[Ver](){Ver(TEXT("final"));});
		Despues(8.8f,[this](){PruebaMover=FVector::ForwardVector; Movimiento->bPruebaSprint=true;});
		Despues(10.f,[Ver](){Ver(TEXT("sprint"));});
		Despues(10.6f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("PruebaBusqueda")))
	{
		Movimiento->bPruebaOrientar = false;
		if (auto* Camara = C->FindComponentByClass<USpringArmComponent>())
			Camara->TargetArmLength = 410.f;
		YawVista = 0.f;
		static constexpr int32 Orden[] = {0,2,6,4,1,5,7,3};
		for (int32 i=0;i<8;++i)
		{
			const float Desde = 1.f+i*1.32f;
			Despues(Desde,[this,i]()
			{
				PruebaMover = FVector::ForwardVector.RotateAngleAxis(Orden[i]*45.f,FVector::UpVector);
			});
			Despues(Desde+.88f,[this,i]()
			{
				UE_LOG(LogTemp,Display,TEXT("BUSQUEDA_DIR objetivo=%d velocidad=%.1f"),Orden[i]*45,Personaje()->GetVelocity().Size2D());
				Foto(FString::Printf(TEXT("mm_dir_%03d"),Orden[i]*45));
			});
		}
		Despues(11.65f,[this](){ PruebaMover=FVector::ForwardVector*.29; });
		Despues(12.75f,[this](){ Foto(TEXT("mm_cauto")); });
		Despues(13.15f,[this](){ PruebaMover=FVector::ForwardVector; Movimiento->bPruebaSprint=true; });
		Despues(14.25f,[this](){ Foto(TEXT("mm_sprint")); });
		Despues(14.55f,[this](){ PruebaMover=FVector::ZeroVector; Movimiento->bPruebaSprint=false; });
		Despues(15.4f,[this](){ UE_LOG(LogTemp,Display,TEXT("BUSQUEDA_FIN")); GEngine->Exec(GetWorld(),TEXT("quit")); });
		return;
	}
	Despues(1.0f, [this]() { bVistasMover = true; });
	Serie(TEXT("1_normal_lado"), 3.0f, 0.06f, 8);
	Despues(3.6f, [this]() { if (Movimiento) { Movimiento->bPruebaSprint = true; } });
	Serie(TEXT("5_normal_a_ninja"), 3.6f, 0.08f, 10);
	Serie(TEXT("2_ninja_lado"), 5.0f, 0.06f, 8);
	Despues(5.6f, [this]() { YawVista = 180.f; });
	Serie(TEXT("3_ninja_frente"), 6.1f, 0.06f, 8);
	Despues(6.7f, [this]() { YawVista = 0.f; });
	Serie(TEXT("4_ninja_atras"), 7.2f, 0.06f, 8);
	Despues(7.8f, [this]() { YawVista = 90.f; });
	Despues(8.4f, [this]() { if (Movimiento) { Movimiento->bPruebaSprint = false; } });
	Serie(TEXT("6_ninja_a_normal"), 8.4f, 0.08f, 10);
	Despues(10.0f, [this]() { UE_LOG(LogTemp, Display, TEXT("VISTAS_FIN")); GEngine->Exec(GetWorld(), TEXT("quit")); });
}

void UKitFilo::MedirPrueba(float Dt)
{
	ACharacter* C = Personaje();
	APlayerController* PC = C ? Cast<APlayerController>(C->GetController()) : nullptr;
	if (!PC || Dt <= 0.f)
	{
		return;
	}
	RelojPrueba += Dt;
	if (!DirPrueba.IsNearlyZero())
	{
		const FRotator Vista(0.f, PC->GetControlRotation().Yaw, 0.f);
		C->AddMovementInput(Vista.RotateVector(DirPrueba), EscalaPrueba);
	}
	if (GiroPrueba != 0.f)
	{
		PC->SetControlRotation(PC->GetControlRotation() + FRotator(0.f, GiroPrueba * Dt, 0.f));
	}
	USkeletalMeshComponent* Malla = C->GetMesh();
	const UFiloAnimInstance* Anim = Malla ? Cast<UFiloAnimInstance>(Malla->GetAnimInstance()) : nullptr;
	if (!Anim)
	{
		return;
	}
	// Apoyos: desde que la bola del pie baja a menos de 5 cm del piso hasta que sube de 8 cm. Lo que el pie se
	// corrio en el mundo mientras estaba apoyado es lo que patina.
	const float BaseZ = PisoPruebaZ;
	const FName Bolas[2] = { TEXT("ball_l"), TEXT("ball_r") };
	const FName Estado = Anim->IsAnyMontagePlaying() ? FName(TEXT("(montaje)")) : Anim->EstadoLocomocion();
	static const bool bTraza = FParse::Param(FCommandLine::Get(), TEXT("TrazaPies"));
	if (bTraza)
	{
		const FVector I = Malla->GetSocketLocation(Bolas[0]), D = Malla->GetSocketLocation(Bolas[1]);
		UE_LOG(LogTemp, Display, TEXT("TRAZA %.3f %s v=%.0f cuerpo=%.1f,%.1f izq=%.1f,%.1f,%.1f der=%.1f,%.1f,%.1f"), RelojPrueba, *Estado.ToString(), Anim->Velocidad,
			C->GetActorLocation().X, C->GetActorLocation().Y, I.X, I.Y, I.Z - BaseZ, D.X, D.Y, D.Z - BaseZ);
	}
	const bool bSuelo = C->GetCharacterMovement()->IsMovingOnGround();
	if (bSuelo)
	{
		AltosApoyo.Add(FMath::Min(Malla->GetSocketLocation(Bolas[0]).Z, Malla->GetSocketLocation(Bolas[1]).Z) - BaseZ);
	}
	for (int32 i = 0; i < 2; ++i)
	{
		const FVector P = Malla->GetSocketLocation(Bolas[i]);
		const float Alto = P.Z - BaseZ;
		if (bSuelo)
		{
			AltoMinimo = FMath::Min(AltoMinimo, Alto);
		}
		if (!bContacto[i])
		{
			if (bSuelo && Alto < 2.5f && RelojPrueba > 0.3f)
			{
				bContacto[i] = true;
				InicioContacto[i] = P;
				TiempoContacto[i] = 0.f;
				EstadoContacto[i] = Estado;
			}
		}
		else
		{
			TiempoContacto[i] += Dt;
			if (Alto > 4.f || !bSuelo)
			{
				bContacto[i] = false;
				// Un pie que pasa rozando el piso mientras avanza (va a mas de 4 m/s) no esta apoyado: no cuenta.
				const float D = FVector::Dist2D(P, InicioContacto[i]);
				if (TiempoContacto[i] > 0.05f && D / TiempoContacto[i] < 400.f)
				{
					Desliz.FindOrAdd(EstadoContacto[i]).Add(D);
					if (D > 6.f)
					{
						UE_LOG(LogTemp, Display, TEXT("PRUEBA_APOYO t=%5.2f %s pie=%d se corrio %.1f cm en %.2f s (ahora %s, v=%.0f)"), RelojPrueba, *EstadoContacto[i].ToString(), i, D, TiempoContacto[i], *Estado.ToString(), Anim->Velocidad);
					}
				}
			}
		}
	}
	if (Anim->EstadoLocomocion() != EstadoPrevioPrueba)
	{
		UE_LOG(LogTemp, Display, TEXT("PRUEBA_ESTADO t=%5.2f %s -> %s v=%.0f"), RelojPrueba, *EstadoPrevioPrueba.ToString(), *Anim->EstadoLocomocion().ToString(), Anim->Velocidad);
		EstadoPrevioPrueba = Anim->EstadoLocomocion();
	}
	// Tela (bufanda, cinta, pelo): donde queda la punta respecto de donde nace, en el espacio del personaje
	// (X adelante, Z arriba), que tan rapido se mueve y si algun tramo se estira (no deberia: las uniones son fijas).
	static const TCHAR* const Cadenas[4][2] = { { TEXT("bufanda_frente_01"), TEXT("bufanda_frente_04") }, { TEXT("bufanda_atras_01"), TEXT("bufanda_atras_03") },
		{ TEXT("cinta_a_01"), TEXT("cinta_a_02") }, { TEXT("pelo_centro_01"), TEXT("pelo_centro_02") } };
	const FTransform Actor = C->GetActorTransform();
	for (int32 c = 0; c < 4; ++c)
	{
		if (Malla->GetBoneIndex(Cadenas[c][1]) == INDEX_NONE)
		{
			continue;
		}
		const FVector Base = Malla->GetBoneLocation(Cadenas[c][0]);
		const FVector Punta = Malla->GetBoneLocation(Cadenas[c][1]);
		const FVector V = Actor.InverseTransformVector(Punta - Base);
		if (V.ContainsNaN())
		{
			TelaRota = true;
			continue;
		}
		const FString Clave = FString::Printf(TEXT("%s|%s"), *Estado.ToString(), Cadenas[c][1]);
		TelaPos.FindOrAdd(Clave).Add(V);
		if (RelojPrueba > 0.5f)
		{
			TelaVel.FindOrAdd(Clave).Add((V - TelaPrevia[c]).Size() / Dt);
		}
		TelaPrevia[c] = V;
		// tramos: largo actual contra el de la pose de referencia
		const FReferenceSkeleton& Ref = Malla->GetSkeletalMeshAsset()->GetRefSkeleton();
		int32 Hijo = Ref.FindBoneIndex(Cadenas[c][1]);
		while (Hijo != INDEX_NONE && Ref.GetBoneName(Hijo) != Cadenas[c][0])
		{
			const int32 Padre = Ref.GetParentIndex(Hijo);
			const float Largo = Ref.GetRefBonePose()[Hijo].GetTranslation().Size();
			const float Ahora = FVector::Dist(Malla->GetBoneLocation(Ref.GetBoneName(Hijo)), Malla->GetBoneLocation(Ref.GetBoneName(Padre)));
			if (RelojPrueba > 1.f) { TelaEstira = FMath::Max(TelaEstira, FMath::Abs(Ahora - Largo)); }
			if (FMath::Abs(Ahora - Largo) > 3.f && AvisosTela < 40 && RelojPrueba > 1.f)
			{
				++AvisosTela;
				UE_LOG(LogTemp, Display, TEXT("PRUEBA_TELA_ESTIRA t=%5.2f %s %s mide %.1f (deberia %.1f) v=%.0f"), RelojPrueba, *Estado.ToString(),
					*Ref.GetBoneName(Hijo).ToString(), Ahora, Largo, C->GetVelocity().Size());
			}
			Hijo = Padre;
		}
	}
	// El hueso root tiene que quedarse en la capsula (en la maquina de estados no hay root motion).
	const FVector Raiz = Malla->GetBoneLocation(TEXT("root"), EBoneSpaces::WorldSpace);
	RaizDesvio.FindOrAdd(Estado).Add(FVector::Dist2D(Raiz, Malla->GetComponentLocation()));
	AnotarPrueba -= Dt;
	if (AnotarPrueba <= 0.f)
	{
		AnotarPrueba = 0.1f;
		const UAnimMontage* M = Anim->GetCurrentActiveMontage();
		UE_LOG(LogTemp, Display, TEXT("PRUEBA t=%5.2f est=%-15s v=%4.0f dir=%5.0f vz=%5.0f off=%5.0f torso=%.2f sprint=%d frenar=%.2f esp=%d ritmo=%.2f mont=%s"),
			RelojPrueba, *Anim->EstadoLocomocion().ToString(), Anim->Velocidad, Anim->Direccion, Anim->VelocidadVertical,
			Anim->OffsetGiro(), Anim->PesoSoloTorso, Anim->bSprint ? 1 : 0, Anim->TiempoFrenar, Anim->bFrenarEspejo ? 1 : 0, Anim->RitmoArranque, M ? *M->GetName() : TEXT("-"));
	}
}

void UKitFilo::Mensaje(const FString& Texto, const FLinearColor& Color, float Segundos)
{
	TextoMensaje = Texto;
	ColorMensaje = Color;
	MensajeRestante = Segundos;
}

void UKitFilo::HabilidadesHud(TArray<FHabilidadHudFilo>& Salida) const
{
	Salida.Reset();
	auto Poner = [&Salida](EIconoHabilidadFilo Icono, const TCHAR* Nombre, const UInputAction* Accion, float Restante, float Espera, bool bActiva)
	{
		FHabilidadHudFilo& H = Salida.AddDefaulted_GetRef();
		H.Icono = Icono;
		H.Nombre = Nombre;
		H.Accion = Accion;
		H.Restante = Restante;
		H.Espera = Espera;
		H.bActiva = bActiva;
	};
	if(bVado)
	{
		Poner(EIconoHabilidadFilo::Combo,TEXT("Golpe lejano · el tercero aturde"),IALigero,0.f,0.f,false);
		Poner(EIconoHabilidadFilo::Fuerte,TEXT("Cierre"),IAFuerte,CdPicada,Enfriamiento(VadoJE::RecargaCierre),false);
		Poner(EIconoHabilidadFilo::Guardia,TEXT("Desvío"),IAGuardia,CdHumo,Enfriamiento(VadoJE::RecargaDesvio),DesvioAbierto());
		Poner(EIconoHabilidadFilo::Esquivar,TEXT("Niebla"),IAEsquivar,CdEsquivar,VadoJE::RecargaNiebla,false);
		Poner(EIconoHabilidadFilo::Paso,TEXT("Paso doble"),IAPaso,CdPaso,VadoJE::PausaPuerta,Vado && Vado->Abiertas>0);
		Poner(EIconoHabilidadFilo::Circulo,TEXT("Encrucijada"),IACirculo,CdCirculo,Enfriamiento(VadoJE::RecargaCruce),false);
		Poner(EIconoHabilidadFilo::Picada,TEXT("Caída"),IAFuerte,CdPicada,Enfriamiento(VadoJE::RecargaCaida),false);
	}
	else if(bGiro)
	{
		Poner(EIconoHabilidadFilo::Combo,TEXT("Redoble · el tercero salta y aturde"),IALigero,0.f,0.f,false);
		Poner(EIconoHabilidadFilo::Fuerte,TEXT("Punta de lanza"),IAFuerte,CdPicada,Enfriamiento(GiroJE::RecargaLanza),false);
		Poner(EIconoHabilidadFilo::Guardia,TEXT("Imagen"),IAGuardia,CdHumo,Enfriamiento(GiroJE::RecargaImagen),EstadoGiro && EstadoGiro->RestaImagen>0);
		Poner(EIconoHabilidadFilo::Esquivar,TEXT("Doble quiebro"),IAEsquivar,CdEsquivar>.07f ? CdEsquivar : 0.f,GiroJE::RecargaQuiebro,false);
		Poner(EIconoHabilidadFilo::Paso,TEXT("A fondo"),IAPaso,CdPaso,Enfriamiento(GiroJE::RecargaFondo),AFondoGiro());
		Poner(EIconoHabilidadFilo::Circulo,TEXT("Vórtice"),IACirculo,CdCirculo,Enfriamiento(GiroJE::RecargaVortice),EstadoGiro && EstadoGiro->TiempoVortice>=0);
		Poner(EIconoHabilidadFilo::Picada,TEXT("Taladro"),IAFuerte,CdPicada,Enfriamiento(GiroJE::RecargaTaladro),false);
	}
	else if(bBrasa)
	{
		const bool Lleno=CalorBrasa()>=BrasaJE::Calor;
		Poner(EIconoHabilidadFilo::Combo,TEXT("Puños de forja · el tercero derriba"),IALigero,0.f,0.f,false);
		Poner(EIconoHabilidadFilo::Fuerte,TEXT("Tiro de escoria"),IAFuerte,CdPicada,Enfriamiento(BrasaJE::RecargaEscoria),false);
		Poner(EIconoHabilidadFilo::Guardia,TEXT("Puerta del horno"),IAGuardia,0.f,0.f,EstadoBrasa && EstadoBrasa->Guarda);
		Poner(EIconoHabilidadFilo::Esquivar,TEXT("Embestida"),IAEsquivar,CdEsquivar,Enfriamiento(BrasaJE::RecargaEmbestida),false);
		Poner(EIconoHabilidadFilo::Paso,TEXT("Plantar la puerta"),IAPaso,CdPaso,Enfriamiento(BrasaJE::RecargaPuerta),EstadoBrasa && EstadoBrasa->EnSuelo);
		Poner(EIconoHabilidadFilo::Circulo,Lleno || BlancoBrasa() ? TEXT("Rojo blanco") : TEXT("Desafío"),IACirculo,Lleno ? 0.f : CdCirculo,Enfriamiento(BrasaJE::RecargaDesafio),Lleno || BlancoBrasa());
		Poner(EIconoHabilidadFilo::Picada,TEXT("Martillazo"),IAFuerte,CdPicada,Enfriamiento(BrasaJE::RecargaMartillo),false);
	}
	else
	{
	Poner(EIconoHabilidadFilo::Combo, bArcher ? TEXT("Flecha umbral · soltar o mantener") : TEXT("Combo de katana · pulsar o mantener"), IALigero, 0.f, 0.f, Tensando);
	Poner(EIconoHabilidadFilo::Fuerte, bArcher ? TEXT("Daga · doble daño y sangrado por la espalda") : TEXT("Ataque fuerte (mantener: cargar)"), IAFuerte, 0.f, 0.f, false);
	Poner(EIconoHabilidadFilo::Guardia, bArcher ? TEXT("Bomba de humo · invisible 2 s") : TEXT("Guardia de acero"),
		IAGuardia, bArcher ? CdHumo : 0.f, bArcher ? RecargaHumo() : 0.f, bArcher ? EnHumo() : bGuardia);
	Poner(EIconoHabilidadFilo::Esquivar, bArcher ? (bFuego ? TEXT("Fuego · quemadura") : TEXT("Rayo · cadena")) : TEXT("Esquivar"),
		IAEsquivar, bArcher ? 0.f : CdEsquivar, bArcher ? 0.f : EsperaEsquivar, false);
	Poner(EIconoHabilidadFilo::Paso, bArcher ? TEXT("Salto umbral · daga aturdidora") : TEXT("Paso fantasma · libre o con objetivo"), IAPaso, CdPaso, Enfriamiento(EsperaPaso), false);
	Poner(EIconoHabilidadFilo::Circulo, bArcher ? TEXT("Cielo roto · dagas sangrantes") : TEXT("Círculo de filos"), IACirculo, CdCirculo, Enfriamiento(bArcher ? Tempestad::RecargaLluvia : EsperaCirculo), TiempoCirculo > 0.f);
	Poner(EIconoHabilidadFilo::Picada, bArcher ? TEXT("Cénit · flecha explosiva (en el aire)") : TEXT("Picada (en el aire)"), IAFuerte, CdPicada, Enfriamiento(EsperaPicada),
		Combate && Combate->Atacando() && Combate->SerieActual() == ESerieAtaqueJE::Aereo);
	}
	Salida.Last().Prefijo = TEXT("Aire ");
	if(FinCenit>0)
	{
		Salida.Last().bActiva=true;
		Salida.Last().Espera=5.f;
		Salida.Last().Restante=FMath::Clamp(FinCenit-Reloj,0.f,5.f);
	}
	const int32 Manos=ManosOcupadas();
	if(Manos || bEmpujaCarga || bPasajero)
	{
		for(auto& H:Salida)
		{
			const bool UnaMano=H.Icono==(bArcher ? EIconoHabilidadFilo::Fuerte : EIconoHabilidadFilo::Combo);
			H.bSinManos=bPasajero || bEmpujaCarga || (H.Icono!=EIconoHabilidadFilo::Esquivar && !(Manos==1 && UnaMano));
		}
	}
}

void UKitFilo::CrearHud()
{
	if (!GEngine || !GEngine->GameViewport || Hud.IsValid())
	{
		return;
	}
	Hud = SNew(SHudFilo, this);
	// Con un menu abierto el HUD se esconde.
	TWeakObjectPtr<UKitFilo> Yo(this);
	Hud->SetVisibility(TAttribute<EVisibility>::CreateLambda([Yo]()
	{
		return Yo.IsValid() && !UInterfazJE::HayMenu(Yo.Get()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
	}));
	auto* PC=Personaje() ? Cast<APlayerController>(Personaje()->GetController()) : nullptr;
	JugadorHud=PC ? PC->GetLocalPlayer() : nullptr;
	if(JugadorHud.IsValid()) GEngine->GameViewport->AddViewportWidgetForPlayer(JugadorHud.Get(),Hud.ToSharedRef(),5);
	else GEngine->GameViewport->AddViewportWidgetContent(Hud.ToSharedRef(), 5);
}

bool UKitFilo::PuedeEmpujar() const
{
	return !bPasajero && !EstaMuerto() && !ControlBloqueado() && !bGuardia && !Tensando && FinCenit<=0 && Ocupado<=0 &&
		TiempoCirculo<=0 && !(Combate && Combate->Ocupado());
}

bool UKitFilo::ElegirPersonaje(int32 Cual)
{
	const bool Nuevo=Cual==1, NuevoVado=Cual==2, NuevoBrasa=Cual==3, NuevoGiro=Cual==4, EraBrasa=bBrasa;
	ACharacter* C=Personaje();
	if (bPasajero || bEmpujaCarga || ManosOcupadas() || !C || !Equipo || Muerto>0 || TiempoCirculo>0 || Ocupado>0 || bGuardia || Tensando || FinCenit>0 || (Combate && Combate->Ocupado())) return false;
	if (Cual==IdPersonaje()) return true;
	if ((NuevoVado || NuevoGiro || NuevoBrasa) && Isamu) return false;
	auto* Modelo=LoadObject<USkeletalMesh>(nullptr,NuevoBrasa ? TEXT("/Game/Personajes/Brasa/SKM_Brasa.SKM_Brasa") : NuevoGiro ? TEXT("/Game/Personajes/Giro/SKM_Giro.SKM_Giro") : NuevoVado ? TEXT("/Game/Personajes/Vado/SKM_Vado.SKM_Vado") : Nuevo ? TEXT("/Game/Personajes/Eclipse/SKM_EclipseViento.SKM_EclipseViento") :
		TEXT("/Game/Personajes/Filo/Equipo/SKM_Filo_Cuerpo.SKM_Filo_Cuerpo"));
	if (!Modelo) return false;
	if (NuevoBrasa)
	{
		if(!EstadoBrasa) { EstadoBrasa=MakeShared<FEstadoBrasa>(); EstadoBrasa->K=this; }
		if(!EstadoBrasa->Preparar()) return false;
	}
	if (NuevoVado)
	{
		if(!Vado) { Vado=MakeShared<FEstadoVado>(); Vado->K=this; }
		if(!Vado->Preparar()) return false;
	}
	else if(bVado && Vado) Vado->Recoger();
	if (NuevoGiro)
	{
		if(!EstadoGiro) { EstadoGiro=MakeShared<FEstadoGiro>(); EstadoGiro->K=this; }
		if(!EstadoGiro->Preparar()) return false;
		if(bVado && Vado) Vado->Recoger();
	}
	else if(bGiro && EstadoGiro) EstadoGiro->Recoger();
	if(bBrasa && EstadoBrasa) EstadoBrasa->Recoger();
	if (Nuevo && ArmasArcher.IsEmpty())
	{
		AnimTensar=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Personajes/Siro/Siro_Tensar.Siro_Tensar"));
		if(!AnimTensar) return false;
		Aguja=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Personajes/Eclipse/SM_Aguja.SM_Aguja"));
		FlechaNormal=Distrito::Buscar(TEXT("F9UmbralFlecha"));
		MallaAura=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Personajes/Eclipse/SM_AuraCenit.SM_AuraCenit"));
		MallaOrla=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Personajes/Eclipse/SM_Orla.SM_Orla"));
		AnimCenit=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Personajes/Siro/Siro_Cenit.Siro_Cenit"));
		AnimCielo=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Personajes/Siro/Siro_Cielo.Siro_Cielo"));
		AnimRepliegue=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Personajes/Siro/Siro_Repliegue.Siro_Repliegue"));
		AnimDaga=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Personajes/Siro/Siro_Daga.Siro_Daga"));
		AnimSoltarArco=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Personajes/Siro/Siro_Soltar.Siro_Soltar"));
		LanzamientoHumo=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Personajes/Humo/AN_Humo.AN_Humo"));
		VeloHumo=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Personajes/Eclipse/M_VeloViento.M_VeloViento"));
#if WITH_EDITOR
		// Preparar el shader al elegir al personaje, nunca en el primer lanzamiento.
		if(VeloHumo) VeloHumo->EnsureIsComplete();
#endif
		FrascoHumo=Forja::Movil(C,TEXT("F9Humo"),FVector::ZeroVector);
		if(FrascoHumo)
		{
			FrascoHumo->SetVisibility(false);
			FrascoHumo->SetOnlyOwnerSee(true);
			FrascoHumo->AttachToComponent(C->GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,TEXT("ik_hand_gun"));
		}
		if(auto* Brillo=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Personajes/Siro/M_FlechaUmbral.M_FlechaUmbral")))
		{
			Aletas=UMaterialInstanceDynamic::Create(Brillo,this);
			Aletas->SetVectorParameterValue(TEXT("Color"),FLinearColor(.52f,.024f,2.6f));
			LuzCenit=UMaterialInstanceDynamic::Create(Brillo,this);
			LuzCenit->SetVectorParameterValue(TEXT("Color"),FLinearColor(16.f,5.f,38.f));
			LuzRayo=UMaterialInstanceDynamic::Create(Brillo,this);
			LuzRayo->SetVectorParameterValue(TEXT("Color"),FLinearColor(.27f,4.f,12.f));
			LuzFuego=UMaterialInstanceDynamic::Create(Brillo,this);
			LuzFuego->SetVectorParameterValue(TEXT("Color"),FLinearColor(12.f,1.3f,.06f));
			LuzUmbral=UMaterialInstanceDynamic::Create(Brillo,this);
			LuzUmbral->SetVectorParameterValue(TEXT("Color"),FLinearColor(1.38f,.035f,7.5f));
			ResplandorArco=NewObject<UPointLightComponent>(C);
			ResplandorArco->SetCastShadows(false);
			ResplandorArco->SetLightColor(FLinearColor(.36f,.038f,1.f));
			ResplandorArco->SetAttenuationRadius(165.f);
			ResplandorArco->SetVisibility(false);
			ResplandorArco->RegisterComponent();
		}
		for(const TCHAR* Id : {TEXT("F9UmbralArco"),TEXT("F9UmbralDaga"),TEXT("F9UmbralFlecha"),TEXT("F9UmbralHilo"),TEXT("F9UmbralHilo")})
		{
			auto* M=NewObject<UStaticMeshComponent>(C);
			M->SetStaticMesh(Distrito::Buscar(Id));
			M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			M->SetVisibility(false);
			// El vagón y las correcciones de red pueden mover la cápsula después de colocar el arma.
			M->SetupAttachment(C->GetRootComponent());
			M->SetAbsolute(false,false,true);
			M->SetCastShadow(ArmasArcher.Num()<2);
			if(LuzUmbral && ArmasArcher.Num()>=2) M->SetMaterial(0,LuzUmbral);
			M->RegisterComponent();
			ArmasArcher.Add(M);
		}
		auto* Disco=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
		auto* Energia=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Personajes/Archer/Efectos/M_FocoUmbral.M_FocoUmbral"));
		if(Disco && Energia)
		{
			FocoUmbral=NewObject<UStaticMeshComponent>(C);
			FocoUmbral->SetStaticMesh(Disco);
			FocoUmbral->SetMaterial(0,Energia);
			FocoUmbral->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			FocoUmbral->SetCastShadow(false);
			FocoUmbral->SetVisibility(false);
			FocoUmbral->RegisterComponent();
			MatFoco=FocoUmbral->CreateDynamicMaterialInstance(0);
		}
		// La mano aún lleva la pose anterior durante TG_PrePhysics.
		EnlaceArco=C->GetMesh()->RegisterOnBoneTransformsFinalizedDelegate(
			FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateUObject(this,&UKitFilo::ColocarArco));
	}
	if(HumoRestante>0.f || PreparacionHumo>0.f)
	{
		PreparacionHumo=0.f;
		HumoRestante=0.f;
		MostrarVelo(false);
	}
	FinIndicador=0.f;
	for(auto& M:Clavadas) if(M.IsValid()) M->DestroyComponent();
	Clavadas.Reset();
	SiguienteClavada=0;
	bArcher=Nuevo;
	bVado=NuevoVado;
	bGiro=NuevoGiro;
	bBrasa=NuevoBrasa;
	AjustarCuerpo(EraBrasa);
	if(Progresion) Progresion->FijarBase(UAtributosJE::GetDefensaAttribute(),EsFilo() ? DefensaFilo : bBrasa ? BrasaJE::Defensa : 0.f);
	if(Progresion) Progresion->EtiquetaPersonaje=NuevoBrasa ? EtiquetasJE::Personaje_Brasa.GetTag() : NuevoGiro ? EtiquetasJE::Personaje_Giro.GetTag() : NuevoVado ? EtiquetasJE::Personaje_Vado.GetTag() : Nuevo ? EtiquetasJE::Personaje_Archer.GetTag() : EtiquetasJE::Personaje_Filo.GetTag();
	if(auto* Brazo=C->FindComponentByClass<USpringArmComponent>()) Brazo->SocketOffset.Y=Nuevo ? -43.f : NuevoBrasa ? -52.f : NuevoVado || NuevoGiro ? -34.f : 0.f;
	C->GetMesh()->ClearMorphTargets();
	C->GetMesh()->SetSkeletalMeshAsset(Modelo);
	C->GetMesh()->SetRelativeScale3D(FVector(NuevoGiro ? GiroJE::Talla : 1.f));
	C->GetMesh()->EmptyOverrideMaterials();
	Equipo->VestirArcher(Cual!=0);
	if(NuevoVado) Vado->Vestir();
	if(NuevoGiro) EstadoGiro->Vestir();
	if(NuevoBrasa) EstadoBrasa->Vestir();
	if (Isamu)
	{
		Isamu->SetHiddenInGame(Nuevo);
		C->GetMesh()->SetHiddenInGame(!Nuevo,true);
		PoseIsamu=INDEX_NONE;
	}
	for(auto M : ArmasArcher) if(M) M->SetVisibility(false);
	if(ResplandorArco) ResplandorArco->SetVisibility(false);
	if(FocoUmbral) FocoUmbral->SetVisibility(false);
	ApagarAura();
	FinCenit=0; CargaArco=0; DuracionArco=0; AccionGuardada=EAccionGuardadaFilo::Nada;
	if(Nuevo) ColocarArco();
	if(GetNetMode()==NM_Standalone && C && C->GetController()==GetWorld()->GetFirstPlayerController() && !FString(FCommandLine::Get()).Contains(TEXT("-Prueba")))
	{
		GConfig->SetBool(TEXT("JeanErick.Personaje"),TEXT("Archer"),Nuevo,GGameUserSettingsIni);
		GConfig->SetBool(TEXT("JeanErick.Personaje"),TEXT("Vado"),NuevoVado,GGameUserSettingsIni);
		GConfig->SetBool(TEXT("JeanErick.Personaje"),TEXT("Giro"),NuevoGiro,GGameUserSettingsIni);
		GConfig->SetBool(TEXT("JeanErick.Personaje"),TEXT("Brasa"),NuevoBrasa,GGameUserSettingsIni);
		GConfig->Flush(false,GGameUserSettingsIni);
	}
	UE_LOG(LogTemp,Display,TEXT("PERSONAJE Archer=%d Vado=%d Giro=%d Brasa=%d"),Nuevo,NuevoVado,NuevoGiro,NuevoBrasa);
	return true;
}

void UKitFilo::MostrarVelo(bool Activo)
{
	auto* C=Personaje();
	if(!C || !C->GetMesh()) return;
	auto* M=C->GetMesh();
	if(FrascoHumo) FrascoHumo->SetVisibility(false);
	if(!Activo)
	{
		GestoHumo.Reset();
		M->EmptyOverrideMaterials();
		M->SetVisibility(true);
		return;
	}
	if(!C->IsLocallyControlled() || !VeloHumo)
	{
		M->SetVisibility(false);
		return;
	}
	for(int32 I=0;I<M->GetNumMaterials();++I) M->SetMaterial(I,VeloHumo);
}

// Ondas de Blender. No participan en colisión ni en las búsquedas de blancos.
void UKitFilo::Orla(FVector P,FVector Normal,float Radio,float Duracion,bool Recoger,float Giro)
{
	auto* C=Personaje();
	if(!C || !MallaOrla || !LuzUmbral || Orlas.Num()>=20) return;
	auto* M=NewObject<UStaticMeshComponent>(C);
	M->SetStaticMesh(MallaOrla);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetCanEverAffectNavigation(false);
	M->SetCastShadow(false);
	M->SetMaterial(0,Giro<0 && LuzCenit ? LuzCenit.Get() : LuzUmbral.Get());
	M->SetWorldLocationAndRotation(P,FRotationMatrix::MakeFromZ(Normal).Rotator());
	M->SetWorldScale3D(FVector(Radio*(Recoger ? .01 : .001)));
	M->RegisterComponent();
	FOrla& O=Orlas.AddDefaulted_GetRef();
	O.M=M; O.Radio=Radio; O.Duracion=Duracion; O.Recoger=Recoger; O.Giro=Giro;
}

void UKitFilo::AnimarOrlas(float Dt)
{
	for(int32 I=Orlas.Num()-1;I>=0;--I)
	{
		auto& O=Orlas[I];
		auto* M=O.M.Get();
		O.Tiempo+=Dt;
		if(!M || O.Tiempo>=O.Duracion || !bArcher || EstaMuerto())
		{
			if(M) M->DestroyComponent();
			Orlas.RemoveAtSwap(I);
			continue;
		}
		const float T=O.Tiempo/O.Duracion;
		const float S=.01f*O.Radio*(O.Recoger ? 1.f-T*T : 1.f-FMath::Square(1.f-T));
		M->SetWorldScale3D(FVector(S,S,S*(1.f-T)));
		M->AddLocalRotation(FRotator(0,O.Giro*145.f*Dt/O.Duracion,0));
	}
}

void UKitFilo::MoverManto(float Dt)
{
	auto* C=Personaje();
	if(!C || EstaMuerto()) return;
	const FVector V=C->GetActorRotation().UnrotateVector(C->GetVelocity());
	const float Aire=FinCenit>0 ? .75f : FMath::Clamp(float(-V.Z/1100.),-.18f,.72f);
	const float Meta=FMath::Clamp(float(V.Size2D()/1050.)+Aire,0.f,1.f);
	// Resorte amortiguado por subpasos. La tela sigue subiendo tras frenar el cuerpo.
	for(float T=FMath::Min(Dt,.12f);T>0;)
	{
		const float H=FMath::Min(T,.008f);
		VelManto+=((Meta-VueloManto)*92.f-12.f*VelManto)*H;
		VueloManto+=VelManto*H;
		T-=H;
	}
	SesgoManto=FMath::FInterpTo(SesgoManto,FMath::Clamp(float(-V.Y/750.),-.85f,.85f),Dt,5.f);
	const float K=FMath::Clamp(VueloManto,0.f,1.f);
	auto* M=C->GetMesh();
	// En reposo la tela cuelga pegada a la espalda. Los huesos con física añaden el vaivén.
	M->SetMorphTarget(TEXT("Caida"),1.65f*(1.f-K));
	M->SetMorphTarget(TEXT("Vuelo"),K);
	M->SetMorphTarget(TEXT("Sesgo"),SesgoManto+.11f*FMath::Sin(2.8f*Reloj));
	M->SetMorphTarget(TEXT("Onda"),(.18f+.64f*K)*FMath::Sin(4.1f*Reloj+2.f*K));
	if(bArcher && Reloj>TelaLista && FMath::Abs(VelManto)>2.25f && !EnHumo())
	{
		TelaLista=Reloj+.82f;
		AudioJE::Local(C,TEXT("Eclipse_Seda"),.21f);
	}
}

void UKitFilo::ActualizarAura(float Tiempo)
{
	auto* C=Personaje();
	if(!C || !MallaAura) return;
	const float Entrada=FMath::Clamp(Tiempo/.17f,0.f,1.f);
	for(int I=0; I<2; ++I)
	{
		if(!Aura[I].IsValid())
		{
			auto* M=NewObject<UStaticMeshComponent>(C);
			M->SetStaticMesh(MallaAura);
			M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			M->SetCanEverAffectNavigation(false);
			M->SetCastShadow(false);
			M->SetupAttachment(C->GetRootComponent());
			M->RegisterComponent();
			M->CreateDynamicMaterialInstance(0);
			Aura[I]=M;
		}
		const float Fase=FMath::Frac(Tiempo*1.65f+.25f+I*.5f);
		const float Pulso=FMath::Sin(PI*Fase);
		const float Radio=(.83f+.25f*Fase+.04f*FMath::Sin(Tiempo*22))*(.72f+.28f*Entrada);
		auto* M=Aura[I].Get();
		M->SetRelativeLocationAndRotation(FVector(0,0,-27+58*Fase),FRotator(0,I*73+(I?-76:90)*Tiempo,0));
		M->SetRelativeScale3D(FVector(Radio,Radio,(.84f+.26f*Fase)*Entrada));
		if(auto* Luz=Cast<UMaterialInstanceDynamic>(M->GetMaterial(0)))
			Luz->SetScalarParameterValue(TEXT("Brillo"),Entrada*Pulso*Pulso*(1.55f+.14f*Tiempo));
	}
}

void UKitFilo::ApagarAura()
{
	for(auto& M:Aura) if(M.IsValid()) { M->DestroyComponent(); M.Reset(); }
}

void UKitFilo::TerminarCenit(bool Disparar)
{
	ApagarAura();
	if(FinCenit<=0.f) return;
	auto* Yo=Personaje();
	const float Tiempo=Reloj-FinCenit+5.f;
	FinCenit=0.f;
	SoltarCenit=false;
	if(!Yo) return;
	auto* Mov=Yo->GetCharacterMovement();
	if(Mov->MovementMode==MOVE_None) Mov->SetMovementMode(MOVE_Falling);
	if(auto* A=Yo->GetMesh()->GetAnimInstance(); A && GestoCenit.IsValid())
	{
		if(Disparar) A->Montage_Resume(GestoCenit.Get());
		else A->Montage_Stop(.08f,GestoCenit.Get());
	}
	GestoCenit.Reset();
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("RedCenitQA")))
		UE_LOG(LogTemp,Display,TEXT("CENIT_RED autoridad=%d dispara=%d segundos=%.2f gravedad=%d"),Yo->HasAuthority(),Disparar,Tiempo,Mov->IsFalling());
#endif
	if(!Disparar || !bArcher || EstaMuerto()) return;
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaArcher")))
		UE_LOG(LogTemp,Display,TEXT("CENIT suelta %.3f gravedad=%d"),Tiempo,int(Mov->IsFalling()));
	Ocupado=.19f;
	CdPicada=Enfriamiento(EsperaPicada);
	const FVector Origen=Yo->GetMesh()->GetSocketLocation(TEXT("middle_01_l"));
	const FVector Meta=MiraUmbral(5200);
	const int32 Antes=Saetas.Num();
	CrearSaeta(Origen,Meta,125,3950,5200,0,false);
	if(Saetas.Num()==Antes) return;
	auto& T=Saetas.Last();
	T.Explosiva=true;
	if(auto* M=T.Visual.Get())
	{
		if(Aguja)
		{
			M->SetStaticMesh(Aguja);
			M->SetWorldRotation(FRotationMatrix::MakeFromY(T.Vel.GetSafeNormal()).Rotator());
			M->SetWorldScale3D(FVector(1.2));
			M->SetMaterial(1,Aletas);
		}
		if(LuzCenit) M->SetMaterial(0,LuzCenit);
	}
	if(auto* H=T.Estela.Get())
	{
		H->SetMaterial(0,LuzCenit);
		H->SetWorldRotation(T.Vel.Rotation());
		H->SetWorldScale3D(FVector(4.6,6,6));
	}
	const FVector Dir=(Meta-Origen).GetSafeNormal();
	Orla(Origen,Dir,87,.19f);
	Orla(Origen+Dir*58.,Dir,55,.23f,false,-1);
	FinSueltaVisual=Reloj+.245f;
	AudioJE::Local(Yo,TEXT("Eclipse_Descarga"),.83f);
	AudioJE::Local(Yo,TEXT("Archer_Soltar"),.57f);
}

bool UKitFilo::ArcoGuardado() const
{
	return bPasajero || bEmpujaCarga || ManosOcupadas()>0 || Trabajo.bActivo || GestoActual.IsValid() || RuedaSocial.IsValid();
}

void UKitFilo::ColocarArco()
{
	auto* C=Personaje();
	if(!bArcher || !C || ArmasArcher.Num()!=5) return;
	if(EnHumo() || PreparacionHumo>0.f)
	{
		if(FocoUmbral) FocoUmbral->SetVisibility(false);
		if(FrascoHumo)
		{
			auto* Anim=C->GetMesh()->GetAnimInstance();
			const bool Lanzando=Anim && GestoHumo.IsValid() && Anim->Montage_IsPlaying(GestoHumo.Get());
			const float T=Lanzando ? Anim->Montage_GetPosition(GestoHumo.Get()) : 0.f;
			FrascoHumo->SetVisibility(PreparacionHumo>.06f && T>.045f && T<.45f);
		}
		return;
	}
	const auto R=C->GetActorRotation();
	auto* M=C->GetMesh();
	// El arco es rígido con el puño; la muñeca la coloca FAnimNode_BloqueoPies.
	const FTransform Agarrado=ArcoVisualJE::EnMano(*M);
	const FVector Mano=Agarrado.GetLocation();
	const FVector Der=M->GetSocketLocation(TEXT("middle_01_r"));
	const FVector Pecho=M->GetSocketLocation(TEXT("spine_04"));
	const bool Daga=ManosOcupadas()<2 && (Reloj<HastaDaga || bGuardia || (Combate && Combate->Atacando()));
	// La daga va en la derecha: el arco se queda en la izquierda.
	const bool GuardarArco=ArcoGuardado();
	auto Poner=[this](int32 I,const FVector& P,FRotator Rot,bool Ver)
	{
		ArmasArcher[I]->SetVisibility(Ver);
		if(Ver) ArmasArcher[I]->SetWorldLocationAndRotation(P,Rot);
	};
	const FVector Arriba=FVector::UpVector;
	const FVector Izquierda=-C->GetActorRightVector();
	const FVector Direccion=(Mano-Der).GetSafeNormal(UE_SMALL_NUMBER,R.Vector());
	const double Retorno=(!Tensando && !GuardarArco) ? FMath::SmoothStep(0.,.19,double(FinSueltaVisual-Reloj)) : 0.;
	const FQuat Tiro=FRotationMatrix::MakeFromXZ(Direccion,Arriba+Izquierda*.045).ToQuat();
	// No tensar la cuerda a través del pecho mientras se levantan los brazos.
	const double Apertura=FVector::Distance(Mano,Pecho);
	const bool Cenit=FinCenit>0;
	const bool Apuntando=Tensando || Cenit;
	const double Tension=Apuntando && !GuardarArco ? FMath::SmoothStep(24.,47.,Apertura) : 0.;
	ArcoApuntado=GuardarArco ? 0.f : float(FMath::Max(Tension,Retorno));
	// Al soltar, el arco vuelve al puño desde la última puntería sin perseguir la mano derecha.
	if(Tension>0.) GiroSuelta=Agarrado.GetRotation().Inverse()*Tiro;
	const FQuat EnMano=Agarrado.GetRotation()*FQuat::Slerp(FQuat::Identity,GiroSuelta,ArcoApuntado);
	const FVector Cadera=M->GetSocketLocation(TEXT("pelvis"));
	const FVector Espina=(Pecho-Cadera).GetSafeNormal(UE_SMALL_NUMBER,Arriba);
	const FVector Atras=FVector::CrossProduct(Espina,C->GetActorRightVector()).GetSafeNormal();
	// El carcaj sobresale de la capa. El arco se sujeta por fuera, en diagonal.
	// Sentado, el extremo inferior debe librar el lateral de la caja.
	const FVector Espalda=Pecho+Atras*49.+Espina*(bPasajero ? 19. : 2.);
	const FVector EjeGuardado=(Espina+Izquierda*(bPasajero ? 1.85 : 1.32)-Atras*.37).GetSafeNormal();
	const FRotator Giro=GuardarArco ? FRotationMatrix::MakeFromZX(EjeGuardado,Izquierda).Rotator() : EnMano.Rotator();
	const FVector Centro=GuardarArco ? Espalda : Mano;
	Poner(0,Centro,Giro,true);
	// El mango cruza la palma, igual que la katana de Filo: el centro queda dentro del puño.
	const FTransform Puno=M->GetSocketTransform(TEXT("hand_r"));
	const FVector EjeDaga=Puno.TransformVectorNoScale(UComponenteEquipoJE::AgarreEje);
	Poner(1,Daga ? Puno.TransformPosition(FVector(-7.2,3.9,-.3))+EjeDaga*5. : ArcoVisualJE::DagaEnCintura(*M,R),
		Daga ? FRotationMatrix::MakeFromXZ(EjeDaga,Puno.TransformVectorNoScale(UComponenteEquipoJE::AgarreArriba)).Rotator()
		     : FRotator(-68,R.Yaw+180,0),true);
	const FVector Nudo=FMath::Lerp(ArcoVisualJE::Nudo(Centro,Giro),Der,Tension);
	for(int32 I=3;I<5;I++)
	{
		const FVector Extremo=ArcoVisualJE::Punta(Centro,Giro,I==3);
		Poner(I,Extremo,(Extremo-Nudo).Rotation(),true);
		ArmasArcher[I]->SetWorldScale3D(FVector((Extremo-Nudo).Size()/100.,1.25,1.25));
	}
	// -PruebaArco: separación de la cuerda con el antebrazo izquierdo y el torso.
	static const bool bMedirArco=FParse::Param(FCommandLine::Get(),TEXT("PruebaArco"));
	static double SiguienteArco=0;
	if(bMedirArco && Reloj>SiguienteArco)
	{
		SiguienteArco=Reloj+.1;
		const FVector Codo=M->GetSocketLocation(TEXT("lowerarm_l")), Muneca=M->GetSocketLocation(TEXT("hand_l"));
		double Brazo=1e6, Torso=1e6;
		for(const bool bSube : {true,false})
		{
			const FVector E=ArcoVisualJE::Punta(Centro,Giro,bSube);
			FVector A,B;
			FMath::SegmentDistToSegment(E,Nudo,Codo,Muneca,A,B);
			Brazo=FMath::Min(Brazo,FVector::Distance(A,B));
			FMath::SegmentDistToSegment(E,Nudo,Cadera,Pecho,A,B);
			Torso=FMath::Min(Torso,FVector::Distance(A,B));
		}
		UE_LOG(LogTemp,Display,TEXT("ARCO_CUERDA t=%.2f brazo=%.1f torso=%.1f tension=%.2f espalda=%d aire=%d vel=%.0f"),Reloj,Brazo,Torso,Tension,int(GuardarArco),int(C->GetCharacterMovement()->IsFalling()),C->GetVelocity().Size2D());
	}
	// La flecha local mide 70 cm desde el culatín hasta el origen.
	const FVector EjeFlecha=(Centro-Nudo).GetSafeNormal(UE_SMALL_NUMBER,Direccion);
	const double Largo=FMath::Max(76.,FVector::Distance(Centro,Nudo)+21.);
	const bool Grande=Cenit && Aguja;
	const double Longitud=Grande ? 210. : Largo;
	const double Grosor=1.+CargaArco*.6;
	UStaticMesh* Forma=Grande ? Aguja.Get() : FlechaNormal.Get();
	if(ArmasArcher[2]->GetStaticMesh()!=Forma)
	{
		ArmasArcher[2]->EmptyOverrideMaterials();
		ArmasArcher[2]->SetStaticMesh(Forma);
		if(Grande) ArmasArcher[2]->SetMaterial(1,Aletas);
	}
	if(LuzCenit && LuzUmbral) ArmasArcher[2]->SetMaterial(0,Cenit ? LuzCenit.Get() : (bFuego ? LuzFuego.Get() : LuzRayo.Get()));
	ArmasArcher[2]->SetWorldScale3D(Grande ? FVector(1.05) : FVector(Longitud/70.,Grosor,Grosor));
	const FRotator Pose=Grande ? (FQuat(EjeFlecha,Reloj*3.f)*FRotationMatrix::MakeFromY(EjeFlecha).ToQuat()).Rotator() : EjeFlecha.Rotation();
	Poner(2,Nudo+EjeFlecha*Longitud,Pose,Tension>.65);
	// El foco se contrae sobre la flecha con la tension real. No invade el centro de la mira.
	if(FocoUmbral && MatFoco)
	{
		const bool Mostrar=Apuntando && (Cenit || DuracionArco>.12f) && !GuardarArco && !EstaMuerto();
		if(Mostrar && !FocoUmbral->IsVisible() && FParse::Param(FCommandLine::Get(),TEXT("PruebaArcher")))
			UE_LOG(LogTemp,Display,TEXT("FOCO_UMBRAL cenit=%d"),int(Cenit));
		FocoUmbral->SetVisibility(Mostrar);
		if(Mostrar)
		{
			const float Potencia=Cenit ? 2.f : CargaArco;
			const float Tam=Cenit ? 1.7f : 1.25f;
			const FVector EjeVista=C->GetBaseAimRotation().Vector();
			FocoUmbral->SetWorldLocationAndRotation(Centro+EjeFlecha*(Cenit ? 32. : 10.),FRotationMatrix::MakeFromZ(EjeVista).Rotator());
			FocoUmbral->SetWorldScale3D(FVector(Tam,Tam,1));
			MatFoco->SetScalarParameterValue(TEXT("Fuerza"),Potencia);
		}
	}
	if(ResplandorArco)
	{
		const float Flash=GuardarArco || Tensando ? 0.f : FMath::SmoothStep(.14f,.245f,float(FinSueltaVisual-Reloj));
		ResplandorArco->SetVisibility(Apuntando || Flash>0.f);
		if(Apuntando || Flash>0.f)
		{
			ResplandorArco->SetWorldLocation((Mano+Der)*.5+FVector(0,0,14));
			ResplandorArco->SetLightColor(Cenit ? FLinearColor(.36f,.038f,1.f) :
				bFuego ? FLinearColor(1,.16f,.02f) : FLinearColor(.03f,.51f,1));
			ResplandorArco->SetIntensity(Cenit ? 1770.f+490.f*FMath::Sin(14.f*Reloj) : 85+625*FMath::Square(CargaArco)+1750*Flash);
		}
	}
}

// Apuntar desde la cámara y salir de la mano evita el desfase de la vista de hombro.
// El HUD usa la misma adquisición que la suelta. Coordenadas normalizadas para cualquier DPI.
bool UKitFilo::IndicadoresArcher(FVector2D& Blanco,FVector2D& Especial,bool& Lluvia,bool& Tapado) const
{
	Tapado=false;
	auto* C=Personaje();
	auto* PC=C ? Cast<APlayerController>(C->GetController()) : nullptr;
	if(!bArcher || !PC || PC->GetViewTarget()!=C || EstaMuerto() || ManosOcupadas()>0) return false;
	int32 X,Y;
	PC->GetViewportSize(X,Y);
	if(auto* LP=PC->GetLocalPlayer()){ X=FMath::RoundToInt(X*LP->Size.X); Y=FMath::RoundToInt(Y*LP->Size.Y); }
	if(X<=0 || Y<=0) return false;
	auto Proyectar=[&](FVector P,FVector2D& Salida)
	{
		FVector2D Pixel;
		if(PC->ProjectWorldLocationToScreen(P,Pixel,true) && Pixel.X>0 && Pixel.Y>0 && Pixel.X<X && Pixel.Y<Y)
			Salida=FVector2D(Pixel.X/X,Pixel.Y/Y);
	};
	bool Adquirido=false;
	const FVector Meta=MiraUmbral(FinCenit>0 ? 5200 : 6200,&Adquirido);
	// La cámara mira por encima del hombro. Comprobar también la salida real
	// de la flecha desde la mano, con el radio que usa VolarSaetas.
	if(Tensando || FinCenit>0)
	{
		const FVector Mano=C->GetMesh()->GetSocketLocation(TEXT("middle_01_l"));
		FHitResult H;
		const FCollisionQueryParams Q(SCENE_QUERY_STAT(LineaArcher),false,C);
		if(GetWorld()->SweepSingleByChannel(H,Mano,Meta,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(3.f),Q)
			&& !Cast<AEnemigoJE>(H.GetActor()))
		{
			const bool Cerca=H.Distance<130.f && H.ImpactNormal.Z<.65;
			// Al rozar el suelo el barrido toca antes que el rayo de cámara.
			// Solo comparar el recorrido completo si hay un enemigo en la mira.
			const bool Antes=Adquirido && FVector::Dist(H.Location,Meta)>12.;
			Tapado=Cerca || Antes;
			if(Tapado)
			{
				// Un enemigo a quemarropa puede interceptar la flecha antes de la pared.
				for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
				{
					FVector A,B,P,S;
					float Radio;
					if(!It->EstaVivo() || !It->CuerpoGolpeJE(A,B,Radio)) continue;
					FMath::SegmentDistToSegmentSafe(Mano,H.Location,A,B,P,S);
					if(FVector::Dist(P,S)<=Radio+7.) { Tapado=false; break; }
				}
			}
		}
	}
	if(Adquirido && !Tapado) Proyectar(Meta,Blanco);
	Lluvia=bMarcaLluvia;
	if(Reloj<FinIndicador) Proyectar(DestinoEspecial,Especial);
	return true;
}

bool UKitFilo::BlancoVisual(FVector& Punto) const
{
	if(!bArcher || (!Tensando && FinCenit<=0) || !Personaje() || !Personaje()->GetController()) return false;
	Punto=MiraUmbral(FinCenit>0 ? 5200 : 6200);
	return true;
}

FVector UKitFilo::MiraUmbral(float Alcance,bool* Adquirido) const
{
	auto* C=Personaje();
	FVector O; FRotator R;
	C->GetController()->GetPlayerViewPoint(O,R);
	FHitResult H;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(MiraUmbral),false,C);
	FVector Fin=O+R.Vector()*(Alcance+FVector::Dist(O,C->GetActorLocation()));
	if(GetWorld()->LineTraceSingleByChannel(H,O,Fin,ECC_Visibility,Q)) Fin=H.ImpactPoint;
	double Mejor=(Fin-O).Size();
	FVector Punto=Fin;
	for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
	{
		FVector A,B,P,S; float Radio;
		if(!It->EstaVivo() || !It->CuerpoGolpeJE(A,B,Radio)) continue;
		FMath::SegmentDistToSegmentSafe(O,Fin,A,B,P,S);
		const double Dist=(P-O).Size();
		if(Dist<Mejor && (P-S).Size()<=Radio+11 && FVector::DotProduct(P-C->GetActorLocation(),R.Vector())>0)
		{ Mejor=Dist; Punto=(A+B)*.5; if(Adquirido) *Adquirido=true; }
	}
	return Punto;
}

void UKitFilo::CrearSaeta(FVector Desde,FVector Hasta,float Fuerza,float Rapidez,float Alcance,float Retardo,bool Hoja)
{
	auto* C=Personaje();
	const FVector Dir=(Hasta-Desde).GetSafeNormal();
	if(Dir.IsNearlyZero()) return;
	auto* M=NewObject<UStaticMeshComponent>(C);
	M->SetStaticMesh(Hoja ? ArmasArcher[1]->GetStaticMesh() : FlechaNormal);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetCastShadow(false);
	auto* Luz=Hoja ? LuzUmbral.Get() : (bFuego ? LuzFuego.Get() : LuzRayo.Get());
	if(Luz) M->SetMaterial(0,Luz);
	M->SetWorldScale3D(Hoja ? FVector(1.9,1.85,2.2) : FVector(1.75,1.8,1.8));
	M->SetWorldLocationAndRotation(Desde,Dir.Rotation());
	M->RegisterComponent();
	auto& T=Saetas.AddDefaulted_GetRef();
	T.Fuego=bFuego;
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("RedTempestadQA")) || FParse::Param(FCommandLine::Get(),TEXT("ArcoCargaQA")))
		UE_LOG(LogTemp,Display,TEXT("SAETA_RED autoridad=%d fuego=%d poder=%.0f"),int(C->HasAuthority()),int(T.Fuego),Fuerza);
#endif
	if(Hoja && MallaAura)
	{
		auto* Velo=NewObject<UStaticMeshComponent>(C);
		Velo->SetStaticMesh(MallaAura);
		Velo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Velo->SetCanEverAffectNavigation(false);
		Velo->SetCastShadow(false);
		Velo->SetupAttachment(M);
		Velo->SetAbsolute(false,true,true);
		Velo->SetRelativeLocation(FVector(11,0,0));
		Velo->SetRelativeScale3D(FVector(.19,.19,.44));
		Velo->RegisterComponent();
		if(auto* Mat=Velo->CreateDynamicMaterialInstance(0)) Mat->SetScalarParameterValue(TEXT("Brillo"),1.46f);
		Velo->SetWorldRotation(FRotationMatrix::MakeFromZ(-Dir).Rotator());
		T.VeloDaga=Velo;
	}
	if(Luz)
	{
		auto* Halo=NewObject<UStaticMeshComponent>(C);
		Halo->SetStaticMesh(ArmasArcher[4]->GetStaticMesh());
		Halo->SetMaterial(0,Luz);
		Halo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Halo->SetCastShadow(false);
		Halo->SetupAttachment(M);
		Halo->SetRelativeLocation(FVector(Hoja ? 36.f:0.f,0,0));
		Halo->SetRelativeScale3D(Hoja ? FVector(.68,3.6,3.6) : FVector(1.16,1.9,1.9));
		Halo->RegisterComponent();
		T.Estela=Halo;
	}
	T.Visual=M; T.Vel=Dir*Rapidez; T.Dano=Fuerza; T.Vida=Alcance/Rapidez; T.Espera=Retardo; T.Hoja=Hoja;
}

void UKitFilo::VolarSaetas(float Dt)
{
	for(int32 I=Saetas.Num()-1;I>=0;--I)
	{
		auto& T=Saetas[I];
		auto* M=T.Visual.Get();
		if(!M || !bArcher || EstaMuerto())
		{
			if(T.Estela.IsValid()) T.Estela->DestroyComponent();
			if(T.VeloDaga.IsValid()) T.VeloDaga->DestroyComponent();
			if(M) M->DestroyComponent();
			Saetas.RemoveAtSwap(I); continue;
		}
		if(T.Hoja && T.Estela.IsValid())
		{
			const float Ancho=3.9f+1.1f*FMath::Sin(Reloj*22+I);
			T.Estela->SetRelativeScale3D(FVector(.68,Ancho,Ancho));
			if(auto* Velo=T.VeloDaga.Get())
			{
				const FQuat Eje=FRotationMatrix::MakeFromZ(-T.Vel).ToQuat();
				Velo->SetWorldRotation(Eje*FQuat(FVector::UpVector,Reloj*7.+I));
				Velo->SetWorldScale3D(FVector(.17+.01*Ancho,.17+.01*Ancho,.45));
			}
			if(T.Espera>0 && T.Espera<=Dt) Orla(M->GetComponentLocation(),T.Vel.GetSafeNormal(),52,.23f);
		}
		if(T.Marca.IsValid() && T.Marca->EstaVivo() && T.Espera>0)
		{
			FVector Base,Punta; float Radio;
			if(T.Marca->CuerpoGolpeJE(Base,Punta,Radio))
			{
				const FVector Delta=(Base+Punta)*.5-M->GetComponentLocation();
				if(Delta.Size()<700)
				{
					T.Vel=Delta.GetSafeNormal()*T.Vel.Size();
					M->SetWorldRotation(T.Vel.Rotation());
				}
			}
		}
		const float Paso=FMath::Min(T.Vida,FMath::Max(0.f,Dt-T.Espera));
		T.Espera=FMath::Max(0.f,T.Espera-Dt);
		if(Paso<=0) continue;
		const FVector A=M->GetComponentLocation(), B=A+T.Vel*Paso;
		if(!T.Hoja && !T.bSono) { AudioJE::Mundo(M,TEXT("Archer_Vuelo"),B,.38f); T.bSono=true; }
		FCollisionQueryParams Q(SCENE_QUERY_STAT(VueloUmbral),false,Personaje());
		FHitResult Hit;
		bool Impacto=GetWorld()->SweepSingleByChannel(Hit,A,B,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(3.f),Q);
		FVector Contacto=Impacto ? Hit.Location : B;
		AEnemigoJE* Blanco=nullptr;
		// Limitar el segmento a la primera pared y buscar la entrada en cada cápsula.
		const FVector Limite=Contacto;
		double Mejor=1.;
		for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
		{
			FVector E,F,P,S; float Radio;
			if(!It->EstaVivo() || !It->CuerpoGolpeJE(E,F,Radio)) continue;
			FMath::SegmentDistToSegmentSafe(A,Limite,E,F,P,S);
			const double R2=FMath::Square(Radio+7.);
			if(FVector::DistSquared(P,S)>R2) continue;
			double Inicio=0., Fin=FVector::Dist(A,P)/FMath::Max(FVector::Dist(A,Limite),.001);
			for(int32 J=0;J<9;++J)
			{
				const double Mitad=(Inicio+Fin)*.5;
				const FVector X=FMath::Lerp(A,Limite,Mitad);
				if(FVector::DistSquared(X,FMath::ClosestPointOnSegment(X,E,F))<=R2) Fin=Mitad;
				else Inicio=Mitad;
			}
			if(Fin<=Mejor)
			{
				Mejor=Fin;
				Blanco=*It;
				Contacto=FMath::Lerp(A,Limite,Fin);
				Impacto=true;
			}
		}
		T.Vida-=Paso;
		M->SetWorldLocation(Contacto);
		if(Impacto)
		{
			if(!T.Explosiva && !T.Hoja)
			{
				AudioJE::Mundo(M,TEXT("Eclipse_Chispa"),Contacto,.31f);
				Orla(Contacto,T.Vel.GetSafeNormal(),47,.15f,false,-1);
			}
			if(T.Explosiva)
				EstallarCenit(Contacto,Blanco,T.Dano);
			else if(Blanco)
			{
				// El impacto tardío no debe detener los pies ni la siguiente acción del arquero.
				const FGameplayTag Tipo=T.Hoja ? EtiquetasJE::Ataque_Habilidad.GetTag() : EtiquetasJE::Ataque_Ligero.GetTag();
				const float Hecho=Combate ? Combate->GolpeDirecto(Blanco,T.Dano,Tipo,0,0,FImpactoJE(),A,false,&Contacto)
					: ULibreriaCombateJE::AplicarDano(Blanco,ULibreriaCombateJE::CalcularDano(GetOwner(),T.Dano,Tipo,A));
				if(Hecho>0 || !GetOwner()->HasAuthority())
				{
					if(T.Aturde)
					{
						if(GetOwner()->HasAuthority())
						{
							Blanco->Aturdir(Tempestad::Aturdimiento);
							if(Blanco->EstaAturdido())
							{
								BlancoAturdido=Blanco;
								FinConfirmacionAturde=Reloj+Tempestad::Aturdimiento;
							}
						}
						Orla(Contacto,FVector::UpVector,72,.23f);
					}
					else if(T.Hoja || T.Fuego) Herir(Blanco,!T.Hoja);
					else Encadenar(Blanco,Contacto,T.Dano);
				}
				if(Hecho>0)
					AudioJE::Mundo(M,Blanco->TieneCoraza() ? TEXT("Archer_Coraza") : TEXT("Archer_Carne"),Contacto,T.Hoja ? .23f : .68f);
			}
			else
			{
				AudioJE::Mundo(M,TEXT("Archer_Piedra"),Contacto,T.Hoja ? .23f : .68f);
				AEfectoTajo::Crear(GetWorld(),Contacto,T.Vel.Rotation()+FRotator(0,0,50),42.f,FLinearColor(.62f,.12f,2.f),.13f,false,3.f);
			}
			if(FParse::Param(FCommandLine::Get(),TEXT("PruebaArcher")))
				UE_LOG(LogTemp,Display,TEXT("UMBRAL impacto %s poder %.1f"),*GetNameSafe(Blanco),T.Dano);
		}
		if(Impacto || T.Vida<=0)
		{
			if(T.Estela.IsValid()) T.Estela->DestroyComponent();
			if(T.VeloDaga.IsValid()) T.VeloDaga->DestroyComponent();
			if(!T.Explosiva && !T.Hoja && !Blanco && Hit.IsValidBlockingHit() && Hit.ImpactNormal.Z>.6
				&& T.Vel.Z<0 && Hit.GetComponent() && M->GetStaticMesh())
			{
				// Usar el extremo delantero de la malla y seguir plataformas móviles.
				const double Punta=M->GetStaticMesh()->GetBoundingBox().Max.X*M->GetComponentScale().X;
				const FVector Pos=Hit.ImpactPoint-T.Vel.GetSafeNormal()*(Punta-5.);
				if(Clavadas.Num()<10) Clavadas.Add(M);
				else
				{
					auto& Hueco=Clavadas[SiguienteClavada];
					if(Hueco.IsValid()) Hueco->DestroyComponent();
					Hueco=M;
					SiguienteClavada=(SiguienteClavada+1)%10;
				}
				M->SetWorldLocation(Pos);
				M->AttachToComponent(Hit.GetComponent(),FAttachmentTransformRules::KeepWorldTransform);
			}
			else M->DestroyComponent();
			Saetas.RemoveAtSwap(I);
		}
	}
}

void UKitFilo::EstallarCenit(const FVector& Punto,AEnemigoJE* Directo,float Dano)
{
	constexpr float Radio=320.f;
	const FGameplayTag Tipo=EtiquetasJE::Ataque_Habilidad.GetTag();
	int32 Afectados=0;
	for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
	{
		FVector Base,Punta; float R;
		if(!It->EstaVivo() || !It->CuerpoGolpeJE(Base,Punta,R)) continue;
		const FVector Destino=FMath::ClosestPointOnSegment(Punto,Base,Punta);
		const float Dist=FMath::Max(0.f,float(FVector::Dist(Destino,Punto))-R);
		if(Dist>Radio) continue;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(Cenit),false,Personaje());
		Q.AddIgnoredActor(*It);
		if(*It!=Directo && GetWorld()->LineTraceTestByChannel(Punto,Destino,ECC_Visibility,Q)) continue;
		const float Poder=Dano*(1.f-.65f*Dist/Radio);
		const float Hecho=Combate ? Combate->GolpeDirecto(*It,Poder,Tipo,0,0,FImpactoJE(),Punto,false,&Destino)
			: ULibreriaCombateJE::AplicarDano(*It,ULibreriaCombateJE::CalcularDano(GetOwner(),Poder,Tipo,Punto));
		if(Hecho>0) ++Afectados;
	}
	AudioJE::Mundo(Personaje(),TEXT("Eclipse_Nova"),Punto,1.f);
	Orla(Punto,FVector::UpVector,Radio,.39f);
	Orla(Punto,FVector(.4,.2,1),Radio*.69f,.26f,false,-1.f);
	Orla(Punto,FVector(0,1,.12),Radio*.56f,.31f);
	for(int32 J=0;J<9;++J)
		AEfectoTajo::Crear(GetWorld(),Punto,FRotator(25+J*6,40*J,88),110+13*J,FLinearColor(6,2,12),.18f,false,5.f);
	AEfectoNiebla::Crear(GetWorld(),Punto,1.85f,.68f,12,true);
	for(int32 J=0;J<6;++J)
		AEfectoTajo::Crear(GetWorld(),Punto,FRotator(0,J*60.f,J%2 ? 55.f : 8.f),Radio*.78f,FLinearColor(3.f,.6f,9.f),.29f,true,10.f);
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaArcher")))
		UE_LOG(LogTemp,Display,TEXT("CENIT impacto afectados=%d"),Afectados);
}

void UKitFilo::DispararArcher()
{
	auto* C=Personaje();
	const FVector Pos=C->GetMesh()->GetSocketLocation(TEXT("middle_01_l"));
	const FVector Meta=MiraUmbral(6200);
	AudioJE::Local(C,TEXT("Archer_Soltar"),.65f);
	// Una suelta temprana todavía no ha alcanzado el anclaje de la cuerda.
	if(DuracionArco>=.46f && TocarAnim(AnimSoltarArco,1.f,.025f,.10f))
		FinSueltaVisual=Reloj+.245f;
	AudioJE::Local(C,TEXT("Eclipse_Silbido"),.33f+.19f*CargaArco);
	Orla(Pos,(Meta-Pos).GetSafeNormal(),24+33*CargaArco,.14f);
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("RedPausaQA")))
		UE_LOG(LogTemp,Display,TEXT("TIRO_PAUSA autoridad=%d menu=%d"),GetOwner()->HasAuthority(),UInterfazJE::HayMenu(this));
#endif
	CrearSaeta(Pos,Meta,FlechaBase+58*CargaArco,2450+1050*CargaArco,6200,0,false);
	AEfectoTajo::Crear(GetWorld(),Pos,(Meta-Pos).Rotation(),48.f,FLinearColor(.42f,.07f,2.f),.17f,true,4.f);
	Ocupado=.28f;
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaArcher")))
		UE_LOG(LogTemp,Display,TEXT("UMBRAL disparo %.2f"),CargaArco);
}

#include "Tempestad.inl"

void UKitFilo::ForjaUmbral(bool Paso,bool Lluvia,bool Aereo)
{
	auto* C=Personaje();
	if(!C || Ocupado>0 || bGuardia || EstaMuerto() || (Combate && Combate->Ocupado())) return;
	const FVector Centro=C->GetActorLocation();
	const FVector Meta=MiraUmbral(3000);
	if(Paso && CdPaso<=0)
	{
		MirarComoLaCamara();
		const bool Atras=C->IsLocallyControlled() ? PideRetroceso() : (EntradaRed&128)!=0;
		const FVector D=FRotator(0,C->GetControlRotation().Yaw,0).Vector()*(Atras ? -1. : 1.);
		if(!SaltarUmbral(D)) return;
		DestinoEspecial=Meta; FinIndicador=Reloj+.52f; bMarcaLluvia=false;
		TocarAnim(AnimRepliegue,1.f,.035f,.095f);
		AudioJE::Local(C,TEXT("Eclipse_Impulso"),.74f);
		Orla(Centro,D,101,.29f);
		const int32 Antes=Saetas.Num();
		CrearSaeta(Centro+FVector(0,0,32),Meta,Tempestad::DanoPaso,3300,3000,.04f,true);
		if(Saetas.Num()>Antes) Saetas.Last().Aturde=true;
		CdPaso=Enfriamiento(EsperaPaso); Invulnerable=.3f; bVentanaEsquiva=false; Ocupado=.35f;
	}
	else if(Lluvia && CdCirculo<=0)
	{
		MirarComoLaCamara();
		FVector Foco=Centro+(Meta-Centro).GetClampedToMaxSize(2700);
		AEnemigoJE* Marca=nullptr;
		FCollisionQueryParams Libre(SCENE_QUERY_STAT(MarcaUmbral),false,C);
		double Mejor=.955;
		FVector O; FRotator R;
		C->GetController()->GetPlayerViewPoint(O,R);
		for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
		{
			FVector A,B; float Radio;
			if(!It->EstaVivo() || !It->CuerpoGolpeJE(A,B,Radio)) continue;
			const FVector Medio=(A+B)*.5;
			const double Punto=FVector::DotProduct((Medio-O).GetSafeNormal(),R.Vector());
			if(Punto>Mejor && FVector::Dist(Centro,Medio)<2700 && FVector::DotProduct(Medio-Centro,R.Vector())>0
				&& !GetWorld()->LineTraceTestByChannel(Centro,Medio,ECC_Visibility,Libre))
			{ Foco=Medio; Marca=*It; Mejor=Punto; }
		}
		FHitResult Muro;
		const FVector Eje=(Foco-Centro).GetSafeNormal();
		if(GetWorld()->LineTraceSingleByChannel(Muro,Centro,Foco,ECC_Visibility,Libre))
		{
			Foco=Muro.ImpactPoint+Muro.ImpactNormal*45;
			Marca=nullptr;
		}
		while(FVector::DotProduct(Foco-Centro,Eje)>90 &&
			(GetWorld()->OverlapBlockingTestByChannel(Foco,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(32),Libre)
			|| GetWorld()->LineTraceTestByChannel(Centro,Foco,ECC_Visibility,Libre)))
		{
			Foco-=Eje*24;
			Marca=nullptr;
		}
		if(FVector::DotProduct(Foco-Centro,Eje)<=90)
		{
			AudioJE::Interfaz(this,TEXT("Error"));
			Mensaje(TEXT("Cielo roto necesita espacio"),FLinearColor(1,.56f,.18f),1.4f);
			return;
		}
		DestinoEspecial=Foco; FinIndicador=Reloj+1.05f; bMarcaLluvia=true;
		TocarAnim(AnimCielo,1.27f,.04f,.12f);
		AudioJE::Local(C,TEXT("Archer_Cielo"),.48f);
		AudioJE::Mundo(C,TEXT("Eclipse_Raudal"),Foco,.68f);
		Orla(Foco+FVector(0,0,160),FVector::UpVector,224,.46f,true);
		Orla(Foco+FVector(0,0,12),FVector::UpVector,147,.65f,false,-1.f);
		for(int32 I=0;I<Tempestad::Hojas;++I)
		{
			const float Ang=I*2*PI/Tempestad::Hojas;
			const FVector Lado(FMath::Cos(Ang),FMath::Sin(Ang),0);
			FVector P=Foco+Lado*213+FVector(0,0,380);
			const FVector Dest=Foco+Lado*(I%3==0 ? 0 : 112);
			FHitResult H;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(LluviaUmbral),false,C);

			if(GetWorld()->LineTraceSingleByChannel(H,Foco,P,ECC_Visibility,Q)) P=H.ImpactPoint+H.ImpactNormal*12;
			const int32 Index=Saetas.Num();
			CrearSaeta(P,Dest,Tempestad::DanoLluvia,2220,730,.34f+I*.059f,true);
			if(Marca && I%2==0 && Saetas.IsValidIndex(Index)) Saetas[Index].Marca=Marca;
		}
		CdCirculo=Enfriamiento(Tempestad::RecargaLluvia); Ocupado=.48f;
	}
	else if(Aereo && CdPicada<=0)
	{
		MirarComoLaCamara();
		if(auto* A=C->GetMesh()->GetAnimInstance(); A && AnimCenit)
			GestoCenit=A->PlaySlotAnimationAsDynamicMontage(AnimCenit,TEXT("DefaultSlot"),.035f,.1f,1.f);
		FinCenit=Reloj+5.f;
		SoltarCenit=false;
		PulsoCenit=0;
		C->GetCharacterMovement()->StopMovementImmediately();
		C->GetCharacterMovement()->DisableMovement();
		AudioJE::Local(C,TEXT("Eclipse_Ascenso"),.76f);
		Orla(Centro-FVector(0,0,63),FVector::UpVector,118,.34f);
		CdPicada=Enfriamiento(EsperaPicada); Ocupado=.35f;
	}
	else return;
	Avisar(EtiquetasJE::Evento_UsarHabilidad);
	AEfectoNiebla::Crear(GetWorld(),Centro,.33f,.42f,5);
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaArcher"))) UE_LOG(LogTemp,Display,TEXT("UMBRAL habilidad %d %d %d"),Paso,Lluvia,Aereo);
}


void UKitFilo::AccionesArcher(float Dt,bool Libre,bool Flecha,bool Cuchillo,bool Cancelar)
{
	auto* C=Personaje();
	const bool Puede=Libre && TiempoCirculo<=0 && !bGuardia && !Cancelar && !(Combate && Combate->Ocupado());
	if(Tensando && (!Puede || !Flecha || Cuchillo))
	{
		Tensando=false;
		if(CuerdaArco.IsValid()) CuerdaArco->FadeOut(.032f,0.f);
		if(auto* Anim=C->GetMesh()->GetAnimInstance();Anim && PoseTiro.IsValid()) Anim->Montage_Stop(.12f,PoseTiro.Get());
		#if !UE_BUILD_SHIPPING
		if(FParse::Param(FCommandLine::Get(),TEXT("ArcoCargaQA")))
			UE_LOG(LogTemp,Display,TEXT("ARCO_CARGA autoridad=%d manos=%d t=%.2f"),C->HasAuthority(),ManosOcupadas(),Reloj);
#endif
		if(Puede && !Cuchillo && !ManosOcupadas()) DispararArcher();
		CargaArco=0;
	}
	if(Puede && Ocupado<=0)
	{
		if(Cuchillo && !bF)
		{
			MirarComoLaCamara();
			AudioJE::Local(C,TEXT("Archer_Daga"),.48f);
			Ocupado=.41f; HastaDaga=Reloj+.62f;
			if(!TocarAnim(AnimDaga,1.65f,.035f,.115f)) TocarAnim(AnimCortes[0],1.65f);
			Despues(.14f,[this](){
				ACharacter* Yo=Personaje();
				if(!Yo || !bArcher || EstaMuerto() || ManosOcupadas()==2) return;
				AudioJE::Local(Yo,TEXT("Eclipse_Acero"),.58f);
				AEfectoTajo::Crear(GetWorld(),Yo->GetActorLocation()+Yo->GetActorForwardVector()*64.,Yo->GetActorRotation()+FRotator(0,0,32),112,FLinearColor(2,.25,6),.16f,true,5.f);
				FCollisionQueryParams Q(SCENE_QUERY_STAT(DagaArcher),false,Yo);
				for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
				{
					FVector A,B; float Radio;
					if(!It->EstaVivo() || !It->CuerpoGolpeJE(A,B,Radio)) continue;
					const FVector Punto=FMath::ClosestPointOnSegment(Yo->GetActorLocation(),A,B);
					const FVector Delta=Punto-Yo->GetActorLocation();
					if(Delta.Size()>106+Radio || FVector::DotProduct(Delta.GetSafeNormal2D(),Yo->GetActorForwardVector())<.47) continue;
					if(!GetWorld()->LineTraceTestByChannel(Yo->GetActorLocation(),Punto,ECC_Visibility,Q))
					{
						const bool Espalda=FVector::DotProduct(It->GetActorForwardVector().GetSafeNormal2D(),Delta.GetSafeNormal2D())>.5;
						const float Fuerza=Tempestad::Daga*(Espalda ? 2.f : 1.f);
						const auto Tipo=EtiquetasJE::Ataque_Ligero.GetTag();
						const float Hecho=Combate ? Combate->GolpeDirecto(*It,Fuerza,Tipo,0,0,FImpactoJE(),Yo->GetActorLocation(),true)
							: ULibreriaCombateJE::AplicarDano(*It,ULibreriaCombateJE::CalcularDano(Yo,Fuerza,Tipo,Yo->GetActorLocation()));
						if(Espalda && (Hecho>0 || !Yo->HasAuthority()))
						{
							Herir(*It,false);
							if(Hecho>0) FinConfirmacionEspalda=Reloj+1.25f;
						}
						if(FParse::Param(FCommandLine::Get(),TEXT("PruebaArcher"))) UE_LOG(LogTemp,Display,TEXT("ARCHER daga impacto"));
					}
				}
			});
		}
		else if(Flecha && !Tensando && !Cancelar && !Cuchillo)
		{
			CuerdaArco=AudioJE::Tensar(C);
			Tensando=true; DuracionArco=0;
			HastaDaga=0;
			if(auto* Anim=C->GetMesh()->GetAnimInstance())
				PoseTiro=Anim->PlaySlotAnimationAsDynamicMontage(AnimTensar,TEXT("DefaultSlot"),.07f,.12f,1.f);
		}
	}
	if(Tensando)
	{
		MirarComoLaCamara();
		if(DuracionArco<.72f && DuracionArco+Dt>=.72f) AudioJE::Local(C,TEXT("Archer_Lista"));
		DuracionArco=FMath::Min(.72f,DuracionArco+Dt);
		CargaArco=FMath::Min(1.f,DuracionArco/.72f);
		if(auto* Anim=C->GetMesh()->GetAnimInstance())
		{
			// Tras la reaccion a un golpe, recuperar la pose si se sigue tensando.
			// Una pose pausada sigue activa. Nunca interrumpir otro gesto.
			if(!Anim->IsAnyMontagePlaying() && (!PoseTiro.IsValid() || !Anim->Montage_IsActive(PoseTiro.Get())))
			{
				PoseTiro=Anim->PlaySlotAnimationAsDynamicMontage(AnimTensar,TEXT("DefaultSlot"),.1f,.12f,1.f);
				if(PoseTiro.IsValid()) Anim->Montage_SetPosition(PoseTiro.Get(),FMath::Min(.65f,DuracionArco));
			}
			if(auto* Montaje=PoseTiro.Get();Montaje && Anim->Montage_GetPosition(Montaje)>.65f)
			{
				Anim->Montage_SetPosition(Montaje,.65f);
				Anim->Montage_Pause(Montaje);
			}
		}
	}
	if(auto* Brazo=C->FindComponentByClass<USpringArmComponent>())
		Brazo->SocketOffset.Y=FMath::FInterpTo(float(Brazo->SocketOffset.Y),(Tensando || FinCenit>0 || Reloj<FinSueltaVisual) ? -112.f : -43.f,Dt,12.f);
}
