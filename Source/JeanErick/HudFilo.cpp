#include "HudFilo.h"

#include "AtributosJE.h"
#include "ComponenteProgresionJE.h"
#include "DatosJE.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "EquipoJE.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InterfazEstilo.h"
#include "PartidaJE.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"

// =====================================================================
// Teclas
// =====================================================================

FString NombreTeclaJE(const FKey& T)
{
	static const TMap<FName, FString> Nombres = {
		{ EKeys::LeftMouseButton.GetFName(), TEXT("Clic izq") }, { EKeys::RightMouseButton.GetFName(), TEXT("Clic der") },
		{ EKeys::MiddleMouseButton.GetFName(), TEXT("Clic medio") }, { EKeys::ThumbMouseButton.GetFName(), TEXT("Ratón 4") },
		{ EKeys::ThumbMouseButton2.GetFName(), TEXT("Ratón 5") }, { EKeys::SpaceBar.GetFName(), TEXT("Espacio") },
		{ EKeys::LeftShift.GetFName(), TEXT("Shift") }, { EKeys::LeftControl.GetFName(), TEXT("Ctrl") }, { EKeys::LeftAlt.GetFName(), TEXT("Alt") },
		{ EKeys::Gamepad_FaceButton_Bottom.GetFName(), TEXT("A") }, { EKeys::Gamepad_FaceButton_Right.GetFName(), TEXT("B") },
		{ EKeys::Gamepad_FaceButton_Left.GetFName(), TEXT("X") }, { EKeys::Gamepad_FaceButton_Top.GetFName(), TEXT("Y") },
		{ EKeys::Gamepad_LeftShoulder.GetFName(), TEXT("LB") }, { EKeys::Gamepad_RightShoulder.GetFName(), TEXT("RB") },
		{ EKeys::Gamepad_LeftTrigger.GetFName(), TEXT("LT") }, { EKeys::Gamepad_RightTrigger.GetFName(), TEXT("RT") },
		{ EKeys::Gamepad_LeftThumbstick.GetFName(), TEXT("L3") }, { EKeys::Gamepad_RightThumbstick.GetFName(), TEXT("R3") },
	};
	const FString* N = Nombres.Find(T.GetFName());
	return N ? *N : T.GetDisplayName(false).ToString();
}

FString TeclasDeAccionJE(const APlayerController* PC, const UInputAction* Accion, bool bMando)
{
	const ULocalPlayer* LP = PC ? PC->GetLocalPlayer() : nullptr;
	const UEnhancedInputLocalPlayerSubsystem* S = LP ? LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	TArray<FString> Partes;
	if (S && Accion)
	{
		for (const FKey& K : S->QueryKeysMappedToAction(Accion))
		{
			if (K.IsValid() && K.IsGamepadKey() == bMando)
			{
				Partes.AddUnique(NombreTeclaJE(K));
			}
		}
	}
	return FString::Join(Partes, TEXT(" / "));
}

// =====================================================================
// Piezas dibujadas
// =====================================================================

