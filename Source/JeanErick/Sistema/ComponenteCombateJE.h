// Combate por armas: lee un UDatosArmaJE y maneja combos, ventanas de cancelacion, buffer de entrada,
// ataque pesado cargable, ataque aereo, ataque en retirada y el feedback de impacto (pausa de golpe,
// sacudida de camara, sonido y particulas). Sirve para cualquier personaje y cualquier arma: lo propio del
// personaje (sus efectos visuales, a donde mira) entra por las funciones Al... que el personaje llena.
//
// Cada ataque recorre sus tiempos (FPasoAtaqueJE) al mismo ritmo que su montaje:
//   ANTICIPACION -> GOLPE (busca objetivos) -> RECUPERACION (desde Cancelable se puede encadenar)
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DatosJE.h"
#include "ComponenteCombateJE.generated.h"

class ACharacter;
class UAnimInstance;
class UCameraComponent;

UENUM(BlueprintType)
enum class EFaseAtaqueJE : uint8
{
	Libre,
	Anticipacion,
	Golpe,
	Recuperacion
};

UENUM(BlueprintType)
enum class ESerieAtaqueJE : uint8
{
	Ligero,
	Pesado,
	Aereo,
	Atras
};

/** Lo que el jugador quiere hacer mientras hay un ataque en curso (para la tabla de cancelaciones). */
UENUM(BlueprintType)
enum class EAccionJE : uint8
{
	Ligero,
	Pesado,
	Esquivar,
	Habilidad
};

UCLASS(ClassGroup = (JeanErick), meta = (BlueprintSpawnableComponent))
class JEANERICK_API UComponenteCombateJE : public UActorComponent
{
	GENERATED_BODY()

public:
	UComponenteCombateJE();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combate")
	TObjectPtr<UDatosArmaJE> Arma;

	/** Multiplica todas las sacudidas de camara (1 = como vienen pedidas). Ninguna pasa de SacudidaMaxima cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combate|Feedback", meta = (ClampMin = "0"))
	float IntensidadSacudida = 0.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combate|Feedback", meta = (ClampMin = "0"))
	float SacudidaMaxima = 3.f;
	/** Ninguna pausa de golpe de un ataque pasa de esto (segundos). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combate|Feedback", meta = (ClampMin = "0"))
	float PausaMaxima = 0.09f;

	// ---------- Controles ----------
	/** Clic de ataque ligero. Si no se puede ahora, queda guardado un momento y sale en cuanto se pueda. */
	void PedirLigero();
	void PedirPesado();
	/** Picada (habilidad especial, solo en el aire): baja en picada y golpea alrededor al caer. true si empezo. */
	bool PedirPicada();
	/** Cortes del combo ligero que quedan sosteniendo a Filo en el aire en este salto. */
	static constexpr int32 GolpesAireMaximos = 4;
	/** Si el boton pesado sigue apretado (para cargar). Llamar cada cuadro. */
	void FijarPesadoMantenido(bool bMantenido) { bPesadoMantenido = bMantenido; }
	/** Corta el ataque actual (esquivar, habilidades, recibir un golpe). */
	void Interrumpir();
	/** Deja el combo ligero como si el ultimo corte hecho fuera el paso Paso (una habilidad que abre combo). */
	void ContinuarCombo(int32 Paso);

	// ---------- Estado ----------
	EFaseAtaqueJE Fase() const { return FaseActual; }
	bool Atacando() const { return FaseActual != EFaseAtaqueJE::Libre; }
	/** Atacando y todavia no se puede cancelar. */
	bool Ocupado() const { return Atacando() && !bCancelable; }
	/**
	 * Tabla de cancelaciones: si la accion puede cortar el ataque en curso AHORA.
	 *   Libre ............................. todo
	 *   Golpe (cuadros del corte) ......... nada (el golpe se compromete; lo apretado queda en espera)
	 *   Anticipacion / carga del pesado ... solo esquivar
	 *   Recuperacion antes de Cancelable .. solo esquivar
	 *   Desde Cancelable .................. todo (ligero, pesado, esquivar, habilidades)
	 */
	bool PuedeCancelarCon(EAccionJE Accion) const;
	/** Segundos que una accion apretada antes de tiempo queda en espera. */
	static constexpr float TiempoBuffer = 0.3f;
	/** En los cuadros del golpe: esquivar espera a que termine (el golpe se compromete). */
	bool EnGolpe() const { return FaseActual == EFaseAtaqueJE::Golpe; }
	bool Cargando() const { return bCargando; }
	/** 0 a 1. */
	float Carga() const;
	ESerieAtaqueJE SerieActual() const { return Serie; }
	int32 PasoActual() const { return Indice; }
	float TiempoAnimado() const { return T; }
	float RitmoActual() const { return RitmoBase; }
	bool EmitioTajo() const { return bEfectoHecho; }
	bool EsperandoPiso() const { return bEsperandoPiso; }
	bool AbrioGolpe() const { return bGolpeAbierto; }

