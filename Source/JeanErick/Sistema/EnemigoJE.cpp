#include "EnemigoJE.h"
#include "CarretillaJE.h"
#include "PlanetaMinas.h"
#include "AudioJE.h"
#include "SubsistemaCombateJE.h"
#include "SangreJE.h"
#include "AtributosJE.h"
#include "EtiquetasJE.h"
#include "KitFilo.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "InterfazJE.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

AEnemigoJE::AEnemigoJE()
{
	PrimaryActorTick.bCanEverTick = true;

	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CuboM(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CilM(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Cubo = CuboM.Object;
	Cilindro = CilM.Object;

	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	Malla->SetupAttachment(Raiz);
	Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	auto Aviso = [this](const TCHAR* Nombre)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Nombre);
		C->SetupAttachment(Raiz);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetVisibility(false);
		return C;
	};
	AvisoBorde = Aviso(TEXT("AvisoBorde"));
	AvisoRelleno = Aviso(TEXT("AvisoRelleno"));

	Barra = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Barra"));
	Barra->SetupAttachment(Raiz);
	Barra->SetRelativeLocation(FVector(0.f, 0.f, 215.f));
	Barra->SetHorizontalAlignment(EHTA_Center);
	Barra->SetVerticalAlignment(EVRTA_TextCenter);
	Barra->SetWorldSize(22.f);
	Barra->SetTextRenderColor(FColor(255, 90, 90));

	// Cuerpo fisico: Filo no lo atraviesa y la camara no choca con el (se mide en BeginPlay con los datos).
	CapsulaCuerpo = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CapsulaCuerpo"));
	CapsulaCuerpo->SetupAttachment(Raiz);
	CapsulaCuerpo->InitCapsuleSize(43.f, 97.f);
	CapsulaCuerpo->SetRelativeLocation(FVector(0.f, 0.f, 97.f));
	CapsulaCuerpo->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CapsulaCuerpo->SetCollisionObjectType(ECC_Pawn);
	CapsulaCuerpo->SetCollisionResponseToAllChannels(ECR_Block);
	CapsulaCuerpo->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	CapsulaCuerpo->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	CapsulaCuerpo->CanCharacterStepUpOn = ECB_No;
	CapsulaCuerpo->SetCanEverAffectNavigation(false);
	CapsulaCuerpo->SetGenerateOverlapEvents(false);
	CapsulaCuerpo->SetHiddenInGame(true);
}

bool AEnemigoJE::CuerpoGolpeJE(FVector& A, FVector& B, float& Radio) const
{
	if (!CapsulaCuerpo)
	{
		return false;
	}
	const FVector Centro = CapsulaCuerpo->GetComponentLocation();
	Radio = CapsulaCuerpo->GetScaledCapsuleRadius();
	const float Medio = FMath::Max(0.f, CapsulaCuerpo->GetScaledCapsuleHalfHeight() - Radio);
	A = Centro - FVector(0.f, 0.f, Medio);
	B = Centro + FVector(0.f, 0.f, Medio);
	return true;
}

void AEnemigoJE::LlenarDatosPorDefecto(UDatosEnemigoJE* Dd) const
{
	Dd->Nombre = FText::FromString(TEXT("Enemigo"));
	Dd->Ataques.Add(FAtaqueEnemigoJE());
}

float AEnemigoJE::VidaMaxima() const
{
	return DatosEnUso ? DatosEnUso->VidaMax : 1.f;
}

FText AEnemigoJE::NombreVisible() const
{
	return DatosEnUso ? DatosEnUso->Nombre : FText::GetEmpty();
}

ETipoEnemigoJE AEnemigoJE::Tipo() const
{
	return DatosEnUso ? DatosEnUso->Tipo : ETipoEnemigoJE::Normal;
}

void AEnemigoJE::BeginPlay()
{
	Super::BeginPlay();
	DatosEnUso = Datos;
	if (!DatosEnUso)
	{
		DatosEnUso = NewObject<UDatosEnemigoJE>(this, TEXT("DatosPorDefecto"));
		LlenarDatosPorDefecto(DatosEnUso);
	}
	if (UStaticMesh* M = DatosEnUso->Malla.LoadSynchronous())
	{
		Malla->SetStaticMesh(M);
		Malla->SetRelativeScale3D(DatosEnUso->EscalaMalla);
		if (UMaterialInterface* Mat = DatosEnUso->Material.LoadSynchronous())
		{
			Malla->SetMaterial(0, Mat);
		}
	}
	Barra->SetRelativeLocation(FVector(0.f, 0.f, DatosEnUso->AlturaBarra));
	{
		// El mismo radio con el que el enemigo se desliza por las paredes (Desplazar), si los datos no dicen otro.
		const float R = DatosEnUso->RadioCuerpo > 0.f ? DatosEnUso->RadioCuerpo : FMath::Clamp(DatosEnUso->AlturaBarra * .20f, 20.f, 56.f);
		const float Alto = FMath::Max(2.f * R, DatosEnUso->AltoCuerpo > 0.f ? DatosEnUso->AltoCuerpo : DatosEnUso->AlturaBarra * 0.9f);
		CapsulaCuerpo->SetCapsuleSize(R, Alto * 0.5f);
		CapsulaCuerpo->SetRelativeLocation(FVector(0.f, 0.f, Alto * 0.5f));
	}

	// Aviso en el piso: material de brillo aditivo de los efectos de Filo.
	if (UMaterialInterface* Brillo = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Personajes/Filo/Efectos/M_Filo_Brillo.M_Filo_Brillo")))
	{
		MatBorde = UMaterialInstanceDynamic::Create(Brillo, this);
		MatRelleno = UMaterialInstanceDynamic::Create(Brillo, this);
		AvisoBorde->SetMaterial(0, MatBorde);
		AvisoRelleno->SetMaterial(0, MatRelleno);
	}

	PegarAlSuelo();
	if(EsVoladorVeta()) AddActorWorldOffset(FVector(0,0,149));
	Casa = GetActorLocation();
	bFaunaLocal = Cast<APlanetaMinas>(GetOwner()) && Tipo()==ETipoEnemigoJE::Normal;
	DestinoRonda = ControlAvance = Casa;
	Vida = DatosEnUso->VidaMax;
	AguanteActual = DatosEnUso->Aguante;
	ListoEn.Init(0.f, DatosEnUso->Ataques.Num());
	Reloj = FMath::FRandRange(0.f, 1.f);
	ActualizarBarra();
	if (USubsistemaCombateJE* Sub = USubsistemaCombateJE::De(this))
	{
		Sub->Registrar(this);
	}
}

void AEnemigoJE::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	QuitarBarraJefe();
	if (USubsistemaCombateJE* Sub = USubsistemaCombateJE::De(this))
	{
		Sub->Quitar(this);
	}
	Super::EndPlay(EndPlayReason);
}

void AEnemigoJE::PegarAlSuelo()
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

void AEnemigoJE::ActualizarBarra()
{
// El HUD de Slate proyecta los indicadores en pantalla.
	Barra->SetVisibility(false);
	if(Vida>=VidaMaxima()) HoraImpacto=-100.;
}

