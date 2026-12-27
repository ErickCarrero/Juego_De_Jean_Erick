#include "DificultadJE.h"

#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> ElegidaJE(TEXT("je.Dificultad"),0,TEXT("0 Normal, 1 Dura (PRUEBA)"));

const FDificultadJE& DificultadJE::Actual()
{
	static const FDificultadJE Filas[]={
		//                                  vida  dano  aviso pausa resp. tiro  punt. vida/n dano/n olas
		{TEXT("Normal"),TEXT("Normal"),     1.f,  1.f,  1.f,  1.f,  1.1f, 1.f,  1.f,  .09f,  .04f,  30.f,17.f},
		// PRUEBA: cerca de como se jugaba antes del 27 de diciembre de 2026.
		{TEXT("Dura"),TEXT("Hard"),         1.45f,1.4f, .7f,  .4f,  0.f,  1.4f, 2.8f, .12f,  .055f, 23.f,12.f}};
	return Filas[FMath::Clamp(ElegidaJE.GetValueOnGameThread(),0,int32(UE_ARRAY_COUNT(Filas))-1)];
}
