// Filo: espadachin veloz con katana. Kit:
//  - V: cámara frontal. Mantener B: gestos.
//  - Clic izquierdo: combo de 3 cortes; el tercero aturde.
//  - Q "Paso fantasma": apareces detras del monstruo que apuntas, lo cortas y lo aturdes.
//  - Clic derecho (mantener) "Guardia de acero": bloqueas; si lo pulsas justo antes del golpe, parry y contraataque.
//  - R "Circulo de filos": te quedas en el centro en pose; todo lo que entre a la zona recibe tajos.
// Ademas: corre rapido y tiene doble salto.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "ImpactosArcher.h"
#include "CaidaJE.h"
#include "KitFilo.generated.h"

struct FImpactoJE;

class AEnemigoJE;
class ACharacter;
class UInputAction;
class UMovimientoFilo;
class UMotionWarpingComponent;
class UAnimMontage;
class UAnimSequence;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class SHudFilo;
class UComponenteProgresionJE;
class UComponentePartidaJE;
class UComponenteEquipoJE;
class UComponenteCombateJE;
class UDatosArmaJE;

/**
 * Tajo: una media luna de luz que se dibuja de la cola a la punta y deja una estela que se apaga.
 * Centro = centro de la curva. Con Giro, el eje X apunta hacia donde se abomba la media luna
 * y el corte va de -Y a +Y (con bInvertir, de +Y a -Y).
 */
/** Ataque o habilidad de Filo apretado antes de tiempo (ver UKitFilo::AccionGuardada). */
enum class EAccionGuardadaFilo : uint8 { Nada, Ligero, Pesado, Paso, Circulo };

UCLASS(NotPlaceable)
class JEANERICK_API AEfectoTajo : public AActor
{
	GENERATED_BODY()

public:
	AEfectoTajo();
	virtual void Tick(float DeltaSeconds) override;

	static AEfectoTajo* Crear(UWorld* World, const FVector& Centro, const FRotator& Giro, float Radio, const FLinearColor& Color,
		float Vida = 0.24f, bool bInvertir = false, float Brillo = 6.f);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Hoja;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Mat;

	float Radio = 150.f;
	float Vida = 0.24f;
	float Edad = 0.f;
	float Brillo = 6.f;
	bool bInvertir = false;
	TWeakObjectPtr<AActor> Portador;
	FVector OrigenPortador = FVector::ZeroVector;
};

/** Nube de niebla: bolas de humo que salen, crecen, suben un poco y se desvanecen. */
UCLASS(NotPlaceable)
class JEANERICK_API AEfectoNiebla : public AActor
{
	GENERATED_BODY()

public:
	AEfectoNiebla();
	virtual void Tick(float DeltaSeconds) override;

	/** Tam = 1 es una nube del tamano de una persona. */
	static void EstelaPaso(UWorld* World,const FVector& Inicio,const FVector& Fin);
	static AEfectoNiebla* Crear(UWorld* World, const FVector& Donde, float Tam = 1.f, float Vida = 0.9f, int32 NumBolas = 10, bool Eclipse=false);

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Bolas;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Mats;

	TArray<FVector> Salida;
	double LongitudPaso=0.;
	TArray<float> Escala;
	TArray<float> Retraso;
	float Tam = 1.f;
	float Vida = 0.9f;
	float Edad = 0.f;
};

/** Algo que el kit hace unos instantes despues. */
struct FPendienteFilo
{
	float Falta = 0.f;
	TFunction<void()> Que;
};

/** Icono de una habilidad en el HUD (se dibujan con lineas en HudFilo.cpp). */
enum class EIconoHabilidadFilo : uint8 { Combo, Fuerte, Guardia, Esquivar, Paso, Circulo, Picada };

/** Lo que el HUD y la pantalla de controles muestran de una habilidad. */
struct FHabilidadHudFilo
{
	EIconoHabilidadFilo Icono = EIconoHabilidadFilo::Combo;
	const TCHAR* Nombre = TEXT("");
	const UInputAction* Accion = nullptr;
	/** Segundos que faltan y los que dura completo (0 = no tiene enfriamiento). */
	float Restante = 0.f;
	float Espera = 0.f;
	bool bActiva = false;
	bool bSinManos = false;
	/** Antes de la tecla en el HUD (la picada es la F en el aire: "Aire F"). */
	FString Prefijo;
};

