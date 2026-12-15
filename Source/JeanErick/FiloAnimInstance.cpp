#include "FiloAnimInstance.h"

#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "BoneContainer.h"
#include "Animation/BoneReference.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
	const FName RanuraFilo(TEXT("DefaultSlot"));
	const TCHAR* Carpeta = TEXT("/Game/Personajes/Filo/Anims/");

	// Velocidades a las que se hicieron los ciclos en Blender (cm/s).
	constexpr float VelCaminar = 150.f;
	constexpr float VelCorrer = 780.f;

	float Acercar(float Actual, float Meta, float Rapidez, float Dt)
	{
		return FMath::Lerp(Actual, Meta, 1.f - FMath::Exp(-Rapidez * Dt));
	}

	float Suave01(float X)
	{
		X = FMath::Clamp(X, 0.f, 1.f);
		return X * X * (3.f - 2.f * X);
	}
}

FAnimInstanceProxy* UFiloAnimInstance::CreateAnimInstanceProxy()
{
	return new FFiloAnimProxy(this);
}

void UFiloAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FFiloAnimProxy*>(InProxy);
}

void FFiloAnimProxy::Initialize(UAnimInstance* InAnimInstance)
{
	FAnimInstanceProxy::Initialize(InAnimInstance);

	UFiloAnimInstance* Yo = Cast<UFiloAnimInstance>(InAnimInstance);
	if (!Yo)
	{
		return;
	}
	const TCHAR* Nombres[] = { TEXT("Filo_Idle"), TEXT("Filo_Caminar"), TEXT("Filo_Correr"), TEXT("Filo_Saltar"),
		TEXT("Filo_DobleSalto"), TEXT("Filo_Caer"), TEXT("Filo_Aterrizar") };
	if (Yo->Animaciones.Num() != UE_ARRAY_COUNT(Nombres))
	{
		Yo->Animaciones.Reset();
		for (const TCHAR* N : Nombres)
		{
			Yo->Animaciones.Add(LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("%s%s.%s"), Carpeta, N, N)));
		}
	}
	Idle = Yo->Animaciones[0];
	Caminar = Yo->Animaciones[1];
	Correr = Yo->Animaciones[2];
	Saltar = Yo->Animaciones[3];
	DobleSalto = Yo->Animaciones[4];
	Caer = Yo->Animaciones[5];
	Aterrizar = Yo->Animaciones[6];
	if (Caminar)
	{
		DurCaminar = FMath::Max(0.1f, Caminar->GetPlayLength());
	}
	if (Correr)
	{
		DurCorrer = FMath::Max(0.1f, Correr->GetPlayLength());
	}

	RegisterSlotNodeWithAnimInstance(RanuraFilo);
	ContadorSlot.SynchronizeWith(GetSlotNodeInitializationCounter());
	SerieHuesos = INDEX_NONE;
}

void FFiloAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);

	const ACharacter* C = Cast<ACharacter>(InAnimInstance->TryGetPawnOwner());
	if (!C)
	{
		return;
	}
	const UCharacterMovementComponent* Mov = C->GetCharacterMovement();
	VelMundo = C->GetVelocity();
	Velocidad = VelMundo.Size2D();
	VelZ = VelMundo.Z;
	bEnAire = Mov && Mov->IsFalling();
	bConInput = Mov && Mov->GetCurrentAcceleration().SizeSquared() > 1.f;
	Saltos = C->JumpCurrentCount;
}

