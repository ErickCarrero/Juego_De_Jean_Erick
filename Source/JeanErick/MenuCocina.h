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
	// Cada ciclo trae otra ronda. Todas pasan una vez por cada plato y dejan ver la fila completa sin guardar nada extra.
	inline constexpr int Rondas[][7]={{4,5,0,6,1,3,0},{5,6,0,1,3,4,0},{6,4,0,0,3,1,5},{1,6,0,0,5,3,4}};
	inline constexpr int Siguiente(int Plato,int Ciclo){ return Rondas[FMath::Max(0,Ciclo-1)%UE_ARRAY_COUNT(Rondas)][Plato]; }
	// Meta del ciclo: 300, 500, 750, 1050… La misma para el juego individual y la patrulla.
	inline constexpr int MetaDeCiclo(int Inicial,int Ciclo)
	{
		const int64 N=FMath::Clamp(Ciclo,1,190)-1;
		return int(FMath::Min<int64>(1000000,Inicial+N*150+25*N*(N+1)));
	}
	// La patrulla solo guarda la meta. El ciclo se deduce y las metas antiguas entran en el tramo que les toca.
	inline constexpr int CicloDeMeta(int Inicial,int Meta)
	{
		int C=1;
		while(C<190 && MetaDeCiclo(Inicial,C+1)<=Meta) ++C;
		return C;
	}
	static_assert(MetaDeCiclo(300,1)==300 && MetaDeCiclo(300,2)==500 && MetaDeCiclo(300,3)==750 && CicloDeMeta(300,750)==3);
	/** Quién pidió cada plato, según las visitas que hacen fila. Vacío: el cliente de siempre. */
	inline const TCHAR* Pidio[7]={};
	inline constexpr const TCHAR* Clientes[]={TEXT("Lía"),TEXT("Taro"),TEXT("Nela"),TEXT("Kai"),TEXT("Uma"),TEXT("Sol")};
// Décimas de segundo de cada cliente. El reloj de propina solo corre en la cabecera.
inline constexpr int EnCaja=150;
// Tras dos minutos sin que nadie empiece su plato, el cliente se marcha.
inline constexpr int Paciencia=EnCaja+1200;
// HayGente: alguien espera en la puerta. Solo entra uno por vez, así que el puesto siguiente aguarda otro cuadro.
inline void Avanzar(FIntVector& Fila,float& Fraccion,float Dt,bool Abierta,bool HayGente=true)
{
	Fraccion+=Dt*10;
	const int Pasos=FMath::FloorToInt(Fraccion);
	Fraccion-=Pasos;
	for(int I=0;I<3;++I)
	{
		if(Fila[I]>0) Fila[I]=FMath::Min(Fila[I]+Pasos,I==0?EnCaja+1200:EnCaja-6*I);
		else if(Abierta && HayGente && (I==0 || Fila[I-1]>=45)) Fila[I]=1;
	}
}
inline void Despachar(FIntVector& Fila)
{
	Fila=FIntVector(Fila.Y,Fila.Z,0);
}
inline constexpr int Porcentaje(int Edad)
{
	const int Espera=Edad-EnCaja;
	return Espera<450?20:Espera<750?10:Espera<1200?5:0;
}
static_assert(Porcentaje(EnCaja)==20 && Porcentaje(EnCaja+449)==20 && Porcentaje(EnCaja+450)==10);
static_assert(Porcentaje(EnCaja+749)==10 && Porcentaje(EnCaja+750)==5 && Porcentaje(EnCaja+1200)==0);
inline int Propina(int Plato,int Edad)
{
	return Edad<EnCaja?0:(Menu[Plato].Precio*Porcentaje(Edad)+50)/100;
}
inline FString Estado(const FIntVector& Fila,int Plato)
{
	const bool EN=IdiomaJE::Ingles();
	if(Fila.X<15) return EN?TEXT("Waiting for customers"):TEXT("Esperando clientes");
	const int N=1+int(Fila.Y>=15)+int(Fila.Z>=15);
	const int P=Porcentaje(Fila.X);
	FString S=FString::Printf(TEXT("%s %d · "),EN?TEXT("Queue"):TEXT("Fila"),N);
	if(Fila.X<EnCaja) return S+(EN?TEXT("Walking to sales"):TEXT("Va a Ventas"));
	S+=FString::Printf(TEXT("%s +%d cr"),EN?TEXT("Tip"):TEXT("Propina"),Propina(Plato,Fila.X));
	if(!P && Fila.X>=Paciencia) return S;
	if(P) S+=FString::Printf(TEXT(" · %ds"),(EnCaja+(P==20?450:P==10?750:1200)-Fila.X+9)/10);
	return S;
}
static_assert(UE_ARRAY_COUNT(Menu)==UE_ARRAY_COUNT(Rondas[0]));
// Lista de la compra para la expedición: lo que piden los próximos tres clientes frente a lo que ya hay.
// Tengo lleva hongos, huevos y brasas. Devuelve true si no falta nada.
inline bool Compras(int Plato,int Ciclo,bool EnMarcha,const FIntVector& Tengo,FString& Texto)
{
	const bool EN=IdiomaJE::Ingles();
	FIntVector Pide(0,0,0);
	if(EnMarcha) Plato=Siguiente(Plato,Ciclo);
	for(int I=0;I<3;++I,Plato=Siguiente(Plato,Ciclo)) Pide+=FIntVector(Menu[Plato].Hongo,Menu[Plato].Huevo,Menu[Plato].Brasa);
	const TCHAR* Nombres[]={EN?TEXT("Mushroom"):TEXT("Hongo"),EN?TEXT("Bug egg"):TEXT("Huevo de bicho"),EN?TEXT("Ember"):TEXT("Brasa")};
	Texto=EN?TEXT("Next orders"):TEXT("Próximos pedidos");
	bool Listo=true;
	for(int I=0;I<3;++I)
		if(Pide[I])
		{
			Texto+=FString::Printf(TEXT(" · %s %d/%d"),Nombres[I],FMath::Min(Tengo[I],Pide[I]),Pide[I]);
			Listo&=Tengo[I]>=Pide[I];
		}
	return Listo;
}
// Mismo alcance en local y en red. En la unión de dos encimeras gana la más cercana.
template<class TPosicion>
inline int Estacion(const FVector& Jugador,TPosicion Posicion)
{
	double Mejor=237.*237.;
	int Id=0;
	for(int I=1;I<=3;++I)
	{
		const double D=(Jugador-Posicion(I)).SizeSquared();
		if(D<Mejor) { Mejor=D; Id=I; }
	}
	return Id;
}

