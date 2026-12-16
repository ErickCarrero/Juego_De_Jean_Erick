#include "SangreJE.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "CollisionQueryParams.h"
#include "EnemigoJE.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "InterfazJE.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr float GravedadSangre = 1300.f;
	constexpr float VidaManchaSangre = 9.f;
	/** Salpicaduras a la vez; al pasarse se quita la mas vieja. */
	constexpr int32 MaxSalpicaduras = 24;
	constexpr int32 DiscosPorMancha = 4;
	TArray<TWeakObjectPtr<ASangreJE>> GSalpicaduras;
}

ASangreJE::ASangreJE()
{
	PrimaryActorTick.bCanEverTick = true;
	Malla = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Gotas"));
	Malla->SetMobility(EComponentMobility::Movable);
	Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Malla->SetCastShadow(false);
	Malla->SetCanEverAffectNavigation(false);
	SetRootComponent(Malla);
	Manchas = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Manchas"));
	Manchas->SetMobility(EComponentMobility::Movable);
	Manchas->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Manchas->SetCastShadow(false);
	Manchas->SetCanEverAffectNavigation(false);
	Manchas->SetupAttachment(Malla);
}

ASangreJE* ASangreJE::Crear(const AActor* Herido, const FVector& Donde, const FVector& Dir, float Fuerza, const FLinearColor& Color)
{
	UWorld* World = Herido ? Herido->GetWorld() : nullptr;
	UStaticMesh* Esfera = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Disco = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!World || !Esfera || !Disco || !Material || Fuerza <= 0.f || !FOpcionesJE::Get().bSangre)
	{
		return nullptr;
	}
	GSalpicaduras.RemoveAll([](const TWeakObjectPtr<ASangreJE>& S) { return !S.IsValid(); });
	if (GSalpicaduras.Num() >= MaxSalpicaduras)
	{
		GSalpicaduras[0]->Destroy();
		GSalpicaduras.RemoveAt(0);
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ASangreJE* S = World->SpawnActor<ASangreJE>(ASangreJE::StaticClass(), Donde, FRotator::ZeroRotator, P);
	if (!S)
	{
		return nullptr;
	}
	GSalpicaduras.Add(S);
	S->Dueno = Herido;
	S->Malla->SetStaticMesh(Esfera);
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Material, S);
	M->SetVectorParameterValue(TEXT("Color"), Color);
	M->SetScalarParameterValue(TEXT("Roughness"), 0.4f);
	S->Malla->SetMaterial(0, M);
	S->Manchas->SetStaticMesh(Disco);
	// Las manchas van mates: planas y brillantes reflejarian la luz del techo y se verian blancas.
	UMaterialInstanceDynamic* Mate = UMaterialInstanceDynamic::Create(Material, S);
	Mate->SetVectorParameterValue(TEXT("Color"), Color * 0.8f);
	Mate->SetScalarParameterValue(TEXT("Roughness"), 1.f);
	S->Manchas->SetMaterial(0, Mate);

	const FVector Frente = Dir.IsNearlyZero() ? FVector::ForwardVector : Dir.GetSafeNormal();
	const FVector Lado = FVector::CrossProduct(FVector::UpVector, Frente).GetSafeNormal();
	const int32 Cuantas = FMath::Clamp(FMath::RoundToInt(6.f + 10.f * Fuerza), 8, 48);
	const float Empuje = 0.8f + 0.2f * FMath::Min(Fuerza, 3.f);
	for (int32 i = 0; i < Cuantas; ++i)
	{
		FGota& G = S->Gotas.AddDefaulted_GetRef();
		G.Pos = Donde + FMath::VRand() * 12.f;
		// Abanico: la mayoria sigue el golpe, algunas vuelven hacia el que pega; todas suben un poco antes de caer.
		G.Vel = (Frente * FMath::FRandRange(-0.45f, 1.f) + Lado * FMath::FRandRange(-0.9f, 0.9f) + FVector::UpVector * FMath::FRandRange(0.1f, 1.1f))
			* FMath::FRandRange(220.f, 480.f) * Empuje;
		if (i % 4 == 0)
		{
			// Estallido en el punto del golpe: gotas gordas que se encogen enseguida.
			G.Radio = FMath::FRandRange(6.f, 10.f) * Empuje;
			G.VidaAire = FMath::FRandRange(0.16f, 0.28f);
			G.Vel *= 0.6f;
		}
		else
		{
			G.Radio = FMath::FRandRange(1.2f, 3.4f) * Empuje;
		}
		const float Charco = FMath::Min(G.Radio * FMath::FRandRange(2.5f, 5.5f), 20.f);
		G.Mancha = FVector2D(Charco, Charco * FMath::FRandRange(0.55f, 1.f));
	}
	S->Puestos.Init(FTransform(FQuat::Identity, Donde, FVector::ZeroVector), Cuantas);
	S->Malla->AddInstances(S->Puestos, false, true);
	S->PuestosManchas.Init(S->Puestos[0], Cuantas * DiscosPorMancha);
	S->Manchas->AddInstances(S->PuestosManchas, false, true);
	S->Tick(0.f);
	return S;
}

