// Prototipo en bloques (blockout) de la nave-tienda.
// Arrastra este actor al nivel y la nave se arma sola con cubos.
// Todas las medidas estan en centimetros (unidades de Unreal).
//
// Orientacion del plano (visto desde arriba):
//   "arriba" del plano  = +X (fondo de la nave, mostrador de ventas)
//   "abajo" del plano   = -X (entrada de clientes)
//   izquierda           = -Y (tablero)
//   derecha             = +Y (mostrador de misiones)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NaveTiendaBlockout.generated.h"

class UInstancedStaticMeshComponent;
class UTextRenderComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UPointLightComponent;
class UPostProcessComponent;
class APlayerController;
class STerminalNave;
class UInputAction;
class UInputMappingContext;
class SWidget;
class AMuestraVendible;
class AClienteNave;
class ANaveBase;
class ASalaEntrenamiento;

/** Pedido del tablero: trae Cantidad muestras de un tipo y cobra el bono. */
struct FContratoNave
{
	FString Muestra;
	int32 Cantidad = 1;
	int32 Bono = 100;
	int32 Entregadas = 0;
	/** true = hoja libre (cumplido o sin encargo todavia). */
	bool bCumplido = false;
	/** Especie del cliente que dejo el encargo. */
	FString Cliente;
};

UCLASS(Blueprintable, meta = (DisplayName = "Nave Tienda (Blockout)"))
class JEANERICK_API ANaveTiendaBlockout : public AActor
{
	GENERATED_BODY()
	TWeakObjectPtr<class UStaticMeshComponent> TransporteF9;
	TWeakObjectPtr<class UStaticMeshComponent> SondaF9;
	TWeakObjectPtr<class UStaticMeshComponent> PlanetaF9;

	friend class ARestauranteJE;
	friend class AClienteNave;

public:
	ANaveTiendaBlockout();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Contrato aceptado, para los objetivos del HUD: "Traer 3 x Babosa", entregadas y pedidas. false si no hay. */
	FString ObjetivoExpedicion(TArray<TPair<FString,bool>>& Filas) const;
	FString EconomiaHud() const;
	const FString& PedidoHud() const { return CartaSolo; }
	bool EnSalaCocina(const FVector& Local) const;
	bool EnRestaurante(const AActor* Jugador) const;
	FString GuiaTablero() const;
	/** Siguiente paso del primer ciclo y a dónde ir (cero si no hay un sitio). false cuando ya no hace falta. */
	bool GuiaInicio(FString& Texto, FVector& Donde) const;
	FString GuiaCuota() const;
	bool ObjetivoContrato(FString& Texto, int32& Entregadas, int32& Pedidas) const;

	// ---------- Medidas generales ----------

