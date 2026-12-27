#include "PlanetaMinas.h"
#include "AudioJE.h"
#include "IdiomaJE.h"
#include "CarretillaJE.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

void APlanetaMinas::MontarAgujas()
{
	TArray<FVector> Palancas;
	auto Linea=[this](int I,int M,const TArray<FVector>& P)
	{
		for(int J=1;J<P.Num();++J)
			Rieles.Add(FTramoVia{P[J-1],P[J],I,M});
	};
	#include "RedVeta.inl"
	auto Pieza=[this](FString Nombre,FVector Lugar)
	{
		auto* Modelo=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Minas/SM_M_%s.SM_M_%s"),*Nombre,*Nombre));
		if(!Modelo) return static_cast<UStaticMeshComponent*>(nullptr);
		auto* Parte=NewObject<UStaticMeshComponent>(this);
		Parte->SetupAttachment(Raiz);
		Parte->SetStaticMesh(Modelo);
		Parte->SetRelativeLocation(Lugar);
		Parte->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Parte->SetCanEverAffectNavigation(false);
		Parte->SetCastShadow(false);
		Parte->RegisterComponent();
		Piezas3D.Add(Parte);
		return Parte;
	};
	for(int I=0;I<Palancas.Num();++I)
	{
		auto& A=Agujas.AddDefaulted_GetRef();
		A.Pos=Palancas[I];
		Pieza(TEXT("BancaVia"),A.Pos);
		A.Brazo=Pieza(TEXT("MandoVia"),A.Pos+FVector(0,0,58));
		for(int M=0;M<2;++M)
			A.Ruta[M]=Pieza(FString::Printf(TEXT("Aguja%d%d"),I,M),FVector::ZeroVector);
		SeleccionarVia(I,false);
	}
}

void APlanetaMinas::SeleccionarVia(int I,bool Alterna)
{
	auto& A=Agujas[I];
	A.Alterna=Alterna;
	for(int M=0;M<2;++M)
		if(A.Ruta[M].IsValid()) A.Ruta[M]->SetVisibility(M==int(Alterna));
}

void APlanetaMinas::AnimarPalancas(float Dt)
{
	for(auto& A:Agujas)
	{
		const float Fin=A.Alterna?39.f:-39.f;
		if(A.Angulo==Fin || !A.Brazo.IsValid()) continue;
		A.Angulo=FMath::FInterpConstantTo(A.Angulo,Fin,Dt,340.f);
		A.Brazo->SetRelativeRotation(FRotator(A.Angulo,0,0));
	}
}

bool APlanetaMinas::UsarPalanca(APawn* P,bool Usar,FString& Ayuda)
{
	static const TCHAR* Destinos[][2]={
		{TEXT("Puente"),TEXT("Descenso")},
		{TEXT("Descenso"),TEXT("Altos")},
		{TEXT("Descenso"),TEXT("Galería 5")},
		{TEXT("Descenso"),TEXT("Profundidades")},
		{TEXT("Descenso"),TEXT("Galería 8")},
		{TEXT("Descenso"),TEXT("Galería 10")},
		{TEXT("Gruta"),TEXT("Depósito")},
		{TEXT("Izquierda"),TEXT("Derecha")},
		{TEXT("Anillo"),TEXT("Ascenso")},
		{TEXT("Izquierda"),TEXT("Derecha")},
		{TEXT("Izquierda"),TEXT("Derecha")},
		{TEXT("Anillo"),TEXT("Descenso")},
		{TEXT("Izquierda"),TEXT("Derecha")},
		{TEXT("Izquierda"),TEXT("Derecha")},
		{TEXT("Anillo"),TEXT("Descenso")}};
	if(Agujas.Num()!=UE_ARRAY_COUNT(Destinos)) return false;
	const FVector L=GetActorTransform().InverseTransformPosition(P->GetActorLocation());
	for(int I=0;I<Agujas.Num();++I)
	{
		auto& A=Agujas[I];
		if(FVector::Dist(L,A.Pos+FVector(0,0,80))>355 || !A.Brazo.IsValid()) continue;
		FCollisionQueryParams Q(NAME_None,false,P);
		if(Carretilla.IsValid()) Q.AddIgnoredActor(Carretilla.Get());
		if(GetWorld()->LineTraceTestByChannel(P->GetActorLocation(),A.Brazo->GetComponentLocation(),ECC_Visibility,Q)) continue;
		bool Ocupada=false;
		if(Carretilla.IsValid())
		{
			const FVector V=GetActorTransform().InverseTransformPosition(Carretilla->GetActorLocation());
			for(const auto& T:Rieles)
				if(T.Id==I && T.Modo==int(A.Alterna) && FVector::Dist(V,FMath::ClosestPointOnSegment(V,T.A,T.B))<102)
					{ Ocupada=true; break; }
		}
		if(Usar && !Ocupada && FMath::Abs(A.Angulo)>=38.9f && HasAuthority())
		{
			SeleccionarVia(I,!A.Alterna);
			AudioJE::Mundo(this,TEXT("Via_Cambio"),A.Brazo->GetComponentLocation(),.48f);
		}
		const FString Accion=Ocupada ? IdiomaJE::Tr(TEXT("Despeja la aguja para cambiar")) :
			JE_FORMATO("[E] Cambiar a %s", "[E] Switch to %s",*IdiomaJE::Tr(Destinos[I][!A.Alterna]));
		Ayuda=JE_FORMATO("Vía: %s   ·   %s", "Track: %s   ·   %s",*IdiomaJE::Tr(Destinos[I][A.Alterna]),*Accion);
		return true;
	}
	return false;
}