float AEnemigoJE::ProgresoTelegrafo() const
{
	return Estado == EEstadoEnemigoJE::Telegrafiando ? FMath::Clamp(1.f - Reloj / FMath::Max(TelegrafoTotal, 0.01f), 0.f, 1.f) : 0.f;
}

float AEnemigoJE::RestanteMuerte() const
{
	return Estado == EEstadoEnemigoJE::Muerto && DatosEnUso ? FMath::Clamp(Reloj / FMath::Max(DatosEnUso->TiempoMuerte, 0.01f), 0.f, 1.f) : 1.f;
}

const FAtaqueEnemigoJE* AEnemigoJE::AtaqueActual() const
{
	return DatosEnUso && DatosEnUso->Ataques.IsValidIndex(Elegido) ? &DatosEnUso->Ataques[Elegido] : nullptr;
}

float AEnemigoJE::MultFase(int32 Que) const
{
	if (!DatosEnUso || FaseJefe <= 0 || !DatosEnUso->Fases.IsValidIndex(FaseJefe - 1))
	{
		return 1.f;
	}
	const FFaseEnemigoJE& F = DatosEnUso->Fases[FaseJefe - 1];
	return Que == 0 ? F.MultVelocidad : (Que == 1 ? F.MultDano : F.MultTelegrafo);
}

// =====================================================================
// Decidir
// =====================================================================

bool AEnemigoJE::VistaLibre(const APawn* Jugador) const
{
	if (!Jugador) return false;
	const FVector Ojos = GetActorLocation()+FVector(0,0,DatosEnUso->AlturaBarra*.48f);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(VistaEnemigoJE),false,this);
	Q.AddIgnoredActor(Jugador);
	if (bFaunaLocal)
		return !GetWorld()->LineTraceTestByChannel(Ojos,Jugador->GetActorLocation(),ECC_Visibility,Q);
	return !GetWorld()->LineTraceTestByObjectType(Ojos,Jugador->GetActorLocation(),
		FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllStaticObjects),Q);
}

namespace
{
constexpr float RadioCargaJE = 100.f;

float SemiAnchoJE(const FAtaqueEnemigoJE& A)
{
	return FMath::Max(80.f, A.AlcanceGolpe * .6f * FMath::Sqrt(FMath::Max(0.f, 1.f - A.AnchoArco * A.AnchoArco)));
}

bool AlNivelJE(const AActor* Origen, const APawn* P)
{
	const UCapsuleComponent* Capsula = P->FindComponentByClass<UCapsuleComponent>();
	const float Mitad = Capsula ? Capsula->GetScaledCapsuleHalfHeight() : 44.f;
	const FVector Boca = Origen->GetActorLocation() + FVector(0,0,85);
	const FVector Centro = Capsula ? Capsula->GetComponentLocation() : P->GetActorLocation();
	if (FMath::Abs(Centro.Z - Boca.Z) > Mitad + 45.f) return false;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(ImpactoJE),false,Origen);
	Q.AddIgnoredActor(P);
	return !Origen->GetWorld()->LineTraceTestByChannel(Boca,Centro,ECC_Visibility,Q);
}
}

static TAutoConsoleVariable<int32> MaxCercanosJE(TEXT("je.MaxMelee"),2,TEXT("Turnos de contacto por jugador"));
static TAutoConsoleVariable<int32> MaxTiradoresJE(TEXT("je.MaxRango"),1,TEXT("Turnos a distancia por jugador"));

bool AEnemigoJE::TurnoLibre(APawn* Jugador) const
{
	int32 Libres = (UsaProyectilVeta() ? MaxTiradoresJE : MaxCercanosJE).GetValueOnGameThread();
	for (TActorIterator<AEnemigoJE> It(GetWorld()); It; ++It)
	{
		if (It->Objetivo.Get()!=Jugador || It->UsaProyectilVeta()!=UsaProyectilVeta()) continue;
		if (It->EstaPreparando() || It->Estado==EEstadoEnemigoJE::Atacando || It->EnVuelo())
			if (--Libres <= 0) return false;
	}
	return Libres > 0;
}

APawn* AEnemigoJE::BuscarObjetivo() const
{
	// El jugador mas cercano (listo para varios jugadores).
	APawn* Mejor = nullptr;
	float MejorDist = TNumericLimits<float>::Max();
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APawn* P = It->Get() ? It->Get()->GetPawn() : nullptr;
		if (!P)
		{
			continue;
		}
		if (auto* Kit = P->FindComponentByClass<UKitFilo>(); Kit && Kit->EnGracia()) continue;
		const FVector Dif = P->GetActorLocation()-GetActorLocation();
		const float Dd = Dif.SizeSquared2D();
		const float Radio = P == Objetivo.Get() ? DatosEnUso->RadioOlvido : DatosEnUso->RadioDeteccion;
		if (Dd < MejorDist && Dd <= FMath::Square(Radio) && DentroDelTerritorio(P) && FMath::Abs(Dif.Z-85.) <= 320. && VistaLibre(P))
		{
			MejorDist = Dd;
			Mejor = P;
		}
	}
	return Mejor;
}

float AEnemigoJE::DistanciaDeseada(float Distancia) const
{
	// Se acerca a la distancia del ataque disponible que pide estar mas lejos (asi no se pega de mas).
	float Mejor = -1.f;
	for (int32 i = 0; i < DatosEnUso->Ataques.Num(); ++i)
	{
		const FAtaqueEnemigoJE& A = DatosEnUso->Ataques[i];
		if (Distancia >= A.DistanciaMinima && A.Peso > 0.f && A.FaseMinima <= FaseJefe && Tiempo >= ListoEn[i])
		{
			Mejor = FMath::Max(Mejor, A.DistanciaParaUsar);
		}
	}
	return Mejor >= 0.f ? Mejor : 190.f;
}

int32 AEnemigoJE::ElegirAtaque(float Distancia) const
{
	float Total = 0.f;
	TArray<int32, TInlineAllocator<8>> Validos;
	for (int32 i = 0; i < DatosEnUso->Ataques.Num(); ++i)
	{
		const FAtaqueEnemigoJE& A = DatosEnUso->Ataques[i];
		if (Distancia >= A.DistanciaMinima && A.Peso > 0.f && A.FaseMinima <= FaseJefe && Tiempo >= ListoEn[i] && Distancia <= A.DistanciaParaUsar + 1.f)
		{
			Validos.Add(i);
			Total += A.Peso;
		}
	}
	float Tiro = FMath::FRand() * Total;
	for (int32 i : Validos)
	{
		Tiro -= DatosEnUso->Ataques[i].Peso;
		if (Tiro <= 0.f)
		{
			return i;
		}
	}
	return Validos.Num() > 0 ? Validos.Last() : INDEX_NONE;
}

// =====================================================================
// Tick
// =====================================================================

void AEnemigoJE::EmitirVoz(FName Evento,float Ganancia) const
{
	if (DatosEnUso && !DatosEnUso->BancoAudio.IsNone() && !Evento.IsNone())
		AudioJE::Local(this,DatosEnUso->BancoAudio.ToString()+TEXT("_")+Evento.ToString(),Ganancia);
}

