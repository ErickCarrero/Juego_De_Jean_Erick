#include "AnimNode_BloqueoPies.h"

#include "Animation/AnimInstanceProxy.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimNode_BloqueoPies)

void FAnimNode_BloqueoPies::UpdateInternal(const FAnimationUpdateContext& Context)
{
	FAnimNode_SkeletalControlBase::UpdateInternal(Context);
	Dt = Context.GetDeltaTime();
}

void FAnimNode_BloqueoPies::InitializeBoneReferences(const FBoneContainer& RequiredBones)
{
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
			P.bClavado = false;
			P.Soltando = 0.f;
			continue;
		}

		// Histéresis al apoyar y soltar. Evita perder el anclaje entre dos poses bajas.
		const float Umbral = FMath::Max(AltoApoyo,2.6f);
		const bool bAbajo = BolaMalla.Z < (P.bClavado ? Umbral+1.5f : Umbral);
		if (!P.bClavado)
		{
			if (bAbajo && Velocidad < VelocidadApoyo * 1.32f)
			{
				// Se clava donde se ve ahora (si venia volviendo de otro clavo, todavia no llego a la animacion).
				const FVector Visto = P.Soltando > 0.f ? P.DesfaseAlSoltar * FMath::SmoothStep(0.f, 1.f, P.Soltando) : FVector::ZeroVector;
				P.bClavado = true;
				P.Clavo = Componente.TransformPosition(BolaMalla + Visto);
				P.Soltando = 0.f;
			}
		}
		else if (!bAbajo || FVector::Dist2D(BolaMundo, P.Clavo) > DistanciaSoltar)
		{
			// La animacion levanta el pie (o se fue lejos): se suelta desde donde estaba clavado.
			P.bClavado = false;
			P.Soltando = 1.f;
			P.DesfaseAlSoltar = Componente.InverseTransformPosition(FVector(P.Clavo.X, P.Clavo.Y, BolaMundo.Z)) - BolaMalla;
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
		}
		if (!Desfase.IsNearlyZero(0.01f))
		{
			Objetivo.AddToTranslation(Desfase);
			OutBoneTransforms.Add(FBoneTransform(IndiceObjetivo, Objetivo));
		}
	}
	OutBoneTransforms.Sort(FCompareBoneTransformIndex());
}
