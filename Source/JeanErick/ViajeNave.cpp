#include "ViajeNave.h"
#include "InterfazEstilo.h"
#include "Widgets/Layout/SBorder.h"
#include "Components/StaticMeshComponent.h"
#include "EfectosFab.h"
#include "NiagaraSystem.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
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

	// Fondo oscuro del salto.
	constexpr float CajaX = 16200.f;
	constexpr float CajaYZ = 13700.f;

	float Suave(float A)
	{
		A = FMath::Clamp(A, 0.f, 1.f);
		return A * A * (3.f - 2.f * A);
	}

	UInstancedStaticMeshComponent* FondoSalto(AActor* Dueno, const TCHAR* Nombre)
	{
		UInstancedStaticMeshComponent* L = NewObject<UInstancedStaticMeshComponent>(Dueno, Nombre);
		L->SetMobility(EComponentMobility::Movable);
		L->SetupAttachment(Dueno->GetRootComponent());
		L->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		L->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		L->SetCastShadow(false);
		if(auto* Cielo=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Nave/Materiales/M_CieloSalto.M_CieloSalto")))
			L->SetMaterial(0,Cielo);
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
	EscalaTunel=FMath::Max(1.f,EfectosFab::Numero(TEXT("SaltoEscala"),13.f));
	OrigenTunel=EfectosFab::Numero(TEXT("SaltoX"),1000.f);
	if (UNiagaraSystem* N = EfectosFab::Sistema(TEXT("Salto")))
	{
		Tunel = UNiagaraFunctionLibrary::SpawnSystemAttached(N, GetRootComponent(), NAME_None,
			FVector(OrigenTunel,0,100), FRotator(EfectosFab::Numero(TEXT("SaltoPitch"),90.f),0,0),
			FVector(EscalaTunel), EAttachLocation::KeepRelativeOffset,false,ENCPoolMethod::None,false,false);
	}
	// Frentes de energia del tunel. La nave los atraviesa en ambos viajes.
	auto* Plano=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
	auto* Onda=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Nave/Materiales/M_OndaSalto.M_OndaSalto"));
	if(Plano && Onda)
	{
		for(int32 i=0;i<5;++i)
		{
			auto* C=NewObject<UStaticMeshComponent>(this);
			C->SetStaticMesh(Plano);
			C->SetMaterial(0,Onda);
			C->SetCastShadow(false);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetupAttachment(GetRootComponent());
			C->SetVisibility(false);
			C->RegisterComponent();
			C->CreateDynamicMaterialInstance(0);
			Ondas.Add(C);
		}
	}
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
	// Paredes negras (cada cara es una losa: se ve desde adentro).
	Caja = FondoSalto(this,TEXT("CajaSalto"));
	Caja->SetCastShadow(true);
	const float G = 200.f;
	auto Losa = [this](const FVector& C, const FVector& Tam) { Caja->AddInstance(FTransform(FRotator::ZeroRotator, C, Tam / 100.f)); };
	Losa(FVector(0.f, 0.f, CajaYZ), FVector(CajaX * 2.f, CajaYZ * 2.f, G));
	Losa(FVector(0.f, 0.f, -CajaYZ), FVector(CajaX * 2.f, CajaYZ * 2.f, G));
	Losa(FVector(0.f, CajaYZ, 0.f), FVector(CajaX * 2.f, G, CajaYZ * 2.f));
	Losa(FVector(0.f, -CajaYZ, 0.f), FVector(CajaX * 2.f, G, CajaYZ * 2.f));
	Losa(FVector(CajaX, 0.f, 0.f), FVector(G, CajaYZ * 2.f, CajaYZ * 2.f));
	Losa(FVector(-CajaX, 0.f, 0.f), FVector(G, CajaYZ * 2.f, CajaYZ * 2.f));


	// La esfera y las estelas se quedan dentro del recinto opaco del salto.
	Distrito::FKit Salto(this);
	if (!Tunel && !FParse::Param(FCommandLine::Get(),TEXT("AlisioOriginal")) &&
		Salto.Preparar({TEXT("ALCielo")}))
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
		UE_LOG(LogTemp,Display,TEXT("ALISIO_SALTO cielo de reserva"));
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
		for(UStaticMeshComponent* O:Ondas) O->SetVisibility(false);
		if (Tunel) Tunel->DeactivateImmediate();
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
			if (Tunel)
			{
				Tunel->SetRelativeScale3D(FVector(EscalaTunel));
				Tunel->SetCustomTimeDilation(1.f);
				Tunel->Activate(true);
			}
			Fase = 2;
			if (Datos.PlanetaOrigen.IsValid())
			{
				Datos.PlanetaOrigen->MostrarNave(false);
			}
			PC->SetViewTargetWithBlend(Camara, 0.f);
			Fundido(1.f, 0.f, 0.5f, FLinearColor::Black);
		}
		const float A = (T - TSalto) / (TLlegada - TSalto);
		// Posicion analitica para que el avance y el encuadre no dependan de los FPS.
		const float Impulso=Suave((A-.15f)/.6f);
		const float Salida=Suave((A-.72f)/.24f);
		const float Trayecto=3200.f*A+6800.f*A*A*A+1800.f*Salida;
		const float X=Trayecto-4300.f;
		const float Curva=FMath::Sin(2.f*PI*A);
		const float Deriva=-210.f*Curva*(1.f-A);
		const float Altura=130.f*FMath::Sin(PI*A);
		const FTransform Marco=GetActorTransform();
		const FVector Centro=Marco.TransformPosition(FVector(X,Deriva,100.f+Altura));
		if(NaveSalto)
		{
			const FRotator Rumbo(3.4f*FMath::Cos(PI*A),-4.f*FMath::Cos(2.f*PI*A)*(1.f-A),-10.f*Curva*(1.f-A));
			const FQuat Actitud=Marco.GetRotation()*Rumbo.Quaternion();
			NaveSalto->SetActorLocationAndRotation(Centro-Actitud.RotateVector(FVector(0,0,500)),Actitud);
			NaveSalto->FijarEmpuje(.32f+.68f*Suave((A-.04f)/.55f));
		}
		const float Cierre=Suave((A-.58f)/.32f);
		for(int32 i=0;i<Ondas.Num();++i)
		{
			auto* O=Ondas[i].Get();
			const float F=FMath::Frac((i+.45f)/Ondas.Num()+Trayecto/11800.f+.48f*A*A);
			const float D=7200.f-10600.f*F;
			const float Radio=2480.f-850.f*Impulso-680.f*Cierre+240.f*(1.f-F);
			O->SetRelativeLocationAndRotation(FVector(X+D,0,100),FRotator(90.f,0,67.f*i+T*9.f));
			O->SetRelativeScale3D(FVector(Radio/38.f,Radio/38.f,1));
			O->SetVisibility(true);
			if(auto* Mat=Cast<UMaterialInstanceDynamic>(O->GetMaterial(0)))
				Mat->SetScalarParameterValue(TEXT("Fuerza"),(.42f+.59f*Impulso)*Suave(F/.18f)*Suave((1.f-F)/.23f)*(1.f-Salida));
		}
		if (Tunel)
		{
			// El eje local Z apunta a la proa. Comprimir solo el radio del tunel.
			const float Radio=EscalaTunel*(1.f-.38f*A*A-.44f*Cierre);
			Tunel->SetRelativeScale3D(FVector(Radio,Radio,EscalaTunel*(1.f+.32f*A)));
			Tunel->SetRelativeLocation(FVector(OrigenTunel+X-2600.f*A*A,0,100));
			Tunel->SetCustomTimeDilation(1.f+1.1f*A*A+.55f*Cierre);
		}
		// Seguimiento lateral, retraso de camara al encender motores y salida hacia el punto de fuga.
		const float Angulo=FMath::DegreesToRadians(FMath::Lerp(121.f,181.f,Suave(A/.72f)));
		const float Dist=3750.f-570.f*Suave(A/.33f)+270.f*Impulso+2300.f*Salida;
		const FVector Ojo=Marco.TransformPosition(FVector(X+Dist*FMath::Cos(Angulo),Dist*FMath::Sin(Angulo)+Deriva*.54f,850.f-380.f*Impulso+Altura*.6f));
		const FVector Mira=Centro+Marco.TransformVectorNoScale(FVector(380.f*(1.f-Impulso),-Deriva*.25f,65.f+70.f*Impulso));
		Camara->SetActorLocationAndRotation(Ojo,(Mira-Ojo).Rotation());
		if(T-DeltaSeconds<TSalto) AudioJE::Mundo(this,TEXT("Cabina_Viaje"),Ojo+(Centro-Ojo).GetSafeNormal()*350);
		Camara->GetCameraComponent()->SetFieldOfView(68.f+14.f*Impulso+13.f*Salida);
		if (Fase == 2 && T >= TBlanco)
		{
			Fase = 3;
			Fundido(0.f, 1.f, TLlegada - TBlanco, FLinearColor::White);
		}
		return;
	}

	// ---------- Llegada ----------
	Camara->GetCameraComponent()->SetFieldOfView(75.f);
	if(Fase<4) for(UStaticMeshComponent* O:Ondas) O->SetVisibility(false);
	if (Tunel && Tunel->IsActive()) Tunel->DeactivateImmediate();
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
	for(UStaticMeshComponent* O:Ondas) O->SetVisibility(false);
	if (Tunel) Tunel->DeactivateImmediate();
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
		return FSlateColor(FLinearColor(Base.R, Base.G, Base.B, A*Base.A));
	};
	Titulo = SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Top)
		.Visibility(EVisibility::HitTestInvisible)
		.Padding(FMargin(0.f, 65.f, 0.f, 0.f))
		[
			SNew(SBorder).BorderImage(EstiloUI::Redondo()).Padding(FMargin(36,15))
			.BorderBackgroundColor_Lambda([Color](){return Color(FLinearColor(.005f,.016f,.035f,.88f));})
			[SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Datos.Destino.ToUpper()))
				.Font(EstiloUI::Titular(34,165))
				.ColorAndOpacity_Lambda([Color]() { return Color(FLinearColor(1.f, .78f, .45f)); })
				.ShadowOffset(FVector2D(2.f, 2.f))
				.ShadowColorAndOpacity_Lambda([Yo]() { return FLinearColor(0.f, 0.f, 0.f, Yo.IsValid() ? FMath::Clamp(Yo->AlfaTitulo, 0.f, 1.f) * 0.8f : 0.f); })
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 6.f, 0.f, 0.f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(Datos.Subtitulo))
				.Font(EstiloUI::Letra(18,false))
				.ColorAndOpacity_Lambda([Color]() { return Color(FLinearColor(.75f, .92f, 1.f)); })
			]
		]];
	GEngine->GameViewport->AddViewportWidgetContent(Titulo.ToSharedRef(), 40);
}

void AViajeNave::EndPlay(const EEndPlayReason::Type Razon)
{
	MostrarTitulo(false);
	Super::EndPlay(Razon);
}
