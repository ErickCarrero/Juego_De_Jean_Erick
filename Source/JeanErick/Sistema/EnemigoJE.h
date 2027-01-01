// Enemigos: datos (UDatosEnemigoJE) + una clase base (AEnemigoJE) con la logica comun de todos:
// quieto, perseguir, TELEGRAFIAR (el ataque se ve venir: el cuerpo avisa y en el piso se dibuja la zona que va a
// golpear), atacar, recuperarse, aguante y STAGGER, knockback, aturdido, muerte y fases de jefe.
//
// Tipos: Normal, Especial, Mini jefe y Jefe. Los mini jefes y jefes muestran su barra de vida arriba en la pantalla.
// Un enemigo nuevo es un Data Asset (vida, aguante, ataques, fases, malla). Si ademas necesita un cuerpo o
// efectos propios, se hace una clase hija y se reescriben las funciones Al... (como AMonstruoPrueba).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/DataAsset.h"
#include "DanoJE.h"
#include "EnemigoJE.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class APawn;
class SWidget;

UENUM(BlueprintType)
enum class ETipoEnemigoJE : uint8
{
	Normal,
	Especial,
	MiniJefe UMETA(DisplayName = "Mini jefe"),
	Jefe
};

UENUM(BlueprintType)
enum class EFormaAtaqueEnemigoJE : uint8
{
	/** Golpe al frente en arco. */
	Frontal,
	/** Todo alrededor. */
	Area,
	/** Se lanza hacia adelante y golpea lo que encuentre en el camino. */
	Embestida
};

USTRUCT(BlueprintType)
struct JEANERICK_API FAtaqueEnemigoJE
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
	FName SonidoAviso = TEXT("Aviso");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
	FName SonidoAtaque = TEXT("Ataque");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
	FName SonidoProyectil = TEXT("Proyectil");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ataque")
	FName Nombre;

	bool bEsquirla=false;
	/** No pega: llama a las crías del jefe. */
	bool bLlama=false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ataque")
	EFormaAtaqueEnemigoJE Forma = EFormaAtaqueEnemigoJE::Frontal;

	/** Se acerca hasta esta distancia (cm) antes de empezar el ataque. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ataque", meta = (ClampMin = "0"))
	float DistanciaParaUsar = 190.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ataque", meta = (ClampMin = "0"))
	float DistanciaMinima = 0.f;

	/** Hasta donde llega el golpe (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ataque", meta = (ClampMin = "0"))
	float AlcanceGolpe = 290.f;

	/** Frontal: 1 = solo justo al frente, 0 = media vuelta. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ataque", meta = (ClampMin = "-1", ClampMax = "1"))
	float AnchoArco = 0.3f;

	/** Embestida: cuanto recorre (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ataque", meta = (ClampMin = "0"))
	float DistanciaEmbestida = 700.f;

	/** Segundos de aviso antes de pegar (cuanto se ve venir). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ataque", meta = (ClampMin = "0.1"))
	float Telegrafo = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ataque", meta = (ClampMin = "0"))
	float Dano = 18.f;

	/** Segundos que queda vulnerable despues de pegar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ataque", meta = (ClampMin = "0"))
	float Recuperacion = 1.1f;

	/** Segundos antes de poder repetir este ataque. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ataque", meta = (ClampMin = "0"))
	float Enfriamiento = 0.f;

	/** Ataques a distancia: rapidez del proyectil (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ataque", meta = (ClampMin = "1"))
	float VelocidadProyectil = 1100.f;

	/** Que tan seguido lo elige entre los que puede usar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ataque", meta = (ClampMin = "0"))
	float Peso = 1.f;

	/** Solo desde esta fase (jefes; 0 = desde el inicio). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ataque", meta = (ClampMin = "0"))
	int32 FaseMinima = 0;

	/** Si la guardia lo puede bloquear y hacer parry. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ataque")
	bool bBloqueable = true;

	/** Color del aviso en el piso (rojo = normal; violeta = imparable, por ejemplo). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ataque")
	FLinearColor ColorAviso = FLinearColor(1.f, 0.25f, 0.12f);
};

/** Fase de jefe: se activa al bajar de cierta vida. */
USTRUCT(BlueprintType)
struct JEANERICK_API FFaseEnemigoJE
{
	GENERATED_BODY()