	// ---------- Feedback suelto (tambien lo pueden usar las habilidades) ----------
	/** Sacudida corta de la camara (cm). */
	void Sacudir(float Amplitud, float Segundos = 0.14f);
	/** Pausa de golpe: el ataque y el objetivo se congelan un instante. */
	void PausaGolpe(AActor* Objetivo, float Segundos);
	void Sonar(const TSoftObjectPtr<USoundBase>& Sonido, const FVector& Donde, float Volumen = 1.f);

	// ---------- Lo propio de cada personaje ----------
	/** Justo antes de empezar un ataque (mirar a la camara, cortar el sprint, preparar motion warping...). */
	TFunction<void(const FPasoAtaqueJE&, ESerieAtaqueJE)> AntesDeAtacar;
	/** Sale la estela del corte (en TiempoEfecto). */
	TFunction<void(const FPasoAtaqueJE&, ESerieAtaqueJE)> AlEfecto;
	/** Empiezan los cuadros del golpe (polvo, chispas que no dependen de pegarle a algo). */
	TFunction<void(const FPasoAtaqueJE&, ESerieAtaqueJE)> AlAbrirGolpe;
	/** Le pego a alguien. */
	TFunction<void(AActor*, const FInfoDanoJE&, const FPasoAtaqueJE&, const FVector&)> AlImpactar;
	/** La carga llego al maximo. */
	TFunction<void()> AlCargaLista;
	/** Hacia donde pide moverse el jugador (mundo, sin Z). */
	TFunction<FVector()> DireccionPedida;
	/** Filo del arma que se ve, en el mundo (Base = fin del mango, Punta). false = no hay: se usa el arco. */
	TFunction<bool(FVector& Base, FVector& Punta)> LineaHoja;

	/** El enemigo hacia el que va el ataque que empieza (lo elige el personaje en AntesDeAtacar): el paso del
	 *  ataque se alarga hasta el, sin pasarse. Vacio = paso normal. */
	void FijarObjetivo(AActor* Objetivo) { ObjetivoAtaque = Objetivo; }

	/** Golpe directo de una habilidad (Paso fantasma, Circulo, parry) por el MISMO camino que los ataques: dano con
	 *  multiplicadores y critico, aturdir, empuje, y el impacto completo (pausa, sacudida, sonido, particulas, efectos
	 *  del personaje). bFeedback = false: sin pausa ni sacudida (golpes muy seguidos). Devuelve el dano hecho. */
	float GolpeDirecto(AActor* Objetivo, float DanoBase, FGameplayTag Tipo, float Aturdir, float Empuje, const FImpactoJE& Impacto,
		const FVector& Desde, bool bFeedback = true, const FVector* Contacto = nullptr);

private:
	ACharacter* Personaje() const;
	UAnimInstance* Animacion() const;
	const TArray<FPasoAtaqueJE>* Lista(ESerieAtaqueJE S) const;
	const FPasoAtaqueJE* PasoEnCurso() const;
	/** Si este ataque avanza con la raiz del montaje (quieto, o yendo hacia el enemigo elegido). */
	bool PisaConRaiz(const ACharacter* C) const;
	bool Empezar(ESerieAtaqueJE S, int32 i);
	/** Fin del ataque. bSoltar: la animacion se suelta ya (con la mezcla del paso) aunque no haya llegado al final. */
	void Terminar(bool bSoltar = false);
	void BuscarGolpes(const FPasoAtaqueJE& P);
	/** Pegar a un objetivo ya elegido (una vez por ataque). */
	void PegarA(AActor* A, const FPasoAtaqueJE& P, const FVector* Contacto);
	/** La hoja paso por el cuerpo de A entre el cuadro anterior y este. Contacto = el punto de la hoja mas cercano. */
	bool HojaToca(AActor* A, const FVector& Base, const FVector& Punta, float Radio, FVector& Contacto) const;
	void Impacto(AActor* Objetivo, const FInfoDanoJE& Info, const FPasoAtaqueJE& P, const FVector* Contacto = nullptr, bool bFeedback = true);
	/** Paso del ataque (PasoAdelante): mueve la capsula al ritmo del pie de la animacion. */
	void TickPaso(ACharacter* C, const FPasoAtaqueJE& P, float TAntes);
	float Ritmo() const;
	void AplicarRitmo();
	/** Si el montaje quedo congelado (pausa, carga, picada), lo suelta para que no se quede trabado en una pose. */
	void SoltarMontaje();
	void TickCamara(float Dt);
	void TickPausa(float Dt);