void FFiloAnimProxy::Update(float Dt)
{
	if (!ContadorSlot.IsSynchronized_Counter(GetSlotNodeInitializationCounter()))
	{
		RegisterSlotNodeWithAnimInstance(RanuraFilo);
		ContadorSlot.SynchronizeWith(GetSlotNodeInitializationCounter());
	}
	GetSlotWeight(RanuraFilo, PesoSlot, PesoFuente, PesoTotal);
	UpdateSlotNodeWeight(RanuraFilo, PesoSlot, 1.f);

	if (Dt <= 0.f)
	{
		return;
	}

	// ---- en el piso: quieto -> caminar -> correr, con el paso sincronizado
	PesoMov = Acercar(PesoMov, FMath::Clamp(Velocidad / 140.f, 0.f, 1.f), 12.f, Dt);
	PesoCorrer = Acercar(PesoCorrer, FMath::Clamp((Velocidad - 170.f) / 330.f, 0.f, 1.f), 9.f, Dt);
	const float RitmoCam = FMath::Clamp(Velocidad / VelCaminar, 0.6f, 1.6f);
	const float RitmoCor = FMath::Clamp(Velocidad / VelCorrer, 0.75f, 1.3f);
	if (PesoMov > 0.01f)
	{
		Fase = FMath::Fmod(Fase + Dt * FMath::Lerp(RitmoCam / DurCaminar, RitmoCor / DurCorrer, PesoCorrer), 1.f);
	}
	else
	{
		Fase = 0.f;   // al arrancar, empieza con el pie derecho
	}
	TIdle += Dt;

	// ---- en el aire: salto, voltereta (segundo salto) o caida
	const bool bSaltoNuevo = Saltos > SaltosAntes;
	if (bSaltoNuevo)
	{
		if (bAireAntes && TAire > 0.08f)
		{
			Modo = EModoAire::Voltereta;
			TVolt = 0.f;
			PesoCaida = 0.f;
		}
		else
		{
			Modo = EModoAire::Salto;
			TSalto = 0.f;
			PesoCaida = 0.f;
		}
	}
	if (bEnAire && !bAireAntes)
	{
		TAire = 0.f;
		TCaer = 0.f;
		if (!bSaltoNuevo && Modo != EModoAire::Salto)
		{
			Modo = EModoAire::Caida;
			PesoCaida = 1.f;
		}
	}
	if (bEnAire)
	{
		TAire += Dt;
		TCaer += Dt;
		TSalto += Dt;
		TVolt += Dt;
		VelZAire = VelZ;
		float MetaCaida = 1.f;
		if (Modo == EModoAire::Salto)
		{
			MetaCaida = VelZ < 120.f ? 1.f : 0.f;
		}
		else if (Modo == EModoAire::Voltereta)
		{
			MetaCaida = TVolt > 0.62f ? 1.f : 0.f;
		}
		PesoCaida = Acercar(PesoCaida, MetaCaida, 5.f, Dt);
	}
	else if (bAireAntes)
	{
		// Aterrizo: amortigua mas fuerte si venia cayendo rapido, y menos si sigue corriendo.
		TAterriza = 0.f;
		FuerzaAterriza = FMath::Clamp(-VelZAire / 900.f, 0.35f, 1.f) * (1.f - 0.6f * PesoCorrer);
		Modo = EModoAire::Caida;
	}
	TAterriza += Dt;
	PesoAire = Acercar(PesoAire, bEnAire ? 1.f : 0.f, bEnAire ? 14.f : 30.f, Dt);
	bAireAntes = bEnAire;
	SaltosAntes = Saltos;

	// ---- ataques: si te mueves (o vas en el aire), las piernas siguen la locomocion
	const bool bCapa = bEnAire || (bConInput && Velocidad > 50.f);
	PesoCapa = Acercar(PesoCapa, bCapa ? 1.f : 0.f, 10.f, Dt);

	// ---- inclinarse hacia donde acelera (arrancar, frenar, curvas)
	const FVector Acel = (VelMundo - VelMundoAntes) / Dt;
	VelMundoAntes = VelMundo;
	FVector AcelMalla = GetComponentTransform().InverseTransformVectorNoScale(FVector(Acel.X, Acel.Y, 0.f));
	FVector2D Meta(0.f, 0.f);
	if (!bEnAire)
	{
		const float Factor = FMath::Clamp(Velocidad / 400.f, 0.f, 1.f);
		Meta = FVector2D(AcelMalla.X, AcelMalla.Y) * (12.f / 4200.f) * Factor;
		const float Largo = Meta.Size();
		if (Largo > 13.f)
		{
			Meta *= 13.f / Largo;
		}
	}
	Inclina.X = Acercar(Inclina.X, Meta.X, 7.f, Dt);
	Inclina.Y = Acercar(Inclina.Y, Meta.Y, 7.f, Dt);
}

