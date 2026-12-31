#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ImpactosArcher.h"
#include "RedVeta.generated.h"

/** Un efecto de Vado que el anfitrion ya confirmo. El companero solo lo dibuja. Ver FEstadoVado::Emitir. */
USTRUCT()
struct FTrazoVado
{
	GENERATED_BODY()
	UPROPERTY() uint8 Tipo=0;
	UPROPERTY() uint8 Cual=0;
	UPROPERTY() FVector_NetQuantize10 Lugar=FVector::ZeroVector;
	UPROPERTY() FVector_NetQuantizeNormal Frente=FVector::ForwardVector;
	UPROPERTY() float A=0;
	UPROPERTY() float B=0;
	UPROPERTY() float C=0;
	UPROPERTY() TObjectPtr<AActor> Quien;
};

/** Vortice de Giro. Es estado: ni el invitado que lo adelanta ni el companero que lo mira dependen de un aviso perdido. */
USTRUCT()
struct FVorticeGiro
{
	GENERATED_BODY()
	UPROPERTY() uint8 Numero=0;
	UPROPERTY() bool Activo=false;
	UPROPERTY() float Radio=200;
	UPROPERTY() FVector_NetQuantize10 Centro=FVector::ZeroVector;
	UPROPERTY() FVector_NetQuantize10 Sitio=FVector::ZeroVector;
	UPROPERTY() TObjectPtr<AActor> Quien;
};

/** Lo que el anfitrion sabe de Brasa. Es estado: quien entra tarde tambien ve la puerta plantada. */
USTRUCT()
struct FBrasaRed
{
	GENERATED_BODY()
	/** 0 a 100. */
	UPROPERTY() uint8 Calor=0;
	/** Bits: 1 puerta alzada, 2 rojo blanco, 4 puerta plantada, 8 enfriandose. */
	UPROPERTY() uint8 Estado=0;
	UPROPERTY() float Yaw=0;
	UPROPERTY() FVector_NetQuantize10 Puerta=FVector::ZeroVector;
};

/** Puertas de Paso doble. Es estado y no un aviso: quien entra tarde tambien las ve. */
USTRUCT()
struct FPuertasVado
{
	GENERATED_BODY()
	UPROPERTY() uint8 Numero=0;
	/** 0 ninguna, 1 solo la primera (aun no lleva a ningun sitio), 2 conectadas. */
	UPROPERTY() uint8 Abiertas=0;
	UPROPERTY() FVector_NetQuantize10 Cerca=FVector::ZeroVector;
	UPROPERTY() FVector_NetQuantize10 Lejos=FVector::ZeroVector;
	/** Hacia donde miraba Vado al abrir cada una. */
	UPROPERTY() FVector_NetQuantizeNormal Frente=FVector::ForwardVector;
	UPROPERTY() FVector_NetQuantizeNormal FrenteLejos=FVector::ForwardVector;
	UPROPERTY() float TamCerca=1;
	UPROPERTY() float TamLejos=1;
};

UCLASS()
class APartidaVeta : public AGameModeBase
{
	GENERATED_BODY()
public:
	APartidaVeta();
	TMap<TWeakObjectPtr<APlayerController>,uint8> Selecciones;
	virtual void InitGame(const FString& Mapa,const FString& Opciones,FString& Error) override;
	virtual void PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage) override;
	virtual FString InitNewPlayer(APlayerController* PC,const FUniqueNetIdRepl& Id,const FString& Options,const FString& Portal) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
};

UCLASS()
class ABotinRedVeta : public AActor
{
	GENERATED_BODY()
public:
	ABotinRedVeta();
	static void Crear(AActor* Mina,FVector Local,int32 Grado,bool Cofre,bool Invertir=false,int32 Premio=INDEX_NONE);
	int32 IdEquipo=INDEX_NONE; // Solo servidor
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(ReplicatedUsing=Mostrar) int32 Tipo=-1; // 0..2 llave, 3..5 cofre, 6..8 abierto
	UFUNCTION() void Mostrar();
	bool Alcance(ACharacter* P) const;
private:
	TWeakObjectPtr<class UStaticMeshComponent> Tapa;
	bool Creado=false;
};

