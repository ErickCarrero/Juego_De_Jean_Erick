#pragma once
#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/Actor.h"

// Agrupa por malla durante el montaje. Los soportes físicos permanecen en los actores originales.
namespace Distrito
{
template<class T> inline T* Bestia(const FString& Nombre)
{
	return LoadObject<T>(nullptr,*FString::Printf(TEXT("/Game/Fauna/Bestias/%s.%s"),*Nombre,*Nombre));
}
template<class T> inline T* Fauna(const FString& Nombre)
{
	return LoadObject<T>(nullptr,*FString::Printf(TEXT("/Game/Fauna/%s.%s"),*Nombre,*Nombre));
}
inline UStaticMesh* Buscar(const TCHAR* Nombre)
{
	const FString Ruta=FString::Printf(TEXT("/Game/Distrito/%sSM_D_%s.SM_D_%s"),FCString::Strncmp(Nombre,TEXT("F9"),2)==0 ? TEXT("Forja/") : TEXT(""),Nombre,Nombre);
	return LoadObject<UStaticMesh>(nullptr,*Ruta);
}
struct FKit
{
	AActor* Padre;
	TMap<FString,UStaticMesh*> Modelos;
	TMap<UStaticMesh*,TArray<FTransform>> Grupos;
	explicit FKit(AActor* En) : Padre(En) {}
	bool Preparar(std::initializer_list<const TCHAR*> Nombres)
	{
		for(const TCHAR* N:Nombres)
		{
			UStaticMesh* M=Buscar(N);
			if(!M) return false;
			Modelos.Add(N,M);
		}
		return true;
	}
	void Poner(const TCHAR* Nombre,FVector P,float Giro=0.f,FVector Escala=FVector::OneVector)
	{
		Grupos.FindOrAdd(Modelos.FindChecked(Nombre)).Emplace(FRotator(0,Giro,0),P,Escala);
	}
	void Montar()
	{
		int32 Total=0;
		for(auto& Par:Grupos)
		{
			auto* C=NewObject<UInstancedStaticMeshComponent>(Padre);
			C->SetupAttachment(Padre->GetRootComponent());
			C->SetMobility(EComponentMobility::Movable);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetGenerateOverlapEvents(false);
			C->SetCanEverAffectNavigation(false);
			C->SetStaticMesh(Par.Key);
			const FString NombreMalla=Par.Key->GetName();
			// El piso comparte atlas con las paredes, pero más oscuro: bajo las luces frías se veía casi blanco.
			if(NombreMalla.EndsWith(TEXT("Plancha")))
				if(auto* Piso=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Distrito/Forja/M_ForjaPiso.M_ForjaPiso"))) C->SetMaterial(0,Piso);
			const bool Exterior=NombreMalla.EndsWith(TEXT("Firmamento")) || NombreMalla.EndsWith(TEXT("Deriva")) || NombreMalla.EndsWith(TEXT("Aurea")) || NombreMalla.EndsWith(TEXT("Viaducto"));
			C->SetCastShadow(!Exterior && !NombreMalla.EndsWith(TEXT("Plancha")) && !NombreMalla.EndsWith(TEXT("Techo")) && Par.Key->GetName()!=TEXT("SM_D_Artesonado") && Par.Key->GetName()!=TEXT("SM_D_Parquet"));
			C->AddInstances(Par.Value,false,false);
			C->RegisterComponent();
			Total+=Par.Value.Num();
		}
		UE_LOG(LogTemp,Display,TEXT("DISTRITO_INSTALADO %s lotes=%d instancias=%d"),*Padre->GetName(),Grupos.Num(),Total);
	}
};
}
