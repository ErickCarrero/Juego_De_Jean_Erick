#include "AnimNode_BloqueoPies.h"

#include "Animation/AnimInstanceProxy.h"
#include "KitFilo.h"
#include "FiloAnimInstance.h"
#include "ArcoVisualJE.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimNode_BloqueoPies)

void FAnimNode_BloqueoPies::PreUpdate(const UAnimInstance* Instancia)
{
	const AActor* Actor = Instancia->GetOwningActor();
	const UKitFilo* Kit = Actor ? Actor->FindComponentByClass<UKitFilo>() : nullptr;
	bCarga=Kit && Kit->bEmpujaCarga;
	Manos=Kit ? Kit->ManosOcupadas() : 0;
	Ajuste=Kit ? Kit->AlturaRecogida() : 0.f;
	bFilo = Kit && Kit->EsFilo();
	Vado.Preparar(Instancia,Kit);
	Cuerpo.Preparar(Instancia,Kit);
	bEspada = bFilo && Kit->EnArmas() && !Manos && !bCarga;
	for(int32 I=0;I<2;++I)
	{
		PesoFaena[I]=Kit && !bCarga && (!Manos || (I==0 && Kit->Trabajo.bPlato && Manos!=2)) ? FMath::SmoothStep(0.f,1.f,Kit->Trabajo.Peso[I]) : 0.f;
		if(!Kit) continue;
		PuntoFaena[I]=Kit->Trabajo.Punto[I];
		DedosFaena[I]=Kit->Trabajo.Dedos[I];
		bFaenaLocal[I]=Kit->Trabajo.bLocal[I];
	}
	const UFiloAnimInstance* Anim = Cast<UFiloAnimInstance>(Instancia);
	const bool bArco=Kit && Kit->EsArcher() && !Kit->ArcoGuardado() && !Kit->EstaMuerto();
	bApunta=Kit && !Manos && !bCarga && Kit->BlancoVisual(Blanco);
	PasoArco=bArco && Anim && Anim->bEnSuelo && !Manos && !bCarga
		? FMath::SmoothStep(0.f,180.f,Anim->Velocidad)*(.64f+.36f*FMath::SmoothStep(180.f,655.f,Anim->Velocidad)) : 0.f;
	MetaArco[0]=bArco && !bApunta && Anim && !Anim->IsAnyMontagePlaying() ? .75f : 0.f;
	MetaArco[1]=bArco ? 1.f-Kit->ArcoApuntado : 0.f;
	MetaArco[2]=bArco ? 1.f : 0.f;
	bPasoBajo = Anim && Anim->bEnSuelo && !Anim->bRaizMontaje &&
		(Anim->bQuiereMoverse ? Anim->Velocidad<430.f : !Anim->IsAnyMontagePlaying());
	if (Anim)
	{
		Pies[0].Suelo = Anim->PieIzqIK.Z;
		Pies[1].Suelo = Anim->PieDerIK.Z;
	}
}

void FAnimNode_BloqueoPies::UpdateInternal(const FAnimationUpdateContext& Context)
{
	FAnimNode_SkeletalControlBase::UpdateInternal(Context);
	Dt = Context.GetDeltaTime();
	Vado.Avanzar(Dt);
	Cuerpo.Avanzar(Dt);
	// La medida de este cuadro ya esta hecha; PreUpdate corre antes y solo ve la anterior.
	if (const auto* Anim = FCuerpoJE::Encendida() ? Cast<UFiloAnimInstance>(Context.AnimInstanceProxy->GetAnimInstanceObject()) : nullptr)
	{
		const FTransform& Componente = Context.AnimInstanceProxy->GetComponentTransform();
		for (int32 I = 0; I < 2; ++I)
		{
			Pies[I].Medido = Componente.InverseTransformPosition(Anim->PuntoPie[I]);
			Pies[I].Plano = Componente.InverseTransformVectorNoScale(Anim->NormalCuerpo);
			Pies[I].Normal = Componente.InverseTransformVectorNoScale(Anim->NormalPie[I]);
			Pies[I].Suelo = float(I ? Anim->PieDerIK.Z : Anim->PieIzqIK.Z);
		}
	}
	else for (FPie& P : Pies) P.Plano = P.Normal = FVector::UpVector;
	RespiracionArco=FMath::Fmod(RespiracionArco+Dt*1.63f,2.f*PI);
	if(MetaArco[0]==0.f && PesoArco[0]==0.f) VaivenArco=InerciaArco=0.f;
	PesoCarga=FMath::FInterpConstantTo(PesoCarga,(bCarga || Manos)?1.f:0.f,Dt,6.f);
	PesoDer=FMath::FInterpConstantTo(PesoDer,(bCarga || Manos==2)?1.f:0.f,Dt,6.f);
	for(int32 I=0;I<3;++I) PesoArco[I]=FMath::FInterpConstantTo(PesoArco[I],MetaArco[I],Dt,I ? 9.f : 5.f);
}

