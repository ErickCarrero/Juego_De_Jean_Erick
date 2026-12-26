// Datos del juego (Data Assets): reliquias, cartas, pasivas, habilidades, armas y personajes.
//
// Idea: cada objeto nuevo es un ARCHIVO en el editor (clic derecho > Miscellaneous > Data Asset), no codigo nuevo.
//  - Datos:        nombre, descripcion, icono, rareza, etiquetas (Content/Datos/...).
//  - Efecto:       Modificadores de atributos (+15% dano, +20 defensa...), Gameplay Effects y Gameplay Abilities
//                  de GAS, y Activaciones (al golpear, 10% de ...) con un UEfectoObjetoJE en Blueprint o C++.
//  - Presentacion: icono, ilustracion de la carta y color de rareza (la UI los lee, no la logica).
//  - Logica:       UComponenteProgresionJE (una sola para todos los objetos).
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "AttributeSet.h"
#include "DanoJE.h"
#include "DatosJE.generated.h"

class UTexture2D;
class UStaticMesh;
class UAnimMontage;
class USoundBase;
class UNiagaraSystem;
class UCameraShakeBase;
class UGameplayEffect;
class UGameplayAbility;
class UComponenteProgresionJE;
class UDatosArmaJE;

UENUM(BlueprintType)
enum class ERarezaJE : uint8
{
	Comun,
	PocoComun UMETA(DisplayName = "Poco comun"),
	Rara,
	Epica,
	Legendaria,
	/** Objetos de jefe o especiales: no salen al azar. */
	Unica
};

UENUM(BlueprintType)
enum class ECategoriaPasivaJE : uint8
{
	Dano,
	Velocidad,
	Defensa,
	Regeneracion,
	Critico,
	Elemental,
	Habilidades UMETA(DisplayName = "Modificacion de habilidades")
};

UENUM(BlueprintType)
enum class ERanuraHabilidadJE : uint8
{
	Primaria,
	Secundaria,
	Utilidad,
	Especial,
	Pasiva
};

/** Suma un valor a un atributo (por cada copia del objeto). Ej: MultDano +0.15 = +15% de dano. */
USTRUCT(BlueprintType)
struct JEANERICK_API FModificadorJE
{
	GENERATED_BODY()

	FModificadorJE() {}
	FModificadorJE(const FGameplayAttribute& InAtributo, float InValor) : Atributo(InAtributo), Valor(InValor) {}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Modificador")
	FGameplayAttribute Atributo;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Modificador")
	float Valor = 0.f;
};

/** Lo que paso cuando se dispara un evento (golpe, critico, matar, recibir dano...). */
USTRUCT(BlueprintType)
struct JEANERICK_API FInfoEventoJE
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Evento")
	FGameplayTag Evento;

	UPROPERTY(BlueprintReadOnly, Category = "Evento")
	TObjectPtr<AActor> Objetivo = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Evento")
	FInfoDanoJE Dano;
};

/**
 * Efecto especial de un objeto (lo que no es solo sumar a un atributo): "al matar, explota", "al hacer critico, cura".
 * Se crea como Blueprint hijo de esta clase y se elige dentro del Data Asset.
 * IMPORTANTE: no guarda estado propio (lo comparten todos los jugadores que tengan el objeto); el estado va en el
 * componente de progresion.
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced, CollapseCategories)
class JEANERICK_API UEfectoObjetoJE : public UObject
{
	GENERATED_BODY()

public:
	/** Se dispara cuando se cumple la condicion de activacion. Copias = cuantas tiene el jugador. */
	UFUNCTION(BlueprintNativeEvent, Category = "Efecto")
	void Activar(UComponenteProgresionJE* Dueno, const FInfoEventoJE& Evento, int32 Copias);
	virtual void Activar_Implementation(UComponenteProgresionJE* Dueno, const FInfoEventoJE& Evento, int32 Copias) {}

	/** Al conseguir una copia del objeto. */
	UFUNCTION(BlueprintNativeEvent, Category = "Efecto")
	void Adquirido(UComponenteProgresionJE* Dueno, int32 Copias);
	virtual void Adquirido_Implementation(UComponenteProgresionJE* Dueno, int32 Copias) {}

	/** Al perder una copia del objeto. */
	UFUNCTION(BlueprintNativeEvent, Category = "Efecto")
	void Quitado(UComponenteProgresionJE* Dueno, int32 Copias);
	virtual void Quitado_Implementation(UComponenteProgresionJE* Dueno, int32 Copias) {}
};

