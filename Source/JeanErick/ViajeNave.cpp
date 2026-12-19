#include "ViajeNave.h"
#include "Distrito.h"
#include "AudioJE.h"

#include "NaveExterior.h"
#include "PlanetaMinas.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	// Momentos del viaje (segundos).
	constexpr float TApagar = 1.5f;      // dentro de la nave, empieza el negro
	constexpr float TSalto = 2.0f;       // escena del salto
	constexpr float TBlanco = 5.4f;      // destello antes de llegar
	constexpr float TLlegada = 6.0f;
	constexpr float TTocaSuelo = 9.6f;   // Veta-9: la nave apoya las patas
	constexpr float TRampa = 9.9f;
	constexpr float TCerrar = 10.9f;
	constexpr float TFinMinas = 11.2f;
	constexpr float TFinCasa = 6.6f;
	constexpr float AltoBajada = 4800.f;

	// Escena del salto: caja negra con estrellas.
	constexpr float CajaX = 13000.f;
	constexpr float CajaYZ = 7500.f;
	constexpr int32 NumEstelas = 170;

	float Suave(float A)
	{
		A = FMath::Clamp(A, 0.f, 1.f);
		return A * A * (3.f - 2.f * A);
	}

	UInstancedStaticMeshComponent* Lote(AActor* Dueno, const TCHAR* Nombre, const FLinearColor& Color, float Brillo)
	{
		UInstancedStaticMeshComponent* L = NewObject<UInstancedStaticMeshComponent>(Dueno, Nombre);
		L->SetMobility(EComponentMobility::Movable);
		L->SetupAttachment(Dueno->GetRootComponent());
		L->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		L->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		L->SetCastShadow(false);
		if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Nave/Materiales/MI_Nave_Grafito.MI_Nave_Grafito")))
		{
			L->SetMaterial(0, Base);
			if (UMaterialInstanceDynamic* Mid = L->CreateDynamicMaterialInstance(0))
			{
				Mid->SetVectorParameterValue(TEXT("Color"), Color);
				Mid->SetScalarParameterValue(TEXT("Metallic"), 0.f);
				Mid->SetScalarParameterValue(TEXT("Roughness"), 1.f);
				Mid->SetVectorParameterValue(TEXT("EmissiveColor"), Color);
				Mid->SetScalarParameterValue(TEXT("EmissiveStrength"), Brillo);
			}
		}
		L->RegisterComponent();
		return L;
	}
}

AViajeNave::AViajeNave()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = false;
	USceneComponent* R = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	R->SetMobility(EComponentMobility::Movable);
	SetRootComponent(R);
}

void AViajeNave::BeginPlay()
{
	Super::BeginPlay();
	ArmarSalto();
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Camara = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), GetActorTransform(), P);
	if (Camara)
	{
		Camara->GetCameraComponent()->SetFieldOfView(75.f);
		Camara->GetCameraComponent()->bConstrainAspectRatio = false;
	}
}

