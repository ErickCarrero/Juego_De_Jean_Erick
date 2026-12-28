// La parte visible de la cocina: utensilios, ingredientes, fuego, vapor, manos y plato.
// No decide nada. Lee la fase del pedido (individual o de patrulla) y la representa igual en cada máquina.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CocinaViva.generated.h"

class ACharacter;
class UStaticMesh;
class UStaticMeshComponent;
class UPointLightComponent;

UCLASS(NotPlaceable)
class JEANERICK_API ACocinaViva : public AActor
{
	GENERATED_BODY()
public:
	ACocinaViva();
	/** Fases: 0 libre, 1 preparado, 2 al fuego o batiendo, 4 espera el gesto, 5 segundo fuego, 6 por emplatar, 3 listo para servir. */
	void MontarDespiece();
	void Mostrar(int32 Fase,int32 Plato,ACharacter* Cocinero);
	FVector LugarPlato() const { return UltimoPlato; }
	static UStaticMesh* Comida(int32 Plato);

	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type Motivo) override;

private:
	struct FCuba
	{
		UStaticMeshComponent* Muestra=nullptr;
		UStaticMeshComponent* Aire=nullptr;
		FVector Centro=FVector::ZeroVector;
	};
	TArray<FCuba> Cubas;
	struct FNube { FVector P,V; FLinearColor Color; float T=0,Dura=0,R0=0,R1=0,Alfa=0,Peso=0; };
	UStaticMeshComponent* Pieza(const TCHAR* Malla,UMaterialInterface* Material=nullptr);
	void Poner(UStaticMeshComponent* C,const FVector& P,const FRotator& Giro=FRotator::ZeroRotator,const FVector& Escala=FVector::OneVector);
	void Nube(const FVector& P,const FVector& V,float Dura,float R0,float R1,float Alfa,const FLinearColor& Color,float Peso=0);
	void Sonar(const TCHAR* Evento,const FVector& P,float Ganancia=.6f);
	void Manos(float Dt,bool bDer,const FVector& Der,const FVector& DedosDer,bool bIzq,const FVector& Izq,const FVector& DedosIzq);
	bool Al(float Momento) const { return Antes<Momento && T>=Momento && T<30.f; }
	bool EnTienda(const ACharacter* C) const;
	void Acomodar(float Dt);

	UPROPERTY(Transient) TMap<FName,TObjectPtr<UStaticMeshComponent>> Cosas;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Trozos;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Llamas;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Nubes;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Burbujas;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Servido;
	UPROPERTY(Transient) TObjectPtr<UPointLightComponent> Resplandor;
	TArray<FNube> Vivas;
	TWeakObjectPtr<ACharacter> Quien;
	TWeakObjectPtr<class UCameraComponent> Ojo;
	FTransform VistaCocina;
	FVector UltimoPlato=FVector::ZeroVector;
	int32 FaseActual=-1, PlatoActual=0, SiguienteNube=0;
	float T=0, Antes=0, Fuego=0, RestoVapor=0, ProximoBucle=0, Reloj=0, Vista=0;
	bool bEnMano=false;
};
