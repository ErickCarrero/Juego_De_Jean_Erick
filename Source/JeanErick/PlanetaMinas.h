// Veta-9, el planeta de las minas (prototipo del primer mundo).
// Una colonia minera industrial abandonada donde algo salio mal: la nave baja por un pozo hasta una
// caverna enorme. Arriba esta la zona industrial (taladro, rieles y vagonetas, ascensor de operaciones, luces de
// emergencia que fallan, el campamento de una expedicion anterior). Una bajada lleva a la gruta de
// abajo, cada vez menos industrial y mas biologica: hongos y cristales que brillan, raices y un charco
// luminoso, con plataformas inestables que se caen al pisarlas.
// La tienda (ANaveTiendaBlockout) la crea al empezar el juego; el viaje lo hace AViajeNave.

#pragma once

#include "CoreMinimal.h"
#include "PlanetaJE.h"
#include "PlanetaMinas.generated.h"

class ANaveExterior;
class AMonstruoPrueba;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class JEANERICK_API APlanetaMinas : public APlanetaJE
{
	GENERATED_BODY()

public:
	APlanetaMinas();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	TWeakObjectPtr<class ACarretillaJE> Carretilla;
	virtual FVector PuntoLlegada() const override;
	virtual void PrepararExpedicion() override;
	virtual FString NombreLugar() const override;
	virtual FString Subtitulo() const override;
	virtual int32 CargaPendiente() const override;
	void FijarPacifico(bool Si);
	bool SalidaSima(APawn* P,bool Usar,FString& Ayuda);
	bool UsarTaladro(APawn* P,bool Usar,FString& Ayuda);
	bool UsarPalanca(APawn* P,bool Usar,FString& Ayuda);
	FVector Apartadero() const { return GetActorTransform().TransformPosition(FVector(-4205,1736.71,3)); }
	uint32 EstadoVias() const;
	void RecibirVias(uint32 Estado);
	bool SeguirVia(FVector Pie,FVector Rumbo,float Avance,FVector& Punto,bool* FinDeVia=nullptr) const;
	bool UsarVagon(APawn* P,bool Usar,FString& Ayuda,TWeakObjectPtr<class AMuestraVendible>& Mano);
	bool UsarElevador(APawn* P,bool Usar,FString& Ayuda);
	FString EstadoElevador(const APawn* P) const;
	bool Pacifico() const { return bPacifico; }
	/** Panel de pruebas: sin oleadas ni nido nuevos hasta la siguiente expedicion. */
	bool bSinNuevos=false;
	void ValidarIrisQA(APawn* P);
	FVector ArenaQA() const { return ArenaIria; }
	static constexpr int32 PagoRescate=90;
	bool UsarCofre(APawn* P,bool Usar,FString& Ayuda,FString& Premio,int32& Creditos);
	FString ObjetivoMina(bool Resumen=false) const;
    void MisionesVeta(TArray<TPair<FString,bool>>& Filas) const;
    void RegistrarNahra(AActor* Jefa);
    void FijarHistoria(int32 Paso);
    int32 PasoHistoria() const {return Historia;}
    bool HistoriaCompleta() const;
    FString DiarioHistoria(bool Terminal) const;
    bool UsarHistoria(APawn* P,bool Usar,FString& Ayuda,FString& Premio,int32& Saldo);
    void ProbarHistoria(APawn* P);
	void PruebaExpedicion(APawn* P);
	void MedirMinaQA(APawn* P);
	static FVector SitioMinaQA(int32 I);
	void AbrirQA(APawn* P);
	FVector AcercarseQA(int32 Indice,float& Yaw) const;
	void PerderLlaves();
	int32 NumeroLlaves(int32 Grado) const
	{
		if(Grado<0 || Grado>=3) return 0;
#if JE_PANEL_PRUEBAS
		return Llaves[Grado]+LlavesPrueba[Grado];
#else
		return Llaves[Grado];
#endif
	}
#if JE_PANEL_PRUEBAS
	int32 LlavesPrueba[3]={};
#endif
	FVector PuntoBotinQA(bool Trampa,float* Lado=nullptr) const;
	void SortearLlave(FVector Lugar,int32 Nivel);
	FString AvisoArsenal;
	TArray<TWeakObjectPtr<class AMuestraVendible>> RecursosVeta;
	TArray<TWeakObjectPtr<class AMuestraVendible>> DepositosVeta;
	virtual FRotator GiroLlegada() const override;
	virtual FVector PosicionRampa() const override;

