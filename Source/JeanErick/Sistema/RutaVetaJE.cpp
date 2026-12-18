#include "EnemigoJE.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"

// La mina se monta en ejecución. Sólo se busca una ruta cuando falla el tramo directo.
// El barrido de movimiento sigue siendo la autoridad para el desplazamiento real.
struct FRutaVetaJE
{
	struct FNodo
	{
		FVector Punto;
		FIntPoint Celda;
		float Coste;
		float Prioridad;
		int32 Padre;
		bool Cerrado=false;
	};
	TArray<FNodo> Nodos;
	TMap<FIntPoint,int32> Indices;
	TArray<FVector> Camino;
	FVector Meta=FVector::ZeroVector;
	float Revisar=0.f;
	float Reintentar=0.f;
	int32 Expandidos=0;
	void LimpiarBusqueda()
	{
		Nodos.Reset();
		Indices.Reset();
		Expandidos=0;
	}
	void Reiniciar(FVector Nueva)
	{
		LimpiarBusqueda();
		Camino.Reset();
		Meta=Nueva;
		Revisar=Reintentar=0;
	}
};

// Proyectar en pasos cortos evita elegir el piso de abajo al bordear el pozo.
// La altura del destino puede ser la del centro de la cápsula del jugador.
bool AEnemigoJE::TramoVeta(FVector Desde,FVector Hasta,FVector& Final) const
{
	const bool Aire=EsVoladorVeta();
	const float Radio=CapsulaCuerpo->GetScaledCapsuleRadius();
	const float Mitad=CapsulaCuerpo->GetScaledCapsuleHalfHeight();
	const FCollisionShape Cuerpo=FCollisionShape::MakeCapsule(Radio,FMath::Max(Radio,Mitad-6.f));
	const FVector Eje(0,0,Aire ? Mitad : Mitad+6.f);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RutaVeta),false,this);
	const int32 N=Aire ? 1 : FMath::Max(1,FMath::CeilToInt(FVector::Dist2D(Desde,Hasta)/32.));
	const FVector Paso=FVector(Hasta.X-Desde.X,Hasta.Y-Desde.Y,0)/N;
	const FVector Frente=Paso.GetSafeNormal2D();
	const FVector Lado(-Frente.Y,Frente.X,0);
	Final=Desde;
	for(int32 I=0;I<N;++I)
	{
		FVector P=Final+Paso;
		if(!Aire)
		{
			FHitResult Suelo;
			if(!GetWorld()->LineTraceSingleByChannel(Suelo,P+FVector(0,0,26),P-FVector(0,0,35),ECC_Visibility,Q)
				|| Suelo.ImpactNormal.Z<.71f || Suelo.bStartPenetrating) return false;
			P.Z=Suelo.ImpactPoint.Z;
			// El punto central puede rozar una esquina y dejar la siguiente pisada en vacío.
			// Reservar apoyo lateral y muestrear también el primer medio paso al girar.
			auto HayApoyo=[&](FVector Pie)
			{
				return GetWorld()->LineTraceTestByChannel(Pie+FVector(0,0,20),Pie-FVector(0,0,29),ECC_Visibility,Q);
			};
			if((I==0 && !HayApoyo((Final+P)*.5)) ||
				!HayApoyo(P+Lado*(Radio*.35)) || !HayApoyo(P-Lado*(Radio*.35))) return false;
		}
		if(GetWorld()->SweepTestByChannel(Final+Eje,P+Eje,FQuat::Identity,ECC_Visibility,Cuerpo,Q)) return false;
		Final=P;
	}
	return true;
}

