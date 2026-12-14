#include "MuestraVendible.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AMuestraVendible::AMuestraVendible()
{
	PrimaryActorTick.bCanEverTick = false;

	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	RootComponent = Malla;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Esfera(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (Esfera.Succeeded())
	{
		Malla->SetStaticMesh(Esfera.Object);
	}
	Malla->SetWorldScale3D(FVector(0.35f));
	Malla->SetCollisionProfileName(TEXT("PhysicsActor"));
	Malla->SetSimulatePhysics(true);
	Malla->SetMassOverrideInKg(NAME_None, 8.f, true);
}

void AMuestraVendible::Configurar(const FString& InNombre, int32 InValor, UStaticMesh* Forma, UMaterialInterface* Material, const FVector& Escala, bool bInVivo)
{
	Nombre = InNombre;
	Valor = InValor;
	ValorBase = InValor;
	bVivo = bInVivo;
	EscalaBase = Escala;
	if (Forma)
	{
		Malla->SetStaticMesh(Forma);
	}
	if (Material)
	{
		Malla->SetMaterial(0, Material);
	}
	Malla->SetWorldScale3D(Escala);
}

void AMuestraVendible::Recoger(AActor* Portador)
{
	if (!Portador)
	{
		return;
	}
	bCargada = true;
	bEnJaula = false;
	Malla->SetSimulatePhysics(false);
	Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AttachToActor(Portador, FAttachmentTransformRules::KeepWorldTransform);
	// Delante del pecho del personaje.
	SetActorRelativeLocation(FVector(70.f, 0.f, 20.f));
	SetActorRelativeRotation(FRotator::ZeroRotator);
}

void AMuestraVendible::Soltar(const FVector& Donde)
{
	bCargada = false;
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorLocation(Donde);
	Malla->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Malla->SetSimulatePhysics(true);
}

void AMuestraVendible::Encerrar(USceneComponent* Donde, const FVector& Posicion)
{
	bCargada = false;
	bEnJaula = true;
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Malla->SetSimulatePhysics(false);
	Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (Donde)
	{
		AttachToComponent(Donde, FAttachmentTransformRules::KeepWorldTransform);
	}
	SetActorLocation(Posicion);
	SetActorRotation(FRotator::ZeroRotator);
}