namespace
{
	/** Barra de vida: fondo, rastro de lo perdido, vida y marcas cada 25%. */
	class SBarraVidaJE : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SBarraVidaJE) {}
			SLATE_ATTRIBUTE(float, Vida)
			SLATE_ATTRIBUTE(float, Rastro)
			SLATE_ATTRIBUTE(FLinearColor, Color)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			Vida = InArgs._Vida;
			Rastro = InArgs._Rastro;
			Color = InArgs._Color;
		}

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Recorte, FSlateWindowElementList& E,
			int32 Capa, const FWidgetStyle& Estilo, bool bPadreHabilitado) const override
		{
			const FVector2f T(G.GetLocalSize());
			auto Caja = [&](int32 C, const FVector2f& P, const FVector2f& S, const FSlateBrush* B, const FLinearColor& Col)
			{
				if (S.X > 0.5f)
				{
					FSlateDrawElement::MakeBox(E, C, G.ToPaintGeometry(S, FSlateLayoutTransform(P)), B, ESlateDrawEffect::None, Col);
				}
			};
			const FVector2f M(3.f, 3.f);
			const FVector2f D = T - M * 2.f;
			const float V = FMath::Clamp(Vida.Get(1.f), 0.f, 1.f);
			const float R = FMath::Clamp(Rastro.Get(1.f), 0.f, 1.f);
			const FLinearColor C = Color.Get(FLinearColor::Green);
			Caja(Capa, FVector2f::ZeroVector, T, EstiloUI::RedondoChico(), FLinearColor(0.008f, 0.012f, 0.018f, 0.85f));
			Caja(Capa + 1, M, FVector2f(D.X * FMath::Max(V, R), D.Y), EstiloUI::Blanco(), FLinearColor(1.f, 0.85f, 0.6f, 0.75f));
			Caja(Capa + 2, M, FVector2f(D.X * V, D.Y), EstiloUI::Blanco(), C);
			Caja(Capa + 3, M, FVector2f(D.X * V, D.Y * 0.4f), EstiloUI::Blanco(), FLinearColor(1.f, 1.f, 1.f, 0.16f));
			for (int32 i = 1; i < 4; ++i)
			{
				Caja(Capa + 4, FVector2f(M.X + D.X * 0.25f * i - 0.5f, M.Y), FVector2f(1.f, D.Y), EstiloUI::Blanco(), FLinearColor(0.f, 0.f, 0.f, 0.45f));
			}
			return Capa + 4;
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(380.f, 24.f); }

	private:
		TAttribute<float> Vida;
		TAttribute<float> Rastro;
		TAttribute<FLinearColor> Color;
	};

	/** Cuadro de una habilidad: icono dibujado con lineas, sombra que baja con el enfriamiento y destello al quedar lista. */
	class SIconoHabilidadJE : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SIconoHabilidadJE) : _Icono(EIconoHabilidadFilo::Combo), _Lado(64.f) {}
			SLATE_ARGUMENT(EIconoHabilidadFilo, Icono)
			SLATE_ARGUMENT(float, Lado)
			SLATE_ATTRIBUTE(float, Falta)
			SLATE_ATTRIBUTE(float, Destello)
			SLATE_ATTRIBUTE(bool, Activa)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			Icono = InArgs._Icono;
			Lado = InArgs._Lado;
			Falta = InArgs._Falta;
			Destello = InArgs._Destello;
			Activa = InArgs._Activa;
		}

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Recorte, FSlateWindowElementList& E,
			int32 Capa, const FWidgetStyle& Estilo, bool bPadreHabilitado) const override
		{
			const FVector2f T(G.GetLocalSize());
			const float F = FMath::Clamp(Falta.Get(0.f), 0.f, 1.f);
			const float Luz = FMath::Clamp(Destello.Get(0.f), 0.f, 1.f);
			const bool bLista = F <= 0.f;
			auto Caja = [&](int32 C, const FVector2f& P, const FVector2f& S, const FSlateBrush* B, const FLinearColor& Col)
			{
				FSlateDrawElement::MakeBox(E, C, G.ToPaintGeometry(S, FSlateLayoutTransform(P)), B, ESlateDrawEffect::None, Col);
			};
			const FLinearColor Borde = Activa.Get(false) ? EstiloUI::Ambar : (bLista ? EstiloUI::Alfa(EstiloUI::Cian, 0.75f) : FLinearColor(0.2f, 0.25f, 0.3f, 0.7f));
			Caja(Capa, FVector2f::ZeroVector, T, EstiloUI::Redondo(), Borde);
			Caja(Capa + 1, FVector2f(2.f, 2.f), T - FVector2f(4.f, 4.f), EstiloUI::Redondo(), FLinearColor(0.012f, 0.025f, 0.04f, 1.f));

			const FLinearColor Tinta = bLista ? EstiloUI::Claro : FLinearColor(0.25f, 0.32f, 0.38f);
			const float Grosor = T.X / 18.f;
			// Los puntos van de 0 a 1 dentro del cuadro.
			auto Linea = [&](TArray<FVector2f> P, float Ancho)
			{
				for (FVector2f& V : P)
				{
					V *= T;
				}
				FSlateDrawElement::MakeLines(E, Capa + 2, G.ToPaintGeometry(), MoveTemp(P), ESlateDrawEffect::None, Tinta, true, Grosor * Ancho);
			};
			auto Arco = [](float X, float Y, float R, float Desde, float Hasta)
			{
				TArray<FVector2f> P;
				for (int32 i = 0; i <= 20; ++i)
				{
					const float A = FMath::DegreesToRadians(FMath::Lerp(Desde, Hasta, i / 20.f));
					P.Add(FVector2f(X + R * FMath::Cos(A), Y + R * FMath::Sin(A)));
				}
				return P;
			};
			using FPuntos = TArray<FVector2f>;
			switch (Icono)
			{
			case EIconoHabilidadFilo::Combo:      // tres medias lunas
				Linea(Arco(0.12f, 0.88f, 0.68f, -84.f, -6.f), 1.2f);
				Linea(Arco(0.12f, 0.88f, 0.48f, -78.f, -12.f), 0.8f);
				Linea(Arco(0.12f, 0.88f, 0.29f, -70.f, -20.f), 0.5f);
				break;
			case EIconoHabilidadFilo::Fuerte:     // espada que cae en diagonal
				Linea(FPuntos{ FVector2f(0.8f, 0.2f), FVector2f(0.34f, 0.66f) }, 1.5f);
				Linea(FPuntos{ FVector2f(0.24f, 0.56f), FVector2f(0.44f, 0.76f) }, 1.f);
				Linea(FPuntos{ FVector2f(0.32f, 0.68f), FVector2f(0.2f, 0.8f) }, 1.f);
				Linea(FPuntos{ FVector2f(0.6f, 0.78f), FVector2f(0.8f, 0.78f) }, 0.6f);
				Linea(FPuntos{ FVector2f(0.7f, 0.62f), FVector2f(0.82f, 0.56f) }, 0.6f);
				break;
			case EIconoHabilidadFilo::Guardia:    // escudo
				Linea(FPuntos{ FVector2f(0.5f, 0.17f), FVector2f(0.79f, 0.28f), FVector2f(0.75f, 0.6f), FVector2f(0.5f, 0.84f),
					FVector2f(0.25f, 0.6f), FVector2f(0.21f, 0.28f), FVector2f(0.5f, 0.17f) }, 1.f);
				Linea(FPuntos{ FVector2f(0.5f, 0.3f), FVector2f(0.5f, 0.7f) }, 0.7f);
				break;
			case EIconoHabilidadFilo::Paso:       // flecha con estela
				Linea(FPuntos{ FVector2f(0.56f, 0.22f), FVector2f(0.83f, 0.5f), FVector2f(0.56f, 0.78f) }, 1.2f);
				Linea(FPuntos{ FVector2f(0.16f, 0.34f), FVector2f(0.46f, 0.34f) }, 0.6f);
				Linea(FPuntos{ FVector2f(0.26f, 0.5f), FVector2f(0.64f, 0.5f) }, 0.8f);
				Linea(FPuntos{ FVector2f(0.16f, 0.66f), FVector2f(0.46f, 0.66f) }, 0.6f);
				break;
			case EIconoHabilidadFilo::Circulo:    // aro con filos
				Linea(Arco(0.5f, 0.5f, 0.2f, 0.f, 360.f), 1.f);
				for (int32 i = 0; i < 6; ++i)
				{
					const float A = FMath::DegreesToRadians(60.f * i + 15.f);
					const float B = A + 0.35f;
					Linea(FPuntos{ FVector2f(0.5f + 0.27f * FMath::Cos(A), 0.5f + 0.27f * FMath::Sin(A)),
						FVector2f(0.5f + 0.38f * FMath::Cos(B), 0.5f + 0.38f * FMath::Sin(B)) }, 0.9f);
				}
				break;
			case EIconoHabilidadFilo::Esquivar:   // voltereta
				Linea(Arco(0.48f, 0.56f, 0.27f, 150.f, 375.f), 1.f);
				Linea(FPuntos{ FVector2f(0.6f, 0.56f), FVector2f(0.74f, 0.68f), FVector2f(0.87f, 0.52f) }, 1.f);
				break;
			}

			if (F > 0.f)
			{
				const FVector2f S(T.X - 4.f, (T.Y - 4.f) * F);
				Caja(Capa + 3, FVector2f(2.f, 2.f), S, EstiloUI::Blanco(), FLinearColor(0.f, 0.f, 0.f, 0.55f));
				Caja(Capa + 4, FVector2f(2.f, 2.f + S.Y), FVector2f(S.X, 1.5f), EstiloUI::Blanco(), EstiloUI::Alfa(EstiloUI::Cian, 0.8f));
			}
			if (Luz > 0.f)
			{
				Caja(Capa + 4, FVector2f::ZeroVector, T, EstiloUI::Redondo(), EstiloUI::Alfa(EstiloUI::Cian, 0.55f * Luz));
			}
			return Capa + 4;
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Lado, Lado); }

	private:
		EIconoHabilidadFilo Icono = EIconoHabilidadFilo::Combo;
		float Lado = 64.f;
		TAttribute<float> Falta;
		TAttribute<float> Destello;
		TAttribute<bool> Activa;
	};

	FString NombreRarezaHud(ERarezaJE R)
	{
		switch (R)
		{
		case ERarezaJE::Comun:      return TEXT("Común");
		case ERarezaJE::PocoComun:  return TEXT("Poco común");
		case ERarezaJE::Rara:       return TEXT("Rara");
		case ERarezaJE::Epica:      return TEXT("Épica");
		case ERarezaJE::Legendaria: return TEXT("Legendaria");
		default:                    return TEXT("Única");
		}
	}

	FString NombreRanuraHud(ERanuraEquipoJE R)
	{
		switch (R)
		{
		case ERanuraEquipoJE::Arma:    return TEXT("Arma");
		case ERanuraEquipoJE::Casco:   return TEXT("Casco");
		case ERanuraEquipoJE::Pecho:   return TEXT("Pecho");
		case ERanuraEquipoJE::Hombros: return TEXT("Hombros");
		case ERanuraEquipoJE::Guantes: return TEXT("Guantes");
		default:                       return TEXT("Botas");
		}
	}

	const ERanuraEquipoJE RanurasHud[] = { ERanuraEquipoJE::Arma, ERanuraEquipoJE::Casco, ERanuraEquipoJE::Pecho,
		ERanuraEquipoJE::Hombros, ERanuraEquipoJE::Guantes, ERanuraEquipoJE::Botas };

	APlayerController* ControlDelKit(const UKitFilo* K)
	{
		const APawn* P = K ? Cast<APawn>(K->GetOwner()) : nullptr;
		return P ? Cast<APlayerController>(P->GetController()) : nullptr;
	}
}

