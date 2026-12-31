#include "PoseVado.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AttributesRuntime.h"
#include "AnimationRuntime.h"
#include "FiloAnimInstance.h"
#include "Giro.h"
#include "KitFilo.h"

std::atomic<int32> FPoseVado::Mezclas{0};

void FPoseVado::Preparar(const UAnimInstance* Instancia,const UKitFilo* Kit)
{
	const auto* Anim=Cast<UFiloAnimInstance>(Instancia);
	Quien=!Kit || !Anim ? 0 : Kit->EsVado() ? 2 : Kit->EsBrasa() ? 3 : Kit->EsGiro() ? 4 : 0;
	if(!Quien) { PesoQuieto=PesoCarrera=PesoAire=0; Ultima.Reset(); Cruda.Reset(); return; }
	if(Cargado!=Quien)
	{
		Cargado=Quien;
		PesoQuieto=PesoCarrera=PesoAire=0;
		Aire[0].Reset();
		Aire[1].Reset();
		TiempoQuieto=Fase=0;
		bCorre=bQuieta=bCambio=false;
		Curva=MetaCurva=0;
		HoraRumbo=-1;
		Ultima.Reset();
		Resto.Reset();
		Cruda.Reset();
		Seguidos=0;
		const auto Traer=[](const TCHAR* Ruta){ return LoadObject<UAnimSequence>(nullptr,Ruta); };
		if(Quien==2)
		{
			Quieto.Reset(Traer(TEXT("/Game/Personajes/Vado/Vado_Quieto.Vado_Quieto")));
			Marcha[0].Reset(Traer(TEXT("/Game/Personajes/Vado/Vado_Carrera.Vado_Carrera")));
			VelMarcha[0]=800.f;
			Marchas=1;
		}
		else if(Quien==3)
		{
			Quieto.Reset(Traer(TEXT("/Game/Personajes/Brasa/Brasa_Reposo.Brasa_Reposo")));
			Marcha[0].Reset(Traer(TEXT("/Game/Personajes/Brasa/Brasa_Trote.Brasa_Trote")));
			Marcha[1].Reset(Traer(TEXT("/Game/Personajes/Brasa/Brasa_Carrera.Brasa_Carrera")));
			VelMarcha[0]=510.f; VelMarcha[1]=680.f;
			Marchas=2;
			Aire[0].Reset(Traer(TEXT("/Game/Personajes/Brasa/Brasa_Flotar.Brasa_Flotar")));
			Aire[1].Reset(Traer(TEXT("/Game/Personajes/Brasa/Brasa_Caer.Brasa_Caer")));
		}
		else
		{
			Quieto.Reset(Traer(TEXT("/Game/Personajes/Giro/Giro_Reposo.Giro_Reposo")));
			Marcha[0].Reset(Traer(TEXT("/Game/Personajes/Giro/Giro_Trote.Giro_Trote")));
			Marcha[1].Reset(Traer(TEXT("/Game/Personajes/Giro/Giro_Carrera.Giro_Carrera")));
			Marcha[2].Reset(Traer(TEXT("/Game/Personajes/Giro/Giro_Fondo.Giro_Fondo")));
			// Los clips se hicieron a 600, 800 y 1350 cm/s; con las piernas un 28 % mas largas la zancada crece igual.
			// La talla de la malla acorta la zancada en la misma medida.
			VelMarcha[0]=768.f*GiroJE::Talla; VelMarcha[1]=1024.f*GiroJE::Talla; VelMarcha[2]=1728.f*GiroJE::Talla;
			Marchas=3;
		}
	}
	bool Completo=Quieto.IsValid();
	for(int32 I=0;I<Marchas;++I) Completo&=Marcha[I].IsValid();
	if(Quien==3) Completo&=Aire[0].IsValid() && Aire[1].IsValid();
	if(!Completo) { Quien=0; return; }
	const float Frente=FMath::Cos(FMath::DegreesToRadians(Anim->Direccion));
	MetaCarrera=Anim->bEnSuelo ? FMath::SmoothStep(230.f,430.f,Anim->Velocidad)*FMath::SmoothStep(.1f,.6f,Frente) : 0.f;
	MetaQuieto=Anim->bEnSuelo && !Anim->bQuiereMoverse && Anim->EstadoLocomocion()==TEXT("Quieto") ? 1.f-FMath::SmoothStep(15.f,70.f,Anim->Velocidad) : 0.f;
	MetaRapidez=Anim->Velocidad;
	const float Ataque=Anim->GetSlotMontageGlobalWeight(TEXT("DefaultSlot")), Cuerpo=Anim->GetSlotMontageGlobalWeight(TEXT("CuerpoCompleto"));
	Torso=1.f-FMath::Max(Ataque,Cuerpo);
	Piernas=(1.f-Cuerpo)*(1.f-Ataque*(1.f-Anim->PesoSoloTorso));
	Pelvis=Anim->PelvisIK;
	Terreno[0]=Anim->PieIzqIK-Pelvis;
	Terreno[1]=Anim->PieDerIK-Pelvis;
	MetaAire=Quien==3 && !Anim->bEnSuelo ? 1.f : 0.f;
	MetaCaida=1.f-FMath::SmoothStep(-160.f,160.f,Anim->VelocidadVertical);
	if(Quien==4)
	{
		// Dos umbrales: uno para entrar y otro para salir, asi no parpadea entre las dos poses.
		const bool Corre=MetaCarrera>(bCorre ? .3f : .5f), Quieta=MetaQuieto>(bQuieta ? .3f : .5f);
		// En un gesto de cuerpo entero manda el clip: un cambio de marcha por debajo no se funde. Congelaba un cuadro del combo y
		// arrastraba las piernas por debajo del suelo.
		bCambio=(bCambio || Corre!=bCorre || Quieta!=bQuieta) && !Kit->CuerpoEnteroGiro();
		bCorre=Corre;
		bQuieta=Quieta;
		const AActor* Actor=Anim->GetOwningActor();
		const UWorld* Mundo=Actor ? Actor->GetWorld() : nullptr;
		if(Mundo)
		{
			const double Hora=Mundo->GetTimeSeconds();
			const float Rumbo=Actor->GetActorRotation().Yaw, Paso=float(Hora-HoraRumbo);
			if(HoraRumbo<0 || Paso>.25f) { RumboPrevio=Rumbo; HoraRumbo=Hora; MetaCurva=0; }
			else if(Paso>.0001f)
			{
				// Un giro en seco (mas de 60 grados en un cuadro) no es una curva.
				const float Gira=FMath::FindDeltaAngleDegrees(RumboPrevio,Rumbo);
				MetaCurva=FMath::Abs(Gira)>60.f ? 0.f : FMath::Clamp(Gira/Paso*Anim->Velocidad/9000.f,-16.f,16.f)*MetaCarrera;
				RumboPrevio=Rumbo;
				HoraRumbo=Hora;
			}
		}
	}
}