	/** Largo de la nave, de la entrada (abajo) al mostrador de ventas (arriba). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Medidas", meta = (ClampMin = "800"))
	float Largo = 4800.f;

	/** Ancho de la nave, del tablero (izquierda) a misiones (derecha). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Medidas", meta = (ClampMin = "800"))
	float Ancho = 2700.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Medidas", meta = (ClampMin = "200"))
	float AltoParedes = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Medidas", meta = (ClampMin = "5"))
	float GrosorParedes = 30.f;

	/** Ancho del hueco de la puerta de clientes (abajo, al centro). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Medidas", meta = (ClampMin = "150"))
	float AnchoEntrada = 400.f;

	/** Pon techo si quieres ver la nave cerrada. Apagado se ve mejor desde arriba. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Medidas")
	bool bConTecho = true;

	// ---------- Exhibidores ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Exhibidores", meta = (ClampMin = "1", ClampMax = "6"))
	int32 FilasExhibidores = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Exhibidores", meta = (ClampMin = "1", ClampMax = "6"))
	int32 ColumnasExhibidores = 3;

	/** Distancia entre centros de exhibidores. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Exhibidores", meta = (ClampMin = "150"))
	float SeparacionExhibidores = 450.f;

	// ---------- Opciones ----------

	/** Bodega o rampa para las jaulas (arriba a la derecha). Aun no esta en el plano: es una propuesta. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Opciones")
	bool bMostrarBodega = true;

	/** Colores por zona. Apagado = todo gris. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Opciones")
	bool bUsarColores = true;

	/** Carteles de texto flotando sobre cada zona. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Opciones")
	bool bMostrarCarteles = true;

	/** Lamparas calidas colgando bajo el techo, como de tienda acogedora. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Luces")
	bool bLucesInteriores = true;

	/** Brillo de cada lampara, en candelas. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Luces", meta = (ClampMin = "0", EditCondition = "bLucesInteriores"))
	float IntensidadLuces = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Luces", meta = (EditCondition = "bLucesInteriores"))
	FLinearColor ColorLuces = FLinearColor(1.0f, 0.72f, 0.42f);
	/** Contorno oscuro en los bordes y colores mas vivos, estilo dibujado (afecta todo el nivel). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Opciones")
	bool bEstiloDibujado = true;

	/** Creditos con los que empiezas al usar la terminal (prueba). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nave|Terminal", meta = (ClampMin = "0"))
	int32 Creditos = 500;

	/** Que tan cerca (cm) tienes que estar de la computadora para usarla con E. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Terminal", meta = (ClampMin = "100"))
	float DistanciaTerminal = 260.f;

	// ---------- Ventas ----------

	/** Al darle Play reparte muestras de prueba cerca de la entrada para recoger y vender. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Ventas")
	bool bMuestrasDePrueba = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Ventas", meta = (ClampMin = "0", ClampMax = "40", EditCondition = "bMuestrasDePrueba"))
	int32 CantidadMuestras = 10;

	/** Que tan cerca (cm) tiene que estar una muestra para recogerla con E. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Ventas", meta = (ClampMin = "80"))
	float DistanciaRecoger = 200.f;

	/** Que tan cerca (cm) del mostrador de ventas tienes que estar para vender. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Ventas", meta = (ClampMin = "100"))
	float DistanciaVender = 380.f;

	/** Creditos ganados vendiendo en esta partida. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Nave|Ventas")
	int32 GanadoEnVentas = 0;

	// ---------- Clientes ----------

	/** Entran clientes NPC que compran lo que pongas en los exhibidores. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Clientes")
	bool bClientes = true;

	/** Segundos (aprox.) entre un cliente y el siguiente. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Clientes", meta = (ClampMin = "3"))
	float IntervaloClientes = 14.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Clientes", meta = (ClampMin = "1", ClampMax = "8"))
	int32 MaxClientes = 3;

	/** Cuanto mas del valor pagan los clientes (1.25 = 25% mas). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Clientes", meta = (ClampMin = "0.5"))
	float MargenVenta = 1.25f;

	/** Probabilidad (0-1) de que un cliente venga a dejar un encargo en vez de comprar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Clientes", meta = (ClampMin = "0", ClampMax = "1"))
	float ProbabilidadEncargo = 0.35f;

	// Lo que usan los clientes para moverse y comprar.
	int32 ReservarExhibidor(const FString& Prefiere);
	AMuestraVendible* TomarDeExhibidor(int32 i);
	void LiberarExhibidor(int32 i);
	int32 PrecioDe(const AMuestraVendible* Muestra) const;
	TArray<FVector> RutaEntrada() const;
	/** Visitas del estacionamiento: plato que recibe en la caja, plato sobre su mesa y si alguien espera para pedir. */
	void ServirPlato(AClienteNave* C,int32 Plato);
	void PonerEnMesa(AClienteNave* C,int32 Plato,const FVector& Donde);
	bool HayQuienPida() const;
	/** Desde la puerta hasta el estacionamiento. */
	TArray<FVector> RutaHastaVehiculo() const;
	TArray<FVector> RutaAExhibidor(int32 i) const;
	TArray<FVector> RutaAlMostrador(int32 i) const;
	TArray<FVector> RutaSalida(const FVector& Desde) const;
	FVector PuestoEnFila(const AClienteNave* Cliente) const;
	void EntrarFila(AClienteNave* Cliente);
	void SalirFila(AClienteNave* Cliente);

