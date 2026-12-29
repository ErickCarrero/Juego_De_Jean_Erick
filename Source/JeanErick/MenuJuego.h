// Pantallas de los menus (Slate): principal, pausa, opciones, controles, objetos y confirmaciones.
// Se maneja con raton, teclado (flechas, Enter, Esc) o mando (cruceta, A, B). Lo abre y lo cierra UInterfazJE.
#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SCompoundWidget.h"

class SBox;
class SVerticalBox;
class UInterfazJE;

enum class EPantallaMenu : uint8
{
	Principal,
	Personajes,
	Pausa,
	Opciones,
	Controles,
	Objetos,
	ConfirmarReinicio,
	ConfirmarMenu,
	ConfirmarSalir,
	/** Pestana de la pausa con las estadisticas del personaje (aparte de la de items). */
	Estadisticas,
	Arsenal, Red, Pruebas, Catalogo,
	/** Antes de empezar a jugar. */
	Dificultad,
	/** Resumen al fallar la cuota o terminar Veta-9. */
	Cierre
};

class JEANERICK_API SMenuJuego : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMenuJuego) : _Lab(false) {}
		/** Panel de pruebas acoplado a la derecha: no tapa ni detiene el juego. */
		SLATE_ARGUMENT(bool, Lab)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UInterfazJE* InInterfaz, bool bInPrincipal);
	void Mostrar(EPantallaMenu Nueva);
#if !UE_BUILD_SHIPPING
	void VerCatalogoQA(int32 G){ GrupoCatalogo=G; Mostrar(EPantallaMenu::Catalogo); }
#endif
	EPantallaMenu PantallaActual() const { return Pantalla; }

	virtual bool SupportsKeyboardFocus() const override { return true; }
	/** Antes que los botones: Tab y las teclas de cambiar de pestana. */
	virtual FReply OnPreviewKeyDown(const FGeometry& Geometria, const FKeyEvent& Tecla) override;
	virtual FReply OnKeyDown(const FGeometry& Geometria, const FKeyEvent& Tecla) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometria, const FPointerEvent& Raton) override;
	virtual FNavigationReply OnNavigation(const FGeometry& Geometria, const FNavigationEvent& Evento) override { return FNavigationReply::Stop(); }

virtual FReply OnPreviewMouseButtonDown(const FGeometry&,const FPointerEvent& Evento) override;
private:
	int32 Editando = INDEX_NONE;
	FString MensajeControl;
	TWeakObjectPtr<class UMovimientoFilo> MovimientoControl;
	FReply CapturarControl(FKey Nueva);
	void Volver();
	void EnfocarPrimero();
	TSharedRef<SWidget> Boton(const FString& Texto, TFunction<void()> Accion, bool bPrimero = false);
	TSharedRef<SWidget> CrearPrincipal();
	TSharedRef<SWidget> CrearRed();
	TSharedRef<SWidget> CrearDificultad();
	bool Anfitrion=true,PorEpic=true,ClaseManual=false;
	/** 0 Filo, 1 Archer, 2 Vado, 3 Brasa, 4 Giro. */
	int32 ClaseRed=0;
	int32 IndiceRed=0, SlotRed=1;
	FString CodigoRed,AliasRed;
	TSharedRef<SWidget> CrearPersonajes();
	FString AvisoPersonaje;
	int32 VistaPersonaje=INDEX_NONE;
	TSharedRef<SWidget> CrearPausa();
#if JE_PANEL_PRUEBAS
	TSharedRef<SWidget> CrearPruebas();
	friend class UInterfazJE;
	TSharedPtr<class SScrollBox> ListaLab;
	FSpinBoxStyle EstiloNumeroLab;
	TWeakPtr<SWidget> EntradaLab;
#endif
	/** Pestanas de la pausa: PAUSA, ITEMS, OPCIONES, CONTROLES. */
	TSharedRef<SWidget> CrearPestanas();
	bool EnPestana() const;
	void CambiarPestana(int32 Paso);
	TSharedRef<SWidget> CrearOpciones();
	TSharedRef<SWidget> CrearControles();
	TSharedRef<SWidget> CrearObjetos();
	TSharedRef<SWidget> CrearArsenal();
	TSharedRef<SWidget> CrearCatalogo();
	int32 GrupoCatalogo=0;
	TSharedRef<SWidget> CrearEstadisticas();
	TSharedRef<SWidget> CrearCierre();
	TSharedRef<SWidget> CrearConfirmar(const FString& Titulo, const FString& Detalle, const FString& Si, TFunction<void()> Accion);
	/** Panel centrado con titulo, contenido y boton Volver. */
	TSharedRef<SWidget> CrearPanel(const FString& Titulo, float Ancho, TSharedRef<SWidget> Contenido);

	TWeakObjectPtr<UInterfazJE> Interfaz;
	bool bPrincipal = true;
	bool bLab = false;
	EPantallaMenu Pantalla = EPantallaMenu::Principal;
	TSharedPtr<SBox> Lugar;
	/** Lo que recibe el foco al abrir la pantalla. */
	TSharedPtr<SWidget> Primero;
	FButtonStyle EstiloLimpio;
};
