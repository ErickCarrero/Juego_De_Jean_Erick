#include "CreativoPanel.h"

#include "CreativoJE.h"
#include "InterfazEstilo.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

static const FButtonStyle LimpioCreativo = FButtonStyle().SetNormal(FSlateNoResource()).SetHovered(FSlateNoResource()).SetPressed(FSlateNoResource())
	.SetDisabled(FSlateNoResource()).SetNormalPadding(0).SetPressedPadding(0);

#include "CreativoLista.inl"

bool SCreativoPanel::Encima(const FVector2D& Pantalla) const
{
	return Caja.IsValid() && Caja->GetTickSpaceGeometry().IsUnderLocation(Pantalla);
}

void SCreativoPanel::VerColocables()
{
	using namespace EstiloUI;
	ListaColocar->ClearChildren();
	const bool EN = IdiomaJE::Ingles();
	for (const FColocable& X : Colocables)
	{
		const FString Nombre = EN ? X.EN : X.ES;
		// Al buscar se mira en todos los grupos.
		if (Busca.IsEmpty() ? X.Grupo != Grupo : !Nombre.Contains(Busca)) continue;
		ListaColocar->AddSlot()[SNew(SButton).IsFocusable(false).ButtonStyle(&LimpioCreativo).ContentPadding(0)
			.OnClicked_Lambda([this, Ruta = FString(X.Ruta)]() { if (M.IsValid()) M->Colocar(Ruta); return FReply::Handled(); })
			[SNew(SBorder).BorderImage(RedondoChico()).BorderBackgroundColor(FLinearColor(.029f, .055f, .082f)).Padding(FMargin(9, 5))
				[SNew(STextBlock).Font(Letra(12)).ColorAndOpacity(Claro).Text(FText::FromString(Nombre))]]];
	}
}

void SCreativoPanel::VerVersiones(bool Si)
{
	using namespace EstiloUI;
	bVersiones = Si;
	ListaVersiones->ClearChildren();
	if (!Si || !M.IsValid()) return;
	const auto V = M->Versiones();
	if (!V.Num()) ListaVersiones->AddSlot().AutoHeight().Padding(4)[SNew(STextBlock).Font(Letra(11, false)).ColorAndOpacity(Suave)
		.Text(FText::FromString(IdiomaJE::Ingles() ? TEXT("No earlier designs yet.") : TEXT("Todavía no hay diseños anteriores.")))];
	for (int32 I = 0; I < FMath::Min(V.Num(), 12); ++I)
	{
		const FString Hora = V[I].Hora.ToString(IdiomaJE::Ingles() ? TEXT("%m/%d  %H:%M") : TEXT("%d/%m  %H:%M"));
		ListaVersiones->AddSlot().AutoHeight().Padding(2)[SNew(SButton).IsFocusable(false).ButtonStyle(&LimpioCreativo).ContentPadding(0)
			.OnClicked_Lambda([this, Archivo = V[I].Archivo]() { if (M.IsValid()) M->Restaurar(Archivo); VerVersiones(false); return FReply::Handled(); })
			[SNew(SBorder).BorderImage(RedondoChico()).BorderBackgroundColor(FLinearColor(.029f, .055f, .082f)).Padding(FMargin(10, 5))
				[SNew(STextBlock).Font(Letra(12)).ColorAndOpacity(Claro).Text(FText::FromString(Hora + TEXT("   ") + JE_FORMATO("%d cambios", "%d changes", V[I].Cambios)))]]];
	}
}