bool AEnemigoJE::DentroDelTerritorio(const APawn* P) const
{
	if (!bFaunaLocal) return true;
	const float Radio = EsVoladorVeta() ? 2450.f : UsaProyectilVeta() ? 1460.f : 2650.f;
	return FVector::DistSquared2D(P->GetActorLocation(),Casa) <= FMath::Square(Radio);
}

void AEnemigoJE::Explorar(float Dt, TFunctionRef<void(const FVector&)> Mover)
{
	const FVector Aqui = GetActorLocation();
	const bool Aire = EsVoladorVeta();
	const bool Guardia = UsaProyectilVeta() && !Aire;
	const double Radio = Aire ? 275. : Guardia ? 85. : 230.;
	const double Lejos = FVector::Dist2D(Aqui,Casa);
	const bool Rastro = Tiempo < HastaRastro;
	const bool Volver = !Rastro && Lejos > Radio+20.;
	if (!bZonaActiva && !Volver) return;

	if (!Rastro && !Volver && Tiempo >= SiguienteRonda)
	{
		const float Angulo = FMath::FRandRange(-PI,PI);
		DestinoRonda = Casa + FVector(FMath::Cos(Angulo),FMath::Sin(Angulo),0)*Radio;
		SiguienteRonda = Tiempo + (Aire ? 3.1f : Guardia ? 6.5f : 4.8f) + FMath::FRandRange(0.f,1.2f);
		RevisarAvance = Tiempo+.7f;
		ControlAvance = Aqui;
	}
	const FVector Meta = Rastro ? UltimaVista : Volver ? Casa : DestinoRonda;
	const FVector Delta = Meta-Aqui;
	const float Distancia = Delta.Size2D();
	const float Margen = Rastro ? (Guardia ? 425.f : 65.f) : 15.f;
	if (Distancia > 1.f && Distancia <= Margen)
		SetActorRotation(FMath::RInterpTo(GetActorRotation(),Delta.GetSafeNormal2D().Rotation(),Dt,5.f));
	FVector Paso = FVector::ZeroVector;
	if (Distancia > Margen)
	{
		const float Ritmo = Rastro ? .84f : Volver ? .68f : Aire ? .51f : .41f;
		const FVector Rumbo=RumboVeta(Meta,Delta.GetSafeNormal2D());
		if(!Rumbo.IsNearlyZero())
			SetActorRotation(FMath::RInterpTo(GetActorRotation(),Rumbo.Rotation(),Dt,8.f));
		Paso = Rumbo*FMath::Min(Distancia-Margen,DatosEnUso->Velocidad*Ritmo*Dt);
		if (Tiempo>=RevisarAvance)
		{
			// Si una pared corta la ruta, interrumpir la búsqueda en vez de empujarla.
			if (FVector::DistSquared2D(Aqui,ControlAvance)<144.)
			{
				HastaRastro = -1.f;
				DestinoRonda = Aqui;
				SiguienteRonda = Tiempo + 1.2f;
				Paso = FVector::ZeroVector;
			}
			ControlAvance = Aqui;
			RevisarAvance = Tiempo+.7f;
		}
	}
	if (Aire)
	{
		const double Z = Casa.Z + 32.*FMath::Sin(Tiempo*1.7 + GetUniqueID()%7);
		Paso.Z=FMath::Clamp(Z-Aqui.Z,-85.*Dt,85.*Dt);
	}
	if (!Paso.IsNearlyZero()) Mover(Paso);
}


