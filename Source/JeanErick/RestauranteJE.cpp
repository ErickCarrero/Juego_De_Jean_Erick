#include "RestauranteJE.h"
#include "AudioJE.h"
#include "ClienteNave.h"
#include "Distrito.h"
#include "EspacioJE.h"
#include "Forja.h"
#include "IdiomaJE.h"
#include "MenuCocina.h"
#include "NaveBase.h"
#include "NaveExterior.h"
#include "NaveTiendaBlockout.h"
#include "PlanetaMinas.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

const FVector ARestauranteJE::Muelle(-4900, -1860, 0);
const FVector ARestauranteJE::PieDeRampa(-3190, -1860, 0);
const FVector ARestauranteJE::Aparcado(-4875, 1640, 0);

namespace
{
	TAutoConsoleVariable<int32> CVarNivelLocal(TEXT("je.NivelLocal"), 0, TEXT("Aspecto del restaurante al empezar: 0 oxidado, 1 cuidado (PROVISIONAL)"));
	TAutoConsoleVariable<int32> CVarNivelNave(TEXT("je.NivelNave"), 0, TEXT("Aspecto de la nave al empezar: 0 reparto oxidado, 1 Alisio (PROVISIONAL)"));

	int32 CompradoLocal = 0, CompradoNave = 0;
	constexpr float Carril = -3200.f;
	constexpr float XLlegada = 62000.f;   // los autos aparecen y desaparecen como un punto a 600 m
	constexpr float XMenu = 1560.f;
	constexpr float XVentana = 585.f;
	constexpr float Paciencia = 90.f;

	int32 Nivel(const TCHAR* Opcion, const TAutoConsoleVariable<int32>& Var)
	{
		int32 N = Var.GetValueOnGameThread();
		FParse::Value(FCommandLine::Get(), Opcion, N);
		return FMath::Clamp(N, 0, 1);
	}

	UStaticMesh* Malla(const TCHAR* Nombre)
	{
		return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Restaurante/Mallas/SM_L_%s.SM_L_%s"), Nombre, Nombre));
	}
}

int32 ARestauranteJE::NivelLocal() { return FMath::Max(CompradoLocal, Nivel(TEXT("NivelLocal="), CVarNivelLocal)); }
int32 ARestauranteJE::NivelNave() { return FMath::Max(CompradoNave, Nivel(TEXT("NivelNave="), CVarNivelNave)); }

void ARestauranteJE::Limpiar(UMeshComponent* Pieza)
{
	if (!Pieza) return;
	for (int32 I = 0; I < Pieza->GetNumMaterials(); ++I)
	{
		UMaterialInterface* M = Pieza->GetMaterial(I);
		if (!M || !M->GetBaseMaterial() || !M->GetBaseMaterial()->GetPathName().StartsWith(TEXT("/Game/Restaurante/"))) continue;
		if (auto* D = Pieza->CreateDynamicMaterialInstance(I))
		{
			// Mismo modelo, pintura nueva: sin óxido, casi limpio y con el neón fijo.
			D->SetScalarParameterValue(TEXT("Oxido"), 0.f);
			D->SetScalarParameterValue(TEXT("Suciedad"), .12f);
			D->SetScalarParameterValue(TEXT("Parpadeo"), 0.f);
		}
	}
}

bool ARestauranteJE::PonerLetras(UStaticMeshComponent* Letras, const TCHAR* Pieza)
{
	UStaticMesh* M = Malla(*(FString(Pieza) + (IdiomaJE::Ingles() ? TEXT("EN") : TEXT("ES"))));
	if (!Letras || !M) return false;
	// Las ranuras no coinciden entre idiomas: primero fuera la pintura anterior.
	Letras->EmptyOverrideMaterials();
	Letras->SetStaticMesh(M);
	return true;
}

