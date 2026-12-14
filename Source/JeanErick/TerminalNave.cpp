#include "TerminalNave.h"

#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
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
}

void STerminalNave::Construct(const FArguments& InArgs)
{
	const FSlateBrush* Blanco = FCoreStyle::Get().GetBrush("WhiteBrush");

	ChildSlot
	[
		// Fondo oscuro que cubre la pantalla del juego.
		SNew(SBorder)
		.BorderImage(Blanco)
		.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.55f))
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
								.OnTextCommitted_Lambda([this](const FText& Texto, ETextCommit::Type Tipo)
								{
									if (Tipo != ETextCommit::OnEnter)
									{
										return;
									}
									const FString Comando = Texto.ToString().TrimStartAndEnd();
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
							.Text(FText::FromString(TEXT("Enter: ejecutar    Esc: salir")))
							.Font(FuenteTerminal(11))
							.ColorAndOpacity(Gris)
						]
					]
				]
			]
		]
	];
}

void STerminalNave::AgregarLinea(const FString& Texto, const FLinearColor& Color)
{
	Lineas->AddSlot()
	.AutoHeight()
	.Padding(0.f, 1.f)
	[
		SNew(STextBlock)
		.Text(FText::FromString(Texto))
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
	if (Entrada.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetKeyboardFocus(Entrada, EFocusCause::SetDirectly);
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
	return FReply::Unhandled();
}
