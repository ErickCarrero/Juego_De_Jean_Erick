#include "PoseVado.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AttributesRuntime.h"
#include "AnimationRuntime.h"
#include "FiloAnimInstance.h"
#include "KitFilo.h"

std::atomic<int32> FPoseVado::Mezclas{0};

void FPoseVado::Preparar(const UAnimInstance* Instancia,const UKitFilo* Kit)
{
	const auto* Anim=Cast<UFiloAnimInstance>(Instancia);
	bVado=Kit && Anim && Kit->EsVado();
	if(!bVado) { PesoQuieto=PesoCarrera=0; return; }
	if(!Quieto.IsValid())
	{
		Quieto.Reset(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Personajes/Vado/Vado_Quieto.Vado_Quieto")));
		Carrera.Reset(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Personajes/Vado/Vado_Carrera.Vado_Carrera")));
	}
	if(!Quieto.IsValid() || !Carrera.IsValid()) { bVado=false; return; }
	const float Frente=FMath::Cos(FMath::DegreesToRadians(Anim->Direccion));
	MetaCarrera=Anim->bEnSuelo ? FMath::SmoothStep(230.f,430.f,Anim->Velocidad)*FMath::SmoothStep(.1f,.6f,Frente) : 0.f;
	MetaQuieto=Anim->bEnSuelo && !Anim->bQuiereMoverse && Anim->EstadoLocomocion()==TEXT("Quieto") ? 1.f-FMath::SmoothStep(15.f,70.f,Anim->Velocidad) : 0.f;
	// El pie apoyado retrocede a unos 800 cm/s con el clip a su ritmo.
	Ritmo=FMath::Clamp(Anim->Velocidad/800.f,.55f,1.35f);
	const float Ataque=Anim->GetSlotMontageGlobalWeight(TEXT("DefaultSlot")), Cuerpo=Anim->GetSlotMontageGlobalWeight(TEXT("CuerpoCompleto"));
	Torso=1.f-FMath::Max(Ataque,Cuerpo);
	Piernas=(1.f-Cuerpo)*(1.f-Ataque*(1.f-Anim->PesoSoloTorso));
	Pelvis=Anim->PelvisIK;
}

void FPoseVado::Avanzar(float Dt)
{
	if(!bVado) return;
	PesoCarrera=FMath::Lerp(PesoCarrera,MetaCarrera,1.f-FMath::Exp(-12.f*Dt));
	PesoQuieto=FMath::Lerp(PesoQuieto,MetaQuieto,1.f-FMath::Exp(-9.f*Dt));
	TiempoQuieto=FMath::Fmod(TiempoQuieto+Dt,double(Quieto->GetPlayLength()));
	if(PesoCarrera<.02f) TiempoCarrera=0;
	TiempoCarrera=FMath::Fmod(TiempoCarrera+Dt*Ritmo,double(Carrera->GetPlayLength()));
}

void FPoseVado::Mezclar(FComponentSpacePoseContext& Salida)
{
	if(!bVado || (PesoCarrera<.01f && PesoQuieto<.01f)) return;
	++Mezclas;
	const FBoneContainer& Huesos=Salida.Pose.GetPose().GetBoneContainer();
	const int32 N=Huesos.GetCompactPoseNumBones();
	if(Zona.Num()!=N || Serie!=Huesos.GetSerialNumber())
	{
		Serie=Huesos.GetSerialNumber();
		Zona.Init(0,N);
		for(int32 I=1;I<N;++I)
		{
			const FCompactPoseBoneIndex Yo(I);
			const FName Nombre=Huesos.GetReferenceSkeleton().GetBoneName(Huesos.MakeMeshPoseIndex(Yo).GetInt());
			const FCompactPoseBoneIndex Padre=Huesos.GetParentBoneIndex(Yo);
			Zona[I]=Nombre==TEXT("pelvis") ? 1 : Nombre==TEXT("spine_01") ? 2 : Padre.IsValid() ? Zona[Padre.GetInt()] : 0;
		}
	}
	FCompactPoseBoneIndex Pie[2]={FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE)}, Meta[2]=
		{FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE)};
	FVector Ajuste[2]={FVector::ZeroVector,FVector::ZeroVector};
	for(int32 I=0;I<2;++I)
	{
		auto Indice=[&](const TCHAR* Nombre){ return Huesos.MakeCompactPoseIndex(FMeshPoseBoneIndex(Huesos.GetPoseBoneIndexForBoneName(Nombre))); };
		if(Huesos.GetPoseBoneIndexForBoneName(I ? TEXT("foot_r") : TEXT("foot_l"))==INDEX_NONE || Huesos.GetPoseBoneIndexForBoneName(I ? TEXT("ik_foot_r") : TEXT("ik_foot_l"))==INDEX_NONE) return;
		Pie[I]=Indice(I ? TEXT("foot_r") : TEXT("foot_l"));
		Meta[I]=Indice(I ? TEXT("ik_foot_r") : TEXT("ik_foot_l"));
		if(!Pie[I].IsValid() || !Meta[I].IsValid()) return;
		// Lo que el terreno movio el objetivo respecto al pie se conserva.
		Ajuste[I]=Salida.Pose.GetComponentSpaceTransform(Meta[I]).GetLocation()-Salida.Pose.GetComponentSpaceTransform(Pie[I]).GetLocation();
	}
	FCompactPose Local=Salida.Pose.GetPose();
	FCSPose<FCompactPose>::ConvertComponentPosesToLocalPosesSafe(Salida.Pose,Local);
	auto Poner=[&](const UAnimSequence* Clip,double Tiempo,float Peso)
	{
		if(Peso<.01f) return;
		FCompactPose Suya;
		Suya.SetBoneContainer(&Huesos);
		FBlendedCurve Curva;
		Curva.InitFrom(Salida.Curve);
		UE::Anim::FStackAttributeContainer Atributos;
		FAnimationPoseData Datos(Suya,Curva,Atributos);
		Clip->GetAnimationPose(Datos,FAnimExtractContext(Tiempo,false));
		for(const FCompactPoseBoneIndex I:Local.ForEachBoneIndex())
		{
			const uint8 Z=Zona[I.GetInt()];
			const float W=Z ? Peso*(Z==1 ? Piernas : Torso) : 0.f;
			if(W<=.001f) continue;
			FTransform A=Suya[I];
			// La cadera ya traia el ajuste al desnivel.
			if(Z==1 && Zona[Huesos.GetParentBoneIndex(I).GetInt()]==0) A.AddToTranslation(Local[FCompactPoseBoneIndex(0)].InverseTransformVector(Pelvis));
			Local[I].BlendWith(A,W);
		}
	};
	Poner(Quieto.Get(),TiempoQuieto,PesoQuieto);
	Poner(Carrera.Get(),TiempoCarrera,PesoCarrera);
	Local.NormalizeRotations();
	Salida.Pose.InitPose(Local);
	for(int32 I=0;I<2;++I)
	{
		FTransform T=Salida.Pose.GetComponentSpaceTransform(Pie[I]);
		T.AddToTranslation(Ajuste[I]);
		Salida.Pose.GetComponentSpaceTransform(Meta[I]);   // calcula tambien al padre: escribir solo el hijo deja la pose a medias
		Salida.Pose.SetComponentSpaceTransform(Meta[I],T);
	}
}