void ARestauranteJE::AplicarMejoras(ANaveTiendaBlockout* Tienda, bool bLocal, bool bNave)
{
	const int32 AntesLocal = NivelLocal(), AntesNave = NivelNave();
	CompradoLocal = FMath::Max(CompradoLocal, int32(bLocal));
	CompradoNave = FMath::Max(CompradoNave, int32(bNave));
	if (!Tienda || (AntesLocal == NivelLocal() && AntesNave == NivelNave())) return;
	auto Repintar = [](AActor* Lugar)
	{
		if (!Lugar) return;
		TInlineComponentArray<UStaticMeshComponent*> Piezas(Lugar);
		for (auto* C : Piezas)
		{
			if (C->GetOverlayMaterial()) C->SetOverlayMaterial(nullptr);
			Limpiar(C);
		}
	};
	if (AntesLocal != NivelLocal())
	{
		Repintar(Tienda);
		for (TActorIterator<ARestauranteJE> It(Tienda->GetWorld()); It; ++It)
		{
			Repintar(*It);
			if (It->LuzLetrero.IsValid()) It->LuzLetrero->SetIntensity(95.f);
		}
	}
	if (AntesNave != NivelNave())
	{
		Repintar(Tienda->Base.Get());
		for (TActorIterator<ANaveExterior> It(Tienda->GetWorld()); It; ++It) It->Vestir();
	}
	UE_LOG(LogTemp, Display, TEXT("ASPECTO local=%d nave=%d"), NivelLocal(), NivelNave());
}

ARestauranteJE::ARestauranteJE()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Raiz")));
	GetRootComponent()->SetMobility(EComponentMobility::Movable);
}

ARestauranteJE* ARestauranteJE::Crear(ANaveTiendaBlockout* Tienda)
{
	// Cada partida empieza sin compras; luego se aplican las guardadas.
	CompradoLocal = CompradoNave = 0;
	if (!Tienda || FParse::Param(FCommandLine::Get(), TEXT("TiendaSinPlataforma"))) return nullptr;
	for (const TCHAR* N : { TEXT("Edificio"), TEXT("Letrero"), TEXT("Autoservicio"), TEXT("Cubierta"), TEXT("Bajos"), TEXT("Baranda") })
		if (!Malla(N)) return nullptr;
	FActorSpawnParameters P;
	P.Owner = Tienda;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto* R = Tienda->GetWorld()->SpawnActor<ARestauranteJE>(StaticClass(), Tienda->GetActorTransform(), P);
	if (R) R->Armar(Tienda);
	return R;
}

TArray<FVector> ARestauranteJE::CaminoCliente()
{
	// Rodea la terraza por el paso de peatones.
	return { Aparcado, FVector(-4270, 640, 0), FVector(-3850, 60, 0), FVector(-2700, 0, 0) };
}

UStaticMeshComponent* ARestauranteJE::Poner(const TCHAR* Nombre, const FVector& Donde, float Giro, bool bSombra)
{
	UStaticMesh* M = Malla(Nombre);
	if (!M) return nullptr;
	auto* C = NewObject<UStaticMeshComponent>(this);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(GetRootComponent());
	C->SetStaticMesh(M);
	C->SetRelativeLocationAndRotation(Donde, FRotator(0, Giro, 0));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetGenerateOverlapEvents(false);
	C->SetCanEverAffectNavigation(false);
	C->SetCastShadow(bSombra);
	if (NivelLocal() > 0) Limpiar(C);
	C->RegisterComponent();
	return C;
}

UPointLightComponent* ARestauranteJE::Luz(const FVector& Donde, const FLinearColor& Color, float Potencia, float Radio)
{
	auto* L = NewObject<UPointLightComponent>(this);
	L->SetupAttachment(GetRootComponent());
	L->SetRelativeLocation(Donde);
	L->SetIntensityUnits(ELightUnits::Candelas);
	L->SetIntensity(Potencia);
	L->SetLightColor(Color);
	L->SetAttenuationRadius(Radio);
	L->SetSourceRadius(30);
	L->SetCastShadows(false);
	L->MaxDrawDistance = 9000;
	L->MaxDistanceFadeRange = 1500;
	L->RegisterComponent();
	return L;
}