inline FString Proveedor(const FReceta& R)
{
	const bool EN=IdiomaJE::Ingles();
	if(R.Hongo) return EN?TEXT("Nadir · Hunt a Moth"):TEXT("Nadir · Caza una Polilla");
	if(R.Huevo) return EN?TEXT("Nadir · Hunt a Stalker"):TEXT("Nadir · Caza un Acechador");
	return EN?TEXT("Nadir · Hunt a Smelter"):TEXT("Nadir · Caza un Fundidor");
}

inline FString Alternativa(int Plato,int Ciclo,FIntPoint H,FIntPoint V,FIntPoint B)
{
	const auto& Proxima=Menu[Siguiente(Plato,Ciclo)];
	const bool Hay=H.X+H.Y>=Proxima.Hongo && V.X+V.Y>=Proxima.Huevo && B.X+B.Y>=Proxima.Brasa;
	const bool EN=IdiomaJE::Ingles();
	return FString(EN?TEXT("[Y] Skip to "):TEXT("[Y] Pasar a "))+ (EN?Proxima.EN:Proxima.ES)
		+(Hay?(EN?TEXT(" · In stock"):TEXT(" · Disponible")):(EN?TEXT(" · Missing ingredients"):TEXT(" · Sin ingredientes")));
}

inline FString Carta(int Receta,int Servidos,int FaseCocina,int SegundosCocina,FIntPoint Hongos,FIntPoint Huevos,FIntPoint Brasas)
{
	const auto& R=CocinaJE::Menu[Receta];
	const bool EN=IdiomaJE::Ingles();
	const FString Titulo=FString::Printf(TEXT("%s #%d · %s · %d cr"),Pidio[Receta]?Pidio[Receta]:CocinaJE::Clientes[Receta==2?0:Receta>2?Receta-1:Receta],Servidos+1,EN?R.EN:R.ES,R.Precio);
	// Cada número es una acción. Los tiempos de cocción anuncian la acción que viene.
	auto Paso=[&](int N,const FString& Accion)->FString
	{
		return Titulo+FString::Printf(TEXT("\n%d/%d  %s"),N,R.Paso?5:2,*Accion);
	};
	if(FaseCocina==3) return Paso(R.Paso?5:2,EN?TEXT("Serve at SALES"):TEXT("Sirve en VENTAS"));
	if(R.Paso)
	{
		const TCHAR* Accion=EN?R.Step:R.Paso;
		const TCHAR* Plato=EN?TEXT("Plate"):TEXT("Emplatar");
		if(FaseCocina==1) return Paso(2,EN?TEXT("Stove · Light burner"):TEXT("Estufa · Encender"));
		if(FaseCocina==2 || FaseCocina==5)
			return Paso(FaseCocina==2?3:4,FString::Printf(TEXT("%s %d s  >  %s"),EN?TEXT("Heat"):TEXT("Fuego"),SegundosCocina,FaseCocina==2?Accion:Plato));
		if(FaseCocina==4 || FaseCocina==6)
			return Paso(FaseCocina==4?3:4,FString(EN?TEXT("Stove · "):TEXT("Estufa · "))+(FaseCocina==4?Accion:Plato));
	}
	if(FaseCocina==1) return Paso(1,EN?TEXT("Go to blender"):TEXT("Ve a la licuadora"));
	if(FaseCocina==2) return Paso(1,FString::Printf(TEXT("%s · %d s"),EN?TEXT("Blending"):TEXT("Licuando"),SegundosCocina));
	FString Necesita;
	if(R.Brasa) Necesita=FString::Printf(TEXT("%s %d/1"),EN?TEXT("Ember"):TEXT("Brasa"),Brasas.X+Brasas.Y);
	if(R.Hongo) Necesita=FString::Printf(TEXT("%s %d/%d"),EN?TEXT("Mushroom"):TEXT("Hongo"),Hongos.X+Hongos.Y,R.Hongo);
	if(R.Huevo)
	{
		if(!Necesita.IsEmpty()) Necesita+=TEXT(" · ");
		Necesita+=FString::Printf(TEXT("%s %d/%d"),EN?TEXT("Egg"):TEXT("Huevo"),Huevos.X+Huevos.Y,R.Huevo);
	}
	const bool Hay=Hongos.X+Hongos.Y>=R.Hongo && Huevos.X+Huevos.Y>=R.Huevo && Brasas.X+Brasas.Y>=R.Brasa;
	if(!Hay) return Titulo+TEXT("\n")+(EN?TEXT("Missing · "):TEXT("Falta · "))+Necesita+TEXT("\n")+Proveedor(R);
	return Paso(1,FString(R.Paso?(EN?TEXT("Prep"):TEXT("Preparar")):(EN?TEXT("Blender"):TEXT("Licuar")))+TEXT(" · ")+Necesita);
}
}
