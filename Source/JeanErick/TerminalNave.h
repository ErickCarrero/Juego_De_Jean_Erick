// Pantalla de la terminal de la nave-tienda (Slate, sin Blueprints).
// Muestra lineas de texto tipo consola y una linea para escribir comandos.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SScrollBox;
class SVerticalBox;
class SEditableText;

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

	void AgregarLinea(const FString& Texto, const FLinearColor& Color);
	void Limpiar();
	void Enfocar();

	TSharedPtr<SEditableText> GetEntrada() const { return Entrada; }

	static const FLinearColor Verde;
	static const FLinearColor Ambar;
	static const FLinearColor Gris;
	static const FLinearColor Rojo;

private:
	FReply AlPresionarTecla(const FGeometry& Geometria, const FKeyEvent& Tecla);

	TSharedPtr<SScrollBox> Scroll;
	TSharedPtr<SVerticalBox> Lineas;
	TSharedPtr<SEditableText> Entrada;
};
