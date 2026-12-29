#include "MenuJuego.h"
#include "MandoJE.h"
#include "Sistema/DificultadJE.h"
#include "Widgets/Input/SSpinBox.h"
#include "Kismet/GameplayStatics.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "PlanetaMinas.h"
#include "Sistema/AjustesEnemigoJE.h"
#include "Sistema/EnemigoJE.h"
#include "Widgets/Layout/SWrapBox.h"
#include "EngineUtils.h"
#include "InternetVeta.h"
#include "ModeloSelectorJE.h"
#include "Sistema/EquipoJE.h"
#include "Sistema/PartidaJE.h"
#include "Sistema/DatosJE.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SScaleBox.h"

#include "Algo/AnyOf.h"
#include "Engine/Engine.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "HudFilo.h"
#include "InterfazEstilo.h"
#include "InterfazJE.h"
#include "KitFilo.h"
#include "Tempestad.h"
#include "PartidaJE.h"
#include "ComponenteProgresionJE.h"
#include "AtributosJE.h"
#include "EstadisticasJE.h"
#include "MovimientoFilo.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

namespace
{
	// La portada conserva su proporción. El fondo de la nave queda como alternativa.
	class SPortadaOrbital : public SLeafWidget
	{
		TStrongObjectPtr<UTexture2D> Textura;
		FSlateBrush Fondo;
		double Inicio = 0;
	public:
		SLATE_BEGIN_ARGS(SPortadaOrbital) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&)
		{
			Inicio = FPlatformTime::Seconds();
			Textura.Reset(FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir() / TEXT("Slate/Portada.png")));
			Fondo.SetResourceObject(Textura.Get());
			Fondo.DrawAs = ESlateBrushDrawType::Image;
			SetVisibility(EVisibility::HitTestInvisible);
			SetCanTick(true);
		}
		virtual void Tick(const FGeometry&, const double, const float) override { Invalidate(EInvalidateWidgetReason::Paint); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1,1); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& E, int32 C,
			const FWidgetStyle&, bool) const override
		{
			if (!Textura.IsValid()) return C;
			const FVector2f D = G.GetLocalSize();
			const float T = float(FPlatformTime::Seconds()-Inicio);
			const FVector2f Src(Textura->GetSizeX(),Textura->GetSizeY());
			const FVector2f Size = Src * (FMath::Max(D.X/Src.X,D.Y/Src.Y)*(1.005f+0.004f*FMath::Sin(T*0.25f)));
			FSlateDrawElement::MakeBox(E,C,G.ToPaintGeometry(Size,FSlateLayoutTransform(FVector2f(D.X-Size.X,(D.Y-Size.Y)*.5f))),&Fondo);
			for (int32 I=0; I<56; ++I)
			{
				const float A = FMath::Frac(I*0.618034f+T*(0.012f+0.003f*(I%5)));
				const float R = 1.4f+I%4;
				const FVector2f P(D.X*(0.31f+0.69f*FMath::Frac(I*0.377f))+22.f*FMath::Sin(I+T*0.5f),D.Y*(1.f-A));
				FSlateDrawElement::MakeBox(E,C+1,G.ToPaintGeometry(FVector2f(R,R),FSlateLayoutTransform(P)),EstiloUI::RedondoChico(),
					ESlateDrawEffect::None,EstiloUI::Alfa(I%3 ? EstiloUI::Ambar : EstiloUI::Cian, FMath::Sin(A*PI)*(0.38f+0.28f*FMath::Cos(T+I))));
			}
			return C+1;
		}
	};

	/** Fila de opcion: nombre y valor con flechas. Izquierda / derecha (teclado o mando) o clic en las flechas lo cambian. */
	class SFilaOpcionJE : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SFilaOpcionJE) {}
		SLATE_END_ARGS()

		TFunction<FString()> Valor;
		TFunction<void(int32)> Cambiar;
		/** De 0 a 1 para mostrar una barrita (vacio = sin barra). */
		TFunction<float()> Fraccion;

		void Construct(const FArguments& InArgs, const FString& Nombre, const FButtonStyle* Estilo)
		{
			auto Flecha = [this, Estilo](const TCHAR* T, int32 D)
			{
				return SNew(SButton)
					.ButtonStyle(Estilo)
					.IsFocusable(false)
					.OnClicked_Lambda([this, D]() { Cambiar(D); return FReply::Handled(); })
					[
						SNew(SBox).WidthOverride(34.f).HAlign(HAlign_Center)[ EstiloUI::Texto(T, 18, EstiloUI::Cian) ]
					];
			};
			ChildSlot
			[
				SNew(SBorder)
				.BorderImage(EstiloUI::RedondoChico())
				.BorderBackgroundColor_Lambda([this]() { return EstiloUI::Alfa(EstiloUI::Cian, HasKeyboardFocus() ? 0.33f : (IsHovered() ? 0.17f : 0.045f)); })
				.Padding(FMargin(16.f, 6.f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ EstiloUI::Texto(Nombre, 15, EstiloUI::Claro, false) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Flecha(TEXT("<"), -1) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(190.f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
							[
								SNew(STextBlock)
								.Font(EstiloUI::Letra(15))
								.ColorAndOpacity(EstiloUI::Claro)
								.Text_Lambda([this]() { return Valor ? IdiomaJE::Texto(Valor()) : FText::GetEmpty(); })
							]
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
							[
								SNew(SBox)
								.HeightOverride(3.f)
								.WidthOverride_Lambda([this]() { return FOptionalSize(Fraccion ? 190.f * FMath::Clamp(Fraccion(), 0.f, 1.f) : 0.f); })
								[
									SNew(SBorder).BorderImage(EstiloUI::Blanco()).BorderBackgroundColor(EstiloUI::Cian)
								]
							]
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Flecha(TEXT(">"), 1) ]
				]
			];
		}

		virtual bool SupportsKeyboardFocus() const override { return true; }
		virtual void OnMouseEnter(const FGeometry& G, const FPointerEvent& E) override
		{
			SCompoundWidget::OnMouseEnter(G, E);
			FSlateApplication::Get().SetKeyboardFocus(AsShared(), EFocusCause::Mouse);
		}
		virtual FReply OnKeyDown(const FGeometry& G, const FKeyEvent& E) override
		{
			const FKey K = E.GetKey();
			if (K == EKeys::Left || K == EKeys::Gamepad_DPad_Left)
			{
				Cambiar(-1);
				return FReply::Handled();
			}
			if (K == EKeys::Right || K == EKeys::Gamepad_DPad_Right || K == EKeys::Enter || K == EKeys::Gamepad_FaceButton_Bottom)
			{
				Cambiar(1);
				return FReply::Handled();
			}
			return FReply::Unhandled();
		}
	};

	struct FPestanaPausa
	{
		EPantallaMenu Pantalla;
		const TCHAR* Nombre;
	};
	const FPestanaPausa PestanasPausa[] = {
		{ EPantallaMenu::Pausa, TEXT("PAUSA") }, { EPantallaMenu::Personajes, TEXT("PERSONAJES") }, { EPantallaMenu::Objetos, TEXT("ÍTEMS") },
		{ EPantallaMenu::Catalogo, TEXT("CATÁLOGO") }, { EPantallaMenu::Arsenal, TEXT("ARSENAL") }, { EPantallaMenu::Estadisticas, TEXT("ESTADÍSTICAS") }, { EPantallaMenu::Opciones, TEXT("OPCIONES") }, { EPantallaMenu::Controles, TEXT("CONTROLES") } };

	/** Suma un paso y deja el valor en la rejilla de pasos (0.1, 0.2...) dentro de sus limites. */
	float Pasar(float V, int32 D, float Paso, float Min, float Max)
	{
		return FMath::Clamp(FMath::RoundToFloat(V / Paso + D) * Paso, Min, Max);
	}
}

void SMenuJuego::Construct(const FArguments& InArgs, UInterfazJE* InInterfaz, bool bInPrincipal)
{
	Interfaz = InInterfaz;
	bPrincipal = bInPrincipal;
	bLab = InArgs._Lab;
	EstiloLimpio = FButtonStyle()
		.SetNormal(FSlateNoResource())
		.SetHovered(FSlateNoResource())
		.SetPressed(FSlateNoResource())
		.SetDisabled(FSlateNoResource())
		.SetNormalPadding(FMargin(0.f))
		.SetPressedPadding(FMargin(0.f));

	if (bLab)
	{
		ChildSlot[ SAssignNew(Lugar, SBox) ];
		Mostrar(EPantallaMenu::Pruebas);
		return;
	}
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SBox).Visibility(bPrincipal ? EVisibility::HitTestInvisible : EVisibility::Collapsed)
			[ bPrincipal ? StaticCastSharedRef<SWidget>(SNew(SPortadaOrbital)) : SNullWidget::NullWidget ] ]
		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(EstiloUI::Blanco())
			.BorderBackgroundColor_Lambda([this]()
			{
				const bool bRaiz = Pantalla == EPantallaMenu::Principal;
				return FLinearColor(0.f, 0.008f, 0.015f, bRaiz ? 0.f : 0.69f);
			})
		]
		// Degradado oscuro a la izquierda, detras de los botones.
		+ SOverlay::Slot().HAlign(HAlign_Left)
		[
			SNew(SBox).WidthOverride(1070.f)
			[
				SNew(SDegradadoJE).Desde(FLinearColor(0.002f, 0.006f, 0.019f, 0.87f)).Hasta(FLinearColor(0.f, 0.008f, 0.015f, 0.f))
			]
		]
		+ SOverlay::Slot()
		[
			SAssignNew(Lugar, SBox)
		]
	];
	Mostrar(bPrincipal ? EPantallaMenu::Principal : EPantallaMenu::Pausa);
}

void SMenuJuego::Mostrar(EPantallaMenu Nueva)
{
#if JE_PANEL_PRUEBAS
	// En el panel solo cambia el contenido; el foco se queda donde esta.
	if (bLab)
	{
		Pantalla = EPantallaMenu::Pruebas;
		Lugar->SetContent(CrearPruebas());
		return;
	}
#endif
	Editando=INDEX_NONE;
	MensajeControl.Reset();
	if(Nueva!=EPantallaMenu::Personajes) { VistaPersonaje=INDEX_NONE; AvisoPersonaje.Reset(); }
	Pantalla = Nueva;
	Primero.Reset();
	TWeakObjectPtr<UInterfazJE> I = Interfaz;
	TSharedPtr<SWidget> Contenido;
	switch (Nueva)
	{
	case EPantallaMenu::Personajes: Contenido=CrearPersonajes(); break;
	case EPantallaMenu::Pruebas: Contenido=CrearPausa(); break; // vive en su propio panel (UInterfazJE::AbrirLab)
	case EPantallaMenu::Red: Contenido=CrearRed(); break;
	case EPantallaMenu::Dificultad: Contenido=CrearDificultad(); break;
	case EPantallaMenu::Principal: Contenido = CrearPrincipal(); break;
	case EPantallaMenu::Pausa:     Contenido = CrearPausa(); break;
	case EPantallaMenu::Opciones:  Contenido = CrearOpciones(); break;
	case EPantallaMenu::Controles: Contenido = CrearControles(); break;
	case EPantallaMenu::Catalogo: Contenido=CrearCatalogo(); break;
	case EPantallaMenu::Arsenal: Contenido = CrearArsenal(); break;
	case EPantallaMenu::Objetos:   Contenido = CrearObjetos(); break;
	case EPantallaMenu::Estadisticas: Contenido = CrearEstadisticas(); break;
	case EPantallaMenu::Cierre: Contenido = CrearCierre(); break;
	case EPantallaMenu::ConfirmarReinicio:
		Contenido = CrearConfirmar(TEXT("¿Reiniciar?"), TEXT("Se reinicia la partida. Las piezas del arsenal se conservan."), TEXT("Sí, reiniciar"),
			[I]() { if (I.IsValid()) { I->PedirReiniciar(); } });
		break;
	case EPantallaMenu::ConfirmarMenu:
		Contenido = CrearConfirmar(TEXT("¿Volver al menú principal?"), TEXT("Se abandona la expedición actual. El arsenal se conserva."),
			TEXT("Sí, ir al menú"), [I]() { if (I.IsValid()) { I->PedirMenuPrincipal(); } });
		break;
	case EPantallaMenu::ConfirmarSalir:
		Contenido = CrearConfirmar(TEXT("¿Salir del juego?"), TEXT("El arsenal se conserva. Se perderá el progreso de la expedición actual."), TEXT("Sí, salir"),
			[I]() { if (I.IsValid()) { I->PedirSalir(); } });
		break;
	}
	if (EnPestana())
	{
		Contenido = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 36.f, 0.f, 0.f))[ CrearPestanas() ]
			+ SVerticalBox::Slot().FillHeight(1.f)[ Contenido.ToSharedRef() ];
	}
	Lugar->SetContent(Contenido.ToSharedRef());
	EnfocarPrimero();
}

bool SMenuJuego::EnPestana() const
{
	return !bPrincipal && Algo::AnyOf(PestanasPausa, [this](const FPestanaPausa& P) { return P.Pantalla == Pantalla; });
}

void SMenuJuego::CambiarPestana(int32 Paso)
{
	const int32 N = UE_ARRAY_COUNT(PestanasPausa);
	for (int32 i = 0; i < N; ++i)
	{
		if (PestanasPausa[i].Pantalla == Pantalla)
		{
			if (Interfaz.IsValid())
			{
				Interfaz->Sonar(TEXT("S_Nave_Mover"));
			}
			Mostrar(PestanasPausa[(i + Paso + N) % N].Pantalla);
			return;
		}
	}
}