// =====================================================================
// Cuadro de objeto
// =====================================================================

void SObjetoJE::Construct(const FArguments& InArgs)
{
	UDatosObjetoJE* O = InArgs._Objeto;
	const FLinearColor Color = O ? UDatosObjetoJE::ColorDeRareza(O->Rareza) : FLinearColor::Gray;
	TSharedPtr<SWidget> Dentro;
	if (UTexture2D* Tex = O ? O->Icono.LoadSynchronous() : nullptr)
	{
		Textura = TStrongObjectPtr<UObject>(Tex);
		Icono.SetResourceObject(Tex);
		Icono.ImageSize = FVector2D(InArgs._Lado, InArgs._Lado);
		Dentro = SNew(SBox).WidthOverride(InArgs._Lado - 8.f).HeightOverride(InArgs._Lado - 8.f)[ SNew(SBorder).BorderImage(&Icono) ];
	}
	else
	{
		// Sin icono todavia: las iniciales de las dos primeras palabras largas ("Botas de impulso" = BI).
		TArray<FString> Palabras;
		FString Iniciales;
		if (O)
		{
			O->Nombre.ToString().ParseIntoArrayWS(Palabras);
		}
		for (const FString& P : Palabras)
		{
			if (P.Len() > 2 && FChar::IsAlpha(P[0]) && Iniciales.Len() < 2)
			{
				Iniciales += P.Left(1).ToUpper();
			}
		}
		Dentro = EstiloUI::Texto(Iniciales.IsEmpty() ? TEXT("?") : Iniciales, FMath::RoundToInt(InArgs._Lado * 0.32f), Color);
	}

	ChildSlot
	[
		SNew(SBox)
		.WidthOverride(InArgs._Lado)
		.HeightOverride(InArgs._Lado)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SBorder)
				.BorderImage(EstiloUI::Redondo())
				.BorderBackgroundColor(EstiloUI::Alfa(Color, 0.8f))
				.Padding(2.f)
				[
					SNew(SBorder)
					.BorderImage(EstiloUI::Redondo())
					.BorderBackgroundColor(FLinearColor(Color.R * 0.05f, Color.G * 0.05f, Color.B * 0.05f, 1.f))
					.Padding(2.f)
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					[
						Dentro.ToSharedRef()
					]
				]
			]
			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Bottom)
			.Padding(FMargin(0.f, 0.f, 4.f, 2.f))
			[
				EstiloUI::Texto(InArgs._Copias > 1 ? FString::Printf(TEXT("x%d"), InArgs._Copias) : FString(), 10, FLinearColor::White)
			]
		]
	];
}