void AEnemigoJE::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!DatosEnUso)
	{
		return;
	}
	Tiempo += DeltaSeconds;
	Reloj -= DeltaSeconds;
	Golpeado = FMath::Max(0.f, Golpeado - DeltaSeconds);
	SinDano += DeltaSeconds;
	TextoFaseRestante = FMath::Max(0.f, TextoFaseRestante - DeltaSeconds);
	// El aguante vuelve si pasa un rato sin recibir golpes.
	if (DatosEnUso->Aguante > 0.f && SinDano > 2.5f)
	{
		AguanteActual = FMath::Min(DatosEnUso->Aguante, AguanteActual + DatosEnUso->Aguante * 0.3f * DeltaSeconds);
	}

	// Barrido horizontal en dos tramos: el segundo desliza sobre la pared.
	auto Desplazar = [this](const FVector& Delta)
	{
		if (Delta.IsNearlyZero()) return;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(DesplazamientoJE),false,this);
		// El piso modular también puede ser WorldDynamic. Visibility incluye obstáculos y omite las cápsulas de enemigos.
		const float R=CapsulaCuerpo->GetScaledCapsuleRadius();
		const float Mitad=CapsulaCuerpo->GetScaledCapsuleHalfHeight();
		const FCollisionShape Volumen=bFaunaLocal ? FCollisionShape::MakeCapsule(R,FMath::Max(R,Mitad-6.f)) : FCollisionShape::MakeSphere(R);
		const FVector Eje(0,0,bFaunaLocal ? (EsVoladorVeta() ? Mitad : Mitad+6.f) : R+12);
		FVector P=GetActorLocation(), Restante=Delta;
		for (int32 I=0;I<2;++I)
		{
			FHitResult Hit;
			if (!GetWorld()->SweepSingleByChannel(Hit,P+Eje,P+Eje+Restante,FQuat::Identity,ECC_Visibility,Volumen,Q))
			{ P+=Restante; break; }
			if (Hit.bStartPenetrating) { P+=Hit.Normal*(Hit.PenetrationDepth+.5f); continue; }
			P+=Restante*Hit.Time+Hit.Normal*.5f;
			Restante=FVector::VectorPlaneProject(Restante*(1-Hit.Time),Hit.Normal);
			Restante.Z=0;
		}
		if(EsVoladorVeta()) { SetActorLocation(P); return; }
		FHitResult Piso;
		if (GetWorld()->LineTraceSingleByChannel(Piso,P+FVector(0,0,bFaunaLocal ? 26 : 40),P-FVector(0,0,bFaunaLocal ? 35 : 85),ECC_Visibility,Q)
			&& Piso.ImpactNormal.Z>.7f)
		{
			P.Z=Piso.ImpactPoint.Z;
			SetActorLocation(P);
		}
	};

	// Empuje de los golpes (se va frenando).
	if (!Empuje.IsNearlyZero())
	{
		Desplazar(Empuje * DeltaSeconds);
		Empuje = FMath::VInterpTo(Empuje, FVector::ZeroVector, DeltaSeconds, 8.f);
	}

	// Un solo saqueador por carretilla. Los demás conservan sus turnos de combate.
	if(auto* Mina=Cast<APlanetaMinas>(GetOwner()); Mina && Mina->Carretilla.IsValid())
	{
		if(Tipo()==ETipoEnemigoJE::Normal && (Estado==EEstadoEnemigoJE::Quieto || Estado==EEstadoEnemigoJE::Persiguiendo) && Golpeado<=0 &&
			Mina->Carretilla->Saquear(this,DeltaSeconds,Desplazar,DatosEnUso->Velocidad))
		{
			Estado=EEstadoEnemigoJE::Persiguiendo;
			ActualizarAviso();
			ActualizarCuerpo(DeltaSeconds);
			return;
		}
	}
	// Separar percepción y locomoción. Escalonar las consultas de los grupos.
	if (Tiempo >= ProximaPercepcion && (Estado == EEstadoEnemigoJE::Quieto || Estado == EEstadoEnemigoJE::Persiguiendo))
	{
		Objetivo = BuscarObjetivo();
		if (bFaunaLocal)
		{
			if (Objetivo.IsValid())
			{
				// No actualizar esta posición mientras la presa esté tras cobertura.
				UltimaVista = Objetivo->GetActorLocation();
				HastaRastro = Tiempo + (EsVoladorVeta() ? 2.6f : UsaProyectilVeta() ? 1.6f : 3.4f);
				ControlAvance = GetActorLocation();
				RevisarAvance = Tiempo + .65f;
				DestinoRonda = Casa;
				SiguienteRonda = HastaRastro + .6f;
			}
			bZonaActiva = Objetivo.IsValid() || HastaRastro > Tiempo;
			for (FConstPlayerControllerIterator It=GetWorld()->GetPlayerControllerIterator(); It && !bZonaActiva; ++It)
			{
				const APawn* P = It->Get() ? It->Get()->GetPawn() : nullptr;
				bZonaActiva = P && FVector::DistSquared(P->GetActorLocation(),Casa)<FMath::Square(3250.);
			}
		}
		ProximaPercepcion = Tiempo + (Objetivo.IsValid() ? .09f : .22f) + .004f*(GetUniqueID()%9);
		Separacion = FVector::ZeroVector;
		if (Objetivo.IsValid())
		{
			if (const USubsistemaCombateJE* Sub = USubsistemaCombateJE::De(this))
			{
				for (const AActor* Otro : Sub->EnArco(GetActorLocation(),GetActorForwardVector(),135.f,-1.f,this))
				{
					const FVector D = GetActorLocation()-Otro->GetActorLocation();
					if (Otro->IsA<AEnemigoJE>() && FMath::Abs(D.Z)<100.)
						Separacion += D.GetSafeNormal2D() * (1.-D.Size2D()/195.);
				}
			}
		}
	}
	APawn* Jugador = Objetivo.Get();
	// Una flecha o un aturdimiento pueden saltarse la transición desde Quieto.
	if(Tipo()!=ETipoEnemigoJE::Normal && EstaVivo() && Jugador && !IsHidden() && Jugador->GetDistanceTo(this)<DatosEnUso->RadioOlvido)
		CrearBarraJefe();
	EsperaVoz -= DeltaSeconds;
	if (Estado==EEstadoEnemigoJE::Quieto && EsperaVoz<=0)
	{
		EmitirVoz(DatosEnUso->SonidoReposo,.19f);
		EsperaVoz=FMath::FRandRange(3.4f,6.7f);
	}
	if (Estado!=EEstadoEnemigoJE::Persiguiendo) UltimoApoyo=GetActorLocation();
	else if (FVector::DistSquared2D(UltimoApoyo,GetActorLocation())>FMath::Square(85.f) || (EsVoladorVeta() && EsperaVoz<=0))
	{
		EmitirVoz(DatosEnUso->SonidoPaso,.23f);
		UltimoApoyo=GetActorLocation();
		EsperaVoz=.39f;
	}
	FVector Hacia = Jugador ? Jugador->GetActorLocation() - GetActorLocation() : FVector::ZeroVector;
	if(EsVoladorVeta() && Jugador && Estado==EEstadoEnemigoJE::Persiguiendo)
	{
		const float Dz=Hacia.Z+57.f+23.f*FMath::Sin(2.6f*Tiempo);
		Desplazar(FVector(0,0,FMath::Clamp(Dz,-110.f*DeltaSeconds,110.f*DeltaSeconds)));
	}
	Hacia.Z = 0.f;
	const float Dist = Hacia.Size();
	const float Vel = DatosEnUso->Velocidad * MultFase(0);

	switch (Estado)
	{
	case EEstadoEnemigoJE::Quieto:
		if (!Jugador && bFaunaLocal && Golpeado<=0.f) Explorar(DeltaSeconds,Desplazar);
		if (Jugador && Dist < DatosEnUso->RadioDeteccion)
		{
			Estado = EEstadoEnemigoJE::Persiguiendo;
			if (DatosEnUso->Tipo == ETipoEnemigoJE::MiniJefe || DatosEnUso->Tipo == ETipoEnemigoJE::Jefe)
			{
				CrearBarraJefe();
			}
		}
		break;

	case EEstadoEnemigoJE::Persiguiendo:
	{
		if (!Jugador || Dist > DatosEnUso->RadioOlvido)
		{
			QuitarBarraJefe();
			Estado = EEstadoEnemigoJE::Quieto;
			break;
		}
		if (Dist > 1.f)
		{
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), Hacia.Rotation(), 1.f, DatosEnUso->Giro > 0.f ? 1.f-FMath::Exp(-DatosEnUso->Giro*DeltaSeconds) : 1.f));
		}
		float Deseada = UsaProyectilVeta() ? DatosEnUso->Ataques[0].DistanciaParaUsar*.82f : DistanciaDeseada(Dist);
		// Aunque esté a distancia de carga, buscar el puente si falta suelo entre ambos.
		FVector FinCarga;
		const bool CargaCortada=bFaunaLocal && !UsaProyectilVeta() && Dist<=Deseada && Dist>155.f
			&& !TramoVeta(GetActorLocation(),Jugador->GetActorLocation(),FinCarga);
		if(CargaCortada) Deseada=110.f;
		if(UsaProyectilVeta() && Dist>1.f && Dist<=Deseada)
		{
			const FVector Frente=Hacia/Dist;
			// La Polilla describe pasadas largas. El Fundidor aguanta su puesto salvo a quemarropa.
			const float Lateral = !bFaunaLocal ? FMath::Sin(Tiempo*1.6f)*.58f :
				EsVoladorVeta() ? .72f*FMath::Sin(Tiempo*.92f + GetUniqueID()%7) : 0.f;
			const float Retroceso = Dist<Deseada*.57f ? .76f : 0.f;
			Desplazar((FVector(-Frente.Y,Frente.X,0)*Lateral - Frente*Retroceso)*Vel*DeltaSeconds);
		}
		if(Tipo()!=ETipoEnemigoJE::Normal && Dist>1 && Dist<CapsulaCuerpo->GetScaledCapsuleRadius()+66)
			Desplazar(-Hacia.GetSafeNormal2D()*FMath::Min(175.f*DeltaSeconds,CapsulaCuerpo->GetScaledCapsuleRadius()+66-Dist));
		if (Dist > Deseada)
		{
			const FVector Directo = (Hacia / Dist + Separacion.GetClampedToMaxSize(.85)).GetSafeNormal2D();
			const FVector Rumbo = RumboVeta(Jugador->GetActorLocation(),Directo);
			if (bFaunaLocal && !Rumbo.IsNearlyZero() && FVector::DotProduct(Directo,Rumbo)<.99)
				SetActorRotation(FMath::RInterpTo(GetActorRotation(),Rumbo.Rotation(),DeltaSeconds,16.f));
			const float Aproximacion = FMath::Lerp(.45f,1.f,FMath::SmoothStep(0.f,125.f,Dist-Deseada));
			Desplazar(Rumbo * FMath::Min(Vel * Aproximacion * DeltaSeconds, Dist - Deseada));
		}
		if (Reloj <= 0.f && Jugador->GetActorLocation().Z-GetActorLocation().Z < DatosEnUso->AlturaBarra+60.f)
		{
			const int32 i = ElegirAtaque(Dist);
			FVector Apoyo;
			if (i != INDEX_NONE && VistaLibre(Jugador) && TurnoLibre(Jugador)
				&& (!bFaunaLocal || DatosEnUso->Ataques[i].Forma!=EFormaAtaqueEnemigoJE::Embestida ||
					(!CargaCortada && TramoVeta(GetActorLocation(),GetActorLocation()+GetActorForwardVector()*FMath::Min(Dist,DatosEnUso->Ataques[i].DistanciaEmbestida),Apoyo))) && (UsaProyectilVeta() ?
				!GetWorld()->LineTraceTestByChannel(CapsulaCuerpo->GetComponentLocation(),Jugador->GetActorLocation(),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))
				: AlNivelJE(this,Jugador))
				&& (DatosEnUso->Ataques[i].Forma == EFormaAtaqueEnemigoJE::Area
					|| FVector::DotProduct(GetActorForwardVector(),Hacia.GetSafeNormal()) >= .92f))
			{
				EmpezarAtaque(i);
			}
		}
		break;
	}

	case EEstadoEnemigoJE::Telegrafiando:
		if (Reloj <= 0.f)
		{
			const FAtaqueEnemigoJE* A = AtaqueActual();
			if (A && A->Forma == EFormaAtaqueEnemigoJE::Embestida)
			{
				Estado = EEstadoEnemigoJE::Atacando;
				InicioEmbestida = GetActorLocation();
				AvanceEmbestida = 0.f;
				GolpeadosEmbestida.Reset();
				Reloj = 0.35f;
				EmitirVoz(A->SonidoAtaque);
				AlGolpear(*A);
			}
			else
			{
				Golpear();
			}
		}
		break;

	case EEstadoEnemigoJE::Atacando:
	{
		const float ContactoCarga=Tipo()==ETipoEnemigoJE::Normal ? RadioCargaJE :
			CapsulaCuerpo->GetScaledCapsuleRadius()+63.f;
		// Embestida: recorre su distancia en 0.35 s y golpea a todo lo que toca en el camino.
		const FAtaqueEnemigoJE* A = AtaqueActual();
		if (!A)
		{
			TerminarAtaque();
			break;
		}
		const FVector Desde = GetActorLocation();
		float Paso = FMath::Min(A->DistanciaEmbestida - AvanceEmbestida, A->DistanciaEmbestida * DeltaSeconds / 0.35f);
		// Primer contacto del corredor con una cápsula. Evita atravesarla a FPS bajos.
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			APawn* PeonEnRuta = It->Get() ? It->Get()->GetPawn() : nullptr;
			if (!PeonEnRuta) continue;
			const FVector V = PeonEnRuta->GetActorLocation() - Desde;
			const float Frente = FVector::DotProduct(V,GetActorForwardVector());
			const float Lado = FVector::DotProduct(V,GetActorRightVector());
			if (Frente < 0.f || Frente > Paso + ContactoCarga || FMath::Abs(Lado) >= ContactoCarga) continue;
			const float Contacto = Frente - FMath::Sqrt(ContactoCarga * ContactoCarga - Lado * Lado);
			if (Contacto <= Paso && AlNivelJE(this,PeonEnRuta))
				Paso = FMath::Min(Paso,FMath::Max(0.f,Contacto + .05f));
		}
		AvanceEmbestida += Paso;
		Desplazar(GetActorForwardVector() * Paso);
		const FVector Hasta = GetActorLocation();
		const bool Bloqueada = FVector::DotProduct(Hasta - Desde,GetActorForwardVector()) + .1f < Paso;
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			APawn* P = It->Get() ? It->Get()->GetPawn() : nullptr;
			if (!P || GolpeadosEmbestida.Contains(P)) continue;
			FVector Centro = P->GetActorLocation();
			Centro.Z = Desde.Z;
			const FVector Cerca = FMath::ClosestPointOnSegment(Centro,Desde,FVector(Hasta.X,Hasta.Y,Desde.Z));
			const FVector Relativo = Centro - InicioEmbestida;
			if (FVector::DotProduct(Relativo,GetActorForwardVector()) >= 0.f
				&& FMath::Abs(FVector::DotProduct(Relativo,GetActorRightVector())) <= ContactoCarga
				&& FVector::Dist2D(Centro,Cerca) <= ContactoCarga && AlNivelJE(this,P))
			{
				GolpeadosEmbestida.Add(P);
				GolpearA(P, *A);
				if (Estado != EEstadoEnemigoJE::Atacando) break;
			}
		}
		if (Estado != EEstadoEnemigoJE::Atacando) break;
		if (!GolpeadosEmbestida.IsEmpty() || Bloqueada || Reloj <= 0.f || AvanceEmbestida >= A->DistanciaEmbestida)
		{
			TerminarAtaque();
		}
		break;
	}

	case EEstadoEnemigoJE::Recuperando:
		if (Reloj <= 0.f)
		{
			Estado = EEstadoEnemigoJE::Persiguiendo;
			Reloj = FMath::FRandRange(DatosEnUso->PausaEntreAtaques.X, DatosEnUso->PausaEntreAtaques.Y);
		}
		break;

	case EEstadoEnemigoJE::Stagger:
	case EEstadoEnemigoJE::Aturdido:
		if (Reloj <= 0.f)
		{
			Estado = EEstadoEnemigoJE::Persiguiendo;
			Reloj = 0.6f;
		}
		break;

	case EEstadoEnemigoJE::Muerto:
		if (Reloj <= 0.f)
		{
			if (DatosEnUso->bReaparece)
			{
				Reaparecer();
			}
			else
			{
				Destroy();
				return;
			}
		}
		break;
	}

	ActualizarAviso();
	ActualizarCuerpo(DeltaSeconds);
}