UCLASS()
class ACargaPatrulla : public AActor
{
	GENERATED_BODY()
public:
	ACargaPatrulla();
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(Replicated) FString Nombre;
	UPROPERTY(Replicated) int32 Valor=0;
	UPROPERTY(Replicated) FVector Escala=FVector(.32,.32,.41);
	UPROPERTY(Replicated) bool Viva=false;
	UPROPERTY(Replicated) FVector_NetQuantize10 Lugar;
	UPROPERTY(Replicated) FRotator Giro=FRotator::ZeroRotator;
	UPROPERTY(Replicated) TObjectPtr<ACharacter> Mano;
	UPROPERTY(Replicated) bool EnVagon=false;
	TWeakObjectPtr<class AMuestraVendible> Pieza;
	void Vincular(AMuestraVendible* M);
	bool Cerca(ACharacter* P) const;
};

UENUM()
enum class ELabRed : uint8
{
	Curar, Herir, Inmortal, Recargas, Rapidez, Llaves, Premio, Iris, Paz, Crear, Vida, FijarLlave, Atributo, Reset, Recargar, Viajar, Congelar, Oleadas
};

UCLASS()
class AExploradorVeta : public AActor
{
	GENERATED_BODY()
public:
	AExploradorVeta();
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(Replicated) TObjectPtr<ACharacter> Cuerpo;
	UPROPERTY(Replicated) bool EsInvitado=false;
	UPROPERTY(Replicated) bool Arquero=false;
	/** 0 Filo, 1 Archer, 2 Vado, 3 Brasa, 4 Giro. Arquero es Papel==1. La plaza y las cuentas van por EsInvitado. */
	UPROPERTY(Replicated) uint8 Papel=0;
	bool EsFilo() const { return Papel==0; }
	static const TCHAR* NombreClase(int32 Cual) { return Cual==3 ? TEXT("Brasa") : Cual==4 ? TEXT("Giro") : Cual==2 ? TEXT("Vado") : Cual==1 ? TEXT("Archer") : TEXT("Filo"); }
	UPROPERTY(Replicated) FPuertasVado PuertasVado;
	uint8 PuertasVistas=0;
	UPROPERTY(Replicated) FVorticeGiro VorticeGiro;
	/** Giro va a fondo. Lo decide el anfitrion. */
	UPROPERTY(Replicated) bool FondoGiro=false;
	UPROPERTY(Replicated) FBrasaRed Brasa;
	/** Hora del servidor en que vuelven las teclas C, F, clic derecho y R de Vado o de Giro. */
	UPROPERTY(Replicated) FVector4f EsperasVado=FVector4f(0,0,0,0);
	TArray<FTrazoVado> TrazosVado;
	float HoraServidor() const;
	/** Pulso de la hora del anfitrion. La media de GameState llega segundos tarde a quien acaba de cargar el mapa. */
	UPROPERTY(ReplicatedUsing=VerLatido) float Latido=0;
	UFUNCTION() void VerLatido();
	float DesfaseHora=0;
	int32 Latidos=0;
	UFUNCTION(NetMulticast,Unreliable) void VerVado(const TArray<FTrazoVado>& Trazos);
	/** El anfitrion ya movio a este jugador: por una puerta, o al aro alto de Caida. */
	UFUNCTION(Client,Reliable) void LlevarVado(FVector_NetQuantize10 Destino,FVector_NetQuantize10 Suelo,bool Caida,uint8 Salto,float Giro);
	/** El invitado ya esta en el sitio de ese salto: sus pasos vuelven a valer. */
	UFUNCTION(Server,Reliable) void LlegoVado(uint8 Salto);
	/** Solo el anfitrion. Mueve a este jugador en su equipo sin que las correcciones lo devuelvan a la puerta. */
	void Trasladar(const FVector& Destino,const FVector& Suelo,bool Caida,float Giro=0);
	/** Solo el anfitrion. Durante un momento no corrige la posicion del invitado; con Creer, ademas la toma por buena. */
	void Holgar(float Segundos,bool Creer);
	/** Solo el anfitrion. Vuelve a mandar el: antes de cambiar de zona, o los pasos de antes devolverian al invitado a donde estaba. */
	void Desconfiar();
	/** Solo el anfitrion. Alarga la confianza cuadro a cuadro mientras Giro corre a fondo, sin acortar una mayor ni pisar un traslado. */
	void Confiar();
	/** Solo el anfitrion. Lo llama el personaje cada vez que TeleportTo lo mueve. */
	void Trasladado();
	float FinHolgura=0;
	float SinConfiar=0;
	/** Hasta aqui el invitado aun se esta poniendo al dia tras cruzar un portal. */
	float FinCruce=0;
	uint8 SaltoVado=0;
	bool EsperaSalto=false;
	UPROPERTY(ReplicatedUsing=AlCambiarSalud) float Salud=100;
	UFUNCTION() void AlCambiarSalud(float AnteriorSalud);
	UPROPERTY(Replicated) float SaludMaxima=100;
	UPROPERTY(Replicated) bool EnRampaInicial=false;
	uint8 Sector() const { return ZonaRed; }
	void IniciarMarcha();
	UFUNCTION(Server,Reliable) void ProbarRed(ELabRed Orden,int32 Valor,FName Objeto);
	UFUNCTION(Client,Reliable) void RespuestaLab(bool Exito);
	TOptional<FVector> DespegueRed;
	int32 ZonaVuelo=-1;
	UPROPERTY(Replicated) uint8 VentajasLab=0;
	UPROPERTY(Replicated) float RitmoLab=1;
	UPROPERTY(Replicated) bool QuietosLab=false;
	UPROPERTY(Replicated) bool SinNuevosLab=false;
	TMap<int32,float> BasesLab;
	TOptional<FTransform> MarcaLab;
	int32 ZonaMarcaLab=-1;
	UFUNCTION(Client,Reliable) void AplicarLab(ELabRed Orden,int32 Valor);
	UPROPERTY(Replicated) FVector_NetQuantize10 CentroIris=FVector::ZeroVector;
	UPROPERTY(Replicated) bool IrisListo=false;
	double SiguienteLab=0;
	float TiempoIrisQA=0.f;
	TArray<TWeakObjectPtr<class AEnemigoJE>> PruebasLab;

