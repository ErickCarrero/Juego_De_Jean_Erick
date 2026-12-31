#include "PlanetaSaldo.h"
#include "AudioJE.h"
#include "CarretillaJE.h"
#include "ClienteSaldo.h"
#include "IdiomaJE.h"
#include "KitFilo.h"
#include "MuestraVendible.h"
#include "NaveExterior.h"
#include "NaveTiendaBlockout.h"
#include "RedVeta.h"
#include "SaldoBotin.h"
#include "Components/MeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SaldoPlano.inl"
#include "SaldoCasco.inl"
#include "Sistema/PartidaJE.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

// PROVISIONAL: luz de la noche. Se prueban en vivo desde la consola.
static TAutoConsoleVariable<float> ExposicionSaldo(TEXT("je.Saldo.Exposicion"),.3f,TEXT("Saldo Final: exposicion fija (EV100). Mas alto = mas oscuro"));
static TAutoConsoleVariable<float> LuzSaldo(TEXT("je.Saldo.Luz"),1.f,TEXT("Saldo Final: fuerza de las lamparas de los pasillos"));
static TAutoConsoleVariable<float> LinternaSaldo(TEXT("je.Saldo.Linterna"),1.f,TEXT("Saldo Final: fuerza de la linterna"));
static TAutoConsoleVariable<float> PersonajeSaldo(TEXT("je.Saldo.Personaje"),.05f,TEXT("Saldo Final: claridad minima de los personajes a oscuras (1 = como en los demas sitios)"));
static TAutoConsoleVariable<float> ReboteSaldo(TEXT("je.Saldo.Rebote"),14.f,TEXT("Saldo Final: luz suave alrededor de quien lleva linterna (candelas)"));
static TAutoConsoleVariable<int32> SombrasSaldo(TEXT("je.Saldo.Sombras"),1,TEXT("Saldo Final: sombras en las lamparas cercanas"));

namespace
{
	const FVector LugarNaveSaldo(-6000,0,0);
	const FName MarcaHazSaldo(TEXT("LinternaSaldo"));
	constexpr int32 PrecioLinternaSaldo=35;   // PROVISIONAL
	constexpr float SegundosAnuncio=10.f, SegundosEstampida=40.f, SegundosEtiqueta=8.f, SegundosCoccion=6.f, SegundosCierre=60.f;
	constexpr int32 NumLocalesSaldo=UE_ARRAY_COUNT(PlanoSaldo::Locales);
	constexpr int32 NumNodosSaldo=UE_ARRAY_COUNT(PlanoSaldo::Nodos);

	UStaticMesh* MallaSaldo(const FString& Id) { return LoadObject<UStaticMesh>(nullptr,*SaldoJE::RutaMalla(Id),nullptr,LOAD_NoWarn|LOAD_Quiet); }
	UMaterialInterface* MaterialSaldo(const FString& Id) { return LoadObject<UMaterialInterface>(nullptr,*SaldoJE::RutaMaterial(Id),nullptr,LOAD_NoWarn|LOAD_Quiet); }
	FVector AVec(const FVector3f& P) { return FVector(P); }
	bool JuntoSaldo(const FVector& A,const FVector& B,double Radio,double Alto=190) { return FVector::DistSquared2D(A,B)<FMath::Square(Radio) && FMath::Abs(A.Z-B.Z)<Alto; }
	FString NombreTiendaSaldo(int32 I)
	{
		if(I<0 || I>=NumLocalesSaldo) return FString();
		return IdiomaJE::Ingles() ? PlanoSaldo::Locales[I].Ingles : PlanoSaldo::Locales[I].Nombre;
	}
}

// ---------------------------------------------------------------- Estado

AEstadoSaldo::AEstadoSaldo()
{
	bReplicates=true;
	bAlwaysRelevant=true;
	SetNetUpdateFrequency(12);
}

void AEstadoSaldo::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEstadoSaldo,Oferta);
	DOREPLIFETIME(AEstadoSaldo,Fase);
	DOREPLIFETIME(AEstadoSaldo,Resta);
	DOREPLIFETIME(AEstadoSaldo,Falsas);
	DOREPLIFETIME(AEstadoSaldo,Recogidas);
	DOREPLIFETIME(AEstadoSaldo,Linternas);
	DOREPLIFETIME(AEstadoSaldo,Tarjetas);
	DOREPLIFETIME(AEstadoSaldo,Cajas);
	DOREPLIFETIME(AEstadoSaldo,bPuerta);
	DOREPLIFETIME(AEstadoSaldo,Etiqueta);
	DOREPLIFETIME(AEstadoSaldo,bEstrella);
	DOREPLIFETIME(AEstadoSaldo,Alarma);
	DOREPLIFETIME(AEstadoSaldo,Esporas);
	DOREPLIFETIME(AEstadoSaldo,Latas);
	DOREPLIFETIME(AEstadoSaldo,Coccion);
	DOREPLIFETIME(AEstadoSaldo,bCintas);
	DOREPLIFETIME(AEstadoSaldo,Cierre);
	DOREPLIFETIME(AEstadoSaldo,bJefeVencido);
}

void AEstadoSaldo::Reiniciar()
{
	Oferta=-1; Fase=0; Resta=0; Falsas=2; Recogidas=0; Linternas=0; Tarjetas=0; Cajas=0;
	bPuerta=false; Etiqueta=0; bEstrella=true; Alarma=0; Esporas=0; Latas=0; Coccion=0;
	bCintas=false; Cierre=0; bJefeVencido=false;
	ForceNetUpdate();
}

// ---------------------------------------------------------------- Armar

APlanetaSaldo::APlanetaSaldo()
{
	PrimaryActorTick.bCanEverTick=true;
	Raiz=CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);
}

bool APlanetaSaldo::EnRed() { return FParse::Param(FCommandLine::Get(),TEXT("RedVeta")); }

UStaticMeshComponent* APlanetaSaldo::Pieza(const FString& Id,const FVector& Lugar,float Giro,float Escala)
{
	auto* C=NewObject<UStaticMeshComponent>(this);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(Raiz);
	C->SetStaticMesh(MallaSaldo(Id));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->SetRelativeTransform(FTransform(FRotator(0,Giro,0),Lugar,FVector(Escala)));
	C->RegisterComponent();
	Visibles.Add(C);
	return C;
}

UInstancedStaticMeshComponent* APlanetaSaldo::Lote(const FString& Id,const TCHAR* Material)
{
	auto* C=NewObject<UInstancedStaticMeshComponent>(this);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(Raiz);
	C->SetStaticMesh(MallaSaldo(Id));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	if(Material)
	{
		// Solo cambia el tubo: la carcasa conserva su material.
		const int32 Ranura=C->GetMaterialIndex(TEXT("Tubo"));
		if(auto* M=MaterialSaldo(Material)) C->SetMaterial(FMath::Max(0,Ranura),M);
	}
	C->RegisterComponent();
	Visibles.Add(C);
	return C;
}

USpotLightComponent* APlanetaSaldo::Foco(const FVector& Lugar,const FLinearColor& Color,float Candelas,float Radio,float Cono)
{
	auto* C=NewObject<USpotLightComponent>(this);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(Raiz);
	C->SetRelativeLocationAndRotation(Lugar,FRotator(-90,0,0));
	C->SetIntensityUnits(ELightUnits::Candelas);
	C->SetIntensity(Candelas);
	C->SetLightColor(Color);
	C->SetAttenuationRadius(Radio);
	C->SetOuterConeAngle(Cono);
	C->SetInnerConeAngle(Cono*.45f);
	C->SetSourceRadius(14.f);
	C->SetCastShadows(false);
	C->RegisterComponent();
	return C;
}

UPointLightComponent* APlanetaSaldo::Punto(const FVector& Lugar,const FLinearColor& Color,float Candelas,float Radio)
{
	auto* C=NewObject<UPointLightComponent>(this);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(Raiz);
	C->SetRelativeLocation(Lugar);
	C->SetIntensityUnits(ELightUnits::Candelas);
	C->SetIntensity(Candelas);
	C->SetLightColor(Color);
	C->SetAttenuationRadius(Radio);
	C->SetSourceRadius(20.f);
	C->SetCastShadows(false);
	C->RegisterComponent();
	return C;
}

