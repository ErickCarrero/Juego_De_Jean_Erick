#include "TerminalNave.h"
#include "MandoJE.h"
#include "IdiomaJE.h"
#include "NaveBase.h"

#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
#include "Engine/Texture.h"

const FLinearColor STerminalNave::Verde(0.18f, 0.96f, 0.76f);
const FLinearColor STerminalNave::Ambar(1.0f, 0.56f, 0.17f);
const FLinearColor STerminalNave::Gris(0.62f, 0.75f, 0.8f);
const FLinearColor STerminalNave::Rojo(1.0f, 0.35f, 0.3f);

namespace
{
	FSlateFontInfo FuenteTerminal(int32 Tamano)
	{
		return FCoreStyle::GetDefaultFontStyle("Mono", Tamano);
	}
	FSlateFontInfo Fuente(int32 Tamano, bool bNegrita = false)
	{
		return FCoreStyle::GetDefaultFontStyle(bNegrita ? "Bold" : "Regular", Tamano);
	}

	// Paleta del holograma: azul petroleo oscuro, cian frio y texto casi blanco.
	const FLinearColor Cian(0.35f, 0.85f, 1.f);
	const FLinearColor Fondo(0.012f, 0.03f, 0.045f);
	const FLinearColor Texto(0.85f, 0.95f, 1.f);
	const FLinearColor TextoSuave(0.67f, 0.8f, 0.85f);
	const FLinearColor Instalado(0.45f, 1.f, 0.6f);

	FLinearColor ConAlfa(FLinearColor C, float A)
	{
		C.A = A;
		return C;
	}
}

namespace
{
	/** Imagen de la camara del planeta: se dibuja sin el alfa de la textura (la captura no trae alfa util). */
	class SImagenPlaneta : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SImagenPlaneta) {}
			SLATE_ARGUMENT(const FSlateBrush*, Imagen)
			SLATE_ATTRIBUTE(FLinearColor, Tinte)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			Imagen = InArgs._Imagen;
			Tinte = InArgs._Tinte;
		}

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometria, const FSlateRect& Recorte, FSlateWindowElementList& Elementos,
			int32 Capa, const FWidgetStyle& Estilo, bool bPadreHabilitado) const override
		{
			if (Imagen && Imagen->GetResourceObject())
			{
				FSlateDrawElement::MakeBox(Elementos, Capa, Geometria.ToPaintGeometry(), Imagen, ESlateDrawEffect::IgnoreTextureAlpha,
					Estilo.GetColorAndOpacityTint() * Tinte.Get(FLinearColor::White));
			}
			return Capa;
		}

		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(300.f, 300.f); }

	private:
		const FSlateBrush* Imagen = nullptr;
		TAttribute<FLinearColor> Tinte;
	};
}

void STerminalNave::Construct(const FArguments& InArgs)
{
	EstiloLimpio = FButtonStyle()
		.SetNormal(FSlateNoResource())
		.SetHovered(FSlateNoResource())
		.SetPressed(FSlateNoResource())
		.SetDisabled(FSlateNoResource())
		.SetNormalPadding(FMargin(0.f))
		.SetPressedPadding(FMargin(0.f));
	// La imagen del planeta y los marcos redondos se dibujan como circulo (radio = media altura).
	BrushPlaneta.DrawAs = ESlateBrushDrawType::RoundedBox;
	BrushPlaneta.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius;
	BrushPlaneta.OutlineSettings.Width = 0.f;
	Circulo.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius;
	BrushPlaneta.ImageSize = FVector2D(512.f, 512.f);

	const FSlateBrush* Blanco = FCoreStyle::Get().GetBrush("WhiteBrush");

	ChildSlot
	[
		SNew(SOverlay)
		// Velo: se ve la nave detras (la bahia a la izquierda, el planeta al centro); con la consola, mas oscuro.
		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(Blanco)
			.BorderBackgroundColor_Lambda([this]()
			{
				return FLinearColor(0.f, 0.01f, 0.02f, (EnConsola() ? 0.55f : 0.28f) * Apertura);
			})
		]
		+ SOverlay::Slot()
		[
			CrearMarco()
		]
	];
}

FString STerminalNave::Titulo() const
{
	switch (VistaActual)
	{
	case EVistaTerminalNave::Rumbo: return TEXT("RUMBO DE LA NAVE");
	case EVistaTerminalNave::Consola: return TEXT("BIO-TERMINAL");
	default: return TEXT("BAHIA DE INSTALACIONES");
	}
}

FString STerminalNave::Subtitulo() const
{
	switch (VistaActual)
	{
	case EVistaTerminalNave::Rumbo: return TEXT("Elige un mundo para verlo en el holograma; Enter fija el rumbo");
	case EVistaTerminalNave::Consola: return TEXT("Consola de comandos  //  escribe 'ayuda'");
	default: return TEXT("Terminal de la nave  //  cada mejora se instala en el puente");
	}
}

FString STerminalNave::Teclas() const
{
	switch (VistaActual)
	{
	case EVistaTerminalNave::Rumbo: return TEXT("Flechas / ratón: elegir     Enter: fijar rumbo     Tab: otra pestaña     Esc: salir");
	case EVistaTerminalNave::Consola: return TEXT("Enter: ejecutar     Tab: otra pestaña     Esc: salir");
	default: return TEXT("Flechas / ratón: elegir     Enter: instalar     Tab: otra pestaña     Esc: salir");
	}
}