void AEnemigoJE::ActualizarCuerpo(float Dt)
{
	// Cuerpo por defecto (enemigos solo con datos): respira, se agranda al avisar, tiembla al recibir golpes,
	// se inclina en el stagger y se encoge al morir.
	if (!Malla->GetStaticMesh() || !DatosEnUso)
	{
		return;
	}
	const float Resp = 1.f + FMath::Sin(Tiempo * 3.f) * 0.03f;
	float Escala = Resp * (1.f + 0.2f * ProgresoTelegrafo());
	if (Estado == EEstadoEnemigoJE::Muerto)
	{
		Escala = FMath::Max(0.01f, RestanteMuerte());
	}
	Escala *= 1.f - 0.07f * FuerzaGolpeado();
	Malla->SetRelativeScale3D(DatosEnUso->EscalaMalla * Escala);
	Malla->SetRelativeLocation(DesplazamientoGolpe());
	Malla->SetRelativeRotation((Estado == EEstadoEnemigoJE::Stagger ? FRotator(-18.f, 0.f, 8.f * FMath::Sin(Tiempo * 14.f)) : FRotator::ZeroRotator) + LadeoGolpe());
}

// =====================================================================
// Atacar
// =====================================================================

void AEnemigoJE::EmpezarAtaque(int32 i)
{
	const FAtaqueEnemigoJE& A = DatosEnUso->Ataques[i];
	Elegido = i;
	Estado = EEstadoEnemigoJE::Telegrafiando;
	TelegrafoTotal = A.Telegrafo * MultFase(2);
	Reloj = TelegrafoTotal;
	ListoEn[i] = Tiempo + TelegrafoTotal + A.Enfriamiento;
	// Instinto de Filo (y cualquier aviso de peligro de los personajes).
	for (UKitFilo* Kit : UKitFilo::Kits())
	{
		Kit->AvisoDeAtaque(this, TelegrafoTotal);
	}
	// La forma del aviso en el piso.
	const bool bArea = A.Forma == EFormaAtaqueEnemigoJE::Area;
	AvisoBorde->SetStaticMesh(bArea ? Cilindro : Cubo);
	AvisoRelleno->SetStaticMesh(bArea ? Cilindro : Cubo);
	if (MatBorde && MatRelleno)
	{
		MatBorde->SetVectorParameterValue(TEXT("Color"), A.ColorAviso);
		MatRelleno->SetVectorParameterValue(TEXT("Color"), A.ColorAviso);
		MatBorde->SetScalarParameterValue(TEXT("Fuerza"), 0.35f);
	}
	if(A.bEsquirla && FaseJefe>0 && MatBorde)
	{
		if(Abanico.IsEmpty()) for(int32 I=0;I<2;++I)
		{
			auto* Haz=NewObject<UStaticMeshComponent>(this);
			Haz->SetupAttachment(Raiz);
			Haz->SetStaticMesh(Cubo);
			Haz->SetMaterial(0,MatBorde);
			Haz->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Haz->SetCastShadow(false);
			Haz->RegisterComponent();
			Abanico.Add(Haz);
		}
		for(int32 I=0;I<Abanico.Num();++I)
		{
			auto* Haz=Abanico[I].Get();
			const FRotator Angulo(0,I?14:-14,0);
			const float Largo=A.AlcanceGolpe-105;
			Haz->SetRelativeLocationAndRotation((FVector(105,0,3)+Angulo.Vector()*Largo*.5)/GetActorScale3D(),Angulo);
			Haz->SetRelativeScale3D(FVector(Largo/100,.45,.02)/GetActorScale3D());
			Haz->SetVisibility(true);
		}
	}
	MostrarAviso(true);
	if (Tipo() == ETipoEnemigoJE::Normal)
		EmitirVoz(A.SonidoAviso,.94f);
	else
		AudioJE::Local(this, A.bEsquirla ? TEXT("Nido_Cristal_Aviso") :
			A.Forma == EFormaAtaqueEnemigoJE::Embestida ? TEXT("Nido_Carga_Aviso") :
			bArea ? TEXT("Nido_Pulso_Aviso") : TEXT("Nido_Garra_Aviso"), .82f);
	AlEmpezarAtaque(A);
}

