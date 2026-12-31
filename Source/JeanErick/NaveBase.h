// Nave del jugador: su pequena base, aparte de la tienda.
// Tiene el terminal de mejoras, un casillero para guardar cosas para uno mismo,
// un soporte de armadura, un estante de armas y la escotilla para volver a la tienda.
// La tienda (ANaveTiendaBlockout) la crea al empezar el juego y maneja la tecla E.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MejorasNaveJE.h"
#include "NaveBase.generated.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UTextRenderComponent;
class AMuestraVendible;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

UCLASS()
class JEANERICK_API ANaveBase : public AActor
{
	GENERATED_BODY()
	TWeakObjectPtr<class UStaticMeshComponent> TransporteF9;
	TWeakObjectPtr<class UStaticMeshComponent> SondaF9;
	TWeakObjectPtr<class UStaticMeshComponent> PlanetaF9;
	TWeakObjectPtr<class UStaticMeshComponent> PilotoF9;


public:
	ANaveBase();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;

	// Puntos importantes (en el mundo).
	FVector PosicionTerminal() const;
	FVector PosicionEscotilla() const;
	FVector PosicionCasillero() const;
	FVector PuntoLlegada() const;
	FRotator GiroLlegada() const;

	// Casillero: guarda lo que traes para ti (no se vende, no crece).
	static constexpr int32 NumCasillas = 6;
	bool HayCasillaLibre() const;
	int32 NumGuardadas() const;
	AMuestraVendible* GuardadaEnOrden(int32 I) const;
	bool Guardar(AMuestraVendible* Muestra);
	AMuestraVendible* SacarUltima();
	bool RetirarIngrediente(AMuestraVendible* M);
	FString UltimaGuardada() const;

	// Consola del centro: holograma del mundo actual y elegir a donde viajar.
	FVector PosicionConsolaCentral() const;
	bool EnMandosDeViaje(FVector P) const;
	int32 NumMundos() const;
	FString NombreMundo(int32 i) const;
	int32 MundoActual() const { return Mundo; }
	int32 Rumbo() const { return RumboElegido; }
	/** Mundos que ya tienen lugar para bajar. */
	static constexpr int32 MundoPuerto = 0;
	static constexpr int32 MundoMinas = 1;
	static constexpr int32 MundoSaldo = 2;
	bool MundoJugable(int32 i) const;
	/** La nave llego a otro mundo: cambia el cartel de la escotilla y el holograma. */
	void FijarMundoActual(int32 i);
	/** Elige a donde viajar: el holograma cambia a ese mundo. */
	void FijarRumbo(int32 i);
	int32 BuscarMundo(const FString& Texto) const;
	FLinearColor ColorTierra(int32 i) const;
	FLinearColor ColorMar(int32 i) const;
	FString DescripcionMundo(int32 i) const;
	/** Muestra otro mundo en el holograma sin fijar rumbo (INDEX_NONE = volver al rumbo). */
	void VistaPrevia(int32 i);
	/** Camara que filma el planeta para la pantalla de rumbo de la terminal. */
	void CapturarHolo(bool bSi);
	class UTextureRenderTarget2D* TexturaHolo() const { return ImagenHolo; }

	// ---------- Bahia de instalaciones (puente, pared izquierda) ----------
	// Cada mejora del catalogo tiene su ranura: sin comprar se ve como holograma con su precio;
	// al comprarla baja un haz, el modulo se arma y queda instalado de verdad.
	static constexpr int32 MaxModulos = 6;
	/** Marca una mejora como instalada. bAnimar = con haz, luz y sonido (al comprarla). */
	void Instalar(FName Id, bool bAnimar);
	bool EstaInstalada(FName Id) const;
	int32 NumInstaladas() const;
	int32 NumModulos() const { return Modulos.Num(); }
	/** Centro de la ranura i (en el mundo), para camaras y avisos. */
	FVector PosicionModulo(int32 i) const;
	int32 IndiceModulo(FName Id) const;
	/** Punto y giro de una camara que mira la bahia de frente (capturas). */
	FTransform VistaBahia() const;
	/** Texto de la pantalla grande de la terminal (creditos, instaladas). */
	void FijarTextoPantalla(const FString& Texto);
	/** Lugar de la terminal (para la camara de las capturas). */
	FTransform VistaTerminal() const;