void AViajeNave::ArmarSalto()
{
	FRandomStream Azar(77);
	// Paredes negras (cada cara es una losa: se ve desde adentro).
	Caja = Lote(this, TEXT("CajaSalto"), FLinearColor(.002f, .002f, .004f), 0.f);
	Caja->SetCastShadow(true);
	const float G = 200.f;
	auto Losa = [this](const FVector& C, const FVector& Tam) { Caja->AddInstance(FTransform(FRotator::ZeroRotator, C, Tam / 100.f)); };
	Losa(FVector(0.f, 0.f, CajaYZ), FVector(CajaX * 2.f, CajaYZ * 2.f, G));
	Losa(FVector(0.f, 0.f, -CajaYZ), FVector(CajaX * 2.f, CajaYZ * 2.f, G));
	Losa(FVector(0.f, CajaYZ, 0.f), FVector(CajaX * 2.f, G, CajaYZ * 2.f));
	Losa(FVector(0.f, -CajaYZ, 0.f), FVector(CajaX * 2.f, G, CajaYZ * 2.f));
	Losa(FVector(CajaX, 0.f, 0.f), FVector(G, CajaYZ * 2.f, CajaYZ * 2.f));
	Losa(FVector(-CajaX, 0.f, 0.f), FVector(G, CajaYZ * 2.f, CajaYZ * 2.f));

	// Estrellas fijas en las paredes.
	UInstancedStaticMeshComponent* Estrellas = Lote(this, TEXT("Estrellas"), FLinearColor(.8f, .9f, 1.f), 30.f);
	for (int32 i = 0; i < 700; ++i)
	{
		FVector P(Azar.FRandRange(-CajaX, CajaX), Azar.FRandRange(-CajaYZ, CajaYZ), Azar.FRandRange(-CajaYZ, CajaYZ));
		switch (Azar.RandRange(0, 4))
		{
		case 0: P.Z = CajaYZ - G; break;
		case 1: P.Z = -CajaYZ + G; break;
		case 2: P.Y = CajaYZ - G; break;
		case 3: P.Y = -CajaYZ + G; break;
		default: P.X = CajaX - G; break;
		}
		const float TamE = Azar.FRandRange(6.f, 22.f);
		Estrellas->AddInstance(FTransform(FRotator::ZeroRotator, P, FVector(TamE) / 100.f));
	}

	// Estelas del salto.
	Estelas = Lote(this, TEXT("Estelas"), FLinearColor(.5f, .9f, 1.f), 25.f);
	for (int32 i = 0; i < NumEstelas; ++i)
	{
		const float A = Azar.FRandRange(0.f, 2.f * PI);
		const float R = Azar.FRandRange(1600.f, 5500.f);
		PosEstelas.Add(FVector(Azar.FRandRange(-CajaX + 500.f, CajaX - 500.f), R * FMath::Cos(A), R * FMath::Sin(A)));
		LargoEstelas.Add(Azar.FRandRange(0.6f, 1.4f));
		Estelas->AddInstance(FTransform(FRotator::ZeroRotator, PosEstelas.Last(), FVector(1.f, .1f, .1f)));
	}

	// La esfera y las estelas se quedan dentro del recinto opaco del salto.
	Distrito::FKit Salto(this);
	if (!FParse::Param(FCommandLine::Get(),TEXT("AlisioOriginal")) &&
		Salto.Preparar({TEXT("ALCielo"),TEXT("ALTraza")}))
	{
		auto* Boveda=NewObject<UStaticMeshComponent>(this,TEXT("AlisioBoveda"));
		Boveda->SetupAttachment(GetRootComponent());
		Boveda->SetMobility(EComponentMobility::Movable);
		Boveda->SetStaticMesh(Salto.Modelos.FindChecked(TEXT("ALCielo")));
		Boveda->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Boveda->SetGenerateOverlapEvents(false);
		Boveda->SetCanEverAffectNavigation(false);
		Boveda->SetCastShadow(false);
		Boveda->RegisterComponent();
		Estrellas->SetVisibility(false);
		UStaticMesh* Traza=Salto.Modelos.FindChecked(TEXT("ALTraza"));
		Estelas->SetStaticMesh(Traza);
		Estelas->SetMaterial(0,Traza->GetMaterial(0));
		UE_LOG(LogTemp,Display,TEXT("ALISIO_SALTO estelas=%d"),Estelas->GetInstanceCount());
	}

	// La nave del salto.
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	P.Owner = this;
	NaveSalto = GetWorld()->SpawnActor<ANaveExterior>(ANaveExterior::StaticClass(), GetActorLocation() - FVector(0.f, 0.f, 400.f), GetActorRotation(), P);
	if (NaveSalto)
	{
		NaveSalto->FijarPatas(0.f);
		NaveSalto->FijarRampa(0.f);
		NaveSalto->FijarEmpuje(1.f);
		NaveSalto->FijarColision(false);
	}
	// Luz principal calida y contraluz turquesa.
	auto Luz = [this](const FVector& Donde, const FLinearColor& Color, float Candelas)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(GetRootComponent());
		L->SetRelativeLocation(Donde);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(Candelas);
		L->SetLightColor(Color);
		L->SetAttenuationRadius(9000.f);
		L->SetSourceRadius(400.f);
		L->SetCastShadows(false);
		L->RegisterComponent();
	};
	Luz(FVector(2500.f, -3000.f, 2500.f), FLinearColor(1.f, .8f, .6f), 900.f);
	Luz(FVector(-2500.f, 3000.f, 1000.f), FLinearColor(.3f, .8f, 1.f), 700.f);
}