	EFaseAtaqueJE FaseActual = EFaseAtaqueJE::Libre;
	ESerieAtaqueJE Serie = ESerieAtaqueJE::Ligero;
	int32 Indice = 0;
	/** Tiempo de animacion recorrido en el ataque actual. */
	float T = 0.f;
	/** Segundos reales desde que empezo (seguro contra ataques trabados). */
	float TiempoReal = 0.f;
	TMap<FSoftObjectPath, double> UltimaVoz;
	float RitmoBase = 1.f;
	bool bCancelable = false;
	bool bEfectoHecho = false;
	bool bAvanceHecho = false;
	bool bGolpeAbierto = false;
	TArray<TWeakObjectPtr<AActor>> Golpeados;
	UPROPERTY()
	TObjectPtr<UAnimMontage> MontajeEnCurso;

	// Barrido de la hoja: donde estaba el filo el cuadro anterior.
	bool bHojaActual = false;
	FVector HojaBaseActual = FVector::ZeroVector;
	FVector HojaPuntaActual = FVector::ZeroVector;
	bool bHojaPrevia = false;
	FVector HojaBasePrevia = FVector::ZeroVector;
	FVector HojaPuntaPrevia = FVector::ZeroVector;
	// Paso del ataque.
	TWeakObjectPtr<AActor> ObjetivoAtaque;
	float DistanciaPaso = 0.f;
	FVector DireccionPaso = FVector::ForwardVector;
	bool bPasoActivo = false;
	// Pausa de golpe: el cuerpo tambien se frena (si no, sigue deslizandose congelado).
	FVector VelocidadAntesPausa = FVector::ZeroVector;
	FVector DirSacudida = FVector::UpVector;

	// Buffer de entrada.
	enum class EBuffer : uint8 { Nada, Ligero, Pesado };
	EBuffer Buffer = EBuffer::Nada;
	float BufferRestante = 0.f;

	// Combo.
	float VentanaCombo = 0.f;
	int32 UltimoLigero = -1;

	// Carga.
	bool bPesadoMantenido = false;
	bool bCargando = false;
	bool bCargaLista = false;
	float CargaT = 0.f;
	float CargaUsada = 0.f;

	// Aereo: se queda en el aire en pose hasta tocar el piso (o algo que lo frene, como un monstruo).
	bool bEsperandoPiso = false;
	float EsperaPiso = 0.f;
	float AlturaEspera = 0.f;
	float Frenado = 0.f;
	TWeakObjectPtr<AActor> ApoyoPicada;
	/** Lo maximo que la picada espera en el aire antes de golpear donde este. */
	static constexpr float EsperaPisoMaxima = 1.5f;
	/** Velocidad por el piso que ningun ataque supera (cm/s). */
	static constexpr float VelocidadMaximaAtacando = 1400.f;
	/** Cortes ligeros hechos en el aire desde que despego (los primeros lo sostienen un poco). */
	int32 GolpesAire = 0;
	/** Algo (piso, monstruo, borde) lo esta frenando: la picada golpea ahi. */
	bool PicadaApoyada(ACharacter* C, float DeltaTime);

	// Pausa de golpe.
	float Pausa = 0.f;
	bool bPausaMovil = false;
	TMap<TWeakObjectPtr<AActor>,float> Pausados;
	void RestaurarPausa();

	// Sacudida.
	TWeakObjectPtr<UCameraComponent> Camara;
	FVector CamaraBase = FVector::ZeroVector;
	float SacudidaAmp = 0.f;
	float SacudidaRestante = 0.f;
	float SacudidaDur = 0.f;
};