UCLASS(ClassGroup = (JeanErick), meta = (BlueprintSpawnableComponent))
class JEANERICK_API UKitFilo : public UActorComponent
{
	GENERATED_BODY()

public:
	UKitFilo();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Llena un arma con la katana de Filo: combo de 3 cortes, ataque fuerte cargable, corte en retirada y picada.
	 *  Se usa si no existe /Game/Datos/Armas/DA_Katana_Filo (y para crear ese asset desde Python). */
	UFUNCTION(BlueprintCallable, Category = "Filo")
	static void LlenarKatana(UDatosArmaJE* Arma);

	/** Todos los Filo en juego (para que los monstruos les avisen y les peguen). */
	static TArray<UKitFilo*> Kits();

	/** Un monstruo te pega (aqui se resuelve el bloqueo y el parry). */
	/** bImparable: la guardia no lo bloquea (ataques marcados como no bloqueables). */
	void RecibirGolpe(AEnemigoJE* Monstruo, float Dano, bool bImparable = false, TOptional<FVector> Epicentro = {});
	void RecibirVeneno(float Dano);
	float DosisReciente() const { return PulsoVeneno>0 ? UltimaDosis : 0.f; }

	/** Si devuelve true, el kit no lee teclas (por ejemplo, con la terminal abierta). */
	TFunction<bool()> Bloqueado;
	/** Donde reaparece si se cae. */
	enum class EZona { Tienda, Nave, Sala, Veta };
	TFunction<EZona()> Zona;
	TFunction<FTransform(EZona)> PuntoReaparicion;
	EZona ZonaMuerte = EZona::Tienda;
	FText DestinoMuerte() const;
	#if JE_PANEL_PRUEBAS
	bool VueloLab=false, InmortalLab=false, SinRecargaLab=false;
	float RapidezLab=1.f;
#endif
	bool EnGracia() const {
		return EstaMuerto() || Gracia > 0.f || EsperandoSalida(); }
	bool EsperandoSalida() const;
	bool EligiendoGesto() const { return RuedaSocial.IsValid(); }
	bool EnPatrulla() const { return Explorador.IsValid(); }
	float Gracia = 0.f;

	// Ajustes
	float VidaMax = 100.f;

	/** Defensa propia de Filo (PROVISIONAL): pelea pegado al rival. Archer empieza sin ella. 20 quita un 17 % a cada golpe. */
	static constexpr float DefensaFilo = 20.f;
	float EsperaPaso = 5.f;
	float EsperaCirculo = 12.f;
	/** Picada (F en el aire): habilidad especial con enfriamiento, para que no se pueda repetir sin parar. */
	float EsperaPicada = 6.f;
	float EsperaEsquivar = 0.6f;
	float DuracionCirculo = 3.f;
	float RadioCirculo = 450.f;
	float VentanaParry = 5.f / 30.f;   // cuadros 1 a 5 de Filo_Desvio