	virtual ANaveExterior* Nave() const override;
	virtual void MostrarNave(bool bSi) override;
	virtual FTransform LugarNave() const override;
	/** Camara del aterrizaje: desde el suelo, mirando hacia el pozo. */
	virtual FTransform VistaAterrizaje() const override;
	/** Camaras para las capturas automaticas (0..NumVistas-1). */
	static constexpr int32 NumVistas = 8;
	void ComprobarPozo() const;
#if !UE_BUILD_SHIPPING
	void ProbarSondeoTardio(bool Aplicar);
	void RevisarRepartos();
	/** Lo repartido ahora mismo, contado en las listas de la mina y en el mundo (para ver duplicados). */
	struct FRecuentoQA { int32 Repartos=0,Fauna=0,FaunaMundo=0,Recursos=0,RecursosMundo=0,Cofres=0,Abiertos=0; TSet<TWeakObjectPtr<AActor>> Piezas; };
	FRecuentoQA RecuentoQA() const;
	/** Deja la mina a medio saquear: quita fauna y un recurso y abre un cofre. */
	void SaquearQA(int32 Bichos);
	int32 RepartosQA=0;
	bool PasoNidoQA(APawn* P,FVector& Destino) const;
#endif
	FVector DesfaseGruta() const { return bPozo ? FVector(12500, 0, -3000) : FVector::ZeroVector; }
	FTransform Vista(int32 i) const;
	FString NombreVista(int32 i) const;

private:
	struct FTramoVia { FVector A,B; int32 Id,Modo; };
	struct FAgujaVia
	{
		FVector Pos;
		TWeakObjectPtr<UStaticMeshComponent> Ruta[2],Brazo;
		bool Alterna=false;
		float Angulo=0;
	};
	TArray<FTramoVia> Rieles;
	TArray<FAgujaVia> Agujas;
	void MontarAgujas();
	void SeleccionarVia(int I,bool Alterna);
	void AnimarPalancas(float Dt);
	struct FLote
	{
		UInstancedStaticMeshComponent* M = nullptr;
		UMaterialInstanceDynamic* Mat = nullptr;
	};
	FLote Lote(const TCHAR* Nombre, UStaticMesh* Malla, const FLinearColor& Color, float Brillo, float Metal, float Rugosidad, bool bColision);
	void Armar();
	void ArmarCueva();
	void ArmarPlataforma();
	void ArmarColonia();
	void ArmarGruta();
	void ArmarLuces();
	UPointLightComponent* Luz(const FVector& Donde, const FLinearColor& Color, float Candelas, float Radio, bool bSombra = false);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Raiz;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Lotes;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MatsLatido;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MatEmergencia;
	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> LucesEmergencia;
	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> LucesFalla;
	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> LucesBio;
	TArray<FVector> SectoresQA;
	FVector ArenaIria = FVector::ZeroVector;
	bool bDormida = false;
	FLote PisoArena, BronceArena, PulsoArena;
	void MontarArena();
	bool ActivarArena(APawn* P,bool Usar);

	// Mallas hechas en Blender (Arte/Minas). Si existen, reemplazan las figuras simples.
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Piezas3D;
	bool bMallas3D = false;
	bool bPozo = false;
	void PonerMallas3D();

	// Plataformas inestables: tiemblan al pisarlas y se caen; vuelven a los segundos.
	struct FPlataforma
	{
		TObjectPtr<UStaticMeshComponent> Pieza;
		FVector Origen;
		FVector Tam;
		float TPisada = -1.f;
		float TCaida = -1.f;
	};
	TArray<FPlataforma> Plataformas;
	void ActualizarPlataformas(float Dt);