	/** Muebles y decoracion: estantes con productos, lamparas, ventanas, plantas, jaulas y letreros. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Opciones")
	bool bDecoracion = true;

	/** Usa los materiales de abajo. Apagado = vuelve a los colores planos del blockout. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Opciones")
	bool bUsarMateriales = true;

	// ---------- Materiales por zona ----------
	// Vienen de /Game/Nave/Materiales. Puedes arrastrar cualquier otro material encima.

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Materiales")
	TObjectPtr<UMaterialInterface> MaterialSuelo;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Materiales")
	TObjectPtr<UMaterialInterface> MaterialParedes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Materiales")
	TObjectPtr<UMaterialInterface> MaterialMostradorVentas;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Materiales")
	TObjectPtr<UMaterialInterface> MaterialExhibidores;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Materiales")
	TObjectPtr<UMaterialInterface> MaterialTablero;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Materiales")
	TObjectPtr<UMaterialInterface> MaterialMostradorMisiones;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Materiales")
	TObjectPtr<UMaterialInterface> MaterialComputadora;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Materiales")
	TObjectPtr<UMaterialInterface> MaterialEntrada;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nave|Materiales")
	TObjectPtr<UMaterialInterface> MaterialBodega;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Nave|Piezas")
	TObjectPtr<USceneComponent> Raiz;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Piezas")
	TObjectPtr<UInstancedStaticMeshComponent> Suelo;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Piezas")
	TObjectPtr<UInstancedStaticMeshComponent> Paredes;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Piezas")
	TObjectPtr<UInstancedStaticMeshComponent> MostradorVentas;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Piezas")
	TObjectPtr<UInstancedStaticMeshComponent> Exhibidores;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Piezas")
	TObjectPtr<UInstancedStaticMeshComponent> Tablero;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Piezas")
	TObjectPtr<UInstancedStaticMeshComponent> MostradorMisiones;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Piezas")
	TObjectPtr<UInstancedStaticMeshComponent> Computadora;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Piezas")
	TObjectPtr<UInstancedStaticMeshComponent> Entrada;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Piezas")
	TObjectPtr<UInstancedStaticMeshComponent> Bodega;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Carteles")
	TObjectPtr<UTextRenderComponent> CartelVentas;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Carteles")
	TObjectPtr<UTextRenderComponent> CartelExhibidores;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Carteles")
	TObjectPtr<UTextRenderComponent> CartelTablero;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Carteles")
	TObjectPtr<UTextRenderComponent> CartelMisiones;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Carteles")
	TObjectPtr<UTextRenderComponent> CartelComputadora;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Carteles")
	TObjectPtr<UTextRenderComponent> CartelEntrada;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Carteles")
	TObjectPtr<UTextRenderComponent> CartelBodega;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Carteles")
	TObjectPtr<UTextRenderComponent> CartelEntrenamiento;
	bool bRotulosEnIngles = false;
	void ActualizarRotulos();

	/** Puerta corrediza de la entrada: dos hojas de madera con flejes de hierro. */
	UPROPERTY(VisibleAnywhere, Category = "Nave|Puerta")
	TArray<TObjectPtr<UStaticMeshComponent>> PuertaTienda;

	/** Si la tienda empieza abierta (si esta cerrada no entran clientes). */
	UPROPERTY(EditAnywhere, Category = "Nave|Clientes")
	bool bEmpiezaAbierta = false;

	/** Lamparas interiores: 2 filas de 3, repartidas por la nave. */
	UPROPERTY(VisibleAnywhere, Category = "Nave|Luces")
	TArray<TObjectPtr<UPointLightComponent>> Luces;
	UPROPERTY(VisibleAnywhere, Category = "Nave|Piezas")
	TObjectPtr<UPostProcessComponent> Postproceso;