	// ---------- Para la interfaz (HudFilo, MenuJuego, InterfazJE): solo lectura ----------
	// Vida: vive en los atributos de GAS (asi reliquias y cartas pueden cambiar la vida maxima, la defensa, etc.).
	float VidaActual() const;
	float VidaMaxima() const;
	void HabilidadesHud(TArray<FHabilidadHudFilo>& Salida) const;
	UComponentePartidaJE* DatosPartida() const { return Partida; }
	UComponenteEquipoJE* DatosEquipo() const { return Equipo; }
	UComponenteProgresionJE* DatosProgresion() const { return Progresion; }
	UComponenteCombateJE* DatosCombate() const { return Combate; }
	bool SprintRed() const { return (EntradaRed&64)!=0; }
	bool bEmpujaCarga=false;
	bool bPasajero=false, bPuedeMontar=false, bEnlaceWeb=false;
	TWeakObjectPtr<class ACarretillaJE> VagonGuiado;
	void TomarCarga(class AMuestraVendible* Objeto);
	int32 ManosOcupadas() const;
	/** Manos en la faena de la cocina: [0] izquierda, [1] derecha. Solo es postura, no bloquea pasos ni teclas. */
	struct FTrabajoManos
	{
		FVector Punto[2]={FVector::ZeroVector,FVector::ZeroVector};
		FVector Dedos[2]={FVector::ForwardVector,FVector::ForwardVector};
		float Peso[2]={0.f,0.f};
		bool bLocal[2]={false,false};   // punto en el espacio de la malla (la bandeja) o del mundo (un utensilio)
		bool bActivo=false, bPlato=false;
	};
	FTrabajoManos Trabajo;
	float AlturaRecogida() const;
	void CaerAlVacio();
	TWeakObjectPtr<class AMuestraVendible> CargaManual;
	bool PuedeEmpujar() const;
	bool ControlBloqueado() const { return Bloqueado && Bloqueado(); }
	bool EstaMuerto() const { return Muerto > 0.f; }
	/** Segundos desde que cayo (0 si esta vivo). */
	float TiempoCaido() const { return Muerto > 0.f ? DuracionMuerte - Muerto : 0.f; }
	/** Bajas y objetos perdidos de la partida que acaba de terminar. */
	const FString& ResumenMuerte() const { return TextoMuerte; }
	/** 1 al recibir un golpe y baja a 0. */
	float DestelloDano() const { return Destello; }
	// Estados que el HUD muestra como efectos activos.
	bool ElegirArcher(bool Nuevo) { return ElegirPersonaje(Nuevo ? 1 : 0); }
	/** 0 Filo, 1 Archer, 2 Vado, 3 Brasa, 4 Giro (PROVISIONAL). */
	bool ElegirPersonaje(int32 Cual);
	int32 IdPersonaje() const { return bArcher ? 1 : bVado ? 2 : bBrasa ? 3 : bGiro ? 4 : 0; }
	bool EsVado() const { return bVado; }
	bool EsGiro() const { return bGiro; }
	/** Carga de Giro, 0 a 6. */
	float CargaGiro() const;
	/** Va a fondo con la C. */
	bool AFondoGiro() const;
	/** Lanza, quiebro, taladro y vortice de Giro usan el clip de cuerpo entero aunque se mueva. */
	bool CuerpoEnteroGiro() const;
	bool EsBrasa() const { return bBrasa; }
	/** Calor de Brasa, 0 a 100. */
	float CalorBrasa() const;
	bool BlancoBrasa() const;
	/** Embestida, martillazo, puerta y desafio de Brasa usan el clip de cuerpo entero aunque se mueva. */
	bool CuerpoEnteroBrasa() const;
	void VerTrazosBrasa(const TArray<struct FTrazoVado>& Trazos);
	/** Reaccion propia al golpe. Devuelve false si no es Brasa. */
	bool DolerBrasa();
	/** Lo que todavia absorbe el escudo que da el Desafio de Brasa a su companero. */
	float EscudoBrasa=0, FinEscudoBrasa=0;
	bool EsFilo() const { return !bArcher && !bVado && !bGiro && !bBrasa; }
	/** Rumbo, la pasiva de Vado. Clase: 0 companero, 1 carga, 2 salida. */
	struct FMarcaRumbo { FVector Sitio; int32 Clase; const TCHAR* Nombre; };
	void RumboVado(TArray<FMarcaRumbo>& Salida) const;
	bool DesvioAbierto() const;
	/** Patrulla online: lo que llega del anfitrion. */
	void VerTrazosVado(const TArray<struct FTrazoVado>& Trazos);
	void VerPuertasVado(const struct FPuertasVado& Puertas);
	void LlevadoVado(const FVector& Destino,const FVector& Suelo,bool Caida,float Giro=0);
	int32 PuertasQA() const;
	void CerrarPuertasQA();
	int32 DevueltasQA() const;
	static constexpr float PotenciaFilo = 2.8f;
	static constexpr float CorteBase = 20.f;
	static constexpr float FlechaBase = 32.f;
	float AtaquePrimario() const { return bArcher ? FlechaBase : bVado ? 40.f : bGiro ? 24.f : bBrasa ? 40.f : PotenciaFilo * CorteBase; }
	bool EsArcher() const { return bArcher; }
	// El arco pasa a la espalda cuando la izquierda hace otra cosa.
	bool ArcoGuardado() const;
	// 0 en reposo, 1 con el arco orientado al blanco.
	float ArcoApuntado=0.f;
	FQuat GiroSuelta=FQuat::Identity;
	bool UsaFuego() const { return bFuego; }
	FImpactosArcherJE ImpactosArcher() const;
	bool EnHumo() const { return bArcher && HumoRestante>0.f && !EstaMuerto(); }
	float FraccionHumo() const { return HumoRestante/2.f; }
	uint32 GolpesRecibidos = 0;
	bool BlancoVisual(FVector& Punto) const;
	float TensionArco() const { return CargaArco; }
	float TiempoCenit() const { return FMath::Max(0.f,FinCenit-Reloj); }
	bool IndicadoresArcher(FVector2D& Blanco,FVector2D& Especial,bool& Lluvia,bool& Tapado) const;
	bool EnGuardia() const { return bGuardia; }
	bool EnArmas() const { return SinUsarKatana <= TiempoParaEnvainar; }
	float GestoVaina() const
	{
		const float T = SinUsarKatana - TiempoParaEnvainar;
		return FMath::SmoothStep(-.44f,-.055f,T)*(1.f-FMath::SmoothStep(.035f,.39f,T));
	}
	bool Esquivando() const { return bVentanaEsquiva && Invulnerable > 0.f; }
#if !UE_BUILD_SHIPPING
	/** Solo para ensayos con cámara fija: aguanta los golpes sin perder vida. */
	void AguantarQA(float Segundos) { Invulnerable = Segundos; }
	void CalentarQA(float Calor);
	bool PuertaQA() const;
#endif
	float PulsoHerida() const { return FMath::Clamp((FinRumboHerida-Reloj)/.72f,0.f,1.f); }
	float RumboHerida() const { return YawHerida; }
	float ProgresoFoco() const;
	float PulsoContacto() const { return FMath::Clamp((FinContacto-Reloj)/.155f,0.f,1.f); }
	bool ContactoFuerte() const { return bContactoFuerte; }
	/** El golpe que dio este jugador, en su propia pantalla: vibra el mando y, en el invitado, también sacude la cámara. */
	void SentirGolpe(uint8 Marca, float Hecho);
	/** Vibración del mando, solo si se está jugando con él. Grave = motor grande, Agudo = motor chico (0 a 1). */
	void Vibrar(float Grave, float Agudo, float Segundos);
	bool EnCirculo() const { return TiempoCirculo > 0.f; }
	FString MensajeVisible() const { return MensajeRestante > 0.f ? TextoMensaje : FString(); }
	FLinearColor MensajeColor() const { return ColorMensaje; }

private:
	void ActualizarGestos(ACharacter* C,APlayerController* PC,bool Disponible);
	void CerrarRueda(APlayerController* PC);
	void CerrarRetrato(APlayerController* PC);
	TWeakObjectPtr<class ACameraActor> Retrato;
	TSharedPtr<class SWidget> RuedaSocial;
	TWeakObjectPtr<UAnimMontage> GestoActual;
	uint8 IdGesto=0;
	void MostrarGesto(class UAnimInstance* Anim,uint8 Id);
	FVector2f DesplazamientoGesto=FVector2f::ZeroVector;
	bool BAnterior=false;
	uint32 UltimosGolpesSocial=0;
	TWeakObjectPtr<class UAudioComponent> CuerdaArco;
	bool bVado=false;
	TSharedPtr<struct FEstadoVado> Vado;
	friend struct FEstadoVado;
	bool bGiro=false;
	TSharedPtr<struct FEstadoGiro> EstadoGiro;
	friend struct FEstadoGiro;
	bool bBrasa=false;
	TSharedPtr<struct FEstadoBrasa> EstadoBrasa;
	friend struct FEstadoBrasa;
	void AjustarCuerpo(bool Antes);
	bool bArcher=false, Tensando=false;
	float CargaArco=0, HastaDaga=0, DuracionArco=0;
	float FinSueltaVisual=-1.f;
	bool bFuego=false;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> LuzRayo;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> LuzFuego;
	struct FHeridaArcher
	{
		TWeakObjectPtr<AEnemigoJE> Rival;
		bool Fuego;
		int Restantes;
		float Proxima;
	};
	TArray<FHeridaArcher> Heridas;
	TWeakObjectPtr<AEnemigoJE> BlancoAturdido;
	float FinConfirmacionAturde=0, FinConfirmacionEspalda=0, FinConfirmacionRayo=0;
	uint8 SaltosConfirmados=0;
	void Herir(AEnemigoJE* Rival,bool Fuego);
	void ActualizarHeridas();
	void ArcoElectrico(FVector A,FVector B);
	void Encadenar(AEnemigoJE* Primero,FVector Origen,float Dano);
	bool PideRetroceso() const;
	bool SaltarUmbral(FVector D);
public:
	/** Blink de Archer: el salto en el aire. Lo llama CheckJumpInput en el dueño y en el servidor. */
	bool Blink();
	bool PuedeBlink() const;
	bool BlinkRecobrado() const;
	void PrepararPruebaTecho();
	void EfectosBlink(FVector Inicio,FVector Fin);
	void OcultarBlink(bool Fuera);
	int32 CargasBlink() const { return BlinkCargas; }
	/** De 1 a 0 tras recuperar las dos cargas. */
	float AvisoBlink() const { return FMath::Clamp((FinAvisoBlink-Reloj)/.35f,0.f,1.f); }
private:
	int32 BlinkCargas=2;
	TArray<TWeakObjectPtr<USceneComponent>> OcultasBlink;
	float UltimoBlink=-10.f;
	float FinAvisoBlink=-1.f;
	struct FSaeta
	{
		TWeakObjectPtr<UStaticMeshComponent> Visual;
		TWeakObjectPtr<UStaticMeshComponent> Estela;
		TWeakObjectPtr<UStaticMeshComponent> VeloDaga;
		TWeakObjectPtr<AEnemigoJE> Marca;
		FVector Vel=FVector::ZeroVector;
		float Dano=0,Vida=0,Espera=0;
		bool bSono=false;
		bool Hoja=false;
		bool Fuego=false;
		bool Aturde=false;
		bool Explosiva=false;
	};
	TArray<FSaeta> Saetas;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LuzUmbral;
	UPROPERTY(Transient)
	TObjectPtr<class UPointLightComponent> ResplandorArco;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> FocoUmbral;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MatFoco;
	void CrearSaeta(FVector Desde,FVector Hasta,float Fuerza,float Rapidez,float Alcance,float Retardo,bool Hoja);
	void VolarSaetas(float Dt);
	FVector MiraUmbral(float Alcance,bool* Adquirido=nullptr) const;
	FVector DestinoEspecial=FVector::ZeroVector;
	float FinIndicador=0.f;
	bool bMarcaLluvia=false;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Clavadas;
	int32 SiguienteClavada=0;
	void ForjaUmbral(bool Paso,bool Lluvia,bool Aereo);
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> ArmasArcher;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> AnimTensar;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> AnimSoltarArco;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> AnimDaga;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> AnimCenit;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> AnimCielo;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> AnimRepliegue;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LuzCenit;
	float FinCenit=0.f;
	bool SoltarCenit=false;
	TWeakObjectPtr<UAnimMontage> GestoCenit;
	void TerminarCenit(bool Disparar);
	void MoverManto(float Dt);
	float VueloManto=0, VelManto=0, SesgoManto=0, TelaLista=0;
	int32 PulsoCenit=0;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> MallaOrla;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> MallaAura;
	TWeakObjectPtr<UStaticMeshComponent> Aura[2];
	void ActualizarAura(float Tiempo);
	void ApagarAura();
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> Aguja;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> FlechaNormal;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Aletas;
	struct FOrla
	{
		TWeakObjectPtr<UStaticMeshComponent> M;
		float Tiempo=0,Duracion=0,Radio=0,Giro=0;
		bool Recoger=false;
	};
	TArray<FOrla> Orlas;
	void Orla(FVector P, FVector Normal,float Radio,float Duracion,bool Recoger=false,float Giro=1.f);
	void AnimarOrlas(float Dt);
	void EstallarCenit(const FVector& Punto,AEnemigoJE* Directo,float Dano);
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> LanzamientoHumo;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> VeloHumo;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> FrascoHumo;
	TWeakObjectPtr<UAnimMontage> GestoHumo;
	void MostrarVelo(bool Activo);
	TWeakObjectPtr<UAnimMontage> PoseTiro;
	FDelegateHandle EnlaceArco;
	void ColocarArco();
	void AccionesArcher(float Dt,bool Libre,bool Flecha,bool Cuchillo,bool Cancelar);
	void DispararArcher();
	/** La prueba -PruebaInterfaz pone enfriamientos, dano y muerte para las capturas. */
	friend class UInterfazJE;
	friend class ANaveTiendaBlockout;
	friend class AExploradorVeta;
	friend class AJeanErickCharacter;
	TWeakObjectPtr<class AExploradorVeta> Explorador;
	uint8 EntradaRed=0;
	uint8 EsperandoSoltarRed=0;
	bool SuspenderEntradaRed=false;
	TWeakObjectPtr<class ULocalPlayer> JugadorHud;
	static constexpr float DuracionMuerte = 2.8f;
	FString TextoMuerte;
	void MostrarVeneno(float Perdida);
	float PulsoVeneno=0.f, UltimaDosis=0.f;
	float Destello = 0.f;