void ARestauranteJE::Envejecer(AActor* Lugar, float Oxido, float Suciedad)
{
	auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Restaurante/Materiales/M_L_CapaOxido.M_L_CapaOxido"));
	if (!Lugar || !Base || FParse::Param(FCommandLine::Get(), TEXT("SinCapaOxido"))) return;
	auto* Capa = UMaterialInstanceDynamic::Create(Base, Lugar);
	Capa->SetScalarParameterValue(TEXT("Oxido"), Oxido);
	Capa->SetScalarParameterValue(TEXT("Suciedad"), Suciedad);
	int32 Total = 0;
	TInlineComponentArray<UStaticMeshComponent*> Piezas(Lugar);
	for (auto* C : Piezas)
	{
		const UStaticMesh* M = C->GetStaticMesh();
		if (!M || !M->GetPathName().StartsWith(TEXT("/Game/Distrito/"))) continue;
		const FString N = M->GetName();
		bool Fuera = false;
		for (const TCHAR* X : { TEXT("Firmamento"), TEXT("Deriva"), TEXT("Aurea"), TEXT("Viaducto"), TEXT("Remolque"), TEXT("Sonda"), TEXT("Cielo"), TEXT("Jardin"), TEXT("Holo"), TEXT("Vidrio") })
			Fuera |= N.Contains(X);
		if (Fuera) continue;
		C->SetOverlayMaterial(Capa);
		++Total;
	}
	UE_LOG(LogTemp, Display, TEXT("CAPA_OXIDO %s piezas=%d"), *Lugar->GetName(), Total);
}