	/** "[E] Usar terminal", aparece al acercarte a la computadora. */
	UPROPERTY(VisibleAnywhere, Category = "Nave|Carteles")
	TObjectPtr<UTextRenderComponent> CartelUsar;

	/** "+45 cr" que sube y se desvanece al vender. */
	UPROPERTY(VisibleAnywhere, Category = "Nave|Carteles")
	TObjectPtr<UTextRenderComponent> CartelGanancia;

	/** Nombre y precio del producto encima de cada exhibidor. */
	UPROPERTY(VisibleAnywhere, Category = "Nave|Exhibidores")
	TArray<TObjectPtr<UTextRenderComponent>> EtiquetasExhibidores;

	/** Letrero sobre cada jaula de la bodega. */
	UPROPERTY(VisibleAnywhere, Category = "Nave|Bodega")
	TArray<TObjectPtr<UTextRenderComponent>> EtiquetasJaulas;

	/** Hojas de contrato clavadas en el tablero (una por contrato). */
	UPROPERTY(VisibleAnywhere, Category = "Nave|Contratos")
	TArray<TObjectPtr<UStaticMeshComponent>> Hojas;

	UPROPERTY(VisibleAnywhere, Category = "Nave|Contratos")
	TArray<TObjectPtr<UTextRenderComponent>> TextosHojas;

	/** Copias con cubo recto, para piezas muy alargadas (el bisel se deformaria). */
	UPROPERTY(VisibleAnywhere, Category = "Nave|Piezas")
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Rectos;

	UPROPERTY()
	TObjectPtr<UStaticMesh> MallaBiselada;

	/** Accion "Usar" (tecla E) creada en codigo con Enhanced Input. */
	UPROPERTY()
	TObjectPtr<UInputAction> AccionUsar;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> ContextoUsar;

	/** Piezas de decoracion, una por cada combinacion de forma y material. */
	UPROPERTY(VisibleAnywhere, Category = "Nave|Piezas")
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Decor;

	UPROPERTY()
	TObjectPtr<UStaticMesh> MallaCubo;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> MaterialBase;

private:
	friend class AExploradorVeta;
	void ActualizarDuo(float Dt,APlayerController* PC,APawn* P);
	void CerrarDuo();
	void EntradaWeb(APlayerController* Segundo);
	void CerrarEnlace();
	class FSocket* CanalWeb=nullptr;
	bool IntentoWeb=false;
	uint8 ClaveWeb[32]={};
	uint16 MascaraWeb=0, TeclasPreviasWeb=0;
	double RecibidoWeb=0;
#if !UE_BUILD_SHIPPING
	double InicioWebQA=0, FotoWebQA=0;
	int32 NumeroWebQA=0;
#endif
	TWeakObjectPtr<APlayerController> Invitado;
	bool bDuoLocal=false, bMandoOriginal=false;
	int32 IndiceTinta=INDEX_NONE;
	float PesoTinta=1, EcoTiempo=0;
	bool EcoArmado=false, EcoHecho=false;
	TWeakObjectPtr<class ULocalPlayer> TitularContrato;
#if !UE_BUILD_SHIPPING
	void ProbarDuo(float Dt,APlayerController* PC);
	int32 TurnoDuo=0;
	float TiempoDuo=0;
	double LeerDuo=0;
	FVector OrdenDuo[2];
#endif
	UInstancedStaticMeshComponent* CrearPieza(const FName& Nombre);
	UTextRenderComponent* CrearCartel(const FName& Nombre, const FString& Texto);

	/** Agrega un cubo con centro en (Centro.X, Centro.Y) apoyado sobre la altura Centro.Z. */
	void AgregarCaja(UInstancedStaticMeshComponent* Pieza, const FVector& Centro, const FVector& Tamano);

	/** Le pone el cubo con bordes redondeados y crea su copia recta. */
	void HacerBiselable(UInstancedStaticMeshComponent* Pieza);
	TMap<UInstancedStaticMeshComponent*, UInstancedStaticMeshComponent*> MapaRectos;

