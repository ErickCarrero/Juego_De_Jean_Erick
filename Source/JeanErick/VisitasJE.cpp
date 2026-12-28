#include "VisitasJE.h"
#include "AudioJE.h"
#include "ClienteNave.h"
#include "CocinaViva.h"
#include "IdiomaJE.h"
#include "KitFilo.h"
#include "NaveTiendaBlockout.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Algo/Reverse.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"

namespace
{
	/** Medidas de Arte/Visitantes/Fichas.json. Baja: lado por el que se sale, desde el centro del auto. */
	struct FLlama { float X, Y, Z, W; };
	struct FFicha { const TCHAR* Malla; FVector Asiento, Bisagra, Mascota; float Baja; FLlama Llamas[2]; int32 NumLlamas; };
	const FFicha Fichas[] = {
		{ TEXT("Burbuja"), { -30, 0, 66 }, { -106, 0, 104 }, { -30, 0, 66 }, 165, { { -178, 0, 52, 1.1f } }, 1 },
		{ TEXT("Crucero"), { -56, -30, 64 }, { -146, 0, 99 }, { -48, 36, 62 }, 172, { { -250, 42, 50, .8f }, { -250, -42, 50, .8f } }, 2 },
		{ TEXT("Yunque"), { -2, 0, 60 }, { -70, 0, 115.6 }, { -140, 40, 122 }, 188, { { -226, 50, 58, 1 }, { -226, -50, 58, 1 } }, 2 },
		{ TEXT("Batiscafo"), { 2, 0, 62 }, { -60, 0, 114.5 }, { 2, 0, 62 }, 160, { { -196, 0, 64, 1.2f } }, 1 },
		{ TEXT("Ranchera"), { -24, -30, 62 }, { -108, 0, 109.8 }, { -18, 36, 60 }, 172, { { -232, 40, 42, .7f }, { -232, -40, 42, .7f } }, 2 },
		{ TEXT("Avispa"), { -34, 0, 91 }, FVector::ZeroVector, { -32, 82, 42 }, -95, { { -142, 0, 50, .6f } }, 1 } };
	enum { Burbuja, Crucero, Yunque, Batiscafo, Ranchera, Avispa };

	/** Elenco PROVISIONAL. El aspecto de cada nombre está en ClienteNave.cpp. */
	struct FVisitante { const TCHAR* Nombre; int32 Coche; FLinearColor A, B; const TCHAR* Mascota; };
	const FVisitante Elenco[] = {
		{ TEXT("Lía"), Crucero, { .20f, .09f, .34f }, { .78f, .70f, .56f }, TEXT("Pompon") },
		{ TEXT("Rosa"), Ranchera, { .10f, .30f, .20f }, { .75f, .66f, .48f }, TEXT("Gato") },
		{ TEXT("Taro"), Yunque, { .46f, .24f, .05f }, { .12f, .22f, .24f }, nullptr },
		{ TEXT("Kai"), Burbuja, { .62f, .20f, .10f }, { .78f, .68f, .50f }, nullptr },
		{ TEXT("Ramón"), Ranchera, { .40f, .06f, .04f }, { .70f, .62f, .46f }, TEXT("Perro") },
		{ TEXT("Nela"), Batiscafo, { .05f, .30f, .33f }, { .62f, .16f, .05f }, nullptr },
		{ TEXT("Pía"), Avispa, { .62f, .42f, .06f }, { .78f, .70f, .56f }, TEXT("Perro") },
		{ TEXT("Uma"), Yunque, { .16f, .28f, .10f }, { .60f, .42f, .14f }, TEXT("Guijarro") },
		{ TEXT("Sol"), Crucero, { .06f, .30f, .36f }, { .80f, .74f, .62f }, TEXT("Globito") },
		{ TEXT("Noa"), Burbuja, { .10f, .22f, .46f }, { .74f, .72f, .66f }, nullptr },
		{ TEXT("Glorp"), Batiscafo, { .50f, .34f, .06f }, { .10f, .20f, .26f }, nullptr },
		{ TEXT("Vexi"), Crucero, { .03f, .03f, .045f }, { .50f, .06f, .10f }, TEXT("Gato") },
		{ TEXT("Marta"), Ranchera, { .36f, .44f, .50f }, { .74f, .70f, .60f }, TEXT("Guijarro") },
		{ TEXT("Bruk"), Yunque, { .42f, .07f, .05f }, { .16f, .15f, .16f }, TEXT("Pompon") },
		{ TEXT("Zoe"), Avispa, { .06f, .34f, .30f }, { .80f, .76f, .66f }, TEXT("Globito") },
		{ TEXT("Beto"), Yunque, { .10f, .20f, .34f }, { .70f, .60f, .40f }, TEXT("Pompon") },
		{ TEXT("Ivy"), Burbuja, { .56f, .18f, .30f }, { .80f, .74f, .66f }, nullptr } };

	/** Los humanos se bajan la mascarilla para comer, así que comen adentro, donde hay aire. */
	bool Humano(int32 Quien)
	{
		static const TSet<FString> Son = { TEXT("Rosa"), TEXT("Marta"), TEXT("Ramón"), TEXT("Beto"), TEXT("Pía"), TEXT("Ivy"), TEXT("Noa"), TEXT("Zoe") };
		return Son.Contains(Elenco[Quien % UE_ARRAY_COUNT(Elenco)].Nombre);
	}

	constexpr float Vuela = 14.f, Puerta = 2.3f, Alto = 26.f;
	constexpr int32 NumPlazas = 12, SitiosDentro = 10, NumSitios = 22;
	const FVector Caja(1940, -225, 3);

	FVector LugarPlaza(int32 I) { const float Y[] = { 2175, 1090, 0 }; return FVector(-5735 + 430 * (I % 4), Y[I / 4], Alto); }
	float CallePlaza(int32 I) { const float Y[] = { 1650, 590, -430 }; return Y[I / 4]; }
	FVector LugarEspera(int32 I) { return FVector(-2745, 262 + 125 * I, 0); }

	/** Mesas de adentro (reservados, dos por mesa) y taburetes de la terraza. Rumbo: hacia dónde mira. Pie: dónde se para antes de sentarse. */
	void LugarSitio(int32 I, FVector& Silla, float& Rumbo, FVector& Pie)
	{
		if (I < SitiosDentro)
		{
			const FVector M[] = { { -1720, -840, 3 }, { -1420, -840, 3 }, { -1120, -840, 3 }, { -1320, 860, 3 }, { -1020, 860, 3 } };
			const float S = I % 2 ? 1.f : -1.f;
			Silla = M[I / 2] + FVector(0, 88 * S, 0);
			Rumbo = -90 * S;
			Pie = Silla + FVector(116, 0, 0);
			return;
		}
		const int32 K = I - SitiosDentro;
		const FVector M[] = { { -3340, 860, 0 }, { -3010, 1230, 0 }, { -3420, 1340, 0 } };
		const float G[] = { 0, 25, 50 };
		const float A = G[K / 4] + 45 + 90 * (K % 4);
		const FVector D = FRotator(0, A, 0).Vector();
		Silla = M[K / 4] + D * 96 + FVector(0, 0, 5);
		Rumbo = A + 180;
		Pie = M[K / 4] + D * 172;
	}

	/** Platos de 0 a 3: jugos y malteadas, en vaso. De 4 a 6: comida. */
	template <class T> int32 DeQue(const T& V) { return V.Plato < 7 ? V.Plato : V.Tipo == decltype(V.Tipo)::Terraza ? (V.Id % 2 ? 4 + V.Id / 2 % 3 : V.Id / 2 % 2) : 4 + V.Id % 3; }

