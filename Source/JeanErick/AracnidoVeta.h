#pragma once
#include "CoreMinimal.h"
#include "Sistema/EnemigoJE.h"
#include "AracnidoVeta.generated.h"

UCLASS()
class JEANERICK_API AAracnidoVeta : public AEnemigoJE
{
	GENERATED_BODY()
public:
	enum class ECasta : uint8 { Huso, Viuda, Matriarca };
	ECasta Casta=ECasta::Huso;
	UPROPERTY(Replicated) uint8 VarianteRed=0;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual FName ClaveAjustes() const override { return Casta==ECasta::Matriarca ? FName(TEXT("Nahra")) : Casta==ECasta::Viuda ? FName(TEXT("Viuda")) : FName(TEXT("Huso")); }
	virtual bool AcechaEnSima() const override { return Casta!=ECasta::Matriarca; }
	virtual void AlMorir() override;
	virtual void BeginPlay() override;
	virtual void LlenarDatosPorDefecto(UDatosEnemigoJE* Perfil) const override;
	virtual void ActualizarCuerpo(float Dt) override;
	// Fuera de cámara las patas no se calculan: los pasos vuelven a sonar por distancia.
	virtual bool PisaConClip() const override { return TiempoSinVer<=1.f; }
	virtual void AlImpactarJugador(APawn* P) override;
	virtual void CancelarProyectil() override { Venenos.Reset(); }
	/** Estado, ataque y altura de los pies apoyados, para los ensayos. */
	FString ResumenQA() const;
private:
	// Tres tramos por pata. El pie se queda clavado en el suelo hasta que le toca dar el paso.
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Patas;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Abdomen;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Colmillos[2];
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Palpos[2];
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Piel;
	/** Medidas del cuerpo, en unidades del modelo. Son las de PLANO en Arte/Aracnidas; las de fábrica, las del modelo anterior. */
	struct FPlano
	{
		float E=1.32f;                 // cm por unidad
		float L[3]={29.73f,17.8f,36.52f};
		float CaderaX=18.f, CaderaPaso=11.f, CaderaY=13.f, CaderaZ=27.f;
		FVector Cintura=FVector(3,0,28), Boca=FVector(28,9,21.5f), Palpo=FVector::ZeroVector;
		float Alza=0.f, Radio=46.f;
	};
	FPlano Plano;
	bool bNueva=false;
	void LeerPlano();
	struct FPie
	{
		FVector Apoyo=FVector::ZeroVector;
		FVector Desde=FVector::ZeroVector;
		float Paso=1.f;
		float Altura=0.f;
		float Gesto=0.f;
	};
	FPie Pies[8];
	/** Postura del cuerpo en unidades del modelo. Se suaviza entre estados. */
	struct FPostura
	{
		FVector Lugar=FVector::ZeroVector;
		FVector Giro=FVector::ZeroVector; // cabeceo, guiñada y alabeo
		float Abdomen=0.f, Boca=0.f;
		float Alzar=0.f;   // patas delanteras en alto
		float Alzar2=0.f;  // segundo par
		float Recoger=0.f; // patas encogidas bajo el cuerpo
		float Abrir=0.f;   // patas separadas
		float Clavar=0.f;  // las delanteras se clavan al frente
		float Hinchar=0.f; // el vientre se llena o se vacía
	};
	FPostura Postura;
	FVector Ritmo=FVector::ZeroVector;
	float Rugido=0.f, TiempoSinVer=0.f, Fase=0.f, Marcha=0.f;
	/** Muelle del abdomen: llega tarde y se pasa. Cabeceo y guiñada, en grados. */
	FVector2D Cola=FVector2D::ZeroVector, ColaRapidez=FVector2D::ZeroVector;
	FVector RitmoAntes=FVector::ZeroVector;
	/** Cabeceo y alabeo del suelo bajo los pies. */
	FVector2D Cuesta=FVector2D::ZeroVector;
	float GiroAntes=0.f;
	bool bReplantar=true, bFuria=false;
	FPostura PosturaDeseada(float& Rapidez) const;
	void MoverPatas(float Dt, float E, const FTransform& Tronco, float Caminar);
	float Piso(const FVector& P) const;
	struct FVeneno
	{
		float Proximo;
		int32 Dosis;
	};
	TMap<TWeakObjectPtr<APawn>, FVeneno> Venenos;
	FVector Anterior=FVector::ZeroVector;
};