/** Cuando se activa un efecto especial: evento, probabilidad y enfriamiento. */
USTRUCT(BlueprintType)
struct JEANERICK_API FActivacionJE
{
	GENERATED_BODY()

	/** Evento que lo dispara (Evento.Golpe, Evento.Critico, Evento.Matar...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Activacion")
	FGameplayTag Evento;

	/** Probabilidad (0 a 1) por cada vez que pasa el evento. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Activacion", meta = (ClampMin = "0", ClampMax = "1"))
	float Probabilidad = 1.f;

	/** Cuanto suma a la probabilidad cada copia extra del objeto. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Activacion", meta = (ClampMin = "0", ClampMax = "1"))
	float ProbabilidadPorCopia = 0.f;

	/** Segundos minimos entre dos activaciones. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Activacion", meta = (ClampMin = "0"))
	float Enfriamiento = 0.f;

	/** Solo si el golpe tiene estas etiquetas (ej. solo ataques pesados). Vacio = cualquiera. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Activacion")
	FGameplayTagContainer SoloSiGolpeTiene;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Activacion")
	TObjectPtr<UEfectoObjetoJE> Efecto;
};

/** Bonus que se enciende cuando el jugador junta ciertas etiquetas entre todos sus objetos. */
USTRUCT(BlueprintType)
struct JEANERICK_API FSinergiaJE
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sinergia", meta = (MultiLine = true))
	FText Descripcion;

	/** Etiquetas que tienen que estar entre los OTROS objetos del jugador (ej. Elemento.Fuego). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sinergia")
	FGameplayTagContainer Requiere;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sinergia")
	TArray<FModificadorJE> Modificadores;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sinergia")
	TArray<TSubclassOf<UGameplayEffect>> Efectos;
};

/** Quien puede tener el objeto. */
USTRUCT(BlueprintType)
struct JEANERICK_API FRestriccionesJE
{
	GENERATED_BODY()

	/** Solo estos personajes (Personaje.Filo...). Vacio = todos. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Restricciones")
	FGameplayTagContainer SoloPersonajes;

	/** Hace falta tener objetos con estas etiquetas antes (ej. una carta que mejora otra). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Restricciones")
	FGameplayTagContainer Requiere;

	/** No puede salir si ya tienes objetos con estas etiquetas. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Restricciones")
	FGameplayTagContainer IncompatibleCon;

	/** Copias maximas (0 = sin limite). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Restricciones", meta = (ClampMin = "0"))
	int32 MaxCopias = 0;
};

/** Base de todo lo que el jugador puede conseguir y que lo cambia: reliquias, cartas, pasivas, habilidades. */
UCLASS(Abstract, BlueprintType)
class JEANERICK_API UDatosObjetoJE : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(TipoDeAsset(), GetFName()); }
	virtual FName TipoDeAsset() const { return TEXT("ObjetoJE"); }

	UFUNCTION(BlueprintPure, Category = "Objeto")
	static FLinearColor ColorDeRareza(ERarezaJE R);

	// ---------- Datos ----------
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Datos")
	FText Nombre;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Datos", meta = (MultiLine = true))
	FText Descripcion;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Datos")
	ERarezaJE Rareza = ERarezaJE::Comun;

