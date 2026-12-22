#pragma once
#include "CoreMinimal.h"

/** Apoyos de una criatura de varias patas. Cada pie se queda clavado en el suelo y solo se mueve cuando
 *  le toca dar el paso, alternando dos grupos. Trabaja en el mundo; quien la usa coloca los huesos. */
struct FPasoPatas
{
	struct FPie
	{
		FVector Apoyo=FVector::ZeroVector, Desde=FVector::ZeroVector, Punta=FVector::ZeroVector;
		float Paso=1.f, Altura=0.f;
	};
	TArray<FPie,TInlineAllocator<8>> Pies;
	FVector Anterior=FVector::ZeroVector, Ritmo=FVector::ZeroVector;
	bool bReplantar=true;

	void Medir(const FVector& Lugar,float Dt)
	{
		const FVector D=Lugar-Anterior;
		Anterior=Lugar;
		if(D.SizeSquared()>FMath::Square(Dt*3000.f+60.f)) bReplantar=true;
		const FVector V=Dt>1e-4f ? FVector(D.X,D.Y,0).GetClampedToMaxSize(Dt*1300.f)/Dt : FVector::ZeroVector;
		Ritmo=FMath::Lerp(Ritmo,V,1.f-FMath::Exp(-14.f*Dt));
	}
	/** Casillas: sitio natural de cada pie. Zancada: medio recorrido en cm. Piso devuelve la altura del suelo. */
	void Mover(float Dt,TConstArrayView<FVector> Casillas,TConstArrayView<uint8> Grupos,float Zancada,float Alto,TFunctionRef<float(const FVector&)> Piso)
	{
		if(Pies.Num()!=Casillas.Num()) { Pies.SetNum(Casillas.Num()); bReplantar=true; }
		const float V=float(Ritmo.Size());
		const float Tp=FMath::Clamp(2.f*Zancada/FMath::Max(V,1.f),.1f,.3f);
		const FVector Adelanto=(Ritmo*Tp*.5f).GetClampedToMaxSize(Zancada*1.15f);
		bool Ocupado[2]={false,false};
		for(int32 I=0;I<Pies.Num();++I) if(Pies[I].Paso<.7f) Ocupado[Grupos[I]&1]=true;
		for(int32 I=0;I<Pies.Num();++I)
		{
			FPie& P=Pies[I];
			const FVector& C=Casillas[I];
			const int32 G=Grupos[I]&1;
			if(bReplantar)
			{
				P.Apoyo=FVector(C.X,C.Y,Piso(C));
				P.Paso=1.f;
			}
			if(P.Paso>=1.f)
			{
				const float Atras=float(FVector::Dist2D(P.Apoyo,C));
				const float Umbral=V>25.f ? FMath::Max(Zancada*.4f,float(Adelanto.Size())*.85f) : Zancada*.45f;
				if((Atras>Umbral && FVector::Dist2D(P.Apoyo,C-Adelanto*.85f)<Atras+1.f && !Ocupado[1-G]) || Atras>Zancada*1.7f)
				{
					P.Desde=P.Apoyo;
					P.Paso=0.f;
					P.Altura=Piso(C+Adelanto*2);
					Ocupado[G]=true;
				}
			}
			P.Punta=P.Apoyo;
			if(P.Paso>=1.f) continue;
			const float Antes=P.Paso;
			P.Paso=FMath::Min(1.f,P.Paso+Dt/Tp);
			FVector Meta=C+Ritmo*(1.f-P.Paso)*Tp+Adelanto;
			if(Antes<.6f && P.Paso>=.6f) P.Altura=Piso(Meta);
			Meta.Z=P.Altura;
			P.Punta=FMath::Lerp(P.Desde,Meta,P.Paso*P.Paso*(3-2*P.Paso));
			P.Punta.Z+=Alto*(.6f+.4f*FMath::Min(1.f,V/260.f))*4*P.Paso*(1-P.Paso);
			if(P.Paso>=1.f) P.Apoyo=Meta;
		}
		bReplantar=false;
	}
};