	float Suave(double A, double B, double X) { return float(FMath::SmoothStep(A, B, X)); }
	template <class T> T* DeVisita(const FString& N) { return LoadObject<T>(nullptr, *FString::Printf(TEXT("/Game/Visitantes/%s.%s"), *N, *N)); }
}

// ---------- El auto ----------

FCocheJE FCocheJE::Crear(AActor* Dueno, int32 Quien)
{
	FCocheJE C;
	const FVisitante& Q = Elenco[Quien % UE_ARRAY_COUNT(Elenco)];
	C.Modelo = Q.Coche;
	const FFicha& F = Fichas[C.Modelo];
	auto Pieza = [Dueno](const FString& N, USceneComponent* Padre, const FVector& Donde) -> UStaticMeshComponent*
	{
		auto* M = DeVisita<UStaticMesh>(N);
		if (!M) return nullptr;
		auto* P = NewObject<UStaticMeshComponent>(Dueno);
		P->SetMobility(EComponentMobility::Movable);
		P->SetupAttachment(Padre);
		P->SetStaticMesh(M);
		P->SetRelativeLocation(Donde);
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->SetGenerateOverlapEvents(false);
		P->SetCanEverAffectNavigation(false);
		P->RegisterComponent();
		return P;
	};
	const FString Base = FString(TEXT("SM_V_")) + F.Malla;
	auto* Cuerpo = Pieza(Base, Dueno->GetRootComponent(), FVector::ZeroVector);
	C.Cuerpo = Cuerpo;
	if (!Cuerpo) return C;
	for (int32 K = 0; K < 2; ++K)
		if (const int32 I = Cuerpo->GetMaterialIndex(K ? TEXT("Pintura2") : TEXT("Pintura1")); I != INDEX_NONE)
			if (auto* D = Cuerpo->CreateDynamicMaterialInstance(I)) D->SetVectorParameterValue(TEXT("Tinte"), K ? Q.B : Q.A);
	if (C.Modelo != Avispa)
	{
		C.Capota = Pieza(Base + TEXT("Capota"), Cuerpo, F.Bisagra);
		if (C.Capota.IsValid()) C.Capota->SetCastShadow(false);
	}
	for (int32 I = 0; I < F.NumLlamas; ++I)
		if (auto* E = Pieza(TEXT("SM_V_Estela"), Cuerpo, FVector(F.Llamas[I].X, F.Llamas[I].Y, F.Llamas[I].Z)))
		{
			E->SetCastShadow(false);
			E->SetVisibility(false);
			E->SetCustomPrimitiveDataVector3(1, FVector(.5, 2., 4.));
			C.Estelas.Add(E);
		}
	return C;
}

void FCocheJE::Colocar(const FVector& Donde, const FRotator& Giro, float Escala)
{
	if (!Cuerpo.IsValid()) return;
	Cuerpo->SetRelativeLocationAndRotation(Donde, Giro);
	if (!FMath::IsNearlyEqual(float(Cuerpo->GetRelativeScale3D().X), Escala, .001f)) Cuerpo->SetRelativeScale3D(FVector(Escala));
}

void FCocheJE::Abrir(float Cuanto)
{
	if (Capota.IsValid()) Capota->SetRelativeRotation(FRotator(62.f * Cuanto, 0, 0));
}

void FCocheJE::Empuje(float Cuanto, float Reloj, float Dt)
{
	Llama = FMath::FInterpTo(Llama, Cuanto, Dt, 5.f);
	for (int32 I = 0; I < Estelas.Num(); ++I)
	{
		auto* E = Estelas[I].Get();
		if (!E) continue;
		const bool Ver = Llama > .02f;
		if (E->IsVisible() != Ver) E->SetVisibility(Ver);
		if (!Ver) continue;
		const float S = Fichas[Modelo].Llamas[I].W, T = 1 + .10f * FMath::Sin(Reloj * 41 + I * 2) + .06f * FMath::Sin(Reloj * 67);
		E->SetRelativeScale3D(FVector(S * T * (.25f + 1.5f * Llama), S * (.75f + .25f * Llama), S * (.75f + .25f * Llama)));
		E->SetCustomPrimitiveDataFloat(0, (.35f + .65f * Llama) * T);
	}
}

void FCocheJE::Quitar()
{
	for (auto& E : Estelas) if (E.IsValid()) E->DestroyComponent();
	if (Capota.IsValid()) Capota->DestroyComponent();
	if (Cuerpo.IsValid()) Cuerpo->DestroyComponent();
	Estelas.Reset();
}

FVector FCocheJE::Asiento() const { return Fichas[Modelo].Asiento; }

FVector FCocheJE::Bajada(bool bMascota) const
{
	const FFicha& F = Fichas[Modelo];
	return FVector(F.Asiento.X - (bMascota ? 88 : 0), F.Baja, -Alto);
}

void FCocheJE::Sentar(AClienteNave* Alguien, bool bMascota) const
{
	if (!Alguien || !Cuerpo.IsValid()) return;
	const FFicha& F = Fichas[Modelo];
	Alguien->AttachToComponent(Cuerpo.Get(), FAttachmentTransformRules::KeepRelativeTransform);
	// Los clips sentados tienen el asiento a 53 cm del origen.
	Alguien->SetActorRelativeTransform(FTransform(FRotator::ZeroRotator, bMascota ? F.Mascota : F.Asiento - FVector(0, 0, 53)));
	Alguien->Posar(bMascota ? TEXT("Reposo") : Modelo == Avispa ? TEXT("Moto") : TEXT("Conducir"));
}

// ---------- El conjunto ----------

AVisitasJE::AVisitasJE()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Raiz")));
	GetRootComponent()->SetMobility(EComponentMobility::Movable);
}

AVisitasJE* AVisitasJE::Crear(ANaveTiendaBlockout* InTienda, AActor* Restaurante)
{
	if (!InTienda || !DeVisita<UStaticMesh>(TEXT("SM_V_Burbuja")) || FParse::Param(FCommandLine::Get(), TEXT("SinVisitas"))) return nullptr;
	FActorSpawnParameters P;
	P.Owner = Restaurante;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto* V = InTienda->GetWorld()->SpawnActor<AVisitasJE>(StaticClass(), InTienda->GetActorTransform(), P);
	if (!V) return nullptr;
	V->Tienda = InTienda;
	V->bRegistro = FParse::Param(FCommandLine::Get(), TEXT("VisitasQA"));
	TArray<FSoftObjectPath> Rutas;
	for (const auto& Q : Elenco)
	{
		AClienteNave::Recursos(Q.Nombre, Rutas);
		if (Q.Mascota) AClienteNave::Recursos(Q.Mascota, Rutas);
		const FString N = FString(TEXT("SM_V_")) + Fichas[Q.Coche].Malla;
		Rutas.AddUnique(FSoftObjectPath(FString::Printf(TEXT("/Game/Visitantes/%s.%s"), *N, *N)));
		if (Q.Coche != Avispa) Rutas.AddUnique(FSoftObjectPath(FString::Printf(TEXT("/Game/Visitantes/%sCapota.%sCapota"), *N, *N)));
	}
	V->Elencados = UAssetManager::GetStreamableManager().RequestAsyncLoad(Rutas, FStreamableDelegate::CreateLambda([Num = Rutas.Num()]() { UE_LOG(LogTemp, Display, TEXT("VISITAS_ELENCO %d"), Num); }));
	auto* Suelo = NewObject<UStaticMeshComponent>(V);
	Suelo->SetupAttachment(V->GetRootComponent());
	Suelo->SetStaticMesh(DeVisita<UStaticMesh>(TEXT("SM_V_Plazas")));
	Suelo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Suelo->SetCastShadow(false);
	Suelo->RegisterComponent();
	for (int32 I = 0; I < NumPlazas; ++I)
	{
		auto* B = NewObject<UBoxComponent>(V);
		B->SetupAttachment(V->GetRootComponent());
		B->InitBoxExtent(FVector(108, 225, 72));
		B->SetRelativeLocation(LugarPlaza(I) + FVector(0, 0, 52));
		B->SetCollisionProfileName(TEXT("BlockAll"));
		B->SetGenerateOverlapEvents(false);
		B->SetCanEverAffectNavigation(false);
		B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		B->RegisterComponent();
		V->Topes.Add(B);
	}
	return V;
}