TSharedRef<SWidget> STerminalNave::CrearPestana(EVistaTerminalNave Cual, const FString& Nombre)
{
	// Pestana tipo pagina web: la activa queda "hundida" (mas oscura, baja 2 px y con linea de color abajo).
	return SNew(SButton)
		.ButtonStyle(&EstiloLimpio)
		.IsFocusable(false)
		.OnClicked_Lambda([this, Cual]()
		{
			if (VistaActual != Cual)
			{
				MostrarVista(Cual);
				Sonar(TEXT("S_Nave_Mover"));
			}
			return FReply::Handled();
		})
		[
			SNew(SBox)
			.MinDesiredWidth(118.f)
			.RenderTransform_Lambda([this, Cual]()
			{
				return TOptional<FSlateRenderTransform>(FSlateRenderTransform(FVector2f(0.f, VistaActual == Cual ? 2.f : 0.f)));
			})
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SBorder)
					.BorderImage(&RedondoChico)
					.BorderBackgroundColor_Lambda([this, Cual]()
					{
						if (VistaActual == Cual)
						{
							return FLinearColor(0.f, 0.02f, 0.035f, 0.95f);
						}
						return ConAlfa(Cian, 0.12f);
					})
					.HAlign(HAlign_Center)
					.Padding(FMargin(16.f, 8.f))
					[
						SNew(STextBlock)
						.Text(IdiomaJE::Texto(Nombre))
						.Font(Fuente(13, true))
						.ColorAndOpacity_Lambda([this, Cual]() { return FSlateColor(VistaActual == Cual ? Cian : TextoSuave); })
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SBox)
					.HeightOverride(2.f)
					[
						SNew(SBorder)
						.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
						.BorderBackgroundColor_Lambda([this, Cual]() { return ConAlfa(Cian, VistaActual == Cual ? 0.9f : 0.f); })
					]
				]
			]
		];
}

TSharedRef<SWidget> STerminalNave::CrearMarco()
{
	TSharedRef<SWidget> Panel =
		SNew(SBox)
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Center)
		.Padding(FMargin(0.f, 0.f, 70.f, 0.f))
		[
			SNew(SBox)
			.WidthOverride(1060.f)
			.HeightOverride(680.f)
			[
				// Borde que brilla (respira despacio).
				SNew(SBorder)
				.BorderImage(&Redondo)
				.BorderBackgroundColor_Lambda([this]() { return ConAlfa(Cian, 0.45f + 0.12f * FMath::Sin(Tiempo * 2.2f)); })
				.Padding(2.f)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()
					[
						SNew(SBorder)
						.BorderImage(&Redondo)
						.BorderBackgroundColor(ConAlfa(Fondo, 0.86f))
						.Padding(FMargin(26.f, 18.f))
						[
							SNew(SVerticalBox)
							// Pestanas arriba, como una pagina, y los creditos a la derecha.
							+ SVerticalBox::Slot()
							.AutoHeight()
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot()
								.AutoWidth()
								.Padding(0.f, 0.f, 6.f, 0.f)
								[
									CrearPestana(EVistaTerminalNave::Rumbo, TEXT("RUMBO"))
								]
								+ SHorizontalBox::Slot()
								.AutoWidth()
								.Padding(0.f, 0.f, 6.f, 0.f)
								[
									CrearPestana(EVistaTerminalNave::Mejoras, TEXT("MEJORAS"))
								]
								+ SHorizontalBox::Slot()
								.AutoWidth()
								[
									CrearPestana(EVistaTerminalNave::Consola, TEXT("CONSOLA"))
								]
								+ SHorizontalBox::Slot()
								.FillWidth(1.f)
								[
									SNew(SBox)
								]
								+ SHorizontalBox::Slot()
								.AutoWidth()
								.VAlign(VAlign_Center)
								[
									SNew(SBorder)
									.BorderImage(&RedondoChico)
									.BorderBackgroundColor(FLinearColor(1.f, 0.72f, 0.3f, 0.16f))
									.Padding(FMargin(14.f, 6.f))
									[
										SNew(STextBlock)
										.Text_Lambda([this]() { return IdiomaJE::Texto(FString::Printf(TEXT("%d cr"), Creditos)); })
										.Font(Fuente(20, true))
										.ColorAndOpacity(FLinearColor(1.f, 0.8f, 0.4f))
									]
								]
							]
							// Titulo de la pestana.
							+ SVerticalBox::Slot()
							.AutoHeight()
							.Padding(0.f, 14.f, 0.f, 0.f)
							[
								SNew(STextBlock)
								.Text_Lambda([this]() { return IdiomaJE::Texto(Titulo()); })
								.Font(Fuente(24, true))
								.ColorAndOpacity(Texto)
							]
							+ SVerticalBox::Slot()
							.AutoHeight()
							[
								SNew(STextBlock)
								.Text_Lambda([this]() { return FText::FromString(MandoJE::AyudaMenu(Subtitulo())); })
								.Font(Fuente(12))
								.ColorAndOpacity(TextoSuave)
							]
							// Linea fina.
							+ SVerticalBox::Slot()
							.AutoHeight()
							.Padding(0.f, 12.f, 0.f, 12.f)
							[
								SNew(SBox)
								.HeightOverride(1.f)
								[
									SNew(SBorder)
									.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
									.BorderBackgroundColor(ConAlfa(Cian, 0.35f))
								]
							]
							// Contenido de la pestana.
							+ SVerticalBox::Slot()
							.FillHeight(1.f)
							[
								SAssignNew(Vistas, SWidgetSwitcher)
								.WidgetIndex(1)
								+ SWidgetSwitcher::Slot()
								[
									CrearRumbo()
								]
								+ SWidgetSwitcher::Slot()
								[
									CrearPanelMejoras()
								]
								+ SWidgetSwitcher::Slot()
								[
									CrearConsola()
								]
							]
							// Pie: mensaje y teclas.
							+ SVerticalBox::Slot()
							.AutoHeight()
							.Padding(0.f, 12.f, 0.f, 0.f)
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot()
								.FillWidth(1.f)
								[
									SNew(STextBlock)
									.Text_Lambda([this]() { return IdiomaJE::Texto(TextoMensaje); })
									.Font(Fuente(14, true))
									.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
									.ColorAndOpacity_Lambda([this]()
									{
										const float A = FMath::Clamp(1.f - (EdadMensaje - 2.5f) / 0.6f, 0.f, 1.f);
										return FSlateColor(ConAlfa(ColorMensaje, A));
									})
								]
								+ SHorizontalBox::Slot()
								.AutoWidth()
								.Padding(16.f, 0.f, 0.f, 0.f)
								[
									SNew(STextBlock)
									.Text_Lambda([this]() { return FText::FromString(MandoJE::AyudaMenu(Teclas())); })
									.Font(Fuente(11))
									.ColorAndOpacity(TextoSuave)
								]
							]
						]
					]
					// Linea de barrido que baja por el holograma.
					+ SOverlay::Slot()
					.VAlign(VAlign_Top)
					[
						SNew(SBox)
						.HeightOverride(2.f)
						.Visibility(EVisibility::HitTestInvisible)
						.RenderTransform_Lambda([this]()
						{
							return TOptional<FSlateRenderTransform>(FSlateRenderTransform(FVector2f(0.f, FMath::Frac(Tiempo * 0.22f) * 670.f)));
						})
						[
							SNew(SBorder)
							.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
							.BorderBackgroundColor(ConAlfa(Cian, 0.07f))
						]
					]
				]
			]
		];
	PanelMejoras = Panel;
	return Panel;
}