	/** Etiquetas propias del objeto (Elemento.Fuego...). Las usan las sinergias y las restricciones. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Datos")
	FGameplayTagContainer Etiquetas;

	/** Que tan seguido sale al azar dentro de su rareza (0 = nunca sale al azar). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Datos", meta = (ClampMin = "0"))
	float PesoAparicion = 1.f;

	// ---------- Presentacion ----------
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion")
	TSoftObjectPtr<UTexture2D> Icono;

	// ---------- Efecto ----------
	/** Lo mas comun: sumar a atributos por cada copia. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Efecto")
	TArray<FModificadorJE> Modificadores;

	/** Rendimiento decreciente de los Modificadores: la copia n suma Valor / (1 + Factor * (n - 1)).
	 *  0 = todas las copias suman igual. Con 0.35: 100%, 74%, 59%, 49%, 42%... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Efecto", meta = (ClampMin = "0"))
	float FactorApilado = 0.35f;

	/** Gameplay Effects de GAS hechos en el editor (para efectos mas complejos). Uno por copia. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Efecto")
	TArray<TSubclassOf<UGameplayEffect>> Efectos;

	/** Gameplay Abilities que da (una sola vez, no por copia). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Efecto")
	TArray<TSubclassOf<UGameplayAbility>> Habilidades;

	/** Efectos que se disparan con eventos (al golpear, al matar...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Efecto")
	TArray<FActivacionJE> Activaciones;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Efecto")
	TArray<FSinergiaJE> Sinergias;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Restricciones")
	FRestriccionesJE Restricciones;
};

/** Reliquia: objeto que se consigue durante la partida y se acumula. */
UCLASS(BlueprintType)
class JEANERICK_API UDatosReliquiaJE : public UDatosObjetoJE
{
	GENERATED_BODY()

public:
	virtual FName TipoDeAsset() const override { return TEXT("Reliquia"); }

	/** Texto de ambientacion (opcional). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion", meta = (MultiLine = true))
	FText Historia;

	/** Malla para verla en el mundo (pedestal, cofre...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion")
	TSoftObjectPtr<UStaticMesh> Malla;
};

/** Carta de mejora: se elige entre varias durante la partida. */
UCLASS(BlueprintType)
class JEANERICK_API UDatosCartaJE : public UDatosObjetoJE
{
	GENERATED_BODY()

public:
	virtual FName TipoDeAsset() const override { return TEXT("Carta"); }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion")
	TSoftObjectPtr<UTexture2D> Ilustracion;

	/** Lineas cortas de estadisticas para el frente de la carta (ej. "+15% dano"). Si esta vacio, se arman de los modificadores. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion")
	TArray<FText> LineasEstadisticas;
};

/** Habilidad pasiva: cambia estadisticas o comportamiento. */
UCLASS(BlueprintType)
class JEANERICK_API UDatosPasivaJE : public UDatosObjetoJE
{
	GENERATED_BODY()

public:
	virtual FName TipoDeAsset() const override { return TEXT("Pasiva"); }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Datos")
	ECategoriaPasivaJE Categoria = ECategoriaPasivaJE::Dano;
};

/** Habilidad propia de un personaje (Paso fantasma, Circulo de filos...). */
UCLASS(BlueprintType)
class JEANERICK_API UDatosHabilidadJE : public UDatosObjetoJE
{
	GENERATED_BODY()

public:
	virtual FName TipoDeAsset() const override { return TEXT("Habilidad"); }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Datos")
	ERanuraHabilidadJE Ranura = ERanuraHabilidadJE::Primaria;

	/** Segundos de enfriamiento base (la Reduccion de enfriamiento lo acorta). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Datos", meta = (ClampMin = "0"))
	float Enfriamiento = 0.f;

	/** Mejoras que solo existen para esta habilidad (cartas o pasivas que la modifican). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Datos")
	TArray<TObjectPtr<UDatosObjetoJE>> Mejoras;
};

/** Feedback de un impacto: particulas, sonido, sacudida de camara y pausa de golpe. */
USTRUCT(BlueprintType)
struct JEANERICK_API FImpactoJE
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impacto")
	TSoftObjectPtr<UNiagaraSystem> Particulas;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impacto")
	TSoftObjectPtr<USoundBase> Sonido;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impacto")
	TSubclassOf<UCameraShakeBase> Sacudida;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impacto", meta = (ClampMin = "0"))
	float EscalaSacudida = 1.f;

	/** Pausa de golpe en segundos (0.03 a 0.08 se siente bien; mas se nota trabado). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impacto", meta = (ClampMin = "0", ClampMax = "0.2"))
	float PausaGolpe = 0.f;
};

/**
 * Un ataque: animacion, tiempos, dano, alcance y feedback.
 * Los tiempos van en segundos DE LA ANIMACION a velocidad 1 (desde el inicio de la seccion); el componente de combate
 * los recorre al mismo ritmo que el montaje, asi el golpe siempre cae cuando la hoja pasa, aunque cambie la velocidad.
 *   0 ... InicioGolpe        ANTICIPACION (prepara el arma)
 *   InicioGolpe ... FinGolpe GOLPE (aqui se busca a quien pegar; cada objetivo una vez)
 *   FinGolpe ... Duracion    RECUPERACION (desde Cancelable ya se puede encadenar el siguiente)
 */
USTRUCT(BlueprintType)
struct JEANERICK_API FPasoAtaqueJE
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animacion")
	TObjectPtr<UAnimMontage> Montaje;