void FPoseVado::Avanzar(float Dt)
{
	if(!Quien) return;
	PesoCarrera=FMath::Lerp(PesoCarrera,MetaCarrera,1.f-FMath::Exp(-12.f*Dt));
	PesoQuieto=FMath::Lerp(PesoQuieto,MetaQuieto,1.f-FMath::Exp(-9.f*Dt));
	PesoAire=FMath::Lerp(PesoAire,MetaAire,1.f-FMath::Exp(-(MetaAire>PesoAire ? 13.f : 18.f)*Dt));
	MezclaCaida=FMath::Lerp(MezclaCaida,MetaCaida,1.f-FMath::Exp(-7.f*Dt));
	if(Quien==4)
	{
		PesoCarrera=bCorre ? 1.f : 0.f;
		PesoQuieto=bQuieta ? 1.f : 0.f;
		if(bCambio) EdadCambio=0; else EdadCambio+=Dt;
		DtPose=Dt;
		Curva=FMath::Lerp(Curva,MetaCurva,1.f-FMath::Exp(-9.f*Dt));
	}
	TiempoAire+=Dt;
	TiempoQuieto=FMath::Fmod(TiempoQuieto+Dt,double(Quieto->GetPlayLength()));
	if(PesoCarrera<.02f) { Fase=0; Rapidez=MetaRapidez; }
	Rapidez=FMath::Lerp(Rapidez,MetaRapidez,1.f-FMath::Exp(-14.f*Dt));
	// Al mezclar dos clips avanza la zancada media, y el pie apoyado retrocede a la velocidad real.
	int32 A=0;
	float Mezcla=0;
	Tramo(A,Mezcla);
	const int32 B=FMath::Min(A+1,Marchas-1);
	const float Largo=FMath::Lerp(Marcha[A]->GetPlayLength(),Marcha[B]->GetPlayLength(),Mezcla);
	float Ritmo=FMath::Clamp(MetaRapidez/FMath::Lerp(VelMarcha[A],VelMarcha[B],Mezcla),.55f,1.35f);
	if(Quien==4)
	{
		// La zancada mezclada mide la mezcla de las dos zancadas (velocidad por duracion), no la de las velocidades.
		const float Zancada=FMath::Lerp(VelMarcha[A]*Marcha[A]->GetPlayLength(),VelMarcha[B]*Marcha[B]->GetPlayLength(),Mezcla);
		Ritmo=FMath::Clamp(MetaRapidez*Largo/Zancada,.35f,1.9f);
	}
	Fase=FMath::Fmod(Fase+Dt*Ritmo/Largo,1.);
}