void AVisitasJE::EndPlay(const EEndPlayReason::Type Motivo)
{
	for (FVisita& V : Visitas) Borrar(V);
	Visitas.Reset();
	Super::EndPlay(Motivo);
}

const TCHAR* AVisitasJE::Nombre(int32 Q) { return Elenco[Q % UE_ARRAY_COUNT(Elenco)].Nombre; }
const TCHAR* AVisitasJE::Mascota(int32 Q) { return Elenco[Q % UE_ARRAY_COUNT(Elenco)].Mascota; }
bool AVisitasJE::EnMoto(int32 Q) { return Elenco[Q % UE_ARRAY_COUNT(Elenco)].Coche == Avispa; }

double AVisitasJE::Hora() const
{
	const auto* G = GetWorld()->GetGameState();
	return G ? G->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

int32 AVisitasJE::Elegir(const TArray<int32>& Fuera) const
{
	TArray<int32> Quedan;
	for (int32 I = 0; I < UE_ARRAY_COUNT(Elenco); ++I)
		if (!Fuera.Contains(I) && !Visitas.ContainsByPredicate([I](const FVisita& V) { return V.Quien == I; })) Quedan.Add(I);
#if !UE_BUILD_SHIPPING
	// -VisitasDe=Marta,Ramón: estos llegan antes que nadie.
	static TArray<FString> Antes;
	static bool bLeido = false;
	if (!bLeido) { bLeido = true; FString L; if (FParse::Value(FCommandLine::Get(), TEXT("VisitasDe="), L, false)) L.ParseIntoArray(Antes, TEXT(",")); }
	for (const FString& N : Antes) for (int32 I : Quedan) if (N == Elenco[I].Nombre) return I;
#endif
	return Quedan.Num() ? Quedan[FMath::RandHelper(Quedan.Num())] : FMath::RandHelper(UE_ARRAY_COUNT(Elenco));
}

int32 AVisitasJE::PlazaLibre() const
{
	TArray<int32> Libres;
	for (int32 I = 0; I < NumPlazas; ++I)
		if (!Visitas.ContainsByPredicate([I](const FVisita& V) { return V.Plaza == I; })) Libres.Add(I);
	if (!Libres.Num()) return INDEX_NONE;
	return Libres[FMath::RandHelper(Libres.Num())];
}

int32 AVisitasJE::SitioLibre(bool bTerraza) const
{
	TArray<int32> Libres;
	for (int32 Vuelta = 0; Vuelta < 2 && !Libres.Num(); ++Vuelta, bTerraza = !bTerraza)
		for (int32 I = bTerraza ? SitiosDentro : 0; I < (bTerraza ? NumSitios : SitiosDentro); ++I)
			if (!Sentados.ContainsByPredicate([I](const FSentado& S) { return S.Sitio == I && S.Quien.IsValid(); }) &&
				!Visitas.ContainsByPredicate([I](const FVisita& V) { return (V.Fase == EFase::VaMesa || V.Fase == EFase::Come) && V.Sitio == I; })) Libres.Add(I);
	return Libres.Num() ? Libres[FMath::RandHelper(Libres.Num())] : 0;
}

int32 AVisitasJE::Esperando() const
{
	int32 N = 0;
	for (const FVisita& V : Visitas) N += V.Tipo == ETipo::Cocina && (V.Fase == EFase::Entra || V.Fase == EFase::Espera);
	return N;
}

AVisitasJE::FVisita* AVisitasJE::Nueva(ETipo Tipo, EFase Fase)
{
	const int32 P = PlazaLibre();
	if (P == INDEX_NONE) return nullptr;
	FVisita V;
	V.Id = ++Turno;
	TArray<int32> Fuera = EnCarril;
	if (Tipo == ETipo::Terraza) for (int32 I = 0; I < UE_ARRAY_COUNT(Elenco); ++I) if (Humano(I)) Fuera.AddUnique(I);
	V.Quien = Elegir(Fuera);
	if (Tipo == ETipo::Terraza && Humano(V.Quien)) return nullptr;
	V.Plaza = P;
	V.Tipo = Tipo;
	V.Fase = Fase;
	V.Inicio = Hora();
	return &Visitas[Visitas.Add(V)];
}

void AVisitasJE::Pasar(FVisita& V, EFase Fase)
{
	V.Fase = Fase;
	V.Inicio = Hora();
}

AClienteNave* AVisitasJE::NuevoCuerpo(const TCHAR* Quien, const FVector& Donde)
{
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto* C = GetWorld()->SpawnActor<AClienteNave>(AClienteNave::StaticClass(), GetActorTransform().TransformPosition(Donde), GetActorRotation(), P);
	if (C) C->IniciarVisita(Tienda.Get(), Quien);
	return C;
}

void AVisitasJE::Borrar(FVisita& V)
{
	V.Coche.Quitar();
	if (V.Cuerpo.IsValid()) V.Cuerpo->Destroy();
	if (V.Animal.IsValid()) V.Animal->Destroy();
}

void AVisitasJE::Trazar(FVisita& V, TArray<FVector> Puntos)
{
	V.Ruta = MoveTemp(Puntos);
	V.Largo = 0;
	for (int32 I = 1; I < V.Ruta.Num(); ++I) V.Largo += FVector::Dist(V.Ruta[I - 1], V.Ruta[I]);
}

/** Del auto al paso de peatones que lleva a la puerta. */
TArray<FVector> AVisitasJE::DePuertaAuto(const FVisita& V) const
{
	const FVector Coche = LugarPlaza(V.Plaza);
	const FVector Pie = Coche + FRotator(0, 90, 0).RotateVector(V.Coche.Bajada());
	const float Calle = CallePlaza(V.Plaza);
	TArray<FVector> R = { Pie, FVector(Pie.X, Calle, 0), FVector(-4270, Calle, 0) };
	if (V.Plaza < 4) R.Add(FVector(-4270, 640, 0));
	R.Add(FVector(-3850, V.Plaza < 8 ? 60 : -60, 0));
	return R;
}

/** T: segundos desde que despega. La llegada recorre lo mismo al revés, con la nariz hacia la plataforma. */
FTransform AVisitasJE::Vuelo(const FVisita& V, float T, bool bLlega, float& Gas) const
{
	// Rumbos entre 45 y 112 grados: el planeta queda en 190 y las rocas grandes también, así que nadie vuela hacia allá.
	FRandomStream Azar(V.Id * 7919 + (bLlega ? 31 : 0));
	const float Az = Azar.FRandRange(45.f, 112.f), El = Azar.FRandRange(9.f, 24.f), Curva = Azar.FRandRange(-1.f, 1.f);
	const FVector Dir = FRotator(0, Az, 0).Vector(), Lado = FRotator(0, Az + 90, 0).Vector();
	const double S = .5 * 862 * FMath::Square(FMath::Max(0.f, T - 2.2f));
	const double K = S / 60000;
	const FVector P = LugarPlaza(V.Plaza) + Dir * S + Lado * (Curva * 6000 * K * FMath::Sqrt(K)) + FVector(0, 0, 650 * Suave(0, 4.5, T) + S * FMath::Tan(FMath::DegreesToRadians(El)));
	const float W = Suave(.8, 3.6, T), Lejos = Suave(2.4, 5.5, T);
	const float Falta = FMath::FindDeltaAngleDegrees(90.f, bLlega ? Az + 180.f : Az);
	const float Pend = bLlega ? -El * .7f * Lejos + 7.f * FMath::Sin(PI * Suave(1.2, 5.5, T)) : (El + 4.f) * Lejos;
	const float Banca = FMath::Clamp(Falta * .16f, -16.f, 16.f) * FMath::Sin(PI * W) * (bLlega ? -1.f : 1.f);
	Gas = bLlega ? .22f + .35f * Lejos : .3f * Suave(0, .6, T) + .7f * Lejos;
	return FTransform(FRotator(Pend, 90.f + Falta * W, Banca), P, FVector(FMath::Clamp(1.0 - (S - 50000) / 10000, .01, 1.)));
}

void AVisitasJE::AlSuelo(FVisita& V)
{
	const FTransform Marco = GetActorTransform();
	for (int32 I = 0; I < 2; ++I)
	{
		AClienteNave* Q = I ? V.Animal.Get() : V.Cuerpo.Get();
		if (!Q) continue;
		if (Q->GetAttachParentActor()) Q->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		Q->Posar(nullptr);
		// El auto se encoge a lo lejos y se inclina: quien baja recupera su tamaño y queda derecho.
		Q->SetActorScale3D(FVector::OneVector);
		Q->SetActorLocationAndRotation(Marco.TransformPosition(LugarPlaza(V.Plaza) + FRotator(0, 90, 0).RotateVector(V.Coche.Bajada(I == 1))),
			FRotator(0, Q->GetActorRotation().Yaw, 0));
	}
}

int32 AVisitasJE::MedirPies()
{
	int32 Malos = 0;
#if !UE_BUILD_SHIPPING
	FCollisionQueryParams Q(SCENE_QUERY_STAT(PiesVisita), false, this);
	for (const FVisita& V : Visitas) for (AActor* A : { (AActor*)V.Cuerpo.Get(), (AActor*)V.Animal.Get() }) if (A) Q.AddIgnoredActor(A);
	for (const FVisita& V : Visitas)
	{
		// En el auto, a medio salto o en su asiento los pies no tocan el suelo.
		if (V.Vista != int32(V.Fase) || V.Fase <= EFase::Baja || V.Fase == EFase::Come || V.Fase == EFase::Sube || V.Fase == EFase::Sale) continue;
		if (Hora() - V.Inicio < .6) continue;
		for (int32 I = 0; I < 2; ++I)
		{
			const AClienteNave* C = I ? V.Animal.Get() : V.Cuerpo.Get();
			if (!C) continue;
			const FVector P = C->GetActorLocation();
			FHitResult H;
			if (!GetWorld()->LineTraceSingleByObjectType(H, P + FVector(0, 0, 40), P - FVector(0, 0, 400), FCollisionObjectQueryParams(ECC_WorldStatic), Q) || H.bStartPenetrating) continue;
			++PiesMedidos;
			const float Hueco = P.Z - H.ImpactPoint.Z;
			if (FMath::Abs(Hueco) < 8.f && !C->GetAttachParentActor()) continue;
			++Malos;
			static TSet<int32> Anotados;
			bool bYa = false;
			Anotados.Add(V.Id * 64 + V.Vista * 2 + I, &bYa);
			if (!bYa) UE_LOG(LogTemp, Display, TEXT("PIES_MAL id=%d quien=%s mascota=%d fase=%d hueco=%.1f unido=%d en=%s suelo=%s"), V.Id, Nombre(V.Quien), I, V.Vista, Hueco,
				C->GetAttachParentActor() != nullptr, *GetActorTransform().InverseTransformPosition(P).ToCompactString(), *GetNameSafe(H.GetComponent()));
		}
	}
#endif
	return Malos;
}

void AVisitasJE::AlEntrar(FVisita& V)
{
	const int32 Antes = V.Vista;
	V.Vista = int32(V.Fase);
	const bool EN = IdiomaJE::Ingles();
	const FVector Plaza = LugarPlaza(V.Plaza);
	if (!V.Coche.Cuerpo.IsValid())
	{
		V.Coche = FCocheJE::Crear(this, V.Quien);
		V.Coche.Colocar(Plaza, FRotator(0, 90, 0));
	}
	const bool bDentroAuto = V.Fase == EFase::Llega || V.Fase == EFase::Baja || V.Fase == EFase::Sale;
	const bool bNuevo = !V.Cuerpo.IsValid();
	if (bNuevo)
	{
		V.Cuerpo = NuevoCuerpo(Nombre(V.Quien), DePuertaAuto(V)[0]);
		if (const TCHAR* M = Mascota(V.Quien)) V.Animal = NuevoCuerpo(M, DePuertaAuto(V)[0] + FVector(0, -80, 0));
		if (bDentroAuto) { V.Coche.Sentar(V.Cuerpo.Get()); V.Coche.Sentar(V.Animal.Get(), true); }
	}
	AClienteNave* C = V.Cuerpo.Get();
	if (!C) return;
	if (bRegistro) UE_LOG(LogTemp, Display, TEXT("VISITA_FASE id=%d quien=%s tipo=%d fase=%d plaza=%d sitio=%d hora=%.1f"), V.Id, Nombre(V.Quien), int32(V.Tipo), V.Vista, V.Plaza, V.Sitio, Hora());
	// Con un tirón de la imagen, o si nadie miraba, la bajada pudo quedar a medias.
	const bool bAPie = V.Fase > EFase::Baja && V.Fase != EFase::Sube && V.Fase != EFase::Sale;
	if (bAPie && !bNuevo && (Antes <= int32(EFase::Baja) || C->GetAttachParentActor())) AlSuelo(V);
	auto Aqui = [this, C]() { return GetActorTransform().InverseTransformPosition(C->GetActorLocation()); };
	const FVector Sonido = GetActorTransform().TransformPosition(Plaza + FVector(0, 0, 100));
	if (V.Fase > EFase::Cola) C->FinPedido();
	FVector Silla = FVector::ZeroVector, Pie = FVector::ZeroVector;
	float Rumbo = 0;
	switch (V.Fase)
	{
	case EFase::Baja:
	case EFase::Sube:
		AudioJE::Mundo(this, TEXT("Cabina_Puerta"), Sonido, .3f);
		if (V.Fase == EFase::Sube) C->Posar(nullptr);
		break;
	case EFase::Entra:
		C->Posar(nullptr);
		{
			TArray<FVector> R = DePuertaAuto(V);
			R.Add(LugarEspera(V.Sitio) + FVector(-90, 0, 0));
			R.Add(LugarEspera(V.Sitio));
			Trazar(V, R);
		}
		if (V.Id % 3 == 0) C->Decir(EN ? TEXT("I'm starving!") : TEXT("¡Qué hambre!"), 2.5f);
		break;
	case EFase::Espera:
		C->Posar(nullptr);
		if (bNuevo) C->SetActorLocation(GetActorTransform().TransformPosition(LugarEspera(V.Sitio)));
		break;
	case EFase::Cola:
		C->Posar(nullptr);
		break;
	case EFase::Festeja:
		if (Tienda.IsValid()) Tienda->ServirPlato(C, V.Plato);
		break;
	case EFase::VaMesa:
	{
		LugarSitio(V.Sitio, Silla, Rumbo, Pie);
		C->Posar(nullptr);
		TArray<FVector> R;
		if (V.Tipo == ETipo::Terraza)
		{
			R = DePuertaAuto(V);
			R.Pop();
			if (V.Plaza >= 8) R.Add(FVector(-4270, 640, 0));
			R.Add(FVector(-3790, 640, 0));
		}
		else
		{
			R.Add(bNuevo ? Caja : Aqui());
			R.Add(FVector(R[0].X - 40, -640, 3));
			if (V.Sitio >= SitiosDentro) R.Append({ FVector(-1200, -640, 3), FVector(-2120, 0, 3), FVector(-2700, 0, 0), FVector(-2800, 640, 0) });
			else if (V.Sitio >= 6) R.Append({ FVector(-700, -640, 3), FVector(-700, 640, 3), FVector(Pie.X, 640, 3) });
			else R.Add(FVector(Pie.X, -640, 3));
		}
		if (V.Sitio >= SitiosDentro)
		{
			// Rodea la mesa por fuera de los taburetes, por el lado corto.
			const FVector Mesa = Silla + FRotator(0, Rumbo, 0).Vector() * 96;
			const FVector D0 = (R.Last() - Mesa).GetSafeNormal2D();
			const float Desde = D0.Rotation().Yaw, Giro = FMath::FindDeltaAngleDegrees(Desde, Rumbo + 180.f);
			for (float A = 0; A < FMath::Abs(Giro) - 1; A += 35) R.Add(FVector(Mesa.X, Mesa.Y, 0) + FRotator(0, Desde + FMath::Sign(Giro) * A, 0).Vector() * 176);
		}
		R.Add(Pie);
		Trazar(V, R);
		// Quien viene a la terraza trae su comida del auto.
		if (V.Tipo == ETipo::Terraza || bNuevo) C->Llevar(ACocinaViva::Comida(DeQue(V)));
		break;
	}
	case EFase::Come:
		LugarSitio(V.Sitio, Silla, Rumbo, Pie);
		if (bNuevo) C->SetActorLocation(GetActorTransform().TransformPosition(Pie));
		// Los tres primeros platos de la carta vienen en vaso, y el 2 es otra copa del mismo jugo.
		C->Posar(DeQue(V) < 4 ? TEXT("Beber") : TEXT("Comer"));
		if (Tienda.IsValid()) Tienda->PonerEnMesa(C, DeQue(V), GetActorTransform().TransformPosition(Silla + FRotator(0, Rumbo, 0).Vector() * (V.Sitio < SitiosDentro ? 44 : 50) + FVector(0, 0, 78)));
		break;
	case EFase::Vuelve:
	{
		C->Posar(nullptr);
		C->SoltarPlato();
		TArray<FVector> R;
		const bool Mesa = V.Sitio < NumSitios;
		if (Mesa) LugarSitio(V.Sitio, Silla, Rumbo, Pie);
		R.Add(bNuevo && Mesa ? Silla : Aqui());
		if (Mesa) R.Add(Pie);
		const FVector P = R.Last();
		if (Mesa && V.Sitio >= SitiosDentro)
		{
			const FVector Centro = Silla + FRotator(0, Rumbo, 0).Vector() * 96, Meta(-3790, 640, 0);
			const float Desde = Rumbo + 180.f, Giro = FMath::FindDeltaAngleDegrees(Desde, float((Meta - Centro).Rotation().Yaw));
			for (float A = 35; A < FMath::Abs(Giro); A += 35) R.Add(FVector(Centro.X, Centro.Y, 0) + FRotator(0, Desde + FMath::Sign(Giro) * A, 0).Vector() * 176);
			R.Add(Meta);
			if (V.Plaza >= 4) R.Add(FVector(-4000, 300, 0));
		}
		else if (P.X > -2500)
		{
			if (Mesa && V.Sitio >= 6) R.Append({ FVector(P.X, 640, 3), FVector(-1900, 200, 3) });
			else if (Mesa) R.Add(FVector(P.X, -640, 3));
			else if (P.X > -1100) R.Append({ FVector(P.X, -640, 3), FVector(-1200, -640, 3) });
			R.Append({ FVector(-2120, 65, 3), FVector(-2700, 40, 0) });
		}
		else R.Add(FVector(-2900, 100, 0));
		TArray<FVector> Al = DePuertaAuto(V);
		if (Mesa && V.Sitio >= SitiosDentro && V.Plaza < 4) Al.Pop();
		for (int32 I = Al.Num() - 1; I >= 0; --I) R.Add(Al[I]);
		Trazar(V, R);
		if (!Mesa) C->Decir(EN ? TEXT("I'm leaving!") : TEXT("¡Me voy!"), 3.f);
		else if (V.Id % 2) C->Decir(EN ? TEXT("That was tasty!") : TEXT("¡Qué rico!"), 2.5f);
		break;
	}
	case EFase::Sale:
		V.Coche.Sentar(C);
		V.Coche.Sentar(V.Animal.Get(), true);
		AudioJE::Mundo(this, TEXT("Cabina_Despegue"), Sonido, .22f);
		if (V.Id % 3 == 1) C->Decir(EN ? TEXT("See you!") : TEXT("¡Hasta luego!"), 2.5f);
		break;
	case EFase::Libre:
	{
		TArray<FVector> Ida = DePuertaAuto(V);
		for (FVector& P : Ida) P = GetActorTransform().TransformPosition(P);
		TArray<FVector> Vuelta = Ida;
		Algo::Reverse(Vuelta);
		C->Soltar(V.Prefiere, V.bEncargo, Ida, Vuelta);
		break;
	}
	default: break;
	}
}

void AVisitasJE::Mover(FVisita& V, float Dt)
{
	if (V.Vista != int32(V.Fase)) AlEntrar(V);
	AClienteNave* C = V.Cuerpo.Get();
	if (!C) return;
	const double Ahora = Hora();
	const float T = FMath::Max(0., Ahora - V.Inicio);
	const FTransform Marco = GetActorTransform();
	const FVector Plaza = LugarPlaza(V.Plaza);
	const bool bVuela = (V.Fase == EFase::Llega && T < Vuela) || V.Fase == EFase::Sale;
	if (bVuela)
	{
		float Gas;
		const bool bLlega = V.Fase == EFase::Llega;
		const FTransform F = Vuelo(V, bLlega ? Vuela - T : T, bLlega, Gas);
		V.Coche.Colocar(F.GetLocation(), F.Rotator(), F.GetScale3D().X);
		V.Coche.Empuje(Gas, Ahora + V.Id, Dt);
		if (bLlega && T > Vuela - 3.f && T - Dt <= Vuela - 3.f) AudioJE::Mundo(this, TEXT("Cabina_Aterrizar"), Marco.TransformPosition(Plaza), .2f);
	}
	else
	{
		V.Coche.Colocar(Plaza + FVector(0, 0, 2.f * FMath::Sin(Ahora * 1.6 + V.Id * 2)), FRotator(0, 90, .5f * FMath::Sin(Ahora * 1.1 + V.Id)));
		V.Coche.Empuje(V.Fase == EFase::Sube && T > 1.6f ? .15f : 0.f, Ahora + V.Id, Dt);
	}
	V.Coche.Abrir(V.Fase == EFase::Baja || V.Fase == EFase::Sube ? Suave(0, .5, T) * (1 - Suave(1.5, 2.1, T)) : 0.f);

	auto Girar = [C, Dt, this](float Yaw, float Rapido) { C->SetActorRotation(FRotator(0, FMath::RInterpTo(C->GetActorRotation(), FRotator(0, GetActorRotation().Yaw + Yaw, 0), Dt, Rapido).Yaw, 0)); };
	if ((V.Fase == EFase::Baja || V.Fase == EFase::Sube) && V.Coche.Cuerpo.IsValid())
	{
		// Salto por encima de la puerta. La mascota sale después y sube antes.
		const FTransform Auto = V.Coche.Cuerpo->GetComponentTransform();
		const bool Baja = V.Fase == EFase::Baja;
		for (int32 I = 0; I < 2; ++I)
		{
			AClienteNave* Q = I ? V.Animal.Get() : C;
			if (!Q) continue;
			const float A = Baja ? (I ? .85f : .45f) : (I ? .35f : .75f);
			const float K = Suave(A, A + .65f, T);
			const bool EnAuto = Baja ? K <= 0 : K >= 1;
			if (EnAuto) { if (!Q->GetAttachParentActor()) { Q->SoltarPlato(); V.Coche.Sentar(Q, I == 1); } continue; }
			if (Q->GetAttachParentActor()) { Q->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform); Q->Posar(nullptr); }
			const FVector Dentro = Auto.TransformPosition(I ? Fichas[V.Coche.Modelo].Mascota : V.Coche.Asiento() - FVector(0, 0, 53));
			const FVector Fuera = Marco.TransformPosition(Plaza + FRotator(0, 90, 0).RotateVector(V.Coche.Bajada(I == 1)));
			const float U = Baja ? K : 1 - K;
			Q->SetActorLocation(FMath::Lerp(Dentro, Fuera, U) + FVector(0, 0, (V.Coche.Modelo == Avispa ? 45.f : 112.f) * 4 * U * (1 - U)));
			const float Yaw = GetActorRotation().Yaw + (Baja == (V.Coche.Bajada().Y > 0) ? 180.f : 0.f);
			Q->SetActorRotation(FRotator(0, FMath::RInterpTo(Q->GetActorRotation(), FRotator(0, Yaw, 0), Dt, 9.f).Yaw, 0));
		}
		return;
	}
	if (V.Ruta.Num() > 1 && (V.Fase == EFase::Entra || V.Fase == EFase::VaMesa || V.Fase == EFase::Vuelve))
	{
		float Queda = T * C->Andar() * (V.Fase == EFase::Vuelve && V.Sitio >= NumSitios ? 1.35f : 1.f);
		int32 I = 1;
		for (; I < V.Ruta.Num() - 1; ++I)
		{
			const float L = FVector::Dist(V.Ruta[I - 1], V.Ruta[I]);
			if (Queda < L) break;
			Queda -= L;
		}
		const FVector Tramo = V.Ruta[I] - V.Ruta[I - 1];
		const float L = Tramo.Size();
		C->SetActorLocation(Marco.TransformPosition(L < 1 ? V.Ruta[I] : V.Ruta[I - 1] + Tramo * FMath::Min(1.f, Queda / L)));
		if (Tramo.Size2D() > 1) Girar(Tramo.Rotation().Yaw, 8.f);
	}
	else if (V.Fase == EFase::Espera)
	{
		// Avanza un lugar cada vez que alguien entra.
		const FVector Aqui = Marco.InverseTransformPosition(C->GetActorLocation()), Meta = LugarEspera(V.Sitio);
		if (FVector::Dist2D(Aqui, Meta) > 4)
		{
			C->SetActorLocation(Marco.TransformPosition(FMath::VInterpConstantTo(Aqui, Meta, Dt, 120.f)));
			Girar((Meta - Aqui).Rotation().Yaw, 7.f);
		}
		else Girar(-90, 5.f);
	}
	else if (V.Fase == EFase::Come)
	{
		FVector Silla, Pie;
		float Rumbo;
		LugarSitio(V.Sitio, Silla, Rumbo, Pie);
		C->SetActorLocation(Marco.TransformPosition(FMath::Lerp(Pie, Silla, Suave(0, .55, T))));
		Girar(Rumbo, 9.f);
	}
	Seguir(V, Dt);
}

