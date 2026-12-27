#include "EspacioJE.h"
#include "NaveTiendaBlockout.h"
#include "RestauranteJE.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"

// Medidas en coordenadas de la plataforma: la puerta de la tienda mira hacia -X. 1 km = 100000.
namespace EspacioPriv
{
	constexpr double Km = 100000.;
	const FVector Centro(-1900, -500, 0);
	TAutoConsoleVariable<float> CVarBrillo(TEXT("je.BrilloEspacio"), 1.f, TEXT("Brillo del cielo de la plataforma"));
	FVector Hacia(double Rumbo, double Altura) { return FRotator(Altura, Rumbo, 0).Vector(); }
	// El planeta ocupa la mitad baja del frente; el sol asoma a un lado y la luna queda detrás de la tienda.
	const FVector Planeta = Hacia(190, -37), Sol = Hacia(278, 24), Luna = Hacia(33, 21);
}

AEspacioJE::AEspacioJE()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	RootComponent->SetMobility(EComponentMobility::Movable);
}

AEspacioJE* AEspacioJE::Crear(AActor* Plataforma)
{
	if (!Plataforma || Plataforma->GetNetMode() == NM_DedicatedServer) return nullptr;
	FActorSpawnParameters P;
	P.Owner = Plataforma;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto* E = Plataforma->GetWorld()->SpawnActor<AEspacioJE>(StaticClass(), Plataforma->GetActorTransform(), P);
	if (E) { E->Armar(); E->Mostrar(false); }
	return E;
}

FVector AEspacioJE::Carril(double X, double Lado)
{
	// Baja al carril al llegar y se eleva al pasar el borde del muelle. Más allá la ruta se curva y se pierde a lo lejos.
	const double Entra = FMath::SmoothStep(2900., 9500., X);
	const double Lejos = FMath::Max(0., X - 9500.);
	if (X > -4600) return FVector(X, Lado - 500 * Entra - Lejos * Lejos * 1.5e-6, 24 + 1500 * Entra + Lejos * Lejos * .5e-6);
	// La salida apunta al planeta: dobla 108 grados hacia el sol y se aleja con él a la espalda. X mide lo recorrido.
	constexpr double Radio = 3400, Giro = 1.885;
	const double Va = -4600 - X, A = FMath::Min(Va / Radio, Giro), Recto = FMath::Max(0., Va - Radio * Giro);
	return FVector(-4600 - Radio * FMath::Sin(A) - Recto * FMath::Cos(Giro), Lado - Radio * (1 - FMath::Cos(A)) - Recto * FMath::Sin(Giro),
		24 + 2600 * FMath::SmoothStep(0., 9000., Va) + Recto * .16);
}

UMaterialInstanceDynamic* AEspacioJE::Pintura(const TCHAR* Nombre)
{
	auto* Base = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Restaurante/Espacio/%s.%s"), Nombre, Nombre));
	auto* D = Base ? UMaterialInstanceDynamic::Create(Base, this) : nullptr;
	if (!D) return nullptr;
	// El cielo trabaja en el marco de la plataforma y los objetos en el del mundo.
	const bool bCielo = FCString::Strcmp(Nombre, TEXT("M_E_Boveda")) == 0;
	auto Dir = [&](const TCHAR* Cual, const FVector& V) { D->SetVectorParameterValue(Cual, FLinearColor(bCielo ? V : GetActorTransform().TransformVectorNoScale(V))); };
	Dir(TEXT("Sol"), EspacioPriv::Sol); Dir(TEXT("Planeta"), EspacioPriv::Planeta);
	if (bCielo) Dir(TEXT("Luna"), EspacioPriv::Luna);
	D->SetScalarParameterValue(TEXT("Brillo"), EspacioPriv::CVarBrillo.GetValueOnGameThread());
	return D;
}