FVector AEnemigoJE::RumboVeta(FVector Destino,FVector Directo)
{
	if(!bFaunaLocal) return Directo;
	if(!RutaVeta) RutaVeta=MakeShared<FRutaVetaJE>();
	FRutaVetaJE& R=*RutaVeta;
	const FVector Aqui=GetActorLocation();
	if(FVector::DistSquared2D(Destino,R.Meta)>FMath::Square(130.) ||
		(!R.Camino.IsEmpty() && FVector::Dist2D(Aqui,R.Camino.Last())>370.) ||
		(!R.Nodos.IsEmpty() && FVector::Dist2D(Aqui,R.Nodos[0].Punto)>65.))
		R.Reiniciar(Destino);
	if(Tiempo<R.Reintentar) return FVector::ZeroVector;
	FVector Fin;
	while(!R.Camino.IsEmpty() && FVector::Dist2D(Aqui,R.Camino.Last())<10.)
	{
		R.Camino.Pop(EAllowShrinking::No);
		R.Revisar=0;
	}
	if(R.Nodos.IsEmpty() && Tiempo>=R.Revisar)
	{
		R.Revisar=Tiempo+.14f;
		const FVector Proyeccion=FVector(Destino.X-Aqui.X,Destino.Y-Aqui.Y,0).GetClampedToMaxSize(220.);
		if(R.Camino.IsEmpty() && TramoVeta(Aqui,Aqui+Proyeccion,Fin))
		{
			R.Meta=Destino;
			return Directo;
		}
		if(!R.Camino.IsEmpty())
		{
			// Acortar giros sólo si cabe el cuerpo entero. Volver a validar puertas móviles.
			for(int32 I=FMath::Max(0,R.Camino.Num()-4); I<R.Camino.Num(); ++I)
			{
				if(TramoVeta(Aqui,R.Camino[I],Fin))
				{
					R.Camino.SetNum(I+1,EAllowShrinking::No);
					return (R.Camino.Last()-Aqui).GetSafeNormal2D();
				}
			}
		}
		R.Reiniciar(Destino);
		R.Nodos.Add(FRutaVetaJE::FNodo{Aqui,FIntPoint::ZeroValue,0,0,INDEX_NONE});
		R.Indices.Add(FIntPoint::ZeroValue,0);
	}
	if(!R.Camino.IsEmpty()) return (R.Camino.Last()-Aqui).GetSafeNormal2D();
	if(R.Nodos.IsEmpty()) return Directo;

	// A* local incremental. Limitar el trabajo del grupo además del de cada criatura.
	static uint64 Cuadro=0;
	static int32 Presupuesto=0;
	if(Cuadro!=GFrameCounter){ Cuadro=GFrameCounter; Presupuesto=24; }
	for(int32 Turno=0;Turno<5 && Presupuesto>0;++Turno)
	{
		--Presupuesto;
		int32 IndiceRuta=INDEX_NONE;
		for(int32 I=0;I<R.Nodos.Num();++I)
			if(!R.Nodos[I].Cerrado && (IndiceRuta==INDEX_NONE || R.Nodos[I].Prioridad<R.Nodos[IndiceRuta].Prioridad)) IndiceRuta=I;
		if(IndiceRuta==INDEX_NONE || ++R.Expandidos>240)
		{
			R.Reiniciar(Destino);
			R.Reintentar=Tiempo+.8f+.03f*(GetUniqueID()%11);
			return FVector::ZeroVector;
		}
		R.Nodos[IndiceRuta].Cerrado=true;
		const auto Nodo=R.Nodos[IndiceRuta];
		const double Falta=FVector::Dist2D(Nodo.Punto,R.Meta);
		if(IndiceRuta!=0 && (Falta<46. || (Falta<450. && TramoVeta(Nodo.Punto,R.Meta,Fin)) ||
			(Falta+380.<FVector::Dist2D(Aqui,R.Meta) && TramoVeta(Nodo.Punto,Nodo.Punto+(R.Meta-Nodo.Punto).GetSafeNormal2D()*215.,Fin))))
		{
			for(int32 I=IndiceRuta;I>0;I=R.Nodos[I].Padre) R.Camino.Add(R.Nodos[I].Punto);
			R.LimpiarBusqueda();
			R.Revisar=0;
			return (R.Camino.Last()-Aqui).GetSafeNormal2D();
		}
		for(int32 X=-1;X<=1;++X) for(int32 Y=-1;Y<=1;++Y)
		{
			if(X==0 && Y==0) continue;
			const FIntPoint Celda=Nodo.Celda+FIntPoint(X,Y);
			const float Coste=Nodo.Coste+(X && Y ? 90.51f : 64.f);
			const int32* Viejo=R.Indices.Find(Celda);
			if(Viejo && (R.Nodos[*Viejo].Cerrado || R.Nodos[*Viejo].Coste<=Coste)) continue;
			if(!TramoVeta(Nodo.Punto,Nodo.Punto+FVector(X*64,Y*64,0),Fin)) continue;
			const float Prioridad=Coste+float(FVector::Dist2D(Fin,R.Meta));
			const FRutaVetaJE::FNodo Nuevo{Fin,Celda,Coste,Prioridad,IndiceRuta};
			if(Viejo) R.Nodos[*Viejo]=Nuevo;
			else R.Indices.Add(Celda,R.Nodos.Add(Nuevo));
		}
	}
	return FVector::ZeroVector;
}
