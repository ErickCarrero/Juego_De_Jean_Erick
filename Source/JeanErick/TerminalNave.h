// Pantalla de la terminal de la nave (Slate, sin Blueprints).
// Dos vistas:
//  - Mejoras: panel holografico con tarjetas (elegir con flechas o raton, Enter instala).
//  - Consola: lineas de texto y una linea para escribir comandos (la de siempre).
// Tab cambia de vista, Esc cierra.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Styling/SlateTypes.h"
#include "Brushes/SlateRoundedBoxBrush.h"

class SScrollBox;
class SVerticalBox;
class SEditableText;
class SWidgetSwitcher;
class SUniformGridPanel;
class SButton;

/** Lo que muestra una tarjeta de mejora. */
struct FTarjetaMejoraNave
{
	FName Id;
	FString Nombre;
	FString Descripcion;
	FString Categoria;
	FString Efecto;
	int32 Precio = 0;
	int32 Ranura = 0;
	FLinearColor Color = FLinearColor(0.35f, 0.8f, 1.f);
	bool bInstalada = false;
};

class JEANERICK_API STerminalNave : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(STerminalNave) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Se llama con cada comando que el jugador escribe y confirma con Enter. */
	TFunction<void(const FString&)> AlEscribirComando;

	/** Se llama cuando el jugador presiona Esc. */
	TFunction<void()> AlCerrar;

	/** Comprar e instalar desde el panel. Devuelve si se pudo y el mensaje para mostrar. */
	TFunction<bool(FName, FString&)> AlComprar;

	/** Sonidos de la interfaz (abrir, mover, instalar, no alcanza). */
	TFunction<void(const TCHAR*)> AlSonar;

	void AgregarLinea(const FString& Texto, const FLinearColor& Color);
	void Limpiar();
	void Enfocar();

	/** Llena (o refresca) las tarjetas del panel de mejoras. */
	void FijarMejoras(const TArray<FTarjetaMejoraNave>& Tarjetas, int32 Creditos);
	/** true = consola de texto, false = panel de mejoras. */
	void MostrarConsola(bool bConsola);
	bool EnConsola() const { return bConsola; }
	/** Elige una tarjeta (capturas automaticas). */
	void Seleccionar(int32 Indice);
	/** Compra la tarjeta elegida, como si se presionara Enter. */
	void ComprarElegida();

	TSharedPtr<SEditableText> GetEntrada() const { return Entrada; }

	static const FLinearColor Verde;
	static const FLinearColor Ambar;
	static const FLinearColor Gris;
	static const FLinearColor Rojo;

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& Geometria, const FKeyEvent& Tecla) override;
	virtual void Tick(const FGeometry& Geometria, const double TiempoActual, const float Dt) override;

private:
	FReply AlPresionarTecla(const FGeometry& Geometria, const FKeyEvent& Tecla);
	TSharedRef<SWidget> CrearPanelMejoras();
	TSharedRef<SWidget> CrearConsola();
	TSharedRef<SWidget> CrearDetalle();
	void ReconstruirTarjetas();
	void Mover(int32 Dx, int32 Dy);
	void Sonar(const TCHAR* Nombre) const;
	void Mensaje(const FString& Texto, const FLinearColor& Color);
	const FTarjetaMejoraNave* Elegida() const;

	TSharedPtr<SScrollBox> Scroll;
	TSharedPtr<SVerticalBox> Lineas;
	TSharedPtr<SEditableText> Entrada;
	TSharedPtr<SWidgetSwitcher> Vistas;
	TSharedPtr<SWidget> PanelMejoras;
	TSharedPtr<SUniformGridPanel> Rejilla;
	TArray<TSharedPtr<SButton>> Botones;

	TArray<FTarjetaMejoraNave> Tarjetas;
	TArray<float> Destellos;
	int32 Creditos = 0;
	int32 Sel = 0;
	bool bConsola = false;

	// Animaciones (segundos).
	float Tiempo = 0.f;
	float Apertura = 0.f;
	float Sacudida = 0.f;
	float EdadMensaje = 99.f;
	FString TextoMensaje;
	FLinearColor ColorMensaje = FLinearColor::White;

	static constexpr int32 Columnas = 2;

	FSlateRoundedBoxBrush Redondo = FSlateRoundedBoxBrush(FLinearColor::White, 10.f);
	FSlateRoundedBoxBrush RedondoChico = FSlateRoundedBoxBrush(FLinearColor::White, 6.f);
	FButtonStyle EstiloLimpio;
};