// ---------------------------------------------------------------------------------------------
// Rumbo
// ---------------------------------------------------------------------------------------------

TSharedRef<SWidget> STerminalNave::CrearRumbo()
{
	auto Elegido = [this]() -> const FTarjetaMundoNave* { return Mundos.IsValidIndex(SelMundo) ? &Mundos[SelMundo] : nullptr; };
	auto ColorMundo = [Elegido]() { const FTarjetaMundoNave* M = Elegido(); return M ? M->Tierra : Cian; };
	auto Puede = [Elegido]() { const FTarjetaMundoNave* M = Elegido(); return M && M->bJugable && !M->bAqui; };
	return SNew(SHorizontalBox)
		// Lista de mundos.
		+ SHorizontalBox::Slot()
		.FillWidth(0.42f)
		.Padding(0.f, 0.f, 18.f, 0.f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
				SAssignNew(ListaMundos, SVerticalBox)
			]
		]
		// Ventana del planeta y datos.
		+ SHorizontalBox::Slot()
		.FillWidth(0.58f)
		[
			SNew(SBorder)
			.BorderImage(&Redondo)
			.BorderBackgroundColor_Lambda([ColorMundo]() { return ConAlfa(ColorMundo(), 0.06f); })
			.Padding(FMargin(20.f, 16.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Top)
				[
					// Planeta en vivo dentro de un marco redondo; si no hay camara, un circulo de su color.
					SNew(SBorder)
					.BorderImage(&Circulo)
					.BorderBackgroundColor_Lambda([this, ColorMundo]() { return ConAlfa(ColorMundo(), 0.35f + 0.6f * DestelloRumbo); })
					.Padding(3.f)
					[
						SNew(SBox)
						.WidthOverride(280.f)
						.HeightOverride(280.f)
						[
							SNew(SOverlay)
							+ SOverlay::Slot()
							[
								SNew(SBorder)
								.BorderImage(&Circulo)
								.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.95f))
							]
							+ SOverlay::Slot()
							.HAlign(HAlign_Center)
							.VAlign(VAlign_Center)
							[
								SNew(SBox)
								.WidthOverride(170.f)
								.HeightOverride(170.f)
								.Visibility_Lambda([this]() { return bHayImagen ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
								[
									SNew(SBorder)
									.BorderImage(&Circulo)
									.BorderBackgroundColor_Lambda([Elegido]() { const FTarjetaMundoNave* M = Elegido(); return M ? M->Mar : FLinearColor::Gray; })
								]
							]
							+ SOverlay::Slot()
							.Padding(0.f)
							[
								SNew(SImagenPlaneta)
								.Imagen(&BrushPlaneta)
								.Tinte(FLinearColor(0.9f, 0.9f, 0.9f, 1.f))
								.Visibility_Lambda([this]() { return bHayImagen ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							]
						]
					]
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.f)
				.Padding(20.f, 0.f, 0.f, 0.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Text_Lambda([Elegido]()
						{
							const FTarjetaMundoNave* M = Elegido();
							return IdiomaJE::Texto(!M ? FString() : (M->bAqui ? FString(TEXT("Aquí estás")) : (M->bRumbo ? FString(TEXT("RUMBO FIJADO")) : FString(TEXT("MUNDO")))));
						})
						.Font(Fuente(12, true))
						.ColorAndOpacity_Lambda([ColorMundo]() { return FSlateColor(ColorMundo()); })
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.f, 2.f, 0.f, 10.f)
					[
						SNew(STextBlock)
						.Text_Lambda([Elegido]() { const FTarjetaMundoNave* M = Elegido(); return IdiomaJE::Texto(M ? M->Nombre : FString()); })
						.Font(Fuente(26, true))
						.ColorAndOpacity(Texto)
						.AutoWrapText(true)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Text_Lambda([Elegido]() { const FTarjetaMundoNave* M = Elegido(); return IdiomaJE::Texto(M ? M->Descripcion : FString()); })
						.Font(Fuente(15))
						.ColorAndOpacity(Texto)
						.AutoWrapText(true)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.f, 14.f, 0.f, 0.f)
					[
						SNew(STextBlock)
						.Text_Lambda([this]() {
                            return IdiomaJE::Texto(SelMundo == ANaveBase::MundoMinas ?
                                TEXT("POR VIAJE · Centinela e Iria\nRescate de carga · Abre 3 cofres · 90 cr\nCaza en la Sima · Derrota a Nahra.") :
                                SelMundo == ANaveBase::MundoSaldo ? TEXT("POR VIAJE · Televisor de exposición\nDos mitades de tarjeta abren el almacén\nDespide al Gerente.") :
                                SelMundo == ANaveBase::MundoPuerto ? TEXT("Vende la carga y entrega tus contratos.") : TEXT("Destino de prueba"));
                        })
						.Font(Fuente(12))
						.ColorAndOpacity(TextoSuave)
						.AutoWrapText(true)
					]
					+ SVerticalBox::Slot()
					.FillHeight(1.f)
					[
						SNew(SBox)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(SButton)
						.ButtonStyle(&EstiloLimpio)
						.IsFocusable(false)
						.IsEnabled_Lambda(Puede)
						.OnClicked_Lambda([this]() { FijarRumboElegido(); return FReply::Handled(); })
						[
							SNew(SBorder)
							.BorderImage(&RedondoChico)
							.BorderBackgroundColor_Lambda([this, ColorMundo, Puede]()
							{
								if (!Puede()) { return FLinearColor(0.3f, 0.35f, 0.4f, 0.25f); }
								return ConAlfa(ColorMundo(), 0.75f + 0.25f * FMath::Sin(Tiempo * 4.f));
							})
							.HAlign(HAlign_Center)
							.Padding(FMargin(0.f, 12.f))
							[
								SNew(STextBlock)
								.Text_Lambda([Elegido]()
								{
									const FTarjetaMundoNave* M = Elegido();
									return FText::FromString(MandoJE::AyudaMenu(!M || !M->bJugable ? TEXT("Próximamente") : M->bAqui ? TEXT("Aquí estás") : M->bRumbo ? TEXT("DESPEGAR   [Enter]") : TEXT("FIJAR RUMBO   [Enter]")));
								})
								.Font(Fuente(16, true))
								.ColorAndOpacity_Lambda([Puede]() { return FSlateColor(Puede() ? Fondo : TextoSuave); })
							]
						]
					]
				]
			]
		];
}

