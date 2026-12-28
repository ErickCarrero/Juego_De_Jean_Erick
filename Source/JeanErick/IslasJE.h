// Las mallas del escenario juntan cientos de objetos en una sola pieza. Aqui se separan en "islas": cada grupo de triangulos
// que se tocan (un tubo, una viga, un aspa). Lo usa el modo creativo para elegir, quitar y copiar una sola.
// Necesita los triangulos en memoria: en el juego empaquetado los conserva JeanErickHerramientas al cocinar (bAllowCPUAccess).
#pragma once

#include "CoreMinimal.h"
#include "Interfaces/Interface_CollisionDataProvider.h"
#include "UObject/Object.h"
#include "IslasJE.generated.h"

class UBodySetup;
class UStaticMesh;

/** Una malla partida en islas. No cambia despues de calcularse. */
struct FIslasMalla
{
	TArray<FBox3f> Cajas;
	/** Triangulos de la isla I: Triangulos[Inicio[I]] .. Triangulos[Inicio[I+1]-1]. */
	TArray<int32> Inicio, Triangulos;
	TArray<int32> IslaDeVertice;
	int32 Num() const { return Cajas.Num(); }
	int32 Tris(int32 I) const { return Inicio[I + 1] - Inicio[I]; }
};

/** Forma exacta de unas islas, para que choquen igual que la malla original. */
UCLASS()
class UColisionIslasJE : public UObject, public IInterface_CollisionDataProvider
{
	GENERATED_BODY()
public:
	TArray<FVector3f> Vertices;
	TArray<FTriIndices> Triangulos;
	virtual bool GetPhysicsTriMeshData(FTriMeshCollisionData* Datos, bool bTodo) override;
	virtual bool ContainsPhysicsTriMeshData(bool bTodo) const override { return Triangulos.Num() > 0; }
	virtual bool WantsNegXTriMesh() override { return false; }
};

namespace IslasJE
{
	/** Se puede separar: tiene los triangulos en memoria. */
	bool Legible(const UStaticMesh* Malla);
	/** Empieza el calculo en otro hilo si hace falta. */
	void Preparar(UStaticMesh* Malla);
	/** Null si no se puede leer. Con bEsperar=false devuelve null mientras se calcula. */
	TSharedPtr<const FIslasMalla> De(UStaticMesh* Malla, bool bEsperar = true);
	void Vaciar();

	/** Vertices de una isla, como mucho Maximo, repartidos. */
	void Muestra(const UStaticMesh* Malla, const FIslasMalla& Islas, int32 Isla, int32 Maximo, TArray<FVector3f>& Fuera);
	/** Rayo en el espacio de la malla. T va de 0 a 1 sobre Hasta-Desde; solo cambia si toca antes. */
	bool Rayo(const UStaticMesh* Malla, const FIslasMalla& Islas, int32 Isla, const FVector& Desde, const FVector& Hasta, double& T, FVector& Normal);

	/** Malla nueva solo con esas islas, en las mismas coordenadas. */
	UStaticMesh* Extraer(UObject* Dueno, UStaticMesh* Malla, const FIslasMalla& Islas, const TArray<int32>& Cuales);
	/** Cuerpo fisico exacto. Con bQuitar, todo menos esas islas. Avisa al terminar (puede tardar en mallas grandes). */
	void Cuerpo(UStaticMesh* Malla, const FIslasMalla& Islas, const TSet<int32>& Cuales, bool bQuitar, TFunction<void(UBodySetup*)> Listo);
	/** Deja de dibujar esas islas en la malla original, sin rehacerla (conserva su luz y sus sombras). Vacio = como estaba. */
	void Ocultar(UStaticMesh* Malla, const FIslasMalla& Islas, const TSet<int32>& Cuales);
}