void ARestauranteJE::Armar(ANaveTiendaBlockout* Tienda)
{
	Local = Tienda;
	const bool Dibuja = GetNetMode() != NM_DedicatedServer;

	// El mapa de la plantilla trae piso, rampas y cubos de prueba: aquí afuera solo hay espacio.
	const FBox Zona = FBox(FVector(-16000, -14000, -3000), FVector(14000, 9000, 6000)).TransformBy(GetActorTransform());
	int32 Quitados = 0;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (!It->IsNetStartupActor() || It->IsA<APawn>() || *It == Tienda) continue;
		TInlineComponentArray<UStaticMeshComponent*> Piezas(*It);
		for (auto* C : Piezas)
		{
			if (!C->GetStaticMesh() || !Zona.Intersect(C->Bounds.GetBox())) continue;
			C->SetVisibility(false);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			++Quitados;
		}
	}

	Poner(TEXT("Edificio"), FVector::ZeroVector);
	Poner(TEXT("Letrero"), FVector::ZeroVector);
	Poner(TEXT("Autoservicio"), FVector::ZeroVector);
	Poner(TEXT("Cubierta"), FVector::ZeroVector, 0, false);
	// Las letras van en mallas aparte, una por idioma, sobre la misma pieza.
	bRotulosEnIngles = IdiomaJE::Ingles();
	for (const TCHAR* N : { TEXT("Letrero"), TEXT("Autoservicio"), TEXT("Cubierta") })
		if (auto* C = Poner(*(FString(N) + (bRotulosEnIngles ? TEXT("EN") : TEXT("ES"))), FVector::ZeroVector, 0, false)) Rotulos.Emplace(C, N);
	Poner(TEXT("Bajos"), FVector::ZeroVector, 0, false);
	Poner(TEXT("Baranda"), FVector::ZeroVector);
	// El tótem y el cartel de abierto o cerrado. Las patas chocan; los paneles quedan por encima de todos.
	const FVector Totem(-2790, -1450, 0);
	if (Poner(TEXT("Totem"), FVector::ZeroVector))
	{
		if (auto* C = Poner(bRotulosEnIngles ? TEXT("TotemEN") : TEXT("TotemES"), FVector::ZeroVector, 0, false)) Rotulos.Emplace(C, TEXT("Totem"));
		const FVector Lado = FRotator(0, -20, 0).RotateVector(FVector(0, 150, 0));
		for (float S : { -1.f, 1.f }) Forja::Limite(this, Totem + Lado * S + FVector(0, 0, 250), FVector(90, 110, 500));
		Forja::Limite(this, Totem + FVector(0, 0, 60), FVector(90, 230, 120));
	}
	EstadoMarco = Poner(TEXT("Cerrado"), FVector::ZeroVector, 0, false);
	EstadoLetras = Poner(bRotulosEnIngles ? TEXT("CerradoEN") : TEXT("CerradoES"), FVector::ZeroVector, 0, false);
	const FVector Terraza(-3170, 1090, 0);
	Poner(TEXT("Guirnalda"), Terraza);
	Poner(TEXT("MesaPatio"), FVector(-3340, 860, 0));
	Poner(TEXT("MesaPatio"), FVector(-3010, 1230, 0), 25);
	Poner(TEXT("MesaPatio"), FVector(-3420, 1340, 0), 50);
	Poner(TEXT("Trastos"), FVector(-420, -1790, 0));
	struct FFarola { FVector P; float G; };
	for (const FFarola& F : { FFarola{ FVector(-4150, 600, 0), 180 }, FFarola{ FVector(-4150, -600, 0), 180 }, FFarola{ FVector(-2700, 2450, 0), -90 }, FFarola{ FVector(-6350, 1500, 0), 0 }, FFarola{ FVector(1900, 2450, 0), -90 } })
	{
		Poner(TEXT("Farola"), F.P, F.G);
		Luz(F.P + FRotator(0, F.G, 0).RotateVector(FVector(100, 0, 335)), FLinearColor(1, .62f, .3f), 70, 1150);
		Forja::Limite(this, F.P + FVector(0, 0, 200), FVector(34, 34, 400));
	}

	// ---------- Colisiones: piso continuo, muros y muebles ----------
	Forja::Limite(this, FVector(-1925, -525, -52), FVector(9350, 6450, 100));
	auto Muro = [this](float X0, float X1, float Y0, float Y1, float Alto = 700.f)
	{
		Forja::Limite(this, FVector((X0 + X1) * .5f, (Y0 + Y1) * .5f, Alto * .5f), FVector(X1 - X0, Y1 - Y0, Alto));
	};
	Muro(-2540, -2420, 215, 1450); Muro(-2540, -2420, -1450, -215);
	Muro(-2500, 2500, 1370, 1460); Muro(2440, 2520, -1450, 1450);
	Muro(-2500, -260, -1460, -1370); Muro(1430, 2500, -1460, -1370);
	Muro(-275, -180, -2800, -1400); Muro(1350, 1440, -2800, -1400); Muro(-260, 1430, -2812, -2700);
	Forja::Limite(this, FVector(-2480, 0, 560), FVector(130, 460, 290));
	Forja::Limite(this, FVector(0, 0, 680), FVector(5000, 2900, 60));
	Forja::Limite(this, FVector(585, -2100, 680), FVector(1690, 1400, 60));
	for (const FVector& P : { FVector(-3340, 860, 0), FVector(-3010, 1230, 0), FVector(-3420, 1340, 0) }) Forja::Limite(this, P + FVector(0, 0, 40), FVector(110, 110, 80));
	for (float X : { -520.f, 520.f }) for (float Y : { -520.f, 520.f }) Forja::Limite(this, Terraza + FVector(X, Y, 60), FVector(80, 80, 120));
	Forja::Limite(this, FVector(-420, -1810, 60), FVector(150, 560, 130));
	Forja::Limite(this, FVector(1790, -2830, 170), FVector(270, 170, 340));
	Forja::Limite(this, FVector(585, -2870, 40), FVector(880, 50, 80));
	// Borde: la baranda se ve, el muro invisible llega más alto que un doble Blink desde el techo de la nave. Las esquinas van a 45 grados.
	Muro(-5980, 2130, -3790, -3725, 3000); Muro(-5980, 2130, 2675, 2740, 3000);
	Muro(-6640, -6575, -3130, 2080, 3000); Muro(2725, 2790, -3130, 2080, 3000);
	for (float SX : { -1.f, 1.f }) for (float SY : { -1.f, 1.f })
	{
		auto* B = NewObject<UBoxComponent>(this);
		B->SetupAttachment(GetRootComponent());
		B->InitBoxExtent(FVector(480, 32, 1500));
		B->SetRelativeLocationAndRotation(FVector(SX > 0 ? 2440 + 22 : -6290 - 22, SY > 0 ? 2390 + 22 : -3440 - 22, 1500), FRotator(0, SX * SY > 0 ? -45 : 45, 0));
		B->SetCollisionProfileName(TEXT("BlockAll"));
		B->SetGenerateOverlapEvents(false);
		B->SetCanEverAffectNavigation(false);
		B->RegisterComponent();
	}

	Visita = AVisitasJE::Crear(Tienda, this);

	// ---------- Nave de reparto en el muelle ----------
	FActorSpawnParameters P;
	P.Owner = this;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Nave = GetWorld()->SpawnActor<ANaveExterior>(ANaveExterior::StaticClass(), GetActorTransform().TransformPosition(Muelle), GetActorRotation() + FRotator(0, 180, 0), P);
	if (Nave)
	{
		Nave->FijarPatas(1);
		Nave->FijarRampa(1);
		Nave->FijarColision(true);
	}

	if (Dibuja)
	{
		// ---------- Luz de los rótulos ----------
		LuzLetrero = Luz(FVector(-2990, 0, 480), FLinearColor(1, .26f, .13f), 95, 1500);
		if (EstadoMarco.IsValid()) LuzEstado = Luz(Totem + FVector(-190, 70, 560), FLinearColor(1, .06f, .03f), 40, 900);
		for (float S : { -1.f, 1.f }) Luz(FVector(-2720, S * 800, 235), FLinearColor(1, .55f, .24f), 60, 900);
		Luz(FVector(-2620, 0, 330), FLinearColor(1, .7f, .42f), 45, 700);
		Luz(Terraza + FVector(0, 0, 330), FLinearColor(1, .58f, .27f), 75, 950);
		Luz(FVector(585, -3010, 350), FLinearColor(.35f, .85f, .95f), 60, 900);
		Luz(FVector(1640, -2960, 330), FLinearColor(1, .62f, .3f), 45, 750);
		Luz(FVector(-3700, -1860, 330), FLinearColor(1, .6f, .3f), 40, 800);

		// ---------- Cielo y todo lo lejano ----------
		if (!FParse::Param(FCommandLine::Get(), TEXT("SinEspacio"))) Espacio = AEspacioJE::Crear(this);
	}
	UE_LOG(LogTemp, Display, TEXT("RESTAURANTE_LISTO local=%d nave=%d mapa_oculto=%d"), NivelLocal(), NivelNave(), Quitados);
}