/** La mascota va detrás de su dueño; mientras come, se echa junto a la mesa. */
void AVisitasJE::Seguir(FVisita& V, float Dt)
{
	AClienteNave *C = V.Cuerpo.Get(), *M = V.Animal.Get();
	if (!C || !M || M->GetAttachParentActor() || C->GetAttachParentActor()) return;
	const FVector Aqui = M->GetActorLocation();
	FVector Meta = C->GetActorLocation() + C->GetActorRotation().RotateVector(FVector(-62, V.Id % 2 ? 58 : -58, 0));
	if (V.Fase == EFase::Come)
	{
		FVector Silla, Pie;
		float Rumbo;
		LugarSitio(V.Sitio, Silla, Rumbo, Pie);
		Meta = GetActorTransform().TransformPosition(Pie + (V.Sitio < SitiosDentro ? FVector(0, V.Sitio < 6 ? 60 : -60, 0) : FVector::ZeroVector));
	}
	const float Falta = FVector::Dist2D(Aqui, Meta);
	if (Falta > 1500) { M->SetActorLocation(Meta); return; }
	if (Falta < 16) return;
	const FVector P = FMath::VInterpConstantTo(Aqui, Meta, Dt, FMath::Clamp(Falta * 3.f, 30.f, 420.f));
	M->SetActorLocation(P);
	if (Falta > 24) M->SetActorRotation(FRotator(0, FMath::RInterpTo(M->GetActorRotation(), (Meta - Aqui).Rotation(), Dt, 8.f).Yaw, 0));
}