void APlanetaSaldo::Armar()
{
	using namespace PlanoSaldo;
	// Choque: cajas invisibles exactas del plano. Lo que se ve no choca.
	Choques=NewObject<UInstancedStaticMeshComponent>(this,TEXT("ChoqueSaldo"));
	Choques->SetMobility(EComponentMobility::Movable);
	Choques->SetupAttachment(Raiz);
	Choques->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
	Choques->SetCollisionProfileName(TEXT("BlockAll"));
	Choques->SetHiddenInGame(true);
	Choques->SetCastShadow(false);
	TArray<FTransform> Cajas;
	Cajas.Reserve(UE_ARRAY_COUNT(Choque));
	for(const FCaja& C:Choque) Cajas.Emplace(FRotator(C.Cab,C.Gir,0),AVec(C.C),AVec(C.T)/100.);
	Choques->AddInstances(Cajas,false,false);
	Choques->RegisterComponent();

	int32 Faltan=0;
	for(const TCHAR* N:Casco) if(!Pieza(N,FVector::ZeroVector,0)->GetStaticMesh()) ++Faltan;

	// Muebles: un lote por tipo. Las lamparas se separan por estado para apagar o hacer fallar su tubo.
	TMap<FString,UInstancedStaticMeshComponent*> Lotes;
	TMap<FString,TArray<FTransform>> Sitios;
	for(const FProp& P:Props)
	{
		const FString Tipo=Tipos[P.T];
		FString Clave=Tipo;
		if(Tipo==TEXT("Tubo") || Tipo==TEXT("Foco") || Tipo==TEXT("Farola"))
		{
			int32 Estado=0; // Sin lampara al lado, como en las tiendas, el tubo esta fundido.
			double Mejor=FMath::Square(260.);
			for(const FLuz& Z:Luces)
				if(const double D=FVector::DistSquared2D(FVector(Z.X,Z.Y,0),FVector(P.X,P.Y,0)); D<Mejor) { Mejor=D; Estado=Z.Estado; }
			Clave+=Estado==0 ? TEXT("|TuboApagado") : Estado==2 ? TEXT("|TuboParpadea") : TEXT("|Tubo");
		}
		Sitios.FindOrAdd(Clave).Emplace(FRotator(0,P.G,0),FVector(P.X,P.Y,P.Z),FVector(P.E));
		if(Tipo==TEXT("Colgante")) { NombresRotulo.Add(TEXT("RotuloColgante")); Rotulos.Add(Pieza(TEXT("RotuloColganteES"),FVector(P.X,P.Y,P.Z),P.G)); }
	}
	for(auto& S:Sitios)
	{
		FString Tipo=S.Key, Material;
		S.Key.Split(TEXT("|"),&Tipo,&Material);
		auto* C=Lote(Tipo,Material.IsEmpty() ? nullptr : *Material);
		if(!C->GetStaticMesh()) ++Faltan;
		C->AddInstances(S.Value,false,false);
		if(Tipo.StartsWith(TEXT("Afiche")) || Tipo==TEXT("Columna")) Afiches.Add(C);
	}

	auto Rotulo=[&](const FString& Id,const FVector& Lugar,float Giro) { NombresRotulo.Add(Id); Rotulos.Add(Pieza(Id+TEXT("ES"),Lugar,Giro)); };
	for(int32 I=0;I<NumLocalesSaldo;++I) Rotulo(FString::Printf(TEXT("Rotulo%d"),I),AVec(Locales[I].Rotulo),Locales[I].Giro);
	Rotulo(TEXT("RotuloFachada"),FVector(-2450,0,800),180);
	Rotulo(TEXT("RotuloPersonal"),FVector(1975,0,415),180);
	// Caja oscura detras de las letras: sin ella se leian al reves desde el lado contrario.
	auto* Caja=Pieza(TEXT("Linterna"),FVector(-640,-620,300),0);
	Caja->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
	Caja->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,*SaldoJE::RutaMaterial(TEXT("Oscuro"))));
	Caja->SetRelativeScale3D(FVector(1.88f,1.88f,.42f));
	for(int32 I=0;I<4;++I)
	{
		const FRotator R(0,I*90,0);
		Rotulo(TEXT("RotuloInfo"),FVector(-640,-620,0)+R.RotateVector(FVector(96,0,300)),R.Yaw);
	}
	Rotulo(TEXT("RotuloCocina"),FVector(2060,6500,372),180);
	Rotulo(TEXT("RotuloMontacargas"),FVector(-2600,1900,388),180);

	// Cosas que se recogen o se mueven.
	for(const FVector3f& P:PlanoSaldo::Linternas) Linternas.Add(Pieza(TEXT("Linterna"),AVec(P)+FVector(0,0,3),float(int32(P.X+P.Y)%360)));
	Tarjeta[0]=Pieza(TEXT("Tarjeta0"),TarjetaA,20);
	Tarjeta[1]=Pieza(TEXT("Tarjeta1"),TarjetaB,-35);
	Puerta=Pieza(TEXT("PuertaPersonal"),PlanoSaldo::Puerta,0);
	// La malla no trae choque propio: una caja del tamaño de la puerta.
	{
		auto* Tope=NewObject<UStaticMeshComponent>(this,TEXT("TopePuerta"));
		Tope->SetMobility(EComponentMobility::Movable);
		Tope->SetupAttachment(Puerta);
		Tope->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
		Tope->SetRelativeTransform(FTransform(FRotator::ZeroRotator,FVector(0,0,178),FVector(.3,2.84,3.6)));
		Tope->SetCollisionProfileName(TEXT("BlockAll"));
		Tope->SetHiddenInGame(true);
		Tope->SetCastShadow(false);
		Tope->RegisterComponent();
	}
	Televisor=Pieza(TEXT("Televisor"),PlanoSaldo::Estrella,180);
	Etiqueta=Pieza(TEXT("Etiqueta"),PlanoSaldo::Estrella,180);
	Pieza(TEXT("Luna"),FVector(-15200,-6400,8600),0,9.f)->SetCastShadow(false);

	Cortinas=Lote(TEXT("Cortina"),nullptr);
	Cortinas->SetVisibility(false);
	{
		TArray<FTransform> Sesenta;
		Sesenta.Init(FTransform::Identity,60);
		Cortinas->AddInstances(Sesenta,false,false);
	}
	bIdiomaVisto=!IdiomaJE::Ingles();
	PonerIdioma();
	UE_LOG(LogTemp,Display,TEXT("SALDO_ARMADO choques=%d muebles=%d tipos=%d faltan=%d"),Choques->GetInstanceCount(),int32(UE_ARRAY_COUNT(Props)),Sitios.Num(),Faltan);
}

void APlanetaSaldo::ArmarLuces()
{
	using namespace PlanoSaldo;
	for(int32 I=0;I<int32(UE_ARRAY_COUNT(Luces));++I)
	{
		const FLuz& Z=Luces[I];
		// Tubos frios y viejos, faroles de sodio y focos altos verdosos.
		const FLinearColor Color=Z.Clase==1 ? FLinearColor(1.f,.56f,.22f) : Z.Clase==2 ? FLinearColor(.72f,.9f,.82f) :
			Z.Zona==4 ? FLinearColor(1.f,.42f,.24f) : I%5==0 ? FLinearColor(1.f,.8f,.55f) : FLinearColor(.74f,.92f,.86f);
		auto* C=Foco(FVector(Z.X,Z.Y,Z.Z-14),Color,0.f,Z.Clase==0 ? 1050.f : Z.Clase==1 ? 1500.f : 1700.f,Z.Clase==0 ? 74.f : 62.f);
		Lamparas.Add(C);
	}
	// El neon de cada tienda apenas tiñe su puerta.
	for(int32 I=0;I<NumLocalesSaldo;++I)
	{
		const FVector P=AVec(Locales[I].Rotulo)+FRotator(0,Locales[I].Giro,0).RotateVector(FVector(70,0,-20));
		Neones.Add(Punto(P,I%2 ? FLinearColor(.1f,.85f,1.f) : FLinearColor(1.f,.16f,.3f),14.f,430.f));
	}
	Neones.Add(Punto(FVector(-2620,0,760),FLinearColor(1.f,.08f,.1f),190.f,2300.f));
	Neones.Add(Punto(FVector(-1900,470,130),FLinearColor(.25f,.8f,1.f),26.f,480.f));
	// Luz de luna sobre el estacionamiento, sin sombra y muy tenue.
	Rellenos.Add(Punto(FVector(-6400,0,2500),FLinearColor(.32f,.5f,1.f),420.f,6200.f));
	Rellenos.Add(Punto(FVector(6600,0,250),FLinearColor(1.f,.42f,.24f),150.f,3200.f));
	LuzOferta=Punto(FVector::ZeroVector,FLinearColor(1.f,.72f,.12f),0.f,900.f);
	LuzAlarma=Punto(PlanoSaldo::Estrella+FVector(-60,0,240),FLinearColor(1.f,.03f,.02f),0.f,1500.f);

	Ambiente=NewObject<UPostProcessComponent>(this,TEXT("NocheSaldo"));
	Ambiente->SetupAttachment(Raiz);
	Ambiente->bUnbound=true;
	Ambiente->BlendWeight=0.f;
	Ambiente->Priority=18.f;
	FPostProcessSettings& S=Ambiente->Settings;
	// Exposicion fija: si el ojo se adaptara, las tiendas a oscuras acabarian viendose.
	S.bOverride_AutoExposureMinBrightness=S.bOverride_AutoExposureMaxBrightness=true;
	S.AutoExposureMinBrightness=S.AutoExposureMaxBrightness=ExposicionSaldo.GetValueOnGameThread();
	S.bOverride_AutoExposureBias=true;
	S.AutoExposureBias=0.f;
	S.bOverride_VignetteIntensity=true;
	S.VignetteIntensity=.62f;
	S.bOverride_BloomIntensity=true;
	S.BloomIntensity=.85f;
	S.bOverride_FilmGrainIntensity=true;
	S.FilmGrainIntensity=.14f;
	S.bOverride_SceneColorTint=true;
	S.SceneColorTint=FLinearColor(.93f,1.f,.99f);
	Ambiente->RegisterComponent();
}

void APlanetaSaldo::ArmarRutas()
{
	Vecinos.SetNum(NumNodosSaldo);
	for(const auto& A:PlanoSaldo::Aristas) { Vecinos[A[0]].Add(uint8(A[1])); Vecinos[A[1]].Add(uint8(A[0])); }
	// Un recorrido en anchura desde cada destino: Rutas[De][A] es el siguiente paso.
	Rutas.SetNum(NumNodosSaldo);
	for(auto& R:Rutas) R.Init(255,NumNodosSaldo);
	for(int32 A=0;A<NumNodosSaldo;++A)
	{
		TArray<int32> Cola;
		Cola.Add(A);
		Rutas[A][A]=uint8(A);
		for(int32 I=0;I<Cola.Num();++I)
			for(const uint8 N:Vecinos[Cola[I]]) if(Rutas[N][A]==255) { Rutas[N][A]=uint8(Cola[I]); Cola.Add(N); }
	}
}

int32 APlanetaSaldo::NumNodos() const { return NumNodosSaldo; }
FVector APlanetaSaldo::Nodo(int32 I) const { return M(AVec(PlanoSaldo::Nodos[FMath::Clamp(I,0,NumNodosSaldo-1)])); }
int32 APlanetaSaldo::SiguienteNodo(int32 De,int32 A) const { return Rutas.IsValidIndex(De) && Rutas[De].IsValidIndex(A) && Rutas[De][A]!=255 ? Rutas[De][A] : INDEX_NONE; }
int32 APlanetaSaldo::VecinoAlAzar(int32 De) const { return Vecinos.IsValidIndex(De) && !Vecinos[De].IsEmpty() ? Vecinos[De][FMath::RandHelper(Vecinos[De].Num())] : 0; }