static void AlistarEspacio(UStaticMeshComponent* C, UStaticMesh* Malla, UMaterialInterface* M)
{
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(Malla);
	if (M) C->SetMaterial(0, M);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetGenerateOverlapEvents(false);
	C->SetCanEverAffectNavigation(false);
	C->SetCastShadow(false);
	C->bAffectDistanceFieldLighting = false;
	C->bAffectDynamicIndirectLighting = false;
	C->bReceivesDecals = false;
}

static UStaticMesh* MallaEspacio(const TCHAR* Nombre)
{
	return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Restaurante/Espacio/SM_E_%s.SM_E_%s"), Nombre, Nombre));
}

UStaticMeshComponent* AEspacioJE::Poner(const TCHAR* Nombre, const FVector& Donde, const FRotator& Giro, float Escala, UMaterialInstanceDynamic* Material)
{
	auto* Malla = MallaEspacio(Nombre);
	if (!Malla) return nullptr;
	auto* C = NewObject<UStaticMeshComponent>(this);
	C->SetupAttachment(RootComponent);
	AlistarEspacio(C, Malla, Material);
	C->SetRelativeLocationAndRotation(Donde, Giro);
	C->SetRelativeScale3D(FVector(Escala));
	C->RegisterComponent();
	Piezas.Add(C);
	return C;
}