void STerminalNave::ReconstruirMundos()
{
	if (!ListaMundos.IsValid())
	{
		return;
	}
	ListaMundos->ClearChildren();
	BotonesMundo.Reset();
	for (int32 i = 0; i < Mundos.Num(); ++i)
	{
		const FTarjetaMundoNave& M = Mundos[i];
		TSharedPtr<SButton> Boton;
		ListaMundos->AddSlot()
		.AutoHeight()
		.Padding(0.f, 0.f, 0.f, 8.f)
		[
			SAssignNew(Boton, SButton)
			.ButtonStyle(&EstiloLimpio)
			.IsFocusable(false)
			.OnClicked_Lambda([this, i]()
			{
				SeleccionarMundo(i);
				return FReply::Handled();
			})
			[
				SNew(SBorder)
				.BorderImage(&RedondoChico)
				.BorderBackgroundColor_Lambda([this, i]()
				{
					if (!Mundos.IsValidIndex(i)) { return FLinearColor::Transparent; }
					const bool bHover = BotonesMundo.IsValidIndex(i) && BotonesMundo[i].IsValid() && BotonesMundo[i]->IsHovered();
					const float A = SelMundo == i ? 0.8f + 0.2f * FMath::Sin(Tiempo * 5.f) : (bHover ? 0.45f : 0.16f);
					return ConAlfa(Mundos[i].Tierra, A);
				})
				.Padding(2.f)
				[
					SNew(SBorder)
					.BorderImage(&RedondoChico)
					.BorderBackgroundColor_Lambda([this, i]()
					{
						if (!Mundos.IsValidIndex(i)) { return FLinearColor::Transparent; }
						const FLinearColor B(0.02f, 0.05f, 0.075f, 0.95f);
						return SelMundo == i ? FMath::Lerp(B, ConAlfa(Mundos[i].Tierra * 0.25f, 0.95f), 0.5f) : B;
					})
					.Padding(FMargin(12.f, 10.f))
					[
						SNew(SHorizontalBox)
						// Bolita del planeta: mar con un "continente" encima.
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						[
							SNew(SBox)
							.WidthOverride(40.f)
							.HeightOverride(40.f)
							[
								SNew(SOverlay)
								+ SOverlay::Slot()
								[
									SNew(SBorder)
									.BorderImage(&Circulo)
									.BorderBackgroundColor(M.Mar)
								]
								+ SOverlay::Slot()
								.HAlign(HAlign_Left)
								.VAlign(VAlign_Top)
								.Padding(FMargin(7.f, 8.f, 0.f, 0.f))
								[
									SNew(SBox)
									.WidthOverride(18.f)
									.HeightOverride(14.f)
									[
										SNew(SBorder)
										.BorderImage(&Circulo)
										.BorderBackgroundColor(M.Tierra)
									]
								]
							]
						]
						+ SHorizontalBox::Slot()
						.FillWidth(1.f)
						.VAlign(VAlign_Center)
						.Padding(14.f, 0.f, 0.f, 0.f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot()
							.AutoHeight()
							[
								SNew(STextBlock)
								.Text(IdiomaJE::Texto(FString::Printf(TEXT("%d.  %s"), i + 1, *IdiomaJE::Tr(M.Nombre))))
								.Font(Fuente(16, true))
								.ColorAndOpacity(Texto)
							]
							+ SVerticalBox::Slot()
							.AutoHeight()
							[
								SNew(STextBlock)
								.Text(IdiomaJE::Texto(!M.bJugable ? FString(TEXT("Próximamente")) : M.bAqui ? FString(TEXT("Aquí estás")) : (M.bRumbo ? FString(TEXT("RUMBO FIJADO")) : FString(TEXT("disponible")))))
								.Font(Fuente(11, true))
								.ColorAndOpacity(M.bAqui || M.bRumbo ? M.Tierra : TextoSuave)
							]
						]
					]
				]
			]
		];
		BotonesMundo.Add(Boton);
	}
}

