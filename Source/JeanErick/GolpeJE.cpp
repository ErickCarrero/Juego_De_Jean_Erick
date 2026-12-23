#include "GolpeJE.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr float VidaHalo = .085f;
	constexpr int32 MaxEstallidos = 14;
	TArray<TWeakObjectPtr<AChispasJE>> GEstallidos;
}

AChispasJE::AChispasJE()
{
	PrimaryActorTick.bCanEverTick = true;
	Malla = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Chispas"));
	Malla->SetMobility(EComponentMobility::Movable);
	Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Malla->SetCastShadow(false);
	Malla->SetCanEverAffectNavigation(false);
	SetRootComponent(Malla);
}

AChispasJE* AChispasJE::Crear(UWorld* World, const FVector& Donde, const FVector& Dir, const FLinearColor& Color, int32 Cuantas, float Fuerza)
{
	UStaticMesh* Esfera = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UMaterialInterface* Luz = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Personajes/Golpes/M_Chispa.M_Chispa"));
	if (!World || !Esfera || !Luz || Cuantas <= 0) return nullptr;
	// Un círculo de filos toca a varios enemigos a la vez: quitar el estallido más viejo.
	GEstallidos.RemoveAll([](const TWeakObjectPtr<AChispasJE>& C) { return !C.IsValid(); });
	if (GEstallidos.Num() >= MaxEstallidos)
	{
		GEstallidos[0]->Destroy();
		GEstallidos.RemoveAt(0);
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto* C = World->SpawnActor<AChispasJE>(AChispasJE::StaticClass(), Donde, FRotator::ZeroRotator, P);
	if (!C) return nullptr;
	GEstallidos.Add(C);
	auto* M = UMaterialInstanceDynamic::Create(Luz, C);
	M->SetVectorParameterValue(TEXT("Color"), Color);
	C->Malla->SetStaticMesh(Esfera);
	C->Malla->SetMaterial(0, M);
	C->Halo = 6.f + 4.f * Fuerza;
	const FVector Eje = Dir.IsNearlyZero() ? FVector::UpVector : Dir.GetSafeNormal();
	for (int32 I = 0; I < Cuantas; ++I)
	{
		FChispa& S = C->Chispas.AddDefaulted_GetRef();
		// Dos de cada tres se abren en corona alrededor del golpe, a los lados del que pega. El resto lo sigue.
		const FVector Corona = FVector::VectorPlaneProject(FMath::VRand(), Eje).GetSafeNormal();
		const FVector Rumbo = (I % 3 ? Corona + Eje * .35f + FVector::UpVector * .35f : FMath::VRandCone(Eje, .5f)).GetSafeNormal();
		S.Pos = Donde + Rumbo * FMath::FRandRange(3.f, 13.f);
		S.Vel = Rumbo * FMath::FRandRange(430.f, 1150.f) * (.8f + .2f * Fuerza);
		S.Vida = FMath::FRandRange(.12f, .3f) + .035f * Fuerza;
		S.Grosor = FMath::FRandRange(.55f, 1.35f) * (.85f + .15f * Fuerza);
	}
	C->Puestos.Init(FTransform(FQuat::Identity, Donde, FVector::ZeroVector), Cuantas + 1);
	C->Malla->AddInstances(C->Puestos, false, true);
	C->Tick(0.f);
	return C;
}

void AChispasJE::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, .05f);
	Edad += Dt;
	bool Queda = Edad < VidaHalo;
	const float H = FMath::Clamp(Edad / VidaHalo, 0.f, 1.f);
	Puestos[0].SetScale3D(FVector(Halo * (.55f + .75f * H) * (1.f - H * H) / 50.f));
	for (int32 I = 0; I < Chispas.Num(); ++I)
	{
		FChispa& S = Chispas[I];
		if (Edad >= S.Vida) { Puestos[I + 1].SetScale3D(FVector::ZeroVector); continue; }
		Queda = true;
		S.Vel *= FMath::Exp(-5.2f * Dt);
		S.Vel.Z -= 1150.f * Dt;
		S.Pos += S.Vel * Dt;
		const float Resto = 1.f - Edad / S.Vida;
		const float Largo = FMath::Clamp(S.Vel.Size() * .034f, 2.f, 30.f);
		Puestos[I + 1] = FTransform(S.Vel.ToOrientationQuat(), S.Pos, FVector(Largo * (.35f + .65f * Resto), S.Grosor * Resto, S.Grosor * Resto) / 50.f);
	}
	if (!Queda) { Destroy(); return; }
	Malla->BatchUpdateInstancesTransforms(0, Puestos, true, true, true);
}
