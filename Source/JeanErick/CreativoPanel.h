// Pantalla del modo creativo: panel a la derecha, mira y ayuda de teclas.
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UCreativoJE;

class SCreativoPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCreativoPanel) {}
	SLATE_END_ARGS()
	void Construct(const FArguments& Args, UCreativoJE* Modo);
	/** El raton esta sobre el panel, no sobre el mundo. */
	bool Encima(const FVector2D& Pantalla) const;
private:
	TWeakObjectPtr<UCreativoJE> M;
	TSharedPtr<SWidget> Caja;
	void VerVersiones(bool Si);
	void VerColocables();
	bool bColocar = false;
	int32 Grupo = 0;
	FString Busca;
	TSharedPtr<class SWrapBox> ListaColocar;
	bool bConfirma = false, bVersiones = false;
	TSharedPtr<class SVerticalBox> ListaVersiones;
	FLinearColor Hsv = FLinearColor(0.f, .6f, .7f);
};