void AEnemigoJE::MostrarAviso(bool bVisible)
{
	if(!bVisible) for(auto Haz:Abanico) if(Haz.IsValid()) Haz->SetVisibility(false);
	AvisoBorde->SetVisibility(bVisible && MatBorde != nullptr);
	AvisoRelleno->SetVisibility(bVisible && MatRelleno != nullptr);
}

void AEnemigoJE::ActualizarAviso()
{
	const FAtaqueEnemigoJE* A = AtaqueActual();
	if (Estado != EEstadoEnemigoJE::Telegrafiando || !A)
	{
		MostrarAviso(false);
		return;
	}
	const float P = ProgresoTelegrafo();
	const float Z = EsVoladorVeta() ? -145.f : 3.f;
	// El relleno crece desde el enemigo hasta cubrir la zona: cuando llena el borde, golpea.
	switch (A->Forma)
	{
	case EFormaAtaqueEnemigoJE::Area:
	{
		const float S = A->AlcanceGolpe * 2.f / 100.f;
		AvisoBorde->SetRelativeLocation(FVector(0.f, 0.f, Z));
		AvisoBorde->SetRelativeScale3D(FVector(S, S, 0.02f));
		AvisoRelleno->SetRelativeLocation(FVector(0.f, 0.f, Z + 1.f));
		AvisoRelleno->SetRelativeScale3D(FVector(S * P, S * P, 0.02f));
		break;
	}
	default:
	{
		const bool bEmb = A->Forma == EFormaAtaqueEnemigoJE::Embestida;
		const float RadioAviso=Tipo()==ETipoEnemigoJE::Normal ? RadioCargaJE : CapsulaCuerpo->GetScaledCapsuleRadius()+63.f;
		const float Largo = bEmb ? A->DistanciaEmbestida + RadioAviso : A->AlcanceGolpe;
		const float Ancho = (UsaProyectilVeta() || A->bEsquirla) ? 52.f : 2.f * (bEmb ? RadioAviso : SemiAnchoJE(*A));
		AvisoBorde->SetRelativeLocation(FVector(Largo * 0.5f, 0.f, Z));
		AvisoBorde->SetRelativeScale3D(FVector(Largo / 100.f, Ancho / 100.f, 0.02f));
		AvisoRelleno->SetRelativeLocation(FVector(Largo * P * 0.5f, 0.f, Z + 1.f));
		AvisoRelleno->SetRelativeScale3D(FVector(FMath::Max(0.01f, Largo * P / 100.f), Ancho / 100.f, 0.02f));
		break;
	}
	}
	// El alcance del golpe está en centímetros de mundo, incluso en jefes ampliados.
	if(Tipo()==ETipoEnemigoJE::Jefe || Tipo()==ETipoEnemigoJE::MiniJefe)
	{
		const FVector Escala=GetActorScale3D();
		for(auto* Indicador : {AvisoBorde.Get(),AvisoRelleno.Get()})
		{
			Indicador->SetRelativeLocation(Indicador->GetRelativeLocation()/Escala);
			Indicador->SetRelativeScale3D(Indicador->GetRelativeScale3D()/Escala);
		}
	}
	if (MatRelleno)
	{
		// Al final parpadea: ya viene.
		const float Parpadeo = P > 0.75f ? 0.6f + 0.4f * FMath::Abs(FMath::Sin(Tiempo * 30.f)) : 1.f;
		MatRelleno->SetScalarParameterValue(TEXT("Fuerza"), (0.6f + 1.2f * P) * Parpadeo);
	}
}

