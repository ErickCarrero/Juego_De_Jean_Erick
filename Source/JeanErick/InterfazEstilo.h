// Estilo comun de la interfaz (HUD y menus): colores, fuentes, pinceles y una pieza chica de Slate.
// Para cambiar el aspecto de todos los menus y del HUD, se toca aqui.
#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace EstiloUI
{
	inline const FLinearColor Cian(0.35f, 0.85f, 1.f);
	inline const FLinearColor Ambar(1.f, 0.72f, 0.3f);
	inline const FLinearColor Rojo(0.9f, 0.12f, 0.08f);
	inline const FLinearColor Verde(0.25f, 0.85f, 0.35f);
	inline const FLinearColor Claro(0.88f, 0.95f, 1.f);
	inline const FLinearColor Suave(0.5f, 0.62f, 0.7f);
	inline const FLinearColor Oscuro(0.01f, 0.018f, 0.028f);

	inline FLinearColor Alfa(FLinearColor C, float A)
	{
		C.A = A;
		return C;
	}

	inline FSlateFontInfo Letra(int32 Tamano, bool bNegrita = true)
	{
		return FCoreStyle::GetDefaultFontStyle(bNegrita ? "Bold" : "Regular", Tamano);
	}

	inline const FSlateBrush* Blanco()
	{
		return FCoreStyle::Get().GetBrush("WhiteBrush");
	}

	/** Caja blanca de esquinas redondas: se tine con BorderBackgroundColor. */
	inline const FSlateBrush* Redondo()
	{
		static const FSlateRoundedBoxBrush B(FLinearColor::White, 8.f);
		return &B;
	}
	inline const FSlateBrush* RedondoChico()
	{
		static const FSlateRoundedBoxBrush B(FLinearColor::White, 4.f);
		return &B;
	}

	inline TSharedRef<STextBlock> Texto(const FString& T, int32 Tamano, const FLinearColor& Color, bool bNegrita = true)
	{
		return SNew(STextBlock)
			.Text(FText::FromString(T))
			.Font(Letra(Tamano, bNegrita))
			.ColorAndOpacity(Color)
			.ShadowOffset(FVector2D(1.f, 1.f))
			.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.6f));
	}
}

/** Degradado de un color a otro: de izquierda a derecha, o de arriba a abajo con Vertical(true). */
class SDegradadoJE : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SDegradadoJE) : _Vertical(false) {}
		SLATE_ATTRIBUTE(FLinearColor, Desde)
		SLATE_ATTRIBUTE(FLinearColor, Hasta)
		SLATE_ARGUMENT(bool, Vertical)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		Desde = InArgs._Desde;
		Hasta = InArgs._Hasta;
		bVertical = InArgs._Vertical;
	}

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometria, const FSlateRect& Recorte, FSlateWindowElementList& Elementos,
		int32 Capa, const FWidgetStyle& Estilo, bool bPadreHabilitado) const override
	{
		TArray<FSlateGradientStop> Paradas;
		Paradas.Add(FSlateGradientStop(FVector2D::ZeroVector, Desde.Get(FLinearColor::Black)));
		Paradas.Add(FSlateGradientStop(FVector2D(Geometria.GetLocalSize()), Hasta.Get(FLinearColor::Transparent)));
		// En Slate, Orient_Vertical reparte los colores a lo ancho (las franjas son verticales).
		FSlateDrawElement::MakeGradient(Elementos, Capa, Geometria.ToPaintGeometry(), MoveTemp(Paradas), bVertical ? Orient_Horizontal : Orient_Vertical);
		return Capa;
	}

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1.f, 1.f); }

private:
	TAttribute<FLinearColor> Desde;
	TAttribute<FLinearColor> Hasta;
	bool bVertical = false;
};