// =====================================================================
// Panel de objetos, equipo y estadisticas
// =====================================================================

void SPanelObjetosJE::Construct(const FArguments& InArgs, UKitFilo* Kit)
{
	TSharedRef<SScrollBox> Lista = SNew(SScrollBox);
	TSharedRef<SVerticalBox> Derecha = SNew(SVerticalBox);
	auto Titulo = [](const TCHAR* T) { return EstiloUI::Texto(T, 14, EstiloUI::Cian); };

	const UComponentePartidaJE* Partida = Kit ? Kit->DatosPartida() : nullptr;
	const UComponenteEquipoJE* Equipo = Kit ? Kit->DatosEquipo() : nullptr;
	const UComponenteProgresionJE* Prog = Kit ? Kit->DatosProgresion() : nullptr;

	if (!Partida || Partida->Objetos().Num() == 0)
	{
		Lista->AddSlot()
		[
			EstiloUI::Texto(TEXT("Todavía no tienes objetos.\nAlgunos enemigos dan uno al caer."), 14, EstiloUI::Suave, false)
		];
	}
	else
	{
		for (const TObjectPtr<UDatosObjetoJE>& Ganado : Partida->Objetos())
		{
			UDatosObjetoJE* O = Ganado.Get();
			if (!O)
			{
				continue;
			}
			Lista->AddSlot()
			.Padding(FMargin(0.f, 0.f, 10.f, 12.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
				[
					SNew(SObjetoJE).Objeto(O).Copias(Partida->Copias(O)).Lado(52.f)
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(FMargin(12.f, 0.f, 0.f, 0.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ EstiloUI::Texto(O->Nombre.ToString(), 14, EstiloUI::Claro) ]
					+ SVerticalBox::Slot().AutoHeight()[ EstiloUI::Texto(NombreRarezaHud(O->Rareza), 11, UDatosObjetoJE::ColorDeRareza(O->Rareza), false) ]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(O->Descripcion).AutoWrapText(true).Font(EstiloUI::Letra(12, false)).ColorAndOpacity(EstiloUI::Suave)
					]
				]
			];
		}
	}

	auto Fila = [&Derecha](const FString& Nombre, const FString& Valor, const FLinearColor& Color)
	{
		Derecha->AddSlot().AutoHeight().Padding(FMargin(0.f, 2.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)[ EstiloUI::Texto(Nombre, 12, EstiloUI::Suave, false) ]
			+ SHorizontalBox::Slot().AutoWidth()[ EstiloUI::Texto(Valor, 12, Color) ]
		];
	};
	Derecha->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 8.f))[ Titulo(TEXT("EQUIPO")) ];
	for (const ERanuraEquipoJE R : RanurasHud)
	{
		const UDatosEquipoJE* P = Equipo ? Equipo->EnRanura(R) : nullptr;
		const FString Base = R == ERanuraEquipoJE::Arma ? TEXT("Katana") : TEXT("-");
		Fila(NombreRanuraHud(R), P ? P->Nombre.ToString() : Base, P ? UDatosObjetoJE::ColorDeRareza(P->Rareza) : EstiloUI::Claro);
	}
	Derecha->AddSlot().AutoHeight().Padding(FMargin(0.f, 18.f, 0.f, 8.f))[ Titulo(TEXT("ESTADÍSTICAS")) ];
	if (Prog)
	{
		auto Porc = [Prog](const FGameplayAttribute& A) { return FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Prog->Valor(A) * 100.f)); };
		auto Entero = [Prog](const FGameplayAttribute& A) { return FString::FromInt(FMath::RoundToInt(Prog->Valor(A))); };
		Fila(TEXT("Vida máxima"), Entero(UAtributosJE::GetVidaMaxAttribute()), EstiloUI::Claro);
		Fila(TEXT("Recuperación"), Entero(UAtributosJE::GetRegeneracionAttribute()) + TEXT(" por s"), EstiloUI::Claro);
		Fila(TEXT("Defensa"), Entero(UAtributosJE::GetDefensaAttribute()), EstiloUI::Claro);
		Fila(TEXT("Daño"), Porc(UAtributosJE::GetMultDanoAttribute()), EstiloUI::Claro);
		Fila(TEXT("Prob. de crítico"), Porc(UAtributosJE::GetProbCriticoAttribute()), EstiloUI::Claro);
		Fila(TEXT("Velocidad de ataque"), Porc(UAtributosJE::GetVelocidadAtaqueAttribute()), EstiloUI::Claro);
		Fila(TEXT("Velocidad"), Porc(UAtributosJE::GetVelocidadMovAttribute()), EstiloUI::Claro);
		Fila(TEXT("Salto"), Porc(UAtributosJE::GetMultSaltoAttribute()), EstiloUI::Claro);
		Fila(TEXT("Menos enfriamiento"), Porc(UAtributosJE::GetReduccionEnfriamientoAttribute()), EstiloUI::Claro);
	}

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(EstiloUI::Redondo())
		.BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Oscuro, 0.93f))
		.Padding(FMargin(28.f, 24.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 12.f))[ Titulo(TEXT("OBJETOS DE LA PARTIDA")) ]
				+ SVerticalBox::Slot().FillHeight(1.f)[ Lista ]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(28.f, 0.f, 0.f, 0.f))
			[
				SNew(SBox).WidthOverride(300.f)[ Derecha ]
			]
		]
	];
}