	/** Seccion del montaje (vacio = desde el principio). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animacion")
	FName Seccion;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animacion", meta = (ClampMin = "0.1"))
	float Velocidad = 1.f;

	// ---------- Tiempos (segundos de animacion) ----------
	/** Cuando sale el efecto visual del corte (la estela). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiempos", meta = (ClampMin = "0"))
	float TiempoEfecto = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiempos", meta = (ClampMin = "0"))
	float InicioGolpe = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiempos", meta = (ClampMin = "0"))
	float FinGolpe = 0.3f;

	/** Desde aqui se puede encadenar otro ataque (o lo que se apreto antes sale solo). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiempos", meta = (ClampMin = "0"))
	float Cancelable = 0.35f;

	/** Fin de la recuperacion: el personaje queda libre (si la animacion sigue, se suelta con MezclaSalida). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiempos", meta = (ClampMin = "0"))
	float Duracion = 0.7f;

	/** Desde aqui, moverse corta la recuperacion y suelta la animacion (-1 = nunca: solo la termina Duracion). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiempos")
	float SalidaMovimiento = -1.f;

	/** Segundos de mezcla al soltar la animacion antes de su final (salida por movimiento o por Duracion). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiempos", meta = (ClampMin = "0"))
	float MezclaSalida = 0.18f;

	// ---------- Dano ----------
	/** Multiplica el dano base del arma. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dano", meta = (ClampMin = "0"))
	float MultDano = 1.f;

	/** Alcance en cm (0 = el del arma). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dano", meta = (ClampMin = "0"))
	float Alcance = 0.f;

	/** Ancho del arco: 1 = solo justo al frente, 0 = media vuelta, -1 = todo alrededor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dano", meta = (ClampMin = "-1", ClampMax = "1"))
	float AnchoArco = 0.25f;

	/** Golpe por la hoja: en los cuadros del golpe pega lo que toca el filo del arma (de cuadro a cuadro), con esta
	 *  tolerancia en cm alrededor de la hoja. Sin arma medida, o con AnchoArco = -1 (golpe en area), usa el arco. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dano", meta = (ClampMin = "0"))
	float RadioHoja = 24.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dano", meta = (ClampMin = "0"))
	float Aturdir = 0.f;

	/** Empuje al enemigo en cm/s (0 = el normal del enemigo). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dano", meta = (ClampMin = "0"))
	float Empuje = 0.f;

	/** Ataque.Ligero, Ataque.Pesado, Ataque.Aereo... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dano")
	FGameplayTag Tipo;

	// ---------- Movimiento ----------
	/** (Viejo) Impulso hacia adelante al atacar quieto (cm/s). Solo se usa si PasoAdelante es 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movimiento", meta = (ClampMin = "0"))
	float Avance = 0.f;

	/** Paso del ataque: cuanto avanza el cuerpo (cm) entre InicioPaso y FinPaso (segundos de animacion), al mismo
	 *  ritmo que el pie de la animacion; asi el pie de apoyo no patina. 0 = no avanza (o usa Avance, el viejo). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movimiento", meta = (ClampMin = "0"))
	float PasoAdelante = 0.f;

	/** Con un enemigo cerca hacia donde se ataca, el paso se alarga hasta quedar pegado a el, como mucho esto (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movimiento", meta = (ClampMin = "0"))
	float PasoMaximo = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movimiento", meta = (ClampMin = "0"))
	float InicioPaso = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movimiento", meta = (ClampMin = "0"))
	float FinPaso = 0.25f;

	/** El avance sale de la raiz del montaje (root motion) y Motion Warping lo ajusta al objetivo, como mucho hasta
	 *  PasoMaximo. Corriendo sin un enemigo delante o en el aire la raiz se ignora y solo ataca el torso. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movimiento")
	bool bAvanceRaiz = false;

	/** Impulso hacia atras al empezar (ataques en retirada), cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movimiento", meta = (ClampMin = "0"))
	float Retroceso = 0.f;

	// ---------- Carga (mantener el boton) ----------
	/** Momento de la animacion donde se queda cargando mientras mantienes (-1 = no se carga). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carga")
	float CargaInicio = -1.f;

	/** Segundos reales para la carga completa. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carga", meta = (ClampMin = "0"))
	float CargaMaxima = 0.8f;

	/** Multiplicador de dano con la carga completa. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carga", meta = (ClampMin = "1"))
	float MultDanoCarga = 1.6f;

	// ---------- Presentacion ----------
	/** Variante del efecto visual que dibuja el personaje (cada personaje decide que significa). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion")
	int32 Visual = 0;

	/** Sonido del arma cortando el aire. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion")
	TSoftObjectPtr<USoundBase> SonidoAire;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion")
	FImpactoJE Impacto;
};

/** Sonidos de combate que no dependen de un ataque. */
USTRUCT(BlueprintType)
struct JEANERICK_API FSonidosArmaJE
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sonido")
	TSoftObjectPtr<USoundBase> Critico;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sonido")
	TSoftObjectPtr<USoundBase> CargaLista;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sonido")
	TSoftObjectPtr<USoundBase> Bloqueo;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sonido")
	TSoftObjectPtr<USoundBase> Parry;
};

/** Arma: cada una trae sus animaciones, combos, dano, alcance, habilidades y efectos. */
UCLASS(BlueprintType)
class JEANERICK_API UDatosArmaJE : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(TEXT("Arma"), GetFName()); }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Datos")
	FText Nombre;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Datos", meta = (MultiLine = true))
	FText Descripcion;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion")
	TSoftObjectPtr<UTexture2D> Icono;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion")
	TSoftObjectPtr<UStaticMesh> Malla;

