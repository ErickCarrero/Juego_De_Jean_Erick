#include "TerminalNave.h"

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

const FLinearColor STerminalNave::Verde(0.35f, 1.0f, 0.55f);
const FLinearColor STerminalNave::Ambar(1.0f, 0.72f, 0.25f);
const FLinearColor STerminalNave::Gris(0.55f, 0.65f, 0.6f);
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
	const FLinearColor TextoSuave(0.5f, 0.66f, 0.74f);
	const FLinearColor Instalado(0.45f, 1.f, 0.6f);

	FLinearColor ConAlfa(FLinearColor C, float A)
	{
		C.A = A;
		return C;
	}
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

	const FSlateBrush* Blanco = FCoreStyle::Get().GetBrush("WhiteBrush");

	ChildSlot
	[
		SNew(SOverlay)
		// Velo: con las mejoras se ve la nave detras (la bahia esta a la izquierda); con la consola, mas oscuro.
		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(Blanco)
			.BorderBackgroundColor_Lambda([this]()
			{
				return FLinearColor(0.f, 0.01f, 0.02f, (bConsola ? 0.55f : 0.28f) * Apertura);
			})
		]
		+ SOverlay::Slot()
		[
			SAssignNew(Vistas, SWidgetSwitcher)
			.WidgetIndex(0)
			+ SWidgetSwitcher::Slot()
			[
				CrearPanelMejoras()
			]
			+ SWidgetSwitcher::Slot()
			[
				CrearConsola()
			]
		]
	];
}

// ---------------------------------------------------------------------------------------------
// Panel de mejoras
// ---------------------------------------------------------------------------------------------