// =====================================================================
// HUD
// =====================================================================

void SHudFilo::Construct(const FArguments& InArgs, UKitFilo* InKit)
{
	Kit = InKit;
	if (Kit.IsValid())
	{
		Kit->HabilidadesHud(Habilidades);
		if (UComponentePartidaJE* P = Kit->DatosPartida())
		{
			ManejadorGanar = P->AlGanarObjeto.AddSP(this, &SHudFilo::AlGanar);
			TWeakPtr<SHudFilo> Yo = StaticCastSharedRef<SHudFilo>(AsShared());
			ManejadorPartida = P->AlEmpezarPartida.AddLambda([Yo](int32)
			{
				if (const TSharedPtr<SHudFilo> H = Yo.Pin())
				{
					H->bObjetosSucios = true;
				}
			});
		}
	}
	Teclas.SetNum(Habilidades.Num());
	Destellos.Init(0.f, Habilidades.Num());
	auto SiJugando = [this]() { return Jugando() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; };

	ChildSlot
	[
		SNew(SOverlay)

		+ SOverlay::Slot()[ CrearBordes() ]

		// Vida y objetos recogidos, abajo a la izquierda.
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(FMargin(36.f, 0.f, 0.f, 32.f))
		[
			SNew(SBox).Visibility_Lambda(SiJugando)[ CrearVida() ]
		]

		// Habilidades, abajo a la derecha.
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(FMargin(0.f, 0.f, 36.f, 28.f))
		[
			SNew(SBox).Visibility_Lambda(SiJugando)[ CrearHabilidades() ]
		]

		// Partida, arriba a la derecha.
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(FMargin(0.f, 24.f, 36.f, 0.f))
		[
			SNew(SBorder)
			.BorderImage(EstiloUI::Redondo())
			.BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Oscuro, 0.7f))
			.Padding(FMargin(14.f, 8.f))
			.Visibility_Lambda(SiJugando)
			[
				SNew(STextBlock)
				.Font(EstiloUI::Letra(13))
				.ColorAndOpacity(EstiloUI::Claro)
				.Text_Lambda([this]()
				{
					const UComponentePartidaJE* P = Kit.IsValid() ? Kit->DatosPartida() : nullptr;
					return FText::FromString(FString::Printf(TEXT("Partida %d     Bajas %d     [Tab] Objetos"), P ? P->Numero() : 0, P ? P->Bajas() : 0));
				})
			]
		]

		// Avisos de objetos ganados, a la derecha.
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(FMargin(0.f, 90.f, 36.f, 0.f))
		[
			SAssignNew(Avisos, SVerticalBox).Visibility_Lambda(SiJugando)
		]

		// Mira: un punto con borde oscuro, para que se vea sobre cualquier fondo.
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(EstiloUI::RedondoChico())
			.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.5f))
			.Padding(1.5f)
			.Visibility_Lambda(SiJugando)
			[
				SNew(SBox).WidthOverride(5.f).HeightOverride(5.f)
				[
					SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).BorderBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.95f))
				]
			]
		]

		// Pasiva Instinto: aviso rojo arriba al centro.
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(FMargin(0.f, 150.f, 0.f, 0.f))
		[
			SNew(STextBlock)
			.Font(EstiloUI::Letra(30))
			.ShadowOffset(FVector2D(2.f, 2.f))
			.ColorAndOpacity_Lambda([this]() { return FSlateColor(FLinearColor(1.f, 0.2f, 0.15f, 0.6f + 0.4f * FMath::Abs(FMath::Sin(Reloj * 20.f)))); })
			.Visibility_Lambda([this]() { return Kit.IsValid() && Kit->HayAviso() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			.Text_Lambda([this]() { return Kit.IsValid() ? FText::FromString(Kit->TextoAviso()) : FText::GetEmpty(); })
		]

		// Mensajes cortos (Parry, Bloqueado...), al centro un poco abajo.
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(FMargin(0.f, 160.f, 0.f, 0.f))
		[
			SNew(STextBlock)
			.Font(EstiloUI::Letra(24))
			.ShadowOffset(FVector2D(1.f, 1.f))
			.ColorAndOpacity_Lambda([this]() { return FSlateColor(Kit.IsValid() ? Kit->MensajeColor() : FLinearColor::White); })
			.Text_Lambda([this]() { return Kit.IsValid() ? FText::FromString(Kit->MensajeVisible()) : FText::GetEmpty(); })
		]

		// Panel de objetos mientras se mantiene Tab.
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SAssignNew(LugarPanel, SBox).WidthOverride(980.f).HeightOverride(600.f).Visibility(EVisibility::Collapsed)
		]

		+ SOverlay::Slot()[ CrearMuerte() ]
	];
}

