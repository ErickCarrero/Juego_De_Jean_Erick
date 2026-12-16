#pragma once

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Orbital
{
	inline void Tinte(UMeshComponent* M, FLinearColor C, float Brillo = 0.f)
	{
		if (M && M->GetMaterial(0))
		{
			if (auto* Inst = M->CreateDynamicMaterialInstance(0))
			{
				Inst->SetVectorParameterValue(TEXT("Color"), C);
				if (Brillo > 0.f)
				{
					Inst->SetVectorParameterValue(TEXT("EmissiveColor"), C);
					Inst->SetScalarParameterValue(TEXT("EmissiveStrength"), Brillo);
				}
			}
		}
	}

	// Un solo lote por acabado. Los ornamentos no interfieren con la cámara, el suelo ni las consultas de interacción.
	struct FLote
	{
		UInstancedStaticMeshComponent* M;
		TArray<FTransform> Piezas;
		FLote(AActor* Actor, const TCHAR* Acabado, FLinearColor Color, float Brillo = 0.f)
		{
			M=NewObject<UInstancedStaticMeshComponent>(Actor);
			M->SetMobility(EComponentMobility::Movable);
			M->SetupAttachment(Actor->GetRootComponent());
			M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
			M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			M->SetCanEverAffectNavigation(false);
			M->SetCastShadow(false);
			M->SetCullDistances(4300,5600);
			const FString Ruta = FString::Printf(TEXT("/Game/Nave/Materiales/MI_Nave_%s.MI_Nave_%s"),Acabado,Acabado);
			if (auto* Material = LoadObject<UMaterialInterface>(nullptr,*Ruta)) M->SetMaterial(0,Material);
			Tinte(M,Color,Brillo);
		}
		void Pieza(FVector Centro, FVector Medida, FRotator Giro = FRotator::ZeroRotator)
		{
			Piezas.Emplace(Giro,Centro,Medida/100.f);
		}
		void Trazo(FVector P, FVector Q, float Ancho, float Alto)
		{
			Pieza((P+Q)*0.5,FVector((P-Q).Size(),Ancho,Alto),(Q-P).Rotation());
		}
		void Orbita(FVector Centro, float X, float Y, float Ancho, int32 Segmentos=64)
		{
			for (int32 I=0; I<Segmentos; ++I)
			{
				const double A=2*UE_DOUBLE_PI*I/Segmentos, B=2*UE_DOUBLE_PI*(I+1)/Segmentos;
				Trazo(Centro+FVector(X*FMath::Cos(A),Y*FMath::Sin(A),0),Centro+FVector(X*FMath::Cos(B),Y*FMath::Sin(B),0),Ancho,0.32f);
			}
		}
		void Terminar()
		{
			M->AddInstances(Piezas,false,false);
			M->RegisterComponent();
		}
	};
}
