#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Styling/SlateBrush.h"
#include "Sistema/EquipoJE.h"

namespace GuiaJE
{
	// Los widgets mantienen la referencia fuerte mientras están visibles.
	inline UTexture2D* Textura()
	{
		static TWeakObjectPtr<UTexture2D> Cache;
		if (!Cache.IsValid())
			Cache = FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Slate/Catalogo.png"));
		return Cache.Get();
	}

	inline int32 Celda(const UDatosObjetoJE* Objeto)
	{
		if (!Objeto) return INDEX_NONE;
		const FName Clave = Objeto->GetFName();
		static const FName Reliquias[] = {TEXT("PRUEBA_Botas"), TEXT("Veta_Micelio"),
			TEXT("PRUEBA_Afilador"), TEXT("PRUEBA_Reloj"), TEXT("PRUEBA_Resortes")};
		for (int32 I=0; I<UE_ARRAY_COUNT(Reliquias); ++I)
			if (Clave==Reliquias[I]) return I;
		if (Objeto->IsA<UDatosEquipoJE>())
			for (int32 I=0; I<UComponenteEquipoJE::TotalVeta; ++I)
				if (Objeto==UComponenteEquipoJE::PiezaVeta(I)) return 5+I;
		return INDEX_NONE;
	}

	inline void Preparar(FSlateBrush& B, UTexture2D* Tex, int32 I)
	{
		check(I>=0 && I<40);
		B.SetResourceObject(Tex);
		B.DrawAs=ESlateBrushDrawType::Image;
		B.ImageSize=FVector2f(64,64);
		B.SetUVRegion(FBox2f(FVector2f((I%8)/8.f,(I/8)/5.f),FVector2f((I%8+1)/8.f,(I/8+1)/5.f)));
	}
}