void STerminalNave::FijarMundos(const TArray<FTarjetaMundoNave>& Nuevos, int32 Elegido)
{
	Mundos = Nuevos;
	SelMundo = FMath::Clamp(Elegido, 0, FMath::Max(0, Mundos.Num() - 1));
	ReconstruirMundos();
}

void STerminalNave::FijarImagenPlaneta(UTexture* Textura)
{
	BrushPlaneta.SetResourceObject(Textura);
	bHayImagen = Textura != nullptr;
}

void STerminalNave::SeleccionarMundo(int32 Indice)
{
	if (!Mundos.IsValidIndex(Indice) || Indice == SelMundo)
	{
		return;
	}
	SelMundo = Indice;
	Sonar(TEXT("S_Nave_Mover"));
	if (AlVerMundo)
	{
		AlVerMundo(SelMundo);
	}
}

void STerminalNave::MoverMundo(int32 D)
{
	SeleccionarMundo(FMath::Clamp(SelMundo + D, 0, FMath::Max(0, Mundos.Num() - 1)));
}

void STerminalNave::FijarRumboElegido()
{
	if (!Mundos.IsValidIndex(SelMundo))
	{
		return;
	}
	FString Msg;
	const bool bOk = AlFijarRumbo ? AlFijarRumbo(SelMundo, Msg) : false;
	if (bOk)
	{
		DestelloRumbo = 1.f;
		Mensaje(Msg, Instalado);
		Sonar(TEXT("S_Nave_Abrir"));
	}
	else
	{
		Sacudida = 1.f;
		Mensaje(Msg, Rojo);
		Sonar(TEXT("S_Nave_NoAlcanza"));
	}
}

// ---------------------------------------------------------------------------------------------
// Mejoras
// ---------------------------------------------------------------------------------------------

TSharedRef<SWidget> STerminalNave::CrearPanelMejoras()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(0.56f)
		.Padding(0.f, 0.f, 18.f, 0.f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
				SAssignNew(Rejilla, SUniformGridPanel)
				.SlotPadding(FMargin(5.f))
				.MinDesiredSlotHeight(116.f)
			]
		]
		+ SHorizontalBox::Slot()
		.FillWidth(0.44f)
		[
			CrearDetalle()
		];
}


TSharedRef<SWidget> STerminalNave::CrearDetalle()
{
	auto Color = [this]() { const FTarjetaMejoraNave* T = Elegida(); return T ? T->Color : Cian; };
	auto Puede = [this]()
	{
		const FTarjetaMejoraNave* T = Elegida();
		return T && !T->bInstalada && Creditos >= T->Precio;
	};
	return SNew(SBorder)
		.BorderImage(&Redondo)
		.BorderBackgroundColor_Lambda([Color]() { return ConAlfa(Color(), 0.07f); })
		.Padding(FMargin(22.f, 18.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { const FTarjetaMejoraNave* T = Elegida(); return IdiomaJE::Texto(T ? T->Categoria : FString()); })
				.Font(Fuente(12, true))
				.ColorAndOpacity_Lambda([Color]() { return FSlateColor(Color()); })
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 2.f, 0.f, 10.f)
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { const FTarjetaMejoraNave* T = Elegida(); return IdiomaJE::Texto(T ? T->Nombre : FString(TEXT("Sin mejoras"))); })
				.Font(Fuente(26, true))
				.ColorAndOpacity(Texto)
				.AutoWrapText(true)
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { const FTarjetaMejoraNave* T = Elegida(); return IdiomaJE::Texto(T ? T->Descripcion : FString()); })
				.Font(Fuente(15))
				.ColorAndOpacity(Texto)
				.AutoWrapText(true)
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 16.f, 0.f, 2.f)
			[
				SNew(STextBlock)
				.Text(IdiomaJE::Texto(TEXT("EFECTO")))
				.Font(Fuente(11, true))
				.ColorAndOpacity(TextoSuave)
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { const FTarjetaMejoraNave* T = Elegida(); return IdiomaJE::Texto(T ? T->Efecto : FString()); })
				.Font(Fuente(15, true))
				.ColorAndOpacity_Lambda([Color]() { return FSlateColor(Color()); })
				.AutoWrapText(true)
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 14.f, 0.f, 2.f)
			[
				SNew(STextBlock)
				.Text(IdiomaJE::Texto(TEXT("INSTALACION")))
				.Font(Fuente(11, true))
				.ColorAndOpacity(TextoSuave)
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text_Lambda([this]()
				{
					const FTarjetaMejoraNave* T = Elegida();
					return IdiomaJE::Texto(T ? JE_FORMATO("Ranura %d de la bahia (puente, a la izquierda)", "Bay slot %d (bridge, on the left)", T->Ranura + 1) : FString());
				})
				.Font(Fuente(13))
				.ColorAndOpacity(Texto)
			]
			+ SVerticalBox::Slot()
			.FillHeight(1.f)
			[
				SNew(SBox)
			]
			// Precio y lo que queda.
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Bottom)
				[
					SNew(STextBlock)
					.Text_Lambda([this]()
					{
						const FTarjetaMejoraNave* T = Elegida();
						return IdiomaJE::Texto(!T ? FString() : (T->bInstalada ? FString(TEXT("Instalada")) : FString::Printf(TEXT("%d cr"), T->Precio)));
					})
					.Font(Fuente(28, true))
					.ColorAndOpacity_Lambda([this]()
					{
						const FTarjetaMejoraNave* T = Elegida();
						if (T && T->bInstalada) { return FSlateColor(Instalado); }
						return FSlateColor(T && Creditos < T->Precio ? Rojo : FLinearColor(1.f, 0.8f, 0.4f));
					})
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.f)
				.VAlign(VAlign_Bottom)
				.Padding(14.f, 0.f, 0.f, 6.f)
				[
					SNew(STextBlock)
					.Text_Lambda([this]()
					{
						const FTarjetaMejoraNave* T = Elegida();
						if (!T || T->bInstalada) { return FText::GetEmpty(); }
						return IdiomaJE::Texto(Creditos >= T->Precio
							? JE_FORMATO("te quedan %d cr", "%d cr left", Creditos - T->Precio)
							: JE_FORMATO("faltan %d cr", "%d cr short", T->Precio - Creditos));
					})
					.Font(Fuente(13))
					.ColorAndOpacity(TextoSuave)
				]
			]
			// Boton de instalar.
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 12.f, 0.f, 0.f)
			[
				SNew(SButton)
				.ButtonStyle(&EstiloLimpio)
				.IsFocusable(false)
				.IsEnabled_Lambda(Puede)
				.OnClicked_Lambda([this]() { ComprarElegida(); return FReply::Handled(); })
				[
					SNew(SBorder)
					.BorderImage(&RedondoChico)
					.BorderBackgroundColor_Lambda([this, Color, Puede]()
					{
						if (!Puede()) { return FLinearColor(0.3f, 0.35f, 0.4f, 0.25f); }
						return ConAlfa(Color(), 0.75f + 0.25f * FMath::Sin(Tiempo * 4.f));
					})
					.HAlign(HAlign_Center)
					.Padding(FMargin(0.f, 12.f))
					[
						SNew(STextBlock)
						.Text_Lambda([this]()
						{
							const FTarjetaMejoraNave* T = Elegida();
							if (T && T->bInstalada) { return IdiomaJE::Texto(TEXT("YA INSTALADA")); }
							if (T && Creditos < T->Precio) { return IdiomaJE::Texto(TEXT("CREDITOS INSUFICIENTES")); }
							return FText::FromString(MandoJE::AyudaMenu(TEXT("INSTALAR   [Enter]")));
						})
						.Font(Fuente(16, true))
						.ColorAndOpacity_Lambda([Puede]() { return FSlateColor(Puede() ? Fondo : TextoSuave); })
					]
				]
			]
		];
}