	/** Vida (0 a 1) a la que empieza esta fase. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fase", meta = (ClampMin = "0", ClampMax = "1"))
	float UmbralVida = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fase", meta = (ClampMin = "0.1"))
	float MultVelocidad = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fase", meta = (ClampMin = "0"))
	float MultDano = 1.2f;

	/** < 1 = avisa menos tiempo (mas dificil). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fase", meta = (ClampMin = "0.2"))
	float MultTelegrafo = 0.85f;

	/** Texto que aparece en la barra de jefe al entrar a la fase. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fase")
	FText Aviso;
};

UCLASS(BlueprintType)
class JEANERICK_API UDatosEnemigoJE : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(TEXT("Enemigo"), GetFName()); }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
	FName BancoAudio = TEXT("Acechador");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
	FName SonidoPaso = TEXT("Paso");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
	FName SonidoReposo = TEXT("Reposo");

	/** Al ver a alguien por primera vez. Una vez, no en cada ataque. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
	FName SonidoDescubre = TEXT("Descubre");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
	FName SonidoHerida = TEXT("Herida");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
	FName SonidoStagger = TEXT("Stagger");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
	FName SonidoMorir = TEXT("Morir");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Datos")
	FText Nombre;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Datos")
	ETipoEnemigoJE Tipo = ETipoEnemigoJE::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vida", meta = (ClampMin = "1"))
	float VidaMax = 300.f;

	/** Armadura: 100 = recibe la mitad del dano. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vida")
	float Defensa = 0.f;

	/** Dano que aguanta antes de tambalearse (stagger). 0 = nunca se tambalea. Los pesados restan 50% mas. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vida", meta = (ClampMin = "0"))
	float Aguante = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vida", meta = (ClampMin = "0"))
	float DuracionStagger = 1.4f;

	/** 0 = lo empujan normal, 1 = no se mueve. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vida", meta = (ClampMin = "0", ClampMax = "1"))
	float ResistenciaEmpuje = 0.f;

	/** 0 = se aturde normal, 1 = nunca. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vida", meta = (ClampMin = "0", ClampMax = "1"))
	float ResistenciaAturdir = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movimiento", meta = (ClampMin = "0"))
	float Velocidad = 260.f;

	/** Que tan rapido gira hacia su objetivo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movimiento", meta = (ClampMin = "0"))
	float Giro = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movimiento", meta = (ClampMin = "0"))
	float RadioDeteccion = 1400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movimiento", meta = (ClampMin = "0"))
	float RadioOlvido = 2200.f;

	/** Cono de vision en grados. 360 = ve todo alrededor. De cerca, o si ya esta alerta, no hace falta mirar de frente. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Percepcion", meta = (ClampMin = "0", ClampMax = "360"))
	float AnguloVision = 360.f;

	/** Cuanto mas arriba o mas abajo puede estar el jugador (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Percepcion", meta = (ClampMin = "0"))
	float AlturaVision = 320.f;

	/** Oye correr a esta distancia, aunque haya paredes (cm). 0 = sordo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Percepcion", meta = (ClampMin = "0"))
	float RadioOido = 0.f;

	/** Al descubrir a un jugador, avisa a los enemigos que esten a esta distancia (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Percepcion", meta = (ClampMin = "0"))
	float RadioAlerta = 0.f;

	/** Segundos que sigue de cerca al jugador despues de perderlo de vista (dobla la esquina detras de el). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Persecucion", meta = (ClampMin = "0"))
	float Rastreo = 1.5f;

	/** Segundos que busca por donde lo vio por ultima vez antes de volver a su lugar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Persecucion", meta = (ClampMin = "0"))
	float Memoria = 6.f;

	/** Parte de su velocidad que usa mientras busca. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Persecucion", meta = (ClampMin = "0"))
	float RitmoBusqueda = .9f;

	/** Hasta donde se aleja de su lugar para perseguir (cm). 0 = sin limite. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Persecucion", meta = (ClampMin = "0"))
	float Territorio = 0.f;

	/** Los que disparan se acercan hasta esta parte de su alcance. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Persecucion", meta = (ClampMin = "0.1", ClampMax = "1"))
	float DistanciaTirador = .82f;

	/** Cuanto se adelanta el disparo a quien se mueve: 0 = tira a donde esta, 1 = a donde va a estar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combate", meta = (ClampMin = "0", ClampMax = "1"))
	float Punteria = .3f;

	/** Pausa (al azar entre min y max) despues de cada ataque antes de elegir el siguiente. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combate")
	FVector2D PausaEntreAtaques = FVector2D(0.4f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combate")
	TArray<FAtaqueEnemigoJE> Ataques;

	/** Fases de jefe, de mayor a menor vida (ej. 0.6 y 0.3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combate")
	TArray<FFaseEnemigoJE> Fases;

	/** Jefes que vuelan desde su segunda fase: a que altura del suelo (cm). 0 = no vuela. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vuelo", meta = (ClampMin = "0"))
	float AlturaVuelo = 0.f;

	/** Rapidez en el aire (cm/s). El jugador trota a 600 y corre a 800; en persecucion larga vuela un 30 % mas rapido. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vuelo", meta = (ClampMin = "0"))
	float VelocidadVuelo = 0.f;

	/** Cuantas crias trae cada llamada en la primera fase (una mas por cada fase siguiente). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vuelo", meta = (ClampMin = "0"))
	float CriasPorLlamada = 0.f;

	/** Crias vivas a la vez, como mucho. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vuelo", meta = (ClampMin = "0"))
	float MaxCrias = 0.f;

	/** Vuelve a aparecer en su lugar al morir (munecos de entrenamiento). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Muerte")
	bool bReaparece = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Muerte", meta = (ClampMin = "0"))
	float TiempoMuerte = 5.f;

	// ---------- Presentacion (para enemigos hechos solo con datos) ----------
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion")
	TSoftObjectPtr<UStaticMesh> Malla;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion")
	TSoftObjectPtr<UMaterialInterface> Material;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion")
	FVector EscalaMalla = FVector(1.f);

	/** Altura de la barra de vida sobre el enemigo (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion")
	float AlturaBarra = 215.f;

	/** Color de lo que salpica al recibir golpes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion")
	FLinearColor ColorSangre = FLinearColor(0.32f, 0.004f, 0.006f);

	/** Apagar en robots, fantasmas y todo lo que no sangra. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion")
	bool bSangra = true;

	// ---------- Cuerpo fisico ----------
	/** Radio del cuerpo (cm): bloquea al jugador y es lo que toca la katana. 0 = sale de AlturaBarra. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cuerpo", meta = (ClampMin = "0"))
	float RadioCuerpo = 0.f;

	/** Alto del cuerpo (cm, desde el piso). 0 = el 90% de AlturaBarra. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cuerpo", meta = (ClampMin = "0"))
	float AltoCuerpo = 0.f;
};

UENUM()
enum class EEstadoEnemigoJE : uint8
{
	Quieto,
	Persiguiendo,
	Telegrafiando,
	Atacando,
	Recuperando,
	Stagger,
	Aturdido,
	Muerto
};

UCLASS(Blueprintable)
class JEANERICK_API AEnemigoJE : public AActor, public IObjetivoDanoJE
{
	GENERATED_BODY()

public:
	AEnemigoJE();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Datos del enemigo. Vacio = los que define la clase en LlenarDatosPorDefecto. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemigo")
	TObjectPtr<UDatosEnemigoJE> Datos;

	// IObjetivoDanoJE
	virtual float RecibirDanoJE(const FInfoDanoJE& Info) override;
	virtual bool EstaVivoJE() const override { return EstaVivo(); }
	virtual bool CuerpoGolpeJE(FVector& A, FVector& B, float& Radio) const override;

	void Aturdir(float Segundos);
	/** Lo lleva hacia un lado sin hacerle dano (vortice de Giro). Los pesados resisten igual que a un golpe. */
	void Arrastrar(const FVector& Velocidad);
	/** Deja de ver a ese jugador un rato y va a mirar a Donde (imagen de Giro). */
	void Despistar(APawn* Quien, const FVector& Donde, float Segundos);
	/** Va a por ese jugador un rato, aunque tenga a otro mas cerca (Desafio de Brasa). */
	void Provocar(APawn* Quien, float Segundos);
	/** Lo que se ve, se oye y se siente de un golpe. El anfitrión lo muestra directo y los invitados lo reciben por red. */
	void MostrarImpacto(AActor* Autor, uint8 Marca, float Hecho, const FVector& Donde);
	UFUNCTION(NetMulticast, Unreliable) void VerImpacto(AActor* Autor, uint8 Marca, float Hecho, FVector_NetQuantize Donde, FVector_NetQuantizeNormal Rumbo);
	bool TieneCoraza() const { return UsaProyectilVeta() && !EsVoladorVeta(); }
	void EmitirVoz(FName Evento, float Ganancia=.56f) const;
	float EsperaVoz = 1.f;
	float ProximaQueja = 0.f;
	FVector UltimoApoyo = FVector::ZeroVector;
	bool ApuntaA(APawn* P) const { return Objetivo.Get()==P; }
	bool TurnoLibre(APawn* Jugador) const;
	virtual bool EnVuelo() const { return false; }
	virtual void CancelarProyectil() {}
	/** Quita los disparos propios que entran en un disco y devuelve cuantos eran (Boca de niebla de Vado). */
	virtual int32 TragarDisparos(const FVector& Centro,const FVector& Frente,float Radio,float& Dano) { return 0; }
	void PausarHostilidad(bool Si);
	/** Va a mirar a ese punto un rato, como si hubiera oido algo (ofertas y alarma de Saldo Final). */
	void Atraer(const FVector& Donde, float Segundos) { if(DatosEnUso) SeguirPista(Donde,Segundos); }
	/** Tiene a un jugador delante o le sigue el rastro. */
	bool Ocupado() const { return Objetivo.IsValid() || Tiempo<HastaRastro; }
	/** Panel de pruebas: los enemigos se quedan clavados y el jugador sigue. */
	static inline bool bTodosQuietos=false;
	bool EstaVivo() const { return !bEnPausa && Estado != EEstadoEnemigoJE::Muerto; }
	bool EstaAturdido() const { return Estado == EEstadoEnemigoJE::Aturdido || Estado == EEstadoEnemigoJE::Stagger; }
	bool EstaPreparando() const { return Estado == EEstadoEnemigoJE::Telegrafiando; }
	float UltimoImpacto = 0.f;
	double HoraImpacto = -100.;
	bool CriticoReciente = false;
	// Solo presentación local. Acumula la vida realmente retirada, sin exceso letal.
	float DanoRafaga=0.f;
	int32 GolpesRafaga=0;
	bool CriticoRafaga=false;
	double InicioRafaga=-100.;
	float AlturaIndicador() const { return (DatosEnUso ? DatosEnUso->AlturaBarra : 180.f)+Elevacion(); }
	/** Cuanto se levanta el cuerpo por encima de su lugar en el suelo (jefes en vuelo). */
	virtual float Elevacion() const { return 0.f; }
	/** Invocada por un jefe: ni botin ni saqueo. */
	virtual bool EsCria() const { return false; }
	int32 NivelActual() const { return NivelVeta; }
	/** Cae sin que nadie la golpee (las crias, cuando muere su madre). */
	void Desplomar();
	float VidaActual() const { return Vida; }
	/** Segundos hasta que salga el golpe que esta avisando. */
	float AvisoRestante() const { return EstaPreparando() ? Reloj : 0.f; }
	/** Línea de estado para los ensayos de animación. */
	FString ResumenQA() const { return FString::Printf(TEXT("estado=%d ataque=%d T=%.2f reloj=%.2f"),int32(Estado),Elegido,ProgresoTelegrafo(),Reloj); }
	float VidaMaxima() const;
	void EscalarNivel(int32 Nuevo);