void FPoseVado::Tramo(int32& Cual,float& Mezcla) const
{
	Cual=0;
	Mezcla=0;
	while(Cual<Marchas-1 && Rapidez>=VelMarcha[Cual+1]) ++Cual;
	if(Cual<Marchas-1) Mezcla=FMath::Clamp((Rapidez-VelMarcha[Cual])/(VelMarcha[Cual+1]-VelMarcha[Cual]),0.f,1.f);
}

void FPoseVado::Mezclar(FComponentSpacePoseContext& Salida)
{
	if(!Quien || (Quien==2 && PesoCarrera<.01f && PesoQuieto<.01f)) return;
	++Mezclas;
	const FBoneContainer& Huesos=Salida.Pose.GetPose().GetBoneContainer();
	const int32 N=Huesos.GetCompactPoseNumBones();
	if(Zona.Num()!=N || Serie!=Huesos.GetSerialNumber())
	{
		Serie=Huesos.GetSerialNumber();
		Zona.Init(0,N);
		for(int32& V:Vigilados) V=INDEX_NONE;
		for(int32 I=1;I<N;++I)
		{
			const FCompactPoseBoneIndex Yo(I);
			const FName Nombre=Huesos.GetReferenceSkeleton().GetBoneName(Huesos.MakeMeshPoseIndex(Yo).GetInt());
			const FCompactPoseBoneIndex Padre=Huesos.GetParentBoneIndex(Yo);
			static const FName Clave[5]={TEXT("pelvis"),TEXT("upperarm_l"),TEXT("upperarm_r"),TEXT("thigh_l"),TEXT("thigh_r")};
			for(int32 K=0;K<5;++K) if(Nombre==Clave[K]) Vigilados[K]=I;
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
		// Las piernas de Brasa miden otra cosa: el objetivo que trae el grafo es de Filo y solo vale lo que movio el terreno.
		if(Quien==3) Ajuste[I]=Terreno[I]*(1.f-PesoAire);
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
	int32 A=0;
	float Mezcla=0;
	Tramo(A,Mezcla);
	Poner(Marcha[A].Get(),Fase*Marcha[A]->GetPlayLength(),PesoCarrera);
	if(Mezcla>.01f) Poner(Marcha[A+1].Get(),Fase*Marcha[A+1]->GetPlayLength(),PesoCarrera*Mezcla);
	if(PesoAire>.01f && Aire[0].IsValid() && Aire[1].IsValid())
	{
		Poner(Aire[0].Get(),FMath::Fmod(TiempoAire,double(Aire[0]->GetPlayLength())),PesoAire);
		Poner(Aire[1].Get(),FMath::Fmod(TiempoAire,double(Aire[1]->GetPlayLength())),PesoAire*MezclaCaida);
	}
	Local.NormalizeRotations();
	if(Quien==4)
	{
		TArray<FTransform> Suya;
		Suya.SetNumUninitialized(N);
		for(int32 I=0;I<N;++I) Suya[I]=Local[FCompactPoseBoneIndex(I)];
		Inerciar(Suya);
		for(int32 I=0;I<N;++I) if(Zona[I]) Local[FCompactPoseBoneIndex(I)]=Suya[I];
	}
	Salida.Pose.InitPose(Local);
	FTransform Destino[2];
	for(int32 I=0;I<2;++I)
	{
		Destino[I]=Salida.Pose.GetComponentSpaceTransform(Pie[I]);
		Destino[I].AddToTranslation(Ajuste[I]);
	}
	// En las curvas la cadera cae hacia dentro y la columna sigue; los pies ya tienen su objetivo y el IK los deja donde pisan.
	// A fondo (la C) el torso se echa unos grados mas adelante que en el clip.
	const float Echado=Quien==4 ? 6.f*FMath::SmoothStep(VelMarcha[1],VelMarcha[2]*.9f,Rapidez)*Torso*PesoCarrera : 0.f;
	if(Quien==4 && (FMath::Abs(Curva)>.05f || Echado>.05f))
	{
		const float Peso=Curva*Torso*PesoCarrera;
		const TCHAR* Cuales[]={TEXT("pelvis"),TEXT("spine_01"),TEXT("spine_03"),TEXT("neck_01")};
		// El cuello deshace parte: la cabeza sigue derecha.
		const float Partes[]={.4f,.4f,.3f,-.6f}, Echa[]={0.f,.7f,.3f,-.8f};
		for(int32 I=0;I<4;++I)
		{
			const int32 H=Huesos.GetPoseBoneIndexForBoneName(Cuales[I]);
			if(H==INDEX_NONE) continue;
			const FCompactPoseBoneIndex Hueso=Huesos.MakeCompactPoseIndex(FMeshPoseBoneIndex(H));
			if(!Hueso.IsValid()) continue;
			FQuat Base=FQuat::Identity;
			for(FCompactPoseBoneIndex P=Huesos.GetParentBoneIndex(Hueso);P.IsValid();P=Huesos.GetParentBoneIndex(P)) Base=Local[P].GetRotation()*Base;
			// Espacio de la malla: +Y adelante, +X izquierda.
			const FQuat Gira=FQuat(FVector(1,0,0),FMath::DegreesToRadians(-Echado*Echa[I]))*FQuat(FVector(0,1,0),FMath::DegreesToRadians(-Peso*Partes[I]));
			Local[Hueso].SetRotation((Base.Inverse()*Gira*Base*Local[Hueso].GetRotation()).GetNormalized());
		}
		Salida.Pose.InitPose(Local);
	}
	for(int32 I=0;I<2;++I)
	{
		Salida.Pose.GetComponentSpaceTransform(Pie[I]);
		Salida.Pose.GetComponentSpaceTransform(Meta[I]);   // calcula tambien al padre: escribir solo el hijo deja la pose a medias
		Salida.Pose.SetComponentSpaceTransform(Meta[I],Destino[I]);
	}
}

void FPoseVado::Inerciar(TArray<FTransform>& Local)
{
	const int32 N=Local.Num();
	// Frenar, arrancar y el aire son del grafo de Filo, y sus cambios de estado pueden saltar de un cuadro a otro. Ningun gesto suyo
	// pasa de 720 grados por segundo; los ataques (Torso < 1) si, y no se tocan.
	if(!bCambio && !bCorre && !bQuieta && Torso>.99f && DtPose>0 && Cruda.Num()==N)
	{
		float Salto=0;
		for(const int32 V:Vigilados) if(V!=INDEX_NONE) Salto=FMath::Max(Salto,FMath::RadiansToDegrees(float(Cruda[V].GetRotation().AngularDistance(Local[V].GetRotation()))));
		if(Salto>FMath::Max(12.f,720.f*DtPose) && Seguidos<3) { bCambio=true; EdadCambio=0; ++Seguidos; }
		else Seguidos=0;
	}
	else Seguidos=0;
	Cruda=Local;
	const float Capa=FMath::Max(Torso,Piernas);
	if(bCambio)
	{
		bCambio=false;
		PesoResto=FMath::Max(.05f,Capa);
		Resto.Reset();
		if(Ultima.Num()==N)
		{
			Resto.SetNumUninitialized(N);
			for(int32 I=0;I<N;++I)
			{
				Resto[I].SetIdentity();
				FQuat Q=Ultima[I].GetRotation()*Local[I].GetRotation().Inverse();
				Q.EnforceShortestArcWith(FQuat::Identity);
				Resto[I].SetRotation(Q.GetNormalized());
				Resto[I].SetTranslation(Ultima[I].GetTranslation()-Local[I].GetTranslation());
			}
		}
	}
	if(Resto.Num()==N && EdadCambio<FundidoGiro)
	{
		const float U=EdadCambio/FundidoGiro, Queda=(1.f-U*U*U*(U*(U*6.f-15.f)+10.f))*FMath::Min(1.f,Capa/PesoResto);
		for(int32 I=0;I<N;++I)
		{
			Local[I].SetRotation((FQuat::Slerp(FQuat::Identity,Resto[I].GetRotation(),Queda)*Local[I].GetRotation()).GetNormalized());
			Local[I].AddToTranslation(Resto[I].GetTranslation()*Queda);
		}
	}
	else if(Resto.Num() && EdadCambio>=FundidoGiro) Resto.Reset();
	Ultima=Local;
}