void FFiloAnimProxy::Muestra(const UAnimSequence* Seq, float Tiempo, bool bCiclo, FPoseContext& Salida) const
{
	if (!Seq)
	{
		Salida.ResetToRefPose();
		return;
	}
	const float Largo = FMath::Max(Seq->GetPlayLength(), 0.01f);
	float T = bCiclo ? FMath::Fmod(Tiempo, Largo) : FMath::Clamp(Tiempo, 0.f, Largo);
	if (T < 0.f)
	{
		T += Largo;
	}
	FAnimationPoseData Datos(Salida);
	Seq->GetAnimationPose(Datos, FAnimExtractContext(static_cast<double>(T), false, FDeltaTimeRecord(), bCiclo));
}

void FFiloAnimProxy::Mezclar(FPoseContext& A, FPoseContext& B, float PesoB)
{
	if (PesoB <= ZERO_ANIMWEIGHT_THRESH)
	{
		return;
	}
	FAnimationPoseData DA(A);
	FAnimationPoseData DB(B);
	if (PesoB >= 1.f - ZERO_ANIMWEIGHT_THRESH)
	{
		A.Pose.CopyBonesFrom(B.Pose);
		A.Curve.CopyFrom(B.Curve);
		return;
	}
	FAnimationRuntime::BlendTwoPosesTogetherInPlace(DA, DB, 1.f - PesoB);
}

void FFiloAnimProxy::PrepararHuesos(const FBoneContainer& Huesos)
{
	SerieHuesos = Huesos.GetSerialNumber();
	auto Buscar = [&Huesos](const TCHAR* Nombre)
	{
		FBoneReference Ref(Nombre);
		Ref.Initialize(Huesos);
		return Ref.GetCompactPoseIndex(Huesos);
	};
	HRoot = Buscar(TEXT("root"));
	HPelvis = Buscar(TEXT("pelvis"));
	HColumna = Buscar(TEXT("spine_01"));

	const int32 Num = Huesos.GetCompactPoseNumBones();
	EsSuperior.Init(0, Num);
	for (int32 i = 0; i < Num; ++i)
	{
		const FCompactPoseBoneIndex Indice(i);
		if (Indice == HColumna)
		{
			EsSuperior[i] = 1;
			continue;
		}
		const FCompactPoseBoneIndex Padre = Huesos.GetParentBoneIndex(Indice);
		if (Padre.IsValid() && EsSuperior[Padre.GetInt()])
		{
			EsSuperior[i] = 1;
		}
	}
}