	// ---------- Ajustes (AjustesEnemigoJE y panel de pruebas) ----------
	/** Nombre con el que se guardan sus ajustes. Vacio = no se ajusta. */
	virtual FName ClaveAjustes() const { return NAME_None; }
	const UDatosEnemigoJE* DatosVivos() const { return DatosEnUso; }
	void DatosDeFabrica(UDatosEnemigoJE* Dd) const { LlenarDatosPorDefecto(Dd); }
	/** Cambia un valor con el enemigo ya vivo. */
	void Reajustar(const struct FParametroEnemigoJE& P, float V);
	/** Busca camino, oye y registra la zona aunque no sea de la fauna de la mina (invocados del panel). */
	bool bNavegaSiempre = false;
	/** Los que saca el panel de pruebas mueren de verdad; los de entrenamiento vuelven. */
	bool bUnaVida = false;

	/** Hora del mundo en que empezo su ultimo ataque. */
	double HoraAtaque = -100.;
	/** Que esta haciendo, para el panel de pruebas. */
	enum class EMente : uint8 { Tranquilo, Vuelve, Busca, Persigue, Ataca, Fuera };
	EMente Mente() const;
	/** Dibuja sus radios en el mundo durante un cuadro (solo desarrollo). */
	void DibujarPercepcion() const;
	FText NombreVisible() const;
	ETipoEnemigoJE Tipo() const;

protected:
	virtual bool AcechaEnSima() const { return false; }
	/** Mientras dure no piensa ni se mueve, pero se le puede pegar (maniquies de Saldo Final). */
	virtual bool Congelado() const { return false; }
	/** Rutina propia sin jugador a la vista. Si devuelve true sustituye a la ronda comun. */
	virtual bool Pasear(float Dt, TFunctionRef<void(const FVector&)> Mover) { return false; }
	/** Su embestida acabo contra una pared sin tocar a nadie. */
	virtual void AlChocar() {}
	/** El destino esta en otro piso: el hijo que conoce las escaleras lo lleva por ellas. Devuelve si se ha encargado del paso. */
	virtual bool SubirTras(const FVector& Destino, float Dt, TFunctionRef<void(const FVector&)> Mover) { return false; }
	const FVector& UltimoRastro() const { return UltimaVista; }
	/** Un paso hacia Meta esquivando paredes; false si no encuentra por donde. */
	bool Andar(const FVector& Meta, float Rapidez, float Dt, TFunctionRef<void(const FVector&)> Mover);
	virtual bool EsVoladorVeta() const { return false; }
	virtual bool UsaProyectilVeta() const { return false; }
	/** El cuerpo emite sus pasos cuando apoya el pie; si no, suenan por distancia recorrida. */
	virtual bool PisaConClip() const { return false; }
	/** A quién mira el cuerpo. En los invitados el objetivo no llega por red: el jugador más cercano. */
	APawn* PresaVisual() const;
	float AvisoTotal() const { return TelegrafoTotal; }
	/** Lo que se ve y se oye al cambiar de estado, igual en el anfitrión y en los invitados. */
	void NotarCambio();
	EEstadoEnemigoJE EstadoNotado = EEstadoEnemigoJE::Quieto;
	float ProximoDescubre = 0.f;
	virtual bool EnAire() const { return EsVoladorVeta(); }
	/** Los voladores: su sitio respecto al centro del jugador (cm). */
	virtual float AlturaSobrePresa() const { return 57.f; }
	virtual bool PuedeUsar(const FAtaqueEnemigoJE& A) const { return true; }
	/** Mientras dure, ni se tambalea ni se aturde. */
	virtual bool Firme() const { return false; }
	float MultFase(int32 Que) const;
	/** Se mueve por el aire con inercia: sustituye al andar, y todo desplazamiento pasa por DesplazarVuelo. */
	virtual bool VueloLibre() const { return false; }
	virtual void MoverEnVuelo(float Dt, APawn* Presa) {}
	virtual void DesplazarVuelo(const FVector& Delta) {}
	/** Camino por el suelo hacia un punto; sirve tambien para salir de un rincon volando. */
	FVector RumboVeta(FVector Destino,FVector Directo);
	/** Deja lo que hacia y se queda en su sitio estos segundos, sin ataque elegido. */
	void Interrumpir(float Segundos);
	APawn* PresaVeta() const { return Objetivo.Get(); }
	int32 AtaqueElegido() const { return Elegido; }
	void ImpactarCristal(APawn* P,const FAtaqueEnemigoJE& A) { GolpearA(P,A); }
	void ImpactarVeta(APawn* P) { if (D() && !D()->Ataques.IsEmpty()) AplicarImpacto(P,D()->Ataques[0]); }