float AViajeNave::Duracion() const
{
	return Datos.Planeta.IsValid() ? TFinMinas : TFinCasa;
}

void AViajeNave::Fundido(float Desde, float Hasta, float Segundos, const FLinearColor& Color)
{
	if (Jugador.IsValid() && Jugador->PlayerCameraManager)
	{
		Jugador->PlayerCameraManager->StartCameraFade(Desde, Hasta, Segundos, Color, false, true);
	}
}

void AViajeNave::Iniciar(APlayerController* PC, const FDatosViajeNave& Nuevos)
{
	if (bEnCurso || !PC || !Camara)
	{
		return;
	}
	Datos = Nuevos;
	Jugador = PC;
	bEnCurso = true;
	Fase = 0;
	T = 0.f;
	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);
	Camara->SetActorTransform(Datos.VistaInterior);
	PC->SetViewTargetWithBlend(Camara, 0.4f);
	AudioJE::Local(Camara,TEXT("Cabina_Despegue"));
	UE_LOG(LogTemp, Display, TEXT("VIAJE inicio destino=%s minas=%d"), *Datos.Destino, Datos.Planeta.IsValid() ? 1 : 0);
}

void AViajeNave::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// El titulo del destino aparece y se va solo.
	if (Titulo.IsValid())
	{
		AlfaTitulo -= DeltaSeconds / 4.f;
		if (AlfaTitulo <= 0.f)
		{
			MostrarTitulo(false);
		}
	}
	if (!bEnCurso)
	{
		return;
	}
	T += DeltaSeconds;
	APlayerController* PC = Jugador.Get();
	if (!PC)
	{
		bEnCurso = false;
		return;
	}
	APlanetaMinas* Planeta = Datos.Planeta.Get();

	// ---------- Despegue (dentro de la nave) ----------
	if (T < TSalto)
	{
		const float Fuerza = 2.f + 14.f * Suave(T / TSalto);
		const FVector Temblor(FMath::Sin(T * 41.f) * Fuerza, FMath::Sin(T * 37.f + 1.f) * Fuerza, FMath::Sin(T * 53.f + 2.f) * Fuerza * 0.6f);
		Camara->SetActorLocationAndRotation(Datos.VistaInterior.GetLocation() + Temblor,
			Datos.VistaInterior.Rotator() + FRotator(FMath::Sin(T * 29.f) * 0.25f * Fuerza / 8.f, 0.f, FMath::Sin(T * 23.f) * 0.4f * Fuerza / 8.f));
		if (Fase == 0 && T >= TApagar)
		{
			Fase = 1;
			Fundido(0.f, 1.f, TSalto - TApagar, FLinearColor::Black);
		}
		return;
	}

	// ---------- Salto ----------
	if (T < TLlegada)
	{
		if (Fase < 2)
		{
			Fase = 2;
			if (Datos.PlanetaOrigen.IsValid())
			{
				Datos.PlanetaOrigen->MostrarNave(false);
			}
			PC->SetViewTargetWithBlend(Camara, 0.f);
			Fundido(1.f, 0.f, 0.5f, FLinearColor::Black);
		}
		const float A = (T - TSalto) / (TLlegada - TSalto);
		const float Vel = FMath::Lerp(3000.f, 60000.f, A * A);
		TArray<FTransform> Nuevas;
		Nuevas.Reserve(PosEstelas.Num());
		for (int32 i = 0; i < PosEstelas.Num(); ++i)
		{
			FVector& P = PosEstelas[i];
			P.X -= Vel * DeltaSeconds * LargoEstelas[i];
			if (P.X < -CajaX + 400.f)
			{
				P.X += 2.f * CajaX - 800.f;
			}
			const float Largo = (150.f + Vel * 0.09f) * LargoEstelas[i];
			Nuevas.Emplace(FRotator::ZeroRotator, P, FVector(Largo / 100.f, .09f, .09f));
		}
		Estelas->BatchUpdateInstancesTransforms(0, Nuevas, false, true, true);
		// La camara gira de un costado hacia atras; todo vibra mas con la velocidad.
		const float Angulo = FMath::DegreesToRadians(FMath::Lerp(130.f, 205.f, Suave(A)));
		const float Dist = FMath::Lerp(3600.f, 3000.f, A);
		const FVector Centro = NaveSalto ? NaveSalto->GetActorLocation() + FVector(0.f, 0.f, 500.f) : GetActorLocation();
		const FVector Temblor = FVector(0.f, FMath::Sin(T * 47.f), FMath::Sin(T * 53.f)) * (4.f + 30.f * A * A);
		const FVector Ojo = Centro + FVector(Dist * FMath::Cos(Angulo), Dist * FMath::Sin(Angulo), 700.f) + Temblor;
		Camara->SetActorLocationAndRotation(Ojo, (Centro - Ojo).Rotation());
		if(T-DeltaSeconds<TSalto) AudioJE::Mundo(this,TEXT("Cabina_Viaje"),Ojo+(Centro-Ojo).GetSafeNormal()*350);
		Camara->GetCameraComponent()->SetFieldOfView(FMath::Lerp(70.f, 95.f, A * A));
		if (NaveSalto)
		{
			NaveSalto->SetActorRotation(GetActorRotation() + FRotator(FMath::Sin(T * 1.3f) * 2.f, 0.f, FMath::Sin(T * 0.9f) * 6.f));
		}
		if (Fase == 2 && T >= TBlanco)
		{
			Fase = 3;
			Fundido(0.f, 1.f, TLlegada - TBlanco, FLinearColor::White);
		}
		return;
	}

	// ---------- Llegada ----------
	Camara->GetCameraComponent()->SetFieldOfView(75.f);
	if (!Planeta)
	{
		if (Fase < 4)
		{
			Fase = 4;
			if (APawn* P = PC->GetPawn())
			{
				P->TeleportTo(Datos.Llegada, Datos.GiroLlegada);
			}
			PC->SetControlRotation(Datos.GiroLlegada);
			AudioJE::Local(PC->GetPawn(),TEXT("Cabina_Aterrizar"));
			PC->SetViewTargetWithBlend(PC->GetPawn(), 0.f);
			Fundido(1.f, 0.f, 0.8f, FLinearColor::White);
			MostrarTitulo(true);
		}
		if (T >= TFinCasa)
		{
			Terminar();
		}
		return;
	}

	ANaveExterior* Nave = Planeta->Nave();
	const FTransform Lugar = Planeta->LugarNave();
	if (Fase < 4)
	{
		Fase = 4;
		Planeta->MostrarNave(true);
		if (Nave)
		{
			Nave->FijarColision(false);
			Nave->FijarRampa(0.f);
			Nave->FijarPatas(0.f);
			Nave->FijarEmpuje(1.f);
		}
		Camara->SetActorTransform(Planeta->VistaAterrizaje());
		PC->SetViewTargetWithBlend(Camara, 0.f);
		Fundido(1.f, 0.f, 0.6f, FLinearColor::White);
		MostrarTitulo(true);
	}
	if (Nave)
	{
		const float B = Suave((T - TLlegada) / (TTocaSuelo - TLlegada));
		// Baja rapido y frena al final (cuadratica invertida).
		const float Bajada = 1.f - (1.f - B) * (1.f - B);
		const FVector Pos = Lugar.GetLocation() + FVector(0.f, 0.f, AltoBajada * (1.f - Bajada));
		const float Balanceo = (1.f - Bajada) * 4.f;
		Nave->SetActorLocationAndRotation(Pos, Lugar.Rotator() + FRotator(FMath::Sin(T * 1.7f) * Balanceo, 0.f, FMath::Sin(T * 1.1f) * Balanceo));
		Nave->FijarPatas(Suave((T - (TTocaSuelo - 0.7f)) / 0.6f));
		Nave->FijarEmpuje(T < TTocaSuelo ? FMath::Lerp(1.f, 0.55f, B) : FMath::Max(0.f, 0.55f - (T - TTocaSuelo) * 1.5f));
		Nave->FijarRampa((T - TRampa) / (TCerrar - TRampa - 0.1f));
		// La camara sigue a la nave.
		const FVector Ojo = Planeta->VistaAterrizaje().GetLocation();
		Camara->SetActorRotation(FMath::RInterpTo(Camara->GetActorRotation(), ((Pos + FVector(0.f, 0.f, 350.f)) - Ojo).Rotation(), DeltaSeconds, 6.f));
	}
	if (Fase == 4 && T >= TCerrar)
	{
		Fase = 5;
		Fundido(0.f, 1.f, TFinMinas - TCerrar, FLinearColor::Black);
	}
	if (Fase == 5 && T >= TFinMinas)
	{
		Fase = 6;
		if (Nave)
		{
			Nave->SetActorTransform(Lugar);
			Nave->FijarPatas(1.f);
			Nave->FijarEmpuje(0.f);
			Nave->FijarRampa(1.f);
			Nave->FijarColision(true);
		}
		if (APawn* P = PC->GetPawn())
		{
			P->TeleportTo(Datos.Llegada, Datos.GiroLlegada);
		}
		PC->SetControlRotation(Datos.GiroLlegada);
			AudioJE::Local(PC->GetPawn(),TEXT("Cabina_Aterrizar"));
		PC->SetViewTargetWithBlend(PC->GetPawn(), 0.f);
		Fundido(1.f, 0.f, 0.6f, FLinearColor::Black);
		Terminar();
	}
}

