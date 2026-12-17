#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "PoseSearch/PoseSearchDatabase.h"
#include "PoseSearch/PoseSearchSchema.h"

namespace ConstructorFilo
{
	UAnimSequence* AnimFilo(const TCHAR* Nombre);
	UAnimSequence* AnimManiqui(const TCHAR* Carpeta, const TCHAR* Nombre);
	void Fallo(const FString& Mensaje);

	const FString DirectorioMM(TEXT("/Game/Personajes/Filo/Animacion/Busqueda"));

	template<class T> T* DatosMM(const FString& Nombre)
	{
		const FString Paquete = DirectorioMM / Nombre;
		if (T* Existente = LoadObject<T>(nullptr,*(Paquete+TEXT(".")+Nombre),nullptr,LOAD_NoWarn|LOAD_Quiet))
		{
			Existente->Modify();
			return Existente;
		}
		T* Nuevo = NewObject<T>(CreatePackage(*Paquete),*Nombre,RF_Public|RF_Standalone|RF_Transactional);
		FAssetRegistryModule::AssetCreated(Nuevo);
		Nuevo->MarkPackageDirty();
		return Nuevo;
	}

	enum class ETramo { Ciclo, Cauto, Salida, Parada, Inversion, CurvaIzq, CurvaDer };

	// Mantener siempre los originales sin desplazamiento para el grafo de reserva.
	// La trayectoria se hornea en el espacio de la malla. La cápsula sigue bajo CharacterMovement.
	static UAnimSequence* Hornear(const FString& Nombre,UAnimSequence* Base,UAnimSequence* Reposo,
		const FVector& Rumbo,float Rapidez,ETramo Tipo,UAnimSequence* Opuesta=nullptr)
	{
		const bool Curva = Tipo==ETramo::CurvaIzq || Tipo==ETramo::CurvaDer;
		if (!Base || !Reposo || ((Tipo==ETramo::Inversion || Curva) && !Opuesta)) return nullptr;
		const FString Ruta = DirectorioMM / Nombre + TEXT(".") + Nombre;
		UAnimSequence* Clip = LoadObject<UAnimSequence>(nullptr,*Ruta,nullptr,LOAD_NoWarn|LOAD_Quiet);
		if (!Clip) Clip = Cast<UAnimSequence>(FAssetToolsModule::GetModule().Get().DuplicateAsset(Nombre,DirectorioMM,Base));
		if (!Clip) return nullptr;
		const IAnimationDataModel* Modelo = Base->GetDataModel();
		const int32 N = Modelo->GetNumberOfKeys();
		const double Largo = Base->GetPlayLength();
		if (N<3 || Largo<=0.) return nullptr;
		Clip->Modify();
		Clip->bLoop = Tipo==ETramo::Ciclo || Tipo==ETramo::Cauto;
		Clip->bEnableRootMotion = true;
		Clip->bForceRootLock = true;
		Clip->RootMotionRootLock = ERootMotionRootLock::AnimFirstFrame;
		auto& Control = Clip->GetController();
		Control.OpenBracket(FText::FromString(TEXT("Trayectoria de Filo")),false);
		const FName Raiz = Base->GetSkeleton()->GetReferenceSkeleton().GetBoneName(0);
		if (!Clip->GetDataModel()->IsValidBoneTrackName(Raiz)) Control.AddBoneCurve(Raiz,false);
		TArray<FName> Huesos;
		if (Tipo!=ETramo::Ciclo) Modelo->GetBoneTrackNames(Huesos);
		Huesos.AddUnique(Raiz);
		const auto* Descanso = Reposo->GetDataModel();
		const auto* Cambio = Opuesta ? Opuesta->GetDataModel() : nullptr;
		bool Ok=true;
		for (FName H : Huesos)
		{
			if (H!=Raiz && (!Descanso->IsValidBoneTrackName(H) || (Cambio && !Cambio->IsValidBoneTrackName(H)))) continue;
			TArray<FVector> Pos,Esc;
			TArray<FQuat> Rot;
			for (int32 i=0;i<N;++i)
			{
				const double U=double(i)/(N-1);
				const double T=U*Largo;
				const double Rampa=FMath::Min(Largo*.46,Rapidez/2800.);
				// Integral de velocidad de una aceleración constante seguida de crucero.
				auto Avance=[Rampa](double S){ return S<Rampa ? .5*S*S/Rampa : S-.5*Rampa; };
				double Dist=T, Fase=U, Peso=1.;
				FVector Lateral=FVector::ZeroVector;
				if (Tipo==ETramo::Cauto) Peso=Rapidez/300.;
				else if (Curva)
				{
					// Curva de 90 grados: integrar la transferencia gradual de velocidad.
					const double Mitad=FMath::Min(.14,Largo*.23);
					const double Inicio=Largo*.5-Mitad;
					const double V=FMath::Clamp((T-Inicio)/(2.*Mitad),0.,1.);
					Peso=V*V*(3.-2.*V);
					const double Desvio=2.*Mitad*V*V*V*(1.-.5*V)+FMath::Max(0.,T-Inicio-2.*Mitad);
					Dist=T-Desvio;
					Lateral=Rumbo.RotateAngleAxis(Tipo==ETramo::CurvaDer?90.:-90.,FVector::UpVector)*Desvio;
				}
				else if (Tipo==ETramo::Salida)
				{
					Dist=Avance(T);
					Fase=Dist/Largo;
					Peso=FMath::SmoothStep(0.,Rampa,T);
				}
				else if (Tipo==ETramo::Parada)
				{
					Dist=Avance(Largo)-Avance(Largo-T);
					Fase=Dist/Largo;
					Peso=FMath::SmoothStep(0.,Rampa,Largo-T);
				}
				else if (Tipo==ETramo::Inversion)
				{
					const double Centro=Largo*.5;
					Dist=Avance(Centro)-Avance(FMath::Abs(T-Centro));
					Fase=Dist/Largo;
					Peso=FMath::SmoothStep(Centro-Rampa*.62,Centro+Rampa*.62,T);
				}
				FTransform X=FTransform::Identity;
				if (H==Raiz) X.SetTranslation((Rumbo*Dist+Lateral)*Rapidez);
				else
				{
					auto Evaluar=[H](const IAnimationDataModel* M,double F)
					{
						return M->EvaluateBoneTrackTransform(H,FFrameTime::FromDecimal((M->GetNumberOfKeys()-1)*F),EAnimInterpolationType::Linear);
					};
					const FTransform A=Evaluar(Modelo,Fase);
					if (Cambio) X.Blend(A,Evaluar(Cambio,Curva ? Fase : 1.-Fase),Peso);
					else X.Blend(Evaluar(Descanso,0.),A,Peso);
					// Flexión del centro de masa al cargar el apoyo de un cambio de sentido.
					if (Cambio && H==TEXT("pelvis")) X.AddToTranslation(FVector(0,0,(Curva?-9.:-20.)*Peso*(1.-Peso)));
				}
				Pos.Add(X.GetTranslation()); Rot.Add(X.GetRotation().GetNormalized()); Esc.Add(X.GetScale3D());
			}
			Ok &= Control.SetBoneTrackKeys(H,Pos,Rot,Esc,false);
		}
		Control.CloseBracket(false);
		Clip->PostEditChange();
		Clip->MarkPackageDirty();
		return Ok ? Clip : nullptr;
	}

