#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "VisitasJE.generated.h"

class ACharacter;
class AClienteNave;
class ANaveTiendaBlockout;
class UBoxComponent;
class UStaticMeshComponent;

/** Auto volador de una visita: carrocería, capota y llamas. Las piezas son componentes del actor que lo crea. */
struct FCocheJE
{
	int32 Modelo = 0;
	TWeakObjectPtr<UStaticMeshComponent> Cuerpo, Capota;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Estelas;
	float Llama = 0.f;

	/** Quien: índice del elenco. Trae el modelo y la pintura de esa persona. */
	static FCocheJE Crear(AActor* Dueno, int32 Quien);
	void Colocar(const FVector& Donde, const FRotator& Giro, float Escala = 1.f);
	void Abrir(float Cuanto);
	void Empuje(float Cuanto, float Reloj, float Dt);
	void Quitar();
	/** Sienta a alguien al volante, o a la mascota en su sitio. */
	void Sentar(AClienteNave* Alguien, bool bMascota = false) const;
	FVector Asiento() const;
	FVector Bajada(bool bMascota = false) const;
};

/**
 * La vida del estacionamiento (PRUEBA): cada visita llega volando en su propio auto, se estaciona, baja con su mascota,
 * entra, hace la fila, come en una mesa, vuelve caminando y despega lejos del planeta. Usa los ejes de la tienda.
 * El anfitrión decide cuándo cambia de fase cada visita; quien juega de invitado recibe solo fase y hora de inicio y
 * dibuja lo mismo por su cuenta.
 */
UCLASS(NotPlaceable, Transient)
class JEANERICK_API AVisitasJE : public AActor
{
	GENERATED_BODY()
public:
	AVisitasJE();
	static AVisitasJE* Crear(ANaveTiendaBlockout* Tienda, AActor* Restaurante);
	virtual void EndPlay(const EEndPlayReason::Type Motivo) override;

	enum class EFase : uint8 { Llega, Baja, Entra, Espera, Cola, Festeja, VaMesa, Come, Vuelve, Sube, Sale, Libre };
	enum class ETipo : uint8 { Cocina, Compra, Terraza };

	/** Un cuadro. bDecide solo en quien manda; bAbierto trae más gente a la fila de la cocina. */
	void Actualizar(float Dt, bool bDecide, bool bAbierto);

	// ---------- Fila de la cocina ----------
	/** Hay alguien esperando en la puerta: puede empezar un pedido. */
	bool HayListo() const;
	/** Cuerpo de quien hace fila por ese plato. Quien manda pasa al primero que espera afuera. */
	AClienteNave* EnCola(int32 Plato, bool bDecide);
	/** Los que ya no están en la fila celebran o se van. */
	void Despedir(const TArrayView<const int32>& Presentes, bool bServido);
	bool Festejando() const;
	int32 QuienPidio(int32 Plato) const;

	// ---------- Compradores de los exhibidores (solo en individual) ----------
	AClienteNave* NuevaCompra(const FString& Prefiere, bool bEncargo);
	int32 Compras() const;

	// ---------- Los jugadores también se sientan ----------
	/** Sitio libre junto a este jugador, o INDEX_NONE. */
	int32 SillaCerca(const ACharacter* C) const;
	/** Donde está sentado, o INDEX_NONE. */
	int32 SillaDe(const ACharacter* C) const;
	bool Sentar(ACharacter* C, int32 Sitio);
	void Levantar(ACharacter* C);
	/** Dónde se para quien va a usar ese sitio, para las pruebas. */
	FVector PieDeSilla(int32 Sitio) const;
	/** Suelta a quien ya no esté en su silla: murió, viajó o empezó otra partida. */
	void CuidarSillas();

	// ---------- Partida en línea ----------
	TArray<FVector4> Estado() const;
	void Reflejar(const TArray<FVector4>& Datos);

	// ---------- Elenco ----------
	static const TCHAR* Nombre(int32 Quien);
	static const TCHAR* Mascota(int32 Quien);
	static bool EnMoto(int32 Quien);
	/** Alguien que no esté ya de visita. Fuera: los que van por el autoservicio. */
	int32 Elegir(const TArray<int32>& Fuera) const;
	TArray<int32> EnCarril;
	int32 Terminadas = 0;
	bool bHuboCompra = false;
	/** Cuerpo de una visita y su fase, para las pruebas. */
	AClienteNave* Ver(int32 Id, int32& Fase) const;
	/** Compara los pies de quien va andando con el suelo. Devuelve cuántos flotan o se hunden y los anota como PIES_MAL. */
	int32 MedirPies();
	int32 PiesMedidos = 0;

private:
	struct FVisita
	{
		int32 Id = 0;
		uint8 Quien = 0, Plaza = 0, Sitio = 0, Plato = 255;
		EFase Fase = EFase::Llega;
		ETipo Tipo = ETipo::Cocina;
		double Inicio = 0;
		// Lo que sigue lo calcula cada equipo.
		int32 Vista = -1;
		FCocheJE Coche;
		TWeakObjectPtr<AClienteNave> Cuerpo, Animal;
		TArray<FVector> Ruta;
		float Largo = 0.f;
		bool bSuelto = false, bEncargo = false;
		FString Prefiere;
	};
	double Hora() const;
	FVisita* Nueva(ETipo Tipo, EFase Fase);
	void Pasar(FVisita& V, EFase Fase);
	void AlEntrar(FVisita& V);
	/** Termina de bajar del auto a quien siga sentado o a medio salto. */
	void AlSuelo(FVisita& V);
	void Mover(FVisita& V, float Dt);
	void Seguir(FVisita& V, float Dt);
	void Borrar(FVisita& V);
	void Decidir(float Dt, bool bAbierto);
	int32 PlazaLibre() const;
	int32 SitioLibre(bool bTerraza) const;
	int32 Esperando() const;
	void Trazar(FVisita& V, TArray<FVector> Puntos);
	FTransform Vuelo(const FVisita& V, float T, bool bLlega, float& Gas) const;
	TArray<FVector> DePuertaAuto(const FVisita& V) const;
	AClienteNave* NuevoCuerpo(const TCHAR* Quien, const FVector& Donde);

	TWeakObjectPtr<ANaveTiendaBlockout> Tienda;
	TArray<FVisita> Visitas;
	struct FSentado { TWeakObjectPtr<ACharacter> Quien; int32 Sitio = 0; FVector Donde = FVector::ZeroVector; TWeakObjectPtr<class UAnimMontage> Gesto; };
	TArray<FSentado> Sentados;
	void Soltar(int32 I, bool bMover);
	UPROPERTY() TArray<TObjectPtr<UBoxComponent>> Topes;
	/** Mantiene en memoria a todo el elenco: se carga de fondo al abrir la plataforma. */
	TSharedPtr<struct FStreamableHandle> Elencados;
	int32 Turno = 0;
	double ProximaLlegada = 0, ProximaSalida = 0, ProximaTerraza = 0;
	float Pendiente = 0.f;
	bool bSembrado = false, bRegistro = false;
};
