// Cliente NPC de la tienda: entra a la nave, busca algo en los exhibidores,
// lo lleva al mostrador, espera a que le cobres y se va.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ClienteNave.generated.h"

class ANaveTiendaBlockout;
class AMuestraVendible;
class UStaticMeshComponent;
class UStaticMesh;
class USkeletalMeshComponent;
class UFaunaAnimInstance;
class UMaterialInstanceDynamic;
class UTextRenderComponent;
class UMaterialInterface;

UCLASS(NotPlaceable)
class JEANERICK_API AClienteNave : public AActor
{
	GENERATED_BODY()

public:
	AClienteNave();

	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void Iniciar(ANaveTiendaBlockout* InNave, const FString& Especie, const FString& InPrefiere, bool bInEncargo = false);
	/** Empleado de la tienda: se queda quieto detras del mostrador de misiones. */
	void IniciarEmpleado(ANaveTiendaBlockout* InNave);
	void Decir(const FString& Texto, float Segundos = 2.5f);

	bool EsperandoCobro() const { return Estado == EEstado::Esperando; }
	/** La tienda ya le cobro: se lleva la compra y se va. */
	void Cobrado();
	void SeguirPedido(FVector Destino,int Puesto,int Edad,const TCHAR* Producto,float Dt);
	void SalirDeCocina();
	/** Pedido servido: salta de alegría, recibe el plato que llega desde Desde y se lo lleva. */
	void Festejar(UStaticMesh* Plato,const FVector& Desde);
	bool Festejando() const { return Fiesta>0.f; }
	AMuestraVendible* CompraPendiente() const;

	// ---------- Visitas con auto (AVisitasJE mueve el cuerpo) ----------
	/** Persona o mascota que otro mueve. */
	void IniciarVisita(ANaveTiendaBlockout* InNave, const TCHAR* Quien);
	/** Clip fijo mientras va sentado; nullptr vuelve a caminar y esperar según se mueva. */
	void Posar(const TCHAR* Clip);
	/** Compra o encarga por su cuenta y, al terminar, regresa a su auto. */
	void Soltar(const FString& InPrefiere, bool bInEncargo, const TArray<FVector>& Ida, const TArray<FVector>& Vuelta);
	/** Cuerpo y clips de alguien, para cargarlos antes de que llegue. */
	static void Recursos(const FString& Quien, TArray<FSoftObjectPath>& Rutas);
	bool Volvio() const { return bVolvio; }
	void FinPedido();
	/** Deja el plato sobre una mesa. Si no traía ninguno, aparece con el que le toca. */
	void PonerEnMesa(UStaticMesh* Comida, const FVector& Donde);
	void SoltarPlato();
	/** Aparece ya con esto en las manos: el almuerzo que trajo o la compra pagada. */
	void Llevar(UStaticMesh* Cosa);
	/** Lo que lleva en las manos después de pagar o de recibir su pedido. */
	bool ConAlgo() const { return Plato!=nullptr; }
	/** Paso natural de esta persona, en cm por segundo. */
	float Andar() const;

	FString NombreEspecie;
	FString Prefiere;
	int32 Precio = 0;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Raiz;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USkeletalMeshComponent> Malla;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> Globo;

private:
	enum class EEstado : uint8 { Caminando, Mirando, Esperando, Quieto };
	enum class EMeta : uint8 { Entrar, Exhibidor, Mostrador, Misiones, Salir };
	void Llegar();
	void Irse();
	void Vestir(const FString& Nombre);
	void Tocar(const TCHAR* Clip,bool Bucle=true,float Entrada=.22f);
	void Animar(float Dt);
	int32 Humor() const;

	TWeakObjectPtr<ANaveTiendaBlockout> Nave;
	TWeakObjectPtr<AMuestraVendible> Compra;
	TArray<FVector> Ruta;
	int32 Paso = 0;
	int32 UltimoPuesto=-2;
	EEstado Estado = EEstado::Caminando;
	EMeta Meta = EMeta::Entrar;
	int32 Exhibidor = INDEX_NONE;
	float Espera = 0.f;
	float TiempoGlobo = 0.f;
	int32 Modelo=0;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Brillo;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Plato;
	TWeakObjectPtr<UFaunaAnimInstance> Anim;
	FName ClipActual;
	FVector Previa=FVector::ZeroVector, OrigenPlato=FVector::ZeroVector, Mesa=FVector::ZeroVector, Agarre=FVector::ZeroVector;
	FVector2f Mirada=FVector2f::ZeroVector;
	float Rapidez=0.f, Fiesta=0.f, Tinta=0.f, EnFila=0.f;
	int32 EdadPedido=0, HumorSonado=0;
	float Velocidad = 190.f;
	bool bEncargo = false;
	bool bGuiado = false, bVisita = false, bVolvio = false, bPlatoEnMesa = false;
	FName Fijo;
	TArray<FVector> Regreso;
	FString MuestraEncargo;
	int32 CantidadEncargo = 1;
};
