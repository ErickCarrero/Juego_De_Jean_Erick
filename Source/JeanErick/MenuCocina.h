#pragma once
#include "IdiomaJE.h"
// Una comanda compartida. Cada paso exige estación, fase y versión vigentes.
namespace CocinaJE
{
	struct FReceta { const TCHAR* ES; const TCHAR* EN; int Hongo,Huevo,Precio; int Brasa=0; const TCHAR* Paso=nullptr; const TCHAR* Step=nullptr; };
	inline constexpr FReceta Menu[]={
		{TEXT("Brillo azul"),TEXT("Blue glow"),1,0,85},
		{TEXT("Malteada solar"),TEXT("Solar shake"),0,1,155},
		{TEXT("Eclipse doble"),TEXT("Double eclipse"),1,1,240}, // solo pedidos ya preparados en VETA2
		{TEXT("Sol de brasa"),TEXT("Ember shake"),0,0,125,1},
		{TEXT("Crema de polilla"),TEXT("Moth soup"),1,0,145,0,TEXT("Remover"),TEXT("Stir")},
		{TEXT("Tortilla acechador"),TEXT("Stalker omelet"),0,1,225,0,TEXT("Voltear"),TEXT("Flip")},
		{TEXT("Asado fundidor"),TEXT("Smelter roast"),0,0,185,1,TEXT("Sellar"),TEXT("Sear")}
	};
	inline constexpr int SiguientePedido[]={4,5,0,6,1,3,0};
	inline constexpr const TCHAR* Clientes[]={TEXT("Lía"),TEXT("Taro"),TEXT("Nela"),TEXT("Kai"),TEXT("Uma"),TEXT("Sol")};
inline FString Carta(int Receta,int Servidos,int FaseCocina,int SegundosCocina,FIntPoint Hongos,FIntPoint Huevos,FIntPoint Brasas)
{
	const auto& R=CocinaJE::Menu[Receta];
	const bool EN=IdiomaJE::Ingles();
	const FString Titulo=FString::Printf(TEXT("%s #%d · %s · %d cr"),CocinaJE::Clientes[Receta==2?0:Receta>2?Receta-1:Receta],Servidos+1,EN?R.EN:R.ES,R.Precio);
	if(R.Paso)
	{
		if(FaseCocina==1) return Titulo+(EN?TEXT("\nStart the stove"):TEXT("\nEnciende la estufa"));
		if(FaseCocina==2 || FaseCocina==5) return Titulo+FString::Printf(TEXT("\n%s · %d s"),EN?TEXT("Cooking"):TEXT("Cocinando"),SegundosCocina);
		if(FaseCocina==4) return Titulo+TEXT("\n")+(EN?R.Step:R.Paso);
		if(FaseCocina==6) return Titulo+(EN?TEXT("\nPlate at stove"):TEXT("\nEmplata en la estufa"));
	}
	if(FaseCocina==1) return Titulo+(EN?TEXT("\nReady for blender"):TEXT("\nPreparado · Ve a licuadora"));
	if(FaseCocina==2) return Titulo+FString::Printf(TEXT("\n%s · %d s"),EN?TEXT("Blending"):TEXT("Licuando"),SegundosCocina);
	if(FaseCocina==3) return Titulo+(EN?TEXT("\nServe at SALES"):TEXT("\nSirve en VENTAS"));
	FString Necesita;
	if(R.Brasa) Necesita=FString::Printf(TEXT("%s %d/1"),EN?TEXT("Ember"):TEXT("Brasa"),Brasas.X+Brasas.Y);
	if(R.Hongo) Necesita=FString::Printf(TEXT("%s %d/%d"),EN?TEXT("Mushroom"):TEXT("Hongo"),Hongos.X+Hongos.Y,R.Hongo);
	if(R.Huevo)
	{
		if(!Necesita.IsEmpty()) Necesita+=TEXT(" · ");
		Necesita+=FString::Printf(TEXT("%s %d/%d"),EN?TEXT("Egg"):TEXT("Huevo"),Huevos.X+Huevos.Y,R.Huevo);
	}
	return Titulo+TEXT("\n")+(R.Paso?(EN?TEXT("Prep · "):TEXT("Preparar · ")):(EN?TEXT("Blend · "):TEXT("Licuar · ")))+Necesita;
}
}