	UFUNCTION(NetMulticast,Unreliable) void VerDesplazamiento(bool Esquiva,bool ConBlanco,FVector_NetQuantize Inicio,FVector_NetQuantize Fin);
	UFUNCTION(NetMulticast,Unreliable) void VerBlink(FVector_NetQuantize Inicio,FVector_NetQuantize Fin);
	UFUNCTION(NetMulticast,Unreliable) void VerBloqueo(bool Perfecta,FVector_NetQuantize Enemigo);
	UFUNCTION(Client,Unreliable) void AvisarVeneno(float Perdida);
	UFUNCTION(Client,Unreliable) void AvisarHerida(float Rumbo,bool Umbral,bool ConRumbo);
	UPROPERTY(Replicated) uint8 Acciones=0;
	/** Solo anfitrion: pulsaciones llegadas desde el cuadro anterior. */
	uint8 Pulsadas=0;
	// Décimas restantes + 1. Cero indica que el círculo no está activo.
	UPROPERTY(Replicated) uint8 CirculoRed=0;
	bool bViendoCirculo=false;
	UPROPERTY(Replicated) uint8 PosturaRed=0; // 1 guardia, 2 katana en mano
	TWeakObjectPtr<class UAnimMontage> GuardiaVisual;
	double FinRespuestaVisual=0.;
	UPROPERTY(Replicated) bool Montado=false;
	UPROPERTY(Replicated) bool Conduce=false;
	UPROPERTY(Replicated) FVector_NetQuantize10 UbicacionFilo;
	UPROPERTY(Replicated) float RelojEquipo=0;
	UPROPERTY(Replicated) FImpactosArcherJE Impactos;
	UPROPERTY(Replicated) FIntVector Claves=FIntVector::ZeroValue;
	UFUNCTION(Server,Reliable) void Abrir(ABotinRedVeta* B);
	UFUNCTION(Client,Reliable) void RecibirEquipo(int32 Id);
	UFUNCTION(Client,Reliable) void Premiar(const FString& Id);
	void Botin(float Hora,bool Local,class UKitFilo* K,APlayerController* PC);
	TWeakObjectPtr<ABotinRedVeta> Cercano;
	FString Ayuda,Aviso;
	/** Lo que hace la E ahora mismo: va abajo al centro. Con bPista, Ayuda es solo una orientación y se queda en la lista. */
	FString AccionE;
	bool bPista=false;
	FIntPoint CuentaTerminal=FIntPoint(-1,-1);
	void UsarTerminal(APlayerController* PC,bool Rumbo);
	bool AtenderTerminal();
	bool GuiaCruceta=false;
#if !UE_BUILD_SHIPPING
	FString UltimoPremioQA;
#endif
	float Hasta=0,ProximaBusqueda=0;
	bool PruebaSubio=false, PruebaBajo=false;
	float InicioAsientoQA=-1.f;
	UPROPERTY(Replicated) int32 Bajas=0;
	UPROPERTY(Replicated) uint32 ViasActivas=0;
	UPROPERTY(Replicated) FVector_NetQuantize10 CarroPos;
	UPROPERTY(Replicated) float CarroYaw=0;
	UPROPERTY(Replicated) uint16 CarroRodaje=90<<8;
	UFUNCTION(Server,Unreliable) void Enviar(uint8 Pulsos,bool Interfaz);
	UFUNCTION(Server,Reliable) void AlternarAsiento();
	UFUNCTION(Client,Reliable) void AvisarBajadaBloqueada();
	float HastaBajadaBloqueada=0;
	UFUNCTION(Server,Unreliable) void PedirBocina();
	UFUNCTION(NetMulticast,Unreliable) void OirBocina(FVector_NetQuantize Punto);
private:
	friend class SHudFilo;
	// Cada jugador cuenta los cofres replicados durante su búsqueda de botín.
	int32 CofresAbiertos=0, CofresTotales=0;
	bool bRescatePagado=false;
	friend class APartidaVeta;
	// El anfitrión conserva las cuentas de la sesión. X = anfitrión, Y = invitado.
	UPROPERTY(Replicated) FIntPoint Creditos=FIntPoint::ZeroValue;
	UPROPERTY(Replicated) FIntPoint Aportes=FIntPoint::ZeroValue;
	UPROPERTY(Replicated) FIntPoint PorVender=FIntPoint::ZeroValue;
	FIntPoint Existencias=FIntPoint::ZeroValue;
	UPROPERTY(Replicated) int32 MetaCuota=300;
	// Identifica la ronda dentro de esta sesión incluso cuando la meta alcanza el máximo.
	UPROPERTY(Replicated) int32 RondaAporte=0;
	TWeakObjectPtr<class ANaveTiendaBlockout> Puerto;
	UPROPERTY(Replicated) uint8 ZonaRed=0; // 0 mina, 1 nave, 2 puerto
	UPROPERTY(Replicated) bool EnPuerto=false;
	UPROPERTY(Replicated) bool PacificoPatrulla=false;
	/** Dificultad del anfitrion: el invitado la usa para el HUD y la vida maxima de los enemigos. */
	UPROPERTY(ReplicatedUsing=AlSaberDificultad) uint8 DificultadRed=255;
	UFUNCTION() void AlSaberDificultad();
	UPROPERTY(Replicated) TArray<FVector4> PeligrosVeta;
	UPROPERTY(Replicated) int32 SegundosViaje=0;
	float Llegada=0;
	float ProximaPuerta=0;
	bool EnMostrador=false;
	UPROPERTY(Replicated) FIntPoint Hongos=FIntPoint::ZeroValue;
	UPROPERTY(Replicated) FIntPoint Brasas=FIntPoint::ZeroValue;
	UPROPERTY(Replicated) FIntPoint Huevos=FIntPoint::ZeroValue;
	FIntPoint Coste=FIntPoint::ZeroValue;
	UPROPERTY(Replicated) int32 TurnoCocina=0;
	UPROPERTY(Replicated) int32 Servidos=0;
	UPROPERTY(Replicated) FIntVector FilaPedidos=FIntVector::ZeroValue;
	float RestoFila=0;
	UPROPERTY(Replicated) int32 Receta=0;
	UPROPERTY(Replicated) int32 FaseCocina=0;
	UPROPERTY(Replicated) bool bCocinaInvitado=false; // quién dio el último paso: sus manos se ven trabajando
	ACharacter* CuerpoCocinero() const;
	UPROPERTY(Replicated) int32 SegundosCocina=0;
	float FinCocina=0;
	// Restaurante: autos del carril (los calcula el anfitrión) y aspectos comprados (1 local, 2 nave).
	UPROPERTY(Replicated) TArray<FVector4> AutosRed;
	/** Visitas que se estacionan: quién, en qué fase va y desde cuándo. */
	UPROPERTY(Replicated) TArray<FVector4> VisitasRed;
	UPROPERTY(Replicated) uint8 MejorasEquipo=0;
	float ProximoAutos=0;
	void RutaRestaurante(float Hora);
	void AtenderMejoras(APlayerController* PC);
	UFUNCTION(Server,Reliable) void Mejorar(uint8 Cual);
	UFUNCTION(Client,Reliable) void AvisarMejora(uint8 Cual,bool Comprada,int32 Faltan);
	bool PuertoDespejado=false;
	FString Carta() const;
	int32 PuestoCocina() const;
	bool AtenderCocina(APlayerController* PC,bool E);
	UFUNCTION(Server,Reliable) void Cocinar(int32 Version,uint8 Paso);
	bool TodosDentro() const;
	int32 CicloRed() const;
	bool ComprasRed(FString& Texto) const;
	int32 ValorIngredientes(bool Invitado) const;
	bool EnCaja() const;
	bool EnRampaVeta() const;
	AExploradorVeta* Capitan() const;
	void Ruta(float Hora);
	UFUNCTION(Server,Reliable) void Cruzar(uint8 Desde, bool Consola, uint8 Destino=255);
	/** Planeta de esta salida (MundoMinas o MundoSaldo). En el puerto recuerda el ultimo. */
	UPROPERTY(Replicated) uint8 PlanetaRed=1;
	uint8 DestinoRed=255;
	/** Mundos que esta patrulla ya piso: Saldo Final se reparte de nuevo desde la segunda bajada. */
	uint8 Pisados=0;
	class APlanetaJE* Suelo() const;
	UFUNCTION(Client,Reliable) void ConfirmarVenta(int32 Importe,int32 Extra);
	UFUNCTION(Client,Reliable) void CelebrarCuota(int32 NuevaMeta);
	void CerrarCiclo();
	UFUNCTION(Client,Unreliable) void AvisarMuestraOcupada();
#if !UE_BUILD_SHIPPING
	void ProbarRuta(float Hora);
	void ProbarAPie();
	bool ProbarSaldoRed(float Hora);
	void ProbarVadoRed(float Hora,UKitFilo* K,APlayerController* PC,uint8& M);
	void ProbarBrasaRed(float Hora,UKitFilo* K,APlayerController* PC,uint8& M);
	void ProbarGiroRed(float Hora,UKitFilo* K,APlayerController* PC,uint8& M);
	void ProbarAspectos(float Hora);
	int32 ComprasQA=0;
	float HoraQA=0;
	bool AutoEntregadoQA=false;
	int32 Etapa=0;
	float Siguiente=0;
#endif
	bool EnRampa=false;
	float EntradaAndando=0;
	UPROPERTY(Replicated) int32 Ranura=0;
	UPROPERTY(Replicated) int32 EstadoArchivo=0;
	FString BaseArchivo;
	int32 Revision=0;
	void AbrirCuentas();
	void GuardarCuentas();
	void Liquidar(AExploradorVeta& Equipo,uint8 Accion);
	TWeakObjectPtr<class APlanetaMinas> Mina;
	UPROPERTY(Replicated) int32 Bodega=0;
	UPROPERTY(Replicated) int32 ValorBodega=0;
	UPROPERTY(Replicated) int32 EnCarro=0;
	UPROPERTY(Replicated) FIntVector Maquinas=FIntVector(0,0,-1);
	FIntVector Visto=FIntVector(0,0,-1);
	UFUNCTION(Server,Reliable) void Operar(uint8 Accion,ACargaPatrulla* Objetivo,int32 RondaVista=-1);
	void SolicitarAporte(uint8 Accion);
	void Interacciones(float Hora,UKitFilo* K,APlayerController* PC);
	TWeakObjectPtr<ACargaPatrulla> EnMano;
	float UltimaOperacion=-2;
	int32 PasoQA=0;
#if !UE_BUILD_SHIPPING
	TWeakObjectPtr<ACargaPatrulla> DisputadaQA;
#endif
	float InicioQA=0;
	// Bajo: índice + 1. Alto: ritmo en pasos de 0,04 y pulso de estela.
	UPROPERTY(Replicated) uint16 ComboRed=0;
	UPROPERTY(Replicated) uint8 ArsenalNahra=0;
	uint8 ArsenalAplicado=0;
	UPROPERTY(Replicated) uint8 AccionArco=0;
	uint8 ArcoVisto=0;
	float DesfasePersistente=0;
	uint16 ComboVisto=0;
	UPROPERTY(Replicated) uint8 FuerteRed=0;
	uint8 FuerteVisto=0;
	float EsperaVisualPiso=0.f;
	float Espera=0;
	float Ultimo=-1;
	float Uso=-1;
	uint8 Anterior=0;
	bool InterfazAnterior=false;
	UPROPERTY(Replicated) uint8 GestoRed=0;
	uint8 UltimoGesto=0;
	UFUNCTION(Server,Reliable) void SolicitarGesto(uint8 Id);
	bool InterfazRemota=false;
	bool Iniciado=false;
	FVector OrigenDesembarco=FVector::ZeroVector;
};
