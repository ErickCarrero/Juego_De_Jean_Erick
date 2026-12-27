#include "FaunaAnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"
#include "BonePose.h"

namespace
{
struct FProxyFauna : public FAnimInstanceProxy
{
	using FAnimInstanceProxy::FAnimInstanceProxy;
	TArray<UFaunaAnimInstance::FCapa> Capas;
	TArray<UFaunaAnimInstance::FPata> Patas;
	TArray<TPair<FName,FQuat>> Giros;

	virtual void PreUpdate(UAnimInstance* Dueno,float Dt) override
	{
		FAnimInstanceProxy::PreUpdate(Dueno,Dt);
		const auto* F=CastChecked<UFaunaAnimInstance>(Dueno);
		Capas=F->Capas;
		Patas=F->Patas;
		Giros=F->Giros;
	}

	virtual bool Evaluate(FPoseContext& Salida) override
	{
		Salida.ResetToRefPose();
		bool bPrimera=true;
		for(const auto& C:Capas)
		{
			if(!C.Clip) continue;
			const FAnimExtractContext Punto(double(C.T),false,{},C.bBucle);
			if(bPrimera)
			{
				FAnimationPoseData D(Salida);
				C.Clip->GetAnimationPose(D,Punto);
				bPrimera=false;
				continue;
			}
			FPoseContext Nueva(Salida), Previa(Salida);
			Previa=Salida;
			FAnimationPoseData A(Previa), B(Nueva), R(Salida);
			C.Clip->GetAnimationPose(B,Punto);
			FAnimationRuntime::BlendTwoPosesTogether(A,B,1.f-C.Alfa*C.Alfa*(3-2*C.Alfa),R);
		}
		if(Patas.IsEmpty() && Giros.IsEmpty()) return true;

		const FBoneContainer& Huesos=Salida.Pose.GetBoneContainer();
		auto Indice=[&Huesos](FName N)
		{
			const int32 M=N.IsNone() ? INDEX_NONE : Huesos.GetPoseBoneIndexForBoneName(N);
			return M==INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Huesos.MakeCompactPoseIndex(FMeshPoseBoneIndex(M));
		};
		auto Referencia=[&Huesos](FCompactPoseBoneIndex I)
		{
			FTransform T=Huesos.GetRefPoseTransform(I);
			for(I=Huesos.GetParentBoneIndex(I);I.IsValid();I=Huesos.GetParentBoneIndex(I)) T*=Huesos.GetRefPoseTransform(I);
			return T;
		};
		FCSPose<FCompactPose> Malla;
		Malla.InitPose(Salida.Pose);
		TArray<FBoneTransform> Cambios;
		for(const auto& G:Giros)
		{
			const auto I=Indice(G.Key);
			if(!I.IsValid()) continue;
			FTransform T=Malla.GetComponentSpaceTransform(I);
			T.SetRotation(G.Value*T.GetRotation());
			Cambios.Add(FBoneTransform(I,T));
		}
		for(const auto& P:Patas)
		{
			if(P.Peso<=.001f) continue;
			const auto IM=Indice(P.Muslo), IT=Indice(P.Tibia);
			if(!IM.IsValid()) continue;
			FTransform Muslo=Malla.GetComponentSpaceTransform(IM);
			const FVector C=Muslo.GetLocation();
			if(!IT.IsValid())
			{
				const FVector Punta=Muslo.TransformPosition(Referencia(IM).InverseTransformPosition(P.Punta));
				const FVector Meta=FMath::Lerp(Punta,P.Meta,P.Peso);
				const float Largo=float((Punta-C).Size());
				if(Largo<1.f) continue;
				Muslo.SetRotation(FQuat::FindBetweenVectors(Punta-C,Meta-C)*Muslo.GetRotation());
				Muslo.SetScale3D(Muslo.GetScale3D()*FMath::Clamp(float((Meta-C).Size())/Largo,.8f,1.22f));
				Cambios.Add(FBoneTransform(IM,Muslo));
				continue;
			}
			FTransform Tibia=Malla.GetComponentSpaceTransform(IT);
			const FVector R=Tibia.GetLocation();
			const FVector Punta=Tibia.TransformPosition(Referencia(IT).InverseTransformPosition(P.Punta));
			FVector Meta=FMath::Lerp(Punta,P.Meta,P.Peso);
			const double A=(R-C).Size(), B=(Punta-R).Size();
			if(A<1. || B<1.) continue;
			FVector Eje=Meta-C;
			const double D=FMath::Clamp(Eje.Size(),FMath::Abs(A-B)+2.,(A+B)*.995);
			Eje=Eje.GetSafeNormal();
			Meta=C+Eje*D;
			// La rodilla se queda del lado en que la dejó el clip.
			FVector Polo=FVector::VectorPlaneProject(R-C,Eje);
			if(Polo.SizeSquared()<4.) Polo=FVector::VectorPlaneProject(FVector::UpVector,Eje);
			Polo=Polo.GetSafeNormal();
			const double X=(A*A-B*B+D*D)/(2*D);
			const FVector Rodilla=C+Eje*X+Polo*FMath::Sqrt(FMath::Max(0.,A*A-X*X));
			Muslo.SetRotation(FQuat::FindBetweenVectors(R-C,Rodilla-C)*Muslo.GetRotation());
			Tibia.SetRotation(FQuat::FindBetweenVectors(Punta-R,Meta-Rodilla)*Tibia.GetRotation());
			Tibia.SetLocation(Rodilla);
			Cambios.Add(FBoneTransform(IM,Muslo));
			Cambios.Add(FBoneTransform(IT,Tibia));
		}
		if(!Cambios.IsEmpty())
		{
			Cambios.Sort([](const FBoneTransform& A,const FBoneTransform& B){return A.BoneIndex<B.BoneIndex;});
			Malla.SafeSetCSBoneTransforms(Cambios);
			FCSPose<FCompactPose>::ConvertComponentPosesToLocalPosesSafe(Malla,Salida.Pose);
			Salida.Pose.NormalizeRotations();
		}
		return true;
	}
};
}