	// ---------- Terminal ----------
	FVector PosicionTerminal() const;
	/** bRumbo = abre en la pestana de rumbo (consola del centro); si no, en mejoras. */
	void AbrirTerminal(APlayerController* PC, bool bRumbo = false);
	void RefrescarMundos();
	/** En patrulla la terminal no usa la economía de un jugador: consulta y pide a AExploradorVeta. */
	struct FTerminalRed
	{
		TFunction<int32()> Saldo;
		TFunction<bool(FName)> Tiene;
		TFunction<bool(FName)> Comprar;
		TFunction<bool(FString&)> Viajar;
	};
	TOptional<FTerminalRed> TerminalRed;
	int32 SaldoTerminal() const;
	bool MejoraComprada(FName Id) const;
	TArray<struct FMejoraNaveJE> MejorasTerminal() const;
	void CerrarTerminal();
	void PedirCierre();
	void AlPresionarUsar();
	bool bJugadorCerca = false;
	bool bEAnterior = false;
	TWeakObjectPtr<class AEnemigoJE> ObjetivoCaptura;
	float TiempoCaptura = 0;
	uint32 GolpesInicio = 0;
	bool bCapturando = false;
	bool ActualizarCaptura(APawn* Peon, bool Pulsado, bool Inicio, float Dt);
	int32 VentasCiclo = 0, ViajesCiclo = 0, Ciclo = 1;
	int32 MetaCiclo() const;
public:
	/** Nombre del rumbo elegido en la consola, para el HUD de la patrulla. */
	FString NombreRumbo() const;
	/** Material del encargo activo, vacío si no hay. */
	FString MaterialPedido() const { return Contratos.IsValidIndex(ContratoActivo) && !Contratos[ContratoActivo].bCumplido ? Contratos[ContratoActivo].Muestra : FString(); }
private:
	void RegistrarVenta(int32 Pago);
	/** Cierra la partida por no llegar a la cuota y muestra el resumen. */
	void FallarCuota(APawn* Peon);
	/** Al volver con la historia de Veta-9 completa, una sola vez. */
	void CelebrarVeta();
	double ConfirmarFalloHasta = -1;
	bool bFinalVisto = false;
	void GuardarEconomia() const;
	void GuardarTablero() const;
	void LeerTablero();
	FString InventarioSeguro() const;
	void RestaurarInventario(APawn* Peon);
	void AlCerrarMundo(UWorld* Mundo);
	const TCHAR* SeccionEconomia = TEXT("JeanErick.Economia");
	float HastaInventario = 0.f;
	mutable FString UltimoInventario;
	bool bEnsayoMercado = false;
	void LeerEconomia(APawn* Peon);
	bool bGuardarEconomia = false;
	/** Planetas ya visitados en esta partida: la proxima bajada los reparte de nuevo. */
	TSet<int32> Renovar;
	FString ResumenCiclo;
	double HastaResumen = 0;
	bool bGAnterior = false;
	TWeakObjectPtr<UStaticMeshComponent> HojasAcceso[2];
	/** Exterior y plataforma. Sin él (editor o -TiendaSinPlataforma) la puerta a la nave sigue adentro. */
	TWeakObjectPtr<class ARestauranteJE> Restaurante;
	bool ManejarCarretilla(APawn* Peon,bool Usar,float Dt);
	FString AyudaCarretilla;
	FString CartaSolo;
	FIntVector FilaSolo=FIntVector::ZeroValue;
	float FraccionFila=0;
	TMap<int32,TWeakObjectPtr<AClienteNave>> Comensales;
	TWeakObjectPtr<AClienteNave> Festeja;
	TWeakObjectPtr<class ACocinaViva> Cocina;
	int32 UltimoServidos=-1;
	void MostrarFila(const FIntVector& Edades,int Plato,int Ronda,int Servidos,float Dt);
	int32 PlatoSolo=0,FaseSolo=0,ServidosSolo=0;
	float FinSolo=0;
	bool AtenderPedido(APawn* Peon,bool Usar,bool Cambiar);
	/** Ingredientes de cocina que se llevan encima (hongos, huevos, brasas). Se pierden al morir en la mina. PROVISIONAL. */
	static constexpr int32 CupoMorral=6;
	FIntVector Morral=FIntVector::ZeroValue;
	int32 EnMorral() const { return Morral.X+Morral.Y+Morral.Z; }
	void ActualizarMorral(APawn* Peon);
	AMuestraVendible* SacarDelMorral();
	int32 MundoVisto=-1;
	double ConfirmarAbandonoHasta=-1;
	bool bPidioUsar = false;