SHudFilo::~SHudFilo()
{
	if (UComponentePartidaJE* P = Kit.IsValid() ? Kit->DatosPartida() : nullptr)
	{
		P->AlGanarObjeto.Remove(ManejadorGanar);
		P->AlEmpezarPartida.Remove(ManejadorPartida);
	}
}

bool SHudFilo::Jugando() const
{
	return Kit.IsValid() && !Kit->ControlBloqueado() && !Kit->EstaMuerto();
}

float SHudFilo::FraccionVida() const
{
	return Kit.IsValid() ? FMath::Clamp(Kit->VidaActual() / FMath::Max(Kit->VidaMaxima(), 1.f), 0.f, 1.f) : 0.f;
}

TSharedRef<SWidget> SHudFilo::CrearVida()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 10.f))
		[
			SNew(SBox).WidthOverride(380.f)
			[
				SAssignNew(FilaObjetos, SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6.f, 6.f))
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(2.f, 0.f, 2.f, 4.f))
		[
			SNew(SBox).WidthOverride(376.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Bottom)[ EstiloUI::Texto(TEXT("FILO"), 16, EstiloUI::Claro) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)
				[
					SNew(STextBlock)
					.Font(EstiloUI::Letra(16))
					.ColorAndOpacity(EstiloUI::Claro)
					.ShadowOffset(FVector2D(1.f, 1.f))
					.Text_Lambda([this]()
					{
						return Kit.IsValid() ? FText::FromString(FString::Printf(TEXT("%d / %d"), FMath::CeilToInt(Kit->VidaActual()), FMath::RoundToInt(Kit->VidaMaxima())))
							: FText::GetEmpty();
					})
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).WidthOverride(380.f).HeightOverride(24.f)
			[
				SNew(SBarraVidaJE)
				.Vida_Lambda([this]() { return FraccionVida(); })
				.Rastro_Lambda([this]() { return Rastro; })
				.Color_Lambda([this]()
				{
					const float V = FraccionVida();
					if (V <= 0.3f)
					{
						return EstiloUI::Alfa(EstiloUI::Rojo * (0.8f + 0.35f * FMath::Abs(FMath::Sin(Reloj * 5.f))), 1.f);
					}
					return V <= 0.6f ? FLinearColor(0.95f, 0.55f, 0.1f) : EstiloUI::Verde;
				})
			]
		];
}