FAnimInstanceProxy* UFaunaAnimInstance::CreateAnimInstanceProxy() { return new FProxyFauna(this); }
void UFaunaAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* P) { delete static_cast<FProxyFauna*>(P); }

void UFaunaAnimInstance::Tocar(UAnimSequence* Clip,bool bBucle,float Entrada)
{
	if(!Clip) return;
	FCapa C;
	C.Clip=Clip;
	C.bBucle=bBucle;
	C.Entrada=FMath::Max(.001f,Entrada);
	C.Alfa=Capas.IsEmpty() ? 1.f : 0.f;
	Capas.Add(C);
	Vivos.AddUnique(Clip);
	// Con golpes muy seguidos basta con las últimas mezclas.
	if(Capas.Num()>4) Capas.RemoveAt(0);
}

void UFaunaAnimInstance::Situar(float Fraccion)
{
	if(Capas.IsEmpty() || !Capas.Last().Clip) return;
	Capas.Last().Ritmo=0.f;
	Capas.Last().T=Capas.Last().Clip->GetPlayLength()*FMath::Clamp(Fraccion,0.f,1.f);
}

void UFaunaAnimInstance::Adelantar(float Segundos,float Entrada)
{
	if(Capas.IsEmpty() || Capas.Last().T>=Segundos) return;
	const FCapa C=Capas.Last();
	Tocar(C.Clip,C.bBucle,Entrada);
	Capas.Last().T=Segundos;
}

void UFaunaAnimInstance::NativeUpdateAnimation(float Dt)
{
	Super::NativeUpdateAnimation(Dt);
	int32 Llena=0;
	for(int32 I=0;I<Capas.Num();++I)
	{
		auto& C=Capas[I];
		const float L=C.Clip ? C.Clip->GetPlayLength() : 0.f;
		C.T+=Dt*C.Ritmo;
		C.T=C.bBucle && L>0.f ? FMath::Fmod(C.T,L) : FMath::Min(C.T,L);
		C.Alfa=FMath::Min(1.f,C.Alfa+Dt/C.Entrada);
		if(C.Alfa>=1.f) Llena=I;
	}
	if(Llena>0) Capas.RemoveAt(0,Llena);
}
