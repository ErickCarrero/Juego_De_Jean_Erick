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
	virtual bool AcechaEnSima() const override { return Casta!=ECasta::Matriarca; }
	virtual void AlMorir() override;
	virtual void BeginPlay() override;
	virtual void LlenarDatosPorDefecto(UDatosEnemigoJE* Perfil) const override;
	virtual void ActualizarCuerpo(float Dt) override;
	virtual void AlImpactarJugador(APawn* P) override;
	virtual void CancelarProyectil() override { Venenos.Reset(); }
private:
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Patas;
	struct FVeneno
	{
		float Proximo;
		int32 Dosis;
	};
	TMap<TWeakObjectPtr<APawn>, FVeneno> Venenos;
	FVector Anterior=FVector::ZeroVector;
	float Paso=0;
};