TSharedRef<SWidget> SMenuJuego::CrearPestanas()
{
	TSharedRef<SHorizontalBox> Fila = SNew(SHorizontalBox);
	auto Pista = [&Fila](const TCHAR* T)
	{
		Fila->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(14.f, 0.f))
		[
			SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Suave, 0.25f)).Padding(FMargin(8.f, 2.f))
			[
				EstiloUI::Texto(T, 12, EstiloUI::Claro)
			]
		];
	};
	Pista(TEXT("Q / LB"));
	for (const FPestanaPausa& P : PestanasPausa)
	{
		const bool bActual = P.Pantalla == Pantalla;
		const EPantallaMenu Destino = P.Pantalla;
		TSharedRef<SButton> B = SNew(SButton)
			.ButtonStyle(&EstiloLimpio)
			.IsFocusable(false)
			.OnClicked_Lambda([this, Destino]()
			{
				if (Destino != Pantalla)
				{
					Mostrar(Destino);
				}
				return FReply::Handled();
			});
		TWeakPtr<SButton> BW = B;
		B->SetContent(
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(9.f, 6.f))
			[
				SNew(STextBlock)
				.Text(Destino==EPantallaMenu::Catalogo && IdiomaJE::Ingles() ? FText::FromString(TEXT("CATALOG")) : IdiomaJE::Texto(P.Nombre))
				.Font(EstiloUI::Letra(17))
				.ColorAndOpacity_Lambda([BW, bActual]()
				{
					const TSharedPtr<SButton> Este = BW.Pin();
					return FSlateColor(bActual ? FLinearColor::White : (Este.IsValid() && Este->IsHovered() ? EstiloUI::Cian : EstiloUI::Suave));
				})
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox).HeightOverride(3.f)
				[
					SNew(SBorder).BorderImage(EstiloUI::Blanco()).BorderBackgroundColor(EstiloUI::Alfa(bActual ? EstiloUI::Ambar : EstiloUI::Suave, bActual ? 1.f : 0.25f))
				]
			]);
		Fila->AddSlot().AutoWidth()[ B ];
	}
	Pista(TEXT("E / RB"));
	return Fila;
}

FReply SMenuJuego::CapturarControl(FKey Nueva)
{
	if (Nueva==EKeys::Escape || Nueva==EKeys::Gamepad_Special_Right || !MovimientoControl.IsValid())
	{
		Editando=INDEX_NONE;
		MensajeControl=TEXT("Cambio cancelado");
	}
	else
	{
		int32 Otra=INDEX_NONE;
		MensajeControl=MovimientoControl->Reasignar(Editando,Nueva,&Otra);
		if (MensajeControl.IsEmpty())
		{
			Editando=INDEX_NONE;
			MensajeControl=Otra==INDEX_NONE ? FString(TEXT("Control guardado"))
				: JE_FORMATO("Control guardado · la otra acción quedó con %s", "Binding saved · other action moved to %s",*NombreTeclaJE(MovimientoControl->Tecla(Otra)));
		}
	}
	return FReply::Handled();
}

FReply SMenuJuego::OnPreviewMouseButtonDown(const FGeometry&,const FPointerEvent& Evento)
{
	return Editando==INDEX_NONE ? FReply::Unhandled() : CapturarControl(Evento.GetEffectingButton());
}

FReply SMenuJuego::OnMouseButtonDown(const FGeometry&, const FPointerEvent&)
{
	// Con el panel de pruebas, un clic fuera no quita el raton: para jugar esta F7.
	return FReply::Handled();
}

FReply SMenuJuego::OnPreviewKeyDown(const FGeometry& Geometria, const FKeyEvent& Tecla)
{
	const FKey K = Tecla.GetKey();
	MandoJE::AnotarMenu(K);
	if (Editando!=INDEX_NONE) return Tecla.IsRepeat() ? FReply::Handled() : CapturarControl(K);
	#if JE_PANEL_PRUEBAS
	if (bLab)
	{
		if (K!=EKeys::F7 && K!=EKeys::Escape) return FReply::Unhandled();
		if (!Tecla.IsRepeat() && Interfaz.IsValid())
		{
			if (K==EKeys::F7) Interfaz->CursorLab(false);
			else Interfaz->PedirCerrarLab();
		}
		return FReply::Handled();
	}
	if (!bPrincipal && K==EKeys::F7 && Pantalla==EPantallaMenu::Pausa)
	{
		if (!Tecla.IsRepeat() && Interfaz.IsValid()) Interfaz->PedirLab();
		return FReply::Handled();
	}
#endif
	const bool bTab = K == EKeys::Tab || K == EKeys::Gamepad_Special_Left;
	const int32 Paso = K == EKeys::Q || K == EKeys::Gamepad_LeftShoulder ? -1 : (K == EKeys::E || K == EKeys::Gamepad_RightShoulder ? 1 : 0);
	if (!EnPestana() || (!bTab && Paso == 0))
	{
		return FReply::Unhandled();
	}
	if (!Tecla.IsRepeat())
	{
		if (bTab)
		{
			Mostrar(Pantalla == EPantallaMenu::Objetos ? EPantallaMenu::Pausa : EPantallaMenu::Objetos);
		}
		else
		{
			CambiarPestana(Paso);
		}
	}
	return FReply::Handled();
}

void SMenuJuego::EnfocarPrimero()
{
	// En el siguiente cuadro: ahora el boton todavia no esta puesto en la ventana.
	RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateLambda([this](double, float)
	{
		FSlateApplication::Get().SetKeyboardFocus(Primero.IsValid() ? Primero : TSharedPtr<SWidget>(AsShared()), EFocusCause::SetDirectly);
		return EActiveTimerReturnType::Stop;
	}));
}

void SMenuJuego::Volver()
{
	const EPantallaMenu Raiz = bPrincipal ? EPantallaMenu::Principal : EPantallaMenu::Pausa;
	if (Pantalla == EPantallaMenu::Cierre)
	{
		if (Interfaz.IsValid()) Interfaz->PedirReanudar();
	}
	else if (Pantalla != Raiz)
	{
		Mostrar(Raiz);
	}
	else if (!bPrincipal && Interfaz.IsValid())
	{
		Interfaz->PedirReanudar();
	}
}