void SCreativoPanel::Construct(const FArguments&, UCreativoJE* Modo)
{
	using namespace EstiloUI;
	M = Modo;
	const auto I = M;
	const bool EN = IdiomaJE::Ingles();
	const FLinearColor Fondo(.008f, .016f, .029f, .94f), Fila(.029f, .055f, .082f, .96f), Sel(.027f, .16f, .172f), Luz(.055f, .103f, .146f);
	auto T = [EN](const TCHAR* ES, const TCHAR* US) { return FText::FromString(EN ? US : ES); };

	auto Bot = [&](TAttribute<FText> Nombre, TFunction<void()> Fn, TFunction<bool()> Si = nullptr)
	{
		auto B = SNew(SButton).ButtonStyle(&LimpioCreativo).ContentPadding(0).IsFocusable(false).HAlign(HAlign_Fill)
			.OnClicked_Lambda([I, Fn]() { if (I.IsValid()) Fn(); return FReply::Handled(); });
		TWeakPtr<SButton> W = B;
		B->SetContent(SNew(SBorder).BorderImage(RedondoChico()).Padding(FMargin(8, 6)).HAlign(HAlign_Center)
			.BorderBackgroundColor_Lambda([=]() { auto P = W.Pin(); return Si && Si() ? Sel : P && P->IsHovered() ? Luz : Fila; })
			[SNew(STextBlock).Font(Letra(12)).Text(Nombre).ColorAndOpacity_Lambda([=]() { return FSlateColor(Si && Si() ? Cian : Claro); })]);
		return B;
	};
	auto Lista = SNew(SVerticalBox);
	auto Seccion = [&](const TCHAR* ES, const TCHAR* US)
	{
		Lista->AddSlot().AutoHeight().Padding(2, 12, 0, 5)[SNew(STextBlock).Font(Titular(10, 125)).ColorAndOpacity(Suave).Text(T(ES, US).ToUpper())];
	};
	auto Fila3 = [&](TArray<TSharedRef<SWidget>> Botones)
	{
		auto H = SNew(SHorizontalBox);
		for (auto& B : Botones) H->AddSlot().FillWidth(1).Padding(2, 2)[B];
		Lista->AddSlot().AutoHeight()[H];
	};

	Lista->AddSlot().AutoHeight().Padding(2, 4)[SNew(STextBlock).Font(Letra(14)).ColorAndOpacity(Cian).AutoWrapText(true)
		.Text_Lambda([I]() { return I.IsValid() ? FText::FromString(I->Resumen()) : FText::GetEmpty(); })];
	Fila3({ Bot(T(TEXT("+   Colocar algo nuevo"), TEXT("+   Place something new")), [this]() { bColocar = !bColocar; }, [this]() { return bColocar; }) });
	auto Grupos = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4, 4));
	for (int32 G = 0; G < UE_ARRAY_COUNT(GruposColocarES); ++G)
		Grupos->AddSlot()[Bot(FText::FromString(EN ? GruposColocarEN[G] : GruposColocarES[G]), [this, G]() { Grupo = G; Busca.Reset(); VerColocables(); }, [this, G]() { return Busca.IsEmpty() && Grupo == G; })];
	Lista->AddSlot().AutoHeight()[SNew(SVerticalBox).Visibility_Lambda([this]() { return bColocar ? EVisibility::Visible : EVisibility::Collapsed; })
		+ SVerticalBox::Slot().AutoHeight().Padding(2, 4)[SNew(SEditableTextBox).Font(Letra(12, false)).HintText(T(TEXT("Buscar"), TEXT("Search")))
			.Text_Lambda([this]() { return FText::FromString(Busca); })
			.OnTextChanged_Lambda([this](const FText& X) { if (X.ToString() != Busca) { Busca = X.ToString(); VerColocables(); } })]
		+ SVerticalBox::Slot().AutoHeight().Padding(2, 2, 2, 8)[Grupos]
		+ SVerticalBox::Slot().AutoHeight().Padding(2, 0)[SAssignNew(ListaColocar, SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4, 4))]];
	VerColocables();
	Seccion(TEXT("Elegir  ·  V"), TEXT("Select  ·  V"));
	Fila3({ Bot(T(TEXT("Objeto"), TEXT("Object")), [I]() { I->bPieza = false; }, [I]() { return I.IsValid() && !I->bPieza; }),
		Bot(T(TEXT("Una pieza"), TEXT("Single piece")), [I]() { I->bPieza = true; }, [I]() { return I.IsValid() && I->bPieza; }) });
	Fila3({ Bot(T(TEXT("Sumar lo que toca  ·  F"), TEXT("Add touching parts  ·  F")), [I]() { I->Crecer(); }) });

	Seccion(TEXT("Cambiar"), TEXT("Change"));
	Fila3({ Bot(T(TEXT("Mover  G"), TEXT("Move  G")), [I]() { I->Cursor(false); I->Agarrar(); }, [I]() { return I.IsValid() && I->Agarrado(); }),
		Bot(T(TEXT("Copiar"), TEXT("Duplicate")), [I]() { I->Cursor(false); I->Duplicar(); }),
		Bot(T(TEXT("Quitar  X"), TEXT("Delete  X")), [I]() { I->Borrar(); }) });
	const TCHAR* EjesES[] = { TEXT("Volcar"), TEXT("Inclinar"), TEXT("Girar") };
	const TCHAR* EjesEN[] = { TEXT("Roll"), TEXT("Tilt"), TEXT("Turn") };
	for (int32 E : { 2, 0, 1 })
		Fila3({ Bot(FText::FromString(FString(TEXT("⟲  ")) + (EN ? EjesEN[E] : EjesES[E])), [I, E]() { I->EjeGiro = E; I->Girar(E, -I->PasoGiro); }),
			Bot(FText::FromString(FString(EN ? EjesEN[E] : EjesES[E]) + TEXT("  ⟳")), [I, E]() { I->EjeGiro = E; I->Girar(E, I->PasoGiro); }, [I, E]() { return I.IsValid() && I->EjeGiro == E; }) });
	Fila3({ Bot(T(TEXT("Más chico  −"), TEXT("Smaller  −")), [I]() { I->Escalar(1.f / 1.1f); }), Bot(T(TEXT("Más grande  +"), TEXT("Bigger  +")), [I]() { I->Escalar(1.1f); }) });
	Fila3({ Bot(T(TEXT("Enderezar"), TEXT("Straighten")), [I]() { I->Enderezar(); }), Bot(T(TEXT("Como era"), TEXT("Back to original")), [I]() { I->Original(); }) });

	Seccion(TEXT("Color"), TEXT("Color"));
	auto Paleta = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4, 4));
	for (const TCHAR* H : { TEXT("F2EFE6"), TEXT("9AA3A8"), TEXT("3B4248"), TEXT("15181B"), TEXT("7A4A2B"), TEXT("C98A4B"), TEXT("E8C547"), TEXT("E87D2F"), TEXT("C93A2E"),
		TEXT("D96A9B"), TEXT("7C4FB3"), TEXT("3E63C9"), TEXT("3FA9D6"), TEXT("36C2A1"), TEXT("4E9E4A"), TEXT("9CC24A") })
	{
		const FLinearColor C(FColor::FromHex(H));
		Paleta->AddSlot()[SNew(SButton).ButtonStyle(&LimpioCreativo).ContentPadding(0).IsFocusable(false)
			.OnClicked_Lambda([this, I, C]() { Hsv = C.LinearRGBToHSV(); if (I.IsValid()) I->Pintar(&C); return FReply::Handled(); })
			[SNew(SBox).WidthOverride(34).HeightOverride(26)[SNew(SBorder).BorderImage(RedondoChico()).BorderBackgroundColor(C)]]];
	}
	Lista->AddSlot().AutoHeight().Padding(2, 2)[Paleta];
	// Tono, intensidad y brillo; se pinta al soltar para no llenar el deshacer.
	auto Barra = [&](const TCHAR* ES, const TCHAR* US, float FLinearColor::* Canal, float Max)
	{
		auto Pintar = [this, I]() { const FLinearColor C = Hsv.HSVToLinearRGB(); if (I.IsValid()) I->Pintar(&C); };
		Lista->AddSlot().AutoHeight().Padding(2, 2)[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(84)[SNew(STextBlock).Font(Letra(11, false)).ColorAndOpacity(Suave).Text(T(ES, US))]]
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(SSlider).IsFocusable(false)
				.Value_Lambda([this, Canal, Max]() { return Hsv.*Canal / Max; })
				.SliderHandleColor_Lambda([this]() { return FSlateColor(Hsv.HSVToLinearRGB()); })
				.OnValueChanged_Lambda([this, Canal, Max](float V) { Hsv.*Canal = V * Max; })
				.OnMouseCaptureEnd_Lambda(Pintar)]];
	};
	Barra(TEXT("Tono"), TEXT("Hue"), &FLinearColor::R, 359.f);
	Barra(TEXT("Intensidad"), TEXT("Strength"), &FLinearColor::G, 1.f);
	Barra(TEXT("Brillo"), TEXT("Brightness"), &FLinearColor::B, 1.f);
	Fila3({ Bot(T(TEXT("Color original"), TEXT("Original color")), [I]() { I->Pintar(nullptr); }) });

	Seccion(TEXT("Al caminar"), TEXT("When walking"));
	auto Solido = [I](int32 V) { return [I, V]() { const FCambioJE* C = I.IsValid() ? I->Elegida() : nullptr; return C && C->Solido == V; }; };
	Fila3({ Bot(T(TEXT("Automático"), TEXT("Automatic")), [I]() { I->PonerSolido(-1); }, Solido(-1)),
		Bot(T(TEXT("Choca"), TEXT("Solid")), [I]() { I->PonerSolido(1); }, Solido(1)),
		Bot(T(TEXT("Se atraviesa"), TEXT("Walk-through")), [I]() { I->PonerSolido(0); }, Solido(0)) });
	Fila3({ Bot(T(TEXT("Elegir también paredes invisibles"), TEXT("Also select invisible walls")), [I]() { I->bInvisibles = !I->bInvisibles; }, [I]() { return I.IsValid() && I->bInvisibles; }) });

	Seccion(TEXT("Ajustar a la cuadrícula (cm)"), TEXT("Snap to grid (cm)"));
	TArray<TSharedRef<SWidget>> Pasos, Grados;
	for (int32 G : { 0, 5, 10, 25, 50, 100 })
		Pasos.Add(Bot(G ? FText::AsNumber(G) : T(TEXT("No"), TEXT("Off")), [I, G]() { I->Rejilla = G; }, [I, G]() { return I.IsValid() && I->Rejilla == G; }));
	Fila3(Pasos);
	for (int32 G : { 1, 5, 15, 45, 90 })
		Grados.Add(Bot(FText::FromString(FString::Printf(TEXT("%d°"), G)), [I, G]() { I->PasoGiro = G; }, [I, G]() { return I.IsValid() && I->PasoGiro == G; }));
	Fila3(Grados);

	Seccion(TEXT("Diseños anteriores"), TEXT("Earlier designs"));
	Fila3({ Bot(T(TEXT("Volver a uno guardado"), TEXT("Go back to a saved one")), [this]() { VerVersiones(!bVersiones); }, [this]() { return bVersiones; }) });
	Lista->AddSlot().AutoHeight()[SAssignNew(ListaVersiones, SVerticalBox)];

	// Publicar: siempre dos pasos, nunca solo.
	auto Publica = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(2)[SNew(SBox).Visibility_Lambda([this]() { return bConfirma ? EVisibility::Collapsed : EVisibility::Visible; })
			[Bot(TAttribute<FText>::CreateLambda([I, EN]() {
				if (!I.IsValid()) return FText::GetEmpty();
				if (I->Enviando()) return FText::FromString(I->EstadoEnvio());
				const int32 N = I->SinPublicar(false);
				return FText::FromString(N ? JE_FORMATO("Publicar en el juego  (%d)", "Put in the real game  (%d)", N) : FString(EN ? TEXT("The real game has this design") : TEXT("El juego ya tiene este diseño"))); }),
				[this, I]() { bConfirma = !I->Enviando() && I->SinPublicar(false) > 0; }, [I]() { return I.IsValid() && !I->Enviando() && I->SinPublicar(false) > 0; })]]
		+ SVerticalBox::Slot().AutoHeight().Padding(2)[SNew(SBorder).BorderImage(RedondoChico()).BorderBackgroundColor(FLinearColor(.12f, .06f, .015f)).Padding(10)
			.Visibility_Lambda([this]() { return bConfirma ? EVisibility::Visible : EVisibility::Collapsed; })
			[SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[SNew(STextBlock).Font(Letra(12)).ColorAndOpacity(Claro).AutoWrapText(true)
				.Text_Lambda([I]() { return FText::FromString(I.IsValid() ? JE_FORMATO("¿Poner estos %d cambios en el juego de verdad? Los verán todos los que juegan. Después puedes volver a un diseño anterior y publicarlo.",
					"Put these %d changes in the real game? Everyone who plays will see them. You can go back to an earlier design later and publish that.", I->SinPublicar(false)) : FString()); })]
			+ SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1).Padding(2)[Bot(T(TEXT("Sí, publicar"), TEXT("Yes, publish")), [this, I]() { bConfirma = false; I->Publicar(); }, []() { return true; })]
				+ SHorizontalBox::Slot().FillWidth(1).Padding(2)[Bot(T(TEXT("Cancelar"), TEXT("Cancel")), [this]() { bConfirma = false; })]]]]
		+ SVerticalBox::Slot().AutoHeight().Padding(4, 2)[SNew(STextBlock).Font(Letra(11, false)).ColorAndOpacity(Cian).AutoWrapText(true)
			.Text_Lambda([I]() { return I.IsValid() ? FText::FromString(I->EstadoEnvio()) : FText::GetEmpty(); })
			.Visibility_Lambda([I]() { return I.IsValid() && !I->Enviando() && !I->EstadoEnvio().IsEmpty() ? EVisibility::Visible : EVisibility::Collapsed; })];

	auto Contenido = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Font(Titular(14, 110)).ColorAndOpacity(Cian).Text(T(TEXT("MODO CREATIVO"), TEXT("CREATIVE MODE")))]
			+ SHorizontalBox::Slot().AutoWidth()[Bot(T(TEXT("F7  Salir"), TEXT("F7  Exit")), [I]() { I->PedirSalir(); })]]
		+ SVerticalBox::Slot().FillHeight(1).Padding(0, 8)[SNew(SScrollBox).ScrollBarThickness(FVector2D(5, 5)) + SScrollBox::Slot().Padding(0, 0, 8, 0)[Lista]]
		+ SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1).Padding(2)[Bot(T(TEXT("Deshacer"), TEXT("Undo")), [I]() { I->Deshacer(); }, [I]() { return I.IsValid() && I->HayDeshacer(); })]
			+ SHorizontalBox::Slot().FillWidth(1).Padding(2)[Bot(T(TEXT("Rehacer"), TEXT("Redo")), [I]() { I->Rehacer(); }, [I]() { return I.IsValid() && I->HayRehacer(); })]
			+ SHorizontalBox::Slot().FillWidth(1).Padding(2)[Bot(T(TEXT("Guardar"), TEXT("Save")), [I]() { I->Guardar(true); })]]
		+ SVerticalBox::Slot().AutoHeight()[Publica]
		+ SVerticalBox::Slot().AutoHeight().Padding(2, 6, 0, 0)[SNew(STextBlock).Font(Letra(11, false)).AutoWrapText(true)
			.ColorAndOpacity_Lambda([I]() { return FSlateColor(I.IsValid() && !I->Mensaje.IsEmpty() ? Cian : Suave); })
			.Text_Lambda([I]() {
				if (!I.IsValid()) return FText::GetEmpty();
				if (!I->Mensaje.IsEmpty()) return FText::FromString(I->Mensaje);
				FString S = JE_FORMATO("%d cambios. Se guarda solo en esta PC.", "%d changes. Saves by itself on this PC.", I->NumCambios());
				if (I->SinSitio()) S += TEXT(" ") + JE_FORMATO("%d no se aplican: su pieza cambió o ya no está.", "%d are skipped: their part changed or is gone.", I->SinSitio());
				return FText::FromString(S); })];

	auto Ayuda = SNew(STextBlock).Font(Letra(12, false)).ColorAndOpacity(Claro).Justification(ETextJustify::Center)
		.Text_Lambda([I, EN]() {
			if (!I.IsValid()) return FText::GetEmpty();
			if (I->Agarrado()) return FText::FromString(EN
				? TEXT("Look around to move it  ·  Wheel  Closer / farther  ·  R  Rotate  ·  T  Axis  ·  + −  Size\nClick  Place  ·  Right click  Cancel")
				: TEXT("Mira alrededor para moverlo  ·  Rueda  Acercar / alejar  ·  R  Girar  ·  T  Eje  ·  + −  Tamaño\nClic  Colocar  ·  Clic derecho  Cancelar"));
			return FText::FromString(EN
				? TEXT("WASD  Fly  ·  Space / Q  Up / down  ·  Shift  Fast  ·  Wheel  Speed  ·  L  Light  ·  Tab  Mouse and panel\nClick  Select  ·  Hold click  Drag  ·  Shift + click  Add  ·  R  Rotate  ·  Arrows  Nudge  ·  X  Delete  ·  Ctrl + D  Duplicate  ·  Ctrl + Z  Undo")
				: TEXT("WASD  Volar  ·  Espacio / Q  Subir / bajar  ·  Mayús  Rápido  ·  Rueda  Velocidad  ·  L  Luz  ·  Tab  Ratón y panel\nClic  Elegir  ·  Mantener clic  Arrastrar  ·  Mayús + clic  Sumar  ·  R  Girar  ·  Flechas  Empujar  ·  X  Quitar  ·  Ctrl + D  Copiar  ·  Ctrl + Z  Deshacer"));
		});

	SetVisibility(EVisibility::SelfHitTestInvisible);
	ChildSlot[SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(STextBlock).Font(Letra(20, false)).Text(FText::FromString(TEXT("+"))).ColorAndOpacity(Alfa(Claro, .85f))
			.Visibility_Lambda([I]() { return I.IsValid() && !I->ConCursor() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(20, 0, 400, 18)[SNew(SBorder).Visibility(EVisibility::HitTestInvisible)
			.BorderImage(RedondoChico()).BorderBackgroundColor(Alfa(Fondo, .78f)).Padding(FMargin(14, 8))[Ayuda]]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Fill).Padding(0, 18, 18, 18)[SAssignNew(Caja, SBox).WidthOverride(370)
			.Visibility_Lambda([I]() { return I.IsValid() && I->ConCursor() ? EVisibility::Visible : EVisibility::HitTestInvisible; })
			[SNew(SBorder).Padding(FMargin(14, 12)).BorderImage(Redondo()).BorderBackgroundColor(Fondo)
				.ColorAndOpacity_Lambda([I]() { return FLinearColor(1, 1, 1, I.IsValid() && I->ConCursor() ? 1.f : .75f); })[Contenido]]]];
}