// ---------- Autoservicio (PRUEBA) ----------

bool ARestauranteJE::EnVentanilla(const FVector& L) const
{
	return FMath::Abs(L.X - XVentana) < 190 && L.Y > -2720 && L.Y < -2400 && FMath::Abs(L.Z) < 300;
}

bool ARestauranteJE::EsperaPedido() const
{
	return Autos.Num() && Autos[0].Fase == EFase::Espera;
}

int32 ARestauranteJE::Entregar()
{
	if (!EsperaPedido()) return 0;
	const bool Rapido = Autos[0].Reloj < Paciencia * .5f;
	Autos[0].Fase = EFase::Sale;
	Autos[0].Reloj = -.8f;
	Autos[0].bContento = true;
	AnunciarFase(Autos[0]);
	return Rapido ? 25 : 10;
}

void ARestauranteJE::Decir(FAuto& A, const FString& Texto, const FColor& Color)
{
	if (!A.Globo.IsValid()) return;
	A.Globo->SetText(FText::FromString(Texto));
	A.Globo->SetTextRenderColor(Color);
	A.Globo->SetVisibility(!Texto.IsEmpty());
}

void ARestauranteJE::AnunciarFase(FAuto& A)
{
	const bool EN = IdiomaJE::Ingles();
	const FVector Donde = GetActorTransform().TransformPosition(A.Lugar + FVector(0, 0, 150));
	switch (A.Fase)
	{
	case EFase::Pide:
		Decir(A, EN ? TEXT("Hmm...") : TEXT("Mmm..."), FColor(255, 230, 170));
		AudioJE::Mundo(this, TEXT("Mercado_Cliente"), Donde, .5f);
		break;
	case EFase::Espera:
		Decir(A, FString(AVisitasJE::Nombre(A.Quien)) + (EN ? TEXT("\nOne to go!") : TEXT("\n¡Uno para llevar!")), FColor(255, 211, 103));
		break;
	case EFase::Sale:
		if (A.bContento)
		{
			Decir(A, EN ? TEXT("Thanks!") : TEXT("¡Gracias!"), FColor(150, 255, 170));
			AudioJE::Mundo(this, TEXT("Cliente_Contento"), Donde, .7f);
		}
		else Decir(A, EN ? TEXT("I'm leaving!") : TEXT("¡Me voy!"), FColor(255, 140, 110));
		break;
	default:
		Decir(A, TEXT(""), FColor::White);
		break;
	}
}