// ---------- Los jugadores también se sientan ----------

int32 AVisitasJE::SillaDe(const ACharacter* C) const
{
	for (const FSentado& S : Sentados) if (C && S.Quien.Get() == C) return S.Sitio;
	return INDEX_NONE;
}

int32 AVisitasJE::SillaCerca(const ACharacter* C) const
{
	if (!C) return INDEX_NONE;
	const FVector Aqui = GetActorTransform().InverseTransformPosition(C->GetActorLocation());
	int32 Mejor = INDEX_NONE;
	double Cerca = 135;
	for (int32 I = 0; I < NumSitios; ++I)
	{
		FVector Silla, Pie;
		float Rumbo;
		LugarSitio(I, Silla, Rumbo, Pie);
		const double D = FVector::Dist2D(Aqui, Silla);
		if (D >= Cerca || FMath::Abs(Aqui.Z - Silla.Z - 95) > 90) continue;
		// Un cliente que ya va hacia allá la tiene apartada.
		if (Sentados.ContainsByPredicate([I](const FSentado& S) { return S.Sitio == I && S.Quien.IsValid(); }) ||
			Visitas.ContainsByPredicate([I](const FVisita& V) { return (V.Fase == EFase::VaMesa || V.Fase == EFase::Come) && V.Sitio == I; })) continue;
		Mejor = I;
		Cerca = D;
	}
	return Mejor;
}

