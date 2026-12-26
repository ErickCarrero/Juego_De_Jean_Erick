#include "MenuJuego.h"
#include "Widgets/Input/SSpinBox.h"
#include "Kismet/GameplayStatics.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "PlanetaMinas.h"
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
		{ EPantallaMenu::Arsenal, TEXT("ARSENAL") }, { EPantallaMenu::Estadisticas, TEXT("ESTADÍSTICAS") }, { EPantallaMenu::Opciones, TEXT("OPCIONES") }, { EPantallaMenu::Controles, TEXT("CONTROLES") } };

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
	EstiloLimpio = FButtonStyle()
		.SetNormal(FSlateNoResource())
		.SetHovered(FSlateNoResource())
		.SetPressed(FSlateNoResource())
		.SetDisabled(FSlateNoResource())
		.SetNormalPadding(FMargin(0.f))
		.SetPressedPadding(FMargin(0.f));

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
	case EPantallaMenu::Pruebas:
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
		Contenido=CrearPruebas(); break;
#else
		Contenido=CrearPausa(); break;
#endif
	case EPantallaMenu::Red: Contenido=CrearRed(); break;
	case EPantallaMenu::Principal: Contenido = CrearPrincipal(); break;
	case EPantallaMenu::Pausa:     Contenido = CrearPausa(); break;
	case EPantallaMenu::Opciones:  Contenido = CrearOpciones(); break;
	case EPantallaMenu::Controles: Contenido = CrearControles(); break;
	case EPantallaMenu::Arsenal: Contenido = CrearArsenal(); break;
	case EPantallaMenu::Objetos:   Contenido = CrearObjetos(); break;
	case EPantallaMenu::Estadisticas: Contenido = CrearEstadisticas(); break;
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
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(13.f, 6.f))
			[
				SNew(STextBlock)
				.Text(IdiomaJE::Texto(P.Nombre))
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

FReply SMenuJuego::OnPreviewKeyDown(const FGeometry& Geometria, const FKeyEvent& Tecla)
{
	const FKey K = Tecla.GetKey();
	if (Editando!=INDEX_NONE) return Tecla.IsRepeat() ? FReply::Handled() : CapturarControl(K);
	#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	if (!bPrincipal && K==EKeys::F7 && (Pantalla==EPantallaMenu::Pausa || Pantalla==EPantallaMenu::Pruebas))
	{
		if (!Tecla.IsRepeat() && Interfaz.IsValid())
		{
			if (Pantalla==EPantallaMenu::Pruebas) Interfaz->PedirReanudar();
			else Mostrar(EPantallaMenu::Pruebas);
		}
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
	#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	if(Pantalla==EPantallaMenu::Pruebas && PaginaPrueba!=0)
	{
		PaginaPrueba=0;
		Mostrar(Pantalla);
		return;
	}
#endif
	if (Pantalla != Raiz)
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
	auto Opciones=[this,&Fila](int Tipo,bool Izquierda,const TCHAR* A,const TCHAR* B)
	{
		auto Opcion=[this,Tipo,Izquierda](bool L,const TCHAR* Texto)
		{
			const bool Activa=L==Izquierda;
			auto Btn=SNew(SButton).ButtonStyle(&EstiloLimpio)
				.OnClicked_Lambda([this,Tipo,L]()
				{
					bool& Valor=Tipo==0?PorEpic:(Tipo==1?Anfitrion:ArcherRed);
					if(Tipo==2) ClaseManual=true;
					if(Valor!=L)
					{
						Valor=L;
						if(Tipo==0) CodigoRed.Reset();
						if(Tipo==1 && !ClaseManual) ArcherRed=!Anfitrion;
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
		Fila(SNew(SHorizontalBox)
			+SHorizontalBox::Slot().FillWidth(1).Padding(0,0,4,0)[Opcion(true,A)]
			+SHorizontalBox::Slot().FillWidth(1).Padding(4,0,0,0)[Opcion(false,B)]);
	};
	Opciones(0,PorEpic,TEXT("Internet / Epic"),TEXT("LAN / VPN"));
	Fila(EstiloUI::Texto(PorEpic?(EN?TEXT("2 players   /   Epic account"):TEXT("2 jugadores   /   Cuenta de Epic")):
		(EN?TEXT("2 players   /   Shared network"):TEXT("2 jugadores   /   Red compartida")),15,EstiloUI::Cian));
	auto Campo=[&](FString Valor,const TCHAR* Pista,bool EsNombre)
	{
		Fila(SNew(SEditableTextBox).Font(EstiloUI::Letra(16)).Padding(12)
			.Text(FText::FromString(Valor)).HintText(FText::FromString(Pista))
			.OnTextChanged_Lambda([this,EsNombre](const FText& T){(EsNombre?AliasRed:CodigoRed)=T.ToString();}));
	};
	Campo(AliasRed,EN?TEXT("Player name (optional)"):TEXT("Nombre del jugador (opcional)"),true);
	Opciones(1,Anfitrion,EN?TEXT("Host"):TEXT("Anfitrión"),EN?TEXT("Guest"):TEXT("Invitado"));
	Opciones(2,ArcherRed,TEXT("Archer"),TEXT("Filo"));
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
			const FString Clase=ArcherRed?TEXT("Archer"):TEXT("Filo");
			if(Nombre.IsEmpty()) Nombre=Clase;
			for(TCHAR L:Nombre)
				if(Nombre.Len()>16 || !FString(TEXT("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_ÁÉÍÓÚÜÑáéíóúüñ-")).Contains(FString::Chr(L),ESearchCase::CaseSensitive))
					return Error(EN?TEXT("Use 1–16 letters, digits, - or _."):TEXT("Usa de 1 a 16 letras, números, - o _."));
			if(PorEpic)
			{
				auto* PC=Interfaz.IsValid()?Interfaz->GetWorld()->GetFirstPlayerController():nullptr;
				InternetVeta::Conectar(PC,Aviso,EN,Anfitrion,Nombre,CodigoRed,SlotRed,ArcherRed);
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
				Args=FString::Printf(TEXT("/Game/ThirdPerson/Lvl_ThirdPerson?listen?game=/Script/JeanErick.PartidaVeta?Piloto=%s?ClaseVeta=%s -port=7777 -MULTIHOME=%s -ClaveVeta=%s -RanuraVeta=%d"),*Nombre,*Clase,*Dir,*Clave,SlotRed);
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
				+ SHorizontalBox::Slot().AutoWidth().Padding(14,0)[SNew(STextBlock).Font(EstiloUI::Titular(13,280)).ColorAndOpacity(EstiloUI::Cian).Text(IdiomaJE::Texto(TEXT("EXPEDICIÓN MINERA")))]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0,12,0,0)[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Font(EstiloUI::Titular(88,-45)).ColorAndOpacity(EstiloUI::Claro).Text(IdiomaJE::Texto(TEXT("VETA")))]
				+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Font(EstiloUI::Titular(88,-45)).ColorAndOpacity(EstiloUI::Ambar).Text(IdiomaJE::Texto(TEXT("-9")))]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(4.f, 2.f, 0.f, 46.f))
			[
				SNew(STextBlock).Font(EstiloUI::Titular(24,300)).ColorAndOpacity(EstiloUI::Ambar).Text(IdiomaJE::Texto(TEXT("ÚLTIMO TURNO")))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(TEXT("Jugar"), [I]() { if (I.IsValid()) { I->PedirJugar(); } }, true) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(IdiomaJE::Ingles()?TEXT("Multiplayer"):TEXT("Multijugador"), [this]() { Mostrar(EPantallaMenu::Red); }) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(TEXT("Personajes"), [this]() { Mostrar(EPantallaMenu::Personajes); }) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(TEXT("Opciones"), [this]() { Mostrar(EPantallaMenu::Opciones); }) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(TEXT("Controles"), [this]() { Mostrar(EPantallaMenu::Controles); }) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(TEXT("Salir"), [I]() { if (I.IsValid()) { I->PedirSalir(); } }) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(FMargin(114.f, 0.f, 0.f, 36.f))
		[
			EstiloUI::Texto(TEXT("↑  ↓    Navegar         Enter    Seleccionar         Esc    Volver"), 12, EstiloUI::Suave, false)
		];
}

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
TSharedRef<SWidget> SMenuJuego::CrearPruebas()
{
	using namespace EstiloUI;
	using L=UInterfazJE::ELab;
	using A=UInterfazJE::EPrueba;
	const auto I=Interfaz;
	const bool EN=IdiomaJE::Ingles();
	const bool Solo=I.IsValid() && I->GetWorld()->GetNetMode()==NM_Standalone;
	const L Pag=Solo?static_cast<L>(PaginaPrueba):L::Campo;
	const FLinearColor Fondo(.008f,.016f,.029f,.985f), Panel(.016f,.032f,.052f), Fila(.029f,.055f,.082f),
		Seleccion(.027f,.16f,.172f), Luz(.055f,.103f,.146f);
	EstiloNumeroLab=FSpinBoxStyle()
		.SetBackgroundBrush(FSlateRoundedBoxBrush(Fondo,6.f)).SetHoveredBackgroundBrush(FSlateRoundedBoxBrush(Luz,6.f))
		.SetActiveBackgroundBrush(FSlateRoundedBoxBrush(Fondo,6.f))
		.SetInactiveFillBrush(FSlateRoundedBoxBrush(Seleccion,6.f)).SetHoveredFillBrush(FSlateRoundedBoxBrush(Seleccion,6.f))
		.SetActiveFillBrush(FSlateRoundedBoxBrush(Seleccion,6.f)).SetArrowsImage(FSlateNoResource())
		.SetForegroundColor(Claro).SetTextPadding(FMargin(12,4));
	auto Navega=SNew(SVerticalBox);
	auto Lista=SNew(SVerticalBox);
	const TCHAR* ES[]={TEXT("Resumen"),TEXT("Equipo"),TEXT("Reliquias"),TEXT("Llaves"),TEXT("Atributos"),TEXT("Enemigos"),TEXT("Vuelo"),TEXT("Control")};
	const TCHAR* US[]={TEXT("Overview"),TEXT("Gear"),TEXT("Relics"),TEXT("Keys"),TEXT("Stats"),TEXT("Enemies"),TEXT("Flight"),TEXT("Control")};
	auto Bot=[&](FString Nombre,TFunction<void()> Fn,bool Activo=false,bool Nav=false)
	{
		auto B=SNew(SButton).ButtonStyle(&EstiloLimpio).ContentPadding(0)
			.OnClicked_Lambda([I,Fn](){if(I.IsValid()){I->Sonar(TEXT("Confirmar"));Fn();}return FReply::Handled();});
		TWeakPtr<SButton> W=B;
		B->SetContent(SNew(SBorder).BorderImage(RedondoChico()).Padding(FMargin(15,10))
			.BorderBackgroundColor_Lambda([=](){
				auto P=W.Pin();
				if(P && (P->IsHovered() || P->HasKeyboardFocus())) return Activo?Seleccion:Luz;
				return Activo?Seleccion:Nav?Panel:Fila;
			})[Texto(Nombre,16,Activo?Cian:Nav?Suave:Claro)]);
		if(!Primero.IsValid() && (Activo || !Nav)) Primero=B;
		return B;
	};
	auto Seccion=[&](FString T){
		Lista->AddSlot().AutoHeight().Padding(0,14,0,8)[SNew(STextBlock).Font(Titular(12,125)).ColorAndOpacity(Suave).Text(FText::FromString(T.ToUpper()))];
	};
	auto Par=[&](FString A1,TFunction<void()> F1,FString A2,TFunction<void()> F2){
		Lista->AddSlot().AutoHeight().Padding(0,3)[SNew(SHorizontalBox)
			+SHorizontalBox::Slot().FillWidth(1).Padding(0,0,4,0)[Bot(A1,F1)]
			+SHorizontalBox::Slot().FillWidth(1).Padding(4,0,0,0)[Bot(A2,F2)]];
	};
	auto Act=[I,Pag](int32 Id){return [I,Pag,Id](){I->ProbarCatalogo(Pag,Id);};};
	auto Bas=[I](A Id){return [I,Id](){I->Probar(Id);};};
	auto Interruptor=[&](FString Nombre,TFunction<void()> Fn,TFunction<bool()> Estado){
		auto B=Bot(Nombre,Fn);
		B->SetContent(SNew(SBorder).BorderImage(RedondoChico()).Padding(FMargin(15,10))
			.BorderBackgroundColor_Lambda([W=TWeakPtr<SButton>(B),Fila,Luz](){auto P=W.Pin();return P && (P->IsHovered() || P->HasKeyboardFocus())?Luz:Fila;})
			[SNew(SHorizontalBox)
			+SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Texto(Nombre,16,Claro)]
			+SHorizontalBox::Slot().AutoWidth()[SNew(SBorder).BorderImage(Redondo()).Padding(FMargin(14,3))
				.BorderBackgroundColor_Lambda([=](){return Estado()?Seleccion:Fondo;})
				[SNew(STextBlock).Font(Titular(13)).ColorAndOpacity_Lambda([=](){return FSlateColor(Estado()?Cian:Suave);})
				.Text_Lambda([=](){return FText::FromString(Estado()?TEXT("ON"):TEXT("OFF"));})]]]);
		Lista->AddSlot().AutoHeight().Padding(0,3)[B];
	};
	auto Numero=[&](FString Nombre,int32 Id,float Min,float Max,float Paso,FString Unidad=FString()){
		auto Valor=[I,Pag,Id](){return I.IsValid()?I->ValorLab(Pag,Id):0.f;};
		auto Base=[I,Pag,Id](){return I.IsValid()?I->ValorLab(Pag,Id,true):0.f;};
		auto Cambio=[=](){return !FMath::IsNearlyEqual(Valor(),Base(),.0001f);};
		auto Aplicar=[I,Pag,Id,Paso](float V){if(I.IsValid()) I->AjustarLab(Pag,Id,Paso>=1?FMath::RoundToFloat(V):V);};
		auto Caja=SNew(SSpinBox<float>).Style(&EstiloNumeroLab).Font(Letra(19)).MinValue(Min).MaxValue(Max)
			.MinFractionalDigits(0).MaxFractionalDigits(Paso>=1?0:2).Delta(Paso).Value_Lambda(Valor)
			.OnValueChanged_Lambda(Aplicar).OnValueCommitted_Lambda([Aplicar](float V,ETextCommit::Type){Aplicar(V);});
		Caja->SetToolTipText(FText::FromString(FString::SanitizeFloat(Min,0)+TEXT(" – ")+FString::SanitizeFloat(Max,0)+Unidad));
		if(Pag==L::Viaje) EntradaLab=Caja;
		auto Reset=Bot(EN?TEXT("Reset"):TEXT("Restaurar"),[=](){Aplicar(Base());});
		Reset->SetEnabled(TAttribute<bool>::CreateLambda(Cambio));
		Lista->AddSlot().AutoHeight().Padding(0,3)[SNew(SBorder).BorderImage(Redondo()).BorderBackgroundColor(Fila).Padding(FMargin(15,14))
			[SNew(SHorizontalBox)
			+SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(SVerticalBox)
				+SVerticalBox::Slot().AutoHeight()[Texto(Nombre,17,Claro)]
				+SVerticalBox::Slot().AutoHeight().Padding(0,3,0,0)[SNew(STextBlock).Font(Letra(13,false)).ColorAndOpacity(Suave)
				.Text_Lambda([=](){return FText::FromString(FString(EN?TEXT("Default  "):TEXT("Predeterminado  "))+FString::SanitizeFloat(Base(),0)+Unidad);})]]
			+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,16,0)[SNew(STextBlock).Font(Titular(12))
				.ColorAndOpacity_Lambda([=](){return FSlateColor(Cambio()?Ambar:Suave);})
				.Text_Lambda([=](){return FText::FromString(Cambio()?(EN?TEXT("MODIFIED"):TEXT("MODIFICADO")):TEXT("BASE"));})]
			+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(145).HeightOverride(43)[Caja]]
			+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(7,0)[SNew(SBox).WidthOverride(24)[Texto(Unidad,16,Cian)]]
			+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Reset]]];
	};
	Navega->AddSlot().AutoHeight().Padding(14,0,0,22)[SNew(STextBlock).Font(Titular(18,160)).ColorAndOpacity(Cian).Text(FText::FromString(TEXT("VETA   /   LAB")))];
	for(int32 J:{0,6,7,5,4,1,2,3})
	{
		if(!Solo && J) continue;
		if(J==0 || J==5 || J==1) Navega->AddSlot().AutoHeight().Padding(14,9,0,5)[Texto(J==0?(EN?TEXT("SESSION"):TEXT("SESIÓN")):J==5?(EN?TEXT("COMBAT"):TEXT("COMBATE")):(EN?TEXT("INVENTORY"):TEXT("INVENTARIO")),12,Suave)];
		Navega->AddSlot().AutoHeight().Padding(0,1)[Bot(EN?US[J]:ES[J],[this,J](){
			PaginaPrueba=J;Interfaz->ResultadoPrueba.Reset();Mostrar(EPantallaMenu::Pruebas);
		},J==int32(Pag),true)];
	}
	Navega->AddSlot().FillHeight(1)[SNew(SSpacer)];
	Navega->AddSlot().AutoHeight()[Bot(EN?TEXT("Esc    Back"):TEXT("Esc    Volver"),[this](){Volver();},false,true)];
	const FString Editar=EN?TEXT("Click to type or drag to adjust"):TEXT("Haz clic para escribir o arrastra para ajustar");
	if(!Solo)
	{
		Seccion(EN?TEXT("Online · Local diagnostics only"):TEXT("En red · Solo diagnóstico local"));
		Lista->AddSlot().AutoHeight()[Bot(EN?TEXT("Toggle FPS"):TEXT("Mostrar / ocultar FPS"),Bas(A::FPS))];
	}
	else if(Pag==L::Campo)
	{
		Seccion(Editar);
		Numero(EN?TEXT("Health"):TEXT("Vida"),0,1,100,1,TEXT("%"));
		Seccion(EN?TEXT("Quick actions"):TEXT("Acciones rápidas"));
		Interruptor(EN?TEXT("Peaceful mode"):TEXT("Modo pacífico"),Bas(A::Pacifico),[I](){
			if(I.IsValid()) for(TActorIterator<APlanetaMinas> M(I->GetWorld());M;++M) return M->Pacifico();
			return false;});
		Par(EN?TEXT("Reset cooldowns"):TEXT("Recargar habilidades"),Bas(A::Recargar),EN?TEXT("Toggle FPS"):TEXT("Mostrar / ocultar FPS"),Bas(A::FPS));
		Par(EN?TEXT("Mark position"):TEXT("Marcar posición"),Bas(A::Marcar),EN?TEXT("Return to mark"):TEXT("Volver a la marca"),Bas(A::Volver));
		Lista->AddSlot().AutoHeight().Padding(0,3)[Bot(EN?TEXT("Area entrance"):TEXT("Entrada de la zona"),Bas(A::Inicio))];
	}
	else if(Pag==L::Viaje)
	{
		Seccion(Editar);
		Numero(EN?TEXT("Travel speed"):TEXT("Velocidad de movimiento"),0,.5f,8.f,.05f,TEXT("×"));
		Interruptor(EN?TEXT("Flight    /    F9"):TEXT("Vuelo    /    F9"),Act(0),[I](){return I.IsValid() && I->Kit() && I->Kit()->VueloLab;});
		Lista->AddSlot().AutoHeight().Padding(4,7)[Texto(EN?TEXT("WASD   Move     PgUp / PgDn   Altitude     F10   Speed"):TEXT("WASD   Mover     Re Pág / Av Pág   Altura     F10   Velocidad"),14,Suave,false)];
		Seccion(EN?TEXT("Navigation"):TEXT("Navegación"));
		Par(EN?TEXT("Return to takeoff"):TEXT("Regresar al despegue"),Act(1),EN?TEXT("Warp to crosshair"):TEXT("Ir a la mira"),Act(7));
		Par(EN?TEXT("Mark ground"):TEXT("Marcar suelo"),Act(8),EN?TEXT("Return to mark"):TEXT("Volver a la marca"),Act(9));
	}
	else if(Pag==L::Monitor)
	{
		Seccion(Editar);
		Numero(EN?TEXT("World speed"):TEXT("Velocidad del tiempo"),0,.25f,2.f,.05f,TEXT("×"));
		Interruptor(EN?TEXT("Invulnerability"):TEXT("Invulnerabilidad"),Act(0),[I](){return I.IsValid() && I->Kit() && I->Kit()->InmortalLab;});
		Interruptor(EN?TEXT("Instant cooldowns"):TEXT("Sin recargas"),Act(1),[I](){return I.IsValid() && I->Kit() && I->Kit()->SinRecargaLab;});
		Interruptor(EN?TEXT("Telemetry"):TEXT("Telemetría"),Act(6),[I](){return I.IsValid() && I->TelemetriaLab;});
		Interruptor(EN?TEXT("Collision view"):TEXT("Ver colisiones"),Act(8),[I](){return I.IsValid() && I->ColisionLab;});
		Par(EN?TEXT("Copy location"):TEXT("Copiar ubicación"),Act(7),EN?TEXT("Reset controls"):TEXT("Restablecer controles"),Act(9));
	}
	else if(Pag==L::Llaves)
	{
		Seccion(EN?TEXT("Temporary keys · used first"):TEXT("Llaves temporales · se consumen primero"));
		Numero(EN?TEXT("Common"):TEXT("Común"),0,0,999,1);
		Numero(EN?TEXT("Rare"):TEXT("Rara"),1,0,999,1);
		Numero(EN?TEXT("Epic"):TEXT("Épica"),2,0,999,1);
		Par(EN?TEXT("All +5"):TEXT("Todas +5"),Act(3),EN?TEXT("Clear temporary keys"):TEXT("Retirar temporales"),Act(4));
	}
	else if(Pag==L::Atributos)
	{
		Seccion(EN?TEXT("Base values · gear bonuses stay active"):TEXT("Valores base · se conservan las bonificaciones de equipo"));
		Numero(EN?TEXT("Max health"):TEXT("Vida máxima"),0,1,5000,1);
		Numero(EN?TEXT("Damage"):TEXT("Daño"),1,.1f,20,.01f,TEXT("×"));
		Numero(EN?TEXT("Defense"):TEXT("Defensa"),2,0,500,1);
		Numero(EN?TEXT("Critical chance"):TEXT("Prob. crítica"),3,0,1,.01f);
		Numero(EN?TEXT("Attack speed"):TEXT("Velocidad de ataque"),4,.1f,1.8f,.01f,TEXT("×"));
		Numero(EN?TEXT("Movement"):TEXT("Movimiento"),5,.1f,1.6f,.01f,TEXT("×"));
		Numero(EN?TEXT("Jump"):TEXT("Salto"),6,.1f,1.8f,.01f,TEXT("×"));
		Numero(EN?TEXT("Cooldown reduction"):TEXT("Reducción de recarga"),7,0,.5f,.01f);
		Numero(EN?TEXT("Regen / s"):TEXT("Regeneración / s"),8,0,100,.1f);
		Lista->AddSlot().AutoHeight()[Bot(EN?TEXT("Restore all stats"):TEXT("Restaurar todos los atributos"),Act(9))];
	}
	else if(Pag==L::Fauna)
	{
		Seccion(Editar);
		Numero(EN?TEXT("Spawn level"):TEXT("Nivel de aparición"),0,1,50,1);
		Seccion(EN?TEXT("Face open ground · up to 12"):TEXT("Mira hacia terreno libre · máximo 12"));
		Par(EN?TEXT("Stalker"):TEXT("Acechador"),Act(0),EN?TEXT("Smelter"):TEXT("Fundidor"),Act(1));
		Par(EN?TEXT("Moth"):TEXT("Polilla"),Act(2),TEXT("Huso"),Act(3));
		Par(EN?TEXT("Widow"):TEXT("Viuda"),Act(4),TEXT("Nahra"),Act(5));
		Lista->AddSlot().AutoHeight().Padding(0,3)[Bot(EN?TEXT("Sentinel (mini-boss)"):TEXT("Centinela (mini jefe)"),Act(9))];
		Lista->AddSlot().AutoHeight().Padding(0,10)[Bot(EN?TEXT("Clear spawns"):TEXT("Retirar invocados"),Act(8))];
	}
	else
	{
		Seccion(Pag==L::Equipo?(EN?TEXT("Equip in slot"):TEXT("Equipar en la ranura")):(EN?TEXT("Add a copy"):TEXT("Añadir una copia")));
		auto Add=[&](FString Nombre,int32 Id,UDatosObjetoJE* D){
			TStrongObjectPtr<UDatosObjetoJE> Ob(D);
			auto B=Bot(Nombre,[I,Pag,Id,Ob](){I->ProbarCatalogo(Pag,Id,Ob.Get());});
			B->SetToolTipText(D->Descripcion);
			Lista->AddSlot().AutoHeight().Padding(0,3)[B];
		};
		auto Objetos=ULibreriaPartidaJE::ObjetosDePartida();
			if(Pag==L::Equipo)
				for(int32 J=0;J<UComponenteEquipoJE::TotalVeta;++J)
					if(auto* Pieza=UComponenteEquipoJE::PiezaVeta(J)) Objetos.AddUnique(Pieza);
			Objetos.Remove(nullptr);
			Objetos.Sort([](const UDatosObjetoJE& X,const UDatosObjetoJE& Y){return X.Nombre.ToString()<Y.Nombre.ToString();});
			for(auto* D:Objetos) if(D && D->IsA<UDatosEquipoJE>()==(Pag==L::Equipo)) Add(IdiomaJE::Tr(D->Nombre.ToString()),0,D);
		}
	auto Datos=SNew(SHorizontalBox);
	auto Dato=[&](const TCHAR* Etiqueta,TFunction<FString()> Leer,FLinearColor Tinta)
	{
		Datos->AddSlot().FillWidth(1).Padding(0,0,6,0)[SNew(SBorder).BorderImage(Redondo()).BorderBackgroundColor(Panel).Padding(FMargin(16,12))
			[SNew(SVerticalBox)
			+SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(Titular(11,130)).ColorAndOpacity(Suave).Text(FText::FromString(Etiqueta))]
			+SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)[SNew(STextBlock).Font(Letra(17)).ColorAndOpacity(Tinta)
			.Text_Lambda([I,Leer](){return I.IsValid() && I->Kit()?FText::FromString(Leer()):FText::GetEmpty();})]]];
	};
	Dato(EN?TEXT("CHARACTER"):TEXT("PERSONAJE"),[I](){return FString(I->Kit()->EsArcher()?TEXT("Archer"):TEXT("Filo"));},Claro);
	Dato(EN?TEXT("HEALTH"):TEXT("VIDA"),[I](){return FString::Printf(TEXT("%.0f / %.0f"),I->Kit()->VidaActual(),I->Kit()->VidaMaxima());},Cian);
	Dato(EN?TEXT("SPEED"):TEXT("VELOCIDAD"),[I](){return FString::SanitizeFloat(I->Kit()->RapidezLab,0)+TEXT("×");},Claro);
	Dato(EN?TEXT("TIME"):TEXT("TIEMPO"),[I](){return FString::SanitizeFloat(UGameplayStatics::GetGlobalTimeDilation(I.Get()),0)+TEXT("×");},Claro);
	auto Contenido=SNew(SVerticalBox)
		+SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
			+SHorizontalBox::Slot().FillWidth(1)[Texto(EN?US[int32(Pag)]:ES[int32(Pag)],28,Claro)]
			+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Bot(EN?TEXT("Resume    F7"):TEXT("Continuar    F7"),[I](){I->PedirReanudar();},true)]]
		 +SVerticalBox::Slot().AutoHeight().Padding(0,18,0,5)[Datos]
		+SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(Letra(13,false)).ColorAndOpacity(Suave)
			.Visibility(Pag==L::Campo?EVisibility::Visible:EVisibility::Collapsed)
			.Text_Lambda([I](){return I.IsValid()?I->Diagnostico():FText::GetEmpty();})]
		+SVerticalBox::Slot().FillHeight(1)[SNew(SScrollBox).ScrollWhenFocusChanges(EScrollWhenFocusChanges::AnimatedScroll)+SScrollBox::Slot()[Lista]]
		+SVerticalBox::Slot().AutoHeight().Padding(0,12,0,0)[SNew(STextBlock).Font(Letra(14)).ColorAndOpacity(Cian)
			.Text_Lambda([I,EN](){return FText::FromString(I.IsValid() && !I->ResultadoPrueba.IsEmpty()?I->ResultadoPrueba:
				(EN?TEXT("VETA-9     /     DEVELOPMENT"):TEXT("VETA-9     /     DESARROLLO")));})];
	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(1110).HeightOverride(705)
		[SNew(SBorder).Padding(0).BorderImage(Redondo()).BorderBackgroundColor(Fondo)
			[SNew(SHorizontalBox)
			+SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(245)[SNew(SBorder).BorderImage(Redondo()).BorderBackgroundColor(Panel).Padding(FMargin(20,24))[Navega]]]
			+SHorizontalBox::Slot().FillWidth(1).Padding(32,26)[Contenido]]]];
}
#endif