bool ARestauranteJE::NuevoAuto(int32 Numero, int32 Quien)
{
	FAuto A;
	A.Via = XLlegada;
	A.Lugar = AEspacioJE::Carril(A.Via, Carril);
	A.Rapidez = 5200;
	A.Voz = Numero;
	A.Quien = Quien;
	A.Coche = FCocheJE::Crear(this, Quien);
	auto* M = A.Coche.Cuerpo.Get();
	if (!M) return false;
	A.Coche.Colocar(A.Lugar, FRotator(0, 180, 0));
	auto Subir = [this, &A](const TCHAR* Nombre, bool bMascota) -> AClienteNave*
	{
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		auto* C = GetWorld()->SpawnActor<AClienteNave>(AClienteNave::StaticClass(), GetActorTransform().TransformPosition(A.Lugar), GetActorRotation(), P);
		if (!C) return nullptr;
		C->IniciarVisita(Local.Get(), Nombre);
		A.Coche.Sentar(C, bMascota);
		return C;
	};
	A.Conductor = Subir(AVisitasJE::Nombre(Quien), false);
	if (const TCHAR* Quieto = AVisitasJE::Mascota(Quien)) A.Mascota = Subir(Quieto, true);
	auto* T = NewObject<UTextRenderComponent>(this);
	T->SetupAttachment(M);
	T->SetRelativeLocation(FVector(20, 0, 262));
	T->SetHorizontalAlignment(EHTA_Center);
	T->SetWorldSize(26);
	T->SetVisibility(false);
	T->RegisterComponent();
	A.Globo = T;
	Autos.Add(A);
	return true;
}

void ARestauranteJE::QuitarAuto(int32 I)
{
	FAuto& A = Autos[I];
	if (A.Globo.IsValid()) A.Globo->DestroyComponent();
	if (A.Conductor.IsValid()) A.Conductor->Destroy();
	if (A.Mascota.IsValid()) A.Mascota->Destroy();
	A.Coche.Quitar();
	Autos.RemoveAt(I);
}

void ARestauranteJE::Acomodar(FAuto& A, float Dt)
{
	// El rumbo sale de la propia curva del carril: al irse dobla y deja el planeta a la espalda.
	A.Lugar = AEspacioJE::Carril(A.Via, Carril);
	const FVector Paso = AEspacioJE::Carril(A.Via - 60, Carril) - A.Lugar, Luego = AEspacioJE::Carril(A.Via - 700, Carril) - AEspacioJE::Carril(A.Via - 640, Carril);
	const FRotator R = Paso.Rotation();
	const float Doblez = FMath::FindDeltaAngleDegrees(float(R.Yaw), float(Luego.Rotation().Yaw));
	A.Lugar.Z += 3.f * FMath::Sin(Reloj * 2.1f + A.Voz);
	A.Coche.Colocar(A.Lugar, FRotator(FMath::Clamp(float(R.Pitch), -20.f, 24.f), R.Yaw, FMath::Clamp(Doblez * 1.4f, -20.f, 20.f) + 1.2f * FMath::Sin(Reloj * 1.4f + A.Voz)),
		FMath::Clamp((XLlegada - FMath::Abs(A.Via)) / 9000 + .01, .01, 1.));
	A.Coche.Empuje(A.Rapidez < 60 ? 0.f : A.Fase == EFase::Sale ? FMath::Clamp(A.Rapidez / 2500.f, .25f, 1.f) : FMath::Clamp(A.Rapidez / 6000.f, .12f, .6f), Reloj + A.Voz, Dt);
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (A.Globo.IsValid() && Cam) A.Globo->SetWorldRotation(FRotator(0, (Cam->GetCameraLocation() - A.Globo->GetComponentLocation()).Rotation().Yaw, 0));
	if (A.Fase == EFase::Sale && A.Via < -3000) Decir(A, TEXT(""), FColor::White);
}

TArray<FVector4> ARestauranteJE::EstadoAutos() const
{
	TArray<FVector4> Estado;
	for (const FAuto& A : Autos) Estado.Add(FVector4(A.Voz, int32(A.Fase) + (A.bContento ? 10 : 0) + 100 * A.Quien, FMath::RoundToDouble(A.Via), FMath::RoundToDouble(A.Rapidez)));
	return Estado;
}