	ACharacter* Personaje() const;
	void Combo();
	/** Ataque fuerte: salta hacia adelante (root motion) y corta en diagonal; con un monstruo apuntado cerca,
	 *  Motion Warping hace que el salto termine justo delante de el. */
	void AtaqueFuerte();
	void Picada();
	/** Esquivar: voltereta hacia donde apunta el control (o hacia adelante), invulnerable un momento. */
	void Esquivar();
	void Morir();
	/** Toca un montaje (en la seccion dada). Devuelve false si no esta. */
	bool TocarMontaje(UAnimMontage* Montaje, float Velocidad, FName Seccion = NAME_None);
	/** Prueba automatica (-PruebaFilo): camina, corre, frena, gira, salta, esquiva y ataca, y anota todo en el log. */
	void PrepararPrueba();
	void MedirPrueba(float Dt);
	/** Capturas de validacion (-PruebaVistas): corre en linea recta y saca fotos de lado, de frente y de atras del
	 *  Normal Run, el Ninja Run y las dos transiciones (Saved/Vistas). */
	void PrepararVistas();
	/** Prueba de combate (-PruebaCombate): pone un monstruo de prueba delante y usa combo, fuerte, Paso fantasma
	 *  y Circulo; el log anota dano, reacciones, stagger, enfriamientos y feedback. Cierra sola. */
	void PrepararPruebaCombate();
	/** Fotos del equipo (-PruebaEquipo): Filo sin nada, con nodachi + casco + grebas, y otra vez tras una partida
	 *  nueva, de frente, de lado y de atras (Saved/Vistas/equipo_*). */
	void PrepararPruebaEquipo();
	void Foto(const FString& Nombre);
	void PasoFantasma();
	void EmpezarCirculo();
	void TerminarCirculo();
	void ActualizarCirculo(float Dt);
	void PegarEnArco(float Alcance, float Dano, float Aturde, float Ancho = 0.25f, FGameplayTag Tipo = FGameplayTag());
	/** Dano comun del juego: aplica multiplicadores y critico de los atributos y avisa a reliquias y cartas. */
	void Danar(AActor* Objetivo, float DanoBase, const FVector& Desde, FGameplayTag Tipo);
	/** Velocidad de Filo mientras ataca (1 = normal). */
	static constexpr float FactorAlAtacar = 0.45f;
	/** Golpe de habilidad por el camino del combate (GolpeDirecto). bFeedback = false: sin pausa, sacudida ni sonido. */
	void Golpear(AActor* Objetivo, float DanoBase, const FVector& Desde, FGameplayTag Tipo, const FImpactoJE& Impacto, bool bFeedback);
	/** Avisa un evento (esquivar, parry, recibir dano) a reliquias y cartas. */
	void Avisar(FGameplayTag Evento);
	/** Enfriamiento real de una habilidad: la base menos el atributo ReduccionEnfriamiento (tope 90%). */
	float Enfriamiento(float Base) const;
	void FijarVida(float Nueva);
	void TocarSeccion(UAnimMontage* Montaje, FName Seccion, float Velocidad = 1.3f);
	/** Toca una animacion de katana en el slot del cuerpo. Devuelve false si no esta (y se usa la de respaldo). */
	bool TocarAnim(UAnimSequence* Anim, float Velocidad, float Entrada = 0.06f, float Salida = 0.2f, int32 Vueltas = 1);
	/** Algo que pasa unos instantes despues (el tajo cuando la espada ya va pasando, el golpe, etc.). */
	void Despues(float Segundos, TFunction<void()> Que);
	/** Tajo del combo, puesto alrededor del personaje (Adelante, Derecha, Arriba en cm). */
	void TajoDelCombo(int32 Paso);
	void ActualizarBurbuja(float Dt, bool bVisualRed=false);
	void MostrarBurbuja(bool bVisible);
	/** Donde esta la hoja durante la guardia (ahi caen los golpes bloqueados). */
	FVector PuntoDeGuardia() const;
	void ChispasGuardia(FVector Choque);
	void CortePasoVisual(float Vel);
	void CorteRespuesta(FVector Sobre,float Rumbo);
	void MirarHacia(const FVector& Punto);
	void MirarComoLaCamara();
	AEnemigoJE* ObjetivoApuntado() const;
	/** Ayuda al apuntar los ataques: el enemigo mas razonable cerca y hacia donde mira la camara (o pegado a Filo). */
	AEnemigoJE* ObjetivoDelAtaque() const;
	void Mensaje(const FString& Texto, const FLinearColor& Color, float Segundos = 1.2f);
	void CrearHud();