TSharedRef<SWidget> SHudFilo::CrearHabilidad(int32 i)
{
	const bool bGrande = Habilidades[i].Espera > 2.f;
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SIconoHabilidadJE)
				.Icono(Habilidades[i].Icono)
				.Lado(bGrande ? 72.f : 56.f)
				.Falta_Lambda([this, i]() { return Habilidades[i].Espera > 0.f ? Habilidades[i].Restante / Habilidades[i].Espera : 0.f; })
				.Destello_Lambda([this, i]() { return Destellos[i]; })
				.Activa_Lambda([this, i]() { return Habilidades[i].bActiva; })
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Font(EstiloUI::Letra(24))
				.ColorAndOpacity(FLinearColor::White)
				.ShadowOffset(FVector2D(1.f, 1.f))
				.Text_Lambda([this, i]()
				{
					// Los enfriamientos muy cortos (esquivar) no muestran numero: solo la sombra.
					const FHabilidadHudFilo& H = Habilidades[i];
					if (H.Restante <= 0.f || H.Espera <= 2.f)
					{
						return FText::GetEmpty();
					}
					return FText::FromString(H.Restante < 1.f ? FString::Printf(TEXT("%.1f"), H.Restante) : FString::FromInt(FMath::CeilToInt(H.Restante)));
				})
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 6.f, 0.f, 0.f))
		[
			SNew(SBorder)
			.BorderImage(EstiloUI::RedondoChico())
			.BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Oscuro, 0.8f))
			.Padding(FMargin(7.f, 2.f))
			[
				SNew(STextBlock)
				.Font(EstiloUI::Letra(11))
				.ColorAndOpacity(EstiloUI::Claro)
				.Text_Lambda([this, i]() { return FText::FromString(Teclas[i]); })
			]
		];
}

TSharedRef<SWidget> SHudFilo::CrearHabilidades()
{
	TSharedRef<SHorizontalBox> Fila = SNew(SHorizontalBox);
	for (int32 i = 0; i < Habilidades.Num(); ++i)
	{
		Fila->AddSlot().AutoWidth().VAlign(VAlign_Bottom).Padding(FMargin(10.f, 0.f, 0.f, 0.f))[ CrearHabilidad(i) ];
	}
	return Fila;
}

TSharedRef<SWidget> SHudFilo::CrearBordes()
{
	// Borde rojo: destello al recibir dano y un latido suave con poca vida.
	auto Fuerte = [this]()
	{
		const float Golpe = Kit.IsValid() ? Kit->DestelloDano() : 0.f;
		const float Poca = Jugando() && FraccionVida() <= 0.3f ? 0.13f + 0.06f * FMath::Sin(Reloj * 5.f) : 0.f;
		return FLinearColor(0.6f, 0.01f, 0.01f, FMath::Max(Golpe * 0.45f, Poca));
	};
	auto Nada = []() { return FLinearColor(0.6f, 0.01f, 0.01f, 0.f); };
	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left)[ SNew(SBox).WidthOverride(220.f)[ SNew(SDegradadoJE).Desde_Lambda(Fuerte).Hasta_Lambda(Nada) ] ]
		+ SOverlay::Slot().HAlign(HAlign_Right)[ SNew(SBox).WidthOverride(220.f)[ SNew(SDegradadoJE).Desde_Lambda(Nada).Hasta_Lambda(Fuerte) ] ]
		+ SOverlay::Slot().VAlign(VAlign_Top)[ SNew(SBox).HeightOverride(140.f)[ SNew(SDegradadoJE).Vertical(true).Desde_Lambda(Fuerte).Hasta_Lambda(Nada) ] ]
		+ SOverlay::Slot().VAlign(VAlign_Bottom)[ SNew(SBox).HeightOverride(140.f)[ SNew(SDegradadoJE).Vertical(true).Desde_Lambda(Nada).Hasta_Lambda(Fuerte) ] ];
}

TSharedRef<SWidget> SHudFilo::CrearMuerte()
{
	auto Aparece = [this]() { return Kit.IsValid() ? FMath::Clamp(Kit->TiempoCaido() / 0.6f, 0.f, 1.f) : 0.f; };
	return SNew(SBorder)
		.BorderImage(EstiloUI::Blanco())
		.BorderBackgroundColor_Lambda([Aparece]() { return FLinearColor(0.03f, 0.f, 0.f, 0.75f * Aparece()); })
		.ColorAndOpacity_Lambda([Aparece]() { return FLinearColor(1.f, 1.f, 1.f, Aparece()); })
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.Visibility_Lambda([this]() { return Kit.IsValid() && Kit->EstaMuerto() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ EstiloUI::Texto(TEXT("CAÍSTE"), 64, FLinearColor(1.f, 0.25f, 0.18f)) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 10.f, 0.f, 0.f))
			[
				SNew(STextBlock)
				.Font(EstiloUI::Letra(18, false))
				.ColorAndOpacity(EstiloUI::Claro)
				.Justification(ETextJustify::Center)
				.WrapTextAt(900.f)
				.Text_Lambda([this]() { return Kit.IsValid() ? FText::FromString(Kit->ResumenMuerte()) : FText::GetEmpty(); })
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 26.f, 0.f, 0.f))
			[
				EstiloUI::Texto(TEXT("Vuelves a la tienda..."), 15, EstiloUI::Suave, false)
			]
		];
}