	static constexpr float Largo = 1800.f;
	static constexpr float Ancho = 900.f;
	static constexpr float Alto = 420.f;

private:
	UInstancedStaticMeshComponent* Pieza(const TCHAR* Nombre, UStaticMesh* Malla, const TCHAR* Material, bool bColision);
	void Caja(UInstancedStaticMeshComponent* P, const FVector& Base, const FVector& Tam);
	/** Pieza girada, con Centro en su centro. */
	void CajaR(UInstancedStaticMeshComponent* P, const FVector& Centro, const FVector& Tam, const FRotator& Giro);
	/** Placa del casco entre dos puntos del corte (Y,Z), estirada a lo largo de X. */
	void Placa(UInstancedStaticMeshComponent* P, const FVector2D& De, const FVector2D& A, float X, float LargoX, float Grosor, float Afuera);
	void Armar();
	void ActualizarCartelCasillero();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Raiz;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Casco;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Piso;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Metal;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> MetalCil;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Consola;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Pantalla;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Espacio;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Luz;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> LuzCil;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Armadura;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> ArmaduraEsf;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Madera;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Oro;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> OroCil;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Vidrio;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> VidrioCil;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> LuzSuave;
	UPROPERTY()
	TArray<TObjectPtr<class USpotLightComponent>> Focos;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Holograma;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPointLightComponent> LuzHolograma;
	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> MatHolograma;
	void PintarHolograma();
	int32 Previa = INDEX_NONE;
	UPROPERTY()
	TObjectPtr<class USceneCaptureComponent2D> CamaraHolo;
	UPROPERTY()
	TObjectPtr<class UTextureRenderTarget2D> ImagenHolo;
	int32 Mundo = 0;
	int32 RumboElegido = 0;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> Luces;

	UPROPERTY()
	TArray<TObjectPtr<UTextRenderComponent>> Carteles;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> CartelCasillero;
	bool bRotulosEnIngles = false;
	void ActualizarRotulos();

	// ---------- Bahia ----------
	struct FModuloBahia
	{
		FMejoraNaveJE Datos;
		bool bInstalado = false;
		float TInstalar = -1.f;   // >= 0 mientras se instala
	};
	TArray<FModuloBahia> Modulos;
	static constexpr int32 PartesPorModulo = 5;
	void CrearBahia();
	void ArmarBahia();
	void FormaModulo(int32 i);
	void PintarModulo(int32 i);
	void AnimarBahia(float Dt);
	FVector LocalModulo(int32 i) const;

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Soportes;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> PartesModulo;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> HacesModulo;
	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> LucesModulo;
	UPROPERTY()
	TArray<TObjectPtr<UTextRenderComponent>> NombresModulo;
	UPROPERTY()
	TArray<TObjectPtr<UTextRenderComponent>> EstadosModulo;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MatFantasma;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MatAcento;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> MatBrillo;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> MatArmadura;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> MatOro;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> MatGrafito;
	UPROPERTY()
	TObjectPtr<UStaticMesh> MallaCubo;
	UPROPERTY()
	TObjectPtr<UStaticMesh> MallaCil;
	UPROPERTY()
	TObjectPtr<UStaticMesh> MallaEsf;

	// ---------- Ambiente: anillos del holograma, haz del proyector, pantalla y zumbido ----------
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> AnilloHolo;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> AnilloHolo2;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> HazHolo;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MatAnillo;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MatHaz;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MatOnda;
	UPROPERTY()
	TObjectPtr<UTextRenderComponent> CartelPantalla;
	void AnimarAmbiente(float Dt);

	TWeakObjectPtr<AMuestraVendible> Casillas[NumCasillas];
	TArray<int32> Orden;
	float Tiempo = 0.f;
};