void ARestauranteJE::ReflejarAutos(const TArray<FVector4>& Estado, float Dt)
{
	for (int32 I = Autos.Num() - 1; I >= 0; --I)
		if (!Estado.ContainsByPredicate([this, I](const FVector4& E) { return int32(E.X) == Autos[I].Voz; })) QuitarAuto(I);
	for (const FVector4& E : Estado)
	{
		int32 I = Autos.IndexOfByPredicate([&E](const FAuto& A) { return A.Voz == int32(E.X); });
		const bool Nuevo = I == INDEX_NONE;
		if (Nuevo)
		{
			if (!NuevoAuto(int32(E.X), int32(E.Y) / 100)) continue;
			I = Autos.Num() - 1;
			Autos[I].Via = Autos[I].MetaRed = E.Z;
		}
		FAuto& A = Autos[I];
		const EFase Fase = EFase(int32(E.Y) % 10);
		const bool Contento = int32(E.Y) / 10 % 10 > 0;
		if (A.Fase != Fase) { A.Fase = Fase; A.bContento = Contento; AnunciarFase(A); }
		// Entre un dato y otro sigue rodando; cada dato nuevo corrige la posición con suavidad.
		A.Rapidez = E.W;
		if (A.MetaRed != float(E.Z)) { A.MetaRed = E.Z; A.Reloj = 0; }
		A.Reloj += Dt;
		const double Meta = A.MetaRed - A.Rapidez * FMath::Min(A.Reloj, .25f);
		A.Via = Nuevo || FMath::Abs(A.Via - Meta) > 1500 ? Meta : FMath::FInterpTo(A.Via, Meta, double(Dt), 12.);
		Acomodar(A, Dt);
	}
}

void ARestauranteJE::MoverAutos(float Dt)
{
	ProximoAuto -= Dt;
	if (bAbierto && ProximoAuto <= 0 && Autos.Num() < 2 && (!Autos.Num() || Autos.Last().Via < 3000))
	{
		TArray<int32> Ya;
		for (const FAuto& A : Autos) Ya.Add(A.Quien);
		if (NuevoAuto(Turno, Visita ? Visita->Elegir(Ya) : Turno * 5)) ++Turno;
		ProximoAuto = FMath::FRandRange(24.f, 42.f);
	}
	TArray<FVector, TInlineAllocator<4>> Pies;
	for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		if (const APawn* Peon = It->IsValid() ? (*It)->GetPawn() : nullptr) Pies.Add(GetActorTransform().InverseTransformPosition(Peon->GetActorLocation()));
	for (int32 I = 0; I < Autos.Num(); ++I)
	{
		FAuto& A = Autos[I];
		A.Reloj += Dt;
		const bool Saliendo = A.Fase == EFase::Sale;
		float Meta = A.Fase == EFase::Llega || A.Fase == EFase::Pide ? XMenu : XVentana;
		if (Saliendo) Meta = A.Reloj < 0 ? A.Via : -XLlegada;
		// Nunca se encima con el de adelante.
		if (I > 0 && !Saliendo) Meta = FMath::Max(Meta, float(Autos[I - 1].Via) + 620.f);
		// Frena por cortesía si hay alguien parado en el carril.
		const bool Peaton = A.Lugar.Z < 200 && Pies.ContainsByPredicate([&A](const FVector& Pie)
			{ return FMath::Abs(Pie.Y - Carril) < 170 && FMath::Abs(Pie.Z) < 300 && Pie.X < A.Via && Pie.X > A.Via - 520; });
		const float Falta = FMath::Max(0.f, float(A.Via) - Meta);
		const float Tope = Peaton ? 0.f : Saliendo ? (A.Via > -4200 ? 520.f : A.Via > -9000 ? 2400.f : 6000.f) : FMath::Min(A.Via > 11000 ? 5200.f : 1700.f, Falta * .85f + (Falta > 4 ? 35.f : 0.f));
		A.Rapidez = FMath::FInterpTo(A.Rapidez, Tope, Dt, Tope < A.Rapidez ? 6.f : 1.6f);
		A.Via = FMath::Max(double(Meta), A.Via - A.Rapidez * Dt);
		Acomodar(A, Dt);

		if (A.Fase == EFase::Llega && A.Via < XMenu + 12)
		{
			A.Fase = EFase::Pide; A.Reloj = 0;
			AnunciarFase(A);
		}
		else if (A.Fase == EFase::Pide && A.Reloj > 3.2f && I == 0)
		{
			A.Fase = EFase::Avanza;
			AnunciarFase(A);
		}
		else if (A.Fase == EFase::Avanza && A.Via < XVentana + 12)
		{
			A.Fase = EFase::Espera; A.Reloj = 0;
			AnunciarFase(A);
		}
		else if (A.Fase == EFase::Espera && (A.Reloj > Paciencia || !bAbierto))
		{
			A.Fase = EFase::Sale; A.Reloj = -.6f;
			AnunciarFase(A);
		}
	}
	for (int32 I = Autos.Num() - 1; I >= 0; --I)
		if (Autos[I].Fase == EFase::Sale && Autos[I].Via < 500 - XLlegada)
			QuitarAuto(I);
	if (Visita)
	{
		Visita->EnCarril.Reset();
		for (const FAuto& A : Autos) Visita->EnCarril.Add(A.Quien);
	}
}