FReply SMenuJuego::OnKeyDown(const FGeometry& Geometria, const FKeyEvent& Tecla)
{
	const FKey K = Tecla.GetKey();
	if (bLab) return FReply::Unhandled(); // que llegue al juego
	if (K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right)
	{
		if (!Tecla.IsRepeat())
		{
			if (Interfaz.IsValid()) Interfaz->Sonar(TEXT("Volver"));
			Volver();
		}
		return FReply::Handled();
	}
	if (!bPrincipal && !Tecla.IsRepeat() && (K == EKeys::P || K == EKeys::Gamepad_Special_Right) && Interfaz.IsValid())
	{
		Interfaz->PedirReanudar();
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

TSharedRef<SWidget> SMenuJuego::Boton(const FString& Texto, TFunction<void()> Accion, bool bEsPrimero)
{
	TWeakObjectPtr<UInterfazJE> I = Interfaz;
	TSharedRef<SButton> B = SNew(SButton)
		.ButtonStyle(&EstiloLimpio)
		.OnClicked_Lambda([I, Accion, Texto]()
		{
			if (I.IsValid())
			{
				I->Sonar(Texto==TEXT("Volver") || Texto==TEXT("Cancelar") ? TEXT("Volver") : TEXT("Confirmar"));
			}
			Accion();
			return FReply::Handled();
		});
	TWeakPtr<SButton> BW = B;
	// Raton y teclado comparten lo elegido: pasar por encima enfoca el boton, y solo se marca el enfocado.
	B->SetOnHovered(FSimpleDelegate::CreateLambda([BW]()
	{
		if (const TSharedPtr<SButton> P = BW.Pin())
		{
			FSlateApplication::Get().SetKeyboardFocus(P, EFocusCause::Mouse);
		}
	}));
	auto Elegido = [BW]()
	{
		const TSharedPtr<SButton> P = BW.Pin();
		return P.IsValid() && P->HasKeyboardFocus();
	};
	B->SetContent(
		SNew(SBox).WidthOverride(395.f).Padding(FMargin(0.f,4.f))
		.RenderTransform_Lambda([Elegido,BW]()->TOptional<FSlateRenderTransform>
		{
			const auto Boton=BW.Pin();
			return FSlateRenderTransform(FVector2f(Elegido() ? 10.f : 0.f,Boton.IsValid() && Boton->IsPressed() ? 3.f : 0.f));
		})
		[
			SNew(SBorder).BorderImage(EstiloUI::RedondoChico())
			.BorderBackgroundColor_Lambda([Elegido](){ return Elegido() ? EstiloUI::Ambar : FLinearColor(0.022f,0.046f,0.07f,0.84f); })
			.Padding(FMargin(0.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[
					SNew(SBox).WidthOverride(5.f)[ SNew(SBorder).BorderImage(EstiloUI::Blanco()).BorderBackgroundColor_Lambda([Elegido](){
						return Elegido()? EstiloUI::Claro : EstiloUI::Alfa(EstiloUI::Cian,0.52f); }) ]]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(FMargin(24.f,13.f))[
					SNew(STextBlock).Text(IdiomaJE::Texto(Texto)).Font(EstiloUI::Titular(17,125))
					.ColorAndOpacity_Lambda([Elegido](){ return FSlateColor(Elegido()? EstiloUI::Oscuro : EstiloUI::Claro); }) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(18.f,0.f))[
					SNew(STextBlock).Text(IdiomaJE::Texto(TEXT("›"))).Font(EstiloUI::Letra(26))
					.ColorAndOpacity_Lambda([Elegido](){ return FSlateColor(Elegido()? EstiloUI::Oscuro : FLinearColor::Transparent); }) ]
			]
		]);
	if (bEsPrimero)
	{
		Primero = B;
	}
	return B;
}

// =====================================================================
// Pantallas
// =====================================================================

#include "SocketSubsystem.h"
#include "IPAddress.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Widgets/Input/SEditableTextBox.h"

namespace SalaJE
{
	bool Privada(const FString& Ip)
	{
		TArray<FString> Partes;
		if(Ip.ParseIntoArray(Partes,TEXT("."),false)!=4) return false;
		for(const auto& P:Partes)
			if(P.IsEmpty() || P.Len()>3 || (P.Len()>1 && P[0]=='0') ||
				!P.Equals(FString::FromInt(FCString::Atoi(*P))) || FCString::Atoi(*P)<0 || FCString::Atoi(*P)>255) return false;
		const int A=FCString::Atoi(*Partes[0]), B=FCString::Atoi(*Partes[1]);
		return A==10 || A==127 || (A==172 && B>=16 && B<=31) || (A==192 && B==168) || (A==100 && B>=64 && B<=127);
	}

	bool Invitacion(const FString& Codigo,FString& Ip,FString& Token)
	{
		if(!Codigo.Split(TEXT("/"),&Ip,&Token) || !Privada(Ip) || Token.Len()!=24) return false;
		for(TCHAR X:Token) if(!FChar::IsHexDigit(X)) return false;
		return true;
	}
}

TSharedRef<SWidget> SMenuJuego::CrearRed()
{
	const bool EN=IdiomaJE::Ingles();
	TArray<TSharedPtr<FInternetAddr>> Adaptadores;
	if(auto* S=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)) S->GetLocalAdapterAddresses(Adaptadores);
	TArray<FString> Redes;
	for(auto& A:Adaptadores)
	{
		const FString Ip=A->ToString(false);
		if(SalaJE::Privada(Ip) && !Ip.StartsWith(TEXT("127."))) Redes.AddUnique(Ip);
	}
	Redes.Sort();
	if(!Redes.IsValidIndex(IndiceRed)) IndiceRed=0;
	auto Col=SNew(SVerticalBox);
	auto Fila=[Col](TSharedRef<SWidget> W){Col->AddSlot().AutoHeight().Padding(0,5)[W];};
	Fila(EstiloUI::Texto(EN?TEXT("MULTIPLAYER"):TEXT("MULTIJUGADOR"),29,EstiloUI::Claro));
	#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("MenuRedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-SalaLocalQA="))) PorEpic=false;
#endif
	// Ambos destinos permanecen visibles. El estado seleccionado no depende del foco.
	auto Opciones=[this,&Fila](int Tipo,int32 Elegida,std::initializer_list<const TCHAR*> Textos)
	{
		auto Opcion=[this,Tipo,Elegida](int32 L,const TCHAR* Texto)
		{
			const bool Activa=L==Elegida;
			auto Btn=SNew(SButton).ButtonStyle(&EstiloLimpio)
				.OnClicked_Lambda([this,Tipo,L]()
				{
					if(Tipo==2) ClaseManual=true;
					const int32 Antes=Tipo==0?!PorEpic:Tipo==1?!Anfitrion:ClaseRed;
					if(Antes!=L)
					{
						if(Tipo==0) PorEpic=!L;
						else if(Tipo==1) Anfitrion=!L;
						else ClaseRed=L;
						if(Tipo==0) CodigoRed.Reset();
						if(Tipo==1 && !ClaseManual) ClaseRed=Anfitrion?0:1;
						Mostrar(EPantallaMenu::Red);
					}
					return FReply::Handled();
				});
			TWeakPtr<SButton> Ref=Btn;
			Btn->SetContent(SNew(SBorder).BorderImage(EstiloUI::RedondoChico())
				.BorderBackgroundColor_Lambda([Activa,Ref](){
					auto W=Ref.Pin();
					if(W && (W->IsHovered() || W->HasKeyboardFocus())) return Activa?EstiloUI::Cian:FLinearColor(.08f,.15f,.22f,1);
					return Activa?EstiloUI::Ambar:FLinearColor(.022f,.046f,.07f,1);
				}).HAlign(HAlign_Center).Padding(FMargin(4,14))
				[EstiloUI::Texto(Texto,17,Activa?EstiloUI::Oscuro:EstiloUI::Claro)]);
			#if !UE_BUILD_SHIPPING
			if(Tipo==1 && !Activa && FParse::Param(FCommandLine::Get(),TEXT("MenuRedQA"))) Primero=Btn;
#endif
			return Btn;
		};
		auto Tira=SNew(SHorizontalBox);
		int32 N=0;
		for(const TCHAR* Texto:Textos)
		{
			Tira->AddSlot().FillWidth(1).Padding(N?4.f:0.f,0,N+1<int32(Textos.size())?4.f:0.f,0)[Opcion(N,Texto)];
			++N;
		}
		Fila(Tira);
	};
	Opciones(0,!PorEpic,{TEXT("Internet / Epic"),TEXT("LAN / VPN")});
	Fila(EstiloUI::Texto(PorEpic?(EN?TEXT("2 players   /   Epic account"):TEXT("2 jugadores   /   Cuenta de Epic")):
		(EN?TEXT("2 players   /   Shared network"):TEXT("2 jugadores   /   Red compartida")),15,EstiloUI::Cian));
	auto Campo=[&](FString Valor,const TCHAR* Pista,bool EsNombre)
	{
		Fila(SNew(SEditableTextBox).Font(EstiloUI::Letra(16)).Padding(12)
			.Text(FText::FromString(Valor)).HintText(FText::FromString(Pista))
			.OnTextChanged_Lambda([this,EsNombre](const FText& T){(EsNombre?AliasRed:CodigoRed)=T.ToString();}));
	};
	Campo(AliasRed,EN?TEXT("Player name (optional)"):TEXT("Nombre del jugador (opcional)"),true);
	Opciones(1,!Anfitrion,{EN?TEXT("Host"):TEXT("Anfitrión"),EN?TEXT("Guest"):TEXT("Invitado")});
	Opciones(2,ClaseRed,{TEXT("Filo"),TEXT("Archer"),TEXT("Vado"),TEXT("Brasa"),TEXT("Giro")});
	FString Dir=Redes.IsEmpty()?FString():Redes[IndiceRed];
#if !UE_BUILD_SHIPPING
	FString Prueba;
	if(FParse::Param(FCommandLine::Get(),TEXT("MenuRedQA")) && FParse::Param(FCommandLine::Get(),TEXT("PruebaInterfaz")) &&
		FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		FString Llave;
		FParse::Value(FCommandLine::Get(),TEXT("SalaLocalQA="),Llave);
		FString Local;
		if(SalaJE::Invitacion(TEXT("127.0.0.1/")+Llave,Local,Prueba))
		{
			Dir=Local;
			SlotRed=0;
			CodigoRed=Local+TEXT("/")+Llave;
		}
		else Prueba.Reset();
	}
#else
	const FString Prueba;
#endif
	if(Anfitrion)
	{
		if(!PorEpic) Fila(Boton(Dir.IsEmpty()?(EN?TEXT("Refresh networks"):TEXT("Buscar redes")):FString(EN?TEXT("Network   "):TEXT("Red   "))+Dir,
			[this](){++IndiceRed;Mostrar(EPantallaMenu::Red);}));
		Fila(Boton(SlotRed?FString(EN?TEXT("Crew save   "):TEXT("Guardar en equipo   "))+FString::FromInt(SlotRed):FString(EN?TEXT("No save"):TEXT("Sin guardar")),
			[this](){SlotRed=(SlotRed+1)%4;Mostrar(EPantallaMenu::Red);}));
		// Vale para los dos jugadores.
		Fila(Boton(FString(EN?TEXT("Difficulty   "):TEXT("Dificultad   "))+DificultadJE::Nombre(DificultadJE::Elegida()),
			[this](){DificultadJE::Elegir((DificultadJE::Elegida()+1)%DificultadJE::Total());Mostrar(EPantallaMenu::Red);}));
	}
	else Campo(CodigoRed,EN?TEXT("Paste invitation here"):TEXT("Pega la invitación aquí"),false);
	auto Aviso=SNew(STextBlock).Font(EstiloUI::Letra(14)).ColorAndOpacity(EstiloUI::Ambar).AutoWrapText(true)
		.Text(FText::FromString(Anfitrion?(EN?TEXT("Hosting copies a private invite to your clipboard."):TEXT("Al alojar se copia la invitación privada al portapapeles.")):TEXT("")));
	if(PorEpic && InternetVeta::Esperando())
		Aviso->SetText(TAttribute<FText>::CreateLambda([EN](){
			return FText::FromString(InternetVeta::Esperando()?InternetVeta::Indicacion(EN):
				(EN?TEXT("Confirm your selection below to continue."):TEXT("Confirma tu selección abajo para continuar.")));
		}));
	auto Acciones=SNew(SVerticalBox);
	auto Conectar=[this,Dir,Aviso,EN,Prueba,Panel=TWeakPtr<SVerticalBox>(Col),Pie=TWeakPtr<SVerticalBox>(Acciones)]()
		{
			auto Error=[Aviso](const TCHAR* T){Aviso->SetText(FText::FromString(T));};
			FString Nombre=AliasRed.TrimStartAndEnd();
			const FString Clase=AExploradorVeta::NombreClase(ClaseRed);
			if(Nombre.IsEmpty()) Nombre=Clase;
			for(TCHAR L:Nombre)
				if(Nombre.Len()>16 || !FString(TEXT("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_ÁÉÍÓÚÜÑáéíóúüñ-")).Contains(FString::Chr(L),ESearchCase::CaseSensitive))
					return Error(EN?TEXT("Use 1–16 letters, digits, - or _."):TEXT("Usa de 1 a 16 letras, números, - o _."));
			if(PorEpic)
			{
				auto* PC=Interfaz.IsValid()?Interfaz->GetWorld()->GetFirstPlayerController():nullptr;
				InternetVeta::Conectar(PC,Aviso,EN,Anfitrion,Nombre,CodigoRed,SlotRed,Clase);
				if(InternetVeta::Esperando())
				{
					auto Libre=TAttribute<bool>::CreateLambda([](){return !InternetVeta::Esperando();});
					if(auto P=Panel.Pin()) P->SetEnabled(Libre);
					if(auto P=Pie.Pin()) P->SetEnabled(Libre);
				}
				return;
			}
			FString Ip,Clave,Args;
			if(Anfitrion)
			{
				if(Dir.IsEmpty()) return Error(EN?TEXT("Connect to a private network first."):TEXT("Conecta una red privada primero."));
				Clave=!Prueba.IsEmpty()?Prueba:FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(24).ToLower();
				Args=FString::Printf(TEXT("/Game/ThirdPerson/Lvl_ThirdPerson?listen?game=/Script/JeanErick.PartidaVeta?Piloto=%s?ClaseVeta=%s?Dificultad=%d -port=7777 -MULTIHOME=%s -ClaveVeta=%s -RanuraVeta=%d"),*Nombre,*Clase,DificultadJE::Elegida(),*Dir,*Clave,SlotRed);
			}
			else
			{
				if(!SalaJE::Invitacion(CodigoRed.TrimStartAndEnd(),Ip,Clave))
					return Error(EN?TEXT("Paste the full private invitation."):TEXT("Pega la invitación privada completa."));
				Args=Ip+TEXT(":7777?Clave=")+Clave+TEXT("?Piloto=")+Nombre+TEXT("?ClaseVeta=")+Clase;
			}
#if WITH_EDITOR
			Args=TEXT("\"")+FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath())+TEXT("\" ")+Args+TEXT(" -game");
#endif
			Args+=TEXT(" -RedVeta -SinMenu -dx11 -windowed -ResX=1600 -ResY=900 -NoSplash");
			#if !UE_BUILD_SHIPPING
			if(!Prueba.IsEmpty())
			{
				Args+=Anfitrion?TEXT(" -ModelContextProtocolPort=18968"):TEXT(" -ModelContextProtocolPort=18969");
				Args.ReplaceInline(TEXT("-port=7777"),TEXT("-port=17846"));
				Args.ReplaceInline(TEXT(":7777?"),TEXT(":17846?"));
				const FString Base=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir())/TEXT("Simulada");
				Args+=TEXT(" -RedQA -VisorRedQA -Pacifico -RenderOffscreen -unattended -NoSound -nop4 -UserDir=\"")+Base+TEXT("/\" -abslog=\"")+Base+TEXT(".log\"");
			}
#endif
			auto H=FPlatformProcess::CreateProc(FPlatformProcess::ExecutablePath(),*Args,true,false,false,nullptr,0,nullptr,nullptr);
			if(!H.IsValid()) return Error(EN?TEXT("Could not start the game."):TEXT("No se pudo iniciar la partida."));
			FPlatformProcess::CloseProc(H);
			if(Anfitrion && Prueba.IsEmpty()) FPlatformApplicationMisc::ClipboardCopy(*(Dir+TEXT("/")+Clave));
			if(Interfaz.IsValid()) Interfaz->PedirSalir();
		};
	const FString Accion=Anfitrion?(EN?TEXT("Create game"):TEXT("Crear partida")):(EN?TEXT("Join game"):TEXT("Unirse a partida"));
	Acciones->AddSlot().AutoHeight()[Boton(Accion,Conectar,!Primero.IsValid())];
#if !UE_BUILD_SHIPPING
	if(PorEpic && Anfitrion && FParse::Param(FCommandLine::Get(),TEXT("SesionEpicQA")) &&
		FParse::Param(FCommandLine::Get(),TEXT("MenuRedQA")) && FParse::Param(FCommandLine::Get(),TEXT("PruebaInterfaz")) &&
		FString(FCommandLine::Get()).Contains(TEXT("-UserDir="))) Conectar();
	if(PorEpic && FParse::Param(FCommandLine::Get(),TEXT("EsperaEpicQA")) && FParse::Param(FCommandLine::Get(),TEXT("MenuRedQA")))
		Aviso->SetText(FText::FromString(InternetVeta::Indicacion(EN)));
	if(PorEpic && Anfitrion && FParse::Param(FCommandLine::Get(),TEXT("SinEpicQA")) && FParse::Param(FCommandLine::Get(),TEXT("MenuRedQA")))
	{
		UE_LOG(LogTemp,Display,TEXT("EOS_INVITACION_QA ok=%d"),InternetVeta::Probar());
		Conectar();
	}
	if(!Prueba.IsEmpty() && Anfitrion!=FParse::Param(FCommandLine::Get(),TEXT("InvitadoQA"))) Conectar();
#endif
	auto PanelRed=SNew(SVerticalBox)
		+SVerticalBox::Slot().AutoHeight()[Col]
		+SVerticalBox::Slot().AutoHeight().Padding(0,5)[Aviso]
		+SVerticalBox::Slot().AutoHeight().Padding(0,5)[Acciones]
		+SVerticalBox::Slot().AutoHeight().Padding(0,5)[Boton(TEXT("Volver"),[this](){Volver();})];
	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).BorderBackgroundColor(FLinearColor(.009f,.022f,.045f,.98f)).Padding(32)[SNew(SBox).WidthOverride(460)[PanelRed]]];
}

TSharedRef<SWidget> SMenuJuego::CrearDificultad()
{
	// Empieza marcada la ultima usada: Enter dos veces juega igual que antes.
	const bool EN=IdiomaJE::Ingles();
	TWeakObjectPtr<UInterfazJE> I=Interfaz;
	auto Lista=SNew(SVerticalBox);
	for(int32 N=0;N<DificultadJE::Total();++N)
	{
		const FDificultadJE& F=DificultadJE::Fila(N);
		Lista->AddSlot().AutoHeight().Padding(0,6)
		[
			SNew(SHorizontalBox)
			+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Boton(DificultadJE::Nombre(N),[I,N](){ if(I.IsValid()){ DificultadJE::Elegir(N); I->PedirJugar(); } },N==DificultadJE::Elegida())]
			+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Fill).Padding(26,10,18,10)[SNew(SBox).WidthOverride(4)[SNew(SBorder).BorderImage(EstiloUI::Blanco()).BorderBackgroundColor(F.Color)]]
			+SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Font(EstiloUI::Letra(15,false)).ColorAndOpacity(EstiloUI::Claro).AutoWrapText(true).Text(FText::FromString(EN?F.DetalleEN:F.DetalleES))]
		];
	}
	return CrearPanel(EN?TEXT("DIFFICULTY"):TEXT("DIFICULTAD"),900.f,Lista);
}

