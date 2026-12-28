#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"

// Mismo espacio de personaje para la partida y el visor de selección.
namespace ArcoVisualJE
{
	// El mango cruza la palma, el lomo mira hacia los dedos y la cuerda hacia el codo, por la cara interna del brazo.
	// Sale de los nudillos de la mano izquierda y es rígido con ella: el arco no se separa del puño en ninguna pose.
	struct FPalma
	{
		FVector Dedos, Pulgar, Palma;
		FPalma(FVector Indice,FVector Medio,FVector Menique)
		{
			Dedos=Medio.GetSafeNormal(UE_SMALL_NUMBER,FVector::ForwardVector);
			Pulgar=FVector::VectorPlaneProject(Indice-Menique,Dedos).GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector);
			Palma=Pulgar^Dedos;
		}
		// Arco en el espacio de la mano: X hacia el blanco, Z hacia la pala superior.
		FTransform Agarre() const
		{
			constexpr double Cruce=12.*UE_DOUBLE_PI/180., Interior=20.*UE_DOUBLE_PI/180.;
			const FVector Eje=Pulgar*FMath::Cos(Cruce)+Dedos*FMath::Sin(Cruce);
			return FTransform(FRotationMatrix::MakeFromZX(Eje,Dedos*FMath::Cos(Interior)-Palma*FMath::Sin(Interior)).ToQuat(),Dedos*7.4+Palma*3.2);
		}
	};

	// Arco en el mundo según la mano ya colocada.
	inline FTransform EnMano(const USkeletalMeshComponent& M)
	{
		const FTransform Mano=M.GetSocketTransform(TEXT("hand_l"));
		auto Local=[&](const TCHAR* H) { return Mano.InverseTransformPosition(M.GetSocketLocation(H)); };
		return FPalma(Local(TEXT("index_01_l")),Local(TEXT("middle_01_l")),Local(TEXT("pinky_01_l"))).Agarre()*Mano;
	}

	inline FVector Empunadura(const USkeletalMeshComponent& M) { return EnMano(M).GetLocation(); }

	/**
	 * Coloca el brazo izquierdo de Archer para llevar el arco. Espacio de la malla: +Y al frente, +X a su izquierda.
	 * Pose da el hueso sin tocar, Actual incluye los cambios previos, Escribir guarda y Ref es el reposo local.
	 * Porte sujeta el brazo junto a la cadera al andar, Mano cierra la muñeca sobre el arco y Dedos cierra el puño.
	 */
	template<class TPose,class TActual,class TRef,class TEscribir>
	void Sujetar(TPose Pose,TActual Actual,TRef Ref,TEscribir Escribir,double Porte,double Mano,double Dedos,
		double Paso=0.,double Arrastre=0.,double Respirar=0.)
	{
		FTransform S=Actual(TEXT("upperarm_l")), C=Actual(TEXT("lowerarm_l")), M=Actual(TEXT("hand_l"));
		const FTransform M0=Pose(TEXT("hand_l")), C0=Pose(TEXT("lowerarm_l"));
		bool bBrazo=false;
		if(Porte>.001)
		{
			const FVector O=S.GetLocation(), U=C.GetLocation()-O, V=M.GetLocation()-C.GetLocation();
			const double A=U.Size(), B=V.Size();
			// Péndulo desde el hombro. La mano sube al final del arco, sin estirar el codo.
			const double Angulo=FMath::DegreesToRadians(30.*Paso+2.8*Respirar);
			const FVector Reposo(27,21,-40);
			const FVector DestinoMano=FQuat(FVector::ForwardVector,Angulo).RotateVector(Reposo);
			const FVector Meta=FMath::Lerp(M.GetLocation(),O+DestinoMano,Porte)-O;
			if(A>1. && B>1. && Meta.Size()>1.)
			{
				const FVector Dir=Meta.GetSafeNormal();
				const double Dist=FMath::Clamp(Meta.Size(),FMath::Abs(A-B)+.1,A+B-.3);
				// Conservar parte del codo del clip evita un salto al empezar.
				const FVector Codo=FMath::Lerp(FVector::VectorPlaneProject(U,Dir).GetSafeNormal(),FVector(.65,-1,-.5).GetSafeNormal(),Porte);
				const FVector Polo=FVector::VectorPlaneProject(Codo,Dir).GetSafeNormal(UE_SMALL_NUMBER,FVector(0,-1,0));
				const double X=(A*A-B*B+Dist*Dist)/(2*Dist);
				const FVector E=Dir*X+Polo*FMath::Sqrt(FMath::Max(0.,A*A-X*X));
				const FQuat Q1=FQuat::FindBetweenVectors(U,E), Q2=FQuat::FindBetweenVectors(V,Dir*Dist-E);
				S.SetRotation(Q1*S.GetRotation());
				C.SetLocation(O+E);
				C.SetRotation(Q2*C.GetRotation());
				M.SetLocation(O+Dir*Dist);
				M.SetRotation(Q2*M.GetRotation());
				bBrazo=true;
			}
		}
		if(Mano>.001)
		{
			const FPalma P(M0.InverseTransformPosition(Pose(TEXT("index_01_l")).GetLocation()),
				M0.InverseTransformPosition(Pose(TEXT("middle_01_l")).GetLocation()),
				M0.InverseTransformPosition(Pose(TEXT("pinky_01_l")).GetLocation()));
			// Dedos en línea con el antebrazo y pulgar hacia arriba y al frente. La muñeca solo añade 28 grados.
			const FVector Brazo=(M.GetLocation()-C.GetLocation()).GetSafeNormal(UE_SMALL_NUMBER,-FVector::UpVector);
			const double Pendulo=FMath::DegreesToRadians(Porte*(16.*Arrastre+1.8*Respirar));
			const FVector Alza=FQuat(FVector::ForwardVector,Pendulo).RotateVector(FVector(0,.75,1).GetSafeNormal());
			const FVector Z=FVector::VectorPlaneProject(Alza,Brazo).GetSafeNormal(UE_SMALL_NUMBER,FVector(0,1,0));
			const double Falta=FMath::Acos(FMath::Clamp(Z|Alza,-1.,1.));
			const FQuat Muneca=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(Z,Alza),FMath::Min(1.,FMath::DegreesToRadians(28.)/FMath::Max(.001,Falta)));
			const FQuat Destino=Muneca*FRotationMatrix::MakeFromXZ(Brazo,Z).ToQuat()*FRotationMatrix::MakeFromXZ(P.Dedos,P.Pulgar).ToQuat().Inverse();
			const FQuat Antes=M.GetRotation();
			M.SetRotation(FQuat::Slerp(Antes,Destino,Mano).GetNormalized());
			// El antebrazo reparte el giro para no retorcer la muñeca.
			FQuat Delta=M.GetRotation()*Antes.Inverse();
			Delta.EnforceShortestArcWith(FQuat::Identity);
			const double Giro=2.*FMath::Atan2(FVector(Delta.X,Delta.Y,Delta.Z)|Brazo,Delta.W);
			for(int32 I=0;I<2;++I)
			{
				const TCHAR* H=I ? TEXT("lowerarm_twist_02_l") : TEXT("lowerarm_twist_01_l");
				FTransform T=Pose(H).GetRelativeTransform(C0)*C;
				T.SetRotation(FQuat(Brazo,Giro*(I ? .33 : .66))*T.GetRotation());
				Escribir(H,T);
			}
		}
		if(bBrazo)
		{
			Escribir(TEXT("upperarm_l"),S);
			Escribir(TEXT("lowerarm_l"),C);
		}
		if(bBrazo || Mano>.001) Escribir(TEXT("hand_l"),M);
		if(Dedos<=.001) return;
		static const TCHAR* Cadena[4][4]={
			{TEXT("index_metacarpal_l"),TEXT("index_01_l"),TEXT("index_02_l"),TEXT("index_03_l")},
			{TEXT("middle_metacarpal_l"),TEXT("middle_01_l"),TEXT("middle_02_l"),TEXT("middle_03_l")},
			{TEXT("ring_metacarpal_l"),TEXT("ring_01_l"),TEXT("ring_02_l"),TEXT("ring_03_l")},
			{TEXT("pinky_metacarpal_l"),TEXT("pinky_01_l"),TEXT("pinky_02_l"),TEXT("pinky_03_l")}};
		constexpr double Cierre[4][3]={{38,50,27},{43,51,29},{46,51,29},{48,50,30}};
		const FVector Nudillos=M.TransformVectorNoScale(FPalma(M0.InverseTransformPosition(Pose(TEXT("index_01_l")).GetLocation()),
			M0.InverseTransformPosition(Pose(TEXT("middle_01_l")).GetLocation()),M0.InverseTransformPosition(Pose(TEXT("pinky_01_l")).GetLocation())).Pulgar);
		for(int32 D=0;D<4;++D)
		{
			FTransform PadreAntes=Pose(Cadena[D][0]), Padre=PadreAntes.GetRelativeTransform(M0)*M;
			for(int32 J=0;J<3;++J)
			{
				const FTransform Clip=Pose(Cadena[D][J+1]);
				FTransform T=Clip.GetRelativeTransform(PadreAntes)*Padre;
				const FQuat Cerrado=FQuat(Nudillos,FMath::DegreesToRadians(Cierre[D][J]))*(Padre.GetRotation()*Ref(Cadena[D][J+1]).GetRotation());
				T.SetRotation(FQuat::Slerp(T.GetRotation(),Cerrado,Dedos).GetNormalized());
				Escribir(Cadena[D][J+1],T);
				PadreAntes=Clip;
				Padre=T;
			}
		}
	}

	inline FVector DagaEnCintura(const USkeletalMeshComponent& M,FRotator R)
	{
		return M.GetSocketLocation(TEXT("pelvis"))+R.RotateVector(FVector(-8,18,0));
	}

	// Iguales a CUERDA y ALTO en Arte/Archer/Arco/arco.py. Las palas quedan delante de esta recta.
	constexpr double Cuerda=15.5, Alto=78.;
	inline FVector Nudo(FVector Centro,FRotator Giro) { return Centro-Giro.Vector()*Cuerda; }
	inline FVector Punta(FVector Centro,FRotator Giro,bool Superior)
	{
		return Centro+Giro.RotateVector(FVector(-Cuerda,0,Superior ? Alto : -Alto));
	}
}