	/** Datos por defecto de la clase (si no se asigno un Data Asset). */
	virtual void LlenarDatosPorDefecto(UDatosEnemigoJE* Dd) const;

	// ---------- Para las clases hijas (cuerpo y efectos propios) ----------
	/** Cada cuadro, despues de la logica: mover el cuerpo segun Estado, ProgresoTelegrafo(), etc. */
	virtual void ActualizarCuerpo(float Dt);
	virtual void AlRecibirGolpe(const FInfoDanoJE& Info) {}
	virtual void AlEmpezarAtaque(const FAtaqueEnemigoJE& Ataque) {}
	virtual void AlGolpear(const FAtaqueEnemigoJE& Ataque) {}
	virtual void AlImpactarJugador(APawn* P) {}
	virtual void AlStagger() {}
	virtual void AlMorir() {}
	virtual void AlReaparecer() {}
	virtual void AlCambiarFase(int32 NuevaFase) {}

	/** 0 a 1 durante el aviso del ataque. */
	float ProgresoTelegrafo() const;
	/** 1 al morir, baja a 0 hasta desaparecer o reaparecer. */
	float RestanteMuerte() const;
	const FAtaqueEnemigoJE* AtaqueActual() const;
	const UDatosEnemigoJE* D() const { return DatosEnUso; }
	/** Reaccion corta a cada golpe (estremecerse): el cuerpo se va hacia atras, se ladea y se aplasta un
	 *  poco, y vuelve. Es solo visual (no corta lo que el enemigo estaba haciendo; para eso esta el aguante). */
	float FuerzaGolpeado() const;
	/** Desplazamiento del cuerpo (en el espacio del actor) y ladeo por el ultimo golpe. */
	FVector DesplazamientoGolpe() const;
	FRotator LadeoGolpe() const;