void STerminalNave::ReconstruirTarjetas()
{
	if (!Rejilla.IsValid())
	{
		return;
	}
	Rejilla->ClearChildren();
	Botones.Reset();
	for (int32 i = 0; i < Tarjetas.Num(); ++i)
	{
		const FTarjetaMejoraNave& T = Tarjetas[i];
		TSharedPtr<SButton> Boton;
		Rejilla->AddSlot(i % Columnas, i / Columnas)
		[
			SAssignNew(Boton, SButton)
			.ButtonStyle(&EstiloLimpio)
			.IsFocusable(false)
			.OnClicked_Lambda([this, i]()
			{
				if (Sel != i)
				{
					Sel = i;
					Sonar(TEXT("S_Nave_Mover"));
				}
				return FReply::Handled();
			})
			[
				// Borde: fuerte si esta elegida, medio con el raton encima.
				SNew(SBorder)
				.BorderImage(&RedondoChico)
				.BorderBackgroundColor_Lambda([this, i]()
				{
					if (!Tarjetas.IsValidIndex(i)) { return FLinearColor::Transparent; }
					const FLinearColor C = Tarjetas[i].Color;
					const bool bHover = Botones.IsValidIndex(i) && Botones[i].IsValid() && Botones[i]->IsHovered();
					float A = Sel == i ? 0.8f + 0.2f * FMath::Sin(Tiempo * 5.f) : (bHover ? 0.45f : 0.16f);
					A = FMath::Max(A, Destellos.IsValidIndex(i) ? Destellos[i] : 0.f);
					return ConAlfa(C, A);
				})
				.Padding(2.f)
				[
					SNew(SBorder)
					.BorderImage(&RedondoChico)
					.BorderBackgroundColor_Lambda([this, i]()
					{
						if (!Tarjetas.IsValidIndex(i)) { return FLinearColor::Transparent; }
						FLinearColor B = Tarjetas[i].bInstalada ? FLinearColor(0.02f, 0.07f, 0.05f, 0.95f) : FLinearColor(0.02f, 0.05f, 0.075f, 0.95f);
						if (Sel == i) { B = FMath::Lerp(B, ConAlfa(Tarjetas[i].Color * 0.25f, 0.95f), 0.5f); }
						const float D = Destellos.IsValidIndex(i) ? Destellos[i] : 0.f;
						return FMath::Lerp(B, ConAlfa(Tarjetas[i].Color, 0.95f), D * 0.7f);
					})
					.Padding(FMargin(0.f))
					[
						SNew(SHorizontalBox)
						// Franja de color a la izquierda.
						+ SHorizontalBox::Slot()
						.AutoWidth()
						[
							SNew(SBox)
							.WidthOverride(5.f)
							[
								SNew(SBorder)
								.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
								.BorderBackgroundColor(ConAlfa(T.Color, T.bInstalada ? 1.f : 0.6f))
							]
						]
						+ SHorizontalBox::Slot()
						.FillWidth(1.f)
						.Padding(FMargin(14.f, 10.f))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot()
							.AutoHeight()
							[
								SNew(STextBlock)
								.Text(IdiomaJE::Texto(T.Categoria))
								.Font(Fuente(10, true))
								.ColorAndOpacity(T.Color)
							]
							+ SVerticalBox::Slot()
							.AutoHeight()
							.Padding(0.f, 2.f, 0.f, 0.f)
							[
								SNew(STextBlock)
								.Text(IdiomaJE::Texto(T.Nombre))
								.Font(Fuente(16, true))
								.ColorAndOpacity(Texto)
							]
							+ SVerticalBox::Slot()
							.FillHeight(1.f)
							[
								SNew(SBox)
							]
							+ SVerticalBox::Slot()
							.AutoHeight()
							[
								SNew(STextBlock)
								.Text(IdiomaJE::Texto(T.bInstalada ? FString(TEXT("INSTALADA")) : FString::Printf(TEXT("%d cr"), T.Precio)))
								.Font(Fuente(14, true))
								.ColorAndOpacity_Lambda([this, i]()
								{
									if (!Tarjetas.IsValidIndex(i)) { return FSlateColor(Texto); }
									const FTarjetaMejoraNave& X = Tarjetas[i];
									if (X.bInstalada) { return FSlateColor(Instalado); }
									return FSlateColor(Creditos >= X.Precio ? FLinearColor(1.f, 0.8f, 0.4f) : Rojo * 0.9f);
								})
							]
						]
					]
				]
			]
		];
		Botones.Add(Boton);
	}
}

