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
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Piel;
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
	};
	FPostura Postura;
	FVector Ritmo=FVector::ZeroVector;
	float Rugido=0.f, TiempoSinVer=0.f, Fase=0.f;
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
