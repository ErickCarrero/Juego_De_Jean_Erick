#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RestauranteJE.generated.h"

class ANaveExterior;
class ANaveTiendaBlockout;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Exterior del restaurante (PROVISIONAL): plataforma flotante, edificio, terraza, estacionamiento, autoservicio y la
 * nave de reparto estacionada. Usa el mismo origen y los mismos ejes que ANaveTiendaBlockout; el interior sigue ahí.
 * Aspecto por niveles: je.NivelLocal y je.NivelNave (0 = oxidado, 1 = el aspecto cuidado que ya existía).
 */
UCLASS()
class JEANERICK_API ARestauranteJE : public AActor
{
	GENERATED_BODY()

public:
	ARestauranteJE();
	virtual void Tick(float Dt) override;

	/** Devuelve nullptr con -TiendaSinPlataforma o si faltan los modelos: la tienda queda como antes. */
	static ARestauranteJE* Crear(ANaveTiendaBlockout* Tienda);
	static int32 NivelLocal();
	static int32 NivelNave();
	/** Capa de óxido sobre los muebles y paneles que ya existen. No toca personajes, comida ni luces. */
	static void Envejecer(AActor* Lugar, float Oxido, float Suciedad);

	// Coordenadas locales de la tienda.
	static const FVector Muelle;
	static const FVector PieDeRampa;
	static const FVector Aparcado;
	/** Camino de un cliente desde su vehículo hasta la puerta. */
	static TArray<FVector> CaminoCliente();

	/** El jugador está junto a la ventanilla, del lado de la cocina. */
	bool EnVentanilla(const FVector& Local) const;
	bool EsperaPedido() const;
	/** Entrega un plato terminado. Devuelve la bonificación sobre el precio, en porcentaje. */
	int32 Entregar();
	/** Abre o cierra el carril. Lo llama la tienda en cada cuadro del modo individual. */
	void FijarAbierto(bool Si) { bAbierto = Si; }

	ANaveExterior* NaveDelMuelle() const { return Nave; }

private:
	enum class EFase : uint8 { Llega, Pide, Avanza, Espera, Sale };
	struct FAuto
	{
		TWeakObjectPtr<UStaticMeshComponent> Modelo;
		TWeakObjectPtr<UTextRenderComponent> Globo;
		EFase Fase = EFase::Llega;
		FVector Lugar = FVector::ZeroVector;
		float Rapidez = 0.f;
		float Reloj = 0.f;
		int32 Voz = 0;
	};

	void Armar(ANaveTiendaBlockout* Tienda);
	UStaticMeshComponent* Poner(const TCHAR* Nombre, const FVector& Donde, float Giro = 0.f, bool bSombra = true);
	UPointLightComponent* Luz(const FVector& Donde, const FLinearColor& Color, float Potencia, float Radio);
	void Pintar(UStaticMeshComponent* Auto, const FLinearColor& Color);
	void NuevoAuto();
	void MoverAutos(float Dt);
	void Decir(FAuto& A, const FString& Texto, const FColor& Color);

	TArray<FAuto> Autos;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Flotan;
	TArray<FVector> FlotanBase;
	TWeakObjectPtr<ANaveTiendaBlockout> Local;
	TWeakObjectPtr<UPointLightComponent> LuzLetrero;
	UPROPERTY() TObjectPtr<ANaveExterior> Nave;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Paisaje;
	float ProximoAuto = 9.f;
	float Reloj = 0.f;
	int32 Turno = 0;
	bool bAbierto = false;
	bool bPaisajeVisible = false;
	TArray<TWeakObjectPtr<UPrimitiveComponent>> Tapados;
};