void ARestauranteJE::PintarEstado()
{
	bEstadoPintado = bAbierto;
	const TCHAR* Cual = bAbierto ? TEXT("Abierto") : TEXT("Cerrado");
	UStaticMesh* Marco = Malla(Cual);
	if (!EstadoMarco.IsValid() || !EstadoLetras.IsValid() || !Marco) return;
	EstadoMarco->EmptyOverrideMaterials();
	EstadoMarco->SetStaticMesh(Marco);
	PonerLetras(EstadoLetras.Get(), Cual);
	if (NivelLocal() > 0) { Limpiar(EstadoMarco.Get()); Limpiar(EstadoLetras.Get()); }
	if (LuzEstado.IsValid()) LuzEstado->SetLightColor(bAbierto ? FLinearColor(.06f, 1, .22f) : FLinearColor(1, .06f, .03f));
	UE_LOG(LogTemp, Display, TEXT("LETRERO_ESTADO abierto=%d ingles=%d red=%d"), bAbierto, IdiomaJE::Ingles(), int32(GetNetMode()));
}

void ARestauranteJE::Tick(float Dt)
{
	Super::Tick(Dt);
	Reloj += Dt;
	if (bRotulosEnIngles != IdiomaJE::Ingles())
	{
		bRotulosEnIngles = IdiomaJE::Ingles();
		for (auto& R : Rotulos) if (auto* C = R.Key.Get()) PonerLetras(C, *R.Value);
		PintarEstado();
	}
	if (bAbierto != bEstadoPintado) PintarEstado();
	// El invitado no decide nada: RedVeta le pasa los autos del anfitrión.
	if (GetNetMode() != NM_Client) MoverAutos(Dt);
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Cam) return;
	const FVector Ojo = GetActorTransform().InverseTransformPosition(Cam->GetCameraLocation());
	// La bóveda envuelve la plataforma: desde los otros lugares no debe dibujarse.
	const bool Cerca = FVector::DistSquared(Ojo, FVector(-1900, -500, 0)) < FMath::Square(8200.);
	if (Cerca != bPaisajeVisible)
	{
		bPaisajeVisible = Cerca;
		if (Espacio) Espacio->Mostrar(Cerca);
		// Los cerros lejanos de Veta-9 miden cientos de metros y asomaban dentro de la bóveda.
		if (Cerca)
		{
			for (TActorIterator<APlanetaMinas> It(GetWorld()); It; ++It)
			{
				TInlineComponentArray<UStaticMeshComponent*> Piezas(*It);
				for (auto* C : Piezas)
					if (!C->bHiddenInGame && C->Bounds.SphereRadius > 8000) { C->SetHiddenInGame(true); Tapados.Add(C); }
			}
		}
		else
		{
			for (auto& C : Tapados) if (C.IsValid()) C->SetHiddenInGame(false);
			Tapados.Reset();
		}
	}
	if (!Cerca) return;
	if (LuzLetrero.IsValid() && NivelLocal() == 0)
	{
		// Mismo ritmo de fallo que el neón del material.
		const float R = FMath::Frac(FMath::Sin(FMath::FloorToFloat(Reloj * 14) * 12.99f) * 43758.5f), G = FMath::Frac(FMath::Sin(FMath::FloorToFloat(Reloj * .43f) * 78.23f) * 9631.7f);
		LuzLetrero->SetIntensity(G > .62f && R > .45f ? 38.f : 95.f);
	}
	// Red de seguridad: quien logre saltar el borde vuelve a la puerta.
	if (APawn* Peon = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		const FVector L = GetActorTransform().InverseTransformPosition(Peon->GetActorLocation());
		if (L.Z < -500 && L.Z > -6000 && FMath::Abs(L.X + 1900) < 9000 && FMath::Abs(L.Y + 500) < 7500)
		{
			Peon->TeleportTo(GetActorTransform().TransformPosition(FVector(-2900, 0, 110)), GetActorRotation());
			if (auto* C = Cast<ACharacter>(Peon)) C->GetCharacterMovement()->StopMovementImmediately();
			UE_LOG(LogTemp, Display, TEXT("RESTAURANTE_RESCATE"));
		}
	}
}
