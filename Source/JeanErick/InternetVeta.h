#pragma once
#include "CoreMinimal.h"
class STextBlock;
namespace InternetVeta
{
	void Copiar(UWorld*);
	void Conectar(APlayerController*,TSharedRef<STextBlock>,bool,bool,const FString&,const FString&,int,bool);
#if !UE_BUILD_SHIPPING
	bool Probar();
#endif
}