TSharedRef<SWidget> SMenuJuego::CrearPrincipal()
{
	TWeakObjectPtr<UInterfazJE> I = Interfaz;
	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(FMargin(110.f, 0.f, 0.f, 0.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(46).HeightOverride(3)[SNew(SBorder).BorderImage(EstiloUI::Blanco()).BorderBackgroundColor(EstiloUI::Cian)]]
				+ SHorizontalBox::Slot().AutoWidth().Padding(14,0)[SNew(STextBlock).Font(EstiloUI::Titular(13,280)).ColorAndOpacity(EstiloUI::Cian).Text(IdiomaJE::Texto(TEXT("REPARTO ESPACIAL")))]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0,12,0,0)[
				// El nombre del juego es el mismo en los dos idiomas.
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(EstiloUI::Titular(76,-35)).ColorAndOpacity(EstiloUI::Claro).Text(INVTEXT("SUSPICIOUS"))]
				+ SVerticalBox::Slot().AutoHeight().Padding(0,-22,0,0)[SNew(STextBlock).Font(EstiloUI::Titular(76,-35)).ColorAndOpacity(EstiloUI::Ambar).Text(INVTEXT("GOODS"))]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(4.f, 2.f, 0.f, 46.f))
			[
				SNew(STextBlock).Font(EstiloUI::Titular(18,120)).ColorAndOpacity(EstiloUI::Ambar).Text(IdiomaJE::Texto(TEXT("Captura. Vende. Sobrevive.")))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(TEXT("Jugar"), [this]() { Mostrar(EPantallaMenu::Dificultad); }, true) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(IdiomaJE::Ingles()?TEXT("Multiplayer"):TEXT("Multijugador"), [this]() { Mostrar(EPantallaMenu::Red); }) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(TEXT("Personajes"), [this]() { Mostrar(EPantallaMenu::Personajes); }) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(TEXT("Opciones"), [this]() { Mostrar(EPantallaMenu::Opciones); }) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(TEXT("Controles"), [this]() { Mostrar(EPantallaMenu::Controles); }) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(TEXT("Salir"), [I]() { if (I.IsValid()) { I->PedirSalir(); } }) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(FMargin(114.f, 0.f, 0.f, 36.f))
		[
			SNew(STextBlock).Font(EstiloUI::Letra(12,false)).ColorAndOpacity(EstiloUI::Suave)
			.Text_Lambda([](){return FText::FromString(MandoJE::AyudaMenu(TEXT("↑  ↓    Navegar         Enter    Seleccionar         Esc    Volver")));})
		];
}

#if JE_PANEL_PRUEBAS
namespace
{
	/** Numero del panel: rueda para subir y bajar, arrastrar, o clic para escribir. */
	class SNumeroLab : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SNumeroLab) : _Estilo(nullptr), _Min(0), _Max(1), _Paso(1) {}
			SLATE_ARGUMENT(const FSpinBoxStyle*, Estilo)
			SLATE_ARGUMENT(TFunction<float()>, Valor)
			SLATE_ARGUMENT(TFunction<void(float)>, Aplicar)
			SLATE_ARGUMENT(float, Min)
			SLATE_ARGUMENT(float, Max)
			SLATE_ARGUMENT(float, Paso)
		SLATE_END_ARGS()

		TSharedPtr<SSpinBox<float>> Caja;

		void Construct(const FArguments& A)
		{
			Valor = A._Valor; Aplicar = A._Aplicar; Paso = A._Paso; Min = A._Min; Max = A._Max;
			ChildSlot
			[
				SAssignNew(Caja, SSpinBox<float>).Style(A._Estilo).Font(EstiloUI::Letra(15)).MinValue(Min).MaxValue(Max)
				.MinFractionalDigits(0).MaxFractionalDigits(Paso >= 1 ? 0 : Paso >= .05f ? 2 : 3).Delta(Paso).EnableWheel(false)
				.Value_Lambda([this]() { return Valor(); })
				.OnValueChanged_Lambda([this](float V) { Aplicar(V); })
				.OnValueCommitted_Lambda([this](float V, ETextCommit::Type Como)
				{
					// Salir del campo sin tocar nada no debe redondear el valor.
					if (Como != ETextCommit::OnCleared && !FMath::IsNearlyEqual(V, Valor(), Paso >= 1 ? .5f : .0006f)) Aplicar(V);
				})
			];
		}

		virtual FReply OnMouseWheel(const FGeometry&, const FPointerEvent& E) override
		{
			// Lo que se estaba escribiendo se confirma antes de sumar.
			if (HasFocusedDescendants()) FSlateApplication::Get().SetKeyboardFocus(FSlateApplication::Get().GetUser(0) ? GetParentWidget() : nullptr, EFocusCause::SetDirectly);
			float Salto = Paso * (E.IsShiftDown() ? 10.f : E.IsControlDown() ? .1f : 1.f);
			if (Paso >= 1) Salto = FMath::Max(1.f, Salto);
			Aplicar(FMath::Clamp(Valor() + (E.GetWheelDelta() > 0 ? Salto : -Salto), Min, Max));
			return FReply::Handled();
		}

	private:
		TFunction<float()> Valor;
		TFunction<void(float)> Aplicar;
		float Paso = 1, Min = 0, Max = 1;
	};
}