// Proyectar los pies sobre una sección activa y avanzar sólo por extremos coincidentes.
// No saltar entre vías vecinas, ni entre pisos superpuestos.
bool APlanetaMinas::SeguirVia(FVector Pie,FVector Rumbo,float Avance,FVector& Punto,bool* FinDeVia) const
{
	if(FinDeVia) *FinDeVia=false;
	const auto& M=GetActorTransform();
	const FVector P=M.InverseTransformPosition(Pie);
	const FVector D=M.InverseTransformVectorNoScale(Rumbo).GetSafeNormal2D();
	const FTramoVia* Actual=nullptr;
	double Mejor=55*55;
	FVector Q=P,Fin=P;
	auto Activo=[this](const FTramoVia& T){return T.Id<0 || (Agujas.IsValidIndex(T.Id) && int(Agujas[T.Id].Alterna)==T.Modo);};
	for(const auto& T:Rieles)
	{
		if(!Activo(T)) continue;
		const FVector E=T.B-T.A;
		const double Dot=E.GetSafeNormal2D()|D;
		if(FMath::Abs(Dot)<.58) continue;
		const FVector X=FMath::ClosestPointOnSegment(P,T.A,T.B);
		const double Coste=FVector::DistSquared(P,X);
		if(Coste>=Mejor) continue;
		Mejor=Coste; Q=X; Actual=&T;
		Fin=(Dot*Avance>=0)?T.B:T.A;
	}
	if(!Actual) return false;
	double R=FMath::Abs(Avance);
	for(int J=0;J<16;++J)
	{
		const double L=FVector::Dist2D(Q,Fin);
		if(L>=R && L>0){ Q=FMath::Lerp(Q,Fin,R/L);break; }
		R-=L;Q=Fin;
		const FTramoVia* Proximo=nullptr;
		for(const auto& T:Rieles)
		{
			if(&T==Actual || !Activo(T)) continue;
			if(T.A.Equals(Q,.1)) Fin=T.B;
			else if(T.B.Equals(Q,.1)) Fin=T.A;
			else continue;
			Proximo=&T;break;
		}
		if(!Proximo)
		{
			if(FinDeVia) *FinDeVia=true;
			break;
		}
		Actual=Proximo;
	}
	Punto=M.TransformPosition(Q);
	return true;
}

uint32 APlanetaMinas::EstadoVias() const
{
	uint32 Estado=0;
	for(int I=0;I<Agujas.Num() && I<32;++I)
		if(Agujas[I].Alterna) Estado|=1u<<I;
	return Estado;
}

void APlanetaMinas::RecibirVias(uint32 Estado)
{
	for(int I=0;I<Agujas.Num() && I<32;++I)
		if(Agujas[I].Alterna!=bool(Estado & (1u<<I))) SeleccionarVia(I,!Agujas[I].Alterna);
}