	/** Hueso o socket de la mano donde va. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion")
	FName Socket = TEXT("hand_r");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combate", meta = (ClampMin = "0"))
	float DanoBase = 20.f;

	/** Velocidad de ataque propia del arma (se multiplica con el atributo del personaje). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combate", meta = (ClampMin = "0.1"))
	float VelocidadAtaque = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combate", meta = (ClampMin = "0"))
	float Alcance = 240.f;

	/** Segundos despues de un ataque en que el siguiente sigue el combo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combate", meta = (ClampMin = "0"))
	float VentanaCombo = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combos")
	TArray<FPasoAtaqueJE> ComboLigero;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combos")
	TArray<FPasoAtaqueJE> ComboPesado;

	/** Ataque en el aire (cae en picada y golpea al tocar el piso). Usa el primero. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combos")
	TArray<FPasoAtaqueJE> AtaqueAereo;

	/** Ataque ligero con el control hacia atras: corte en retirada. Usa el primero. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combos")
	TArray<FPasoAtaqueJE> AtaqueAtras;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combate")
	FSonidosArmaJE Sonidos;

	/** Habilidades especiales que trae el arma. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combate")
	TArray<TObjectPtr<UDatosHabilidadJE>> Habilidades;

	/** Impacto por defecto: lo que no traiga el paso del combo (sonido, particulas, sacudida) sale de aqui. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combate")
	FImpactoJE Impacto;
};

/** Personaje jugable: identidad, atributos iniciales, arma, habilidades y mejoras propias. */
UCLASS(BlueprintType)
class JEANERICK_API UDatosPersonajeJE : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(TEXT("Personaje"), GetFName()); }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Datos")
	FText Nombre;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Datos", meta = (MultiLine = true))
	FText Descripcion;

	/** Personaje.Filo, Personaje.Rastreadora... (lo usan las restricciones de los objetos). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Datos")
	FGameplayTag Etiqueta;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentacion")
	TSoftObjectPtr<UTexture2D> Retrato;

	/** Valores iniciales de atributos (se ponen como base, no se suman). Ej: VidaMax 100, Regeneracion 8. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atributos")
	TArray<FModificadorJE> AtributosIniciales;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combate")
	TObjectPtr<UDatosArmaJE> ArmaInicial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combate")
	TArray<TObjectPtr<UDatosHabilidadJE>> Habilidades;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combate")
	TObjectPtr<UDatosPasivaJE> Pasiva;

	/** Mejoras que solo este personaje puede conseguir (su arbol de progresion). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Progresion")
	TArray<TObjectPtr<UDatosObjetoJE>> MejorasExclusivas;
};