TSharedRef<SWidget> SMenuJuego::CrearPruebas()
{
	using namespace EstiloUI;
	using L=UInterfazJE::ELab;
	using A=UInterfazJE::EPrueba;
	const auto I=Interfaz;
	const bool EN=IdiomaJE::Ingles();
	const bool Solo=I.IsValid() && I->GetWorld()->GetNetMode()==NM_Standalone;
	const L Pag=static_cast<L>(I->PaginaLab);
	const FLinearColor Fondo(.008f,.016f,.029f,.975f), Panel(.016f,.032f,.052f), Fila(.029f,.055f,.082f,.96f),
		Seleccion(.027f,.16f,.172f), Luz(.055f,.103f,.146f), Hueco(.006f,.012f,.022f);
	EstiloNumeroLab=FSpinBoxStyle()
		.SetBackgroundBrush(FSlateRoundedBoxBrush(Hueco,4.f)).SetHoveredBackgroundBrush(FSlateRoundedBoxBrush(Luz,4.f))
		.SetActiveBackgroundBrush(FSlateRoundedBoxBrush(Hueco,4.f))
		.SetInactiveFillBrush(FSlateRoundedBoxBrush(Seleccion,4.f)).SetHoveredFillBrush(FSlateRoundedBoxBrush(Seleccion,4.f))
		.SetActiveFillBrush(FSlateRoundedBoxBrush(Seleccion,4.f)).SetArrowsImage(FSlateNoResource())
		.SetForegroundColor(Claro).SetTextPadding(FMargin(9,2));
	auto T=[EN](const TCHAR* ES,const TCHAR* US){return FString(EN?US:ES);};
	auto Lista=SNew(SVerticalBox);
	TSharedRef<SVerticalBox> Donde=Lista;
	const TCHAR* ES[]={TEXT("Resumen"),TEXT("Equipo"),TEXT("Reliquias"),TEXT("Llaves"),TEXT("Atributos"),TEXT("Enemigos"),TEXT("Vuelo y mapa"),TEXT("Control")};
	const TCHAR* US[]={TEXT("Overview"),TEXT("Gear"),TEXT("Relics"),TEXT("Keys"),TEXT("Stats"),TEXT("Enemies"),TEXT("Flight & map"),TEXT("Control")};

	// Los botones no toman el foco: WASD sigue moviendo al personaje con el panel abierto.
	auto Bot=[&](TAttribute<FText> Nombre,TFunction<void()> Fn,TFunction<bool()> Activo=nullptr,int32 Letras=13,FMargin Aire=FMargin(12,7))
	{
		auto B=SNew(SButton).ButtonStyle(&EstiloLimpio).ContentPadding(0).IsFocusable(false).HAlign(HAlign_Fill)
			.OnClicked_Lambda([I,Fn](){if(I.IsValid()){I->Sonar(TEXT("Confirmar"));Fn();}return FReply::Handled();});
		TWeakPtr<SButton> W=B;
		B->SetContent(SNew(SBorder).BorderImage(RedondoChico()).Padding(Aire).HAlign(HAlign_Center)
			.BorderBackgroundColor_Lambda([=](){
				auto P=W.Pin();
				if(Activo && Activo()) return Seleccion;
				return P && P->IsEnabled() && P->IsHovered()?Luz:Fila;
			})[SNew(STextBlock).Font(Letra(Letras)).Text(Nombre).ColorAndOpacity_Lambda([=](){
				auto P=W.Pin();
				return FSlateColor(P && !P->IsEnabled()?Alfa(Suave,.4f):Activo && Activo()?Cian:Claro);})]);
		return B;
	};
	auto BotT=[&](FString Nombre,TFunction<void()> Fn,TFunction<bool()> Activo=nullptr){return Bot(FText::FromString(Nombre),Fn,Activo);};
	auto Seccion=[&](FString Titulo){
		Donde=Lista;
		Lista->AddSlot().AutoHeight().Padding(2,12,0,6)[SNew(STextBlock).Font(Titular(11,125)).ColorAndOpacity(Suave).Text(FText::FromString(Titulo.ToUpper()))];
	};
	auto Nota=[&](FString Aviso){
		Donde->AddSlot().AutoHeight().Padding(2,2,0,8)[SNew(STextBlock).Font(Letra(12,false)).ColorAndOpacity(Suave).AutoWrapText(true).Text(FText::FromString(Aviso))];
	};
	auto Par=[&](FString A1,TFunction<void()> F1,FString A2,TFunction<void()> F2){
		Donde->AddSlot().AutoHeight().Padding(0,2)[SNew(SHorizontalBox)
			+SHorizontalBox::Slot().FillWidth(1).Padding(0,0,3,0)[BotT(A1,F1)]
			+SHorizontalBox::Slot().FillWidth(1).Padding(3,0,0,0)[BotT(A2,F2)]];
	};
	auto Act=[I,Pag](int32 Id){return [I,Pag,Id](){I->ProbarCatalogo(Pag,Id);};};
	auto Bas=[I](A Id){return [I,Id](){I->Probar(Id);};};
	auto Interruptor=[&](FString Nombre,TFunction<void()> Fn,TFunction<bool()> Estado){
		auto B=BotT(Nombre,Fn);
		B->SetContent(SNew(SBorder).BorderImage(RedondoChico()).Padding(FMargin(12,6))
			.BorderBackgroundColor_Lambda([W=TWeakPtr<SButton>(B),Fila,Luz](){auto P=W.Pin();return P && P->IsHovered()?Luz:Fila;})
			[SNew(SHorizontalBox)
			+SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Texto(Nombre,13,Claro)]
			+SHorizontalBox::Slot().AutoWidth()[SNew(SBorder).BorderImage(Redondo()).Padding(FMargin(12,2))
				.BorderBackgroundColor_Lambda([=](){return Estado()?Seleccion:Hueco;})
				[SNew(STextBlock).Font(Titular(11)).ColorAndOpacity_Lambda([=](){return FSlateColor(Estado()?Cian:Suave);})
				.Text_Lambda([=](){return FText::FromString(Estado()?TEXT("ON"):TEXT("OFF"));})]]]);
		Donde->AddSlot().AutoHeight().Padding(0,2)[B];
	};
	// Fila de un valor: nombre y original a la izquierda; numero, unidad y restaurar a la derecha.
	auto Ajuste=[&](FString Nombre,float Min,float Max,float Paso,FString Unidad,TFunction<float()> Valor,TFunction<float()> Base,TFunction<void(float)> Aplicar){
		auto Cambio=[=](){return !FMath::IsNearlyEqual(Valor(),Base(),.0006f);};
		TSharedPtr<SNumeroLab> Caja;
		auto Reset=Bot(FText::FromString(TEXT("×")),[=](){Aplicar(Base());},nullptr,14,FMargin(7,2));
		Reset->SetToolTipText(FText::FromString(T(TEXT("Volver al original"),TEXT("Back to original"))));
		Reset->SetVisibility(TAttribute<EVisibility>::CreateLambda([=](){return Cambio()?EVisibility::Visible:EVisibility::Hidden;}));
		Donde->AddSlot().AutoHeight().Padding(0,1)[SNew(SBorder).BorderImage(RedondoChico()).BorderBackgroundColor(Fila).Padding(FMargin(12,5,6,5))
			[SNew(SHorizontalBox)
			+SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Font(Letra(13)).Text(FText::FromString(Nombre))
				.ColorAndOpacity_Lambda([=](){return FSlateColor(Cambio()?Ambar:Claro);})]
			+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6,0,10,0)[SNew(STextBlock).Font(Letra(11,false)).ColorAndOpacity(Suave)
				.Text_Lambda([=](){return Cambio()?FText::FromString(T(TEXT("original "),TEXT("was "))+FString::SanitizeFloat(FMath::RoundToFloat(Base()*1000)/1000,0)):FText::GetEmpty();})]
			+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(112).HeightOverride(28)
				[SAssignNew(Caja,SNumeroLab).Estilo(&EstiloNumeroLab).Valor(Valor).Aplicar(Aplicar).Min(Min).Max(Max).Paso(Paso)]]
			+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6,0,2,0)[SNew(SBox).WidthOverride(34)[SNew(STextBlock).Font(Letra(11,false)).ColorAndOpacity(Suave).Text(FText::FromString(Unidad))]]
			+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Reset]]];
		return Caja;
	};
	auto Numero=[&](FString Nombre,int32 Id,float Min,float Max,float Paso,FString Unidad=FString()){
		auto Caja=Ajuste(Nombre,Min,Max,Paso,Unidad,
			[I,Pag,Id](){return I.IsValid()?I->ValorLab(Pag,Id):0.f;},
			[I,Pag,Id](){return I.IsValid()?I->ValorLab(Pag,Id,true):0.f;},
			[I,Pag,Id,Paso](float V){if(I.IsValid()) I->AjustarLab(Pag,Id,Paso>=1?FMath::RoundToFloat(V):V);});
		if(Pag==L::Viaje) EntradaLab=Caja->Caja;
	};

	auto Fijo=SNew(SVerticalBox); // debajo de la lista, siempre a la vista
	if(Pag==L::Fauna)
	{
		namespace Aj=AjustesEnemigoJE;
		if(!Aj::Tipos().ContainsByPredicate([&](const auto& X){return X.Clave==I->EnemigoLab;})) I->EnemigoLab=Aj::Tipos()[0].Clave;
		const Aj::FTipo Tipo=*Aj::Tipos().FindByPredicate([&](const auto& X){return X.Clave==I->EnemigoLab;});
		const FName Clave=Tipo.Clave;
		auto Quienes=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4,4));
		for(const auto& X:Aj::Tipos())
		{
			const FName Este=X.Clave;
			const FString Nombre=EN?X.EN:X.ES;
			Quienes->AddSlot()[Bot(TAttribute<FText>::CreateLambda([Este,Nombre](){
				const int32 N=AjustesEnemigoJE::Cambiados(Este);
				return FText::FromString(N?FString::Printf(TEXT("%s  •%d"),*Nombre,N):Nombre);}),
				[this,I,Este](){I->EnemigoLab=Este;I->ResultadoPrueba.Reset();Mostrar(EPantallaMenu::Pruebas);},
				[I,Este](){return I.IsValid() && I->EnemigoLab==Este;})];
		}
		Lista->AddSlot().AutoHeight().Padding(0,2,0,6)[Quienes];
		Lista->AddSlot().AutoHeight().Padding(2,2,0,6)[SNew(STextBlock).Font(Letra(12)).ColorAndOpacity(Cian).Text_Lambda([I,Clave,EN](){
			int32 Total=0,Van=0,Buscan=0;
			float Cerca=TNumericLimits<float>::Max();
			AEnemigoJE::EMente Mente=AEnemigoJE::EMente::Tranquilo;
			const APawn* P=I.IsValid() && I->Jugador()?I->Jugador()->GetPawn():nullptr;
			if(P) for(TActorIterator<AEnemigoJE> It(P->GetWorld());It;++It)
			{
				if(It->ClaveAjustes()!=Clave || !It->EstaVivo()) continue;
				const auto M=It->Mente();
				++Total;
				Van+=M==AEnemigoJE::EMente::Persigue || M==AEnemigoJE::EMente::Ataca;
				Buscan+=M==AEnemigoJE::EMente::Busca;
				if(const float D=It->GetDistanceTo(P);D<Cerca){Cerca=D;Mente=M;}
			}
			if(!Total) return FText::FromString(EN?TEXT("None on the map"):TEXT("Ninguno en el mapa"));
			const TCHAR* E[]={TEXT("tranquilo"),TEXT("vuelve a su lugar"),TEXT("te busca"),TEXT("te persigue"),TEXT("ataca"),TEXT("-")};
			const TCHAR* U[]={TEXT("calm"),TEXT("going home"),TEXT("searching"),TEXT("chasing"),TEXT("attacking"),TEXT("-")};
			return FText::FromString(JE_FORMATO("%d en el mapa · %d persiguen · %d buscan · el más cercano a %.0f m: %s","%d on the map · %d chasing · %d searching · nearest at %.0f m: %s",
				Total,Van,Buscan,Cerca/100.f,(EN?U:E)[int32(Mente)]));})];
		Donde->AddSlot().AutoHeight().Padding(0,2)[BotT(T(TEXT("Hacer aparecer uno"),TEXT("Spawn one")),Act(Tipo.Invocar))];
		Par(T(TEXT("Retirar invocados"),TEXT("Clear spawns")),Act(8),T(TEXT("Quitar todos del mapa"),TEXT("Clear all enemies")),Act(11));
		Interruptor(T(TEXT("Llegan enemigos nuevos a la mina"),TEXT("New enemies arrive in the mine")),[I](){
			if(I->GetWorld()->GetNetMode()!=NM_Standalone){I->ProbarCatalogo(L::Fauna,13);return;}
			for(TActorIterator<APlanetaMinas> M(I->GetWorld());M;++M) M->bSinNuevos=!M->bSinNuevos;
		},[I](){
			if(I.IsValid()) for(TActorIterator<APlanetaMinas> M(I->GetWorld());M;++M) return !M->bSinNuevos;
			return false;});
		Interruptor(T(TEXT("Ver los radios de todos los enemigos"),TEXT("Show every enemy's ranges")),[I](){I->VerPercepcion=!I->VerPercepcion;},[I](){return I.IsValid() && I->VerPercepcion;});
		Numero(T(TEXT("Nivel al aparecer"),TEXT("Spawn level")),0,1,50,1);
		if(Solo) // Edición y publicación de parámetros locales.
		{
		FString Grupo;
		int32 NumGrupo=0;
		for(const FParametroEnemigoJE& P:Aj::Parametros(Clave))
		{
			if(P.GrupoEN!=Grupo)
			{
				Grupo=P.GrupoEN;
				const FString Id=Grupo;
				const bool Inicial=NumGrupo++<2;
				auto Abierto=[I,Id,Inicial](){const bool* V=I.IsValid()?I->GruposLab.Find(Id):nullptr;return V?*V:Inicial;};
				auto Dentro=SNew(SVerticalBox);
				Dentro->SetVisibility(TAttribute<EVisibility>::CreateLambda([Abierto](){return Abierto()?EVisibility::Visible:EVisibility::Collapsed;}));
				auto Cabeza=BotT(Id,[I,Id,Abierto](){const bool Era=Abierto();I->GruposLab.Add(Id,!Era);});
				Cabeza->SetContent(SNew(SBorder).BorderImage(RedondoChico()).Padding(FMargin(10,7))
					.BorderBackgroundColor_Lambda([W=TWeakPtr<SButton>(Cabeza),Panel,Luz](){auto X=W.Pin();return X && X->IsHovered()?Luz:Panel;})
					[SNew(SHorizontalBox)
					+SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(20)[SNew(STextBlock).Font(Letra(13)).ColorAndOpacity(Cian)
						.Text_Lambda([Abierto](){return FText::FromString(Abierto()?TEXT("–"):TEXT("+"));})]]
					+SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Font(Titular(12,60)).ColorAndOpacity(Claro).Text(FText::FromString((EN?P.GrupoEN:P.GrupoES).ToUpper()))]
					+SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Font(Letra(11)).ColorAndOpacity(Ambar).Text_Lambda([Clave,Id,EN](){
						int32 N=0;
						for(const auto& X:AjustesEnemigoJE::Parametros(Clave))
							if(X.GrupoEN==Id && !FMath::IsNearlyEqual(AjustesEnemigoJE::Valor(Clave,X),AjustesEnemigoJE::Fabrica(Clave,X),.0006f)) ++N;
						return N?FText::FromString(FString::Printf(TEXT("%d %s"),N,EN?TEXT("changed"):TEXT("cambiados"))):FText::GetEmpty();})]]);
				Lista->AddSlot().AutoHeight().Padding(0,8,0,2)[Cabeza];
				Lista->AddSlot().AutoHeight()[Dentro];
				Donde=Dentro;
			}
			const FParametroEnemigoJE* Este=&P; // la lista de cada tipo vive toda la partida
			Ajuste(EN?P.EN:P.ES,P.Min,P.Max,P.Paso,P.Unidad,
				[Clave,Este](){return AjustesEnemigoJE::Valor(Clave,*Este);},
				[Clave,Este](){return AjustesEnemigoJE::Fabrica(Clave,*Este);},
				[I,Clave,Este](float V){if(I.IsValid()) AjustesEnemigoJE::Fijar(I->GetWorld(),Clave,*Este,V);});
		}
		auto Pendientes=[](){return AjustesEnemigoJE::SinGuardar();};
		auto Guardar=Bot(TAttribute<FText>::CreateLambda([Pendientes,EN](){
				const int32 N=Pendientes();
				return FText::FromString(N?JE_FORMATO("Guardar en el juego (%d)","Save to the game (%d)",N):FString(EN?TEXT("All saved"):TEXT("Todo guardado")));}),
			[I,EN](){const bool Bien=AjustesEnemigoJE::Guardar();
				if(Bien && AjustesEnemigoJE::EnvioActivo()){I->ResultadoPrueba.Reset();return;}
				I->ResultadoPrueba=Bien
#if WITH_EDITOR
				?(EN?TEXT("Saved. Commit and push Config/DefaultEnemigos.ini so the team gets it."):TEXT("Guardado. Sube Config/DefaultEnemigos.ini con Git para que lo tenga el equipo."))
#else
				?(EN?TEXT("Saved on this PC only."):TEXT("Guardado solo en esta PC."))
#endif
				:(EN?TEXT("Could not save the enemy settings"):TEXT("No se pudieron guardar los ajustes de enemigos"));},[Pendientes](){return Pendientes()>0;});
		AjustesEnemigoJE::ReintentarEnvio();
		auto Deshacer=BotT(T(TEXT("Deshacer sin guardar"),TEXT("Undo unsaved")),[I](){AjustesEnemigoJE::Descartar(I->GetWorld());});
		Guardar->SetEnabled(TAttribute<bool>::CreateLambda([Pendientes](){return Pendientes()>0;}));
		Deshacer->SetEnabled(TAttribute<bool>::CreateLambda([Pendientes](){return Pendientes()>0;}));
		auto Original=BotT(T(TEXT("Todo original"),TEXT("Reset enemy")),[I,Clave](){AjustesEnemigoJE::Restaurar(I->GetWorld(),Clave);});
		Original->SetEnabled(TAttribute<bool>::CreateLambda([Clave](){return AjustesEnemigoJE::Cambiados(Clave)>0;}));
		Fijo->AddSlot().AutoHeight()[SNew(SHorizontalBox)
			+SHorizontalBox::Slot().FillWidth(1.25f).Padding(0,0,3,0)[Guardar]
			+SHorizontalBox::Slot().FillWidth(1.1f).Padding(3,0)[Deshacer]
			+SHorizontalBox::Slot().FillWidth(.85f).Padding(3,0,0,0)[Original]];
		Fijo->AddSlot().AutoHeight()[SNew(STextBlock).Font(Letra(12,false)).ColorAndOpacity(Cian).AutoWrapText(true).Margin(FMargin(2,5,0,0))
			.Text_Lambda([EN](){return FText::FromString(AjustesEnemigoJE::EstadoEnvio(EN));})
			.Visibility_Lambda([EN](){return AjustesEnemigoJE::EstadoEnvio(EN).IsEmpty()?EVisibility::Collapsed:EVisibility::Visible;})];
		}
	}
	else if(Pag==L::Campo)
	{
		Donde->AddSlot().AutoHeight().Padding(2,4,0,6)[SNew(STextBlock).Font(Letra(12,false)).ColorAndOpacity(Suave).AutoWrapText(true)
			.Text_Lambda([I](){return I.IsValid()?I->Diagnostico():FText::GetEmpty();})];
		Numero(T(TEXT("Vida"),TEXT("Health")),0,1,100,1,TEXT("%"));
		Seccion(T(TEXT("Acciones rápidas"),TEXT("Quick actions")));
		Interruptor(T(TEXT("Modo pacífico"),TEXT("Peaceful mode")),Bas(A::Pacifico),[I](){
			if(I.IsValid()) for(TActorIterator<APlanetaMinas> M(I->GetWorld());M;++M) return M->Pacifico();
			return false;});
		Par(T(TEXT("Recargar habilidades"),TEXT("Reset cooldowns")),Bas(A::Recargar),T(TEXT("Mostrar / ocultar FPS"),TEXT("Toggle FPS")),Bas(A::FPS));
		Par(T(TEXT("Marcar posición"),TEXT("Mark position")),Bas(A::Marcar),T(TEXT("Volver a la marca"),TEXT("Return to mark")),Bas(A::Volver));
		Donde->AddSlot().AutoHeight().Padding(0,2)[BotT(T(TEXT("Entrada de la zona"),TEXT("Area entrance")),Bas(A::Inicio))];
	}
	else if(Pag==L::Viaje)
	{
		if(Solo)
		{
			Donde->AddSlot().AutoHeight().Padding(0,4,0,2)[BotT(T(TEXT("Modo creativo · mover y cambiar el escenario"),TEXT("Creative mode · move and change the map")),[I](){I->PedirCreativo();},[](){return true;})];
			Nota(T(TEXT("Vuela libre y elige cualquier pared, tubo o mueble para moverlo, girarlo, pintarlo o quitarlo."),TEXT("Fly freely and pick any wall, pipe or prop to move, rotate, paint or delete it.")));
		}
		Numero(T(TEXT("Velocidad de movimiento"),TEXT("Travel speed")),0,.5f,8.f,.05f,TEXT("×"));
		Interruptor(T(TEXT("Vuelo    /    F9"),TEXT("Flight    /    F9")),Act(0),[I](){return I.IsValid() && I->Kit() && I->Kit()->VueloLab;});
		Nota(T(TEXT("WASD   Mover     Espacio / Ctrl   Altura     Mayús   Rápido     F10   Velocidad"),TEXT("WASD   Move     Space / Ctrl   Altitude     Shift   Fast     F10   Speed")));
		Seccion(T(TEXT("Navegación"),TEXT("Navigation")));
		if(!Solo) Donde->AddSlot().AutoHeight()[BotT(T(TEXT("Portal de Iria"),TEXT("Iria portal")),Act(10))];
		Par(T(TEXT("Regresar al despegue"),TEXT("Return to takeoff")),Act(1),T(TEXT("Ir a la mira"),TEXT("Warp to crosshair")),Act(7));
		Par(T(TEXT("Marcar suelo"),TEXT("Mark ground")),Act(8),T(TEXT("Volver a la marca"),TEXT("Return to mark")),Act(9));
	}
	else if(Pag==L::Monitor)
	{
		if(Solo) Numero(T(TEXT("Velocidad del tiempo"),TEXT("World speed")),0,.25f,2.f,.05f,TEXT("×"));
		Interruptor(T(TEXT("Sin recargas"),TEXT("Instant cooldowns")),Act(1),[I](){return I.IsValid() && I->Kit() && I->Kit()->SinRecargaLab;});
		Interruptor(T(TEXT("Telemetría"),TEXT("Telemetry")),Act(6),[I](){return I.IsValid() && I->TelemetriaLab;});
		Interruptor(T(TEXT("Ver colisiones"),TEXT("Collision view")),Act(8),[I](){return I.IsValid() && I->ColisionLab;});
		Par(T(TEXT("Copiar ubicación"),TEXT("Copy location")),Act(7),T(TEXT("Restablecer controles"),TEXT("Reset controls")),Act(9));
	}
	else if(Pag==L::Llaves)
	{
		Seccion(Solo?T(TEXT("Llaves temporales · se consumen primero"),TEXT("Temporary keys · used first")):T(TEXT("Tus llaves"),TEXT("Your keys")));
		Numero(T(TEXT("Común"),TEXT("Common")),0,0,999,1);
		Numero(T(TEXT("Rara"),TEXT("Rare")),1,0,999,1);
		Numero(T(TEXT("Épica"),TEXT("Epic")),2,0,999,1);
		Par(T(TEXT("Todas +5"),TEXT("All +5")),Act(3),Solo?T(TEXT("Retirar temporales"),TEXT("Clear temporary keys")):T(TEXT("Quitar mis llaves"),TEXT("Clear my keys")),Act(4));
	}
	else if(Pag==L::Atributos)
	{
		Seccion(T(TEXT("Valores base · se conservan las bonificaciones de equipo"),TEXT("Base values · gear bonuses stay active")));
		Numero(T(TEXT("Vida máxima"),TEXT("Max health")),0,1,5000,5);
		Numero(T(TEXT("Daño"),TEXT("Damage")),1,.1f,20,.05f,TEXT("×"));
		Numero(T(TEXT("Defensa"),TEXT("Defense")),2,0,500,5);
		Numero(T(TEXT("Prob. crítica"),TEXT("Critical chance")),3,0,1,.01f);
		Numero(T(TEXT("Velocidad de ataque"),TEXT("Attack speed")),4,.1f,1.8f,.02f,TEXT("×"));
		Numero(T(TEXT("Movimiento"),TEXT("Movement")),5,.1f,1.6f,.02f,TEXT("×"));
		Numero(T(TEXT("Salto"),TEXT("Jump")),6,.1f,1.8f,.02f,TEXT("×"));
		Numero(T(TEXT("Reducción de recarga"),TEXT("Cooldown reduction")),7,0,.5f,.01f);
		Numero(T(TEXT("Regeneración / s"),TEXT("Regen / s")),8,0,100,.1f);
		Donde->AddSlot().AutoHeight().Padding(0,6)[BotT(T(TEXT("Restaurar todos los atributos"),TEXT("Restore all stats")),Act(9))];
	}
	else
	{
		Seccion(Pag==L::Equipo?T(TEXT("Equipar en la ranura"),TEXT("Equip in slot")):T(TEXT("Añadir una copia"),TEXT("Add a copy")));
		auto Objetos=ULibreriaPartidaJE::ObjetosDePartida();
		if(Pag==L::Equipo)
			for(int32 J=0;J<UComponenteEquipoJE::TotalVeta;++J)
				if(auto* Pieza=UComponenteEquipoJE::PiezaVeta(J)) Objetos.AddUnique(Pieza);
		Objetos.Remove(nullptr);
		Objetos.Sort([](const UDatosObjetoJE& X,const UDatosObjetoJE& Y){return X.Nombre.ToString()<Y.Nombre.ToString();});
		for(auto* D:Objetos)
		{
			if(!D || D->IsA<UDatosEquipoJE>()!=(Pag==L::Equipo)) continue;
			TStrongObjectPtr<UDatosObjetoJE> Ob(D);
			auto B=BotT(IdiomaJE::Tr(D->Nombre.ToString()),[I,Pag,Ob](){I->ProbarCatalogo(Pag,0,Ob.Get());});
			B->SetToolTipText(D->Descripcion);
			Donde->AddSlot().AutoHeight().Padding(0,2)[B];
		}
	}

	auto Pestanas=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4,4));
	for(int32 J:{5,0,4,7,6,1,2,3})
	{
		Pestanas->AddSlot()[BotT(EN?US[J]:ES[J],[this,I,J](){I->PaginaLab=J;I->ResultadoPrueba.Reset();Mostrar(EPantallaMenu::Pruebas);},
			[Pag,J](){return J==int32(Pag);})];
	}
	auto Cursor=[I](){return I.IsValid() && I->LabConCursor();};
	auto Contenido=SNew(SVerticalBox)
		+SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
			+SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Font(Titular(15,130)).ColorAndOpacity(Cian).Text(FText::FromString(TEXT("SUSPICIOUS GOODS / LAB")))]
			+SHorizontalBox::Slot().AutoWidth().Padding(0,0,4,0)[Bot(TAttribute<FText>::CreateLambda([Cursor,EN](){return FText::FromString(
				Cursor()?(EN?TEXT("F7  Play"):TEXT("F7  Jugar")):(EN?TEXT("PLAYING  ·  F7  Adjust"):TEXT("JUGANDO  ·  F7  Ajustar")));}),
				[I](){I->CursorLab(false);},[Cursor](){return !Cursor();})]
			+SHorizontalBox::Slot().AutoWidth()[BotT(T(TEXT("Esc  Cerrar"),TEXT("Esc  Close")),[I](){I->PedirCerrarLab();})]]
		+SVerticalBox::Slot().AutoHeight().Padding(0,10,0,0)[Pestanas]
		+SVerticalBox::Slot().AutoHeight().Padding(0,8,0,8)[SNew(SHorizontalBox)
			+SHorizontalBox::Slot().FillWidth(1).Padding(0,0,3,0)[Bot(TAttribute<FText>::CreateLambda([EN](){return FText::FromString(AEnemigoJE::bTodosQuietos?(EN?TEXT("Enemies frozen"):TEXT("Enemigos congelados")):(EN?TEXT("Freeze enemies"):TEXT("Congelar enemigos")));}),[I](){I->CongelarLab();},[](){return AEnemigoJE::bTodosQuietos;})]
			+SHorizontalBox::Slot().FillWidth(1).Padding(3,0,0,0)[BotT(T(TEXT("Invulnerable"),TEXT("Invulnerable")),[I](){I->ProbarCatalogo(L::Monitor,0);},[I](){return I.IsValid() && I->Kit() && I->Kit()->InmortalLab;})]]
		+SVerticalBox::Slot().FillHeight(1)[SAssignNew(ListaLab,SScrollBox).ScrollBarThickness(FVector2D(5,5))+SScrollBox::Slot().Padding(0,0,8,0)[Lista]]
		+SVerticalBox::Slot().AutoHeight().Padding(0,8,0,0)[Fijo]
		+SVerticalBox::Slot().AutoHeight().Padding(2,8,0,0)[SNew(STextBlock).Font(Letra(12,false)).AutoWrapText(true)
			.ColorAndOpacity_Lambda([I](){return FSlateColor(I.IsValid() && !I->ResultadoPrueba.IsEmpty()?Cian:Suave);})
			.Text_Lambda([I,EN](){return FText::FromString(I.IsValid() && !I->ResultadoPrueba.IsEmpty()?I->ResultadoPrueba:
				(EN?TEXT("Wheel over a number to adjust · Shift ×10 · Ctrl fine · click to type"):TEXT("Rueda sobre un número para ajustar · Mayús ×10 · Ctrl fino · clic para escribir")));})];
	return SNew(SBox).HAlign(HAlign_Right).VAlign(VAlign_Fill).Padding(0,18,18,18)[SNew(SBox).WidthOverride(585)
		[SNew(SBorder).Padding(FMargin(18,16)).BorderImage(Redondo()).BorderBackgroundColor(Fondo)
			.ColorAndOpacity_Lambda([Cursor](){return FLinearColor(1,1,1,Cursor()?1.f:.8f);})
			.OnMouseButtonDown_Lambda([](const FGeometry&,const FPointerEvent&){return FReply::Handled();})
			[Contenido]]];
}
#endif