void SHudFilo::AlGanar(UDatosObjetoJE* Objeto, int32 Copias)
{
	bObjetosSucios = true;
	if (!Objeto || !Avisos.IsValid())
	{
		return;
	}
	if (AvisosVivos.Num() >= 4)
	{
		Avisos->RemoveSlot(AvisosVivos[0].Widget.ToSharedRef());
		AvisosVivos.RemoveAt(0);
	}
	const FLinearColor Color = UDatosObjetoJE::ColorDeRareza(Objeto->Rareza);
	TSharedRef<SWidget> Aviso = SNew(SBox).WidthOverride(370.f)
		[
			SNew(SBorder)
			.BorderImage(EstiloUI::Redondo())
			.BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Oscuro, 0.88f))
			.Padding(FMargin(10.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SNew(SObjetoJE).Objeto(Objeto).Copias(Copias).Lado(52.f) ]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(FMargin(12.f, 0.f, 0.f, 0.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ EstiloUI::Texto(Objeto->Nombre.ToString(), 14, Color) ]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(Objeto->Descripcion).WrapTextAt(275.f).Font(EstiloUI::Letra(11, false)).ColorAndOpacity(EstiloUI::Suave)
					]
				]
			]
		];
	Avisos->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 8.f))[ Aviso ];
	FAvisoVivo& Nuevo = AvisosVivos.AddDefaulted_GetRef();
	Nuevo.Widget = Aviso;
}

void SHudFilo::RefrescarObjetos()
{
	bObjetosSucios = false;
	FilaObjetos->ClearChildren();
	const UComponentePartidaJE* P = Kit.IsValid() ? Kit->DatosPartida() : nullptr;
	const UComponenteEquipoJE* E = Kit.IsValid() ? Kit->DatosEquipo() : nullptr;
	if (P)
	{
		for (const TObjectPtr<UDatosObjetoJE>& O : P->Objetos())
		{
			FilaObjetos->AddSlot()[ SNew(SObjetoJE).Objeto(O.Get()).Copias(P->Copias(O.Get())).Lado(44.f) ];
		}
	}
	if (E)
	{
		for (const ERanuraEquipoJE R : RanurasHud)
		{
			if (UDatosEquipoJE* Pieza = E->EnRanura(R))
			{
				FilaObjetos->AddSlot()[ SNew(SObjetoJE).Objeto(Pieza).Lado(44.f) ];
			}
		}
	}
}

void SHudFilo::Tick(const FGeometry& Geometria, const double TiempoActual, const float Dt)
{
	SCompoundWidget::Tick(Geometria, TiempoActual, Dt);
	if (!Kit.IsValid())
	{
		return;
	}
	Reloj += Dt;

	const TArray<FHabilidadHudFilo> Antes = Habilidades;
	Kit->HabilidadesHud(Habilidades);
	for (int32 i = 0; i < Habilidades.Num(); ++i)
	{
		Destellos[i] = FMath::Max(0.f, Destellos[i] - Dt * 2.5f);
		if (Antes[i].Restante > 0.f && Habilidades[i].Restante <= 0.f && Habilidades[i].Espera > 2.f)
		{
			Destellos[i] = 1.f;
		}
	}

	RefrescoTeclas -= Dt;
	if (RefrescoTeclas <= 0.f)
	{
		RefrescoTeclas = 1.f;
		for (int32 i = 0; i < Habilidades.Num(); ++i)
		{
			TArray<FString> Partes;
			TeclasDeAccionJE(ControlDelKit(Kit.Get()), Habilidades[i].Accion, false).ParseIntoArray(Partes, TEXT(" / "));
			Teclas[i] = Partes.Num() > 0 ? Partes[0] : FString(TEXT("-"));
		}
	}

	const float V = FraccionVida();
	Rastro = V >= Rastro ? V : FMath::Max(V, FMath::FInterpTo(Rastro, V, Dt, 3.f) - Dt * 0.05f);

	if (bObjetosSucios)
	{
		RefrescarObjetos();
	}
	for (int32 i = AvisosVivos.Num() - 1; i >= 0; --i)
	{
		FAvisoVivo& A = AvisosVivos[i];
		A.Edad += Dt;
		A.Widget->SetRenderOpacity(FMath::Min(FMath::Clamp(A.Edad / 0.2f, 0.f, 1.f), FMath::Clamp((4.5f - A.Edad) / 0.5f, 0.f, 1.f)));
		if (A.Edad >= 4.5f)
		{
			Avisos->RemoveSlot(A.Widget.ToSharedRef());
			AvisosVivos.RemoveAt(i);
		}
	}

	// Tab (o Select en el mando) muestra el detalle mientras se mantiene; el juego sigue.
	const APlayerController* PC = ControlDelKit(Kit.Get());
	const bool bPide = Jugando() && (bForzarPanel || (PC && (PC->IsInputKeyDown(EKeys::Tab) || PC->IsInputKeyDown(EKeys::Gamepad_Special_Left))));
	if (bPide != bPanelAbierto)
	{
		bPanelAbierto = bPide;
		if (bPide)
		{
			LugarPanel->SetContent(SNew(SPanelObjetosJE, Kit.Get()));
		}
		else
		{
			LugarPanel->SetContent(SNullWidget::NullWidget);
		}
		LugarPanel->SetVisibility(bPide ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	}
}