TSharedRef<SWidget> SMenuJuego::CrearPausa()
{
	TWeakObjectPtr<UInterfazJE> I = Interfaz;
	return SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(FMargin(110.f, 0.f, 0.f, 0.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(TEXT("Continuar"), [I]() { if (I.IsValid()) { I->PedirReanudar(); } }, true) ]
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Boton(IdiomaJE::Ingles()?TEXT("Debug    F7"):TEXT("Pruebas    F7"), [this](){ Mostrar(EPantallaMenu::Pruebas); }) ]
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
	DeAccion(TEXT("Saltar (dos veces: doble salto)"), UMovimientoFilo::CargarAccionBase(TEXT("IA_Jump")));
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
	Fila(TEXT("Usar / hablar / recoger"), TEXT("E"), FString(), false);
	Fila(TEXT("Vagón · mango / asiento"), TEXT("E"), FString(), false);
	Fila(TEXT("Soltar lo que cargas"), TEXT("G"), FString(), false);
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
	const FString Ayuda=K->EsArcher() ? TEXT("Archer lleva la hoja al cinto y conserva el arco y la daga.") : TEXT("Una pieza por ranura. Tu selección se conserva entre viajes.");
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
			Kit && Kit->EsArcher() ? TEXT("ARCHER  /  UMBRAL") : TEXT("FILO  /  RONIN"), Partida ? Partida->Nivel() : 1, Partida ? Partida->Numero() : 1, Partida ? Partida->Bajas() : 0, Segundos / 60, Segundos % 60), 15, EstiloUI::Cian)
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
			Textura.Reset(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Personajes/Siro/T_Hab_%s.T_Hab_%s"),N,N)));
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