	UPROPERTY()
	TObjectPtr<UAnimMontage> MontajeCombo;
	UPROPERTY()
	TObjectPtr<UAnimMontage> MontajeCargado;
	float RumboCortes = 0.f;

	// Animaciones de katana (Arte/Filo/anim.py).
	UPROPERTY()
	TArray<TObjectPtr<UAnimSequence>> AnimCortes;
	UPROPERTY()
	TObjectPtr<UAnimSequence> AnimPaso;
	// Mantener los recursos de los cortes residentes antes del primer ataque.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> RecursosCorte;
	UPROPERTY()
	TObjectPtr<UAnimSequence> AnimCirculoCarga;
	UPROPERTY()
	TObjectPtr<UAnimSequence> AnimCirculoFinal;
	UPROPERTY()
	TObjectPtr<UAnimSequence> AnimGuardia;

	UPROPERTY()
	TArray<TObjectPtr<class UNiagaraComponent>> EstelasCirculo;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> AroPiso;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MatAro;
	FVector CentroCirculo = FVector::ZeroVector;
	float TiempoBurbuja = 0.f;   // desde que empezo el circulo
	float FinBurbuja = 0.f;

	TArray<FPendienteFilo> Pendientes;

	TSharedPtr<SHudFilo> Hud;

	/** Atributos, reliquias, cartas y pasivas de Filo (GAS). */
	UPROPERTY()
	TObjectPtr<UComponenteProgresionJE> Progresion;
	/** Lo ganado en la partida actual (se pierde al morir o al empezar otra). */
	UPROPERTY()
	TObjectPtr<UComponentePartidaJE> Partida;
	/** Arma y armadura visibles de la partida (Sistema/EquipoJE). */
	UPROPERTY()
	TObjectPtr<UComponenteEquipoJE> Equipo;
	/** Anota en el log los atributos que cambian los objetos de partida (pruebas). */
	void AnotarAtributos(const TCHAR* Cuando) const;