void AEspacioJE::Armar()
{
	auto* Lejos = Pintura(TEXT("M_E_Lejos"));
	auto* Piedra = Pintura(TEXT("M_E_Roca"));
	auto* Cielo = Pintura(TEXT("M_E_Boveda"));
	auto* Cerca = Pintura(TEXT("M_E_Roca"));
	if (Cerca) Cerca->SetScalarParameterValue(TEXT("Grano"), .00035f);

	// La esfera solo da píxeles donde pintar: todo se calcula con la dirección de la mirada.
	Poner(TEXT("Boveda"), EspacioPriv::Centro, FRotator::ZeroRotator, 600 * EspacioPriv::Km / 100, Cielo);

	// Estación de 3 km a 7,5 km, delante del planeta.
	EstacionBase = FRotator(-24, 40, 17).Quaternion();
	Estacion = Poner(TEXT("Estacion"), EspacioPriv::Hacia(217, 13) * 7.5 * EspacioPriv::Km, EstacionBase.Rotator(), 1, Lejos);

	// Cinturón de asteroides: de 2 a 34 km, inclinado, alrededor de toda la tienda.
	FRandomStream Az(9127), Frente(4471);
	const FVector Puerto = EspacioPriv::Hacia(217, 13) * 7.5 * EspacioPriv::Km;
	for (int32 K = 0; K < 3; ++K)
	{
		auto* Malla = MallaEspacio(*FString::Printf(TEXT("Roca%d"), K));
		if (!Malla) continue;
		auto* L = NewObject<UInstancedStaticMeshComponent>(this);
		L->SetupAttachment(RootComponent);
		AlistarEspacio(L, Malla, Piedra);
		TArray<FTransform> Sitios;
		for (int32 I = 0; I < 210; ++I)
		{
			const double R = FMath::Lerp(2.2, 34., FMath::Pow(Az.FRand(), .8f)) * EspacioPriv::Km;
			const double Rumbo = Az.FRandRange(-62.f, 152.f);
			const double Banda = 7 + 11 * FMath::Sin(FMath::DegreesToRadians(Rumbo - 20)) + (Az.FRand() + Az.FRand() + Az.FRand() - 1.5) * 9;
			// Muchas chicas y pocas enormes. La malla mide unos 3 m.
			const float Metros = 26.f * FMath::Pow(1.f - Az.FRand() * .985f, -.8f);
			Sitios.Emplace(FRotator(Az.FRandRange(-180, 180), Az.FRandRange(-180, 180), Az.FRandRange(-180, 180)), EspacioPriv::Hacia(Rumbo, Banda) * R, FVector(FMath::Min(Metros, 620.f) / 3.f));
		}
		// Lado del planeta: la misma cantidad por grado, más repartida en altura para que se recorte sobre las nubes.
		for (int32 I = 0; I < 165; ++I)
		{
			const double R = FMath::Lerp(1.6, 26., double(FMath::Pow(Frente.FRand(), .9f))) * EspacioPriv::Km;
			const FVector P = EspacioPriv::Hacia(Frente.FRandRange(150.f, 300.f), 11 + (Frente.FRand() + Frente.FRand() + Frente.FRand() - 1.5) * 19) * R;
			const float Metros = FMath::Min(26.f * FMath::Pow(1.f - Frente.FRand() * .985f, -.8f), 520.f);
			const FRotator G(Frente.FRandRange(-180, 180), Frente.FRandRange(-180, 180), Frente.FRandRange(-180, 180));
			if (FVector::Dist(P, Puerto) > 2.4 * EspacioPriv::Km) Sitios.Emplace(G, P, FVector(Metros / 3.f));
		}
		L->AddInstances(Sitios, false);
		L->RegisterComponent();
		Piezas.Add(L);
	}
	// Rocas cercanas que giran despacio: al caminar se nota la profundidad.
	struct FCerca { double Rumbo, Altura, Metros, Tam; };
	const FCerca Cercanas[] = { {22, 9, 260, 9}, {48, 15, 420, 26}, {74, 4, 330, 14}, {101, 19, 610, 38}, {128, 8, 480, 17}, {146, 27, 900, 60}, {-28, 22, 760, 46}, {-57, 6, 540, 21}, {236, 31, 1150, 66}, {168, 17, 700, 19}, {64, -9, 300, 22}, {116, -14, 520, 41},
		// Lado del planeta. El carril de autos pasa por el rumbo 180 a 190, por debajo de los 9 grados.
		{160, 7, 380, 21}, {172, 24, 820, 52}, {179, 13, 430, 15}, {193, 18, 560, 30}, {201, 6, 340, 16}, {209, 27, 980, 58}, {228, 9, 450, 24}, {244, 17, 620, 33}, {259, 5, 390, 18}, {274, 13, 700, 40}, {198, -12, 480, 26}, {231, -10, 640, 36} };
	int32 N = 0;
	for (const FCerca& R : Cercanas)
	{
		const FRotator G(Az.FRandRange(-180, 180), Az.FRandRange(-180, 180), 0);
		if (auto* C = Poner(*FString::Printf(TEXT("Roca%d"), N++ % 3), EspacioPriv::Centro + EspacioPriv::Hacia(R.Rumbo, R.Altura) * R.Metros * 100, G, float(R.Tam / 3), Cerca))
			Rocas.Add({ C, Az.GetUnitVector(), float(Az.FRandRange(.6f, 2.4f)), G.Quaternion() });
	}

	// Cargueros de 420 m: unos cruzan lejos y uno pasa por encima del estacionamiento.
	auto Nave = [&](const FVector& A, const FVector& B, float Dura, float Fase)
	{
		if (auto* C = Poner(TEXT("Carguero"), A, (B - A).Rotation(), 1, Lejos)) Cargueros.Add({ C, A, B, Dura, Fase });
	};
	Nave(FVector(9, 6, 1.9) * EspacioPriv::Km, FVector(-11, -3.4, 1.0) * EspacioPriv::Km, 230, .36f);
	Nave(Puerto + FVector(.6, .4, .3) * EspacioPriv::Km, FVector(-6, 14, 5) * EspacioPriv::Km, 260, .3f);
	Nave(FVector(-17, 9, -1) * EspacioPriv::Km, Puerto + FVector(-.3, .7, -.4) * EspacioPriv::Km, 300, .55f);
	Nave(FVector(3, -12, 4) * EspacioPriv::Km, FVector(16, 7, 3) * EspacioPriv::Km, 340, .45f);
	Nave(FVector(-3.4, -9, .1) * EspacioPriv::Km, FVector(-3.0, 9, 1.3) * EspacioPriv::Km, 210, .62f);
	Nave(FVector(12, 12, 6) * EspacioPriv::Km, FVector(4, -15, 2.5) * EspacioPriv::Km, 320, .8f);
	UE_LOG(LogTemp, Display, TEXT("ESPACIO_LISTO piezas=%d cargueros=%d rocas=%d"), Piezas.Num(), Cargueros.Num(), Rocas.Num());
}

