// Modo creativo (F7 > Modo creativo): volar, elegir, mover, girar, pintar, copiar y quitar partes del escenario.
// Cada cambio es una linea de texto (FCambioJE) que se aplica sobre lo que arma el codigo al empezar: ningun mapa se modifica.
//   Content/Diseno/Mapa.txt   el diseno del juego, el que ven todos
//   Saved/Diseno/Mapa.txt     lo hecho en esta PC; se guarda solo
// Como funciona y como se prueba: Docs/Creativo.md
#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "CreativoJE.generated.h"

class ACameraActor;
class SCreativoPanel;
class SWidget;
class UBodySetup;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;
struct FIslasMalla;

/** Un cambio del diseno. Las posiciones son relativas al actor que arma la pieza. */
struct FCambioJE
{
	FString Id;
	// De donde sale.
	FString Clase;
	/** Solo si hay varios actores de esa clase. */
	FVector PosDueno = FVector::ZeroVector;
	FString Malla;
	FTransform Base;
	/** Isla de la malla (ver IslasJE). Tris = 0: la pieza entera, y el tamaño sirve para notar si cambiaron el modelo. */
	FVector IslaCentro = FVector::ZeroVector, IslaTamano = FVector::ZeroVector;
	int32 Tris = 0;
	// Que se le hizo.
	bool bCopia = false, bBorrado = false, bColor = false;
	FTransform Pose;
	FLinearColor Color = FLinearColor::White;
	/** -1 como estaba, 0 se atraviesa, 1 choca. */
	int32 Solido = -1;

	/** No cambia nada: no hace falta guardarlo. */
	bool Nulo() const;
	FString Fuente() const;
	FString Linea() const;
	static bool Leer(const FString& Linea, FCambioJE& C);
	bool operator==(const FCambioJE& O) const { return Linea() == O.Linea(); }
};

namespace DisenoJE
{
	using FMapa = TMap<FString, FCambioJE>;
	FString RutaJuego();
	FString RutaLocal();
	bool Cargar(const FString& Ruta, FMapa& M);
	bool Guardar(const FString& Ruta, const FMapa& M);
	/** Lo tocado aqui desde Antes gana; lo demas sigue al juego. */
	FMapa Juntar(const FMapa& Antes, const FMapa& Juego, const FMapa& Local);
}

UCLASS()
class JEANERICK_API UCreativoJE : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	virtual void OnWorldBeginPlay(UWorld& Mundo) override;
	virtual void Deinitialize() override;
	virtual void Tick(float Dt) override;
	virtual TStatId GetStatId() const override;

	static bool Activo(const UObject* Contexto);
	bool Entrar();
	void Salir();
	void PedirSalir() { bPideSalir = true; }

	// ---- Lo que hacen el teclado y el panel
	struct FVista { FVector Desde, Dir; };
	void Elegir(bool bSumar);
	void Crecer();
	void Soltar();
	void Agarrar();
	void FinAgarre(bool bAceptar);
	void Girar(int32 Eje, float Grados);
	void Escalar(float Por);
	void Empujar(const FVector& Paso);
	void Enderezar();
	void Borrar();
	void Duplicar();
	/** Trae un modelo nuevo (CreativoLista.inl) y lo deja agarrado. Ruta dentro de /Game. */
	bool Colocar(const FString& Ruta);
	void Pintar(const FLinearColor* Color);
	void PonerSolido(int32 Valor);
	void Original();
	void Deshacer();
	void Rehacer();
	bool Guardar(bool bPunto);
	void Cursor(bool Si);

	// ---- Llevarlo al juego de verdad. Solo con el boton del panel y su confirmacion.
	enum class EEnvio : uint8 { Nada, Enviando, Llego, SinRed, SinPermiso, SinCarpeta };
	/** Cambios que el juego publicado todavia no tiene. */
	int32 SinPublicar(bool bYa = true) const;
	void Publicar();
	FString EstadoEnvio() const;
	bool Enviando() const { return Envio == EEnvio::Enviando; }
	struct FVersion { FString Archivo; FDateTime Hora; int32 Cambios = 0; };
	/** Las guardadas en esta PC, la mas nueva primero. */
	TArray<FVersion> Versiones() const;
	/** Vuelve a una guardada. Se puede deshacer. */
	void Restaurar(const FString& Archivo);

	bool bPieza = false, bInvisibles = false, bLuz = false;
	float Rejilla = 0.f, PasoGiro = 15.f, Rapidez = 1.f;
	int32 EjeGiro = 2;
	FString Mensaje;
	bool ConCursor() const { return bCursor; }
	bool Agarrado() const { return bAgarre; }
	int32 NumElegidas() const { return Seleccion.Num(); }
	int32 NumCambios() const { return Diseno.Num(); }
	/** Cambios saltados porque su pieza ya no existe o es otra. */
	int32 SinSitio() const { return Perdidos + SinPieza.Num(); }
	bool HayDeshacer() const { return Pasos.Num() > 0; }
	bool HayRehacer() const { return Rehechos.Num() > 0; }
	bool SinGuardar() const { return bSucio; }
	const FCambioJE* Elegida() const;
	FString Resumen() const;
	bool SobrePanel(const FVector2D& Pantalla) const;

	// ---- Entrada (la llama el preprocesador de Slate)
	bool TeclaAbajo(const FKey& Tecla, bool bRepite, bool bCtrl, bool bMayus);
	void TeclaArriba(const FKey& Tecla);
	void RatonMueve(const FVector2D& Delta);
	bool RatonAbajo(const FKey& Boton, const FVector2D& Pantalla);
	void RatonArriba(const FKey& Boton);
	void Rueda(float Pasos);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type Tipo) const override;