void AEnemigoJE::Golpear()
{
	const FAtaqueEnemigoJE* A = AtaqueActual();
	if (!A)
	{
		TerminarAtaque();
		return;
	}
	EmitirVoz(A->SonidoAtaque);
	AlGolpear(*A);
	if(UsaProyectilVeta() || A->bEsquirla){TerminarAtaque(); return;}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APawn* P = It->Get() ? It->Get()->GetPawn() : nullptr;
		if (!P)
		{
			continue;
		}
		FVector Hacia = P->GetActorLocation() - GetActorLocation();
		Hacia.Z = 0.f;
		const bool bDentro = Hacia.Size() < A->AlcanceGolpe
			&& (A->Forma == EFormaAtaqueEnemigoJE::Area || (FVector::DotProduct(Hacia.GetSafeNormal(), GetActorForwardVector()) > A->AnchoArco
				&& FMath::Abs(FVector::DotProduct(Hacia,GetActorRightVector())) <= SemiAnchoJE(*A)));
		if (bDentro && AlNivelJE(this,P))
		{
			GolpearA(P, *A);
			if (Estado != EEstadoEnemigoJE::Telegrafiando) return;
		}
	}
	TerminarAtaque();
}

void AEnemigoJE::GolpearA(APawn* Jugador, const FAtaqueEnemigoJE& A)
{
	const float Z = Jugador->GetActorLocation().Z-GetActorLocation().Z;
	if (Z < -35.f || Z > DatosEnUso->AlturaBarra+60.f || !VistaLibre(Jugador)) return;
	const float Dano = A.Dano * MultFase(1);
	for (UKitFilo* Kit : UKitFilo::Kits())
	{
		if (Kit->GetOwner() == Jugador)
		{
			Kit->RecibirGolpe(this, Dano, !A.bBloqueable);
			return;
		}
	}
	// Otros personajes (cuando existan) reciben el dano comun.
	FInfoDanoJE Info;
	Info.Cantidad = Dano;
	Info.Causante = this;
	Info.Origen = GetActorLocation();
	ULibreriaCombateJE::AplicarDano(Jugador, Info);
}

void AEnemigoJE::TerminarAtaque()
{
	const FAtaqueEnemigoJE* A = AtaqueActual();
	Estado = EEstadoEnemigoJE::Recuperando;
	Reloj = A ? A->Recuperacion : 1.f;
	MostrarAviso(false);
}

// =====================================================================
// Recibir
// =====================================================================

float AEnemigoJE::FuerzaGolpeado() const
{
	if (Golpeado <= 0.f || GolpeadoTotal <= 0.f)
	{
		return 0.f;
	}
	// Sube de golpe y vuelve suave: t^2 de la fraccion que queda.
	const float A = FMath::Clamp(Golpeado / GolpeadoTotal, 0.f, 1.f);
	return A * A * PesoGolpe;
}

FVector AEnemigoJE::DesplazamientoGolpe() const
{
	const float F = FuerzaGolpeado();
	return F > 0.f ? GetActorTransform().InverseTransformVectorNoScale(DirGolpe) * 14.f * F : FVector::ZeroVector;
}

FRotator AEnemigoJE::LadeoGolpe() const
{
	const float F = FuerzaGolpeado();
	if (F <= 0.f)
	{
		return FRotator::ZeroRotator;
	}
	// Se inclina alejandose del golpe: hacia atras si le pegan de frente, de costado si le pegan al lado.
	const FVector L = GetActorTransform().InverseTransformVectorNoScale(DirGolpe);
	return FRotator(-L.X * 12.f * F, 0.f, L.Y * 12.f * F);
}

float AEnemigoJE::RecibirDanoJE(const FInfoDanoJE& Info)
{
	if (!EstaVivo() || !DatosEnUso || Info.Cantidad <= 0.f)
	{
		return 0.f;
	}
	const float Hecho = UAtributosJE::ReducirPorDefensa(Info.Cantidad, DatosEnUso->Defensa);
	if(auto* Mina=Cast<APlanetaMinas>(GetOwner()); Mina && Mina->Carretilla.IsValid())
		Mina->Carretilla->Interrumpir(this);
	UltimoImpacto=FMath::Min(Vida,Hecho);
	HoraImpacto=GetWorld()->GetTimeSeconds();
	CriticoReciente=Info.bCritico;
	Vida = FMath::Max(0.f, Vida-Hecho);
	SinDano = 0.f;
	FVector Dir = GetActorLocation() - Info.Origen;
	Dir.Z = 0.f;
	// Reaccion: corta en los ligeros, mas larga y marcada en los que empujan (pesados, finales de combo).
	GolpeadoTotal = 0.16f + FMath::Min(Info.Empuje, 800.f) / 4000.f;
	Golpeado = GolpeadoTotal;
	DirGolpe = Dir.GetSafeNormal();
	PesoGolpe = FMath::Clamp(0.45f + Info.Empuje / 1000.f + (Info.bCritico ? 0.2f : 0.f), 0.45f, 1.f);
	const float Fuerza = Info.Empuje > 0.f ? Info.Empuje : FMath::Min(600.f, 150.f + Hecho * 8.f);
	Empuje = Dir.GetSafeNormal() * Fuerza * (1.f - DatosEnUso->ResistenciaEmpuje);
	// Una descarga puede acertar con varias hojas en el mismo instante.
	if (Vida>0 && Tiempo>=ProximaQueja)
	{
		EmitirVoz(DatosEnUso->SonidoHerida,.36f);
		ProximaQueja=Tiempo+.105f;
	}
	AlRecibirGolpe(Info);
	ActualizarBarra();
	if (DatosEnUso->bSangra)
	{
		// A media altura y del lado del golpe; mas sangre cuanto mas pesa, y mucha en el golpe que mata.
		const FVector Herida = GetActorLocation() + FVector(0.f, 0.f, DatosEnUso->AlturaBarra * 0.45f) - DirGolpe * 45.f;
		const float Salpica = Vida <= 0.f ? 3.8f : 0.5f + PesoGolpe + (Info.bCritico ? 0.6f : 0.f);
		ASangreJE::Crear(this, Herida, DirGolpe, Salpica, DatosEnUso->ColorSangre);
	}
	static const bool bRegistrar = FParse::Param(FCommandLine::Get(), TEXT("PruebaCombate"));
	if (bRegistrar)
	{
		UE_LOG(LogTemp, Display, TEXT("ENEMIGO_GOLPE t=%.2f dano=%.1f%s tipo=%s vida=%.0f aguante=%.0f reaccion=%.2fs peso=%.2f"),
			GetWorld()->GetTimeSeconds(), Hecho, Info.bCritico ? TEXT(" CRITICO") : TEXT(""), *Info.Tipo.ToString(), Vida, AguanteActual,
			GolpeadoTotal, PesoGolpe);
	}
	if (Vida <= 0.f)
	{
		Morir();
		return Hecho;
	}
	RevisarFase();
	if (Estado == EEstadoEnemigoJE::Quieto)
	{
		Estado = EEstadoEnemigoJE::Persiguiendo;
	}
	// Aguante: los golpes pesados lo gastan mas. Al romperse, se tambalea (y pierde el ataque que preparaba).
	if (DatosEnUso->Aguante > 0.f && Estado != EEstadoEnemigoJE::Stagger)
	{
		const bool bPesado = Info.Tipo == EtiquetasJE::Ataque_Pesado.GetTag() || Info.Tipo == EtiquetasJE::Ataque_Aereo.GetTag();
		AguanteActual -= Hecho * (bPesado ? 1.5f : 1.f);
		if (AguanteActual <= 0.f)
		{
			Stagger();
		}
	}
	if (Info.Aturdir > 0.f && EstaVivo())
	{
		Aturdir(Info.Aturdir);
	}
	return Hecho;
}