TSharedRef<SWidget> SMenuJuego::CrearPausa()
{
	TWeakObjectPtr<UInterfazJE> I = Interfaz;
	return SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(FMargin(110.f, 0.f, 0.f, 0.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(TEXT("Continuar"), [I]() { if (I.IsValid()) { I->PedirReanudar(); } }, true) ]
#if JE_PANEL_PRUEBAS
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(IdiomaJE::Ingles()?TEXT("Debug    F7"):TEXT("Pruebas    F7"), [I](){ if (I.IsValid()) { I->PedirLab(); } }) ]
#endif
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ SNew(SBox).Visibility(FParse::Param(FCommandLine::Get(),TEXT("RedVeta"))?EVisibility::Collapsed:EVisibility::Visible)[Boton(TEXT("Reiniciar"), [this]() { Mostrar(EPantallaMenu::ConfirmarReinicio); })] ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(TEXT("Menú principal"), [this]() { Mostrar(EPantallaMenu::ConfirmarMenu); }) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(TEXT("Salir del juego"), [this]() { Mostrar(EPantallaMenu::ConfirmarSalir); }) ]
		];
}

TSharedRef<SWidget> SMenuJuego::CrearPanel(const FString& Titulo, float Ancho, TSharedRef<SWidget> Contenido)
{
	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(Ancho)
			[
				SNew(SBorder)
				.BorderImage(EstiloUI::Redondo())
				.BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Oscuro, 0.95f))
				.Padding(FMargin(40.f, 30.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, Titulo.IsEmpty() ? 0.f : 18.f))
					[
						SNew(SBox).Visibility(Titulo.IsEmpty() ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible)[ SNew(STextBlock).Font(EstiloUI::Titular(25)).ColorAndOpacity(EstiloUI::Ambar).Text(IdiomaJE::Texto(Titulo)) ]
					]
					+ SVerticalBox::Slot().AutoHeight()[ Contenido ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(FMargin(0.f, 18.f, 0.f, 0.f))
					[
						Boton(TEXT("Volver"), [this]() { Volver(); }, !Primero.IsValid())
					]
				]
			]
		];
}