private:
	/** Islas de una misma malla que llevan el mismo cambio: van juntas en un componente. */
	struct FTrozo
	{
		TArray<int32> Islas;
		TArray<FString> Ids;
		TWeakObjectPtr<UStaticMeshComponent> Comp;
		FString Firma;
		FTransform Pose;
		int32 Solido = -1;
	};
	/** Algo del escenario con cambios. */
	struct FFuente
	{
		TWeakObjectPtr<UStaticMeshComponent> Comp;
		int32 Instancia = INDEX_NONE;
		TWeakObjectPtr<AActor> Dueno;
		TWeakObjectPtr<UStaticMesh> Malla;
		FTransform Base;
		TSharedPtr<const FIslasMalla> Islas;
		TSet<int32> Ocultas;
		TArray<FTrozo> Trozos;
		// La pieza entera, como estaba.
		bool bEntera = false, bAnimada = false;
		TArray<TWeakObjectPtr<UMaterialInterface>> Materiales;
		TEnumAsByte<ECollisionEnabled::Type> Choque = ECollisionEnabled::NoCollision;
		FName Perfil;
		TEnumAsByte<EComponentMobility::Type> Movil = EComponentMobility::Static;
		FTransform Puesto;
		bool bBorrada = false;
		int32 Pisadas = 0;
		TWeakObjectPtr<UStaticMeshComponent> Suplente;
	};
	struct FGolpe
	{
		double T = 1.;
		FVector Punto, Normal;
		TWeakObjectPtr<UStaticMeshComponent> Comp;
		int32 Instancia = INDEX_NONE, Isla = INDEX_NONE;
		FString Id;
	};
	struct FMarca { TWeakObjectPtr<UStaticMeshComponent> Comp; FString Firma; };
	using FPaso = TMap<FString, TPair<TOptional<FCambioJE>, TOptional<FCambioJE>>>;

	// Diseno en el mundo
	void Cargar();
	void Buscar();
	void Aplicar(const TSet<FString>& Fuentes);
	void AplicarEntera(FFuente& F, const FCambioJE* C);
	void AplicarTrozos(FFuente& F, const TArray<const FCambioJE*>& Lista);
	void Choques();
	void Vigilar();
	UStaticMesh* MallaDe(UStaticMesh* Malla, const FIslasMalla* Islas, TArray<int32> Cuales);
	UStaticMeshComponent* Nuevo(AActor* Dueno, UStaticMesh* Malla);
	UMaterialInterface* Tinte(UMaterialInterface* De, const FLinearColor& Color);
	void Vestir(UStaticMeshComponent* C, const TArray<TWeakObjectPtr<UMaterialInterface>>& De, const FCambioJE& Cambio);
	AActor* Taller();

	// Elegir
	bool Entra(const UStaticMeshComponent* C) const;
	bool Repetida(const AActor* A);
	bool Separable(const UStaticMeshComponent* C);
	bool Fundida(const UStaticMeshComponent* C);
	void Contar();
	bool Apuntar(FGolpe& G);
	FCambioJE Describir(UStaticMeshComponent* C, int32 Instancia, int32 Isla);
	const FCambioJE* Ver(const FString& Id) const;
	FTransform Sitio(const FCambioJE& C) const;
	AActor* DuenoDe(const FCambioJE& C) const;
	FBox Caja(const FCambioJE& C);
	void Vecinas(const FBox& Zona, double Maximo, TArray<FString>& Fuera);
	TArray<FString> Objeto(const FGolpe& G);
	int32 IslaDe(const FIslasMalla& I, const FCambioJE& C, const TSet<int32>* Usadas = nullptr) const;

	// Cambiar
	void Cambiar(const TArray<FCambioJE>& Lista, bool bApuntar = true);
	void Poner(const FString& Id, const TOptional<FCambioJE>& C, TSet<FString>& Fuentes);
	void Transformar(const FTransform& M);
	void Volver(TArray<FPaso>& De, TArray<FPaso>& A);
	FBox CajaElegida();
	void MoverAgarre();
	void Marcar(TArray<FMarca>& Marcas, const TArray<FString>& Ids, const FLinearColor& Color);

	// Modo
	void Volar(float Dt);
	FVista Mira() const;
	void MoverCuerpo();
	void Prueba();

	DisenoJE::FMapa Diseno, Juego, Conocidos, Publicado;
	EEnvio Envio = EEnvio::Nada;
	int32 ChoquesEnvio = 0;
	mutable int32 Pendientes = 0;
	mutable double HoraPendientes = -1.;
	TMap<FString, FFuente> Fuentes;
	TArray<FString> Seleccion;
	TArray<FString> Senalada;
	TArray<FPaso> Pasos, Rehechos;
	TArray<FMarca> MarcasElegidas, MarcasMira;
	TMap<TWeakObjectPtr<UStaticMesh>, int32> Usos;
	TMap<FName, int32> Actores;
	TMap<TWeakObjectPtr<UStaticMesh>, TSet<int32>> SinChoque;
	TSet<FString> ConGemela;
	int32 Perdidos = 0;
	TSet<FString> SinPieza;

	UPROPERTY() TMap<FString, TObjectPtr<UStaticMesh>> Extraidas;
	UPROPERTY() TMap<FString, TObjectPtr<UMaterialInstanceDynamic>> Tintes;
	UPROPERTY() TMap<TObjectPtr<UStaticMesh>, TObjectPtr<UBodySetup>> Cuerpos;
	UPROPERTY() TObjectPtr<AActor> Mesa;
	UPROPERTY() TObjectPtr<ACameraActor> Camara;
	UPROPERTY() TObjectPtr<class UPointLightComponent> Foco;
	TSet<TWeakObjectPtr<UStaticMesh>> ConCuerpo;

	TSharedPtr<class FEntradaCreativo> Entrada;
	TSharedPtr<SCreativoPanel> Panel;
	bool bActivo = false, bCursor = false, bPideSalir = false, bSucio = false, bPuntoPendiente = false;
	bool bSoloJuego = false, bQuietosAntes = false, bInmortalAntes = false;
	TSet<FKey> Teclas;
	FVector Lugar = FVector::ZeroVector, Velocidad = FVector::ZeroVector;
	FRotator Giro = FRotator::ZeroRotator, GiroVisto = FRotator::ZeroRotator;
	FTransform CuerpoAntes;
	FVector CuerpoBien = FVector::ZeroVector;
	int32 ZonaEntrada = INDEX_NONE;

	bool bAgarre = false, bClic = false, bAgarreClic = false;
	double HoraClic = 0;
	TMap<FString, FCambioJE> AntesAgarre;
	TMap<FString, FTransform> SitiosAgarre;
	FVector Pivote = FVector::ZeroVector, Desfase = FVector::ZeroVector;
	double Lejos = 0;
	FQuat GiroAgarre = FQuat::Identity;
	float EscalaAgarre = 1.f;

	float EsperaBuscar = 0.f, EsperaVigilar = 0.f, EsperaGuardar = 0.f, EsperaChoque = -1.f, EsperaMira = 0.f;
	bool bBuscar = false;
	/** Mientras se pinta no se marca lo elegido: el color tiene que verse. */
	float VerColor = 0.f;
	float RelojPrueba = 0.f;
	int32 PasoPrueba = -1;
};