	TWeakObjectPtr<ANaveExterior> NaveAterrizada;
	TArray<TWeakObjectPtr<AMonstruoPrueba>> Monstruos;
	struct FCofreVeta
	{
		FVector Acceso,Frente;
		int32 Sector=0;
		FVector Pos;
		int32 Id;
		int32 Grado=0;
		TWeakObjectPtr<UStaticMeshComponent> Caja;
		TWeakObjectPtr<class UBoxComponent> Tope;
		bool Abierto=false;
		bool Recogido=false;
		static constexpr float DuracionApertura=.48f;
		float DesdeApertura=0,AlturaPremio=218.f;
		TWeakObjectPtr<class USkeletalMeshComponent> Premio;
		TWeakObjectPtr<UStaticMeshComponent> HaloPremio;
		TWeakObjectPtr<UPointLightComponent> LuzPremio;
		TWeakObjectPtr<class UDatosObjetoJE> Reliquia;
		TWeakObjectPtr<UStaticMeshComponent> Tapa;
	};
	struct FTrampaVeta
	{
		FVector Pos;
		float Reloj=0;
		TWeakObjectPtr<UStaticMeshComponent> Modelo;
	};
	struct FLlaveVeta
	{
		FVector Pos;
		int32 Grado=0;
		TWeakObjectPtr<UStaticMeshComponent> Modelo;
	};
	TArray<FLlaveVeta> Sueltas;
	int32 Llaves[3]={};
	void GuardarLlaves() const;
	bool PerfilLlaves() const;
	void DistribuirBotin(TOptional<int32> Semilla = {});
	void MontarSondeo();
	void MontarSima();
	void PoblarSima();
	int32 JugadoresNido=0;
	void ActualizarSima(APawn* P,FVector Local);
	bool bNidoPoblado=false;
    bool bNahraVencida=false;
    int32 Historia=0;
    void MontarHistoria();
	void MontarGuia();
	void ColocarTachas(int32 Intentos);
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Tachas;
	bool MetaGuia(const FVector& Local,FVector& Meta) const;
	void ActualizarGuia(const FVector& Local);
	static constexpr double AltoHaz=1100.;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> HazGuia;
	UPROPERTY() TObjectPtr<class UPointLightComponent> LuzGuia;
    TArray<UInstancedStaticMeshComponent*> BalizasHistoria;
	TWeakObjectPtr<class AAracnidoVeta> Matriarca;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Garganta;
	TArray<TWeakObjectPtr<class AAracnidoVeta>> Aranas;
	TArray<UStaticMeshComponent*> Cria,ColoniaAerea,AlasSima,Fragmentos;
	void RearmarSondeo();
	void IniciarMotor(float Desde=0.f);
	void RomperGeoda();
	void ActualizarSondeo(float Dt);
	UPROPERTY() TObjectPtr<class USceneCaptureComponent2D> Sensor;
	UPROPERTY() TObjectPtr<class UPostProcessComponent> AmbienteVeta;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> PolvoVeta;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> RachasArena;
	float IntensidadArena=0.f;
	UPROPERTY() TObjectPtr<class UAudioComponent> ZumbidoTaladro;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BrocaMovil;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> CoronaVeta;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Azurita;
	UPROPERTY() TObjectPtr<UPointLightComponent> LuzCasco;
	UPROPERTY() TObjectPtr<UPointLightComponent> LuzGema;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Prismas;
	TArray<FTransform> FormaInicial;
	FLote Pulsador, Progreso, Virutas;
	float SegundosSondeo=-1, GiroSondeo=0, RelojSensor=0;
	FLote Astillas, Descargas;
	bool FracturaOida=false;
	void MontarAscensor();
	friend class AExploradorVeta;
	void SincronizarMaquinas(FIntVector D);
	void MoverElevador(float Dt);
	void CerrarMuelle(int32 Nivel,bool Cerrar);
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> PisoElevador;
	// Lotes mantiene vivos los componentes de la cabina y los dos accesos.
	UInstancedStaticMeshComponent *Baranda=nullptr, *Piloto=nullptr, *GuiaMovil=nullptr, *Reja=nullptr, *RejaSur=nullptr;
	UInstancedStaticMeshComponent* Portones[5]={};
	double AlturaElevador=0.,AvanceElevador=0.;
	bool EnMarcha=false;
	int32 PisoOrigen=0,PisoDestino=0;
	void IniciarViaje(int32 Origen,int32 Destino);
	bool bPacifico=false;
	bool EncuentrosListos=false;
	TArray<FCofreVeta> Cofres;
	TArray<FTrampaVeta> Trampas;
	void CrearTrampa(FVector P);
	void ProcesarTrampas(float Dt,const TArray<FVector4>* Replica=nullptr);
	TWeakObjectPtr<AMonstruoPrueba> Guardianes[2];
	bool Derrotado[2]={false,false};

	void ConstruirEncuentros();
	FRandomStream AzarFauna;
	TArray<FVector> AnclasFauna;
	float ProximaOla=19;
	int32 NivelActual=0;
	bool LugarFauna(FVector& Pie,float Radio) const;
	bool CrearFauna(FVector Centro,int32 Nivel,bool Refuerzo);
	void Reforzar(float Dt,APawn* P,FVector Pie,int32 Jugadores=1);
	bool SoporteVeta(const FHitResult& H) const;
	void CompletarCofres(int32 Meta,const TArray<FVector>& Anteriores);
	void CrearCentinela();
	void PoblarFauna(int32 Cantidad);
	void ActualizarPatrulla(float Dt);
	FVector UltimoCentinela=FVector::ZeroVector;
	int32 MaxJugadores=1;
	double TiempoPatrulla=0;
	int32 TurnoOla=0;
	void ReiniciarEncuentros();
	void ActualizarEncuentros(float Dt);
	void MontarTurno();
	void EscucharTurno();
	bool bSonidoTurno=false;
	float ProximaEscucha=1.f;
	UPROPERTY(Transient) TObjectPtr<class USoundMix> PausaTurno;
	float Tiempo = 0.f;
};