void AViajeNave::Terminar()
{
	bEnCurso = false;
	Fase = -1;
	if (APlayerController* PC = Jugador.Get())
	{
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);
	}
	UE_LOG(LogTemp, Display, TEXT("VIAJE fin destino=%s t=%.2f"), *Datos.Destino, T);
	if (Datos.AlTerminar)
	{
		Datos.AlTerminar();
	}
}

void AViajeNave::MostrarTitulo(bool bSi)
{
	if (!GEngine || !GEngine->GameViewport)
	{
		return;
	}
	if (Titulo.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Titulo.ToSharedRef());
		Titulo.Reset();
	}
	if (!bSi)
	{
		return;
	}
	AlfaTitulo = 1.6f;
	TWeakObjectPtr<AViajeNave> Yo(this);
	auto Color = [Yo](const FLinearColor& Base)
	{
		const float A = Yo.IsValid() ? FMath::Clamp(Yo->AlfaTitulo, 0.f, 1.f) : 0.f;
		return FSlateColor(FLinearColor(Base.R, Base.G, Base.B, A));
	};
	Titulo = SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.f, 120.f, 0.f, 0.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Datos.Destino.ToUpper()))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 54))
				.ColorAndOpacity_Lambda([Color]() { return Color(FLinearColor(1.f, .78f, .45f)); })
				.ShadowOffset(FVector2D(2.f, 2.f))
				.ShadowColorAndOpacity_Lambda([Yo]() { return FLinearColor(0.f, 0.f, 0.f, Yo.IsValid() ? FMath::Clamp(Yo->AlfaTitulo, 0.f, 1.f) * 0.8f : 0.f); })
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 6.f, 0.f, 0.f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(Datos.Subtitulo))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 22))
				.ColorAndOpacity_Lambda([Color]() { return Color(FLinearColor(.75f, .92f, 1.f)); })
			]
		];
	GEngine->GameViewport->AddViewportWidgetContent(Titulo.ToSharedRef(), 40);
}

void AViajeNave::EndPlay(const EEndPlayReason::Type Razon)
{
	MostrarTitulo(false);
	Super::EndPlay(Razon);
}