void STerminalNave::FijarMejoras(const TArray<FTarjetaMejoraNave>& Nuevas, int32 NuevosCreditos)
{
	const bool bMismas = Nuevas.Num() == Tarjetas.Num();
	Tarjetas = Nuevas;
	Creditos = NuevosCreditos;
	Destellos.SetNum(Tarjetas.Num());
	Sel = FMath::Clamp(Sel, 0, FMath::Max(0, Tarjetas.Num() - 1));
	if (!bMismas || Botones.Num() == 0)
	{
		Sel = 0;
		// Empieza en la primera que no este instalada.
		for (int32 i = 0; i < Tarjetas.Num(); ++i)
		{
			if (!Tarjetas[i].bInstalada)
			{
				Sel = i;
				break;
			}
		}
	}
	ReconstruirTarjetas();
}

const FTarjetaMejoraNave* STerminalNave::Elegida() const
{
	return Tarjetas.IsValidIndex(Sel) ? &Tarjetas[Sel] : nullptr;
}

void STerminalNave::Seleccionar(int32 Indice)
{
	if (Tarjetas.IsValidIndex(Indice))
	{
		Sel = Indice;
	}
}

void STerminalNave::Mover(int32 Dx, int32 Dy)
{
	if (Tarjetas.Num() == 0)
	{
		return;
	}
	const int32 Col = Sel % Columnas;
	const int32 Fila = Sel / Columnas;
	int32 Nuevo = Sel;
	if (Dx != 0)
	{
		const int32 C = FMath::Clamp(Col + Dx, 0, Columnas - 1);
		Nuevo = Fila * Columnas + C;
	}
	if (Dy != 0)
	{
		Nuevo = (Fila + Dy) * Columnas + Col;
	}
	if (Tarjetas.IsValidIndex(Nuevo) && Nuevo != Sel)
	{
		Sel = Nuevo;
		Sonar(TEXT("S_Nave_Mover"));
	}
}

void STerminalNave::ComprarElegida()
{
	const FTarjetaMejoraNave* T = Elegida();
	if (!T)
	{
		return;
	}
	FString Msg;
	const bool bOk = AlComprar ? AlComprar(T->Id, Msg) : false;
	if (bOk)
	{
		if (Destellos.IsValidIndex(Sel))
		{
			Destellos[Sel] = 1.f;
		}
		Mensaje(Msg, Instalado);
	}
	else
	{
		Sacudida = 1.f;
		Mensaje(Msg, Rojo);
		Sonar(TEXT("S_Nave_NoAlcanza"));
	}
}

void STerminalNave::Mensaje(const FString& Nuevo, const FLinearColor& Color)
{
	TextoMensaje = Nuevo;
	ColorMensaje = Color;
	EdadMensaje = 0.f;
}

void STerminalNave::Sonar(const TCHAR* Nombre) const
{
	if (AlSonar)
	{
		AlSonar(Nombre);
	}
}

void STerminalNave::MostrarVista(EVistaTerminalNave Nueva)
{
	const bool bCambio = Nueva != VistaActual;
	VistaActual = Nueva;
	if (Vistas.IsValid())
	{
		Vistas->SetActiveWidgetIndex(static_cast<int32>(Nueva));
	}
	if (bCambio)
	{
		CambioVista = 0.f;
	}
	if (AlCambiarVista)
	{
		AlCambiarVista(Nueva);
	}
	Enfocar();
}

void STerminalNave::Tick(const FGeometry& Geometria, const double TiempoActual, const float Dt)
{
	SCompoundWidget::Tick(Geometria, TiempoActual, Dt);
	Tiempo += Dt;
	EdadMensaje += Dt;
	Apertura = FMath::Min(1.f, Apertura + Dt / 0.2f);
	CambioVista = FMath::Min(1.f, CambioVista + Dt / 0.18f);
	Sacudida = FMath::Max(0.f, Sacudida - Dt * 3.f);
	DestelloRumbo = FMath::Max(0.f, DestelloRumbo - Dt * 1.4f);
	for (float& D : Destellos)
	{
		D = FMath::Max(0.f, D - Dt * 1.4f);
	}
	// Entrada: se desliza desde la derecha y aparece; al fallar, tiembla un poco; al cambiar de pestana, parpadea suave.
	const float E = 1.f - FMath::Pow(1.f - Apertura, 3.f);
	if (PanelMejoras.IsValid())
	{
		const float Temblor = FMath::Sin(Tiempo * 70.f) * 7.f * Sacudida;
		PanelMejoras->SetRenderTransform(TOptional<FSlateRenderTransform>(FSlateRenderTransform(FVector2f(50.f * (1.f - E) + Temblor, 0.f))));
		PanelMejoras->SetRenderOpacity(E);
	}
	if (Vistas.IsValid())
	{
		Vistas->SetRenderOpacity(0.35f + 0.65f * CambioVista);
	}
}

