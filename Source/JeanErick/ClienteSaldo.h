// Los clientes de Saldo Final: hongos con ropa de otros, maniquies falsos y el Gerente. PRUEBA / PROVISIONAL.
// Un solo actor articulado por codigo (piezas de Arte/SaldoFinal). La logica comun es de AEnemigoJE.
#pragma once

#include "CoreMinimal.h"
#include "Sistema/EnemigoJE.h"
#include "ClienteSaldo.generated.h"

class APlanetaSaldo;
class AMuestraVendible;
class UInstancedStaticMeshComponent;
class USpotLightComponent;

UCLASS()
class JEANERICK_API AClienteSaldo : public AEnemigoJE
{
	GENERATED_BODY()
public:
	enum : uint8 { Comprador, Carrito, Maniqui, Promotora, Acaparador, Guardia, Gerente };
	AClienteSaldo();
	UPROPERTY(Replicated) uint8 VarianteRed = 0;
	/** Aspecto. En los maniquies es la pose (0 a 3). */
	UPROPERTY(Replicated) uint8 Semilla = 0;
	/** Maniqui: alguien lo mira (o todavia no se ha despertado). */
	UPROPERTY(Replicated) bool bHelado = false;
	/** Maniqui: ya se movio alguna vez; deja de ser la figura del escaparate. */
	UPROPERTY(Replicated) bool bSuelto = false;
	UPROPERTY(Replicated) bool bDeJefe = false;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Motivo) override;
	virtual void Tick(float Dt) override;
	virtual float RecibirDanoJE(const FInfoDanoJE& Info) override;
	virtual bool EsCria() const override { return bDeJefe; }
	int32 Variante() const { return VarianteRed; }
	/** Acaparador: deja caer lo que habia recogido. */
	void SoltarCarga();
	/** Nombre con el que se vende su jaula y su precio; vacio = no se captura. */
	const TCHAR* NombreJaula() const;
	int32 PrecioJaula() const;

protected:
	virtual void LlenarDatosPorDefecto(UDatosEnemigoJE* Dd) const override;
	virtual void ActualizarCuerpo(float Dt) override;
	virtual bool Congelado() const override { return VarianteRed==Maniqui && bHelado; }
	virtual bool Pasear(float Dt, TFunctionRef<void(const FVector&)> Mover) override;
	virtual bool SubirTras(const FVector& Destino, float Dt, TFunctionRef<void(const FVector&)> Mover) override;
	virtual void AlChocar() override;
	virtual void AlGolpear(const FAtaqueEnemigoJE& Ataque) override;
	virtual void AlRecibirGolpe(const FInfoDanoJE& Info) override;
	virtual void AlCambiarFase(int32 Nueva) override;
	virtual void AlMorir() override;
	virtual bool PuedeUsar(const FAtaqueEnemigoJE& A) const override;

private:
	struct FPose
	{
		FRotator Torso=FRotator::ZeroRotator, Cabeza=FRotator::ZeroRotator;
		FVector2D Brazo[2]={FVector2D(12,8),FVector2D(12,8)}; // al frente, hacia fuera
		float Codo[2]={18,18}, Muslo[2]={0,0}, Rodilla[2]={0,0};
		float Alto=0.f;
	};
	UPROPERTY() TObjectPtr<USceneComponent> Cuerpo;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Cabeza;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Brazos[2];
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Antes[2];
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Muslos[2];
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Piernas[2];
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Carro;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Figura; // maniqui de escaparate
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Papel;  // recibo del Gerente
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Monedas;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Aviso;
	UPROPERTY() TObjectPtr<USpotLightComponent> Luz;
	FPose Pose;
	FVector Anterior=FVector::ZeroVector;
	float Ritmo=0.f, Zancada=0.f, Caida=0.f;
	int32 AvisoVisto=INDEX_NONE;

	// Rutas por los pasillos.
	int32 Nodo=INDEX_NONE;
	bool bSubiendo=false;
	FVector Control=FVector::ZeroVector;
	float Revision=0.f, Espera=0.f;
	int32 Atascos=0;
	bool bPrisa=false;
	double Furia=-100.;
	TWeakObjectPtr<AMuestraVendible> Carga;
	float ProximaCarga=0.f;

	APlanetaSaldo* Saldo() const;
	UStaticMeshComponent* Pon(const FString& Malla, USceneComponent* Padre, const FVector& Lugar, bool bEspejo=false);
	void Tinta(FName Ranura, const FLinearColor& Color);
	bool Observado() const;
	bool Viajar(int32 Destino, const FVector& Punto, float Rapidez, float Dt, TFunctionRef<void(const FVector&)> Mover);
	void DibujarAviso();
	FPose Buscar(float Dt);
	/** El ataque en curso del Gerente es el recibo. */
	bool Elegido1() const { return VarianteRed==Gerente && AtaqueElegido()==1; }
};