void AEnemigoJE::Stagger()
{
	if (FParse::Param(FCommandLine::Get(), TEXT("PruebaCombate")))
	{
		UE_LOG(LogTemp, Display, TEXT("ENEMIGO_STAGGER t=%.2f"), GetWorld()->GetTimeSeconds());
	}
	AguanteActual = DatosEnUso->Aguante;
	Estado = EEstadoEnemigoJE::Stagger;
	Reloj = DatosEnUso->DuracionStagger;
	Empuje *= 1.6f;
	MostrarAviso(false);
	EmitirVoz(DatosEnUso->SonidoStagger);
	AlStagger();
}

void AEnemigoJE::Aturdir(float Segundos)
{
	if (!EstaVivo() || !DatosEnUso)
	{
		return;
	}
	Segundos *= 1.f - DatosEnUso->ResistenciaAturdir;
	if (Segundos < 0.05f)
	{
		return;
	}
	if (Estado == EEstadoEnemigoJE::Stagger)
	{
		Reloj = FMath::Max(Reloj, Segundos);
		return;
	}
	if (Estado != EEstadoEnemigoJE::Aturdido || Reloj < Segundos)
	{
		Reloj = Segundos;
	}
	const auto* KitPresa = Objetivo.IsValid() ? Objetivo->FindComponentByClass<UKitFilo>() : nullptr;
	if (Estado != EEstadoEnemigoJE::Aturdido && !(KitPresa && KitPresa->EstaMuerto()))
		EmitirVoz(DatosEnUso->SonidoStagger);
	Estado = EEstadoEnemigoJE::Aturdido;
	MostrarAviso(false);
}

void AEnemigoJE::RevisarFase()
{
	const float Frac = Vida / VidaMaxima();
	while (DatosEnUso->Fases.IsValidIndex(FaseJefe) && Frac <= DatosEnUso->Fases[FaseJefe].UmbralVida)
	{
		TextoFase = DatosEnUso->Fases[FaseJefe].Aviso;
		TextoFaseRestante = TextoFase.IsEmpty() ? 0.f : 3.f;
		++FaseJefe;
		AlCambiarFase(FaseJefe);
		AudioJE::Local(this,TEXT("Nido_Fase"),.88f);
	}
}

void AEnemigoJE::Morir()
{
	Estado = EEstadoEnemigoJE::Muerto;
	Reloj = DatosEnUso->TiempoMuerte;
	CapsulaCuerpo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MostrarAviso(false);
	ActualizarBarra();
	QuitarBarraJefe();
	EmitirVoz(DatosEnUso->SonidoMorir);
	AlMorir();
}

void AEnemigoJE::Reaparecer()
{
	SetActorLocation(Casa);
	Vida = VidaMaxima();
	AguanteActual = DatosEnUso->Aguante;
	FaseJefe = 0;
	Estado = EEstadoEnemigoJE::Quieto;
	Reloj = 1.f;
	Empuje = FVector::ZeroVector;
	CapsulaCuerpo->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	ActualizarBarra();
	AlReaparecer();
}

// =====================================================================
// Barra de jefe (arriba al centro de la pantalla)
// =====================================================================

void AEnemigoJE::CrearBarraJefe()
{
	if (BarraJefe.IsValid() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}
	TWeakObjectPtr<AEnemigoJE> Yo(this);
	const bool bJefe = Tipo() == ETipoEnemigoJE::Jefe;
	const float AnchoBarra = bJefe ? 720.f : 520.f;
	const FLinearColor ColorBarra = bJefe ? FLinearColor(0.85f, 0.18f, 0.12f) : FLinearColor(0.9f, 0.55f, 0.15f);
	BarraJefe = SNew(SOverlay)
		.Visibility_Lambda([Yo]() { return !Yo.IsValid() || !Yo->EstaVivo() || Yo->IsHidden() || UInterfazJE::HayMenu(Yo.Get()) ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.f, 118.f, 0.f, 0.f))
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(.008f,.012f,.026f,.76f)).Padding(9,4)
			[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			.HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", bJefe ? 18 : 14))
				.ColorAndOpacity(FLinearColor(1.f, 0.93f, 0.85f))
				.ShadowOffset(FVector2D(1.f, 1.f))
				.Text_Lambda([Yo]() { if(!Yo.IsValid()) return FText::GetEmpty();
					return FText::FromString(FString::Printf(TEXT("%s   /   FASE %d     %d / %d"),*Yo->NombreVisible().ToString(),
						Yo->FaseJefe+1,FMath::CeilToInt(Yo->VidaActual()),FMath::CeilToInt(Yo->VidaMaxima()))); })
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.f, 4.f))
			[
				SNew(SBox)
				.WidthOverride(AnchoBarra)
				.HeightOverride(bJefe ? 18.f : 14.f)
				[
					SNew(SBorder)
					.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
					.BorderBackgroundColor(FLinearColor(0.02f, 0.02f, 0.03f, 0.8f))
					.Padding(FMargin(2.f))
					.HAlign(HAlign_Left)
					[
						SNew(SBox)
						.WidthOverride_Lambda([Yo, AnchoBarra]() { return Yo.IsValid() ? FOptionalSize((AnchoBarra - 4.f) * FMath::Clamp(Yo->VidaActual() / Yo->VidaMaxima(), 0.f, 1.f)) : FOptionalSize(0.f); })
						[
							SNew(SBorder)
							.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
							.BorderBackgroundColor(ColorBarra)
						]
					]
				]
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Italic", 12))
				.ColorAndOpacity(FLinearColor(1.f, 0.7f, 0.4f))
				.Text_Lambda([Yo]() { if(!Yo.IsValid()) return FText::GetEmpty();
					if(Yo->EstaPreparando() && Yo->AtaqueActual()) return FText::FromName(Yo->AtaqueActual()->Nombre);
					return Yo->TextoFaseRestante > 0.f ? Yo->TextoFase : FText::GetEmpty(); })
			]
			]
		];
	GEngine->GameViewport->AddViewportWidgetContent(BarraJefe.ToSharedRef(), 32);
}

void AEnemigoJE::QuitarBarraJefe()
{
	if (BarraJefe.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(BarraJefe.ToSharedRef());
	}
	BarraJefe.Reset();
}
