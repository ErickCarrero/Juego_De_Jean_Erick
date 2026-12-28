#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "VisitasJE.h"
#include "RestauranteJE.generated.h"

class AEspacioJE;
class ANaveExterior;
class ANaveTiendaBlockout;
class UMaterialInstanceDynamic;
class UMeshComponent;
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
	/** Mejoras compradas en esta partida. Solo suben; repinta en el momento lo que ya está puesto. */
	static void AplicarMejoras(ANaveTiendaBlockout* Tienda, bool bLocal, bool bNave);
	/** Quita el óxido de los materiales propios de una pieza. */
	static void Limpiar(UMeshComponent* Pieza);
	/** Pone las letras de una pieza (malla SM_L_<Pieza>ES o EN) en el idioma elegido. */
	static bool PonerLetras(UStaticMeshComponent* Letras, const TCHAR* Pieza);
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
	/** Quien maneja el primer auto del carril, para las pruebas. */
	AClienteNave* Primero() const { return Autos.Num() ? Autos[0].Conductor.Get() : nullptr; }
	/** Entrega un plato terminado. Devuelve la bonificación sobre el precio, en porcentaje. */
	int32 Entregar();
	/** Abre o cierra el carril y enciende el letrero que toca. Lo llama la tienda en individual y la patrulla en cada equipo. */
	void FijarAbierto(bool Si) { bAbierto = Si; }

	/** Visitas que se estacionan y comen adentro. Nulo si faltan sus modelos. */
	AVisitasJE* Visitas() const { return Visita; }

	ANaveExterior* NaveDelMuelle() const { return Nave; }

	/** Autos para la partida en línea: turno, fase, posición en el carril y rapidez. El anfitrión los calcula. */
	TArray<FVector4> EstadoAutos() const;
	void ReflejarAutos(const TArray<FVector4>& Estado, float Dt);

private:
	enum class EFase : uint8 { Llega, Pide, Avanza, Espera, Sale };
	struct FAuto
	{
		FCocheJE Coche;
		TWeakObjectPtr<AClienteNave> Conductor, Mascota;
		int32 Quien = 0;
		double Via = 0; // posición a lo largo del carril
		TWeakObjectPtr<UTextRenderComponent> Globo;
		EFase Fase = EFase::Llega;
		FVector Lugar = FVector::ZeroVector;
		float Rapidez = 0.f;
		float Reloj = 0.f;
		int32 Voz = 0;
		bool bContento = false;
		float MetaRed = 0.f;
	};

	void Armar(ANaveTiendaBlockout* Tienda);
	/** Pone en el tótem y sobre la puerta ABIERTO o CERRADO, en el idioma elegido. */
	void PintarEstado();
	UStaticMeshComponent* Poner(const TCHAR* Nombre, const FVector& Donde, float Giro = 0.f, bool bSombra = true);
	UPointLightComponent* Luz(const FVector& Donde, const FLinearColor& Color, float Potencia, float Radio);
	bool NuevoAuto(int32 Numero, int32 Quien);
	void QuitarAuto(int32 I);
	void Acomodar(FAuto& A, float Dt);
	void AnunciarFase(FAuto& A);
	void MoverAutos(float Dt);
	void Decir(FAuto& A, const FString& Texto, const FColor& Color);

	TArray<FAuto> Autos;
	TArray<TPair<TWeakObjectPtr<UStaticMeshComponent>, FString>> Rotulos;
	bool bRotulosEnIngles = false;
	TWeakObjectPtr<ANaveTiendaBlockout> Local;
	TWeakObjectPtr<UPointLightComponent> LuzLetrero, LuzEstado;
	TWeakObjectPtr<UStaticMeshComponent> EstadoMarco, EstadoLetras;
	bool bEstadoPintado = false;
	UPROPERTY() TObjectPtr<ANaveExterior> Nave;
	UPROPERTY() TObjectPtr<AEspacioJE> Espacio;
	UPROPERTY() TObjectPtr<AVisitasJE> Visita;
	float ProximoAuto = 9.f;
	float Reloj = 0.f;
	int32 Turno = 0;
	bool bAbierto = false;
	bool bPaisajeVisible = false;
	TArray<TWeakObjectPtr<UPrimitiveComponent>> Tapados;
};