void FAnimNode_BloqueoPies::EvaluateComponentPose_AnyThread(FComponentSpacePoseContext& Output)
{
	FAnimNode_SkeletalControlBase::EvaluateComponentPose_AnyThread(Output);
	Vado.Mezclar(Output);
	Cuerpo.Mezclar(Output);
	// El ajuste de manos del sprint es para los brazos atras de Filo.
	if(Vado.Activa()) CarreraLibre=0.f;
}

void FAnimNode_BloqueoPies::InitializeBoneReferences(const FBoneContainer& RequiredBones)
{
	Torso.BoneName=TEXT("spine_02");
	Pulgar.BoneName=TEXT("thumb_03_l");
	Ancla.BoneName=TEXT("middle_01_r");
	for(auto* H : { &Torso, &Pulgar, &Ancla }) H->Initialize(RequiredBones);
	BrazoArco.Reset();
	bArcoListo=true;
	for(const TCHAR* N : { TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("lowerarm_twist_01_l"),TEXT("lowerarm_twist_02_l"),TEXT("hand_l"),
		TEXT("index_metacarpal_l"),TEXT("index_01_l"),TEXT("index_02_l"),TEXT("index_03_l"),
		TEXT("middle_metacarpal_l"),TEXT("middle_01_l"),TEXT("middle_02_l"),TEXT("middle_03_l"),
		TEXT("ring_metacarpal_l"),TEXT("ring_01_l"),TEXT("ring_02_l"),TEXT("ring_03_l"),
		TEXT("pinky_metacarpal_l"),TEXT("pinky_01_l"),TEXT("pinky_02_l"),TEXT("pinky_03_l") })
	{
		FBoneReference& H=BrazoArco.Add(N,FBoneReference(N));
		bArcoListo&=H.Initialize(RequiredBones) && H.IsValidToEvaluate(RequiredBones);
	}
	Codo.BoneName = TEXT("lowerarm_l");
	Mano.BoneName = TEXT("hand_l");
	Nudillo.BoneName = TEXT("middle_01_l");
	Dedo.BoneName = TEXT("middle_03_l");
	CodoDer.BoneName = TEXT("lowerarm_r");
	ManoDer.BoneName = TEXT("hand_r");
	DedoDer.BoneName = TEXT("middle_03_r");
	Hombro.BoneName = TEXT("upperarm_l");
	HombroDer.BoneName = TEXT("upperarm_r");
	for (FBoneReference* H : { &Hombro, &HombroDer, &Codo, &Mano, &Nudillo, &Dedo, &CodoDer, &ManoDer, &DedoDer })
		H->Initialize(RequiredBones);
	for (FBoneReference* H : { &PieIzq, &BolaIzq, &ObjetivoIzq, &PieDer, &BolaDer, &ObjetivoDer })
	{
		H->Initialize(RequiredBones);
	}
}

bool FAnimNode_BloqueoPies::IsValidToEvaluate(const USkeleton* Skeleton, const FBoneContainer& RequiredBones)
{
	for (FBoneReference* H : { &PieIzq, &BolaIzq, &ObjetivoIzq, &PieDer, &BolaDer, &ObjetivoDer })
	{
		if (!H->IsValidToEvaluate(RequiredBones))
		{
			return false;
		}
	}
	return true;
}