	UPROPERTY(VisibleAnywhere, Category = "Enemigo")
	TObjectPtr<USceneComponent> Raiz;
	/** Malla del Data Asset (enemigos hechos solo con datos). */
	UPROPERTY(VisibleAnywhere, Category = "Enemigo")
	TObjectPtr<UStaticMeshComponent> Malla;
	UPROPERTY(VisibleAnywhere, Category = "Enemigo")
	TObjectPtr<UTextRenderComponent> Barra;
	/** Cuerpo fisico: bloquea al jugador (no a la camara) y lo toca la katana. Se apaga al morir. */
	UPROPERTY(VisibleAnywhere, Category = "Enemigo")
	TObjectPtr<class UCapsuleComponent> CapsulaCuerpo;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(Replicated) EEstadoEnemigoJE Estado = EEstadoEnemigoJE::Quieto;
	float Tiempo = 0.f;
	UPROPERTY(Replicated) float Reloj = 0.f;
	/** Segundos que le quedan de "recien golpeado" (para la reaccion del cuerpo). */
	float Golpeado = 0.f;
	float GolpeadoTotal = 0.15f;
	/** De donde vino el ultimo golpe hacia el enemigo (mundo, horizontal) y que tan fuerte fue (0 a 1). */
	FVector DirGolpe = FVector::ZeroVector;
	float PesoGolpe = 0.f;
	FVector Casa = FVector::ZeroVector;
	FVector Empuje = FVector::ZeroVector;
	// Replicada: el invitado también tiene que ver a la jefa en vuelo.
	UPROPERTY(Replicated) int32 FaseJefe = 0;

private:
	APawn* BuscarObjetivo() const;
	bool VistaLibre(const APawn* Jugador) const;
	float ProximaPercepcion = 0.f;
	bool bEnPausa=false;
	bool bQuieto=false;
	bool bFaunaLocal = false;
	bool bZonaActiva = false;
	float HastaRastro = -1.f;
	float ProximaEscucha=0.f, FinAcecho=0.f;
	void InvestigarCarrera();
	/** Jugador al que sigue de cerca un rato aunque ya no lo vea. */
	TWeakObjectPtr<APawn> Rastreado;
	float HastaRastreo = -1.f;
	/** Tras un golpe o un aviso busca mas lejos que su vista normal. */
	float HastaProvocado = -1.f;
	bool bRevisoRastro = false;
	FVector PuntoBusqueda = FVector::ZeroVector;
	bool bRodea = false;
	/** Empieza a buscar por ahi. */
	void SeguirPista(const FVector& Donde, float Segundos);
	void Alertar(APawn* P);
	TWeakObjectPtr<APawn> Burlado;
	float HastaBurla = -1.f;
	TWeakObjectPtr<APawn> Retador;
	float HastaReto = -1.f;
	float SiguienteRonda = 0.f;
	float RevisarAvance = 0.f;
	FVector UltimaVista = FVector::ZeroVector;
	FVector DestinoRonda = FVector::ZeroVector;
	FVector ControlAvance = FVector::ZeroVector;
	TSharedPtr<struct FRutaVetaJE> RutaVeta;
	bool TramoVeta(FVector Desde,FVector Hasta,FVector& Final) const;
	bool DentroDelTerritorio(const APawn* P) const;
	void Explorar(float Dt, TFunctionRef<void(const FVector&)> Mover);
	FVector Separacion = FVector::ZeroVector;
	int32 ElegirAtaque(float Distancia) const;
	float DistanciaDeseada(float Distancia) const;
	void EmpezarAtaque(int32 i);
	void Golpear();
	void GolpearA(APawn* Jugador, const FAtaqueEnemigoJE& A);
	void AplicarImpacto(APawn* Jugador, const FAtaqueEnemigoJE& A);
	void TerminarAtaque();
	void Morir();
	void Reaparecer();
	void PegarAlSuelo();
	void ActualizarBarra();
	void Stagger();
	void RevisarFase();
	void CrearBarraJefe();
	void QuitarBarraJefe();

