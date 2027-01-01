#include "EnemigoJE.h"
#include "AjustesEnemigoJE.h"
#include "DificultadJE.h"
#include "Components/LineBatchComponent.h"
#include "../IdiomaJE.h"
#include "EfectosFab.h"
#include "MovimientoFilo.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Net/UnrealNetwork.h"
#include "EquipoJE.h"
#include "CarretillaJE.h"
#include "PlanetaMinas.h"
#include "AudioJE.h"
#include "SubsistemaCombateJE.h"
#include "SangreJE.h"
#include "GolpeJE.h"
#include "Components/MeshComponent.h"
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
#include "Misc/Paths.h"
#include "UnrealClient.h"

AEnemigoJE::AEnemigoJE()
{
	PrimaryActorTick.bCanEverTick = true;

	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);

	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	Malla->SetupAttachment(Raiz);
	Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);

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
	return VidaMaximaCon(DificultadJE::Actual());
}

float AEnemigoJE::VidaMaximaCon(const FDificultadJE& Modo) const
{
	return DatosEnUso ? DatosEnUso->VidaMax*Modo.Vida*(1.f+Modo.VidaPorNivel*(NivelVeta-1)) : 1.f;
}

void AEnemigoJE::EscalarNivel(int32 Nuevo)
{
	if(Nuevo<1 || Nuevo==NivelVeta || !EstaVivo() || !DatosEnUso) return;
	const float Fraccion=Vida/FMath::Max(1.f,VidaMaxima());
	NivelVeta=Nuevo;
	Vida=Fraccion*VidaMaxima();
}

FText AEnemigoJE::NombreVisible() const
{
	return DatosEnUso ? DatosEnUso->Nombre : FText::GetEmpty();
}

ETipoEnemigoJE AEnemigoJE::Tipo() const
{
	return DatosEnUso ? DatosEnUso->Tipo : ETipoEnemigoJE::Normal;
}