FVector AVisitasJE::PieDeSilla(int32 Sitio) const
{
	FVector Silla, Pie;
	float Rumbo;
	LugarSitio(FMath::Clamp(Sitio, 0, NumSitios - 1), Silla, Rumbo, Pie);
	return GetActorTransform().TransformPosition(Pie);
}

bool AVisitasJE::Sentar(ACharacter* C, int32 Sitio)
{
	auto* K = C ? C->FindComponentByClass<UKitFilo>() : nullptr;
	auto* Anim = C ? C->GetMesh()->GetAnimInstance() : nullptr;
	if (!K || !Anim || K->bPasajero || K->EstaMuerto() || Sitio < 0 || Sitio >= NumSitios) return false;
	auto* Clip = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Personajes/Siro/Gesto_Pasajero.Gesto_Pasajero"));
	auto* Gesto = Clip ? Anim->PlaySlotAnimationAsDynamicMontage(Clip, TEXT("DefaultSlot"), .25f, .18f, 1.f, 9999) : nullptr;
	if (!Gesto) return false;
	FVector Silla, Pie;
	float Rumbo;
	LugarSitio(Sitio, Silla, Rumbo, Pie);
	auto* Mov = C->GetCharacterMovement();
	Mov->StopMovementImmediately();
	Mov->DisableMovement();
	// Con el centro del cuerpo a esta altura, la cadera del gesto queda sobre el cojín (53 cm).
	const FVector Donde = GetActorTransform().TransformPosition(Silla + FVector(0, 0, 95));
	C->SetActorLocationAndRotation(Donde, FRotator(0, GetActorRotation().Yaw + Rumbo, 0), false, nullptr, ETeleportType::TeleportPhysics);
	K->bPasajero = true;
	Sentados.Add({ C, Sitio, Donde, Gesto });
	AudioJE::Mundo(this, TEXT("Objetos_Colocar"), Donde, .25f);
	UE_LOG(LogTemp, Display, TEXT("SILLA sentado sitio=%d red=%d"), Sitio, int32(GetNetMode()));
	return true;
}