TSharedRef<SWidget> SMenuJuego::CrearOpciones()
{
	TSharedRef<SVerticalBox> Lista = SNew(SVerticalBox);
	TWeakObjectPtr<UInterfazJE> I = Interfaz;
	auto Fila = [&](const TCHAR* Nombre, TFunction<FString()> Valor, TFunction<void(int32)> Cambiar, TFunction<float()> Fraccion)
	{
		TSharedRef<SFilaOpcionJE> F = SNew(SFilaOpcionJE, FString(Nombre), &EstiloLimpio);
		F->Valor = MoveTemp(Valor);
		F->Cambiar = MoveTemp(Cambiar);
		F->Fraccion = MoveTemp(Fraccion);
		if (!Primero.IsValid())
		{
			Primero = F;
		}
		Lista->AddSlot().AutoHeight().Padding(FMargin(0.f, 3.f))[ F ];
	};
	auto Listo = [I]()
	{
		FOpcionesJE::Get().Guardar();
		if (I.IsValid())
		{
			I->AplicarOpciones();
			I->Sonar(TEXT("S_Nave_Mover"));
		}
	};
	auto Porc = [](float V) { return FString::Printf(TEXT("%d%%"), FMath::RoundToInt(V * 100.f)); };
	auto SiNo = [](bool b) { return FString(b ? TEXT("Sí") : TEXT("No")); };

	Fila(TEXT("Idioma"), [](){return FString(FOpcionesJE::Get().bIngles ? TEXT("English") : TEXT("Español"));},
		[this,Listo](int32)
		{
			bool& Ingles=FOpcionesJE::Get().bIngles;
			Ingles=!Ingles;
			Listo();
			Mostrar(EPantallaMenu::Opciones);
		}, nullptr);
	Fila(TEXT("Tamaño del texto"), [Porc]() { return Porc(FOpcionesJE::Get().TamanoTexto); },
		[Listo](int32 D) { float& V = FOpcionesJE::Get().TamanoTexto; V = Pasar(V, D, 0.15f, 1.f, 1.3f); Listo(); },
		[]() { return (FOpcionesJE::Get().TamanoTexto - 1.f) / 0.3f; });
	Fila(TEXT("Iluminación y reflejos"), []() {
		const TCHAR* Perfiles[]={TEXT("Rendimiento"),TEXT("Equilibrado"),TEXT("Cinemático")};
		return FString(Perfiles[FOpcionesJE::Get().PerfilLuz]);
	}, [Listo](int32 D){int32& N=FOpcionesJE::Get().PerfilLuz; N=(N+3+D)%3; Listo();},nullptr);
	Fila(TEXT("Pasos por superficie"), [SiNo]() { return SiNo(FOpcionesJE::Get().bPasos); },
		[Listo](int32) { auto& B=FOpcionesJE::Get().bPasos; B=!B; Listo(); },nullptr);
	Fila(TEXT("Volumen general"), [Porc]() { return Porc(FOpcionesJE::Get().Volumen); },
		[Listo](int32 D) { float& V = FOpcionesJE::Get().Volumen; V = Pasar(V, D, 0.1f, 0.f, 1.f); Listo(); },
		[]() { return FOpcionesJE::Get().Volumen; });
	Fila(TEXT("Música"), [Porc]() { return Porc(FOpcionesJE::Get().Musica); },
		[Listo](int32 D) { float& V = FOpcionesJE::Get().Musica; V = Pasar(V, D, 0.1f, 0.f, 1.f); Listo(); },
		[]() { return FOpcionesJE::Get().Musica; });
	Fila(TEXT("Efectos"), [Porc]() { return Porc(FOpcionesJE::Get().Efectos); },
		[Listo](int32 D) { float& V = FOpcionesJE::Get().Efectos; V = Pasar(V, D, 0.1f, 0.f, 1.f); Listo(); },
		[]() { return FOpcionesJE::Get().Efectos; });
	Fila(TEXT("Interfaz"), [Porc]() { return Porc(FOpcionesJE::Get().Interfaz); },
		[Listo](int32 D) { float& V = FOpcionesJE::Get().Interfaz; V = Pasar(V, D, 0.1f, 0.f, 1.f); Listo(); },
		[]() { return FOpcionesJE::Get().Interfaz; });
	Fila(TEXT("Ambiente"), [Porc]() { return Porc(FOpcionesJE::Get().Ambiente); },
		[Listo](int32 D) { float& V = FOpcionesJE::Get().Ambiente; V = Pasar(V, D, 0.1f, 0.f, 1.f); Listo(); },
		[]() { return FOpcionesJE::Get().Ambiente; });
	Fila(TEXT("Sensibilidad de la cámara"), [Porc]() { return Porc(FOpcionesJE::Get().Sensibilidad); },
		[Listo](int32 D) { float& V = FOpcionesJE::Get().Sensibilidad; V = Pasar(V, D, 0.1f, 0.1f, 3.f); Listo(); },
		[]() { return FOpcionesJE::Get().Sensibilidad / 3.f; });
	Fila(TEXT("Invertir cámara vertical"), [SiNo]() { return SiNo(FOpcionesJE::Get().bInvertirY); },
		[Listo](int32) { bool& b = FOpcionesJE::Get().bInvertirY; b = !b; Listo(); }, nullptr);
	Fila(TEXT("Campo de visión"), []() { return FString::FromInt(FMath::RoundToInt(FOpcionesJE::Get().CampoVision)); },
		[Listo](int32 D) { float& V = FOpcionesJE::Get().CampoVision; V = Pasar(V, D, 5.f, 70.f, 120.f); Listo(); },
		[]() { return (FOpcionesJE::Get().CampoVision - 70.f) / 50.f; });
	Fila(TEXT("Números de daño"), [](){ return FString(FOpcionesJE::Get().MostrarDano ? TEXT("Sí") : TEXT("No")); },
		[Listo](int32){auto& O=FOpcionesJE::Get(); O.MostrarDano=!O.MostrarDano; Listo();},
		[](){return FOpcionesJE::Get().MostrarDano ? 1.f : 0.f;});
	Fila(TEXT("Sacudida de cámara"), [Porc]() { return Porc(FOpcionesJE::Get().Sacudida); },
		[Listo](int32 D) { float& V = FOpcionesJE::Get().Sacudida; V = Pasar(V, D, 0.25f, 0.f, 1.f); Listo(); },
		[]() { return FOpcionesJE::Get().Sacudida; });
	Fila(TEXT("Vibración del mando"), [Porc]() { return Porc(FOpcionesJE::Get().Vibracion); },
		[Listo](int32 D) { float& V = FOpcionesJE::Get().Vibracion; V = Pasar(V, D, 0.25f, 0.f, 1.f); Listo(); },
		[]() { return FOpcionesJE::Get().Vibracion; });
	Fila(TEXT("Sangre"), [SiNo]() { return SiNo(FOpcionesJE::Get().bSangre); },
		[Listo](int32) { bool& b = FOpcionesJE::Get().bSangre; b = !b; Listo(); }, nullptr);

	UGameUserSettings* G = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (GIsEditor || !G)
	{
		// Dentro del editor cambiarian la pantalla y la calidad del propio editor.
		Lista->AddSlot().AutoHeight().Padding(FMargin(16.f, 12.f, 0.f, 0.f))
		[
			EstiloUI::Texto(TEXT("Pantalla y calidad gráfica solo se cambian en el juego, no dentro del editor."), 12, EstiloUI::Suave, false)
		];
	}
	else
	{
		TWeakObjectPtr<UGameUserSettings> Graf(G);
		auto Aplicar = [Graf, I]()
		{
			Graf->ApplySettings(false);
			if (I.IsValid())
			{
				I->Sonar(TEXT("S_Nave_Mover"));
			}
		};
		Fila(TEXT("Pantalla"), [Graf]() { return FString(Graf.IsValid() && Graf->GetFullscreenMode() == EWindowMode::Windowed ? TEXT("Ventana") : TEXT("Completa")); },
			[Graf, Aplicar](int32)
			{
				if (Graf.IsValid())
				{
					const bool bVentana = Graf->GetFullscreenMode() == EWindowMode::Windowed;
					const FIntPoint Escritorio = Graf->GetDesktopResolution();
					// Completa sin bordes; en ventana, tres cuartos del escritorio.
					Graf->SetFullscreenMode(bVentana ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
					Graf->SetScreenResolution(bVentana ? Escritorio : FIntPoint(Escritorio.X * 3 / 4, Escritorio.Y * 3 / 4));
					Aplicar();
				}
			}, nullptr);
		Fila(TEXT("Calidad gráfica"),
			[Graf]()
			{
				static const TCHAR* const Nombres[] = { TEXT("Baja"), TEXT("Media"), TEXT("Alta"), TEXT("Épica"), TEXT("Cine") };
				const int32 N = Graf.IsValid() ? Graf->GetOverallScalabilityLevel() : -1;
				return FString(N >= 0 && N < 5 ? Nombres[N] : TEXT("Personalizada"));
			},
			[Graf, Aplicar](int32 D)
			{
				if (Graf.IsValid())
				{
					const int32 N = Graf->GetOverallScalabilityLevel();
					Graf->SetOverallScalabilityLevel(N < 0 ? 2 : FMath::Clamp(N + D, 0, 4));
					Aplicar();
				}
			}, nullptr);
		Fila(TEXT("Sincronización vertical"), [Graf, SiNo]() { return SiNo(Graf.IsValid() && Graf->IsVSyncEnabled()); },
			[Graf, Aplicar](int32)
			{
				if (Graf.IsValid())
				{
					Graf->SetVSyncEnabled(!Graf->IsVSyncEnabled());
					Aplicar();
				}
			}, nullptr);
	}
	return CrearPanel(TEXT("OPCIONES"), 820.f, SNew(SBox).MaxDesiredHeight(460.f)[SNew(SScrollBox).ScrollWhenFocusChanges(EScrollWhenFocusChanges::AnimatedScroll) + SScrollBox::Slot()[Lista]]);
}

TSharedRef<SWidget> SMenuJuego::CrearControles()
{
	TSharedRef<SVerticalBox> Lista = SNew(SVerticalBox);
	auto Fila = [&Lista](const FString& Nombre, const FString& Teclado, const FString& Mando, bool bTitulo)
	{
		const FLinearColor C = bTitulo ? EstiloUI::Cian : EstiloUI::Claro;
		Lista->AddSlot().AutoHeight().Padding(FMargin(0.f, 4.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.4f)[ EstiloUI::Texto(Nombre, 14, bTitulo ? C : EstiloUI::Suave, bTitulo) ]
			+ SHorizontalBox::Slot().FillWidth(1.f)[ EstiloUI::Texto(Teclado.IsEmpty() ? TEXT("-") : Teclado, 14, C) ]
			+ SHorizontalBox::Slot().FillWidth(1.f)[ EstiloUI::Texto(Mando.IsEmpty() ? TEXT("-") : Mando, 14, C) ]
		];
	};
	const APlayerController* PC = Interfaz.IsValid() ? Interfaz->Jugador() : nullptr;
	MovimientoControl = PC && PC->GetPawn() ? PC->GetPawn()->FindComponentByClass<UMovimientoFilo>() : nullptr;
	Fila(TEXT("ACCIÓN"), TEXT("TECLADO Y RATÓN"), TEXT("MANDO"), true);
	auto Celda = [this](const TArray<int32>& Indices,bool Mando,const TCHAR* Vacio) -> TSharedRef<SWidget>
	{
		TSharedRef<SHorizontalBox> Grupo=SNew(SHorizontalBox);
		if (!MovimientoControl.IsValid()) return Grupo;
		if (Indices.IsEmpty()) return EstiloUI::Texto(Vacio ? Vacio : Mando ? TEXT("Palanca suave") : TEXT("Sin asignar"),13,EstiloUI::Suave);
		for(int32 I : Indices)
		{
			Grupo->AddSlot().FillWidth(1).Padding(0,0,6,0)
			[
				SNew(SButton).ContentPadding(FMargin(6,1)).HAlign(HAlign_Center)
				.ButtonColorAndOpacity_Lambda([this,I](){return Editando==I ? EstiloUI::Ambar : FLinearColor(.035f,.15f,.2f);})
				.OnClicked_Lambda([this,I,Mando](){
					Editando=I;
					MensajeControl=Mando ? TEXT("Pulsa un botón del mando · Start cancela") : TEXT("Pulsa una tecla o botón del ratón · Esc cancela");
					return FReply::Handled();
				})
				[
					SNew(STextBlock).Font(EstiloUI::Letra(13,true)).ColorAndOpacity(FLinearColor::White)
					.Text_Lambda([this,I](){return IdiomaJE::Texto(Editando==I ? FString(TEXT("…")) :
						MovimientoControl.IsValid() ? NombreTeclaJE(MovimientoControl->Tecla(I)) : FString());})
				]
			];
		}
		return Grupo;
	};
	auto DeFilas = [&Lista,&Celda](const FString& Nombre, const TArray<int32>& Teclado, const TArray<int32>& Mando, const TCHAR* MandoVacio)
	{
		Lista->AddSlot().AutoHeight().Padding(0,2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.4f).VAlign(VAlign_Center)[ EstiloUI::Texto(Nombre,14,EstiloUI::Claro) ]
			+ SHorizontalBox::Slot().FillWidth(1.f)[ Celda(Teclado,false,nullptr) ]
			+ SHorizontalBox::Slot().FillWidth(1.f)[ Celda(Mando,true,MandoVacio) ]
		];
	};
	auto DeAccion = [this,&DeFilas](const FString& Nombre, const UInputAction* A)
	{
		TArray<int32> Teclado, Mando;
		if (MovimientoControl.IsValid()) { Teclado=MovimientoControl->Asignaciones(A,false); Mando=MovimientoControl->Asignaciones(A,true); }
		DeFilas(Nombre,Teclado,Mando,nullptr);
	};
	// Moverse: cada direccion por separado (la palanca izquierda no se reasigna).
	const TCHAR* Direcciones[4] = { TEXT("Avanzar"), TEXT("Retroceder"), TEXT("Moverse a la izquierda"), TEXT("Moverse a la derecha") };
	for (int32 D=0; D<4; ++D)
	{
		TArray<int32> Teclas;
		if (MovimientoControl.IsValid()) Teclas=MovimientoControl->AsignacionesMover(D,false);
		DeFilas(Direcciones[D],Teclas,TArray<int32>(),TEXT("Palanca izquierda"));
	}
	Fila(TEXT("Cámara"), TEXT("Ratón"), TEXT("Palanca derecha"), false);
	DeAccion(TEXT("Saltar (en el aire: doble salto o Blink)"), UMovimientoFilo::CargarAccionBase(TEXT("IA_Jump")));
	DeAccion(TEXT("Correr"), UMovimientoFilo::CargarAccion(TEXT("IA_Filo_Sprint")));
	DeAccion(TEXT("Caminar"), UMovimientoFilo::CargarAccion(TEXT("IA_Filo_Caminar")));
	if (const UKitFilo* K = Interfaz.IsValid() ? Interfaz->Kit() : nullptr)
	{
		TArray<FHabilidadHudFilo> Habs;
		K->HabilidadesHud(Habs);
		for (const FHabilidadHudFilo& H : Habs)
		{
			DeAccion(H.Nombre, H.Accion);
		}
	}
	Fila(TEXT("Usar / hablar / recoger"), TEXT("E"), TEXT("Cruceta arriba"), false);
	Fila(TEXT("Vagón · mango / asiento"), TEXT("E"), TEXT("Cruceta arriba"), false);
	Fila(TEXT("Segunda opción del aviso / bocina"), TEXT("Y / H"), TEXT("Cruceta derecha"), false);
	Fila(TEXT("Soltar lo que cargas"), TEXT("G"), TEXT("Cruceta abajo"), false);
	Fila(TEXT("Cámara frontal"), TEXT("V"), FString(), false);
	Fila(TEXT("Gestos · ratón o 1–5"), TEXT("Mantener B"), FString(), false);
	Fila(TEXT("Ver ítems (mantener)"), TEXT("Tab"), TEXT("Select"), false);
	Fila(TEXT("Pausa"), TEXT("Esc / P"), TEXT("Start"), false);
	Fila(TEXT("Cambiar de pestaña en la pausa"), TEXT("Q / E"), TEXT("LB / RB"), false);
	Lista->AddSlot().AutoHeight().Padding(0,6)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(EstiloUI::Letra(13,true)).ColorAndOpacity(EstiloUI::Cian)
			.Text_Lambda([this](){return IdiomaJE::Texto(MensajeControl.IsEmpty() ? FString(TEXT("Selecciona un botón para cambiarlo · Ambos personajes")) : MensajeControl);})
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SButton).Text(IdiomaJE::Texto(TEXT("Restaurar controles")))
			.OnClicked_Lambda([this](){
				if (MovimientoControl.IsValid()) MovimientoControl->RestaurarTeclas();
				MensajeControl=TEXT("Controles originales restaurados");
				return FReply::Handled();
			})
		]
	];
	return CrearPanel(TEXT("CONTROLES"), 990.f, SNew(SBox).MaxDesiredHeight(560.f)[SNew(SScrollBox).ScrollWhenFocusChanges(EScrollWhenFocusChanges::AnimatedScroll) + SScrollBox::Slot()[Lista]]);
}