	UPoseSearchDatabase* ConstruirBusqueda(USkeleton* Esq)
	{
		auto* Perfil=DatosMM<UPoseSearchSchema>(TEXT("PSS_Filo"));
		if (Perfil->GetRoledSkeletons().IsEmpty())
		{
			Perfil->AddSkeleton(Esq);
			Perfil->AddDefaultChannels();
			Perfil->PostEditChange();
		}
		auto* BD=DatosMM<UPoseSearchDatabase>(TEXT("PSD_Filo"));
		BD->Schema=Perfil;
		while (BD->GetNumAnimationAssets()>0) BD->RemoveAnimationAssetAt(BD->GetNumAnimationAssets()-1);
		UAnimSequence* Idle=AnimFilo(TEXT("Filo_Idle"));
		const TCHAR* Dirs[]={TEXT("Fwd"),TEXT("Fwd_Right"),TEXT("Right"),TEXT("Bwd_Right"),
			TEXT("Bwd"),TEXT("Bwd_Left"),TEXT("Left"),TEXT("Fwd_Left")};
		for (int32 i=0;i<8;++i)
		{
			const FVector Rumbo=FVector::RightVector.RotateAngleAxis(i*45.,FVector::UpVector);
			auto Agregar=[&](const TCHAR* Grupo,UAnimSequence* Base,float Vel,ETramo Tipo,UAnimSequence* Vuelta=nullptr)
			{
				const FString Nombre=FString::Printf(TEXT("MM_%s_%s"),Grupo,Dirs[i]);
				auto* Clip=Hornear(Nombre,Base,Idle,Rumbo,Vel,Tipo,Vuelta);
				if (!Clip) { Fallo(TEXT("Error horneando ")+Nombre); return; }
				FPoseSearchDatabaseAnimationAsset Entrada;
				Entrada.AnimAsset=Clip;
				// Evitar repetir largos tramos de crucero en los clips de transición.
				const float L=Clip->GetPlayLength();
				if (Tipo==ETramo::Salida) Entrada.SetSamplingRange(FFloatInterval(0.f,FMath::Min(L,.53f)));
				if (Tipo==ETramo::Parada) Entrada.SetSamplingRange(FFloatInterval(FMath::Max(0.f,L-.53f),L));
				if (Vuelta) Entrada.SetSamplingRange(FFloatInterval(FMath::Max(0.f,L*.5f-.38f),FMath::Min(L,L*.5f+.38f)));
				BD->AddAnimationAsset(Entrada);
			};
			auto* Paso=AnimManiqui(TEXT("Unarmed/Walk"),*FString::Printf(TEXT("MF_Unarmed_Walk_%s"),Dirs[i]));
			auto Trote=[&](int32 J){return AnimManiqui(TEXT("Unarmed/Jog"),*FString::Printf(TEXT("MF_Unarmed_Jog_%s"),Dirs[J]));};
			auto* Carrera=Trote(i);
			Agregar(TEXT("Caminar"),Paso,300,ETramo::Ciclo);
			Agregar(TEXT("Cauto"),Paso,174,ETramo::Cauto);
			Agregar(TEXT("Correr"),Carrera,600,ETramo::Ciclo);
			Agregar(TEXT("Arranque"),Carrera,600,ETramo::Salida);
			Agregar(TEXT("Freno"),Carrera,600,ETramo::Parada);
			Agregar(TEXT("Pivote"),Carrera,600,ETramo::Inversion,Trote((i+4)%8));
			Agregar(TEXT("CurvaIzq"),Carrera,600,ETramo::CurvaIzq,Trote((i+6)%8));
			Agregar(TEXT("CurvaDer"),Carrera,600,ETramo::CurvaDer,Trote((i+2)%8));
			if (i==0) Agregar(TEXT("Sprint"),AnimFilo(TEXT("Filo_SprintNinja")),800,ETramo::Ciclo);
		}
		BD->PostEditChange();
		BD->MarkPackageDirty();
		UE_LOG(LogTemp,Display,TEXT("FILO_BIBLIOTECA clips=%d canales=%d"),BD->GetNumAnimationAssets(),Perfil->GetChannels().Num());
		return BD;
	}
}