	// ---------- Ventas ----------
	FVector PosicionVentas() const;
	FVector PuestoPuerto(int32 I) const;
	void RotularCocina(uint8 Fase,int Segundos,int Plato,class ACharacter* Cocinero=nullptr);
	TWeakObjectPtr<class UTextRenderComponent> RotuloFogon;
	TWeakObjectPtr<class UTextRenderComponent> RotuloMotor;
	int EstadoMotor=-1;
	void MontarCocina();
	void DespejarCocina();
	/** Lo que hace E segun donde estes: terminal, vender o recoger. */
	void Interactuar(APlayerController* PC, APawn* Jugador);
	AMuestraVendible* MuestraMasCercana(const APawn* Jugador) const;
	void Vender(APawn* Jugador);
	bool ConservarNahra(APawn* Jugador);
	void RepartirMuestras();
	void ActualizarCartel(APlayerController* PC, APawn* Jugador, float DeltaSeconds);
	TWeakObjectPtr<AMuestraVendible> Cargada;
	float TiempoGanancia = 0.f;
	FVector InicioGanancia = FVector::ZeroVector;
	void MostrarGanancia(const FString& Texto);

	// ---------- Contratos ----------
	FVector PosicionTablero() const;
	bool CercaDelTablero(const APawn* Jugador) const;
	void CrearContratos();
	/** Acepta el contrato Indice (o el siguiente libre si es INDEX_NONE). Devuelve si pudo. */
	bool AceptarContrato(int32 Indice, APlayerController* QuienToma = nullptr);
	void ColocarHojas();
	int32 HojaApuntada(APlayerController* PC, const APawn* Jugador) const;
	void AnimarHoja(float DeltaSeconds);
	FString TextoHud() const;
	/** Encargo aceptado (vacio si no hay). */
	FString TextoContrato() const;
	void CrearHud();
	/** Aviso de abajo al centro ("[E] ..."). Lo comparten la partida de un jugador y la patrulla. */
	TSharedRef<SWidget> CrearAviso();
	void MostrarHud();
	void PonerAviso(const FString& Texto, const FColor& Color);
	/** En patrulla este actor no hace Tick: el explorador de este equipo le dice qué mostrar. */
	void AvisarPatrulla(const FString& Texto);
	static constexpr int32 NumHojas = 3;
	const FColor ColorTextoHoja = FColor(45, 32, 22);
	int32 HojaVolando = INDEX_NONE;
	float TiempoVuelo = 0.f;
	FVector InicioVuelo = FVector::ZeroVector;
	FVector InicioVueloTexto = FVector::ZeroVector;
	TWeakObjectPtr<APlayerController> CamaraVuelo;
	TSharedPtr<SWidget> HudContrato;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> MotasOrbitales;
	TArray<FTransform> AmbienteBase;
	TArray<FTransform> AmbienteActual;
	TArray<FTransform> FollajeBase;
	float EsperaAmbiente=0.f;
	bool bMedirCuadros=false;
	TArray<float> MuestraCuadros;
	float CambioAviso=-1.f;
	FString TextoAviso;
	FString TeclaAviso;
	FColor ColorAviso = FColor::White;
	void ActualizarTablero();
	FString DescribirContrato(int32 Indice) const;
	TArray<FContratoNave> Contratos;
	int32 ContratoActivo = INDEX_NONE;
	void ProcesarComando(const FString& Comando);
	void Escribir(const FString& Texto, int32 Tipo = 0);
	bool AplicarMejora(const FString& Id, APawn* Quien = nullptr);
	/** Compra e instala una mejora del catalogo (terminal de texto y panel). Mensaje = lo que se le dice al jugador. */
	bool ComprarMejora(const FString& Id, FString& Mensaje);
	/** Rellena las tarjetas del panel con el catalogo y los creditos actuales. */
	void RefrescarPanelMejoras();
	void SonarInterfaz(const TCHAR* Nombre);
	/** Texto vivo de la pantalla grande de la terminal de la nave. */
	void ActualizarPantallaNave();
	FString TextoPantallaNave;