void FAnimNode_BloqueoPies::EvaluateSkeletalControl_AnyThread(FComponentSpacePoseContext& Output, TArray<FBoneTransform>& OutBoneTransforms)
{
	const FBoneContainer& Huesos = Output.Pose.GetPose().GetBoneContainer();
	const FTransform Componente = Output.AnimInstanceProxy->GetComponentTransform();
	// Limitar la flexión después de todas las mezclas, manteniendo la pronación
	// y la posición de la muñeca. El nudillo define el eje real de la palma.
	auto AlinearMano = [&](const FBoneReference& Brazo, const FBoneReference& Muneca, const FBoneReference& Punta, bool bIzquierda)
	{
		if (!Brazo.IsValidToEvaluate(Huesos) || !Muneca.IsValidToEvaluate(Huesos) || !Punta.IsValidToEvaluate(Huesos))
			return;
		const auto I = Muneca.GetCompactPoseIndex(Huesos);
		FTransform M = Output.Pose.GetComponentSpaceTransform(I);
		// IK de dos segmentos en espacio de malla para el manillar de Forja.
		const auto& HombroCarga=bIzquierda ? Hombro : HombroDer;
		const int32 Lado=bIzquierda ? 0 : 1;
		const bool bFaena=PesoFaena[Lado]>.001f && PesoFaena[Lado]>=(bIzquierda ? PesoCarga : PesoDer);
		const float PesoMano=bFaena ? PesoFaena[Lado] : bIzquierda ? PesoCarga : PesoDer;
		if(PesoMano>.001f && HombroCarga.IsValidToEvaluate(Huesos))
		{
			const auto IH=HombroCarga.GetCompactPoseIndex(Huesos);
			const auto IC=Brazo.GetCompactPoseIndex(Huesos);
			FTransform S=Output.Pose.GetComponentSpaceTransform(IH);
			FTransform C=Output.Pose.GetComponentSpaceTransform(IC);
			const FVector Origen=S.GetLocation();
			const FVector U=C.GetLocation()-Origen, V=M.GetLocation()-C.GetLocation();
			const double A=U.Size(), B=V.Size(), Signo=bIzquierda ? 1. : -1.;
			if(A>1 && B>1)
			{
				// Lo que se sostiene mide lo mismo para todos: con una malla a escala, sus puntos se pasan a la talla de la malla.
				const double Talla=FMath::Max(.1,Componente.GetScale3D().X);
				const FVector Destino=bFaena ? (bFaenaLocal[Lado] ? PuntoFaena[Lado] : Componente.InverseTransformPosition(PuntoFaena[Lado])) : Manos==2 ? FVector(Signo*22,43,109+Ajuste)/Talla :
					// Mango a 49 cm del eje del conductor. El nudillo sobresale 9 cm de la muñeca.
					(Manos==1 ? FVector(36,29,92+Ajuste) : FVector(Signo*26,40,101))/Talla;
				const FVector Objetivo=Destino-Origen;
				const FVector Dir=Objetivo.GetSafeNormal();
				const FVector Polo=FVector::VectorPlaneProject(FVector(Signo*.65,-1,-.5),Dir).GetSafeNormal();
				const double Dist=FMath::Clamp(Objetivo.Size(),FMath::Abs(A-B)+.1,A+B-.1);
				const double X=(A*A-B*B+Dist*Dist)/(2*Dist);
				const FVector Flexion=Dir*X+Polo*FMath::Sqrt(FMath::Max(0.,A*A-X*X));
				auto Girar=[&](const FVector& Antes,const FVector& Despues)
				{
					return FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(Antes.GetSafeNormal(),Despues.GetSafeNormal()),PesoMano);
				};
				const FQuat Q1=Girar(U,Flexion), Q2=Girar(V,Dir*Dist-Flexion);
				S.SetRotation(Q1*S.GetRotation());
				C.SetLocation(Origen+Q1.RotateVector(U));
				C.SetRotation(Q2*C.GetRotation());
				M.SetLocation(C.GetLocation()+Q2.RotateVector(V));
				if(bFaena || (Manos && (bIzquierda || Manos==2)))
				{
					// Apoyar el cristal por debajo o abrazar los laterales de la jaula.
					const FVector Dedos=Output.Pose.GetComponentSpaceTransform(Punta.GetCompactPoseIndex(Huesos)).GetLocation()
						-Output.Pose.GetComponentSpaceTransform(I).GetLocation();
					const FVector Apoyo=bFaena ? (bFaenaLocal[Lado] ? DedosFaena[Lado] : Componente.InverseTransformVectorNoScale(DedosFaena[Lado])) : Manos==1 ? FVector(-.44,1,.16) : FVector(-Signo*.24,1,.03);
					if(!Dedos.IsNearlyZero())
					{
						const FQuat Llevar=Girar(Dedos,Apoyo);
						FQuat Palma=FQuat::Identity;
						if(bFaena && bFaenaLocal[Lado] && bIzquierda && Pulgar.IsValidToEvaluate(Huesos))
						{
							// Bandeja: con los dedos al frente, el pulgar hacia fuera deja la palma hacia arriba.
							const FVector Eje=Apoyo.GetSafeNormal();
							const FVector P=FVector::VectorPlaneProject(Llevar.RotateVector(Output.Pose.GetComponentSpaceTransform(Pulgar.GetCompactPoseIndex(Huesos)).GetLocation()
								-Output.Pose.GetComponentSpaceTransform(I).GetLocation()),Eje).GetSafeNormal();
							const FVector Fuera=FVector::VectorPlaneProject(FVector(1,0,.12),Eje).GetSafeNormal();
							if(!P.IsNearlyZero()) Palma=FQuat(Eje,FMath::Atan2((P^Fuera)|Eje,P|Fuera)*PesoMano);
						}
						M.SetRotation(Palma*Llevar*M.GetRotation());
					}
				}
				else M.SetRotation(FQuat::Slerp(M.GetRotation(),C.GetRotation()*Huesos.GetRefPoseTransform(I).GetRotation(),PesoMano));
				OutBoneTransforms.Emplace(IH,S);
				OutBoneTransforms.Emplace(IC,C);
				OutBoneTransforms.Emplace(I,M);
				return;
			}
		}
		const FVector Antebrazo = (M.GetLocation()-Output.Pose.GetComponentSpaceTransform(Brazo.GetCompactPoseIndex(Huesos)).GetLocation()).GetSafeNormal();
		auto Eje = [&](const FBoneReference& H)
		{
			return (Output.Pose.GetComponentSpaceTransform(H.GetCompactPoseIndex(Huesos)).GetLocation()-M.GetLocation()).GetSafeNormal();
		};
		FQuat Ajuste = FQuat::Identity;
		if (CarreraLibre > .001f)
		{
			const FVector HaciaDedos = Eje(Punta);
			if (!HaciaDedos.IsNearlyZero() && !Antebrazo.IsNearlyZero())
				Ajuste = FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(HaciaDedos,Antebrazo),CarreraLibre);
		}
		const FVector Palma = bIzquierda && Nudillo.IsValidToEvaluate(Huesos) ? Ajuste.RotateVector(Eje(Nudillo)) : FVector::ZeroVector;
		const double Cos = FVector::DotProduct(Antebrazo, Palma);
		if (bIzquierda && Cos < .94 && !Palma.IsNearlyZero() && !Antebrazo.IsNearlyZero())
		{
			const double Angulo = FMath::Acos(Cos);
			const double Limite = FMath::DegreesToRadians(bEspada ? 58. : Vado.Activa() ? 75. : 20.);
			const FQuat Alinear = FQuat::FindBetweenNormals(Palma,Antebrazo);
			const FQuat Correccion = FQuat::Slerp(FQuat::Identity,Alinear,FMath::Max(0.,1.-Limite/Angulo));
			Ajuste = Correccion*Ajuste;
		}
		// En el sprint la IK original alcanza el límite de extensión en cada paso.
		// Repartir la flexión entre ambos segmentos conserva la dirección del gesto.
		const FBoneReference& H = bIzquierda ? Hombro : HombroDer;
		if (bFilo && CarreraLibre > .5f && H.IsValidToEvaluate(Huesos))
		{
			const auto IH = H.GetCompactPoseIndex(Huesos);
			const auto IC = Brazo.GetCompactPoseIndex(Huesos);
			FTransform A = Output.Pose.GetComponentSpaceTransform(IH);
			FTransform B = Output.Pose.GetComponentSpaceTransform(IC);
			const FVector U = B.GetLocation()-A.GetLocation();
			const FVector V = M.GetLocation()-B.GetLocation();
			// El frente de la malla es +Y. Solo entrar con ambos segmentos hacia atrás.
			const FVector Superior = U.GetSafeNormal();
			// Al soltar sprint la velocidad cae antes de que los brazos vuelvan al frente.
			const double Peso = FMath::SmoothStep(.5f, .72f, CarreraLibre)
				* FMath::SmoothStep(.15, .67, FMath::Min(-Superior.Y, -Antebrazo.Y));
			const FVector EjeCodo = FVector::CrossProduct(Superior, Antebrazo).GetSafeNormal();
			if (Peso > .001 && !EjeCodo.IsNearlyZero())
			{
				const double Flexion = FMath::Acos(Superior | Antebrazo);
				const FQuat Giro(EjeCodo, .5 * Peso * .90 * (Flexion-FMath::DegreesToRadians(16.0)));
				A.SetRotation(Giro * A.GetRotation());
				B.SetLocation(A.GetLocation()+Giro.RotateVector(U));
				B.SetRotation(Giro.Inverse() * B.GetRotation());
				// Partir del reposo evita que la palma gire al cruzar el límite de la IK.
				const FQuat Neutra = B.GetRotation() * Huesos.GetRefPoseTransform(I).GetRotation();
				const FVector Dedos = Neutra.RotateVector(M.GetRotation().UnrotateVector(Eje(Punta)));
				const FVector Direccion = Giro.UnrotateVector(Antebrazo);
				const FQuat Destino = FQuat::FindBetweenNormals(Dedos, Direccion) * Neutra;
				M.SetRotation(FQuat::Slerp(Ajuste*M.GetRotation(), Destino, Peso).GetNormalized());
				M.SetLocation(B.GetLocation()+Giro.UnrotateVector(V));
				OutBoneTransforms.Emplace(IH,A);
				OutBoneTransforms.Emplace(IC,B);
				OutBoneTransforms.Emplace(I,M);
				return;
			}
		}
		if (!Ajuste.IsIdentity())
		{
			M.SetRotation((Ajuste*M.GetRotation()).GetNormalized());
			OutBoneTransforms.Emplace(I,M);
		}
	};
	AlinearMano(Codo,Mano,Dedo,true);
	if (CarreraLibre > .001f || PesoCarga>.001f || PesoFaena[1]>.001f)
		AlinearMano(CodoDer,ManoDer,DedoDer,false);
	if(!bFilo && bArcoListo && (PesoArco[0]>.001f || PesoArco[1]>.001f || PesoArco[2]>.001f))
	{
		auto Indice=[&](const TCHAR* H) { return BrazoArco.FindChecked(H).GetCompactPoseIndex(Huesos); };
		auto Pose=[&](const TCHAR* H) { return Output.Pose.GetComponentSpaceTransform(Indice(H)); };
		// La mano izquierda acompaña al pie derecho del clip, incluso al cambiar de ritmo.
		const double Zancada=Output.Pose.GetComponentSpaceTransform(PieDer.GetCompactPoseIndex(Huesos)).GetLocation().Y
			-Output.Pose.GetComponentSpaceTransform(PieIzq.GetCompactPoseIndex(Huesos)).GetLocation().Y;
		const float Objetivo=PasoArco*FMath::Clamp(float(Zancada/68.),-1.f,1.f);
		VaivenArco+=(Objetivo-VaivenArco)*(1.f-FMath::Exp(-23.f*Dt));
		InerciaArco+=(VaivenArco-InerciaArco)*(1.f-FMath::Exp(-11.f*Dt));
		ArcoVisualJE::Sujetar(Pose,
			[&](const TCHAR* H)
			{
				const auto I=Indice(H);
				for(const auto& B : OutBoneTransforms) if(B.BoneIndex==I) return B.Transform;
				return Pose(H);
			},
			[&](const TCHAR* H) { return Huesos.GetRefPoseTransform(Indice(H)); },
			[&](const TCHAR* H,const FTransform& T)
			{
				const auto I=Indice(H);
				for(auto& B : OutBoneTransforms) if(B.BoneIndex==I) { B.Transform=T; return; }
				OutBoneTransforms.Emplace(I,T);
			},FMath::SmoothStep(0.f,.75f,PesoArco[0])*.75f,FMath::SmoothStep(0.f,1.f,PesoArco[1]),FMath::SmoothStep(0.f,1.f,PesoArco[2]),
			VaivenArco,InerciaArco,FMath::Sin(RespiracionArco)*(1.f-PasoArco));
	}
	// El arco nace de los dedos. Girar toda la cadena mantiene el anclaje
	// de la cuerda aun cuando la camara esta desplazada sobre el hombro.
	if(!bFilo && (bApunta || !GiroArco.IsIdentity()) && Torso.IsValidToEvaluate(Huesos)
		&& Nudillo.IsValidToEvaluate(Huesos) && Pulgar.IsValidToEvaluate(Huesos) && Ancla.IsValidToEvaluate(Huesos))
	{
		const auto I=Torso.GetCompactPoseIndex(Huesos);
		FTransform Tronco=Output.Pose.GetComponentSpaceTransform(I);
		const FVector Base=Tronco.GetLocation();
		FQuat ObjetivoArco=FQuat::Identity;
		if(bApunta)
		{
			auto Punto=[&](const FBoneReference& H,const FBoneReference& ManoRef)
			{
				const auto IM=ManoRef.GetCompactPoseIndex(Huesos);
				FVector P=Output.Pose.GetComponentSpaceTransform(H.GetCompactPoseIndex(Huesos)).GetLocation();
				for(const auto& B : OutBoneTransforms)
					if(B.BoneIndex==IM)
						return B.Transform.TransformPosition(Output.Pose.GetComponentSpaceTransform(IM).InverseTransformPosition(P));
				return P;
			};
			FVector Agarre=FMath::Lerp(Punto(Nudillo,Mano),Punto(Pulgar,Mano),.49);
			if(bArcoListo)
			{
				// Mismo centro que ArcoVisualJE::EnMano.
				const auto IM=Mano.GetCompactPoseIndex(Huesos);
				const FTransform M0=Output.Pose.GetComponentSpaceTransform(IM);
				FTransform M=M0;
				for(const auto& B : OutBoneTransforms) if(B.BoneIndex==IM) M=B.Transform;
				auto Local=[&](const TCHAR* H) { return M0.InverseTransformPosition(Output.Pose.GetComponentSpaceTransform(BrazoArco.FindChecked(H).GetCompactPoseIndex(Huesos)).GetLocation()); };
				Agarre=M.TransformPosition(ArcoVisualJE::FPalma(Local(TEXT("index_01_l")),Local(TEXT("middle_01_l")),Local(TEXT("pinky_01_l"))).Agarre().GetLocation());
			}
			const FVector Nudo=Punto(Ancla,ManoDer);
			const FVector Eje=Agarre-Nudo;
			const FVector Meta=Componente.InverseTransformPosition(Blanco)-Base;
			// Resolver el paralaje de la mano al rotar alrededor de la columna.
			const FVector D=Eje.GetSafeNormal();
			const FVector Lateral=FVector::VectorPlaneProject(Nudo-Base,D);
			const FVector Fuente=Lateral+D*FMath::Sqrt(FMath::Max(1.,Meta.SizeSquared()-Lateral.SizeSquared()));
			if(Eje.Size()>32 && Meta.Size()>35)
			{
				ObjetivoArco=FQuat::FindBetweenVectors(Fuente,Meta);
				ObjetivoArco.EnforceShortestArcWith(FQuat::Identity);
				const double Peso=FMath::SmoothStep(32.,59.,Eje.Size())*FMath::SmoothStep(.35,.8,D.Y);
				ObjetivoArco=FQuat::Slerp(FQuat::Identity,ObjetivoArco,Peso*FMath::Min(1.,1.30/FMath::Max(.001,ObjetivoArco.GetAngle())));
			}
		}
		GiroArco=FQuat::Slerp(GiroArco,ObjetivoArco,1.-FMath::Exp(-(bApunta?32.:16.)*Dt)).GetNormalized();
		for(auto& B : OutBoneTransforms)
		{
			B.Transform.SetLocation(Base+GiroArco.RotateVector(B.Transform.GetLocation()-Base));
			B.Transform.SetRotation(GiroArco*B.Transform.GetRotation());
		}
		Tronco.SetRotation(GiroArco*Tronco.GetRotation());
		OutBoneTransforms.Emplace(I,Tronco);
	}
	else GiroArco=FQuat::Identity;
	const FBoneReference* Refs[2][3] = { { &PieIzq, &BolaIzq, &ObjetivoIzq }, { &PieDer, &BolaDer, &ObjetivoDer } };

	for (int32 i = 0; i < 2; ++i)
	{
		FPie& P = Pies[i];
		const FCompactPoseBoneIndex IndicePie = Refs[i][0]->GetCompactPoseIndex(Huesos);
		const FCompactPoseBoneIndex IndiceBola = Refs[i][1]->GetCompactPoseIndex(Huesos);
		const FCompactPoseBoneIndex IndiceObjetivo = Refs[i][2]->GetCompactPoseIndex(Huesos);
		const FVector Pie = Output.Pose.GetComponentSpaceTransform(IndicePie).GetLocation();
		const FVector Bola = Output.Pose.GetComponentSpaceTransform(IndiceBola).GetLocation();
		FTransform Objetivo = Output.Pose.GetComponentSpaceTransform(IndiceObjetivo);

		// Donde quedaria la bola con el IK de ahora (la animacion mas el ajuste al terreno que ya tiene el objetivo).
		const FVector BolaMalla = Bola + (Objetivo.GetLocation() - Pie);
		const FVector BolaMundo = Componente.TransformPosition(BolaMalla);
		const float Velocidad = (P.bHayAnterior && Dt > 0.f) ? FVector::Dist2D(BolaMundo, P.Anterior) / Dt : BIG_NUMBER;
		const bool bTeletransporte = P.bHayAnterior && FVector::Dist(BolaMundo, P.Anterior) > 150.f;
		P.Anterior = BolaMundo;
		P.bHayAnterior = true;

		if (!bActivo || bTeletransporte || Dt <= 0.f)
		{
			PieEnPaso = INDEX_NONE;
			P.bClavado = false;
			P.Soltando = 0.f;
			P.bDespegueRapido = false;
			continue;
		}

		// Histéresis al apoyar y soltar. Evita perder el anclaje entre dos poses bajas.
		const float Umbral = FMath::Max(AltoApoyo,2.6f);
		// En una rampa la bola esta mas alta o mas baja que el tobillo: medir desde el suelo que tiene debajo.
		const bool bRampa = P.Normal.Z > .5f && P.Normal.Z < .995f;
		const FVector Punta = Bola - Pie;
		const float SueloBola = P.Suelo - (bRampa ? float((P.Normal.X*Punta.X + P.Normal.Y*Punta.Y)/P.Normal.Z) : 0.f);
		const float AltoBola = float(BolaMalla.Z) - (bRampa ? SueloBola : 0.f);
		const bool bAbajo = AltoBola < (P.bClavado ? Umbral+1.5f : Umbral);
		// Al parar tras un cruce de piernas, recolocar un único pie cada vez.
		// El otro sigue soportando el peso. Al interrumpir, soltar desde la pose visible.
		if (PieEnPaso == INDEX_NONE && bRecolocar && P.bClavado && bAbajo && Pies[1-i].bClavado &&
			FVector::Dist2D(BolaMundo,P.Clavo)>9.f)
		{
			// Empezar durante la mezcla hacia quieto: esperar a que termine arrastraba el pie hasta medio metro.
			// Un paso largo dura mas y sube mas.
			const float Largo=FMath::Min(FVector::Dist2D(BolaMundo,P.Clavo)+Velocidad*.12f,60.f);
			PieEnPaso=i;
			DuracionPaso=FMath::GetMappedRangeValueClamped(FVector2f(9.f,55.f),FVector2f(.205f,.31f),Largo);
			AlturaPaso=FMath::GetMappedRangeValueClamped(FVector2f(9.f,55.f),FVector2f(6.f,11.f),Largo);
			TiempoPaso=0.f;
		}
		if (PieEnPaso == i)
		{
			TiempoPaso = FMath::Min(1.f,TiempoPaso+Dt/DuracionPaso);
			const float Fase = FMath::SmoothStep(.12f,.88f,TiempoPaso);
			FVector Paso = (Componente.InverseTransformPosition(FVector(P.Clavo.X,P.Clavo.Y,BolaMundo.Z))-BolaMalla)*(1.f-Fase);
			Paso.Z += AlturaPaso*FMath::Sin(PI*TiempoPaso);
			if (!bRecolocar || TiempoPaso>=1.f)
			{
				PieEnPaso=INDEX_NONE;
				P.bClavado=false;
				P.bDespegueRapido=false;
				P.DesfaseAlSoltar=Paso.GetClampedToMaxSize(DistanciaSoltar);
				P.Soltando=TiempoPaso>=1.f ? 0.f : 1.f;
			}
			else
			{
				Objetivo.AddToTranslation(Paso);
				OutBoneTransforms.Emplace(IndiceObjetivo,Objetivo);
				continue;
			}
		}
		if (!P.bClavado)
		{
			// No volver a fijar el pie durante la primera mitad del despegue.
			if (bAbajo && P.Soltando <= (P.bDespegueRapido ? .1f : .5f) && Velocidad < VelocidadApoyo * 1.32f)
			{
				// Se clava donde se ve ahora (si venia volviendo de otro clavo, todavia no llego a la animacion).
				const FVector Visto = P.Soltando > 0.f ? P.DesfaseAlSoltar * FMath::SmoothStep(0.f, 1.f, P.Soltando) : FVector::ZeroVector;
				P.bClavado = true;
				P.bDespegueRapido = false;
				P.Clavo = Componente.TransformPosition(BolaMalla + Visto);
				P.Soltando = 0.f;
			}
		}
		// Mientras el otro pie da su paso, este aguanta el peso aunque la pose final quede lejos.
		else if (!bAbajo || FVector::Dist2D(BolaMundo, P.Clavo) > (bRecolocar && PieEnPaso!=INDEX_NONE ? 90.f : Velocidad>310.f ? FMath::Min(22.f,DistanciaSoltar) : DistanciaSoltar))
		{
			// La animacion levanta el pie (o se fue lejos): se suelta desde donde estaba clavado.
			P.bClavado = false;
			P.bDespegueRapido = bAbajo && (Velocidad>310.f || FVector::Dist2D(BolaMundo,P.Clavo)>12.f);
			P.Soltando = 1.f;
			P.DesfaseAlSoltar = (Componente.InverseTransformPosition(FVector(P.Clavo.X, P.Clavo.Y, BolaMundo.Z)) - BolaMalla).GetClampedToMaxSize(DistanciaSoltar);
		}

		FVector Desfase = FVector::ZeroVector;
		if (P.bClavado)
		{
			Desfase = Componente.InverseTransformPosition(FVector(P.Clavo.X, P.Clavo.Y, BolaMundo.Z)) - BolaMalla;
		}
		else if (P.Soltando > 0.f)
		{
			P.Soltando = FMath::Max(0.f, P.Soltando - Dt / FMath::Max(TiempoSoltar, 0.01f));
			Desfase = P.DesfaseAlSoltar * FMath::SmoothStep(0.f, 1.f, P.Soltando);
			// Al cambiar bruscamente de dirección, sacar la punta del piso antes de
			// recuperar la zancada. La altura ya aportada por el clip se descuenta.
			if (P.bDespegueRapido)
				Desfase.Z += FMath::Max(0.f, 9.f*FMath::Sin(PI*P.Soltando)-FMath::Max(0.f,AltoBola-Umbral));
		}
		{
			// Al detenerse y al caminar, el pie en vuelo pasa con altura en vez de rozar el piso.
			const float Meta = bPasoBajo && !P.bClavado ? 6.f*FMath::SmoothStep(120.f,520.f,Velocidad) : 0.f;
			P.Alzado = FMath::Lerp(P.Alzado,Meta,1.f-FMath::Exp(-(Meta>P.Alzado ? 40.f : 22.f)*Dt));
			// Mezclar dos poses apoyadas puede dejar la bola del pie bajo el piso.
			const float Minimo = SueloBola + P.Alzado;
			Desfase.Z += FMath::Clamp(Minimo-float(BolaMalla.Z+Desfase.Z),0.f,9.f);
		}
		if (P.Plano.Z > .5f && P.Plano.Z < .999f)
		{
			// El suelo se midio donde el pie estaba en el cuadro anterior. Al dar la vuelta en una rampa ya esta a un palmo, a otra altura.
			const FVector Va = Objetivo.GetLocation() + Desfase - P.Medido;
			Desfase.Z += FMath::Clamp(-(P.Plano.X*Va.X + P.Plano.Y*Va.Y)/P.Plano.Z, -14., 14.);
		}
		if (!Desfase.IsNearlyZero(0.01f))
		{
			Objetivo.AddToTranslation(Desfase);
			OutBoneTransforms.Add(FBoneTransform(IndiceObjetivo, Objetivo));
		}
	}
	OutBoneTransforms.Sort(FCompareBoneTransformIndex());
}