	/** Combos, ventanas, carga y feedback de impacto con la katana (Sistema/ComponenteCombateJE). */
	UPROPERTY()
	TObjectPtr<UComponenteCombateJE> Combate;
	/** Una sola intención, con vencimiento y dirección capturada al pulsar. */
	float EsquivaHasta = -1.f;
	float FinContacto = -1.f;
	bool bContactoFuerte = false;
	float HastaVibrar = 0.f;
	bool bVibroFuerte = false;
	bool bPremioEsquiva = false;
	bool bVentanaEsquiva = false;
	float YawHerida=0,FinRumboHerida=0;
	void MarcarHerida(float Rumbo);
	FVector DireccionEsquiva = FVector::ZeroVector;
	void PedirEsquiva();
	/** Ataque o habilidad apretado antes de tiempo: sale en cuanto la tabla de cancelaciones del combate
	 *  lo deja (ComponenteCombateJE::PuedeCancelarCon), o se olvida pasado TiempoBuffer. Gana el ultimo apretado. */
	EAccionGuardadaFilo AccionGuardada = EAccionGuardadaFilo::Nada;
	float AccionGuardadaRestante = 0.f;
	void GuardarAccion(EAccionGuardadaFilo Accion);
	void IntentarAccionGuardada(float DeltaTime);
	void PrepararCombate(ACharacter* C);