void ASangreJE::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// Con un tiron de cuadros las gotas no deben atravesar el piso de golpe.
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Edad += Dt;
	FCollisionQueryParams Ignora(SCENE_QUERY_STAT(SangreJE), false, this);
	if (Dueno.IsValid())
	{
		Ignora.AddIgnoredActor(Dueno.Get());
	}
	bool bQueda = false;
	for (int32 i = 0; i < Gotas.Num(); ++i)
	{
		FGota& G = Gotas[i];
		FVector Escala = FVector::ZeroVector;
		if (G.Cayo < 0.f && Edad < G.VidaAire)
		{
			G.Vel.Z -= GravedadSangre * Dt;
			const FVector Nueva = G.Pos + G.Vel * Dt;
			FHitResult Toque;
			if (Dt > 0.f && GetWorld()->LineTraceSingleByChannel(Toque, G.Pos, Nueva, ECC_Visibility, Ignora) && !Cast<AEnemigoJE>(Toque.GetActor()))
			{
				G.Cayo = Edad;
				G.Pos = Toque.ImpactPoint + Toque.ImpactNormal * 0.12f;
				G.Giro = FRotationMatrix::MakeFromZX(Toque.ImpactNormal, G.Vel).ToQuat();
			}
			else
			{
				G.Pos = Nueva;
				G.Giro = G.Vel.ToOrientationQuat();
				// Estirada en la direccion en que vuela.
				const float Encoge = G.VidaAire < 1.f ? 1.f - Edad / G.VidaAire : 1.f;
				Escala = FVector(1.f + G.Vel.Size() / 220.f, 1.f, 1.f) * (G.Radio * Encoge / 50.f);
				bQueda = true;
			}
		}
		if (G.Cayo >= 0.f)
		{
			const float T = Edad - G.Cayo;
			if (T < VidaManchaSangre)
			{
				const float Crece = 0.4f + 0.6f * FMath::Clamp(T / 0.1f, 0.f, 1.f);
				const float Borra = FMath::Clamp((VidaManchaSangre - T) / 1.5f, 0.f, 1.f);
				const float Tam = Crece * Borra / 50.f;
				bQueda = true;
				// Un disco grande y tres chicos alrededor, distintos en cada mancha pero siempre los mismos.
				FRandomStream Azar(i * 7919 + Gotas.Num());
				for (int32 d = 0; d < DiscosPorMancha; ++d)
				{
					const float Angulo = Azar.FRandRange(0.f, 2.f * PI);
					const float Lejos = d == 0 ? 0.f : Azar.FRandRange(0.7f, 1.5f);
					const float Parte = d == 0 ? 1.f : Azar.FRandRange(0.22f, 0.6f);
					const FVector Aparte(FMath::Cos(Angulo) * Lejos * G.Mancha.X, FMath::Sin(Angulo) * Lejos * G.Mancha.Y, 0.03f * d);
					PuestosManchas[i * DiscosPorMancha + d] = FTransform(G.Giro, G.Pos + G.Giro.RotateVector(Aparte * Crece * Borra),
						FVector(G.Mancha.X * Parte * Tam, G.Mancha.Y * Parte * Tam, 0.001f));
				}
			}
			else
			{
				for (int32 d = 0; d < DiscosPorMancha; ++d)
				{
					PuestosManchas[i * DiscosPorMancha + d].SetScale3D(FVector::ZeroVector);
				}
			}
		}
		Puestos[i] = FTransform(G.Giro, G.Pos, Escala);
	}
	if (!bQueda)
	{
		Destroy();
		return;
	}
	Malla->BatchUpdateInstancesTransforms(0, Puestos, true, true, true);
	Manchas->BatchUpdateInstancesTransforms(0, PuestosManchas, true, true, true);
}