void AEnemigoJE::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEnemigoJE,Estado);
	DOREPLIFETIME(AEnemigoJE,Vida);
	DOREPLIFETIME(AEnemigoJE,NivelVeta);
	DOREPLIFETIME(AEnemigoJE,Reloj);
	DOREPLIFETIME(AEnemigoJE,Elegido);
	DOREPLIFETIME(AEnemigoJE,TelegrafoTotal);
	DOREPLIFETIME(AEnemigoJE,FaseJefe);
}
void AEnemigoJE::BeginPlay()
{
	if(GetNetMode()==NM_ListenServer && FParse::Param(FCommandLine::Get(),TEXT("RedVeta")))
	{
		SetReplicates(true);
		SetReplicateMovement(true);
		SetNetUpdateFrequency(24);
		bAlwaysRelevant=true;
	}
	Super::BeginPlay();
	DatosEnUso = Datos;
	if (!DatosEnUso)
	{
		DatosEnUso = NewObject<UDatosEnemigoJE>(this, TEXT("DatosPorDefecto"));
		LlenarDatosPorDefecto(DatosEnUso);
	}
	if (const FName Clave = ClaveAjustes(); !Clave.IsNone())
	{
		// Copia propia: los ajustes no deben tocar el Data Asset.
		if (Datos) DatosEnUso = DuplicateObject<UDatosEnemigoJE>(Datos, this);
		AjustesEnemigoJE::Aplicar(Clave, *DatosEnUso);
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

	if(HasAuthority())
	{
		PegarAlSuelo();
		if(EsVoladorVeta()) AddActorWorldOffset(FVector(0,0,149));
	}
	Casa = GetActorLocation();
	bFaunaLocal = bNavegaSiempre || Cast<APlanetaJE>(GetOwner());
	DestinoRonda = ControlAvance = Casa;
	if(HasAuthority()) Vida = VidaMaxima();
	DificultadVida=&DificultadJE::Actual();
	AguanteActual = DatosEnUso->Aguante;
	ListoEn.Init(0.f, DatosEnUso->Ataques.Num());
	Reloj = FMath::FRandRange(0.f, 1.f);
	ActualizarBarra();
	if (USubsistemaCombateJE* Sub = USubsistemaCombateJE::De(this))
	{
		Sub->Registrar(this);
		if(const auto* Mina=Cast<APlanetaMinas>(UGameplayStatics::GetActorOfClass(this,APlanetaMinas::StaticClass())))
			PausarHostilidad(Mina->Pacifico());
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

void AEnemigoJE::PausarHostilidad(bool Si)
{
	if(bEnPausa==Si) return;
	bEnPausa=Si;
	if(Si)
	{
		CancelarProyectil();
		QuitarBarraJefe();
	}
	SetActorHiddenInGame(Si);
	SetActorEnableCollision(!Si);
	SetActorTickEnabled(!Si);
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
	// El aviso del golpe puede adelantarse a la vida replicada.
	if(Vida>=VidaMaxima() && (HasAuthority() || GetWorld()->GetTimeSeconds()-HoraImpacto>.7)) InicioRafaga=HoraImpacto=-100.;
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
	// En grupo no llueven golpes a la vez: tras el ataque de uno, los demas esperan un respiro. Los jefes van a su ritmo.
	const double Desde = Tipo()==ETipoEnemigoJE::Normal ? GetWorld()->GetTimeSeconds()-DificultadJE::Actual().Respiro : TNumericLimits<double>::Max();
	for (TActorIterator<AEnemigoJE> It(GetWorld()); It; ++It)
	{
		if (*It!=this && It->Objetivo.Get()==Jugador && It->EstaVivo() && It->HoraAtaque>Desde) return false;
		if (It->Objetivo.Get()!=Jugador || It->UsaProyectilVeta()!=UsaProyectilVeta()) continue;
		if (It->EstaPreparando() || It->Estado==EEstadoEnemigoJE::Atacando || It->EnVuelo())
			if (--Libres <= 0) return false;
	}
	return Libres > 0;
}

APawn* AEnemigoJE::BuscarObjetivo() const
{
	if (APawn* R = Retador.Get(); R && Tiempo < HastaReto)
		if (const auto* Kit = R->FindComponentByClass<UKitFilo>(); Kit && !Kit->EnGracia() && DentroDelTerritorio(R)) return R;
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
		if (auto* Kit = P->FindComponentByClass<UKitFilo>(); Kit && (Kit->EnGracia() || Kit->EnHumo())) continue;
		if (P == Burlado.Get() && Tiempo < HastaBurla) continue;
		const FVector Dif = P->GetActorLocation()-GetActorLocation();
		const float Dd = Dif.SizeSquared2D();
		const bool Alerta = P == Objetivo.Get() || Tiempo < HastaRastro;
		const float Radio = Alerta || Tiempo < HastaProvocado ? FMath::Max(DatosEnUso->RadioOlvido,DatosEnUso->RadioDeteccion) : DatosEnUso->RadioDeteccion;
		if (Dd >= MejorDist || Dd > FMath::Square(Radio) || FMath::Abs(Dif.Z-85.) > DatosEnUso->AlturaVision) continue;
		// Tranquilo solo ve lo que tiene delante. A menos de cuatro metros se da cuenta igual.
		if (!Alerta && Dd > FMath::Square(400.f) && DatosEnUso->AnguloVision < 359.f &&
			FVector::DotProduct(GetActorForwardVector(),Dif.GetSafeNormal2D()) < FMath::Cos(FMath::DegreesToRadians(DatosEnUso->AnguloVision*.5f))) continue;
		if (DentroDelTerritorio(P) && VistaLibre(P))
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
		if (!A.bLlama && Distancia >= A.DistanciaMinima && A.Peso > 0.f && A.FaseMinima <= FaseJefe && Tiempo >= ListoEn[i])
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
		if (Distancia >= A.DistanciaMinima && A.Peso > 0.f && A.FaseMinima <= FaseJefe && Tiempo >= ListoEn[i] && PuedeUsar(A)
			&& Distancia <= A.DistanciaParaUsar * (A.Forma == EFormaAtaqueEnemigoJE::Embestida && VueloLibre() ? 1.4f : 1.f) + 1.f)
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
	const float Radio = DatosEnUso->Territorio;
	if (!bFaunaLocal || Radio <= 0.f || Tiempo < HastaProvocado) return true;
	return FVector::DistSquared2D(P->GetActorLocation(),Casa) <= FMath::Square(Radio);
}

// Solo el servidor toma una muestra del ruido. Ninguna referencia al corredor
// queda como objetivo hasta que la comprobacion visual habitual lo encuentre.
void AEnemigoJE::InvestigarCarrera()
{
	if(DatosEnUso->RadioOido<=0 || Tiempo<ProximaEscucha || Tiempo<HastaRastro || Golpeado>0) return;
	ProximaEscucha=Tiempo+.35f;
	double Mejor=FMath::Square(double(DatosEnUso->RadioOido));
	APawn* Fuente=nullptr;
	for(auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
	{
		ACharacter* P=It->Get() ? Cast<ACharacter>(It->Get()->GetPawn()) : nullptr;
		if(!P || !P->GetCharacterMovement()->IsMovingOnGround() || !DentroDelTerritorio(P)) continue;
		const FVector D=P->GetActorLocation()-GetActorLocation();
		if(FMath::Abs(D.Z)>230 || D.SizeSquared2D()>=Mejor || P->GetVelocity().SizeSquared2D()<FMath::Square(360.)) continue;
		const auto* K=P->FindComponentByClass<UKitFilo>();
		const auto* M=P->FindComponentByClass<UMovimientoFilo>();
		if(!K || K->EstaMuerto() || K->EnHumo() || K->EnGracia() || !M || !M->EnSprint()) continue;
		Mejor=D.SizeSquared2D();
		Fuente=P;
	}
	if(!Fuente) return;
	SeguirPista(Fuente->GetActorLocation(),FMath::Max(2.35f,DatosEnUso->Memoria*.5f));
	ProximaEscucha=Tiempo+1.2f;
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaGuardia")))
		UE_LOG(LogTemp,Display,TEXT("SIMA ruido %.0f"),FMath::Sqrt(Mejor));
}

void AEnemigoJE::SeguirPista(const FVector& Donde, float Segundos)
{
	UltimaVista=Donde;
	bRevisoRastro=false;
	HastaRastro=FMath::Max(HastaRastro,Tiempo+Segundos);
	ControlAvance=GetActorLocation();
	RevisarAvance=Tiempo+.9f;
	DestinoRonda=Casa;
	SiguienteRonda=HastaRastro+.6f;
}

// Quien descubre a un jugador se lo cuenta a los de cerca: van a mirar, pero lo tienen que ver ellos mismos.
void AEnemigoJE::Alertar(APawn* P)
{
	if(!P || DatosEnUso->RadioAlerta<=0) return;
	for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
	{
		AEnemigoJE* Otro=*It;
		if(Otro==this || !Otro->bFaunaLocal || !Otro->EstaVivo() || !Otro->DatosEnUso || Otro->Objetivo.IsValid() || Otro->Tiempo<Otro->HastaRastro) continue;
		if(FVector::DistSquared(Otro->GetActorLocation(),GetActorLocation())>FMath::Square(double(DatosEnUso->RadioAlerta)) || !Otro->DentroDelTerritorio(P)) continue;
		Otro->SeguirPista(P->GetActorLocation(),Otro->DatosEnUso->Memoria*.7f);
	}
}

void AEnemigoJE::Reajustar(const FParametroEnemigoJE& P, float V)
{
	if(!DatosEnUso) return;
	const float Fraccion=Vida/FMath::Max(1.f,VidaMaxima());
	P.Escribir(*DatosEnUso,V);
	if(!HasAuthority()) return;
	if(Estado!=EEstadoEnemigoJE::Muerto) Vida=FMath::Max(.01f,Fraccion*VidaMaxima());
	AguanteActual=FMath::Min(AguanteActual,DatosEnUso->Aguante);
	ProximaPercepcion=0.f;
}

AEnemigoJE::EMente AEnemigoJE::Mente() const
{
	if(!EstaVivo()) return EMente::Fuera;
	if(Estado==EEstadoEnemigoJE::Telegrafiando || Estado==EEstadoEnemigoJE::Atacando) return EMente::Ataca;
	if(Objetivo.IsValid()) return EMente::Persigue;
	if(Tiempo<HastaRastro) return EMente::Busca;
	return bFaunaLocal && Tipo()!=ETipoEnemigoJE::Jefe && FVector::Dist2D(GetActorLocation(),Casa)>450. ? EMente::Vuelve : EMente::Tranquilo;
}

void AEnemigoJE::DibujarPercepcion() const
{
#if JE_PANEL_PRUEBAS
	if(!EstaVivo() || !DatosEnUso) return;
	const FVector P=GetActorLocation()+FVector(0,0,14);
	// DrawDebug* no existe en Shipping; las líneas del mundo sí, y el panel también se usa ahí.
	auto* Lineas=GetWorld()->GetLineBatcher(UWorld::ELineBatcherType::World);
	if(!Lineas) return;
	auto Linea=[Lineas](const FVector& A,const FVector& B,const FColor& Color,float Grosor){ Lineas->DrawLine(A,B,FLinearColor(Color),SDPG_World,Grosor); };
	auto Aro=[&Linea](const FVector& C,float R,const FColor& Color){
		if(R<=1.f) return;
		for(int32 I=0;I<72;++I) Linea(C+FRotator(0,I*5,0).Vector()*R,C+FRotator(0,(I+1)*5,0).Vector()*R,Color,5.f);
	};
	const EMente M=Mente();
	const FColor Tono=M==EMente::Ataca ? FColor::Red : M==EMente::Persigue ? FColor::Orange : M==EMente::Busca ? FColor::Yellow : FColor(60,235,190);
	Aro(P,DatosEnUso->RadioDeteccion,Tono);
	Aro(P,DatosEnUso->RadioOido,FColor(110,150,255));
	if(bFaunaLocal) Aro(Casa+FVector(0,0,14),DatosEnUso->Territorio,FColor(130,130,130));
	if(DatosEnUso->AnguloVision<359.f)
		for(float S:{-.5f,.5f})
			Linea(P,P+GetActorForwardVector().RotateAngleAxis(DatosEnUso->AnguloVision*S,FVector::UpVector)*DatosEnUso->RadioDeteccion,Tono,5.f);
	if(const APawn* O=Objetivo.Get()) Linea(P+FVector(0,0,80),O->GetActorLocation(),Tono,3.f);
	else if(M==EMente::Busca) Linea(P+FVector(0,0,60),bRevisoRastro ? PuntoBusqueda : UltimaVista,Tono,3.f);
#endif
}

void AEnemigoJE::Explorar(float Dt, TFunctionRef<void(const FVector&)> Mover)
{
	const FVector Aqui = GetActorLocation();
	const bool Aire = EsVoladorVeta();
	const bool Guardia = UsaProyectilVeta() && !Aire;
	const bool Reina=Tipo()==ETipoEnemigoJE::Jefe;
	const double Radio = Reina ? 960. : Aire ? 275. : Guardia ? 85. : 230.;
	const double Lejos = FVector::Dist2D(Aqui,Casa);
	const bool Rastro = Tiempo < HastaRastro;
	const bool Volver = !Reina && !Rastro && Lejos > Radio+20.;
	if (!bZonaActiva && !Volver) return;

	if (!Rastro && !Volver && Tiempo >= SiguienteRonda)
	{
		const float Angulo = FMath::FRandRange(-PI,PI);
		DestinoRonda = (Reina ? Aqui : Casa) + FVector(FMath::Cos(Angulo),FMath::Sin(Angulo),0)*Radio;
		SiguienteRonda = Tiempo + (Aire ? 3.1f : Guardia ? 6.5f : 4.8f) + FMath::FRandRange(0.f,1.2f);
		RevisarAvance = Tiempo+.7f;
		ControlAvance = Aqui;
	}
	// Ya llego a donde lo vio: revisar los alrededores en vez de quedarse parado.
	if (Rastro && !bRevisoRastro && FVector::DistSquared2D(Aqui,UltimaVista)<FMath::Square(Guardia ? 160. : 90.))
	{
		bRevisoRastro = true;
		PuntoBusqueda = Aqui;
	}
	if (Rastro && bRevisoRastro && (FVector::DistSquared2D(Aqui,PuntoBusqueda)<FMath::Square(80.) || Tiempo>=SiguienteRonda))
	{
		const float Angulo = FMath::FRandRange(-PI,PI);
		PuntoBusqueda = UltimaVista + FVector(FMath::Cos(Angulo),FMath::Sin(Angulo),0)*FMath::FRandRange(220.f,620.f);
		SiguienteRonda = Tiempo+2.6f;
		RevisarAvance = Tiempo+.9f;
		ControlAvance = Aqui;
	}
	const FVector Meta = Rastro ? (bRevisoRastro ? PuntoBusqueda : UltimaVista) : Volver ? Casa : DestinoRonda;
	const FVector Delta = Meta-Aqui;
	const float Distancia = Delta.Size2D();
	const float Margen = Rastro ? 60.f : 15.f;
	if (Distancia > 1.f && Distancia <= Margen)
		SetActorRotation(FMath::RInterpTo(GetActorRotation(),Delta.GetSafeNormal2D().Rotation(),Dt,5.f));
	FVector Paso = FVector::ZeroVector;
	if (Distancia > Margen)
	{
		const float Ritmo = Rastro ? (Tiempo<HastaRastreo ? 1.f : DatosEnUso->RitmoBusqueda) : Volver ? .68f : Aire ? .51f : .41f;
		const FVector Directo=Delta.GetSafeNormal2D();
		FVector Rumbo=RumboVeta(Meta,Directo);
		// Una puerta puede cerrar la proyección larga de la ruta. Durante la
		// búsqueda, acercarse al último punto visible mientras aún haya apoyo.
		if(Rastro && Rumbo.IsNearlyZero())
		{
			FVector Fin;
			if(TramoVeta(Aqui,Aqui+Directo*FMath::Min(36.f,Distancia-Margen),Fin)) Rumbo=Directo;
		}
		if(!Rumbo.IsNearlyZero())
			SetActorRotation(FMath::RInterpTo(GetActorRotation(),Rumbo.Rotation(),Dt,8.f));
		Paso = Rumbo*FMath::Min(Distancia-Margen,DatosEnUso->Velocidad*Ritmo*Dt);
		if (Tiempo>=RevisarAvance)
		{
			// Si una pared corta la ruta, interrumpir la búsqueda en vez de empujarla.
			if (FVector::DistSquared2D(Aqui,ControlAvance)<144.)
			{
				DestinoRonda = Aqui;
				Paso = FVector::ZeroVector;
				if (Rastro)
				{
					// Probar por otro lado hasta que se acabe la memoria.
					bRevisoRastro = true;
					SiguienteRonda = Tiempo;
				}
				else SiguienteRonda = Tiempo + 1.2f;
			}
			ControlAvance = Aqui;
			RevisarAvance = Tiempo+.9f;
		}
	}
	if (Aire)
	{
		const double Z = Casa.Z + 32.*FMath::Sin(Tiempo*1.7 + GetUniqueID()%7);
		Paso.Z=FMath::Clamp(Z-Aqui.Z,-85.*Dt,85.*Dt);
	}
	if (!Paso.IsNearlyZero()) Mover(Paso);
}


bool AEnemigoJE::Andar(const FVector& Meta, float Rapidez, float Dt, TFunctionRef<void(const FVector&)> Mover)
{
	const FVector Delta=Meta-GetActorLocation();
	const float Lejos=Delta.Size2D();
	if(Lejos<1.f) return true;
	const FVector Rumbo=RumboVeta(Meta,Delta.GetSafeNormal2D());
	if(Rumbo.IsNearlyZero()) return false;
	SetActorRotation(FMath::RInterpTo(GetActorRotation(),Rumbo.Rotation(),Dt,6.f));
	Mover(Rumbo*FMath::Min(Lejos,Rapidez*Dt));
	return true;
}

void AEnemigoJE::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!DatosEnUso)
	{
		return;
	}
	if(const FDificultadJE* Modo=&DificultadJE::Actual(); Modo!=DificultadVida)
	{
		if(HasAuthority() && DificultadVida && EstaVivo()) Vida*=VidaMaximaCon(*Modo)/FMath::Max(1.f,VidaMaximaCon(*DificultadVida));
		DificultadVida=Modo;
	}
	// Los que mueren siguen su curso, asi se puede pegar a uno quieto.
	if(const bool Quieto=bTodosQuietos && Estado!=EEstadoEnemigoJE::Muerto; Quieto || bQuieto)
	{
		if(Quieto!=bQuieto)
		{
			bQuieto=Quieto;
			ForEachComponent<USkeletalMeshComponent>(false,[Quieto](USkeletalMeshComponent* M){M->bPauseAnims=Quieto;});
		}
		if(Quieto) { ActualizarBarra(); return; }
	}
	Tiempo += DeltaSeconds;
	ActualizarEncendido();
	if(!HasAuthority())
	{
		// Entre dos envíos el reloj sigue corriendo y una bajada de vida estremece el cuerpo.
		Reloj -= DeltaSeconds;
		Golpeado = FMath::Max(0.f, Golpeado - DeltaSeconds);
		if(VidaVista>=0.f && Vida<VidaVista-.5f && EstaVivo())
		{
			GolpeadoTotal = Golpeado = .18f;
			PesoGolpe = FMath::Clamp((VidaVista-Vida)/70.f,.35f,1.f);
			if(GetWorld()->GetTimeSeconds()-HoraImpacto>.3) DirGolpe = -GetActorForwardVector();
		}
		if(VidaVista>=0.f && Vida>0.f && Vida<VidaVista-.5f && Tiempo>=ProximaQueja)
		{
			EmitirVoz(DatosEnUso->SonidoHerida,.36f);
			ProximaQueja=Tiempo+.105f;
		}
		VidaVista = Vida;
		NotarCambio();
		TextoFaseRestante = FMath::Max(0.f, TextoFaseRestante - DeltaSeconds);
		if(Tipo()!=ETipoEnemigoJE::Normal)
		{
			// La barra y el aviso de fase del jefe, también para el invitado.
			if(FaseJefe>FaseAnunciada && DatosEnUso->Fases.IsValidIndex(FaseJefe-1))
			{
				TextoFase=DatosEnUso->Fases[FaseJefe-1].Aviso;
				TextoFaseRestante=TextoFase.IsEmpty() ? 0.f : 3.f;
				AudioJE::Local(this,TEXT("Nido_Fase"),.88f);
			}
			FaseAnunciada=FaseJefe;
			const APlayerController* PC=GetWorld()->GetFirstPlayerController();
			const APawn* Yo=PC ? PC->GetPawn() : nullptr;
			if(EstaVivo() && !IsHidden() && Estado!=EEstadoEnemigoJE::Quieto && Yo && Yo->GetDistanceTo(this)<DatosEnUso->RadioOlvido) CrearBarraJefe();
			else QuitarBarraJefe();
		}
		ActualizarCuerpo(DeltaSeconds);
		ActualizarBarra();
		return;
	}
	if(Estado!=EEstadoEnemigoJE::Muerto && Congelado())
	{
		Golpeado = FMath::Max(0.f, Golpeado - DeltaSeconds);
		ProximaPercepcion=Tiempo;
		NotarCambio();
		ActualizarCuerpo(DeltaSeconds);
		return;
	}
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
		if (VueloLibre()) { DesplazarVuelo(Delta); return; }
		FCollisionQueryParams Q(SCENE_QUERY_STAT(DesplazamientoJE),false,this);
		// El piso modular también puede ser WorldDynamic. Visibility incluye obstáculos y omite las cápsulas de enemigos.
		const float R=CapsulaCuerpo->GetScaledCapsuleRadius();
		const float Mitad=CapsulaCuerpo->GetScaledCapsuleHalfHeight();
		const bool EnMina=bFaunaLocal || Cast<APlanetaJE>(GetOwner());
		const FCollisionShape Volumen=EnMina ? FCollisionShape::MakeCapsule(R,FMath::Max(R,Mitad-6.f)) : FCollisionShape::MakeSphere(R);
		const FVector Eje(0,0,EnMina ? (EsVoladorVeta() ? Mitad : Mitad+6.f) : R+12);
		FVector P=GetActorLocation(), Restante=Delta;
		for (int32 I=0;I<2;++I)
		{
			FHitResult Hit;
			if (!GetWorld()->SweepSingleByChannel(Hit,P+Eje,P+Eje+Restante,FQuat::Identity,ECC_Visibility,Volumen,Q))
			{ P+=Restante; break; }
			if (Hit.bStartPenetrating)
			{
				// Una corrección profunda podría sacar al enemigo al otro lado de una chapa.
				if(EnMina && Hit.PenetrationDepth>4.f) return;
				P+=Hit.Normal*(Hit.PenetrationDepth+.5f);
				continue;
			}
			P+=Restante*Hit.Time+Hit.Normal*.5f;
			Restante=FVector::VectorPlaneProject(Restante*(1-Hit.Time),Hit.Normal);
			Restante.Z=0;
		}
		auto Aplicar=[&](){
			if(EnMina)
			{
				// Verificar también la componente vertical tras ajustar al suelo.
				if(GetWorld()->OverlapBlockingTestByChannel(P+Eje,FQuat::Identity,ECC_Visibility,Volumen,Q)) return;
				if(GetWorld()->SweepTestByChannel(GetActorLocation()+Eje,P+Eje,FQuat::Identity,ECC_Visibility,Volumen,Q)) return;
			}
			SetActorLocation(P);
		};
		if(EsVoladorVeta()) { Aplicar(); return; }
		FHitResult Piso;
		if (GetWorld()->LineTraceSingleByChannel(Piso,P+FVector(0,0,bFaunaLocal ? 26 : 40),P-FVector(0,0,bFaunaLocal ? 35 : 85),ECC_Visibility,Q)
			&& Piso.ImpactNormal.Z>.7f)
		{
			P.Z=Piso.ImpactPoint.Z;
			Aplicar();
		}
	};

	// Empuje de los golpes (se va frenando).
	if (!Empuje.IsNearlyZero())
	{
		Desplazar(Empuje * DeltaSeconds);
		Empuje = FMath::VInterpTo(Empuje, FVector::ZeroVector, DeltaSeconds, 8.f);
	}

	// Un solo saqueador por carretilla. Los demás conservan sus turnos de combate.
	if(auto* Mina=Cast<APlanetaJE>(GetOwner()); Mina && Mina->Carretilla.IsValid())
	{
		if(Tipo()==ETipoEnemigoJE::Normal && !EsCria() && (Estado==EEstadoEnemigoJE::Quieto || Estado==EEstadoEnemigoJE::Persiguiendo) && Golpeado<=0 &&
			Mina->Carretilla->Saquear(this,DeltaSeconds,Desplazar,DatosEnUso->Velocidad))
		{
			Estado=EEstadoEnemigoJE::Persiguiendo;
			ActualizarCuerpo(DeltaSeconds);
			return;
		}
	}
	// Conservar sólo el último rastro, sin seguir al jugador oculto.
	if(Objetivo.IsValid())
	{
		const auto* Kit=Objetivo->FindComponentByClass<UKitFilo>();
		if(Kit && (Kit->EnHumo() || Kit->EnGracia()))
		{
			Objetivo.Reset();
			Rastreado.Reset();
			HastaRastreo=HastaProvocado=-1.f;
			if(AcechaEnSima()) { HastaRastro=-1.f; FinAcecho=0.f; }
			ProximaPercepcion=Tiempo;
		}
	}
	// Durante la preparación y recuperación el tirador también puede perder
	// de vista a la presa. Conservar la recarga y los proyectiles ya en vuelo.
	if(UsaProyectilVeta() && Tiempo>=ProximaPercepcion &&
		(Estado==EEstadoEnemigoJE::Telegrafiando || Estado==EEstadoEnemigoJE::Recuperando))
	{
		if(!Objetivo.IsValid() || !VistaLibre(Objetivo.Get()))
		{
			Estado=EEstadoEnemigoJE::Persiguiendo;
			ControlAvance=GetActorLocation();
			RevisarAvance=Tiempo+.65f;
		}
		else
		{
			ProximaPercepcion=Tiempo+.09f;
			if(bFaunaLocal)
			{
				UltimaVista=Objetivo->GetActorLocation();
				bRevisoRastro=false;
				Rastreado=Objetivo;
				HastaRastreo=Tiempo+DatosEnUso->Rastreo;
				HastaRastro=HastaRastreo+DatosEnUso->Memoria;
			}
		}
	}
	// Separar percepción y locomoción. Escalonar las consultas de los grupos.
	if (Tiempo >= ProximaPercepcion && (Estado == EEstadoEnemigoJE::Quieto || Estado == EEstadoEnemigoJE::Persiguiendo))
	{
		const bool NuevoContacto=!Objetivo.IsValid() && Tiempo>=HastaRastro;
		Objetivo = BuscarObjetivo();
		if(bFaunaLocal)
		{
			if(!Objetivo.IsValid()) InvestigarCarrera();
			else if(NuevoContacto) Alertar(Objetivo.Get());
			if(AcechaEnSima() && Objetivo.IsValid() && NuevoContacto && Estado==EEstadoEnemigoJE::Quieto)
			{
				FinAcecho=SinDano<1.35f && HoraImpacto>=0. ? 0.f : Tiempo+1.35f;
				if(FParse::Param(FCommandLine::Get(),TEXT("PruebaGuardia")))
					UE_LOG(LogTemp,Display,TEXT("SIMA acecho %s"),*GetName());
			}
		}
		if (bFaunaLocal)
		{
			if (Objetivo.IsValid())
			{
				UltimaVista = Objetivo->GetActorLocation();
				bRevisoRastro = false;
				Rastreado = Objetivo;
				HastaRastreo = Tiempo + DatosEnUso->Rastreo;
				HastaRastro = HastaRastreo + DatosEnUso->Memoria;
				ControlAvance = GetActorLocation();
				RevisarAvance = Tiempo + .65f;
				DestinoRonda = Casa;
				SiguienteRonda = HastaRastro + .6f;
			}
			else if (APawn* Pista = Rastreado.Get())
			{
				// Un momento despues de perderlo todavia sabe por donde va. Luego solo queda el ultimo lugar.
				const auto* K = Pista->FindComponentByClass<UKitFilo>();
				if (Tiempo >= HastaRastreo || (K && (K->EstaMuerto() || K->EnHumo() || K->EnGracia())) || !DentroDelTerritorio(Pista)) Rastreado.Reset();
				else
				{
					UltimaVista = Pista->GetActorLocation();
					bRevisoRastro = false;
				}
			}
			bZonaActiva = Objetivo.IsValid() || HastaRastro > Tiempo;
			for (FConstPlayerControllerIterator It=GetWorld()->GetPlayerControllerIterator(); It && !bZonaActiva; ++It)
			{
				const APawn* P = It->Get() ? It->Get()->GetPawn() : nullptr;
				bZonaActiva = P && FVector::DistSquared(P->GetActorLocation(),Tipo()==ETipoEnemigoJE::Jefe ? GetActorLocation() : Casa)<FMath::Square(Tipo()==ETipoEnemigoJE::Jefe ? 5100. : 3250.);
			}
		}
		ProximaPercepcion = Tiempo + (Objetivo.IsValid() ? .09f : .22f) + .004f*(GetUniqueID()%9);
		Separacion = FVector::ZeroVector;
		bRodea = false;
		if (Objetivo.IsValid())
		{
			// Con otro ya encima del mismo jugador, entrar por el costado en vez de hacer fila.
			if (!UsaProyectilVeta())
				for (TActorIterator<AEnemigoJE> It(GetWorld()); It && !bRodea; ++It)
					bRodea = *It!=this && It->Objetivo==Objetivo && It->EstaVivo() && !It->UsaProyectilVeta()
						&& It->GetSquaredDistanceTo(Objetivo.Get()) < GetSquaredDistanceTo(Objetivo.Get());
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
	else if (!PisaConClip()) if (FVector::DistSquared2D(UltimoApoyo,GetActorLocation())>FMath::Square(85.f) || (EsVoladorVeta() && EsperaVoz<=0))
	{
		EmitirVoz(DatosEnUso->SonidoPaso,.23f);
		UltimoApoyo=GetActorLocation();
		EsperaVoz=.39f;
	}
	const bool Libre = VueloLibre();
	if (Libre) MoverEnVuelo(DeltaSeconds, Jugador);
	FVector Hacia = Jugador ? Jugador->GetActorLocation() - GetActorLocation() : FVector::ZeroVector;
	if(EsVoladorVeta() && Jugador && Estado==EEstadoEnemigoJE::Persiguiendo)
	{
		const float Dz=Hacia.Z+AlturaSobrePresa()+23.f*FMath::Sin(2.6f*Tiempo);
		Desplazar(FVector(0,0,FMath::Clamp(Dz,-110.f*DeltaSeconds,110.f*DeltaSeconds)));
	}
	Hacia.Z = 0.f;
	const float Dist = Hacia.Size();
	const float Vel = DatosEnUso->Velocidad * MultFase(0);

	switch (Estado)
	{
	case EEstadoEnemigoJE::Quieto:
		if (!Jugador && bFaunaLocal && Golpeado<=0.f && !Pasear(DeltaSeconds,Desplazar)) Explorar(DeltaSeconds,Desplazar);
		if (Jugador)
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
		if (!Jugador)
		{
			QuitarBarraJefe();
			Estado = EEstadoEnemigoJE::Quieto;
			break;
		}
		if (!Libre && SubirTras(Jugador->GetActorLocation()-FVector(0,0,Jugador->GetSimpleCollisionHalfHeight()),DeltaSeconds,Desplazar)) break;
		if (!Libre && Dist > 1.f)
		{
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), Hacia.Rotation(), 1.f, DatosEnUso->Giro > 0.f ? 1.f-FMath::Exp(-DatosEnUso->Giro*DeltaSeconds) : 1.f));
		}
		float Deseada = UsaProyectilVeta() ? DatosEnUso->Ataques[0].DistanciaParaUsar*DatosEnUso->DistanciaTirador : DistanciaDeseada(Dist);
		// Aunque esté a distancia de carga, buscar el puente si falta suelo entre ambos.
		FVector FinCarga;
		const bool CargaCortada=bFaunaLocal && !Libre && !UsaProyectilVeta() && Dist<=Deseada && Dist>155.f
			&& !TramoVeta(GetActorLocation(),Jugador->GetActorLocation(),FinCarga);
		if(CargaCortada) Deseada=110.f;
		if(UsaProyectilVeta() && Dist>1.f && Dist<=Deseada)
		{
			const FVector Frente=Hacia/Dist;
			// Un tirador bajo la mira se aparta del eje del disparo.
			// Mantener el lado durante la pasada evita el zigzag entre fotogramas.
			const bool EnMira=FVector::DotProduct(Jugador->GetControlRotation().Vector().GetSafeNormal2D(),-Frente)>.94;
			const float Lado=FMath::Sin(Tiempo*1.4f+GetUniqueID()%7)>0 ? 1.f:-1.f;
			const float Lateral=Lado*(EsVoladorVeta() ? (EnMira?.86f:.46f) : (EnMira?.48f:.14f));
			const float Retroceso=FMath::Clamp((Deseada*.62f-Dist)/155.f,0.f,.84f);
			const FVector Paso=FVector(-Frente.Y,Frente.X,0)*Lateral-Frente*Retroceso+Separacion*.55;
			Desplazar(Paso.GetClampedToMaxSize(1.)*Vel*DeltaSeconds);
		}
		if(!Libre && Tipo()!=ETipoEnemigoJE::Normal && Dist>1 && Dist<CapsulaCuerpo->GetScaledCapsuleRadius()+66)
			Desplazar(-Hacia.GetSafeNormal2D()*FMath::Min(175.f*DeltaSeconds,CapsulaCuerpo->GetScaledCapsuleRadius()+66-Dist));
		if (!Libre && Dist > Deseada)
		{
			// Cortar el paso a quien corre de lado sin abandonar el camino transitable.
			const FVector Adelanto=UsaProyectilVeta() ? FVector::ZeroVector :
				Jugador->GetVelocity().GetClampedToMaxSize2D(560.)*FMath::Clamp((Dist-Deseada)/1250.f,0.f,.32f);
			const FVector Costado=bRodea ? FVector(-Hacia.Y,Hacia.X,0).GetSafeNormal2D()*(GetUniqueID()%2 ? .6 : -.6)*FMath::SmoothStep(260.f,700.f,Dist) : FVector::ZeroVector;
			const FVector Directo = ((Hacia+Adelanto).GetSafeNormal2D()+Costado+Separacion.GetClampedToMaxSize(.85)).GetSafeNormal2D();
			const FVector Rumbo = RumboVeta(Jugador->GetActorLocation(),Directo);
			if (bFaunaLocal && !Rumbo.IsNearlyZero() && FVector::DotProduct(Directo,Rumbo)<.99)
				SetActorRotation(FMath::RInterpTo(GetActorRotation(),Rumbo.Rotation(),DeltaSeconds,16.f));
			const float Aproximacion = FMath::Lerp(bFaunaLocal && Tipo()==ETipoEnemigoJE::Normal?.68f:.45f,1.f,FMath::SmoothStep(0.f,125.f,Dist-Deseada));
			// El primer acercamiento es lento si la presa sigue lejos.
			const float Cautela=Tiempo<FinAcecho ? FMath::SmoothStep(330.f,715.f,Dist)*FMath::SmoothStep(0.f,.48f,FinAcecho-Tiempo) : 0.f;
			Desplazar(Rumbo * FMath::Min(Vel * (1.f-.50f*Cautela) * Aproximacion * DeltaSeconds, Dist - Deseada));
		}
		if (Reloj <= 0.f && (UsaProyectilVeta() || Jugador->GetActorLocation().Z-GetActorLocation().Z < DatosEnUso->AlturaBarra+60.f))
		{
			const int32 i = ElegirAtaque(Dist);
			FVector Apoyo;
			if (i != INDEX_NONE && VistaLibre(Jugador) && TurnoLibre(Jugador)
				&& (!bFaunaLocal || Libre || DatosEnUso->Ataques[i].Forma!=EFormaAtaqueEnemigoJE::Embestida ||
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
				Reloj = Libre ? .55f : .35f;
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
		// En vuelo es una pasada: mas larga, y atraviesa al jugador en vez de frenar contra el.
		const float Largo = A->DistanciaEmbestida * (Libre ? 1.6f : 1.f);
		float Paso = FMath::Min(Largo - AvanceEmbestida, Largo * DeltaSeconds / (Libre ? .55f : .35f));
		// Primer contacto del corredor con una cápsula. Evita atravesarla a FPS bajos.
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			APawn* PeonEnRuta = It->Get() ? It->Get()->GetPawn() : nullptr;
			if (!PeonEnRuta || Libre) continue;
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
		if ((!Libre && !GolpeadosEmbestida.IsEmpty()) || Bloqueada || Reloj <= 0.f || AvanceEmbestida >= Largo)
		{
			TerminarAtaque();
			if (Bloqueada && GolpeadosEmbestida.IsEmpty() && AvanceEmbestida > 120.f) AlChocar();
		}
		break;
	}

	case EEstadoEnemigoJE::Recuperando:
		if (Reloj <= 0.f)
		{
			Estado = EEstadoEnemigoJE::Persiguiendo;
			Reloj = FMath::FRandRange(DatosEnUso->PausaEntreAtaques.X, DatosEnUso->PausaEntreAtaques.Y) * DificultadJE::Actual().Pausa * (Libre ? 2.3f : 1.f);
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
			if (DatosEnUso->bReaparece && !bUnaVida)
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

	NotarCambio();
	ActualizarCuerpo(DeltaSeconds);
}

APawn* AEnemigoJE::PresaVisual() const
{
	if(APawn* P=Objetivo.Get()) return P;
	APawn* Mejor=nullptr;
	float Menor=FMath::Square(1600.f);
	for(const UKitFilo* K:UKitFilo::Kits())
		if(APawn* P=K ? Cast<APawn>(K->GetOwner()) : nullptr)
			if(const float D=float(GetSquaredDistanceTo(P)); D<Menor) { Menor=D; Mejor=P; }
	return Mejor;
}

void AEnemigoJE::NotarCambio()
{
	using E=EEstadoEnemigoJE;
	if(Estado==EstadoNotado) return;
	const E Antes=EstadoNotado;
	EstadoNotado=Estado;
	const FAtaqueEnemigoJE* A=AtaqueActual();
	const bool Pega=Antes==E::Telegrafiando && (Estado==E::Atacando || Estado==E::Recuperando);
	if(Antes==E::Quieto && Estado==E::Persiguiendo && Tiempo>=ProximoDescubre)
	{
		EmitirVoz(DatosEnUso->SonidoDescubre,Tipo()==ETipoEnemigoJE::Normal ? .5f : .8f);
		ProximoDescubre=Tiempo+9.f;
	}
	// La caída de una embestida pesa en el suelo.
	if(Antes==E::Atacando && Estado==E::Recuperando && !EnAire()) EmitirVoz(TEXT("Caida"),.6f);
	// Un golpe de zona se ve llegar hasta donde de verdad alcanza.
	if(Pega && A && !A->bLlama && A->Forma==EFormaAtaqueEnemigoJE::Area)
	{
		const FVector Suelo=GetActorLocation()+FVector(0,0,16);
		const FLinearColor Tinta=A->ColorAviso*1.6f;
		const float Giro=FMath::FRandRange(0.f,72.f);
		for(int32 I=0;I<5;++I)
		{
			AEfectoTajo::Crear(GetWorld(),Suelo,FRotator(0,Giro+72*I,0),A->AlcanceGolpe*.94f,Tinta,.42f,I%2==0,5.f);
			AEfectoTajo::Crear(GetWorld(),Suelo+FVector(0,0,10),FRotator(0,Giro+36+72*I,0),A->AlcanceGolpe*.55f,Tinta,.3f,I%2!=0,4.f);
			const FVector Fuera=FRotator(0,Giro+72*I,0).Vector();
			AEfectoNiebla::Crear(GetWorld(),Suelo+Fuera*A->AlcanceGolpe*.6f,.9f,.8f,5);
		}
	}
	if(HasAuthority()) return;
	// El anfitrión ya hace sonar esto en su lógica; los invitados solo ven el cambio de estado.
	if(Pega && A) EmitirVoz(A->SonidoAtaque);
	else if(Estado==E::Stagger || Estado==E::Aturdido) EmitirVoz(DatosEnUso->SonidoStagger);
	else if(Estado==E::Muerto) EmitirVoz(DatosEnUso->SonidoMorir);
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
	float Escala = Resp;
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
	HoraAtaque = GetWorld()->GetTimeSeconds();
	Estado = EEstadoEnemigoJE::Telegrafiando;
	TelegrafoTotal = A.Telegrafo * MultFase(2) * DificultadJE::Actual().Aviso;
	Reloj = TelegrafoTotal;
	// En vuelo la embestida alcanza desde lejos: sin mas espera saldria una tras otra.
	ListoEn[i] = Tiempo + TelegrafoTotal + A.Enfriamiento * (A.Forma == EFormaAtaqueEnemigoJE::Embestida && VueloLibre() ? 2.f : 1.f);
	AlEmpezarAtaque(A);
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
	if(UsaProyectilVeta() || A->bEsquirla || A->bLlama){TerminarAtaque(); return;}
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
	AplicarImpacto(Jugador,A);
}

// Los proyectiles ya barrieron su trayectoria hasta la cápsula. La cota del
// atacante al impactar solo sirve para un ataque de contacto.
void AEnemigoJE::AplicarImpacto(APawn* Jugador, const FAtaqueEnemigoJE& A)
{
	if(!HasAuthority() || !IsValid(Jugador)) return;
	// PROVISIONAL: el daño deja de crecer en el nivel 14 (unos 20 min). Con 100 de vida, un enemigo normal
	// necesita siempre varios golpes; a partir de ahí la dificultad sube solo con su vida y las oleadas.
	const float Dano = A.Dano * MultFase(1) * DificultadJE::Actual().Dano * (1.f+DificultadJE::Actual().DanoPorNivel*(FMath::Min(NivelVeta,14)-1));
	for (UKitFilo* Kit : UKitFilo::Kits())
	{
		if (Kit->GetOwner() == Jugador)
		{
			const float Antes=Kit->VidaActual();
			Kit->RecibirGolpe(this, Dano, !A.bBloqueable);
#if !UE_BUILD_SHIPPING
			static const bool Anotar=FParse::Param(FCommandLine::Get(),TEXT("RedQA"));
			if(Anotar) UE_LOG(LogTemp,Display,TEXT("DANO_QA local=%d nivel=%d base=%.1f dano=%.1f vida=%.1f>%.1f de %.0f enemigo=%s"),
				Jugador->IsLocallyControlled(),NivelVeta,A.Dano,Dano,Antes,Kit->VidaActual(),Kit->VidaMaxima(),*GetClass()->GetName());
#endif
			if(Kit->VidaActual()<Antes) AlImpactarJugador(Jugador);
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
	// Quien vuela y se clava en el suelo tarda mas en volver a subir: es el momento de pegarle.
	Reloj = A ? A->Recuperacion * (VueloLibre() && A->Forma == EFormaAtaqueEnemigoJE::Area && !A->bLlama ? 1.6f : 1.f) : 1.f;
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
	// Mantener la lectura del contacto unos fotogramas y amortiguar la vuelta.
	const float A = FMath::Clamp(Golpeado / GolpeadoTotal, 0.f, 1.f);
	return FMath::SmoothStep(0.f,.87f,A)*PesoGolpe;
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
	if(!HasAuthority()) return 0.f;
	if (!EstaVivo() || !DatosEnUso || Info.Cantidad <= 0.f)
	{
		return 0.f;
	}
	const float Hecho = UAtributosJE::ReducirPorDefensa(Info.Cantidad, DatosEnUso->Defensa);
	if(auto* Mina=Cast<APlanetaJE>(GetOwner()); Mina && Mina->Carretilla.IsValid())
		Mina->Carretilla->Interrumpir(this);
	UltimoImpacto=FMath::Min(Vida,Hecho);
	HoraImpacto=GetWorld()->GetTimeSeconds();
	CriticoReciente=Info.bCritico;
	Vida = FMath::Max(0.f, Vida-Hecho);
	if(FParse::Param(FCommandLine::Get(),TEXT("RedQA"))) UE_LOG(LogTemp,Display,TEXT("IMPACTO_RED %s vida=%.1f"),*GetName(),Vida);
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
	EfectosFab::Golpe(this, GetActorLocation() + FVector(0.f, 0.f, DatosEnUso->AlturaBarra * 0.45f + Elevacion()) - DirGolpe * 45.f, (-DirGolpe).Rotation());
	if (DatosEnUso->bSangra)
	{
		// A media altura y del lado del golpe; mas sangre cuanto mas pesa, y mucha en el golpe que mata.
		const FVector Herida = GetActorLocation() + FVector(0.f, 0.f, DatosEnUso->AlturaBarra * 0.45f + Elevacion()) - DirGolpe * 45.f;
		const float Salpica = Vida <= 0.f ? 3.8f : 0.5f + PesoGolpe + (Info.bCritico ? 0.6f : 0.f);
		ASangreJE::Crear(this, Herida, DirGolpe, Salpica, DatosEnUso->ColorSangre);
	}
	{
		const auto* Peon=Cast<APawn>(Info.Causante);
		const bool Pesado=Info.Tipo==EtiquetasJE::Ataque_Pesado.GetTag() || Info.Tipo==EtiquetasJE::Ataque_Aereo.GetTag() || Info.Empuje>=400.f;
		uint8 Marca=0;
		if(Info.bCritico) Marca|=MarcaGolpe::Critico;
		if(Vida<=0.f) Marca|=MarcaGolpe::Mata;
		if(Pesado) Marca|=MarcaGolpe::Pesado;
		if(TieneCoraza() || Tipo()!=ETipoEnemigoJE::Normal) Marca|=MarcaGolpe::Coraza;
		// La quemadura y el veneno dañan sin que nadie golpee: ni vibran ni sueltan chispas.
		if(Peon && Info.Tipo.IsValid() && Hecho>=3.f) Marca|=MarcaGolpe::Directo;
		const FVector Punto=GetActorLocation()+FVector(0,0,DatosEnUso->AlturaBarra*.6f+Elevacion())-DirGolpe*30.f;
		MostrarImpacto(Info.Causante,Marca,Hecho,Punto);
		if(GetNetMode()!=NM_Standalone) VerImpacto(Info.Causante,Marca,UltimoImpacto,Punto,DirGolpe);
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
	// Si recibe fuego durante el acecho, abandona la aproximación cautelosa.
	if(bFaunaLocal && Cast<APawn>(Info.Causante) && Info.Tipo.IsValid()) FinAcecho=0.f;
	// Un golpe delata a quien lo dio, aunque este lejos o a la espalda.
	if (APawn* Agresor = Cast<APawn>(Info.Causante); Agresor && bFaunaLocal && !Objetivo.IsValid())
	{
		HastaProvocado = Tiempo + DatosEnUso->Rastreo + DatosEnUso->Memoria;
		Rastreado = Agresor;
		HastaRastreo = Tiempo + DatosEnUso->Rastreo;
		SeguirPista(Agresor->GetActorLocation(), DatosEnUso->Rastreo + DatosEnUso->Memoria);
		Alertar(Agresor);
		ProximaPercepcion = 0.f;
	}
	if (Estado == EEstadoEnemigoJE::Quieto)
	{
		Estado = EEstadoEnemigoJE::Persiguiendo;
	}
	// Aguante: los golpes pesados lo gastan mas. Al romperse, se tambalea (y pierde el ataque que preparaba).
	if (DatosEnUso->Aguante > 0.f && Estado != EEstadoEnemigoJE::Stagger && !Firme())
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

void AEnemigoJE::MostrarImpacto(AActor* Autor, uint8 Marca, float Hecho, const FVector& Donde)
{
	if(HoraImpacto-InicioRafaga>.48 || HoraImpacto<InicioRafaga)
	{
		InicioRafaga=HoraImpacto;
		DanoRafaga=0.f;
		GolpesRafaga=0;
		CriticoRafaga=false;
	}
	DanoRafaga+=UltimoImpacto;
	++GolpesRafaga;
	CriticoRafaga|=CriticoReciente;
	if(!(Marca&MarcaGolpe::Directo)) return;
	const auto* Kit=Autor ? Autor->FindComponentByClass<UKitFilo>() : nullptr;
	const bool Fuerte=(Marca&(MarcaGolpe::Pesado|MarcaGolpe::Mata|MarcaGolpe::Critico))!=0;
	// Metal en la coraza, dorado en el crítico y, si no, el color de quien golpea.
	const FLinearColor Color=(Marca&MarcaGolpe::Critico) ? FLinearColor(5.2f,2.9f,.62f) : (Marca&MarcaGolpe::Coraza) ? FLinearColor(4.4f,2.6f,1.15f) :
		Kit && Kit->EsArcher() ? FLinearColor(2.1f,.85f,4.6f) : FLinearColor(1.3f,4.f,3.3f);
	const int32 Cuantas=((Marca&MarcaGolpe::Coraza) ? 17 : 9)+(Fuerte ? 9 : 0);
	AChispasJE::Crear(GetWorld(),Donde,DirGolpe,Color,Cuantas,Fuerte ? 2.f : 1.f);
	if(auto* Mio=const_cast<UKitFilo*>(Kit)) Mio->SentirGolpe(Marca,Hecho);
}

void AEnemigoJE::VerImpacto_Implementation(AActor* Autor, uint8 Marca, float Hecho, FVector_NetQuantize Donde, FVector_NetQuantizeNormal Rumbo)
{
	if(HasAuthority() || !DatosEnUso) return;
	UltimoImpacto=Hecho;
	HoraImpacto=GetWorld()->GetTimeSeconds();
	CriticoReciente=(Marca&MarcaGolpe::Critico)!=0;
	DirGolpe=Rumbo;
	if(DatosEnUso->bSangra)
		ASangreJE::Crear(this,Donde,DirGolpe,(Marca&MarcaGolpe::Mata) ? 3.8f : (Marca&(MarcaGolpe::Pesado|MarcaGolpe::Critico)) ? 1.7f : 1.f,DatosEnUso->ColorSangre);
	static const bool Prueba=FParse::Param(FCommandLine::Get(),TEXT("RedQA"));
	if(Prueba) UE_LOG(LogTemp,Display,TEXT("IMPACTO_VISTO %s autor=%s marca=%d dano=%.1f"),*GetName(),*GetNameSafe(Autor),Marca,Hecho);
	MostrarImpacto(Autor,Marca,Hecho,Donde);
	if(!(Marca&MarcaGolpe::Directo)) return;
	const auto* Kit=Autor ? Autor->FindComponentByClass<UKitFilo>() : nullptr;
	const bool Coraza=(Marca&MarcaGolpe::Coraza)!=0;
	AudioJE::Mundo(this,Kit && Kit->EsArcher() ? (Coraza ? TEXT("Archer_Coraza") : TEXT("Archer_Carne")) :
		Coraza ? TEXT("Filo_Coraza") : (Marca&MarcaGolpe::Pesado) ? TEXT("Filo_Martillo") : TEXT("Filo_Corte"),Donde,.66f);
	if(CriticoReciente) AudioJE::Mundo(this,TEXT("Filo_Critico"),Donde,.39f);
}

void AEnemigoJE::ActualizarEncendido()
{
	// La hora del mundo no se frena con la pausa de golpe del enemigo.
	const float T=float(GetWorld()->GetTimeSeconds()-HoraImpacto);
	const bool Si=T>=0.f && T<.12f;
#if !UE_BUILD_SHIPPING
	// -PruebaCombate -GolpesFotos -benchmark -fps=60: un cuadro de cada dos tras el golpe.
	static const bool Fotos=FParse::Param(FCommandLine::Get(),TEXT("GolpesFotos"));
	static int32 Foto=0;
	if(Fotos && T>=0.f && T<.21f && Foto<160 && GFrameCounter%2==0)
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Golpes/g%03d_%03d.png"),Foto++,int32(T*1000)),false,false);
#endif
	if(!Si && !bEncendido) return;
	if(!Encendido)
	{
		auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Personajes/Golpes/M_Destello.M_Destello"));
		if(!Base) return;
		Encendido=UMaterialInstanceDynamic::Create(Base,this);
	}
	if(Si)
	{
		Encendido->SetVectorParameterValue(TEXT("Color"),CriticoReciente ? FLinearColor(1.f,.52f,.13f) : FLinearColor(.44f,.42f,.36f));
		// Los daños pequeños y repetidos (quemadura, veneno) apenas lo tiñen.
		Encendido->SetScalarParameterValue(TEXT("Fuerza"),FMath::Clamp(UltimoImpacto/16.f,.16f,1.f)*(1.f-FMath::SmoothStep(.02f,.09f,T)));
	}
	if(Si==bEncendido) return;
	bEncendido=Si;
	TInlineComponentArray<UMeshComponent*> Mallas(this);
	for(auto* M : Mallas) if(!M->IsA<UTextRenderComponent>()) M->SetOverlayMaterial(Si ? Encendido.Get() : nullptr);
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
	EmitirVoz(DatosEnUso->SonidoStagger);
	AlStagger();
}

void AEnemigoJE::Arrastrar(const FVector& Velocidad)
{
	if (EstaVivo() && DatosEnUso && !Firme()) Empuje = Velocidad * (1.f - DatosEnUso->ResistenciaEmpuje);
}

void AEnemigoJE::Despistar(APawn* Quien, const FVector& Donde, float Segundos)
{
	if (!EstaVivo() || !DatosEnUso) return;
	Burlado = Quien;
	HastaBurla = Tiempo + Segundos;
	if (Objetivo.Get() != Quien) return;
	Objetivo.Reset();
	Rastreado.Reset();
	HastaRastreo = HastaProvocado = -1.f;
	ProximaPercepcion = Tiempo;
	if (bFaunaLocal) SeguirPista(Donde, Segundos);
}

void AEnemigoJE::Provocar(APawn* Quien, float Segundos)
{
	if (!HasAuthority() || !EstaVivo() || !DatosEnUso || !Quien) return;
	Retador = Quien;
	HastaReto = HastaProvocado = Tiempo + Segundos;
	Burlado.Reset();
	ProximaPercepcion = Tiempo;
}

void AEnemigoJE::Aturdir(float Segundos)
{
	if (!EstaVivo() || !DatosEnUso || Firme())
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
	ActualizarBarra();
	QuitarBarraJefe();
	EmitirVoz(DatosEnUso->SonidoMorir);
	AlMorir();
}

void AEnemigoJE::Desplomar()
{
	if(!HasAuthority() || !EstaVivo() || !DatosEnUso) return;
	Vida=0.f;
	Morir();
}

void AEnemigoJE::Interrumpir(float Segundos)
{
	Estado=EEstadoEnemigoJE::Recuperando;
	Elegido=INDEX_NONE;
	Reloj=Segundos;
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
					return FText::FromString(JE_FORMATO("%s   /   FASE %d     %d / %d", "%s   /   PHASE %d     %d / %d",*IdiomaJE::Tr(Yo->NombreVisible().ToString()),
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
					return Yo->TextoFaseRestante > 0.f ? FText::FromString(IdiomaJE::Tr(Yo->TextoFase.ToString())) : FText::GetEmpty(); })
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