int32 APlanetaSaldo::NodoCercano(const FVector& Mundo) const
{
	const FVector P=L(Mundo);
	int32 Mejor=0;
	double D=TNumericLimits<double>::Max();
	for(int32 I=0;I<NumNodosSaldo;++I)
		if(const double N=FVector::DistSquared2D(P,AVec(PlanoSaldo::Nodos[I])); N<D)
		{
			// Dentro de una tienda el nodo del pasillo puede estar mas cerca, pero hay una pared en medio.
			FHitResult H;
			if(N>FMath::Square(150.) && GetWorld()->LineTraceSingleByObjectType(H,M(P+FVector(0,0,150)),Nodo(I)+FVector(0,0,150),FCollisionObjectQueryParams(ECC_WorldStatic))) continue;
			D=N; Mejor=I;
		}
	return Mejor;
}

void APlanetaSaldo::BeginPlay()
{
	Super::BeginPlay();
	Armar();
	ArmarLuces();
	ArmarRutas();
	FActorSpawnParameters Params;
	Params.Owner=this;
	Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FTransform T=LugarNave();
	NaveAterrizada=GetWorld()->SpawnActor<ANaveExterior>(ANaveExterior::StaticClass(),T.GetLocation(),T.Rotator(),Params);
	if(NaveAterrizada.IsValid()) { NaveAterrizada->FijarRampa(1.f); NaveAterrizada->FijarColision(true); }
	MostrarNave(false);
	Carretilla=GetWorld()->SpawnActor<ACarretillaJE>(Apartadero(),GiroLlegada(),Params);
	if(Carretilla.IsValid()) Carretilla->Aparcar(Apartadero(),GiroLlegada());
	if(GetNetMode()!=NM_Client) EstadoVisto=GetWorld()->SpawnActor<AEstadoSaldo>(Params);
	if(EnRed())
	{
		// Los dos equipos arman lo mismo en el mismo orden: basta con poder nombrarlo por red.
		SetNetAddressable();
		Choques->SetNetAddressable();
		TInlineComponentArray<UPrimitiveComponent*> Piezas(this);
		for(auto* C:Piezas) if(C->GetFName()==TEXT("TopePuerta")) C->SetNetAddressable();
		if(Carretilla.IsValid()) Carretilla->SetNetAddressable();
		if(NaveAterrizada.IsValid())
		{
			NaveAterrizada->SetNetAddressable();
			TInlineComponentArray<UPrimitiveComponent*> Rampa(NaveAterrizada.Get());
			for(auto* C:Rampa) C->SetNetAddressable();
		}
	}
	for(auto& C:Visibles) if(C) C->SetHiddenInGame(true);
	for(auto& C:Lamparas) C->SetVisibility(false);
	for(auto& C:Neones) C->SetVisibility(false);
	for(auto& C:Rellenos) C->SetVisibility(false);
}

void APlanetaSaldo::EndPlay(const EEndPlayReason::Type Motivo)
{
	QuitarCielo(false);
	TaparLoAjeno(false);
	Super::EndPlay(Motivo);
}

void APlanetaSaldo::PonerIdioma()
{
	const bool EN=IdiomaJE::Ingles();
	if(bIdiomaVisto==EN) return;
	bIdiomaVisto=EN;
	for(int32 I=0;I<Rotulos.Num();++I) Rotulos[I]->SetStaticMesh(MallaSaldo(NombresRotulo[I]+(EN?TEXT("EN"):TEXT("ES"))));
	auto* Papel=MaterialSaldo(EN?TEXT("AfichesEN"):TEXT("Afiches"));
	if(Papel) for(auto& C:Afiches)
		if(const int32 R=C->GetMaterialIndex(TEXT("Afiches")); R!=INDEX_NONE) C->SetMaterial(R,Papel);
}

// ---------------------------------------------------------------- Viaje

FTransform APlanetaSaldo::LugarNave() const { return FTransform(FRotator(0,180,0),LugarNaveSaldo+FVector(0,0,12))*GetActorTransform(); }
FVector APlanetaSaldo::PosicionRampa() const { return M(LugarNaveSaldo+FVector(1550,0,0)); }
FVector APlanetaSaldo::Apartadero() const { return M(FVector(-4180,760,3)); }
ANaveExterior* APlanetaSaldo::Nave() const { return NaveAterrizada.Get(); }
int32 APlanetaSaldo::CargaPendiente() const { return Carretilla.IsValid() ? Carretilla->Cantidad() : 0; }

FVector APlanetaSaldo::PuntoLlegada() const
{
	return NaveAterrizada.IsValid() ? NaveAterrizada->PieRampa()+FVector(0,0,10) : M(LugarNaveSaldo+FVector(1900,0,110));
}

FTransform APlanetaSaldo::VistaAterrizaje() const
{
	const FVector Ojo(-8900,-2400,380); // desde el fondo del estacionamiento: la nave baja con la fachada detras
	return FTransform((LugarNaveSaldo+FVector(0,0,620)-Ojo).Rotation(),Ojo)*GetActorTransform();
}

FString APlanetaSaldo::Subtitulo() const
{
	return IdiomaJE::Ingles() ? TEXT("Final Sale · Abandoned mall. Bring a flashlight") : TEXT("Saldo Final · Centro comercial abandonado. Lleva linterna");
}

void APlanetaSaldo::MostrarNave(bool bSi)
{
	if(!NaveAterrizada.IsValid()) return;
	NaveAterrizada->SetActorHiddenInGame(!bSi);
	NaveAterrizada->FijarColision(bSi);
	NaveAterrizada->SetActorTickEnabled(bSi);
}

AEstadoSaldo* APlanetaSaldo::Estado() const
{
	if(!EstadoVisto.IsValid()) for(TActorIterator<AEstadoSaldo> It(GetWorld());It;++It) { EstadoVisto=*It; break; }
	return EstadoVisto.Get();
}

void APlanetaSaldo::Limpiar()
{
	for(auto& C:Clientes) if(C.IsValid()) { C->SoltarCarga(); C->Destroy(); }
	Clientes.Reset();
	Gerente.Reset();
	if(Carretilla.IsValid())
	{
		Carretilla->Aparcar(Apartadero(),GiroLlegada());
		// En patrulla nadie aviso de la carga olvidada: se queda en el carro.
		while(!EnRed() && Carretilla->Cantidad()>0) if(auto* Vieja=Carretilla->Sacar()) Vieja->Destroy();
	}
	for(auto R:RecursosVeta) if(R.IsValid() && !R->EstaCargada() && !R->bEnJaula) R->Destroy();
	RecursosVeta.Reset();
}

void APlanetaSaldo::PrepararExpedicion()
{
	if(GetNetMode()==NM_Client) return;
	Limpiar();
	if(auto* E=Estado()) E->Reiniciar();
	bRepartido=false;
	FinFase=Tiempo+60.f;
	FinAlarma=FinCoccion=AvanceEtiqueta=InicioCierre=ProximaAlarma=0.f;
	bQuitandoEtiqueta=false;
	PlatoEnOlla=0;
	UltimaOferta=-1;
	NivelVisto=0;
	Refuerzo=Tiempo+40.f;
	UE_LOG(LogTemp,Display,TEXT("SALDO_VISITA nueva"));
}

