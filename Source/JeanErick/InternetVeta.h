#pragma once
#include "CoreMinimal.h"
class STextBlock;
namespace InternetVeta
{
	bool Esperando();
	const TCHAR* Indicacion(bool EN);
	void Copiar(UWorld*);
	void SalirDePatrulla();
	void Conectar(APlayerController*,TSharedRef<STextBlock>,bool,bool,const FString&,const FString&,int,bool);
#if !UE_BUILD_SHIPPING
	bool Probar();
#endif
}