bool FFiloAnimProxy::Evaluate(FPoseContext& Output)
{
	const FBoneContainer& Huesos = Output.Pose.GetBoneContainer();
	if (Huesos.GetSerialNumber() != SerieHuesos || EsSuperior.Num() != Huesos.GetCompactPoseNumBones())
	{
		PrepararHuesos(Huesos);
	}

	// ---- 1) en el piso
	FPoseContext Loco(Output);
	Muestra(Idle, TIdle, true, Loco);
	if (PesoMov > 0.001f)
	{
		FPoseContext Mov(Output);
		Muestra(Caminar, Fase * DurCaminar, true, Mov);
		if (PesoCorrer > 0.001f)
		{
			FPoseContext Corre(Output);
			Muestra(Correr, Fase * DurCorrer, true, Corre);
			Mezclar(Mov, Corre, PesoCorrer);
		}
		Mezclar(Loco, Mov, PesoMov);
	}

	// ---- 2) en el aire
	if (PesoAire > 0.001f)
	{
		FPoseContext Aire(Output);
		Muestra(Caer, TCaer, true, Aire);
		if (Modo != EModoAire::Caida && PesoCaida < 0.999f)
		{
			FPoseContext Impulso(Output);
			if (Modo == EModoAire::Voltereta)
			{
				Muestra(DobleSalto, TVolt, false, Impulso);
			}
			else
			{
				Muestra(Saltar, TSalto, false, Impulso);
			}
			// Aire = mezcla del impulso con la caida segun PesoCaida
			Mezclar(Impulso, Aire, PesoCaida);
			Mezclar(Aire, Impulso, 1.f);
		}
		Mezclar(Loco, Aire, PesoAire);
	}

	// ---- 3) aterrizaje encima (se agacha y se recupera)
	if (TAterriza < 0.5f && FuerzaAterriza > 0.f)
	{
		const float T = TAterriza;
		const float Envolvente = T < 0.04f ? T / 0.04f : (T < 0.14f ? 1.f : 1.f - Suave01((T - 0.14f) / 0.32f));
		const float Peso = FuerzaAterriza * Envolvente;
		if (Peso > 0.001f)
		{
			FPoseContext Amortigua(Output);
			Muestra(Aterrizar, 0.03f + T * 0.9f, false, Amortigua);
			Mezclar(Loco, Amortigua, Peso);
		}
	}

	// ---- 4) ataques (montajes en DefaultSlot)
	if (PesoSlot > ZERO_ANIMWEIGHT_THRESH)
	{
		FPoseContext ConAtaque(Output);
		{
			FAnimationPoseData Fuente(Loco);
			FAnimationPoseData Destino(ConAtaque);
			SlotEvaluatePose(RanuraFilo, Fuente, PesoFuente, Destino, PesoSlot, PesoTotal);
		}
		if (PesoCapa > 0.001f && HRoot.IsValid() && HPelvis.IsValid() && HColumna.IsValid())
		{
			// El torso conserva la orientacion del ataque aunque la cadera ahora venga de la carrera.
			const FTransform PelvisAtaque = ConAtaque.Pose[HPelvis] * ConAtaque.Pose[HRoot];
			const FTransform PelvisLoco = Loco.Pose[HPelvis] * Loco.Pose[HRoot];
			const FTransform ColumnaAtaque = ConAtaque.Pose[HColumna];
			FTransform Columna = (ColumnaAtaque * PelvisAtaque).GetRelativeTransform(PelvisLoco);
			Columna.SetTranslation(ColumnaAtaque.GetTranslation());
			Columna.SetScale3D(ColumnaAtaque.GetScale3D());

			for (const FCompactPoseBoneIndex I : ConAtaque.Pose.ForEachBoneIndex())
			{
				if (!EsSuperior[I.GetInt()])
				{
					FTransform Mezcla;
					Mezcla.Blend(ConAtaque.Pose[I], Loco.Pose[I], PesoCapa);
					ConAtaque.Pose[I] = Mezcla;
				}
			}
			FTransform Mezcla;
			Mezcla.Blend(ColumnaAtaque, Columna, PesoCapa);
			ConAtaque.Pose[HColumna] = Mezcla;
		}
		Mezclar(Loco, ConAtaque, 1.f);
	}

	// ---- 5) inclinacion (gira todo el cuerpo alrededor de los pies)
	if (HRoot.IsValid() && Inclina.SizeSquared() > 0.0001f)
	{
		const FVector Eje = FVector::CrossProduct(FVector::UpVector, FVector(Inclina.X, Inclina.Y, 0.f)).GetSafeNormal();
		const FQuat Giro(Eje, FMath::DegreesToRadians(Inclina.Size()));
		FTransform& Raiz = Loco.Pose[HRoot];
		Raiz.SetRotation(Giro * Raiz.GetRotation());
		Raiz.SetTranslation(Giro.RotateVector(Raiz.GetTranslation()));
	}

	Output.Pose.CopyBonesFrom(Loco.Pose);
	Output.Curve.CopyFrom(Loco.Curve);
	Output.Pose.NormalizeRotations();
	return true;
}
