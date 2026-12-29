#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "DagasGiro.generated.h"

class UMaterialInstanceDynamic;
class UNiagaraComponent;
class UStaticMeshComponent;

/**
 * Las dos dagas de Giro: mango, hoja con nucleo, aura y estela (PROVISIONAL). Cada una tiene sus propias instancias de material, asi dos
 * Giros en la misma partida no comparten color. Los sockets Socket_TrailBase y Socket_TrailTip salen de SM_Dagger_Energy.
 */
UCLASS(ClassGroup=(JeanErick))
class JEANERICK_API UDagasGiro : public UActorComponent
{
	GENERATED_BODY()

public:
	UDagasGiro();

	/** Dorado solar en las dos dagas y sus estelas (true) o vuelta al azul (false). Activado asi se apaga solo tras DuraPoder. */
	UFUNCTION(BlueprintCallable,Category="Giro|Dagas")
	void SetDaggerPowerUpState(bool bPowerUp);
	/** Lo mismo, pero dura lo que dure la habilidad que lo pide. */
	void Mantener(bool Si);
	/** 0 azul, 1 dorado. */
	float Poder() const { return Alfa; }

	/** Segundos que dura el dorado cuando nadie lo mantiene. */
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Giro|Dagas") float DuraPoder=2.f;
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Giro|Dagas") float DuraCambio=.2f;
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Giro|Dagas") FLinearColor ColorBase=FLinearColor(0.f,.65f,1.f);
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Giro|Dagas") FLinearColor ColorPoder=FLinearColor(1.f,.78f,0.f);
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Giro|Dagas") float BrilloBase=12.f;
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Giro|Dagas") float BrilloPoder=20.f;

	/** Cuelga hoja, aura y estela de cada mango. Se puede llamar otra vez al volver a Giro. */
	void Montar(UStaticMeshComponent* Izquierda,UStaticMeshComponent* Derecha);
	void Ver(bool Si);
	/** La estela solo sale mientras ataca o corre a fondo. */
	void Trazar(bool Si);
	/** Reloj y brio de la energia, los mismos del cuerpo: nunca esta quieta y al correr va mas deprisa. */
	void Animar(float Fase,float Brio);
	/** Punta de la hoja en el mundo. */
	FVector Punta(int32 Mano) const;
	bool Trazando() const { return bTraza; }
	/** Lo que de verdad llevan puesto los materiales. Falso si las piezas no coinciden. */
	bool Leer(float& Brillo,FLinearColor& Color) const;

	virtual void TickComponent(float Dt,ELevelTick Tipo,FActorComponentTickFunction* Funcion) override;
	virtual void OnComponentDestroyed(bool bConJerarquia) override;

private:
	void Pintar();
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Hoja[2];
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Aura[2];
	UPROPERTY(Transient) TObjectPtr<UNiagaraComponent> Estela[2];
	UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Luces;
	float Alfa=0, Resta=0;
	bool bActivo=false, bMantenido=false, bTraza=false;
};
