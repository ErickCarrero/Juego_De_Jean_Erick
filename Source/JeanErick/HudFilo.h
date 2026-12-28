// HUD de la partida (Slate): vida, habilidades con su tecla y enfriamiento, objetos recogidos, equipo, avisos al
// ganar un objeto, aviso de Instinto, mira, borde rojo al recibir dano y pantalla de muerte.
// Solo lee el estado de UKitFilo; no cambia nada del juego.
#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"
#include "KitFilo.h"

class APlayerController;
class SBox;
class SVerticalBox;
class SWrapBox;
class UDatosObjetoJE;

/** Nombre corto de una tecla para mostrarla: "Clic izq", "Shift", "RB"... */
JEANERICK_API FString NombreTeclaJE(const FKey& Tecla);
/** Teclas asignadas a una accion (las reales de Enhanced Input), de teclado o de mando. */
JEANERICK_API FString TeclasDeAccionJE(const APlayerController* PC, const UInputAction* Accion, bool bMando);

/** Cuadro de un objeto: icono (o iniciales si no tiene), color de su rareza y cuantas copias hay. */
class JEANERICK_API SObjetoJE : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SObjetoJE) : _Objeto(nullptr), _Copias(1), _Lado(44.f) {}
		SLATE_ARGUMENT(UDatosObjetoJE*, Objeto)
		SLATE_ARGUMENT(int32, Copias)
		SLATE_ARGUMENT(float, Lado)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FSlateBrush Icono;
	TStrongObjectPtr<UObject> Textura;
};

/** Items de la partida (cuadros grandes), detalle, equipo y estadisticas.
 *  Con Tab solo se mira: cuadros y debajo la lista de lo que hace cada uno.
 *  En la pausa (Interactivo) se elige un cuadro con raton, flechas o mando y se lee su detalle. */
class JEANERICK_API SPanelObjetosJE : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPanelObjetosJE) : _Interactivo(false) {}
		SLATE_ARGUMENT(bool, Interactivo)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UKitFilo* Kit);
	/** Para darle el foco al abrir (vacio si no hay items). */
	TSharedPtr<SWidget> PrimeraCasilla() const { return Primera; }

private:
	void Elegir(UDatosObjetoJE* Objeto, int32 Copias);

	TSharedPtr<SWidget> Primera;
	TSharedPtr<SBox> LugarDetalle;
};

class JEANERICK_API SHudFilo : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SHudFilo) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UKitFilo* InKit);
	virtual ~SHudFilo() override;
	virtual void Tick(const FGeometry& Geometria, const double TiempoActual, const float Dt) override;

	/** Abre el panel de objetos como si se mantuviera Tab (capturas automaticas). */
	bool bForzarPanel = false;

private:
	TWeakObjectPtr<class AExploradorVeta> YoEnRed, SocioEnRed;
	bool bSocioPresente=false;
	double FinAvisoSocio=0.;
	TStrongObjectPtr<UTexture2D> Retratos[5];
	FSlateBrush Caras[5];
	/** Arriba a la derecha (estilo RoR2): shift, tiempo, nivel de los enemigos, bajas y objetivos. */
	TSharedRef<SWidget> CrearShift();
	/** Activaciones y recargas sobre las habilidades. */
	void RefrescarEfectos();
	void RefrescarObjetivos();
	TSharedRef<SWidget> CrearHabilidades();
	TSharedRef<SWidget> CrearHabilidad(int32 i);
	TSharedRef<SWidget> CrearMuerte();
	TSharedRef<SWidget> CrearBordes();
	TSharedRef<SWidget> CrearItems();
	TSharedRef<SWidget> CrearNotificacion(UDatosObjetoJE* Objeto, int32 Copias);
	void RefrescarObjetos();
	void ActualizarAvisos(float Dt);
	void AlGanar(UDatosObjetoJE* Objeto, int32 Copias);
	/** Se puede mostrar el HUD de juego (sin terminal abierta y vivo). */
	bool Jugando() const;
	float FraccionVida() const;

	TWeakObjectPtr<UKitFilo> Kit;
	TArray<FHabilidadHudFilo> Habilidades;
	TArray<FString> Teclas;
	TArray<float> Destellos;
	float RefrescoTeclas = 0.f;
	/** Vida que se va vaciando detras de la barra (lo que acaban de quitar). */
	float Rastro = 1.f;
	float Reloj = 0.f;
	float EntradaPanel = 0.f;

	struct FAvisoVivo
	{
		TSharedPtr<SWidget> Widget;
		float Edad = 0.f;
	};
	TSharedPtr<SWrapBox> FilaObjetos;
	TSharedPtr<SWrapBox> FilaEfectos;
	FString ClaveEfectos, ClaveObjetos;
	int32 LlavesHud[3]={};
	TWeakObjectPtr<class APlanetaMinas> MinaHud;
	TSharedPtr<SVerticalBox> ListaObjetivos;
	FString ClaveObjetivos;
	/** Momento en que cada objetivo apareció cumplido: se queda unos segundos con su marca y sale. */
	TMap<FString,double> CumplidosHud;
	/** Sitio del siguiente paso para quien empieza. Cero si no hay marca. */
	FVector MarcaGuia=FVector::ZeroVector;
	TSharedPtr<class STextBlock> PieObjetivos;
	float RefrescoEfectos = 0.f;
	/** Registro de la izquierda: "Conseguiste Botas (2)". */
	TSharedPtr<SVerticalBox> Registro;
	TArray<FAvisoVivo> AvisosVivos;
	/** Aviso grande de abajo: uno a la vez, los demas esperan su turno. */
	struct FGanadoPendiente
	{
		TStrongObjectPtr<UDatosObjetoJE> Objeto;
		int32 Copias = 1;
	};
	TArray<FGanadoPendiente> PorMostrar;
	TSharedPtr<SBox> LugarNotificacion;
	float EdadNotificacion = 0.f;
	bool bNotificando = false;
	TSharedPtr<SBox> LugarPanel;
	bool bPanelAbierto = false;
	bool bObjetosSucios = true;

	FDelegateHandle ManejadorGanar;
	FDelegateHandle ManejadorPartida;
};