TSharedRef<SWidget> STerminalNave::CrearPanelMejoras()
{
	TSharedRef<SWidget> Panel =
		SNew(SBox)
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Center)
		.Padding(FMargin(0.f, 0.f, 70.f, 0.f))
		[
			SNew(SBox)
			.WidthOverride(1060.f)
			.HeightOverride(660.f)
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
						.Padding(FMargin(26.f, 20.f))
						[
							SNew(SVerticalBox)
							// Encabezado: titulo, pestanas y creditos.
							+ SVerticalBox::Slot()
							.AutoHeight()
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot()
								.FillWidth(1.f)
								[
									SNew(SVerticalBox)
									+ SVerticalBox::Slot()
									.AutoHeight()
									[
										SNew(STextBlock)
										.Text(FText::FromString(TEXT("BAHIA DE INSTALACIONES")))
										.Font(Fuente(24, true))
										.ColorAndOpacity(Texto)
									]
									+ SVerticalBox::Slot()
									.AutoHeight()
									[
										SNew(STextBlock)
										.Text(FText::FromString(TEXT("Terminal de la nave  //  cada mejora se instala en el puente")))
										.Font(Fuente(12))
										.ColorAndOpacity(TextoSuave)
									]
								]
								+ SHorizontalBox::Slot()
								.AutoWidth()
								.VAlign(VAlign_Center)
								.Padding(0.f, 0.f, 18.f, 0.f)
								[
									SNew(STextBlock)
									.Text(FText::FromString(TEXT("MEJORAS   |   consola [Tab]")))
									.Font(Fuente(12, true))
									.ColorAndOpacity(TextoSuave)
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
										.Text_Lambda([this]() { return FText::FromString(FString::Printf(TEXT("%d cr"), Creditos)); })
										.Font(Fuente(20, true))
										.ColorAndOpacity(FLinearColor(1.f, 0.8f, 0.4f))
									]
								]
							]
							// Linea fina.
							+ SVerticalBox::Slot()
							.AutoHeight()
							.Padding(0.f, 14.f, 0.f, 14.f)
							[
								SNew(SBox)
								.HeightOverride(1.f)
								[
									SNew(SBorder)
									.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
									.BorderBackgroundColor(ConAlfa(Cian, 0.35f))
								]
							]
							// Tarjetas a la izquierda, detalle a la derecha.
							+ SVerticalBox::Slot()
							.FillHeight(1.f)
							[
								SNew(SHorizontalBox)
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
									.Text_Lambda([this]() { return FText::FromString(TextoMensaje); })
									.Font(Fuente(14, true))
									.ColorAndOpacity_Lambda([this]()
									{
										const float A = FMath::Clamp(1.f - (EdadMensaje - 2.5f) / 0.6f, 0.f, 1.f);
										return FSlateColor(ConAlfa(ColorMensaje, A));
									})
								]
								+ SHorizontalBox::Slot()
								.AutoWidth()
								[
									SNew(STextBlock)
									.Text(FText::FromString(TEXT("Flechas / raton: elegir     Enter: instalar     Tab: consola     Esc: salir")))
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
							return TOptional<FSlateRenderTransform>(FSlateRenderTransform(FVector2f(0.f, FMath::Frac(Tiempo * 0.22f) * 650.f)));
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
				.Text_Lambda([this]() { const FTarjetaMejoraNave* T = Elegida(); return FText::FromString(T ? T->Categoria.ToUpper() : FString()); })
				.Font(Fuente(12, true))
				.ColorAndOpacity_Lambda([Color]() { return FSlateColor(Color()); })
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 2.f, 0.f, 10.f)
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { const FTarjetaMejoraNave* T = Elegida(); return FText::FromString(T ? T->Nombre : FString(TEXT("Sin mejoras"))); })
				.Font(Fuente(26, true))
				.ColorAndOpacity(Texto)
				.AutoWrapText(true)
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { const FTarjetaMejoraNave* T = Elegida(); return FText::FromString(T ? T->Descripcion : FString()); })
				.Font(Fuente(15))
				.ColorAndOpacity(Texto)
				.AutoWrapText(true)
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 16.f, 0.f, 2.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("EFECTO")))
				.Font(Fuente(11, true))
				.ColorAndOpacity(TextoSuave)
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { const FTarjetaMejoraNave* T = Elegida(); return FText::FromString(T ? T->Efecto : FString()); })
				.Font(Fuente(15, true))
				.ColorAndOpacity_Lambda([Color]() { return FSlateColor(Color()); })
				.AutoWrapText(true)
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 14.f, 0.f, 2.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("INSTALACION")))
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
					return FText::FromString(T ? FString::Printf(TEXT("Ranura %d de la bahia (puente, a la izquierda)"), T->Ranura + 1) : FString());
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
						return FText::FromString(!T ? FString() : (T->bInstalada ? FString(TEXT("Instalada")) : FString::Printf(TEXT("%d cr"), T->Precio)));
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
						return FText::FromString(Creditos >= T->Precio
							? FString::Printf(TEXT("te quedan %d cr"), Creditos - T->Precio)
							: FString::Printf(TEXT("faltan %d cr"), T->Precio - Creditos));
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
							if (T && T->bInstalada) { return FText::FromString(TEXT("YA INSTALADA")); }
							if (T && Creditos < T->Precio) { return FText::FromString(TEXT("CREDITOS INSUFICIENTES")); }
							return FText::FromString(TEXT("INSTALAR   [Enter]"));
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
								.Text(FText::FromString(T.Categoria.ToUpper()))
								.Font(Fuente(10, true))
								.ColorAndOpacity(T.Color)
							]
							+ SVerticalBox::Slot()
							.AutoHeight()
							.Padding(0.f, 2.f, 0.f, 0.f)
							[
								SNew(STextBlock)
								.Text(FText::FromString(T.Nombre))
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
								.Text(FText::FromString(T.bInstalada ? FString(TEXT("INSTALADA")) : FString::Printf(TEXT("%d cr"), T.Precio)))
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

void STerminalNave::MostrarConsola(bool bNueva)
{
	bConsola = bNueva;
	if (Vistas.IsValid())
	{
		Vistas->SetActiveWidgetIndex(bConsola ? 1 : 0);
	}
	Enfocar();
}

void STerminalNave::Tick(const FGeometry& Geometria, const double TiempoActual, const float Dt)
{
	SCompoundWidget::Tick(Geometria, TiempoActual, Dt);
	Tiempo += Dt;
	EdadMensaje += Dt;
	Apertura = FMath::Min(1.f, Apertura + Dt / 0.28f);
	Sacudida = FMath::Max(0.f, Sacudida - Dt * 3.f);
	for (float& D : Destellos)
	{
		D = FMath::Max(0.f, D - Dt * 1.4f);
	}
	// Entrada: se desliza desde la derecha y aparece; al fallar una compra, tiembla un poco.
	const float E = 1.f - FMath::Pow(1.f - Apertura, 3.f);
	if (PanelMejoras.IsValid())
	{
		const float Temblor = FMath::Sin(Tiempo * 70.f) * 7.f * Sacudida;
		PanelMejoras->SetRenderTransform(TOptional<FSlateRenderTransform>(FSlateRenderTransform(FVector2f(50.f * (1.f - E) + Temblor, 0.f))));
		PanelMejoras->SetRenderOpacity(E);
	}
}

FReply STerminalNave::OnKeyDown(const FGeometry& Geometria, const FKeyEvent& Tecla)
{
	const FKey K = Tecla.GetKey();
	if (K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right)
	{
		if (AlCerrar)
		{
			AlCerrar();
		}
		return FReply::Handled();
	}
	if (K == EKeys::Tab || K == EKeys::Gamepad_Special_Left)
	{
		MostrarConsola(!bConsola);
		return FReply::Handled();
	}
	if (bConsola)
	{
		return FReply::Unhandled();
	}
	if (K == EKeys::Left || K == EKeys::A || K == EKeys::Gamepad_DPad_Left) { Mover(-1, 0); return FReply::Handled(); }
	if (K == EKeys::Right || K == EKeys::D || K == EKeys::Gamepad_DPad_Right) { Mover(1, 0); return FReply::Handled(); }
	if (K == EKeys::Up || K == EKeys::W || K == EKeys::Gamepad_DPad_Up) { Mover(0, -1); return FReply::Handled(); }
	if (K == EKeys::Down || K == EKeys::S || K == EKeys::Gamepad_DPad_Down) { Mover(0, 1); return FReply::Handled(); }
	if ((K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom) && !Tecla.IsRepeat())
	{
		ComprarElegida();
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

// ---------------------------------------------------------------------------------------------
// Consola de texto (la de siempre)
// ---------------------------------------------------------------------------------------------

TSharedRef<SWidget> STerminalNave::CrearConsola()
{
	const FSlateBrush* Blanco = FCoreStyle::Get().GetBrush("WhiteBrush");
	return SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(980.f)
			.HeightOverride(640.f)
			[
				// Marco de la pantalla.
				SNew(SBorder)
				.BorderImage(Blanco)
				.BorderBackgroundColor(FLinearColor(0.12f, 0.16f, 0.14f, 1.f))
				.Padding(6.f)
				[
					SNew(SBorder)
					.BorderImage(Blanco)
					.BorderBackgroundColor(FLinearColor(0.01f, 0.03f, 0.02f, 0.97f))
					.Padding(FMargin(22.f, 16.f))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot()
						.AutoHeight()
						.Padding(0.f, 0.f, 0.f, 10.f)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("BIO-TERMINAL  //  Tienda orbital de bioprospectores")))
							.Font(FuenteTerminal(18))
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
								.Text(FText::FromString(TEXT("> ")))
								.Font(FuenteTerminal(16))
								.ColorAndOpacity(Verde)
							]
							+ SHorizontalBox::Slot()
							.FillWidth(1.f)
							[
								SAssignNew(Entrada, SEditableText)
								.Font(FuenteTerminal(16))
								.ColorAndOpacity(Verde)
								.HintText(FText::FromString(TEXT("escribe un comando (ayuda)")))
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
						+ SVerticalBox::Slot()
						.AutoHeight()
						.Padding(0.f, 8.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("Enter: ejecutar    Tab: mejoras    Esc: salir")))
							.Font(FuenteTerminal(11))
							.ColorAndOpacity(Gris)
						]
					]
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
		.Text(FText::FromString(Linea))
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
	if (bConsola && Entrada.IsValid())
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
		MostrarConsola(false);
		return FReply::Handled();
	}
	return FReply::Unhandled();
}