#include "Catalogo.inl"

TSharedRef<SWidget> SMenuJuego::CrearArsenal()
{
	auto* K=Interfaz.IsValid() ? Interfaz->Kit() : nullptr;
	TWeakObjectPtr<UComponenteEquipoJE> E=K ? K->DatosEquipo() : nullptr;
	if(!E.IsValid()) return CrearPanel(TEXT("ARSENAL"),880,EstiloUI::Texto(TEXT("Personaje no disponible"),16,EstiloUI::Claro));
	static const TCHAR* Partes[]={TEXT("Arma"),TEXT("Cabeza"),TEXT("Pecho"),TEXT("Hombros"),TEXT("Manos"),TEXT("Pies"),TEXT("Artefacto")};
	static const TCHAR* Grados[]={TEXT("Común"),TEXT("Poco común"),TEXT("Rara"),TEXT("Épica"),TEXT("Legendaria"),TEXT("Biológica")};
	auto Lista=SNew(SVerticalBox);
	int32 Total=0;
	for(int32 Id : {1,4,7,6,3,8,2,5,0,9})
	{
		auto* P=E->PiezaVeta(Id);
		const bool Tiene=E->Posee(Id);
		Total+=int(Tiene);
		const FLinearColor Tinta=UDatosObjetoJE::ColorDeRareza(P->Rareza);
		auto B=SNew(SButton).ButtonStyle(&EstiloLimpio)
			.OnClicked_Lambda([E,Id,I=Interfaz]()
			{
				if(E.IsValid() && E->AlternarPieza(Id) && I.IsValid()) I->Sonar(TEXT("Confirmar"));
				return FReply::Handled();
			});
		if(Tiene && !Primero.IsValid()) Primero=B;
		TWeakPtr<SButton> W=B;
		B->SetOnHovered(FSimpleDelegate::CreateLambda([W](){
			if(auto F=W.Pin()) FSlateApplication::Get().SetKeyboardFocus(F,EFocusCause::Mouse);
		}));
		B->SetContent(SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).Padding(FMargin(10,4))
			.BorderBackgroundColor_Lambda([W](){
				auto F=W.Pin();
				return F && F->HasKeyboardFocus() ? FLinearColor(.055f,.18f,.24f) : FLinearColor(.013f,.035f,.065f);
			})
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(4)[SNew(SBorder).BorderImage(EstiloUI::Blanco()).BorderBackgroundColor(Tinta)]]
				+ SHorizontalBox::Slot().AutoWidth().Padding(12,0).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(84)[EstiloUI::Texto(Partes[int(P->Ranura)],13,EstiloUI::Suave)]]
				+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(261)[SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[EstiloUI::Texto(P->Nombre.ToString(),14,Tiene ? EstiloUI::Claro : EstiloUI::Suave)]
					+ SVerticalBox::Slot().AutoHeight()[EstiloUI::Texto(Grados[int(P->Rareza)],11,Tinta)]]]
				+ SHorizontalBox::Slot().FillWidth(1)[SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[EstiloUI::Texto(P->Descripcion.ToString(),13,EstiloUI::Claro,false)]
					+ SVerticalBox::Slot().AutoHeight()[EstiloUI::Texto(E->FuenteVeta(Id),11,EstiloUI::Suave,false)]]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Font(EstiloUI::Letra(13))
					.ColorAndOpacity_Lambda([E,Id,Tiene](){return FSlateColor(!Tiene ? EstiloUI::Suave : E.IsValid() && E->Lleva(Id) ? EstiloUI::Cian : EstiloUI::Ambar);})
					.Text_Lambda([E,Id,Tiene](){return IdiomaJE::Texto(!Tiene ? TEXT("Sin obtener") : E.IsValid() && E->Lleva(Id) ? TEXT("En uso  ·  Quitar") : TEXT("Equipar"));})]
			]);
		Lista->AddSlot().AutoHeight().Padding(0,1)[B];
	}
	const FString Ayuda=K->EsArcher() ? TEXT("Archer lleva la hoja al cinto y conserva el arco y la daga.") : K->EsBrasa() ? TEXT("Brasa lleva la hoja al cinto y pelea con sus puños y su puerta.") : K->EsGiro() ? TEXT("Giro lleva la hoja al cinto y pelea con sus dagas de energía.") : K->EsVado() ? TEXT("Vado lleva la hoja al cinto y pelea con el Aro.") : TEXT("Una pieza por ranura. Tu selección se conserva entre viajes.");
	return CrearPanel(FString(),1120,SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0,0,0,9)[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[EstiloUI::Texto(JE_FORMATO("ARSENAL   %d / %d", "ARMORY   %d / %d",Total,E->TotalVeta),19,EstiloUI::Ambar)]
			+ SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Right).VAlign(VAlign_Center)[EstiloUI::Texto(Ayuda,13,EstiloUI::Cian,false)]]
		+ SVerticalBox::Slot().AutoHeight()[Lista]);
}

TSharedRef<SWidget> SMenuJuego::CrearObjetos()
{
	TSharedRef<SPanelObjetosJE> Panel = SNew(SPanelObjetosJE, Interfaz.IsValid() ? Interfaz->Kit() : nullptr).Interactivo(true);
	Primero = Panel->PrimeraCasilla();
	return CrearPanel(FString(), 1160.f, SNew(SBox).HeightOverride(560.f)[ Panel ]);
}

TSharedRef<SWidget> SMenuJuego::CrearEstadisticas()
{
	// Estadisticas del personaje en uso: lo propio, lo que suman los items y el equipo, y el total.
	UKitFilo* Kit = Interfaz.IsValid() ? Interfaz->Kit() : nullptr;
	const UComponenteProgresionJE* Prog = Kit ? Kit->DatosProgresion() : nullptr;
	const UComponentePartidaJE* Partida = Kit ? Kit->DatosPartida() : nullptr;

	TSharedRef<SVerticalBox> Lista = SNew(SVerticalBox);
	auto Fila = [&Lista](const FString& Nombre, const FString& Base, const FString& Items, const FString& Total, const FLinearColor& ColorItems, bool bCabecera)
	{
		const int32 T = bCabecera ? 13 : 16;
		const FLinearColor CNombre = bCabecera ? EstiloUI::Suave : EstiloUI::Claro;
		Lista->AddSlot().AutoHeight().Padding(FMargin(0.f, bCabecera ? 0.f : 5.f, 0.f, bCabecera ? 6.f : 5.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)[ EstiloUI::Texto(Nombre, T, CNombre, bCabecera) ]
			+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(130.f).HAlign(HAlign_Right)[ EstiloUI::Texto(Base, T, bCabecera ? EstiloUI::Suave : EstiloUI::Claro, bCabecera) ] ]
			+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(130.f).HAlign(HAlign_Right)[ EstiloUI::Texto(Items, T, bCabecera ? EstiloUI::Suave : ColorItems, true) ] ]
			+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(130.f).HAlign(HAlign_Right)[ EstiloUI::Texto(Total, T, bCabecera ? EstiloUI::Suave : EstiloUI::Ambar, true) ] ]
		];
	};

	const int32 Segundos = Partida ? FMath::FloorToInt(Partida->Tiempo()) : 0;
	Lista->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 18.f))
	[
		EstiloUI::Texto(JE_FORMATO("%s      ·      Nivel %d      ·      Shift %d      ·      Bajas %d      ·      %02d:%02d", "%s      ·      Level %d      ·      Shift %d      ·      Kills %d      ·      %02d:%02d",
			Kit && Kit->EsArcher() ? TEXT("ARCHER  /  UMBRAL") : Kit && Kit->EsBrasa() ? *IdiomaJE::Tr(TEXT("BRASA  /  HORNO")) : Kit && Kit->EsGiro() ? *IdiomaJE::Tr(TEXT("GIRO  /  TORMENTA")) : Kit && Kit->EsVado() ? *IdiomaJE::Tr(TEXT("VADO  /  NAVEGANTE")) : TEXT("FILO  /  RONIN"), Partida ? Partida->Nivel() : 1, Partida ? Partida->Numero() : 1, Partida ? Partida->Bajas() : 0, Segundos / 60, Segundos % 60), 15, EstiloUI::Cian)
	];
	Fila(TEXT("ESTADÍSTICA"), TEXT("BASE"), TEXT("ÍTEMS"), TEXT("TOTAL"), EstiloUI::Suave, true);
	if (Prog)
	{
		EstadisticasJE::Enumerar(*Kit,[&](const TCHAR* Nombre, int32 Base, int32 Delta, const FString& Total)
		{
			Fila(Nombre,FString::FromInt(Base),Delta ? FString::Printf(TEXT("%+d"),Delta) : FString(TEXT("—")),
				Total,Delta>0 ? EstiloUI::Cian : Delta<0 ? EstiloUI::Rojo : EstiloUI::Suave,false);
		});
	}
	else
	{
		Lista->AddSlot().AutoHeight()[ EstiloUI::Texto(TEXT("No hay personaje en juego."), 15, EstiloUI::Suave, false) ];
	}
	Lista->AddSlot().AutoHeight().Padding(FMargin(0.f, 16.f, 0.f, 0.f))
	[
		EstiloUI::Texto(TEXT("Las reliquias duran una partida. El equipo del arsenal se conserva entre expediciones."), 13, EstiloUI::Suave, false)
	];
	return CrearPanel(TEXT("ESTADÍSTICAS"), 900.f, Lista);
}

TSharedRef<SWidget> SMenuJuego::CrearCierre()
{
	TWeakObjectPtr<UInterfazJE> I = Interfaz;
	const FCierreJE D = I.IsValid() ? I->Cierre() : FCierreJE();
	const FLinearColor Tono = D.bFallo ? EstiloUI::Ambar : EstiloUI::Cian;
	TSharedRef<SVerticalBox> Lista = SNew(SVerticalBox);
	for (const TPair<FString, FString>& F : D.Filas)
	{
		Lista->AddSlot().AutoHeight().Padding(FMargin(0.f, 5.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ EstiloUI::Texto(F.Key, 15, EstiloUI::Suave, false) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ EstiloUI::Texto(F.Value, 17, EstiloUI::Claro) ]
		];
	}
	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBorder).BorderImage(EstiloUI::Redondo()).BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Oscuro, 0.96f)).Padding(FMargin(48.f, 36.f))
			[
				SNew(SBox).WidthOverride(620.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Font(EstiloUI::Titular(32)).ColorAndOpacity(Tono).Text(FText::FromString(D.Titulo)) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 12.f, 0.f, 20.f))
					[
						SNew(STextBlock).Font(EstiloUI::Letra(15, false)).ColorAndOpacity(EstiloUI::Claro).AutoWrapText(true).Text(FText::FromString(D.Detalle))
					]
					+ SVerticalBox::Slot().AutoHeight()[ SNew(SBox).HeightOverride(2.f)[ SNew(SBorder).BorderImage(EstiloUI::Blanco()).BorderBackgroundColor(EstiloUI::Alfa(Tono, 0.6f)) ] ]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 14.f, 0.f, 22.f))[ Lista ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(D.Boton, [I]() { if (I.IsValid()) { I->PedirReanudar(); } }, true) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(TEXT("Menú principal"), [I]() { if (I.IsValid()) { I->PedirMenuPrincipal(); } }) ]
				]
			]
		];
}

TSharedRef<SWidget> SMenuJuego::CrearConfirmar(const FString& Titulo, const FString& Detalle, const FString& Si, TFunction<void()> Accion)
{
	// El foco queda en "Cancelar": un Enter sin querer no pierde nada.
	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(EstiloUI::Redondo())
			.BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Oscuro, 0.95f))
			.Padding(FMargin(40.f, 30.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ EstiloUI::Texto(Titulo, 28, EstiloUI::Claro) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 10.f, 0.f, 24.f))[ EstiloUI::Texto(Detalle, 15, EstiloUI::Suave, false) ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(TEXT("Cancelar"), [this]() { Volver(); }, true) ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(Si, MoveTemp(Accion)) ]
			]
		];
}

namespace
{
	class SEmblemaJE : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SEmblemaJE) {} SLATE_END_ARGS()
		void Construct(const FArguments&,const TCHAR* N)
		{
			Textura.Reset(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Personajes/%s/T_Hab_%s.T_Hab_%s"),FString(N).StartsWith(TEXT("B_")) ? TEXT("Brasa") : FString(N).StartsWith(TEXT("G_")) ? TEXT("Giro") : FString(N).StartsWith(TEXT("V_")) ? TEXT("Vado") : TEXT("Siro"),N,N)));
			Imagen.SetResourceObject(Textura.Get());
			Imagen.DrawAs=ESlateBrushDrawType::Image;
			ChildSlot[SNew(SBox).WidthOverride(56.f).HeightOverride(56.f)[SNew(SImage).Image(&Imagen)]];
		}
	private:
		TStrongObjectPtr<UTexture2D> Textura;
		FSlateBrush Imagen;
	};
}
#include "SelectorJE.inl"