AMuestraVendible* APlanetaSaldo::SoltarBotin(int32 Cual,const FVector& Mundo,bool bEmpujar)
{
	if(GetNetMode()==NM_Client || Cual<0 || Cual>=int32(UE_ARRAY_COUNT(SaldoJE::Tabla))) return nullptr;
	const auto& B=SaldoJE::Tabla[Cual];
	FActorSpawnParameters Params;
	Params.Owner=this;
	Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto* Obj=GetWorld()->SpawnActor<AMuestraVendible>(Mundo+FVector(0,0,B.Escala.Z*50+4),FRotator(0,FMath::FRandRange(0.f,360.f),0),Params);
	if(!Obj) return nullptr;
	Obj->Configurar(B.Nombre,B.Precio,LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")),nullptr,B.Escala,B.bVivo);
	if(bEmpujar && Obj->Malla->IsSimulatingPhysics()) Obj->Malla->SetPhysicsLinearVelocity(FVector(FMath::FRandRange(-90.f,90.f),FMath::FRandRange(-90.f,90.f),170));
	RecursosVeta.Add(Obj);
	if(GetNetMode()==NM_ListenServer && EnRed())
		if(auto* C=GetWorld()->SpawnActor<ACargaPatrulla>()) C->Vincular(Obj);
	return Obj;
}

AClienteSaldo* APlanetaSaldo::Crear(int32 Tipo,const FVector& Local,float Giro,int32 Pose)
{
	const FTransform T(FRotator(0,Giro,0),M(Local+FVector(0,0,4)));
	auto* C=GetWorld()->SpawnActorDeferred<AClienteSaldo>(AClienteSaldo::StaticClass(),T,this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if(!C) return nullptr;
	C->VarianteRed=uint8(Tipo);
	C->Semilla=uint8(Pose ? Pose : FMath::RandRange(0,255));
	if(Tipo==AClienteSaldo::Maniqui) C->Semilla=uint8(Pose);
	C->FinishSpawning(T);
	if(NivelVisto>1) C->EscalarNivel(NivelVisto);
	Clientes.Add(C);
	return C;
}

void APlanetaSaldo::Repartir()
{
	using namespace PlanoSaldo;
	bRepartido=true;
	// Botin: cuatro de cada cinco puntos, para que cada visita sea distinta.
	int32 Objetos=0;
	for(const FPunto& P:Botin) if(FMath::FRand()<.8f && SoltarBotin(P.Tipo,M(FVector(P.X,P.Y,P.Z)),false)) ++Objetos;
	TArray<int32> Orden;
	for(int32 I=0;I<int32(UE_ARRAY_COUNT(Puestos));++I) Orden.Add(I);
	for(int32 I=Orden.Num()-1;I>0;--I) Orden.Swap(I,FMath::RandRange(0,I));
	int32 Compradores=0,Total=0;
	for(const int32 I:Orden)
	{
		const FPunto& P=Puestos[I];
		if(P.Tipo==0 && ++Compradores>14) continue;
		Crear(P.Tipo,FVector(P.X,P.Y,P.Z),FMath::FRandRange(0.f,360.f));
		++Total;
	}
	for(const FManiqui& F:Maniquies) Crear(AClienteSaldo::Maniqui,FVector(F.X,F.Y,0),F.G,F.Pose);
	UE_LOG(LogTemp,Display,TEXT("SALDO_REPARTO objetos=%d clientes=%d maniquies=%d"),Objetos,Total,int32(UE_ARRAY_COUNT(Maniquies)));
}

AMuestraVendible* APlanetaSaldo::BotinSuelto(const FVector& Mundo,float Radio) const
{
	AMuestraVendible* Mejor=nullptr;
	double D=FMath::Square(double(Radio));
	for(const auto& R:RecursosVeta)
		if(R.IsValid() && !R->EstaCargada() && !R->bEnJaula && FMath::Abs(R->GetActorLocation().Z-Mundo.Z)<160)
			if(const double N=FVector::DistSquared2D(R->GetActorLocation(),Mundo); N<D) { D=N; Mejor=R.Get(); }
	return Mejor;
}

void APlanetaSaldo::JefeVencido()
{
	if(auto* E=Estado()) { E->bJefeVencido=true; E->bCintas=false; E->Cierre=0; E->ForceNetUpdate(); }
	InicioCierre=0.f;
	for(auto& C:Clientes) if(C.IsValid() && C->EsCria()) C->Desplomar();
	UE_LOG(LogTemp,Display,TEXT("SALDO_JEFE vencido"));
}
void APlanetaSaldo::FijarCintas(bool bSi) { if(auto* E=Estado()) { E->bCintas=bSi; E->ForceNetUpdate(); } }
void APlanetaSaldo::EmpezarCierre() { if(InicioCierre<=0.f) InicioCierre=Tiempo; }

void APlanetaSaldo::LlamarClientes(int32 Cuantos)
{
	int32 Crias=0;
	for(auto& C:Clientes) if(C.IsValid() && C->EstaVivo() && C->EsCria()) ++Crias;
	for(int32 I=0;I<Cuantos && Crias<6;++I,++Crias)
	{
		const float A=FMath::FRandRange(0.f,2*PI);
		const FVector P=PlanoSaldo::Arena+FVector(FMath::Cos(A)*1500,FMath::Sin(A)*1050,0);
		if(auto* C=Crear(FMath::FRand()<.25f ? AClienteSaldo::Carrito : AClienteSaldo::Comprador,P,FMath::RadiansToDegrees(A)+180))
		{
			C->bDeJefe=true;
			C->Atraer(M(PlanoSaldo::Arena),12.f);
		}
	}
}

bool APlanetaSaldo::DestinoHorda(int32& N,FVector& P) const
{
	const auto* E=Estado();
	if(!E) return false;
	const int32 Cual=E->Alarma ? PlanoSaldo::LocalEstrella : E->Fase==2 ? E->Oferta : INDEX_NONE;
	if(Cual<0 || Cual>=NumLocalesSaldo) return false;
	N=PlanoSaldo::Locales[Cual].Nodo;
	P=M(AVec(PlanoSaldo::Locales[Cual].Dentro));
	return true;
}

// ---------------------------------------------------------------- Tick

bool APlanetaSaldo::HayJugadores(float* Cerca,const FVector* Lugar) const
{
	bool Hay=false;
	for(const UKitFilo* K:UKitFilo::Kits())
	{
		const AActor* P=K ? K->GetOwner() : nullptr;
		if(!P || !Contiene(P->GetActorLocation())) continue;
		Hay=true;
		if(Cerca && Lugar) *Cerca=FMath::Min(*Cerca,float(FVector::Dist(P->GetActorLocation(),*Lugar)));
	}
	return Hay;
}

int32 APlanetaSaldo::QuienEs(const APawn* P)
{
	if(!P || !EnRed()) return 0;
	for(TActorIterator<AExploradorVeta> It(P->GetWorld());It;++It) if(It->Cuerpo==P) return It->EsInvitado ? 1 : 0;
	return 0;
}

APlanetaSaldo* APlanetaSaldo::De(const AActor* Quien)
{
	if(!Quien || !Quien->GetWorld()) return nullptr;
	for(TActorIterator<APlanetaSaldo> It(Quien->GetWorld());It;++It) if(It->Contiene(Quien->GetActorLocation())) return *It;
	return nullptr;
}

float APlanetaSaldo::Falla(const FVector& Sitio,float T)
{
	// Fallos cortos y nerviosos, y de vez en cuando un apagon de un par de segundos.
	const float S=float(FMath::Frac(Sitio.X*.0137+Sitio.Y*.0311)*40.);
	const float Tramo=FMath::Frac(FMath::Sin(FMath::FloorToFloat(T*.6f+S)*78.233f)*9631.73f);
	if(Tramo>.86f || Tramo<-.86f) return .02f;
	if(FMath::Abs(Tramo)<.45f) return 1.f;
	return FMath::Abs(FMath::Frac(FMath::Sin(FMath::FloorToFloat(T*17.f+S)*12.9898f)*43758.5453f))>.42f ? .08f : 1.f;
}

void APlanetaSaldo::Tick(float Dt)
{
	Super::Tick(Dt);
	Tiempo+=Dt;
	if(GetNetMode()!=NM_Client) Dirigir(Dt);
	if(GetNetMode()!=NM_DedicatedServer) Mostrar(Dt);
	Arrastrar();
}

void APlanetaSaldo::AnunciarOferta(int32 Local)
{
	auto* E=Estado();
	if(!E) return;
	E->Oferta=int8(Local);
	E->Fase=1;
	FinFase=Tiempo+SegundosAnuncio;
	UltimaOferta=Local;
	E->ForceNetUpdate();
	UE_LOG(LogTemp,Display,TEXT("SALDO_OFERTA anuncio=%s"),PlanoSaldo::Locales[Local].Nombre);
}

void APlanetaSaldo::Dirigir(float Dt)
{
	auto* E=Estado();
	if(!E || !HayJugadores()) return;
	if(!bRepartido)
	{
		if(Tiempo<.5f) return; // la fisica de las cajas se registra en el primer cuadro
		Repartir();
	}
	// Nivel de los enemigos segun el reloj comun de la partida.
	int32 Nivel=1;
	for(const UKitFilo* K:UKitFilo::Kits()) if(K && K->DatosPartida()) Nivel=FMath::Max(Nivel,K->DatosPartida()->NivelEnemigos());
	if(Nivel!=NivelVisto) { NivelVisto=Nivel; for(auto& C:Clientes) if(C.IsValid()) C->EscalarNivel(Nivel); }
	Clientes.RemoveAll([](const auto& C){ return !C.IsValid(); });

	// Quien cae fuera del edificio vuelve a la rampa.
	for(UKitFilo* K:UKitFilo::Kits())
		if(auto* P=K ? Cast<APawn>(K->GetOwner()) : nullptr; P && Contiene(P->GetActorLocation()) && L(P->GetActorLocation()).Z<-1300)
		{
			P->TeleportTo(PuntoLlegada()+FVector(0,0,90),GiroLlegada());
			if(P->GetMovementComponent()) P->GetMovementComponent()->StopMovementImmediately();
		}

	// Un maniqui falso o un cliente pausado por el modo pacifico no cuenta: sin hostilidad no hay ofertas.
	bool Pausa=true;
	for(auto& C:Clientes) if(C.IsValid() && !C->IsHidden()) { Pausa=false; break; }

	if(!Pausa || Clientes.IsEmpty())
	{
		if(Tiempo>=FinFase)
		{
			if(E->Fase==0)
			{
				int32 Cual=FMath::RandRange(0,NumLocalesSaldo-1);
				if(Cual==UltimaOferta) Cual=(Cual+1+FMath::RandHelper(NumLocalesSaldo-1))%NumLocalesSaldo;
				AnunciarOferta(Cual);
			}
			else if(E->Fase==1)
			{
				E->Fase=2;
				FinFase=Tiempo+SegundosEstampida;
				// Lo rebajado: dos piezas de mas en la tienda, para quien se atreva a entrar.
				const FVector D=AVec(PlanoSaldo::Locales[E->Oferta].Dentro);
				for(int32 I=0;I<2;++I) SoltarBotin(FMath::RandRange(0,3),M(D+FVector(FMath::FRandRange(-120.f,120.f),FMath::FRandRange(-120.f,120.f),60)));
				UE_LOG(LogTemp,Display,TEXT("SALDO_OFERTA estampida=%s"),PlanoSaldo::Locales[E->Oferta].Nombre);
			}
			else { E->Fase=0; E->Oferta=-1; FinFase=Tiempo+FMath::FRandRange(110.f,170.f); }
			E->ForceNetUpdate();
		}
	}
	else FinFase=FMath::Max(FinFase,Tiempo+8.f);
	E->Resta=uint8(FMath::Clamp(FMath::CeilToInt(FinFase-Tiempo),0,255));

	// Quitar la alarma: alguien tiene que quedarse junto a la caja.
	if(bQuitandoEtiqueta && E->bEstrella && E->Etiqueta<100)
	{
		float Cerca=1e6f;
		const FVector Lugar=M(PlanoSaldo::Etiqueta);
		HayJugadores(&Cerca,&Lugar);
		if(Cerca>260.f) { bQuitandoEtiqueta=false; AvanceEtiqueta=0.f; }
		else AvanceEtiqueta+=Dt;
		E->Etiqueta=uint8(FMath::Clamp(int32(AvanceEtiqueta*100.f/SegundosEtiqueta),0,100));
		if(E->Etiqueta>=100) AudioJE::Mundo(this,TEXT("Saldo_Etiqueta"),Lugar,.7f);
	}
	E->Alarma=uint8(FMath::Clamp(FMath::CeilToInt(FinAlarma-Tiempo),0,255));

	// Olla.
	if(PlatoEnOlla)
	{
		E->Coccion=uint8(FMath::Clamp(FMath::CeilToInt(FinCoccion-Tiempo),0,255));
		if(Tiempo>=FinCoccion)
		{
			SoltarBotin(PlatoEnOlla,M(PlanoSaldo::Cocina+FVector(-60,0,40)));
			AudioJE::Mundo(this,TEXT("Mercado_Cumplido"),M(PlanoSaldo::Cocina),.6f);
			PlatoEnOlla=0;
			E->Coccion=0;
			E->ForceNetUpdate();
		}
	}

	// Clientes que se reponen lejos de la vista.
	if(Tiempo>Refuerzo && !Pausa)
	{
		Refuerzo=Tiempo+22.f;
		int32 Vivo=0;
		for(auto& C:Clientes) if(C.IsValid() && C->EstaVivo() && C->Variante()!=AClienteSaldo::Maniqui && !C->EsCria()) ++Vivo;
		if(Vivo<19) for(int32 Intento=0;Intento<10;++Intento)
		{
			const auto& P=PlanoSaldo::Puestos[FMath::RandHelper(UE_ARRAY_COUNT(PlanoSaldo::Puestos))];
			if(P.Tipo>1) continue;
			float Cerca=1e6f;
			const FVector W=M(FVector(P.X,P.Y,P.Z));
			HayJugadores(&Cerca,&W);
			if(Cerca<3400.f) continue;
			Crear(P.Tipo,FVector(P.X,P.Y,P.Z),FMath::FRandRange(0.f,360.f));
			break;
		}
	}

	// Cierre del Gerente: el circulo de cortinas se estrecha y fuera duele.
	if(InicioCierre>0.f && !E->bJefeVencido)
	{
		if(!Gerente.IsValid() || !Gerente->EstaVivo()) { InicioCierre=0.f; E->Cierre=0; }
		else
		{
			E->Cierre=uint8(FMath::Clamp(1+int32((Tiempo-InicioCierre)*99.f/SegundosCierre),1,100));
			if(Tiempo>=ProximoGolpe)
			{
				ProximoGolpe=Tiempo+.6f;
				const float R=FMath::Lerp(PlanoSaldo::RadioArena,900.f,E->Cierre/100.f);
				for(UKitFilo* K:UKitFilo::Kits())
				{
					const auto* P=K ? K->GetOwner() : nullptr;
					if(!P || K->EstaMuerto()) continue;
					const FVector Q=L(P->GetActorLocation());
					if(Q.Z<-120 && Q.X>4000 && Q.X<9050 && FVector::Dist2D(Q,PlanoSaldo::Arena)>R) K->RecibirGolpe(nullptr,5.f,true,M(PlanoSaldo::Arena));
				}
			}
		}
	}
	// Si todos cayeron, el Gerente vuelve a su sitio con la vida llena.
	if(Gerente.IsValid() && Gerente->EstaVivo() && Gerente->VidaActual()<Gerente->VidaMaxima())
	{
		bool Pelea=false;
		for(const UKitFilo* K:UKitFilo::Kits()) if(K && !K->EstaMuerto() && L(K->GetOwner()->GetActorLocation()).X>2100 && Contiene(K->GetOwner()->GetActorLocation())) Pelea=true;
		Llamada=Pelea ? 0.f : Llamada+Dt;
		if(Llamada>7.f)
		{
			Llamada=0.f;
			Gerente->Destroy();
			for(auto& C:Clientes) if(C.IsValid() && C->EsCria()) C->Destroy();
			E->bCintas=false; E->Cierre=0; InicioCierre=0.f;
			Gerente=Crear(AClienteSaldo::Gerente,PlanoSaldo::Jefe,180);
			UE_LOG(LogTemp,Display,TEXT("SALDO_JEFE reinicio"));
		}
	}
}

void APlanetaSaldo::Arrastrar()
{
	const auto* E=Estado();
	if(!E || !E->bCintas) return;
	// El empujon es del propio jugador en su equipo: asi la prediccion de red no lo discute.
	for(auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
	{
		APawn* P=It->IsValid() ? It->Get()->GetPawn() : nullptr;
		if(!P || !P->IsLocallyControlled() || !Contiene(P->GetActorLocation())) continue;
		const FVector Q=L(P->GetActorLocation());
		if(Q.Z>-180) continue;
		for(const auto& C:PlanoSaldo::Cintas)
			if(Q.X>C.X0 && Q.X<C.X1 && Q.Y>C.Y0 && Q.Y<C.Y1) P->AddMovementInput(GetActorForwardVector()*C.Sentido,.85f,true);
	}
}

void APlanetaSaldo::QuitarCielo(bool bSi)
{
	if(!bSi)
	{
		for(auto& C:Cielo) if(C.IsValid()) C->SetVisibility(true);
		Cielo.Reset();
		return;
	}
	for(TActorIterator<AActor> It(GetWorld());It;++It)
	{
		if(*It==this) continue;
		for(UActorComponent* C:It->GetComponents())
			if(auto* S=Cast<USceneComponent>(C); S && S->GetVisibleFlag() && (S->IsA<USkyAtmosphereComponent>() || S->IsA<UVolumetricCloudComponent>() ||
				S->IsA<UExponentialHeightFogComponent>() || S->IsA<USkyLightComponent>() || S->IsA<UDirectionalLightComponent>()))
			{
				S->SetVisibility(false);
				Cielo.AddUnique(S);
			}
	}
}

// Nadir esta en el mismo mundo, a cientos de metros y de dia: de noche asomaba su cielo por encima del estacionamiento.
// Esta camara deja de dibujar lo que queda fuera; para el otro jugador no cambia nada.
void APlanetaSaldo::TaparLoAjeno(bool bSi)
{
	TArray<TWeakObjectPtr<AActor>> Nuevos;
	if(bSi) for(TActorIterator<AActor> It(GetWorld());It;++It)
		if(*It!=this && It->GetRootComponent() && !It->IsA<ANaveTiendaBlockout>() && !It->IsA<APawn>() && !Contiene(It->GetActorLocation())) Nuevos.Add(*It);
	if(auto* PC=GetWorld()->GetFirstPlayerController(); PC && PC->IsLocalController())
	{
		for(auto& A:Ajenos) if(A.IsValid()) PC->HiddenActors.RemoveSwap(A.Get());
		PC->HiddenActors.RemoveAllSwap([](const auto& A){ return !IsValid(A); });
		for(auto& A:Nuevos) PC->HiddenActors.Add(A.Get());
	}
	Ajenos=MoveTemp(Nuevos);
}

void APlanetaSaldo::Ambientar(bool bSi)
{
	if(bDentro==bSi) return;
	bDentro=bSi;
	for(auto& C:Visibles) if(C) C->SetHiddenInGame(!bSi);
	Ambiente->BlendWeight=bSi ? 1.f : 0.f;
	for(auto& C:Neones) C->SetVisibility(bSi);
	for(auto& C:Rellenos) C->SetVisibility(bSi);
	if(!bSi) for(auto& C:Lamparas) C->SetVisibility(false);
	if(!bSi) { QuitarCielo(false); TaparLoAjeno(false); }
	Revisar=0.f;
	UE_LOG(LogTemp,Display,TEXT("SALDO_NOCHE activa=%d"),bSi);
}

float APlanetaSaldo::LuzEn(const APawn* P) const
{
	const FVector Pecho=P->GetActorLocation()+FVector(0,0,25);
	FCollisionQueryParams Sin(SCENE_QUERY_STAT(LuzPersonajeSaldo),false,P);
	auto Lux=[&](const UPointLightComponent* C,bool bTapa)
	{
		if(!C || !C->GetVisibleFlag() || C->Intensity<=0.f) return 0.f;
		const FVector De=C->GetComponentLocation(),D=Pecho-De;
		const float Dist=FMath::Max(90.f,float(D.Size()));
		if(Dist>=C->AttenuationRadius) return 0.f;
		float V=C->Intensity/FMath::Square(Dist/100.f)*FMath::Square(1.f-FMath::Pow(Dist/C->AttenuationRadius,4.f));
		if(const auto* F=Cast<USpotLightComponent>(C))
		{
			const float Cos=FVector::DotProduct(D.GetSafeNormal(),F->GetForwardVector());
			const float Fuera=FMath::Cos(FMath::DegreesToRadians(F->OuterConeAngle)),Dentro=FMath::Cos(FMath::DegreesToRadians(F->InnerConeAngle));
			V*=FMath::Square(FMath::Clamp((Cos-Fuera)/FMath::Max(.001f,Dentro-Fuera),0.f,1.f));
		}
		// Una lampara del pasillo no alumbra a quien esta detras de una pared.
		if(V<.05f || !bTapa) return V;
		return GetWorld()->LineTraceTestByObjectType(Pecho,De+D.GetSafeNormal()*40.f,FCollisionObjectQueryParams(ECC_WorldStatic),Sin) ? 0.f : V;
	};
	float S=0.f;
	for(const auto& C:Lamparas) S+=Lux(C,true);
	for(const auto& C:Neones) S+=Lux(C,true);
	for(const auto& C:Rellenos) S+=Lux(C,false);
	S+=Lux(LuzOferta,true)+Lux(LuzAlarma,true);
	for(const UKitFilo* K:UKitFilo::Kits())
	{
		const AActor* Otro=K ? K->GetOwner() : nullptr;
		if(!Otro) continue;
		TInlineComponentArray<UPointLightComponent*> Luces(Otro);
		// De la linterna propia solo cuenta el rebote: el haz sale hacia delante.
		for(const auto* C:Luces) if(C->ComponentHasTag(MarcaHazSaldo) && (Otro!=P || !C->IsA<USpotLightComponent>())) S+=Lux(C,Otro!=P);
	}
	return S;
}
void APlanetaSaldo::SombrearPersonajes(float Dt)
{
	static const FName Claridad(TEXT("Claridad")),Curva(TEXT("Curva")),NieblaVado(TEXT("M_VadoNiebla"));
	const float Minimo=FMath::Clamp(PersonajeSaldo.GetValueOnGameThread(),0.f,1.f);
	for(auto It=Claridades.CreateIterator();It;++It) if(!It.Key().IsValid()) It.RemoveCurrent();
	for(UKitFilo* K:UKitFilo::Kits())
	{
		const auto* P=K ? Cast<APawn>(K->GetOwner()) : nullptr;
		if(!P) continue;
		const bool Aqui=Contiene(P->GetActorLocation());
		float* Nivel=Claridades.Find(K);
		if(!Aqui && !Nivel) continue;
		// Al salir vuelve de golpe a lo pintado y se deja de tocar.
		float C=1.f;
		if(Aqui)
		{
			const float Meta=FMath::Lerp(Minimo,1.f,FMath::Sqrt(FMath::Clamp(LuzEn(P)/14.f,0.f,1.f)));
			C=Nivel ? FMath::FInterpTo(*Nivel,Meta,Dt,11.f) : Meta;
			Claridades.Add(K,C);
		}
		else Claridades.Remove(K);
		TInlineComponentArray<UMeshComponent*> Mallas(P);
		for(auto* Malla:Mallas) for(int32 I=0;I<Malla->GetNumMaterials();++I)
		{
			auto* Mat=Malla->GetMaterial(I);
			float Pintado=1.f;
			// Los que si reciben la luz del escenario ya se oscurecen solos. Llamas y rayos son luz: siguen encendidos.
			if(!Mat || !Mat->GetShadingModels().IsUnlit()) continue;
			// La niebla de Vado no tiene claridad: se baja su luz final, con el mismo exponente que lleva la pintura.
			const bool Niebla=Mat->GetBaseMaterial()->GetFName()==NieblaVado;
			const FName Parametro=Niebla ? Curva : Claridad;
			if(!Mat->GetScalarParameterValue(Parametro,Pintado)) continue;
			auto* Vivo=Cast<UMaterialInstanceDynamic>(Mat);
			if(!Vivo) Vivo=Malla->CreateDynamicMaterialInstance(I,Mat);
			if(!Vivo) continue;
			if(Vivo->Parent) Vivo->Parent->GetScalarParameterValue(Parametro,Pintado);
			Vivo->SetScalarParameterValue(Parametro,Pintado*(Niebla ? FMath::Pow(C,.79f) : C));
		}
	}
}
#if !UE_BUILD_SHIPPING
FString APlanetaSaldo::ClaridadQA(const APawn* P,float& Min,float& Max)
{
	// Claridad puesta frente a la pintada, en todas las piezas, y que brilla sin tenerla.
	Min=1e6f; Max=-1.f; int32 N=0; TSet<FString> Sueltos;
	TInlineComponentArray<UMeshComponent*> Mallas(P);
	for(auto* C:Mallas) if(C->IsVisible()) for(int32 I=0;I<C->GetNumMaterials();++I)
	{
		auto* Mat=C->GetMaterial(I); float V=0.f,Pintado=1.f;
		if(!Mat || !Mat->GetShadingModels().IsUnlit()) continue;
		if(!Mat->GetScalarParameterValue(FName(TEXT("Claridad")),V)) { Sueltos.Add(Mat->GetBaseMaterial()->GetName()); continue; }
		if(const auto* Vivo=Cast<UMaterialInstanceDynamic>(Mat)) Vivo->Parent->GetScalarParameterValue(FName(TEXT("Claridad")),Pintado); else Pintado=V;
		V/=FMath::Max(.001f,Pintado); Min=FMath::Min(Min,V); Max=FMath::Max(Max,V); ++N;
	}
	return FString::Printf(TEXT("piezas=%d min=%.2f max=%.2f sin_claridad=%s"),N,Min,Max,*FString::Join(Sueltos,TEXT(",")));
}
FVector APlanetaSaldo::ParpadeoQA() const
{
	for(int32 I=0;I<Lamparas.Num();++I) if(PlanoSaldo::Luces[I].Estado==2 && PlanoSaldo::Luces[I].Clase==0) return FVector(PlanoSaldo::Luces[I].X,PlanoSaldo::Luces[I].Y,0);
	return FVector::ZeroVector;
}
#endif
void APlanetaSaldo::LlevarLinternas()
{
	const auto* E=Estado();
	for(UKitFilo* K:UKitFilo::Kits())
	{
		auto* P=K ? Cast<APawn>(K->GetOwner()) : nullptr;
		if(!P || !P->GetRootComponent()) continue;
		USpotLightComponent* Haz=nullptr;
		TInlineComponentArray<USpotLightComponent*> Focos(P);
		for(auto* F:Focos) if(F->ComponentHasTag(MarcaHazSaldo)) { Haz=F; break; }
		const bool Tiene=E && Contiene(P->GetActorLocation()) && (E->Linternas&(1<<QuienEs(P))) && !K->EstaMuerto();
		if(!Haz)
		{
			if(!Tiene) continue;
			Haz=NewObject<USpotLightComponent>(P);
			Haz->ComponentTags.Add(MarcaHazSaldo);
			Haz->SetMobility(EComponentMobility::Movable);
			Haz->SetupAttachment(P->GetRootComponent());
			Haz->SetUsingAbsoluteRotation(true);
			Haz->SetIntensityUnits(ELightUnits::Candelas);
			Haz->SetLightColor(FLinearColor(1.f,.9f,.74f));
			Haz->SetAttenuationRadius(3200.f);
			Haz->SetOuterConeAngle(38.f);
			Haz->SetInnerConeAngle(11.f);
			Haz->SetSourceRadius(4.f);
			Haz->SetCastShadows(true);
			Haz->RegisterComponent();
		}
		// Rebote de la linterna: lo que se acerca por detras o de lado se reconoce y no queda en silueta.
		UPointLightComponent* Rebote=nullptr;
		TInlineComponentArray<UPointLightComponent*> Puntos(P);
		for(auto* F:Puntos) if(F!=Haz && F->ComponentHasTag(MarcaHazSaldo)) { Rebote=F; break; }
		if(!Rebote && Tiene)
		{
			Rebote=NewObject<UPointLightComponent>(P);
			Rebote->ComponentTags.Add(MarcaHazSaldo);
			Rebote->SetMobility(EComponentMobility::Movable);
			Rebote->SetupAttachment(P->GetRootComponent());
			Rebote->SetUsingAbsoluteRotation(true);
			Rebote->SetIntensityUnits(ELightUnits::Candelas);
			Rebote->SetLightColor(FLinearColor(1.f,.88f,.72f));
			Rebote->SetAttenuationRadius(720.f);
			Rebote->SetSourceRadius(30.f);
			Rebote->SetCastShadows(false);
			Rebote->SetSpecularScale(.2f);
			Rebote->RegisterComponent();
		}
		if(Haz->GetVisibleFlag()!=Tiene) Haz->SetVisibility(Tiene);
		if(Rebote && Rebote->GetVisibleFlag()!=Tiene) Rebote->SetVisibility(Tiene);
		if(!Tiene) continue;
		Rebote->SetIntensity(ReboteSaldo.GetValueOnGameThread()*LinternaSaldo.GetValueOnGameThread());
		Rebote->SetWorldLocation(P->GetActorLocation()+FRotator(0,P->GetBaseAimRotation().Yaw,0).RotateVector(FVector(-190,60,150)));
		// Sale del hombro, por delante del cuerpo, y sigue a la mirada con un poco de retraso.
		const FRotator Mira=P->GetBaseAimRotation();
		const FRotator Gira(FMath::Clamp(FRotator::NormalizeAxis(Mira.Pitch)*.85f-1.f,-55.f,50.f),Mira.Yaw,0);
		Haz->SetWorldLocation(P->GetActorLocation()+FRotator(0,Mira.Yaw,0).RotateVector(FVector(44,20,52)));
		Haz->SetWorldRotation(FMath::RInterpTo(Haz->GetComponentRotation(),Gira,GetWorld()->GetDeltaSeconds(),15.f));
		// A un palmo la luz crece con el cuadrado y quemaria en blanco lo que se pega: baja segun lo que tenga delante.
		const FVector Boca=Haz->GetComponentLocation();
		FCollisionObjectQueryParams Que(ECC_WorldStatic);
		Que.AddObjectTypesToQuery(ECC_WorldDynamic);
		Que.AddObjectTypesToQuery(ECC_Pawn);
		FCollisionQueryParams Sin(SCENE_QUERY_STAT(HazSaldo),false,P);
		FHitResult Choca;
		float Freno=1.f;
		if(GetWorld()->SweepSingleByObjectType(Choca,Boca,Boca+Haz->GetForwardVector()*420.f,FQuat::Identity,Que,FCollisionShape::MakeSphere(22.f),Sin))
			Freno=FMath::Clamp(FMath::Square(Choca.Distance/420.f),.1f,1.f);
		Haz->SetIntensity(FMath::FInterpTo(Haz->Intensity,800.f*Freno*LinternaSaldo.GetValueOnGameThread(),GetWorld()->GetDeltaSeconds(),9.f));
	}
}

void APlanetaSaldo::Mostrar(float Dt)
{
	const APlayerController* PC=GetWorld()->GetFirstPlayerController();
	const FVector Ojo=PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	Ambientar(PC && PC->PlayerCameraManager && Contiene(Ojo));
	LlevarLinternas();
	SombrearPersonajes(Dt);
	if(!bDentro) return;
	const auto* E=Estado();
	Revisar-=Dt;
	const FVector P=L(Ojo);
	if(Revisar<=0.f)
	{
		Revisar=.4f;
		QuitarCielo(true);
		PonerIdioma();
		Ambiente->Settings.AutoExposureMinBrightness=Ambiente->Settings.AutoExposureMaxBrightness=ExposicionSaldo.GetValueOnGameThread();
		// Solo alumbra lo que esta cerca, y solo lo mas cercano proyecta sombra.
		TaparLoAjeno(true);
		const bool Sombras=SombrasSaldo.GetValueOnGameThread()!=0;
		for(int32 I=0;I<Lamparas.Num();++I)
		{
			const auto& Z=PlanoSaldo::Luces[I];
			const double D=FVector::Dist(P,FVector(Z.X,Z.Y,Z.Z));
			const bool Ver=Z.Estado!=0 && D<6200.;
			if(Lamparas[I]->GetVisibleFlag()!=Ver) Lamparas[I]->SetVisibility(Ver);
			const bool Sombra=Sombras && Ver && D<2700.;
			if(Lamparas[I]->CastShadows!=Sombra) Lamparas[I]->SetCastShadows(Sombra);
		}
	}
	const float Fuerza=LuzSaldo.GetValueOnGameThread();
	for(int32 I=0;I<Lamparas.Num();++I)
	{
		if(!Lamparas[I]->GetVisibleFlag()) continue;
		const auto& Z=PlanoSaldo::Luces[I];
		const float Base=(Z.Clase==0 ? 260.f : Z.Clase==1 ? 620.f : 1500.f)*(Z.Zona==4 ? 1.25f : 1.f)*Fuerza;
		Lamparas[I]->SetIntensity(Base*(Z.Estado==2 ? Falla(FVector(Z.X,Z.Y,0),Tiempo) : .94f+.06f*FMath::Sin(Tiempo*31.f+I)));
	}
	if(!LuzVecina)
	{
		// Un resto de luz alrededor de la camara: lo justo para no chocar a ciegas.
		LuzVecina=Punto(FVector::ZeroVector,FLinearColor(.4f,.58f,.9f),0.f,520.f);
		LuzVecina->SetSpecularScale(0.f);
	}
	if(const APawn* Yo=PC->GetPawn()) { LuzVecina->SetWorldLocation(Yo->GetActorLocation()+FVector(0,0,70)); LuzVecina->SetIntensity(1.6f); }

	if(!E) return;
	for(int32 I=0;I<Linternas.Num();++I)
	{
		const bool Ver=!(E->Recogidas&(1<<I));
		if(Linternas[I]->GetVisibleFlag()!=Ver) Linternas[I]->SetVisibility(Ver);
	}
	for(int32 I=0;I<2;++I)
	{
		const bool Ver=!(E->Tarjetas&(1<<I));
		if(Tarjeta[I]->GetVisibleFlag()!=Ver) Tarjeta[I]->SetVisibility(Ver);
	}
	if(Televisor->GetVisibleFlag()!=E->bEstrella) Televisor->SetVisibility(E->bEstrella);
	const bool Alarmado=E->bEstrella && E->Etiqueta<100;
	if(Etiqueta->GetVisibleFlag()!=Alarmado) Etiqueta->SetVisibility(Alarmado);

	// Avisos: la campana de la oferta suena para todos y su tienda late.
	if(FaseVista!=E->Fase)
	{
		if(E->Fase==1) AudioJE::Interfaz(this,TEXT("Saldo_Campana"));
		if(E->Fase==2 && E->Oferta>=0) AudioJE::Lejano(this,TEXT("Saldo_Estampida"),M(AVec(PlanoSaldo::Locales[E->Oferta].Puerta)),1.f);
		FaseVista=E->Fase;
	}
	if(E->Fase && E->Oferta>=0 && E->Oferta<NumLocalesSaldo)
	{
		const auto& Z=PlanoSaldo::Locales[E->Oferta];
		LuzOferta->SetRelativeLocation(AVec(Z.Puerta)+FVector(0,0,300));
		LuzOferta->SetIntensity(E->Fase==1 ? (FMath::Fmod(Tiempo*2.4f,1.f)<.5f ? 420.f : 0.f) : 330.f+90.f*FMath::Sin(Tiempo*9.f));
	}
	else LuzOferta->SetIntensity(0.f);
	if(E->Alarma)
	{
		LuzAlarma->SetIntensity(700.f*FMath::Square(FMath::Max(0.f,FMath::Sin(Tiempo*8.f))));
		if(Tiempo>=ProximaAlarma) { ProximaAlarma=Tiempo+1.6f; AudioJE::Lejano(this,TEXT("Saldo_Alarma"),M(PlanoSaldo::Estrella),.9f); }
	}
	else LuzAlarma->SetIntensity(0.f);

	// La puerta del almacen sube como una persiana.
	AperturaPuerta=FMath::FInterpConstantTo(AperturaPuerta,E->bPuerta ? 1.f : 0.f,Dt,.55f);
	Puerta->SetRelativeLocation(PlanoSaldo::Puerta+FVector(0,0,345*AperturaPuerta));
	if(bPuertaVista!=E->bPuerta) { bPuertaVista=E->bPuerta; if(bPuertaVista) AudioJE::Mundo(this,TEXT("Cabina_Puerta"),M(PlanoSaldo::Puerta),.9f); }

	const bool Cierra=E->Cierre>0;
	if(Cortinas->GetVisibleFlag()!=Cierra) Cortinas->SetVisibility(Cierra);
	if(Cierra)
	{
		static float Radio=0.f;
		const float Meta=FMath::Lerp(PlanoSaldo::RadioArena,900.f,E->Cierre/100.f);
		Radio=FMath::Abs(Radio-Meta)>200.f ? Meta : FMath::FInterpTo(Radio,Meta,Dt,4.f);
		const int32 N=Cortinas->GetInstanceCount();
		TArray<FTransform> Sitio;
		Sitio.Reserve(N);
		for(int32 I=0;I<N;++I)
		{
			const FRotator R(0,I*360.f/N,0);
			Sitio.Emplace(R,PlanoSaldo::Arena+R.RotateVector(FVector(Radio,0,0)),FVector(1,2*PI*Radio/N/100.f,1));
		}
		Cortinas->BatchUpdateInstancesTransforms(0,Sitio,false,true,true);
	}
}

// ---------------------------------------------------------------- Usar

bool APlanetaSaldo::Usar(APawn* P,bool bPulsa,FString& Ayuda,TWeakObjectPtr<AMuestraVendible>& Mano,int32 Quien,int32& Dinero)
{
	using namespace PlanoSaldo;
	auto* E=Estado();
	if(!P || !E || !Contiene(P->GetActorLocation())) return false;
	if(bPulsa && GetNetMode()==NM_Client) bPulsa=false;
	const bool EN=IdiomaJE::Ingles();
	const FVector Pie=L(P->GetActorLocation()-FVector(0,0,P->GetSimpleCollisionHalfHeight()));
	const uint8 Bit=uint8(1<<Quien);
	auto Suena=[&](const TCHAR* Que){ AudioJE::Mundo(this,Que,P->GetActorLocation(),.65f); };
	auto Llevar=[&](const FVector& Destino,float Giro)
	{
		if(!P->TeleportTo(M(Destino+FVector(0,Quien ? 90 : 0,P->GetSimpleCollisionHalfHeight()+6)),FRotator(0,Giro,0))) return;
		if(P->GetMovementComponent()) P->GetMovementComponent()->StopMovementImmediately();
		if(auto* PC=Cast<APlayerController>(P->GetController())) PC->ClientSetRotation(FRotator(-6,Giro,0));
		Suena(TEXT("Cabina_Instalar"));
	};

	// Montacargas: se puede usar con las manos ocupadas.
	if(JuntoSaldo(Pie,Salida,300))
	{
		Ayuda=E->bJefeVencido ? TEXT("[E] Subir al estacionamiento") : TEXT("Montacargas · Sin energía hasta vencer al Gerente");
		if(bPulsa && E->bJefeVencido) Llevar(PlanoSaldo::Montacargas+FVector(-160,0,0),180);
		return true;
	}
	if(JuntoSaldo(Pie,PlanoSaldo::Montacargas,230))
	{
		Ayuda=E->bJefeVencido ? TEXT("[E] Bajar al almacén") : TEXT("Montacargas · Baja al almacén. Sin energía");
		if(bPulsa && E->bJefeVencido) Llevar(Salida+FVector(-330,0,0),180);
		return true;
	}
	if(!E->bPuerta && JuntoSaldo(Pie,PlanoSaldo::Puerta,270))
	{
		const int32 Tengo=FMath::CountBits(E->Tarjetas&3);
		Ayuda=Tengo==2 ? FString(TEXT("[E] Abrir el almacén del Gerente")) : JE_FORMATO("Solo personal · Mitades de la tarjeta %d/2","Staff only · Card halves %d/2",Tengo);
		if(bPulsa && Tengo==2)
		{
			E->bPuerta=true;
			E->ForceNetUpdate();
			if(!Gerente.IsValid()) Gerente=Crear(AClienteSaldo::Gerente,PlanoSaldo::Jefe,180);
			UE_LOG(LogTemp,Display,TEXT("SALDO_PUERTA abierta"));
		}
		return true;
	}

	// Cocina abierta: gasta lo que llevas.
	if(JuntoSaldo(Pie,PlanoSaldo::Cocina,250))
	{
		if(E->Coccion) { Ayuda=JE_FORMATO("Cocinando · %d s","Cooking · %d s",int32(E->Coccion)); return true; }
		const auto* B=Mano.IsValid() ? SaldoJE::Buscar(Mano->Nombre) : nullptr;
		const int32 Cual=B ? int32(B-SaldoJE::Tabla) : INDEX_NONE;
		if(Cual==SaldoJE::Espora || Cual==SaldoJE::Lata || Cual==SaldoJE::Queso)
		{
			Ayuda=JE_FORMATO("[E] Echar a la olla: %s","[E] Add to the pot: %s",*IdiomaJE::Tr(B->Nombre));
			if(!bPulsa) return true;
			Mano->Destroy();
			Mano.Reset();
			Suena(TEXT("Objetos_Colocar"));
			if(Cual==SaldoJE::Espora) ++E->Esporas;
			if(Cual==SaldoJE::Lata) ++E->Latas;
			if(Cual==SaldoJE::Queso) PlatoEnOlla=SaldoJE::Fondue;
			else if(E->Esporas+E->Latas>=2)
			{
				PlatoEnOlla=E->Latas ? SaldoJE::Combo : SaldoJE::Sopa;
				E->Esporas=E->Latas=0;
			}
			if(PlatoEnOlla) { FinCoccion=Tiempo+SegundosCoccion; E->Coccion=uint8(SegundosCoccion); }
			E->ForceNetUpdate();
			return true;
		}
		if(!Mano.IsValid() && !BotinSuelto(P->GetActorLocation(),190))
		{
			Ayuda=E->Esporas+E->Latas>0 ? (EN?TEXT("Pot · One more ingredient"):TEXT("Olla · Falta un ingrediente")) :
				(EN?TEXT("Pot · 2 spores: soup | spore + tin: combo | cheese: fondue"):TEXT("Olla · 2 esporas: sopa | espora y lata: combo | queso: fondue"));
			return false; // solo informa: deja recoger lo que haya al lado
		}
	}
	if(Mano.IsValid()) return false;

	if(E->bEstrella && E->Etiqueta<100 && JuntoSaldo(Pie,PlanoSaldo::Etiqueta,230))
	{
		Ayuda=bQuitandoEtiqueta || E->Etiqueta>0 ? JE_FORMATO("Quitando la alarma · %d %% · No te alejes","Removing alarm tag · %d %% · Stay close",int32(E->Etiqueta)) : FString(TEXT("[E] Quitar la alarma del televisor"));
		if(bPulsa && !bQuitandoEtiqueta) { bQuitandoEtiqueta=true; AvanceEtiqueta=.1f; Suena(TEXT("Saldo_Caja")); }
		return true;
	}
	if(E->bEstrella && JuntoSaldo(Pie,PlanoSaldo::Estrella,215))
	{
		Ayuda=E->Etiqueta>=100 ? JE_FORMATO("[E] Llevar el televisor · %d cr","[E] Take the TV · %d cr",SaldoJE::Tabla[SaldoJE::Televisor].Precio) :
			FString(TEXT("[E] Llevar el televisor · Tiene alarma"));
		if(bPulsa)
		{
			E->bEstrella=false;
			if(E->Etiqueta<100) { FinAlarma=Tiempo+25.f; E->Alarma=25; }
			if(auto* Obj=SoltarBotin(SaldoJE::Televisor,P->GetActorLocation(),false)) { Obj->Recoger(P); Mano=Obj; }
			E->ForceNetUpdate();
			UE_LOG(LogTemp,Display,TEXT("SALDO_TELEVISOR alarma=%d"),E->Alarma>0);
		}
		return true;
	}
	if(!(E->Linternas&Bit))
	{
		for(int32 I=0;I<int32(UE_ARRAY_COUNT(PlanoSaldo::Linternas));++I)
		{
			if((E->Recogidas&(1<<I)) || !JuntoSaldo(Pie,AVec(PlanoSaldo::Linternas[I]),165)) continue;
			Ayuda=TEXT("[E] Tomar la linterna");
			if(bPulsa) { E->Recogidas|=uint8(1<<I); E->Linternas|=Bit; E->ForceNetUpdate(); Suena(TEXT("Saldo_Linterna")); }
			return true;
		}
		if(JuntoSaldo(Pie,FVector(Maquina.X,Maquina.Y,0),230))
		{
			Ayuda=Dinero>=PrecioLinternaSaldo ? JE_FORMATO("[E] Comprar una linterna · %d cr","[E] Buy a flashlight · %d cr",PrecioLinternaSaldo) :
				JE_FORMATO("Linterna · %d cr. No te alcanza","Flashlight · %d cr. Not enough credits",PrecioLinternaSaldo);
			if(bPulsa && Dinero>=PrecioLinternaSaldo) { Dinero-=PrecioLinternaSaldo; E->Linternas|=Bit; E->ForceNetUpdate(); Suena(TEXT("Saldo_Linterna")); }
			return true;
		}
	}
	for(int32 I=0;I<2;++I)
		if(const FVector& T=I ? TarjetaB : TarjetaA; !(E->Tarjetas&(1<<I)) && JuntoSaldo(Pie,FVector(T.X,T.Y,0),200))
		{
			Ayuda=TEXT("[E] Tomar media tarjeta del Gerente");
			if(bPulsa) { E->Tarjetas|=uint8(1<<I); E->ForceNetUpdate(); Suena(TEXT("Objetos_Llave")); }
			return true;
		}
	if(JuntoSaldo(Pie,FVector(Informacion.X,Informacion.Y,0),260))
	{
		if(!E->Falsas) Ayuda=TEXT("Megafonía · Sin más anuncios");
		else if(E->Fase) Ayuda=TEXT("Megafonía · Ya hay una oferta en marcha");
		else
		{
			Ayuda=JE_FORMATO("[E] Anunciar una oferta falsa lejos de aquí · Quedan %d","[E] Announce a fake sale far from here · %d left",int32(E->Falsas));
			if(bPulsa)
			{
				--E->Falsas;
				int32 Lejos=0;
				double D=0;
				for(int32 I=0;I<NumLocalesSaldo;++I) if(const double N=FVector::Dist2D(Pie,AVec(Locales[I].Dentro))+FMath::FRandRange(0.f,2600.f); N>D) { D=N; Lejos=I; }
				AnunciarOferta(Lejos);
			}
		}
		return true;
	}
	for(int32 I=0;I<int32(UE_ARRAY_COUNT(Registros)) && I<16;++I)
	{
		if((E->Cajas&(1<<I)) || !JuntoSaldo(Pie,FVector(Registros[I].X,Registros[I].Y,0),165)) continue;
		Ayuda=TEXT("[E] Vaciar la caja registradora");
		if(bPulsa)
		{
			E->Cajas|=uint16(1<<I);
			Dinero+=FMath::RandRange(4,9);   // PROVISIONAL
			Suena(TEXT("Saldo_Caja"));
			// La campanilla de la caja se oye en la tienda de al lado.
			for(auto& C:Clientes) if(C.IsValid() && C->EstaVivo() && C->GetDistanceTo(P)<1300 && C->Variante()!=AClienteSaldo::Maniqui) C->Atraer(P->GetActorLocation(),7.f);
			E->ForceNetUpdate();
		}
		return true;
	}
	return false;
}

FString APlanetaSaldo::AvisoHud() const
{
	const auto* E=Estado();
	if(!E) return FString();
	if(E->Alarma) return JE_FORMATO("¡ALARMA! La horda va a CHISPA FINAL · %d s","ALARM! The horde heads to LAST SPARK · %d s",int32(E->Alarma));
	if(E->Fase==1) return JE_FORMATO("OFERTA EN %s · Empieza en %d s","SALE AT %s · Starts in %d s",*NombreTiendaSaldo(E->Oferta),int32(E->Resta));
	if(E->Fase==2) return JE_FORMATO("¡OFERTA EN %s! La horda corre hacia allá · %d s","SALE AT %s! The horde is running there · %d s",*NombreTiendaSaldo(E->Oferta),int32(E->Resta));
	return FString();
}

void APlanetaSaldo::Misiones(TArray<TPair<FString,bool>>& Filas) const
{
	const auto* E=Estado();
	if(!E) return;
	const bool EN=IdiomaJE::Ingles();
	const APawn* Yo=UGameplayStatics::GetPlayerPawn(this,0);
	if(const FString A=AvisoHud(); !A.IsEmpty()) Filas.Emplace(A,false);
	Filas.Emplace(EN?TEXT("Find a flashlight, or buy one from the entrance machine"):TEXT("Busca una linterna o cómprala en la máquina de la entrada"),(E->Linternas&(1<<QuienEs(Yo)))!=0);
	Filas.Emplace(JE_FORMATO("Mitades de la tarjeta %d/2 · Una en cada extremo","Card halves %d/2 · One at each end",FMath::CountBits(E->Tarjetas&3)),(E->Tarjetas&3)==3);
	Filas.Emplace(EN?TEXT("Take the display TV from LAST SPARK"):TEXT("Llévate el televisor de CHISPA FINAL"),!E->bEstrella);
	Filas.Emplace(EN?TEXT("Fire the Manager in the warehouse"):TEXT("Despide al Gerente en el almacén"),E->bJefeVencido);
}

#if !UE_BUILD_SHIPPING
void APlanetaSaldo::ForzarQA(int32 Que)
{
	auto* E=Estado();
	if(!E) return;
	if(Que==0) E->Linternas=3;
	if(Que==1) E->Tarjetas=3;
	if(Que>=10 && Que<10+NumLocalesSaldo) AnunciarOferta(Que-10);
	if(Que==2) FinFase=Tiempo;
	if(Que==3) FinFase=Tiempo+900.f;
	if(Que==4) E->Linternas=0;
	E->ForceNetUpdate();
}
int32 APlanetaSaldo::Vivos() const { int32 N=0; for(auto& C:Clientes) if(C.IsValid() && C->EstaVivo()) ++N; return N; }
void APlanetaSaldo::AuditarQA() const
{
	// Que cada punto del plano tenga suelo y sitio para un cuerpo.
	int32 Mal=0,Vistos=0;
	auto Mirar=[&](const TCHAR* Que,const FVector& P,float R,float Alto)
	{
		++Vistos;
		FHitResult H;
		const FVector W=M(P);
		const bool Suelo=GetWorld()->LineTraceSingleByChannel(H,W+FVector(0,0,120),W-FVector(0,0,90),ECC_Visibility);
		const bool Choca=GetWorld()->OverlapAnyTestByObjectType(W+FVector(0,0,Alto+8),FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeCapsule(R,Alto));
		if(!Suelo || Choca) { ++Mal; UE_LOG(LogTemp,Warning,TEXT("SALDO_AUDITA %s mal en %s suelo=%d choca=%d"),Que,*P.ToCompactString(),Suelo,Choca); }
	};
	for(const auto& N:PlanoSaldo::Nodos) Mirar(TEXT("nodo"),AVec(N),42,96);
	for(const auto& N:PlanoSaldo::Puestos) Mirar(TEXT("puesto"),FVector(N.X,N.Y,N.Z),36,90);
	for(const auto& N:PlanoSaldo::Maniquies) Mirar(TEXT("maniqui"),FVector(N.X,N.Y,0),28,90);
	int32 Sueltos=0;
	for(int32 A=0;A<NumNodosSaldo;++A) if(SiguienteNodo(A,0)==INDEX_NONE) ++Sueltos;
	UE_LOG(LogTemp,Display,TEXT("SALDO_AUDITA_FIN vistos=%d mal=%d nodos_sueltos=%d"),Vistos,Mal,Sueltos);
}
#endif