void AVisitasJE::Levantar(ACharacter* C)
{
	for (int32 I = Sentados.Num() - 1; I >= 0; --I) if (Sentados[I].Quien.Get() == C) Soltar(I, true);
}

void AVisitasJE::Soltar(int32 I, bool bMover)
{
	const FSentado S = Sentados[I];
	Sentados.RemoveAt(I);
	ACharacter* C = S.Quien.Get();
	if (!C) return;
	if (auto* K = C->FindComponentByClass<UKitFilo>()) K->bPasajero = false;
	if (auto* Anim = C->GetMesh()->GetAnimInstance(); Anim && S.Gesto.IsValid()) Anim->Montage_Stop(.18f, S.Gesto.Get());
	if (bMover)
	{
		FVector Silla, Pie;
		float Rumbo;
		LugarSitio(S.Sitio, Silla, Rumbo, Pie);
		Pie = GetActorTransform().TransformPosition(FVector(Pie.X, Pie.Y, Silla.Z + C->GetSimpleCollisionHalfHeight() + 4));
		if (!C->TeleportTo(Pie, C->GetActorRotation())) C->SetActorLocation(Pie, false, nullptr, ETeleportType::TeleportPhysics);
	}
	auto* Mov = C->GetCharacterMovement();
	Mov->StopMovementImmediately();
	if (Mov->MovementMode == MOVE_None) Mov->SetMovementMode(MOVE_Falling);
	UE_LOG(LogTemp, Display, TEXT("SILLA de_pie sitio=%d movido=%d red=%d"), S.Sitio, bMover, int32(GetNetMode()));
}

void AVisitasJE::CuidarSillas()
{
	for (int32 I = Sentados.Num() - 1; I >= 0; --I)
	{
		const ACharacter* C = Sentados[I].Quien.Get();
		const auto* K = C ? C->FindComponentByClass<UKitFilo>() : nullptr;
		if (!K || K->EstaMuerto() || !K->bPasajero || FVector::Dist(C->GetActorLocation(), Sentados[I].Donde) > 60) Soltar(I, false);
	}
}

void AVisitasJE::Decidir(float Dt, bool bAbierto)
{
	const double Ahora = Hora();
	if (!bSembrado)
	{
		// Al llegar ya hay ambiente: dos en la puerta y alguien en la terraza.
		bSembrado = true;
		for (int32 I = 0; I < 2; ++I) if (auto* V = Nueva(ETipo::Cocina, EFase::Espera)) V->Sitio = I;
		if (auto* V = Nueva(ETipo::Terraza, EFase::Come)) V->Sitio = SitiosDentro + FMath::RandHelper(NumSitios - SitiosDentro);
		ProximaLlegada = Ahora + 4;
		ProximaTerraza = Ahora + 18;
	}
	for (int32 I = 0; I < Visitas.Num(); ++I)
	{
		FVisita& V = Visitas[I];
		const float T = Ahora - V.Inicio;
		if (V.Vista != int32(V.Fase)) continue;
		const bool bLlego = T * (V.Cuerpo.IsValid() ? V.Cuerpo->Andar() : 200.f) * (V.Fase == EFase::Vuelve && V.Sitio >= NumSitios ? 1.35f : 1.f) >= V.Largo;
		switch (V.Fase)
		{
		case EFase::Llega: if (T >= Vuela) Pasar(V, EFase::Baja); break;
		case EFase::Baja:
			if (T < Puerta) break;
			if (V.Tipo == ETipo::Compra) Pasar(V, EFase::Libre);
			else if (V.Tipo == ETipo::Terraza) { V.Sitio = SitioLibre(true); Pasar(V, EFase::VaMesa); }
			else { V.Sitio = Esperando(); Pasar(V, EFase::Entra); }
			break;
		case EFase::Entra: if (bLlego) Pasar(V, EFase::Espera); break;
		case EFase::Festeja: if (T >= 1.45f) { V.Sitio = SitioLibre(V.Id % 3 == 0 && !Humano(V.Quien)); Pasar(V, EFase::VaMesa); } break;
		case EFase::VaMesa: if (bLlego) Pasar(V, EFase::Come); break;
		case EFase::Come: if (T >= 24 + V.Id % 9) Pasar(V, EFase::Vuelve); break;
		case EFase::Vuelve: if (bLlego) Pasar(V, EFase::Sube); break;
		case EFase::Libre: if (!V.Cuerpo.IsValid() || V.Cuerpo->Volvio()) Pasar(V, EFase::Sube); break;
		case EFase::Sube:
			// De uno en uno por el aire.
			if (T >= Puerta && Ahora >= ProximaSalida) { ProximaSalida = Ahora + 3.5; Pasar(V, EFase::Sale); }
			break;
		case EFase::Sale:
			if (T >= Vuela) { Borrar(V); Visitas.RemoveAt(I--); ++Terminadas; }
			break;
		default: break;
		}
	}
	if (Ahora < ProximaLlegada) return;
	int32 Camino = 0, Terrazas = 0, Libres = NumPlazas - Visitas.Num();
	for (const FVisita& V : Visitas)
	{
		Camino += V.Tipo == ETipo::Cocina && V.Fase <= EFase::Espera;
		Terrazas += V.Tipo == ETipo::Terraza;
	}
	if (Camino < (bAbierto ? 3 : 2) && Libres > 0) { Nueva(ETipo::Cocina, EFase::Llega); ProximaLlegada = Ahora + 3.5; }
	else if (Ahora > ProximaTerraza && Terrazas < 2 && Libres > 3)
	{
		Nueva(ETipo::Terraza, EFase::Llega);
		ProximaLlegada = Ahora + 3.5;
		ProximaTerraza = Ahora + FMath::FRandRange(22.f, 45.f);
	}
}

