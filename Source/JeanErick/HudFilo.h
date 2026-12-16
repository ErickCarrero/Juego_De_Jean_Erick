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

/** Lista detallada: objetos de la partida, equipo puesto y estadisticas. La usan Tab y el menu de pausa. */
class JEANERICK_API SPanelObjetosJE : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPanelObjetosJE) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UKitFilo* Kit);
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
	TSharedRef<SWidget> CrearVida();
	TSharedRef<SWidget> CrearHabilidades();
	TSharedRef<SWidget> CrearHabilidad(int32 i);
	TSharedRef<SWidget> CrearMuerte();
	TSharedRef<SWidget> CrearBordes();
	void RefrescarObjetos();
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

	struct FAvisoVivo
	{
		TSharedPtr<SWidget> Widget;
		float Edad = 0.f;
	};
	TSharedPtr<SWrapBox> FilaObjetos;
	TSharedPtr<SVerticalBox> Avisos;
	TArray<FAvisoVivo> AvisosVivos;
	TSharedPtr<SBox> LugarPanel;
	bool bPanelAbierto = false;
	bool bObjetosSucios = true;

	FDelegateHandle ManejadorGanar;
	FDelegateHandle ManejadorPartida;
};