	UPROPERTY()
	TObjectPtr<UDatosEnemigoJE> DatosEnUso;
	UPROPERTY(Replicated) int32 NivelVeta=1;
	/** Con que dificultad se calculo su vida (los de la mina aparecen antes de elegirla en el menu). */
	const struct FDificultadJE* DificultadVida=nullptr;
	float VidaMaximaCon(const struct FDificultadJE& Modo) const;
	UPROPERTY(Replicated) float Vida = 300.f;
	float AguanteActual = 0.f;
	float SinDano = 0.f;
	// Replicados para que el invitado vea el gesto del ataque que de verdad se prepara.
	UPROPERTY(Replicated) int32 Elegido = INDEX_NONE;
	UPROPERTY(Replicated) float TelegrafoTotal = 1.f;
	float VidaVista = -1.f;
	/** Borde de luz sobre el cuerpo durante una décima tras el golpe. */
	UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> Encendido;
	bool bEncendido = false;
	void ActualizarEncendido();
	TArray<float> ListoEn;
	TWeakObjectPtr<APawn> Objetivo;
	FVector InicioEmbestida = FVector::ZeroVector;
	float AvanceEmbestida = 0.f;
	TArray<TWeakObjectPtr<APawn>> GolpeadosEmbestida;
	float TextoFaseRestante = 0.f;
	/** Última fase que ya se anunció en el equipo invitado. */
	int32 FaseAnunciada = 0;
	FText TextoFase;
	TSharedPtr<SWidget> BarraJefe;
};
