// Equipo visible (arma y armadura) de la partida. Cada pieza es una malla con el MISMO esqueleto del personaje
// que sigue su pose (Leader Pose): no hacen falta sockets ni reajustar animaciones. Las mallas las arma
// Arte/Filo/equipo.py en Blender (cuerpo sin katana, katana, y piezas de PRUEBA) y las importa
// Tools/ImportarEquipoFilo.py. Si no estan importadas, Filo queda como siempre (katana pegada al cuerpo) y
// el equipo da sus bonos sin cambiar como se ve.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DatosJE.h"
#include "EquipoJE.generated.h"

class USkeletalMesh;
class USkeletalMeshComponent;
class UComponenteProgresionJE;

UENUM(BlueprintType)
enum class ERanuraEquipoJE : uint8
{
	Arma,
	Casco,
	Pecho,
	Hombros,
	Guantes,
	Botas,
	Artefacto
};

/** Una pieza de equipo: bonos chicos (Modificadores) + como se ve. Se tiene una por ranura. */
UCLASS(BlueprintType)
class JEANERICK_API UDatosEquipoJE : public UDatosObjetoJE
{
	GENERATED_BODY()

public:
	UDatosEquipoJE();
	virtual FName TipoDeAsset() const override { return TEXT("Equipo"); }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipo")
	ERanuraEquipoJE Ranura = ERanuraEquipoJE::Casco;

	/** Malla con el esqueleto del personaje (sigue su pose). En la ranura Arma reemplaza al arma base. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipo")
	TSoftObjectPtr<USkeletalMesh> Malla;

	/** Equipo de PRUEBA hecho en codigo (nodachi, casco, grebas). No es el catalogo final. */
	static const TArray<UDatosObjetoJE*>& DePrueba();
};

UCLASS(ClassGroup = (JeanErick), meta = (BlueprintSpawnableComponent))
class JEANERICK_API UComponenteEquipoJE : public UActorComponent
{
	GENERATED_BODY()

public:
	UComponenteEquipoJE();

	/** Lo agrega al personaje (con progresion y partida) y prepara el cuerpo separado del arma base. */
	static UComponenteEquipoJE* Asegurar(AActor* Actor, const TCHAR* Cuerpo, const TCHAR* ArmaBase);

	/** Pone la pieza en su ranura (saca la que hubiera: sus bonos se van con ella). */
	UFUNCTION(BlueprintCallable, Category = "Equipo")
	bool Equipar(UDatosEquipoJE* Equipo);

	/** Saca todo: vuelve al arma base y sin armadura (partida nueva). */
	UFUNCTION(BlueprintCallable, Category = "Equipo")
	void QuitarTodo();

	UDatosEquipoJE* EnRanura(ERanuraEquipoJE Ranura) const;
	/** "Nodachi (PRUEBA), Casco (PRUEBA)" (vacio si no hay nada). */
	FString Resumen() const;
	/** Si el cuerpo y el arma estan separados (si no, el arma no se puede cambiar de aspecto). */
	void VestirArcher(bool Activo);
	static UDatosEquipoJE* PiezaVeta(int32 Id);
	static constexpr int32 TotalVeta=10;
	static constexpr int32 Corazon=9;
	static constexpr int32 Colmillo=7;
	static constexpr int32 CorazaNahra=8;
	static const TCHAR* FuenteVeta(int32 Id);
	bool Posee(int32 Id) const { return Id>=0 && Id<TotalVeta && (ColeccionVeta & (1<<Id)); }
	bool Lleva(int32 Id) const;
	bool AlternarPieza(int32 Id);
	bool VisibleVeta(int32 Id) const;
	void LeerVeta();
	int32 SeleccionVeta=0;
	bool ObtenerVeta(int32 Id);
	void RestaurarVeta();
	FString AlternarEspada(bool Cambiar);
	FString AlternarArmadura(bool Cambiar);
	bool VestirVeta=true;
	int32 ColeccionVeta=0;
	int32 EspadaVeta=-1;
	void GuardarVeta() const;
	void ImpactoVeta(AActor* Blanco);
	int32 DosisActivas() const;
	float RecargaCamada() const;
	virtual void TickComponent(float Dt, ELevelTick Tipo, FActorComponentTickFunction* Funcion) override;
	void RetirarPieza(ERanuraEquipoJE Ranura);
	bool bArcoVisible=false;
	bool ArmaSeparada() const { return ArmaBase != nullptr; }
	/** Filo del arma que se ve, en el mundo: Base = donde termina el mango, Punta = la punta. Se mide una vez por malla
	 *  (los vertices respecto de hand_r en la pose de referencia), asi una nodachi mas larga corta mas lejos. */
	bool LineaHoja(FVector& Base, FVector& Punta) const;
	/** Katana a la cintura (true) o en la mano (false). Sin animacion de desenvainar: cambia en el acto. */
	void Envainar(bool bEnvainada);
	/** Agarre de toda arma ligada a hand_r (cm, espacio del hueso): cruza la palma. Ver Arte/Katana/Manos.py. */
	static const FVector AgarreAncla;
	static const FVector AgarreEje;
	static const FVector AgarreArriba;
	static void ColocarEnCintura(USkeletalMeshComponent* Cuerpo,USkeletalMeshComponent* Arma,FVector Desplazamiento);
	bool EstaEnvainada() const { return bEnvainada; }
	/** Donde queda la empunadura envainada, desde la pelvis (cm: adelante, derecha, arriba). */
	FVector Vaina = FVector(16.f, -26.f, 4.f);

private:
	struct FDosis
	{
		TWeakObjectPtr<AActor> Blanco;
		float Tiempo=0;
		int32 Cargas=0;
		int32 Pulsos=0;
	};
	TArray<FDosis> Veneno;
	TWeakObjectPtr<AActor> Presa;
	TArray<TWeakObjectPtr<class UStaticMeshComponent>> Crias;
	float ProximaCamada=0;
	float EdadCamada=0;
	int32 Mordidas=0;
	void LimpiarCrias();
	void PrepararCuerpo(const TCHAR* Cuerpo, const TCHAR* Arma);
	USkeletalMeshComponent* CrearMalla(USkeletalMesh* Malla, FName Nombre);
	USkeletalMeshComponent* CuerpoPrincipal() const;
	void ActualizarArmaBase();
	/** Pone (o saca) de la vaina cada malla de arma segun bEnvainada. */
	void AplicarVaina(USkeletalMeshComponent* Arma);
	bool bEnvainada = false;

	UPROPERTY()
	TMap<ERanuraEquipoJE, TObjectPtr<UDatosEquipoJE>> Puesto;
	UPROPERTY()
	TMap<ERanuraEquipoJE, TObjectPtr<USkeletalMeshComponent>> Mallas;
	/** El arma de siempre (la katana de Filo) cuando el cuerpo viene sin ella. */
	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> ArmaBase;
};