void AVisitasJE::Actualizar(float Dt, bool bDecide, bool bAbierto)
{
	// Lejos de la plataforma basta con unos pocos cuadros por segundo.
	Pendiente += Dt;
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const bool Cerca = Cam && FVector::DistSquared(GetActorTransform().InverseTransformPosition(Cam->GetCameraLocation()), FVector(-1900, -500, 0)) < FMath::Square(8200.);
	if (!Cerca && Pendiente < .2f) return;
#if !UE_BUILD_SHIPPING
	// -VisitasSalto=<segundos>: solo una actualización cada tanto, como con tirones largos o el jugador lejos.
	static float Salto = -1;
	if (Salto < 0) { Salto = 0; FParse::Value(FCommandLine::Get(), TEXT("VisitasSalto="), Salto); }
	if (Pendiente < Salto) return;
#endif
	Dt = Pendiente;
	Pendiente = 0;
	if (bDecide) Decidir(Dt, bAbierto);
	for (FVisita& V : Visitas) Mover(V, Dt);

	// Los autos estacionados chocan, salvo que alguien esté parado justo ahí.
	for (int32 I = 0; I < Topes.Num(); ++I)
	{
		const FVisita* V = Visitas.FindByPredicate([I](const FVisita& X) { return X.Plaza == I && X.Fase != EFase::Llega && X.Fase != EFase::Sale; });
		const bool Puesto = Topes[I]->GetCollisionEnabled() != ECollisionEnabled::NoCollision;
		if (!V) { if (Puesto) Topes[I]->SetCollisionEnabled(ECollisionEnabled::NoCollision); continue; }
		if (Puesto) continue;
		bool Alguien = false;
		for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
			if (const APawn* P = It->IsValid() ? (*It)->GetPawn() : nullptr)
			{
				const FVector L = GetActorTransform().InverseTransformPosition(P->GetActorLocation()) - LugarPlaza(I);
				Alguien |= FMath::Abs(L.X) < 155 && FMath::Abs(L.Y) < 275 && L.Z < 240;
			}
		if (!Alguien) Topes[I]->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
}

// ---------- Fila de la cocina ----------

bool AVisitasJE::HayListo() const
{
	return Visitas.ContainsByPredicate([](const FVisita& V) { return V.Tipo == ETipo::Cocina && V.Fase == EFase::Espera; });
}

AClienteNave* AVisitasJE::EnCola(int32 Plato, bool bDecide)
{
	for (FVisita& V : Visitas) if (V.Fase == EFase::Cola && V.Plato == Plato) return V.Cuerpo.Get();
	if (!bDecide) return nullptr;
	FVisita* Primero = nullptr;
	for (FVisita& V : Visitas)
		if (V.Tipo == ETipo::Cocina && V.Fase == EFase::Espera && (!Primero || V.Sitio < Primero->Sitio)) Primero = &V;
	if (Primero)
	{
		const uint8 Puesto = Primero->Sitio;
		for (FVisita& V : Visitas) if (V.Tipo == ETipo::Cocina && (V.Fase == EFase::Espera || V.Fase == EFase::Entra) && V.Sitio > Puesto) { --V.Sitio; if (V.Fase == EFase::Entra && V.Ruta.Num() > 1) { V.Ruta.Last() = LugarEspera(V.Sitio); } }
	}
	else Primero = Nueva(ETipo::Cocina, EFase::Cola); // una fila guardada: su auto ya está estacionado
	if (!Primero) return nullptr;
	Primero->Plato = Plato;
	Primero->Sitio = 255;
	Pasar(*Primero, EFase::Cola);
	AlEntrar(*Primero);
	return Primero->Cuerpo.Get();
}

void AVisitasJE::Despedir(const TArrayView<const int32>& Presentes, bool bServido)
{
	for (FVisita& V : Visitas)
		if (V.Fase == EFase::Cola && !Presentes.Contains(int32(V.Plato)))
		{
			Pasar(V, bServido ? EFase::Festeja : EFase::Vuelve);
			bServido = false;
		}
}

int32 AVisitasJE::QuienPidio(int32 Plato) const
{
	for (const FVisita& V : Visitas) if (V.Fase == EFase::Cola && V.Plato == Plato) return V.Quien;
	return 0;
}

AClienteNave* AVisitasJE::Ver(int32 Id, int32& Fase) const
{
	for (const FVisita& V : Visitas) if (V.Id == Id) { Fase = int32(V.Fase); return V.Cuerpo.Get(); }
	return nullptr;
}

bool AVisitasJE::Festejando() const
{
	return Visitas.ContainsByPredicate([](const FVisita& V) { return V.Fase == EFase::Festeja; });
}

// ---------- Compradores ----------

AClienteNave* AVisitasJE::NuevaCompra(const FString& Prefiere, bool bEncargo)
{
	// El primer comprador ya estaba estacionado cuando abre la tienda: así no hay que esperar su vuelo.
	static_assert(int32(EFase::Llega) == 0);
	FVisita* V = Nueva(ETipo::Compra, bHuboCompra ? EFase::Llega : EFase::Baja);
	bHuboCompra = true;
	if (!V) return nullptr;
	V->Prefiere = Prefiere;
	V->bEncargo = bEncargo;
	AlEntrar(*V);
	return V->Cuerpo.Get();
}

int32 AVisitasJE::Compras() const
{
	int32 N = 0;
	for (const FVisita& V : Visitas) N += V.Tipo == ETipo::Compra && (V.Fase == EFase::Llega || V.Fase == EFase::Baja || V.Fase == EFase::Libre);
	return N;
}

// ---------- Partida en línea ----------

TArray<FVector4> AVisitasJE::Estado() const
{
	TArray<FVector4> R;
	for (const FVisita& V : Visitas) R.Add(FVector4(V.Id, V.Quien + 64 * int32(V.Fase) + 1024 * V.Plaza + 16384 * int32(V.Tipo), V.Sitio + 256 * V.Plato, V.Inicio));
	return R;
}

void AVisitasJE::Reflejar(const TArray<FVector4>& Datos)
{
	for (int32 I = Visitas.Num() - 1; I >= 0; --I)
		if (!Datos.ContainsByPredicate([this, I](const FVector4& D) { return int32(D.X) == Visitas[I].Id; }))
		{
			Borrar(Visitas[I]);
			Visitas.RemoveAt(I);
			++Terminadas;
		}
	for (const FVector4& D : Datos)
	{
		FVisita* V = Visitas.FindByPredicate([&D](const FVisita& X) { return X.Id == int32(D.X); });
		if (!V) { V = &Visitas[Visitas.AddDefaulted()]; V->Id = int32(D.X); }
		const int32 Y = int32(D.Y), Z = int32(D.Z);
		V->Quien = Y % 64;
		V->Fase = EFase(Y / 64 % 16);
		V->Plaza = Y / 1024 % 16;
		V->Tipo = ETipo(Y / 16384);
		V->Sitio = Z % 256;
		V->Plato = Z / 256;
		V->Inicio = D.W;
	}
}