FReply STerminalNave::OnKeyDown(const FGeometry& Geometria, const FKeyEvent& Tecla)
{
	const FKey K = Tecla.GetKey();
	MandoJE::AnotarMenu(K);
	if (K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right)
	{
		if (AlCerrar)
		{
			AlCerrar();
		}
		return FReply::Handled();
	}
	if (K == EKeys::Tab || K == EKeys::Gamepad_RightShoulder || K == EKeys::Gamepad_LeftShoulder)
	{
		const int32 Paso = (Tecla.IsShiftDown() || K == EKeys::Gamepad_LeftShoulder) ? 2 : 1;
		MostrarVista(static_cast<EVistaTerminalNave>((static_cast<int32>(VistaActual) + Paso) % 3));
		Sonar(TEXT("S_Nave_Mover"));
		return FReply::Handled();
	}
	const bool bAceptar = (K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom) && !Tecla.IsRepeat();
	if (VistaActual == EVistaTerminalNave::Rumbo)
	{
		if (K == EKeys::Up || K == EKeys::W || K == EKeys::Gamepad_DPad_Up || K == EKeys::Left || K == EKeys::A) { MoverMundo(-1); return FReply::Handled(); }
		if (K == EKeys::Down || K == EKeys::S || K == EKeys::Gamepad_DPad_Down || K == EKeys::Right || K == EKeys::D) { MoverMundo(1); return FReply::Handled(); }
		if (bAceptar) { FijarRumboElegido(); return FReply::Handled(); }
		return FReply::Unhandled();
	}
	if (VistaActual == EVistaTerminalNave::Consola)
	{
		return FReply::Unhandled();
	}
	if (K == EKeys::Left || K == EKeys::A || K == EKeys::Gamepad_DPad_Left) { Mover(-1, 0); return FReply::Handled(); }
	if (K == EKeys::Right || K == EKeys::D || K == EKeys::Gamepad_DPad_Right) { Mover(1, 0); return FReply::Handled(); }
	if (K == EKeys::Up || K == EKeys::W || K == EKeys::Gamepad_DPad_Up) { Mover(0, -1); return FReply::Handled(); }
	if (K == EKeys::Down || K == EKeys::S || K == EKeys::Gamepad_DPad_Down) { Mover(0, 1); return FReply::Handled(); }
	if (bAceptar)
	{
		ComprarElegida();
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

// ---------------------------------------------------------------------------------------------
// Consola de texto (la de siempre, dentro del mismo marco)
// ---------------------------------------------------------------------------------------------

TSharedRef<SWidget> STerminalNave::CrearConsola()
{
	return SNew(SBorder)
		.BorderImage(&Redondo)
		.BorderBackgroundColor(FLinearColor(0.f, 0.015f, 0.01f, 0.9f))
		.Padding(FMargin(20.f, 14.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(STextBlock)
				.Text(IdiomaJE::Texto(TEXT("BIO-TERMINAL  //  Tienda orbital de bioprospectores")))
				.Font(FuenteTerminal(15))
				.ColorAndOpacity(Ambar)
			]
			+ SVerticalBox::Slot()
			.FillHeight(1.f)
			[
				SAssignNew(Scroll, SScrollBox)
				+ SScrollBox::Slot()
				[
					SAssignNew(Lineas, SVerticalBox)
				]
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 10.f, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				[
					SNew(STextBlock)
					.Text(IdiomaJE::Texto(TEXT("> ")))
					.Font(FuenteTerminal(16))
					.ColorAndOpacity(Verde)
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.f)
				[
					SAssignNew(Entrada, SEditableText)
					.Font(FuenteTerminal(16))
					.ColorAndOpacity(Verde)
					.HintText(IdiomaJE::Texto(TEXT("escribe un comando (ayuda)")))
					.ClearKeyboardFocusOnCommit(false)
					.OnKeyDownHandler(this, &STerminalNave::AlPresionarTecla)
					.OnTextCommitted_Lambda([this](const FText& Escrito, ETextCommit::Type Tipo)
					{
						if (Tipo != ETextCommit::OnEnter)
						{
							return;
						}
						const FString Comando = Escrito.ToString().TrimStartAndEnd();
						Entrada->SetText(FText::GetEmpty());
						if (!Comando.IsEmpty())
						{
							AgregarLinea(TEXT("> ") + Comando, Gris);
							if (AlEscribirComando)
							{
								AlEscribirComando(Comando);
							}
						}
						Enfocar();
					})
				]
			]
		];
}


void STerminalNave::AgregarLinea(const FString& Linea, const FLinearColor& Color)
{
	Lineas->AddSlot()
	.AutoHeight()
	.Padding(0.f, 1.f)
	[
		SNew(STextBlock)
		.Text(IdiomaJE::Texto(Linea))
		.Font(FuenteTerminal(15))
		.ColorAndOpacity(Color)
		.AutoWrapText(true)
	];
	Scroll->ScrollToEnd();
}

void STerminalNave::Limpiar()
{
	Lineas->ClearChildren();
}

void STerminalNave::Enfocar()
{
	if (!FSlateApplication::IsInitialized())
	{
		return;
	}
	if (EnConsola() && Entrada.IsValid())
	{
		FSlateApplication::Get().SetKeyboardFocus(Entrada, EFocusCause::SetDirectly);
	}
	else
	{
		FSlateApplication::Get().SetKeyboardFocus(SharedThis(this), EFocusCause::SetDirectly);
	}
}

FReply STerminalNave::AlPresionarTecla(const FGeometry& Geometria, const FKeyEvent& Tecla)
{
	if (Tecla.GetKey() == EKeys::Escape)
	{
		if (AlCerrar)
		{
			AlCerrar();
		}
		return FReply::Handled();
	}
	if (Tecla.GetKey() == EKeys::Tab)
	{
		MostrarVista(Tecla.IsShiftDown() ? EVistaTerminalNave::Mejoras : EVistaTerminalNave::Rumbo);
		Sonar(TEXT("S_Nave_Mover"));
		return FReply::Handled();
	}
	return FReply::Unhandled();
}