void AEspacioJE::Mostrar(bool bSi)
{
	if (bSi == bVisible) return;
	bVisible = bSi;
	for (auto& C : Piezas) if (C) C->SetVisibility(bSi);
	Revisar = 0;
	QuitarAire(bSi);
	if (!bSi) TaparLoAjeno(false);
}

void AEspacioJE::QuitarAire(bool bQuitar)
{
	for (auto& C : Aire) if (C.IsValid()) C->SetVisibility(true);
	Aire.Reset();
	if (!bQuitar) return;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		for (UActorComponent* C : It->GetComponents())
			if (auto* S = Cast<USceneComponent>(C); S && S->GetVisibleFlag() && (S->IsA<USkyAtmosphereComponent>() || S->IsA<UVolumetricCloudComponent>() || S->IsA<UExponentialHeightFogComponent>()))
			{
				S->SetVisibility(false);
				Aire.Add(S);
			}
	UE_LOG(LogTemp, Display, TEXT("ESPACIO_AIRE quitados=%d"), Aire.Num());
}

// La mina, la nave por dentro y la sala están en el mismo mundo, a cientos de metros. Con el cielo abierto se verían
// flotando, así que cada cámara deja de dibujarlos mientras está aquí. No cambia nada para el otro jugador.
void AEspacioJE::TaparLoAjeno(bool bSi)
{
	TArray<TWeakObjectPtr<AActor>> Nuevos;
	if (bSi)
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			AActor* A = *It;
			if (A == this || A == GetOwner() || A->IsA<ANaveTiendaBlockout>() || !A->GetRootComponent()) continue;
			if (FVector::DistSquared(GetActorTransform().InverseTransformPosition(A->GetActorLocation()), EspacioPriv::Centro) > FMath::Square(9800.)) Nuevos.Add(A);
		}
	for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (!PC || !PC->IsLocalController()) continue;
		for (auto& A : Ajenos) if (A.IsValid()) PC->HiddenActors.RemoveSwap(A.Get());
		PC->HiddenActors.RemoveAllSwap([](const auto& A) { return !IsValid(A); });
		for (auto& A : Nuevos) PC->HiddenActors.Add(A.Get());
	}
	Ajenos = MoveTemp(Nuevos);
}

void AEspacioJE::EndPlay(const EEndPlayReason::Type Motivo)
{
	QuitarAire(false);
	TaparLoAjeno(false);
	Super::EndPlay(Motivo);
}

void AEspacioJE::Tick(float Dt)
{
	Super::Tick(Dt);
	Reloj += Dt;
	if (!bVisible) return;
	Revisar -= Dt;
	if (Revisar <= 0) { Revisar = .5f; TaparLoAjeno(true); }
	if (Estacion) Estacion->SetRelativeRotation(EstacionBase * FQuat(FVector::UpVector, Reloj * .011f));
	for (const FRoca& R : Rocas) if (R.Pieza.IsValid()) R.Pieza->SetRelativeRotation(FQuat(R.Eje, FMath::DegreesToRadians(R.Rapidez * Reloj)) * R.Base);
	for (const FCarguero& C : Cargueros)
		if (C.Pieza.IsValid())
		{
			const float T = FMath::Frac(C.Fase + Reloj / C.Dura);
			C.Pieza->SetRelativeLocation(FMath::Lerp(C.A, C.B, double(T)));
			// Crece desde un punto al aparecer y se apaga igual al irse.
			C.Pieza->SetRelativeScale3D(FVector(FMath::Max(.001f, FMath::Min(1.f, FMath::Min(T, 1 - T) * 18))));
		}
}
