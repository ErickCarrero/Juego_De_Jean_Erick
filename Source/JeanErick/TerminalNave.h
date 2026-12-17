// Pantalla de la terminal de la nave (Slate, sin Blueprints).
// Un panel holografico con pestanas arriba, como una pagina web:
//  - Rumbo: lista de mundos y el planeta en vivo al lado (Enter fija el rumbo).
//  - Mejoras: tarjetas (elegir con flechas o raton, Enter instala).
//  - Consola: lineas de texto y una linea para escribir comandos (la de siempre).
// Clic en la pestana o Tab / Shift+Tab cambia de vista, Esc cierra.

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
class UTexture;

enum class EVistaTerminalNave : uint8
{
	Rumbo,
	Mejoras,
	Consola,
};

/** Lo que muestra una fila de mundo en la pestana de rumbo. */
struct FTarjetaMundoNave
{
	FString Nombre;
	FString Descripcion;
	FLinearColor Tierra = FLinearColor::White;
	FLinearColor Mar = FLinearColor::Black;
	bool bAqui = false;
	bool bRumbo = false;
	bool bJugable = false;
};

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

	/** Fijar el rumbo al mundo i. Devuelve si se pudo y el mensaje. */
	TFunction<bool(int32, FString&)> AlFijarRumbo;
	/** Se eligio (sin fijar) el mundo i en la lista: el holograma de la nave lo muestra. */
	TFunction<void(int32)> AlVerMundo;
	/** Cambio la pestana (para encender o apagar la camara del planeta). */
	TFunction<void(EVistaTerminalNave)> AlCambiarVista;

	void AgregarLinea(const FString& Texto, const FLinearColor& Color);
	void Limpiar();
	void Enfocar();

	/** Llena (o refresca) las tarjetas del panel de mejoras. */
	void FijarMejoras(const TArray<FTarjetaMejoraNave>& Tarjetas, int32 Creditos);
	void MostrarVista(EVistaTerminalNave Nueva);
	EVistaTerminalNave Vista() const { return VistaActual; }
	/** true = consola de texto, false = panel de mejoras. */
	void MostrarConsola(bool bSi) { MostrarVista(bSi ? EVistaTerminalNave::Consola : EVistaTerminalNave::Mejoras); }
	bool EnConsola() const { return VistaActual == EVistaTerminalNave::Consola; }

	/** Llena la lista de mundos; Elegido = el que queda marcado. */
	void FijarMundos(const TArray<FTarjetaMundoNave>& Nuevos, int32 Elegido);
	/** Imagen en vivo del planeta (la filma la nave). */
	void FijarImagenPlaneta(UTexture* Textura);
	void SeleccionarMundo(int32 Indice);
	void FijarRumboElegido();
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
	TSharedRef<SWidget> CrearMarco();
	TSharedRef<SWidget> CrearPestana(EVistaTerminalNave Cual, const FString& Nombre);
	TSharedRef<SWidget> CrearRumbo();
	TSharedRef<SWidget> CrearPanelMejoras();
	TSharedRef<SWidget> CrearConsola();
	TSharedRef<SWidget> CrearDetalle();
	void ReconstruirMundos();
	void MoverMundo(int32 D);
	FString Titulo() const;
	FString Subtitulo() const;
	FString Teclas() const;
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
	TSharedPtr<SVerticalBox> ListaMundos;
	TArray<TSharedPtr<SButton>> BotonesMundo;
	TArray<FTarjetaMundoNave> Mundos;
	int32 SelMundo = 0;
	float DestelloRumbo = 0.f;
	FSlateBrush BrushPlaneta;
	bool bHayImagen = false;
	EVistaTerminalNave VistaActual = EVistaTerminalNave::Mejoras;
	float CambioVista = 1.f;
	TSharedPtr<SUniformGridPanel> Rejilla;
	TArray<TSharedPtr<SButton>> Botones;

	TArray<FTarjetaMejoraNave> Tarjetas;
	TArray<float> Destellos;
	int32 Creditos = 0;
	int32 Sel = 0;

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
	FSlateRoundedBoxBrush Circulo = FSlateRoundedBoxBrush(FLinearColor::White, 400.f);
	FButtonStyle EstiloLimpio;
};