	// ---------- Capturas automaticas de la nave (-FotosNave) ----------
	void PrepararFotosNave();
#if !UE_BUILD_SHIPPING
	bool PrepararFotosPunto(APlayerController* PC);
	bool PrepararRestauranteQA(APlayerController* PC);
	/** -PruebaPartida: una vuelta completa jugada con teclas. */
	void PrepararPartidaQA();
	/** -PruebaRegreso: segunda bajada al mismo planeta y despegue con carga en la carretilla. */
	void PrepararRegresoQA();
	/** -PruebaSaldo: vuelta completa a Saldo Final. */
	void PrepararSaldoQA();
	bool PrepararMejorasQA(APlayerController* PC);
#endif
	void FotoNave(const FString& Nombre);
	void Despues(float Segundos, TFunction<void()> Que);

	// ---------- Exhibidores ----------
	static constexpr int32 MaxExhibidores = 12;
	FVector PosicionExhibidor(int32 i) const;
	int32 NumExhibidores() const;
	void ColocarEtiquetas();
	int32 ExhibidorCercano(const APawn* Jugador) const;
	FVector LocalExhibidor(int32 i) const;
	void ActualizarEtiquetas();
	void PonerEnExhibidor(int32 i);
	void QuitarDeExhibidor(int32 i, APawn* Jugador);
	bool EsDelContrato(const AMuestraVendible* Muestra) const;
	FVector PuntoLocal(const FVector& Local) const;
	AClienteNave* PrimeroEnFila() const;
	void Cobrar();
	void ActualizarClientes(float DeltaSeconds);
	TWeakObjectPtr<AMuestraVendible> EnVenta[MaxExhibidores];
	bool Reservado[MaxExhibidores] = {};
	TArray<TWeakObjectPtr<AClienteNave>> FilaCaja;
	TArray<TWeakObjectPtr<AClienteNave>> Clientes;
	float TiempoProximoCliente = 6.f;
	TWeakObjectPtr<AClienteNave> Empleado;
	// ---------- Nave (base del jugador, aparte de la tienda) ----------
	TWeakObjectPtr<ANaveBase> Base;
	FVector PosicionPuertaNave() const;
	/** Toda la rampa sirve para subir, no solo su punta. */
	bool PuedeAbordarEnTienda(const APawn* Jugador) const;
	bool PuedeAbordarEnPlaneta(const APawn* Jugador) const;
	/** Donde queda el jugador al bajar de la nave en el puerto. */
	FTransform LlegadaDesdeNave() const;
	void MontarComedor();
	void Viajar(APlayerController* PC, APawn* Jugador, bool bANave);
	bool CercaDe(const APawn* Jugador, const FVector& Punto, float Dist = 170.f) const;
	void CrearEmpleado();
	TArray<FVector> RutaAMisiones() const;
	FVector PosicionEmpleado() const;
	bool HayEspacioEncargo() const;
	FString PedirEncargo(const FString& Prefiere, int32& OutCantidad);
	bool RegistrarEncargo(const FString& Cliente, const FString& Muestra, int32 Cantidad);
	void MostrarAviso(const FString& Texto, const FVector& Donde, const FColor& Color);