	/** Respaldo si no hubiera atributos. */
	float Vida = 100.f;
	float SinDano = 0.f;
	int32 PasoCombo = 0;
	float VentanaCombo = 0.f;
	float Ocupado = 0.f;
	// Montajes de combate (los arma Tools/ConstruirAnimFilo.py) y controles de Enhanced Input.
	UPROPERTY()
	TObjectPtr<UAnimMontage> AMCombo;
	UPROPERTY()
	TObjectPtr<UAnimMontage> AMFuerte;
	UPROPERTY()
	TObjectPtr<UAnimMontage> AMEsquivar;
	UPROPERTY()
	TObjectPtr<UAnimMontage> AMGolpe;
	/** Filo: dash y reaccion al dano con secciones Frente, Atras, Izq y Der (Arte/Katana). Archer usa los dos de arriba. */
	UPROPERTY()
	TObjectPtr<UAnimMontage> AMDash;
	UPROPERTY()
	TObjectPtr<UAnimMontage> AMHerida;
	UPROPERTY()
	TObjectPtr<UAnimSequence> AnimDesvio;
	/** Seccion segun hacia donde queda Rumbo respecto del frente. */
	static FName SeccionRumbo(float Frente, float Rumbo);
	void Herirse(const FVector& Hacia, bool bConRaiz);
	/** Pasado el apoyo, moverse suelta la cola del dash o de la herida. */
	void SoltarReaccion();
	UPROPERTY()
	TObjectPtr<UAnimMontage> AMMuerte;
	UPROPERTY(Transient)
	TObjectPtr<class UPhysicsAsset> FisicaCuerpo;
	FCaidaJE CaidaCuerpo;
	UPROPERTY()
	TObjectPtr<UInputAction> IALigero;
	UPROPERTY()
	TObjectPtr<UInputAction> IAFuerte;
	UPROPERTY()
	TObjectPtr<UInputAction> IAGuardia;
	UPROPERTY()
	TObjectPtr<UInputAction> IAPaso;
	UPROPERTY()
	TObjectPtr<UInputAction> IACirculo;
	UPROPERTY()
	TObjectPtr<UInputAction> IAEsquivar;
	UPROPERTY()
	TObjectPtr<UMovimientoFilo> Movimiento;
	UPROPERTY()
	TObjectPtr<UMotionWarpingComponent> Warping;
	float Invulnerable = 0.f;
	float CdEsquivar = 0.f;
	float CdPicada = 0.f;
	/** Katana envainada: se saca al atacar y se guarda un rato despues. */
	float SinUsarKatana = 10.f;
	UPROPERTY(Transient)
	TObjectPtr<class UPoseableMeshComponent> Isamu;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UAnimSequence>> ClipsIsamu;
	TArray<FTransform> InicioIsamu;
	int32 PoseIsamu = INDEX_NONE;
	float FaseIsamu = 0.f;
	void PrepararIsamu(ACharacter* C);
	void ActualizarIsamu(ACharacter* C, float Dt);
	static constexpr float TiempoParaEnvainar = 3.6f;
	float Muerto = 0.f;
	bool bF = false, bEsq = false;
	// Solo pruebas automaticas: F mantenida y direccion de caminar forzadas.
	bool bPruebaMantenerF = false;
	bool bPruebaLigero = false;
	bool bRepetirCortes = false;
	float MovilidadCorte = 1.f;
	void PasoLibre(ACharacter* C);
	TWeakPtr<struct FRootMotionSource_MoveToDynamicForce> ImpulsoLibre;
	FVector PruebaMover = FVector::ZeroVector;
	// Prueba automatica (-PruebaFilo).
	bool bPrueba = false;
	bool bVistas = false;
	bool bVistasMover = false;
	float YawVista = 90.f;                      // camara respecto a la direccion de carrera (+X): 90 = de lado
	FVector DirPrueba = FVector::ZeroVector;   // respecto a la camara: X adelante, Y derecha
	float EscalaPrueba = 1.f;
	float GiroPrueba = 0.f;                     // grados por segundo de camara
	float RelojPrueba = 0.f;
	float AnotarPrueba = 0.f;
	TMap<FName, TArray<float>> Desliz;          // por estado: cuanto se corrio el pie (cm) en cada apoyo
	bool bContacto[2] = { false, false };
	FVector InicioContacto[2];
	float TiempoContacto[2] = { 0.f, 0.f };
	FName EstadoContacto[2];
	FName EstadoPrevioPrueba;
	float AltoMinimo = 1000.f;
	float PisoPruebaZ = 0.f;
	TArray<float> AltosApoyo;                    // altura de la bola del pie mas baja, en el piso (para calibrar)
	TMap<FName, TArray<float>> RaizDesvio;      // por estado: cuanto se separa el hueso root de la capsula (cm)
	TMap<FString, TArray<FVector>> TelaPos;      // por estado y cadena: punta respecto de la base (espacio del personaje)
	TMap<FString, TArray<float>> TelaVel;        // por estado y cadena: velocidad de la punta respecto de la base
	FVector TelaPrevia[4];
	float TelaEstira = 0.f;
	bool TelaRota = false;
	int32 AvisosTela = 0;
	int32 GolpeCombo = 0;
	float CdPaso = 0.f;
	float PreparacionHumo = 0.f;
	float HumoRestante = 0.f;
	float CdHumo = 0.f;
	float RecargaHumo() const { return FMath::Max(2.f,Enfriamiento(8.f)); }
	float CdCirculo = 0.f;
	float TiempoCirculo = 0.f;
	float TicCirculo = 0.f;
	bool bGuardia = false;
	float InicioGuardia = 0.f;
	float Reloj = 0.f;


	FString TextoMensaje;
	FLinearColor ColorMensaje = FLinearColor::White;
	float MensajeRestante = 0.f;

	bool bIzq = false, bDer = false, bQ = false, bR = false;
	bool bEsperarSoltarArco = false;
	float VelocidadNormal = 600.f;
};