	// ---------- Bodega ----------
	bool bPanelesBodega=false;
	static constexpr int32 NumJaulas = 2;
	FVector LocalJaula(int32 i) const;
	FVector PosicionJaula(int32 i) const;
	int32 JaulaCercana(const APawn* Jugador) const;
	float MaximoCrecimiento() const;
	void GuardarEnJaula(int32 i);
	void SacarDeJaula(int32 i, APawn* Jugador);
	void ActualizarJaulas(float DeltaSeconds);
	void ColocarEtiquetasJaulas();
	TWeakObjectPtr<AMuestraVendible> EnJaula[NumJaulas];

	TSharedPtr<STerminalNave> Terminal;

	// ---------- Puerta de la tienda (abrir y cerrar) ----------
	bool bTiendaAbierta = false;
	float AperturaPuerta = 0.f;
	float PasoClientes=0;
	FVector PosicionPuertaTienda() const;
	void AbrirCerrarTienda();
	void ActualizarPuertaTienda(float DeltaSeconds);
	void ColocarPuertaTienda();
	void PintarCartelTienda();
	bool CercaDePuertaTienda(const APawn* Jugador) const;

	// ---------- Sala de entrenamiento (aparte, como la nave) ----------
	TWeakObjectPtr<ASalaEntrenamiento> Sala;
	FVector PosicionPuertaEntrenamiento() const;
	void ViajarSala(APlayerController* PC, APawn* Jugador, bool bEntrar);

	// ---------- Viaje entre mundos (Veta-9, el planeta de las minas) ----------
	TWeakObjectPtr<class APlanetaMinas> Planeta;
	/** Saldo Final, el segundo planeta. */
	TWeakObjectPtr<class APlanetaSaldo> Saldo;
	/** El planeta de ese numero de mundo, o nullptr si es el puerto o todavia no existe. */
	class APlanetaJE* PlanetaEn(int32 Mundo) const;
	/** El planeta donde esta la nave ahora; nullptr en el puerto. */
	APlanetaJE* PlanetaActual() const;
	TWeakObjectPtr<class AViajeNave> Viaje;
	bool bSinContornoSalto=false;
	bool Viajando() const;
	/** La nave despega hacia el mundo i (debe tener lugar para bajar). Devuelve el mensaje para la terminal. */
	bool Despegar(int32 Destino, FString& Msg);
	/** Bajar de la nave por la escotilla, o subir por la rampa en Veta-9. */
	void SalirANavePlaneta(APlayerController* PC, APawn* Jugador, bool bBajar);
	/** Capturas automaticas del viaje y del planeta (-game -FotosViaje). */
	void PrepararFotosViaje();
	void FotoViaje(const FString& Nombre);
	TSharedPtr<SWidget> TerminalEnPantalla;
	TWeakObjectPtr<APlayerController> JugadorTerminal;
	TSet<FString> Compradas;
	bool bTerminalIniciada = false;

	void PintarPieza(UInstancedStaticMeshComponent* Pieza, UMaterialInterface* MaterialZona, const FLinearColor& Color);
	void ColocarCartel(UTextRenderComponent* Cartel, const FString& Texto, const FVector& Posicion, float Giro, bool bVisible);

	/** Pone una pieza de decoracion (Tipo = indice de Decor) apoyada sobre Centro.Z. */
	void Poner(int32 Tipo, const FVector& Centro, const FVector& Tamano);
	/** Estante con productos. bEjeX = el estante corre a lo largo de X. */
	void Estanteria(const FVector& Centro, float Longitud, bool bEjeX, int32 Semilla);
	void Jaula(const FVector& Centro);
	void Planta(const FVector& Centro, float Tamano);
	void Farol(const FVector& P, float S, float Cadena);
	void FarolDePared(const FVector& Pared, const FVector& HaciaAfuera);
	void Ventana(const FVector& Centro, float AnchoV, float AltoV, bool bParedIzquierda);
	void ArmarDecoracion();

	void ArmarNave();
};
