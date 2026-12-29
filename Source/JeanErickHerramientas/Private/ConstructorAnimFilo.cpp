#include "ConstructorAnimFilo.h"

#include "FiloAnimInstance.h"

#include "AnimGraphNode_AnimDynamics.h"
#include "AnimGraphNode_BlendSpacePlayer.h"
#include "AnimGraphNode_BlendListByBool.h"
#include "AnimGraphNode_MotionMatching.h"
#include "AnimGraphNode_PoseSearchHistoryCollector.h"
#include "PoseSearch/PoseSearchDatabase.h"
#include "AnimGraphNode_BloqueoPies.h"
#include "AnimGraphNode_CopyBone.h"
#include "AnimGraphNode_Inertialization.h"
#include "AnimGraphNode_LayeredBoneBlend.h"
#include "AnimGraphNode_LegIK.h"
#include "AnimGraphNode_Mirror.h"
#include "AnimGraphNode_ModifyBone.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_SaveCachedPose.h"
#include "AnimGraphNode_SequenceEvaluator.h"
#include "AnimGraphNode_SequencePlayer.h"
#include "AnimGraphNode_Slot.h"
#include "AnimGraphNode_StateMachine.h"
#include "AnimGraphNode_StateResult.h"
#include "AnimGraphNode_TransitionResult.h"
#include "AnimGraphNode_TwoWayBlend.h"
#include "AnimGraphNode_UseCachedPose.h"
#include "AnimNotifyState_MotionWarping.h"
#include "AnimStateEntryNode.h"
#include "AnimStateNode.h"
#include "AnimStateTransitionNode.h"
#include "AnimationStateMachineGraph.h"
#include "AnimationTransitionGraph.h"
#include "AnimationRuntime.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationSettings.h"
#include "Animation/MirrorDataTable.h"
#include "Animation/BlendSpace.h"
#include "Animation/BlendSpace1D.h"
#include "Animation/Skeleton.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "BlendSpaceController.h"
#include "EdGraph/EdGraph.h"
#include "EdGraphSchema_K2.h"
#include "Engine/SkeletalMesh.h"
#include "Factories/AnimBlueprintFactory.h"
#include "Factories/AnimMontageFactory.h"
#include "Factories/BlendSpaceFactory1D.h"
#include "Factories/BlendSpaceFactoryNew.h"
#include "IAssetTools.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/CompilerResultsLog.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "RootMotionModifier_SkewWarp.h"
#include "UObject/Package.h"

namespace ConstructorFilo
{
	UPoseSearchDatabase* ConstruirBusqueda(USkeleton* Esq);
	const TCHAR* CarpetaAnimacion = TEXT("/Game/Personajes/Filo/Animacion");
	const TCHAR* CarpetaMontajes = TEXT("/Game/Personajes/Filo/Montajes");
	const TCHAR* CarpetaInput = TEXT("/Game/Input/Filo");
	const FName SlotCuerpo(TEXT("CuerpoCompleto"));
	const FName SlotNormal(TEXT("DefaultSlot"));

	FString Informe;
	int32 Errores = 0;

	void Anotar(const FString& Linea)
	{
		Informe += Linea + TEXT("\n");
		UE_LOG(LogTemp, Display, TEXT("ANIMFILO %s"), *Linea);
	}

	void Fallo(const FString& Linea)
	{
		++Errores;
		Anotar(TEXT("ERROR ") + Linea);
	}

	UAnimSequence* AnimFilo(const TCHAR* Nombre)
	{
		UAnimSequence* A = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Personajes/Filo/Anims/%s.%s"), Nombre, Nombre));
		if (!A)
		{
			Fallo(FString::Printf(TEXT("falta la animacion %s"), Nombre));
		}
		return A;
	}

	UAnimSequence* AnimManiqui(const TCHAR* Carpeta, const TCHAR* Nombre)
	{
		UAnimSequence* A = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Characters/Mannequins/Anims/%s/%s.%s"), Carpeta, Nombre, Nombre));
		if (!A)
		{
			Fallo(FString::Printf(TEXT("falta la animacion del maniqui %s/%s"), Carpeta, Nombre));
		}
		return A;
	}

	template <class T>
	T* CrearAsset(const FString& Nombre, const FString& Carpeta, UClass* Clase, UFactory* Fabrica)
	{
		IAssetTools& Herramientas = FAssetToolsModule::GetModule().Get();
		T* Nuevo = Cast<T>(Herramientas.CreateAsset(Nombre, Carpeta, Clase, Fabrica));
		if (!Nuevo)
		{
			Fallo(FString::Printf(TEXT("no se pudo crear %s/%s (ya existe?)"), *Carpeta, *Nombre));
		}
		return Nuevo;
	}

	/** Si el asset ya existe lo devuelve tal cual (para rehacerlo encima y no romper referencias); si no, lo crea. */
	template <class T>
	T* CrearOReusar(const FString& Nombre, const FString& Carpeta, UClass* Clase, UFactory* Fabrica)
	{
		const FString Ruta = Carpeta / Nombre + TEXT(".") + Nombre;
		if (T* Ya = LoadObject<T>(nullptr, *Ruta, nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			Anotar(FString::Printf(TEXT("%s ya existe: se rehace encima"), *Nombre));
			Ya->Modify();
			return Ya;
		}
		return CrearAsset<T>(Nombre, Carpeta, Clase, Fabrica);
	}

	// ------------------------------------------------------------------------------------ nodos y pines

	template <class T>
	T* Nodo(UEdGraph* Grafo, int32 X, int32 Y, TFunctionRef<void(T*)> Preparar)
	{
		FGraphNodeCreator<T> Creador(*Grafo);
		T* N = Creador.CreateNode(false);
		N->NodePosX = X;
		N->NodePosY = Y;
		Preparar(N);
		Creador.Finalize();
		return N;
	}

	template <class T>
	T* Nodo(UEdGraph* Grafo, int32 X, int32 Y)
	{
		return Nodo<T>(Grafo, X, Y, [](T*) {});
	}

	UEdGraphPin* Pin(UEdGraphNode* N, const TCHAR* Nombre, EEdGraphPinDirection Dir = EGPD_Input)
	{
		if (!N)
		{
			return nullptr;
		}
		for (UEdGraphPin* P : N->Pins)
		{
			if (P && P->Direction == Dir && P->PinName == FName(Nombre))
			{
				return P;
			}
		}
		FString Hay;
		for (UEdGraphPin* P : N->Pins)
		{
			if (P)
			{
				Hay += P->PinName.ToString() + (P->Direction == EGPD_Input ? TEXT("(in) ") : TEXT("(out) "));
			}
		}
		Fallo(FString::Printf(TEXT("no hay pin %s en %s; tiene: %s"), Nombre, *N->GetClass()->GetName(), *Hay));
		return nullptr;
	}

	UEdGraphPin* Salida(UEdGraphNode* N)
	{
		if (N)
		{
			for (UEdGraphPin* P : N->Pins)
			{
				if (P && P->Direction == EGPD_Output)
				{
					return P;
				}
			}
		}
		Fallo(FString::Printf(TEXT("%s no tiene salida"), N ? *N->GetClass()->GetName() : TEXT("(nulo)")));
		return nullptr;
	}

	void Unir(UEdGraphPin* A, UEdGraphPin* B)
	{
		if (!A || !B)
		{
			Fallo(TEXT("conexion con un pin que falta"));
			return;
		}
		if (!A->GetSchema()->TryCreateConnection(A, B))
		{
			Fallo(FString::Printf(TEXT("no se pudo conectar %s.%s con %s.%s"), *A->GetOwningNode()->GetClass()->GetName(), *A->PinName.ToString(),
				*B->GetOwningNode()->GetClass()->GetName(), *B->PinName.ToString()));
		}
	}

	void Valor(UEdGraphPin* P, const FString& V)
	{
		if (P)
		{
			P->GetSchema()->TrySetDefaultValue(*P, V);
		}
	}

	/** Nodo que lee una variable de UFiloAnimInstance (la clase base del ABP). */
	UEdGraphPin* Variable(UEdGraph* Grafo, const TCHAR* Nombre, int32 X, int32 Y)
	{
		const FName N(Nombre);
		if (!FindFProperty<FProperty>(UFiloAnimInstance::StaticClass(), N))
		{
			Fallo(FString::Printf(TEXT("UFiloAnimInstance no tiene la variable %s"), Nombre));
			return nullptr;
		}
		UK2Node_VariableGet* V = Nodo<UK2Node_VariableGet>(Grafo, X, Y, [&](UK2Node_VariableGet* Get) { Get->VariableReference.SetSelfMember(N); });
		return Pin(V, Nombre, EGPD_Output);
	}

	/** Grupo de pasos: las animaciones del grupo se alinean por las marcas de pisada (L y R) al mezclarse. */
	const FName GrupoPasos(TEXT("Pasos"));

	template <typename T>
	void EnGrupo(T& Reproductor, FName Grupo)
	{
		if (!Grupo.IsNone())
		{
			Reproductor.SetGroupName(Grupo);
			Reproductor.SetGroupRole(EAnimGroupRole::CanBeLeader);
			Reproductor.SetGroupMethod(EAnimSyncMethod::SyncGroup);
		}
	}

	UAnimGraphNode_SequencePlayer* Secuencia(UEdGraph* G, UAnimSequence* A, bool bBucle, int32 X, int32 Y, float Ritmo = 1.f, FName Grupo = NAME_None)
	{
		return Nodo<UAnimGraphNode_SequencePlayer>(G, X, Y, [&](UAnimGraphNode_SequencePlayer* N)
		{
			N->Node.SetSequence(A);
			N->Node.SetLoopAnimation(bBucle);
			N->Node.SetPlayRate(Ritmo);
			EnGrupo(N->Node, Grupo);
		});
	}

	UAnimGraphNode_BlendSpacePlayer* Mezcla(UEdGraph* G, UBlendSpace* BS, int32 X, int32 Y, FName Grupo = NAME_None)
	{
		return Nodo<UAnimGraphNode_BlendSpacePlayer>(G, X, Y, [&](UAnimGraphNode_BlendSpacePlayer* N)
		{
			N->Node.SetBlendSpace(BS);
			N->Node.SetLoop(true);
			EnGrupo(N->Node, Grupo);
		});
	}

	/** Capa por huesos: la pose B se pone desde el hueso dado hacia abajo (con el peso dado). */
	UAnimGraphNode_LayeredBoneBlend* Capa(UEdGraph* G, FName Hueso, float Peso, bool bRotacionMalla, int32 X, int32 Y)
	{
		UAnimGraphNode_LayeredBoneBlend* N = Nodo<UAnimGraphNode_LayeredBoneBlend>(G, X, Y, [&](UAnimGraphNode_LayeredBoneBlend* L)
		{
			if (L->Node.LayerSetup.Num() < 1)
			{
				L->Node.LayerSetup.SetNum(1);
			}
			if (L->Node.BlendWeights.Num() < 1)
			{
				L->Node.BlendWeights.SetNum(1);
			}
			FBranchFilter Filtro;
			Filtro.BoneName = Hueso;
			Filtro.BlendDepth = 0;
			L->Node.LayerSetup[0].BranchFilters = { Filtro };
			L->Node.BlendWeights[0] = Peso;
			L->Node.bMeshSpaceRotationBlend = bRotacionMalla;
		});
		Valor(Pin(N, TEXT("BlendWeights_0")), FString::SanitizeFloat(Peso));
		return N;
	}

	UAnimGraphNode_ModifyBone* Hueso(UEdGraph* G, FName Nombre, bool bGira, bool bMueve, int32 X, int32 Y)
	{
		return Nodo<UAnimGraphNode_ModifyBone>(G, X, Y, [&](UAnimGraphNode_ModifyBone* N)
		{
			N->Node.BoneToModify.BoneName = Nombre;
			N->Node.RotationMode = bGira ? BMM_Additive : BMM_Ignore;
			N->Node.RotationSpace = BCS_ComponentSpace;
			N->Node.TranslationMode = bMueve ? BMM_Additive : BMM_Ignore;
			N->Node.TranslationSpace = BCS_ComponentSpace;
			N->Node.ScaleMode = BMM_Ignore;
		});
	}

	// ------------------------------------------------------------------------------------ maquina de estados

	struct FMaquina
	{
		UAnimationStateMachineGraph* Grafo = nullptr;
		TMap<FName, UAnimStateNode*> Estados;

		UAnimStateNode* Estado(const TCHAR* Nombre, int32 X, int32 Y, bool bReiniciar = true)
		{
			UAnimStateNode* S = Nodo<UAnimStateNode>(Grafo, X, Y);
			S->OnRenameNode(Nombre);
			S->bAlwaysResetOnEntry = bReiniciar;
			Estados.Add(FName(Nombre), S);
			return S;
		}

		void Transicion(const TCHAR* De, const TCHAR* A, const TCHAR* Regla, float Fundido, int32 Prioridad = 1)
		{
			UAnimStateNode* SDe = Estados.FindRef(FName(De));
			UAnimStateNode* SA = Estados.FindRef(FName(A));
			if (!SDe || !SA)
			{
				Fallo(FString::Printf(TEXT("transicion %s -> %s: falta un estado"), De, A));
				return;
			}
			UAnimStateTransitionNode* T = Nodo<UAnimStateTransitionNode>(Grafo, (SDe->NodePosX + SA->NodePosX) / 2, (SDe->NodePosY + SA->NodePosY) / 2);
			T->CreateConnections(SDe, SA);
			T->CrossfadeDuration = Fundido;
			// Por inercia: el estado nuevo manda desde el primer cuadro y el nodo de inercia (tras la maquina) funde lo que quedaba.
			// Con el fundido cruzado las dos poses se promediaban y los pies patinaban durante la mezcla.
			if (Fundido > 0.f) T->LogicType = ETransitionLogicType::TLT_Inertialization;
			T->BlendMode = EAlphaBlendOption::HermiteCubic;
			T->PriorityOrder = Prioridad;
			T->bAutomaticRuleBasedOnSequencePlayerInState = false;
			UAnimationTransitionGraph* TG = Cast<UAnimationTransitionGraph>(T->BoundGraph);
			UAnimGraphNode_TransitionResult* R = TG ? TG->GetResultNode() : nullptr;
			if (!R)
			{
				Fallo(FString::Printf(TEXT("transicion %s -> %s sin grafo de regla"), De, A));
				return;
			}
			Unir(Variable(TG, Regla, R->NodePosX - 300, R->NodePosY), Pin(R, TEXT("bCanEnterTransition")));
		}
	};

	// ------------------------------------------------------------------------------------ blend spaces

	UBlendSpace* CrearMover(USkeleton* Esq)
	{
		UBlendSpaceFactoryNew* F = NewObject<UBlendSpaceFactoryNew>();
		F->TargetSkeleton = Esq;
		UBlendSpace* BS = CrearOReusar<UBlendSpace>(TEXT("BS_Filo_Mover"), CarpetaAnimacion, UBlendSpace::StaticClass(), F);
		if (!BS)
		{
			return nullptr;
		}
		UBlendSpaceController* C = UBlendSpaceController::Get(BS);
		C->ClearSamples(false);
		FBlendParameter Dir;
		Dir.DisplayName = TEXT("Direccion");
		Dir.Min = -180.f;
		Dir.Max = 180.f;
		Dir.GridNum = 8;
		Dir.bSnapToGrid = true;
		Dir.bWrapInput = true;
		FBlendParameter Vel;
		Vel.DisplayName = TEXT("Velocidad");
		Vel.Min = 0.f;
		Vel.Max = 600.f;
		Vel.GridNum = 4;
		Vel.bSnapToGrid = true;
		Vel.bWrapInput = false;
		C->SetAxisParameter(0, Dir, false);
		C->SetAxisParameter(1, Vel, false);
		// El suavizado de la direccion ya lo hace UFiloAnimInstance (por el camino corto, sin dar la vuelta).
		BS->InterpolationParam[0].InterpolationTime = 0.f;
		BS->InterpolationParam[1].InterpolationTime = 0.f;

		struct FDir
		{
			float Angulo;
			const TCHAR* Sufijo;
		};
		static const FDir Dirs[] = {
			{ -180.f, TEXT("Bwd") }, { -135.f, TEXT("Bwd_Left") }, { -90.f, TEXT("Left") }, { -45.f, TEXT("Fwd_Left") }, { 0.f, TEXT("Fwd") },
			{ 45.f, TEXT("Fwd_Right") }, { 90.f, TEXT("Right") }, { 135.f, TEXT("Bwd_Right") }, { 180.f, TEXT("Bwd") },
		};
		UAnimSequence* Quieto = AnimFilo(TEXT("Filo_Idle"));
		int32 Muestras = 0;
		for (const FDir& D : Dirs)
		{
			UAnimSequence* Camina = AnimManiqui(TEXT("Unarmed/Walk"), *FString::Printf(TEXT("MF_Unarmed_Walk_%s"), D.Sufijo));
			UAnimSequence* Trota = AnimManiqui(TEXT("Unarmed/Jog"), *FString::Printf(TEXT("MF_Unarmed_Jog_%s"), D.Sufijo));
			Muestras += C->AddAnimationSample(Quieto, FVector(D.Angulo, 0.f, 0.f), false) != INDEX_NONE;
			Muestras += C->AddAnimationSample(Camina, FVector(D.Angulo, 300.f, 0.f), false) != INDEX_NONE;
			Muestras += C->AddAnimationSample(Trota, FVector(D.Angulo, 600.f, 0.f), false) != INDEX_NONE;
		}
		Anotar(FString::Printf(TEXT("BS_Filo_Mover: %d muestras (de 27)"), Muestras));
		if (Muestras != 27)
		{
			Fallo(TEXT("BS_Filo_Mover no acepto todas las muestras"));
		}
		BS->MarkPackageDirty();
		return BS;
	}

	UBlendSpace1D* CrearSprint(USkeleton* Esq, const TCHAR* Nombre = TEXT("BS_Filo_Sprint"), const TCHAR* Carrera = TEXT("Filo_SprintNinja"))
	{
		UBlendSpaceFactory1D* F = NewObject<UBlendSpaceFactory1D>();
		F->TargetSkeleton = Esq;
		UBlendSpace1D* BS = CrearOReusar<UBlendSpace1D>(Nombre, CarpetaAnimacion, UBlendSpace1D::StaticClass(), F);
		if (!BS)
		{
			return nullptr;
		}
		UBlendSpaceController* C = UBlendSpaceController::Get(BS);
		C->ClearSamples(false);
		FBlendParameter Vel;
		Vel.DisplayName = TEXT("Velocidad");
		Vel.Min = 600.f;
		Vel.Max = 800.f;
		Vel.GridNum = 1;
		Vel.bSnapToGrid = true;
		C->SetAxisParameter(0, Vel, false);
		BS->InterpolationParam[0].InterpolationTime = 0.f;
		int32 Muestras = 0;
		// De 600 (el mismo trote de "Mover": la entrada al sprint no cambia nada) a 800 (ninja run). Las dos llevan
		// marcadores R/L en los apoyos, asi la mezcla sincroniza los pies; cada una avanza a la velocidad de su
		// muestra, asi a cualquier velocidad intermedia la zancada va con el avance real.
		Muestras += C->AddAnimationSample(AnimManiqui(TEXT("Unarmed/Jog"), TEXT("MF_Unarmed_Jog_Fwd")), FVector(600.f, 0.f, 0.f), false) != INDEX_NONE;
		Muestras += C->AddAnimationSample(AnimFilo(Carrera), FVector(800.f, 0.f, 0.f), false) != INDEX_NONE;
		Anotar(FString::Printf(TEXT("%s: %d muestras (de 2)"), Nombre, Muestras));
		if (Muestras != 2)
		{
			Fallo(TEXT("BS_Filo_Sprint no acepto todas las muestras"));
		}
		BS->MarkPackageDirty();
		return BS;
	}

	// ------------------------------------------------------------------------------------ montajes

	UAnimMontage* CrearMontaje(const TCHAR* Nombre, USkeleton* Esq, USkeletalMesh* Malla, const TArray<UAnimSequence*>& Anims, const TArray<FName>& Secciones,
		FName Slot, float Entrada, float Salida, bool bAutoSalida)
	{
		if (Anims.Num() == 0 || Anims.Contains(nullptr))
		{
			Fallo(FString::Printf(TEXT("%s: faltan animaciones"), Nombre));
			return nullptr;
		}
		UAnimMontageFactory* F = NewObject<UAnimMontageFactory>();
		F->TargetSkeleton = Esq;
		F->SourceAnimation = Anims[0];
		F->PreviewSkeletalMesh = Malla;
		UAnimMontage* M = CrearOReusar<UAnimMontage>(Nombre, CarpetaMontajes, UAnimMontage::StaticClass(), F);
		if (!M)
		{
			return nullptr;
		}
		// Pista y secciones desde cero (sirve igual para uno nuevo que para uno que se rehace).
		M->SlotAnimTracks.SetNum(1);
		FSlotAnimationTrack& Pista = M->SlotAnimTracks[0];
		Pista.SlotName = Slot;
		Pista.AnimTrack.AnimSegments.Reset();
		float Inicio = 0.f;
		TArray<float> Inicios;
		for (UAnimSequence* A : Anims)
		{
			FAnimSegment Tramo;
			Tramo.SetAnimReference(A, true);
			Tramo.StartPos = Inicio;
			Pista.AnimTrack.AnimSegments.Add(Tramo);
			Inicios.Add(Inicio);
			Inicio += A->GetPlayLength();
		}
		M->Notifies.Reset();
		M->SetCompositeLength(M->CalculateSequenceLength());
		M->CompositeSections.Reset();
		for (int32 i = 0; i < Secciones.Num() && i < Inicios.Num(); ++i)
		{
			M->AddAnimCompositeSection(Secciones[i], Inicios[i]);
		}
		// Cada seccion termina el montaje (el combo salta a la que toca).
		for (FCompositeSection& S : M->CompositeSections)
		{
			S.NextSectionName = NAME_None;
		}
		M->BlendIn.SetBlendTime(Entrada);
		M->BlendIn.SetBlendOption(EAlphaBlendOption::HermiteCubic);
		M->BlendOut.SetBlendTime(Salida);
		M->BlendOut.SetBlendOption(EAlphaBlendOption::HermiteCubic);
		M->bEnableAutoBlendOut = bAutoSalida;
		M->RefreshCacheData();
		M->MarkPackageDirty();
		Anotar(FString::Printf(TEXT("%s: %.2f s, %d secciones, slot %s, root motion %d"), Nombre, M->GetPlayLength(), M->CompositeSections.Num(),
			*Slot.ToString(), M->HasRootMotion() ? 1 : 0));
		return M;
	}

	void PonerWarping(UAnimMontage* M, float Desde, float Hasta, bool bGirar = true)
	{
		if (!M)
		{
			return;
		}
		if (M->AnimNotifyTracks.Num() == 0)
		{
			M->AnimNotifyTracks.Add(FAnimNotifyTrack(TEXT("1"), FLinearColor::White));
		}
		UAnimNotifyState_MotionWarping* Aviso = NewObject<UAnimNotifyState_MotionWarping>(M, NAME_None, RF_Transactional);
		URootMotionModifier_SkewWarp* Warp = NewObject<URootMotionModifier_SkewWarp>(Aviso, NAME_None, RF_Transactional);
		Warp->WarpTargetName = TEXT("Objetivo");
		Warp->bWarpTranslation = true;
		Warp->bIgnoreZAxis = true;
		Warp->bWarpRotation = bGirar;
		Aviso->RootMotionModifier = Warp;
		FAnimNotifyEvent& Ev = M->Notifies.AddDefaulted_GetRef();
		Ev.NotifyName = TEXT("MotionWarping");
		Ev.Link(M, Desde);
		Ev.TrackIndex = 0;
		Ev.NotifyStateClass = Aviso;
		Ev.SetDuration(Hasta - Desde);
		Ev.EndLink.Link(M, Hasta);
		M->RefreshCacheData();
		Anotar(FString::Printf(TEXT("%s: Motion Warping 'Objetivo' de %.2f a %.2f s"), *M->GetName(), Desde, Hasta));
	}

	// ------------------------------------------------------------------------------------ controles

	UInputAction* Accion(const TCHAR* Nombre)
	{
		const FString Ruta = FString(CarpetaInput) / Nombre;
		if (UInputAction* Ya = LoadObject<UInputAction>(nullptr, *(Ruta + TEXT(".") + Nombre)))
		{
			return Ya;
		}
		UPackage* Paquete = CreatePackage(*Ruta);
		UInputAction* A = NewObject<UInputAction>(Paquete, Nombre, RF_Public | RF_Standalone | RF_Transactional);
		A->ValueType = EInputActionValueType::Boolean;
		FAssetRegistryModule::AssetCreated(A);
		Paquete->MarkPackageDirty();
		return A;
	}

	void CrearControles()
	{
		struct FControl
		{
			const TCHAR* Accion;
			TArray<FKey> Teclas;
		};
		const TArray<FControl> Controles = {
			{ TEXT("IA_Filo_AtaqueLigero"), { EKeys::LeftMouseButton, EKeys::Gamepad_FaceButton_Left } },
			{ TEXT("IA_Filo_AtaqueFuerte"), { EKeys::F, EKeys::Gamepad_FaceButton_Top } },
			{ TEXT("IA_Filo_Guardia"), { EKeys::RightMouseButton, EKeys::Gamepad_RightTrigger } },
			{ TEXT("IA_Filo_PasoFantasma"), { EKeys::Q, EKeys::Gamepad_RightShoulder } },
			{ TEXT("IA_Filo_Circulo"), { EKeys::R, EKeys::Gamepad_LeftShoulder } },
			{ TEXT("IA_Filo_Esquivar"), { EKeys::LeftControl, EKeys::ThumbMouseButton, EKeys::Gamepad_FaceButton_Right } },
			{ TEXT("IA_Filo_Sprint"), { EKeys::LeftShift, EKeys::Gamepad_LeftThumbstick } },
			{ TEXT("IA_Filo_Caminar"), { EKeys::LeftAlt } },
		};
		const FString RutaMapa = FString(CarpetaInput) / TEXT("IMC_Filo");
		UInputMappingContext* Mapa = LoadObject<UInputMappingContext>(nullptr, *(RutaMapa + TEXT(".IMC_Filo")));
		if (!Mapa)
		{
			UPackage* Paquete = CreatePackage(*RutaMapa);
			Mapa = NewObject<UInputMappingContext>(Paquete, TEXT("IMC_Filo"), RF_Public | RF_Standalone | RF_Transactional);
			FAssetRegistryModule::AssetCreated(Mapa);
		}
		Mapa->UnmapAll();
		int32 N = 0;
		for (const FControl& C : Controles)
		{
			UInputAction* A = Accion(C.Accion);
			for (const FKey& K : C.Teclas)
			{
				Mapa->MapKey(A, K);
				++N;
			}
		}
		Mapa->MarkPackageDirty();
		Anotar(FString::Printf(TEXT("IMC_Filo: %d acciones, %d teclas"), Controles.Num(), N));
	}

	/** Tabla de espejo del esqueleto (los huesos _l con los _r): sirve para usar una animacion con el otro pie. */
	UMirrorDataTable* CrearEspejo(USkeleton* Esq)
	{
		const FString Nombre = TEXT("MDT_Filo");
		const FString Paquete = FString(CarpetaAnimacion) / Nombre;
		UMirrorDataTable* T = LoadObject<UMirrorDataTable>(nullptr, *(Paquete + TEXT(".") + Nombre), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!T)
		{
			T = NewObject<UMirrorDataTable>(CreatePackage(*Paquete), *Nombre, RF_Public | RF_Standalone | RF_Transactional);
			FAssetRegistryModule::AssetCreated(T);
		}
		T->Modify();
		T->RowStruct = FindObject<UScriptStruct>(nullptr, TEXT("/Script/Engine.MirrorTableRow"));
		T->Skeleton = Esq;
		T->MirrorAxis = EAxis::X; // en la malla del maniqui X es el costado
		T->MirrorFindReplaceExpressions = UAnimationSettings::Get()->MirrorFindReplaceExpressions;
		T->UpdateFromFindReplaceExpressions(UMirrorDataTable::FFindReplaceOptions::Sync());
		T->MarkPackageDirty();
		Anotar(FString::Printf(TEXT("MDT_Filo: %d filas de espejo"), T->GetRowMap().Num()));
		if (T->GetRowMap().Num() < 10)
		{
			Fallo(TEXT("la tabla de espejo quedo casi vacia"));
		}
		return T;
	}

	/** Muestra como entrada (pin) una propiedad del nodo que viene escondida, para conectarle una variable. */
	void MostrarPin(UAnimGraphNode_Base* N, FName Propiedad)
	{
		bool bHay = false;
		for (FOptionalPinFromProperty& P : N->ShowPinForProperties)
		{
			if (P.PropertyName == Propiedad)
			{
				P.bShowPin = true;
				bHay = true;
			}
		}
		if (!bHay)
		{
			Fallo(FString::Printf(TEXT("%s no tiene la propiedad %s"), *N->GetName(), *Propiedad.ToString()));
		}
		N->ReconstructNode();
	}

	// ------------------------------------------------------------------------------------ Animation Blueprint

	void ArmarEstados(FMaquina& M, UBlendSpace* BSMover, UBlendSpace1D* BSSprint, UBlendSpace1D* BSKatana, UMirrorDataTable* Espejo, UPoseSearchDatabase* Biblioteca)
	{
		UAnimSequence* Brazo = AnimFilo(TEXT("Filo_BrazoKatana"));

		// Contenido de cada estado: lo que entra en su "Output Animation Pose".
		auto Simple = [&](const TCHAR* Estado, const TCHAR* Anim, bool bBucle, int32 X, int32 Y, float Ritmo = 1.f, FName Grupo = NAME_None, const TCHAR* VarRitmo = nullptr)
		{
			UAnimStateNode* S = M.Estado(Estado, X, Y);
			UAnimGraphNode_SequencePlayer* P = Secuencia(S->BoundGraph, AnimFilo(Anim), bBucle, -300, 0, Ritmo, Grupo);
			if (VarRitmo)
			{
				MostrarPin(P, TEXT("PlayRate"));
				Unir(Variable(S->BoundGraph, VarRitmo, -600, 100), Pin(P, TEXT("PlayRate")));
			}
			Unir(Salida(P), S->GetPoseSinkPinInsideState());
		};
		// Moverse (trote o caminar en 8 direcciones) con el brazo de la katana encima.
		auto ConBrazo = [&](const TCHAR* Estado, UBlendSpace* BS, bool b2D, int32 X, int32 Y, const TCHAR* VarPesoBrazo = nullptr)
		{
			UAnimStateNode* S = M.Estado(Estado, X, Y, false);
			UEdGraph* G = S->BoundGraph;
			UAnimGraphNode_BlendSpacePlayer* Mez = Mezcla(G, BS, -1150, -100, GrupoPasos);
			if (b2D)
			{
				Unir(Variable(G, TEXT("Direccion"), -1450, -100), Pin(Mez, TEXT("X")));
				Unir(Variable(G, TEXT("Velocidad"), -1450, 0), Pin(Mez, TEXT("Y")));
			}
			else
			{
				Unir(Variable(G, TEXT("Velocidad"), -1450, -100), Pin(Mez, TEXT("X")));
			}
			UEdGraphNode* Reserva = Mez;
			if (!b2D)
			{
				// Katana en la mano o en la vaina: dos zancadas con las mismas marcas de pisada.
				UAnimGraphNode_BlendSpacePlayer* Armada = Mezcla(G, BSKatana, -1150, 150, GrupoPasos);
				Unir(Variable(G, TEXT("Velocidad"), -1450, 150), Pin(Armada, TEXT("X")));
				auto* Dos = Nodo<UAnimGraphNode_TwoWayBlend>(G, -900, 0);
				Unir(Salida(Armada), Pin(Dos, TEXT("A")));
				Unir(Salida(Mez), Pin(Dos, TEXT("B")));
				Unir(Variable(G, TEXT("PesoNinja"), -1150, 330), Pin(Dos, TEXT("Alpha")));
				Reserva = Dos;
			}
			UAnimGraphNode_SequencePlayer* PBrazo = Secuencia(G, Brazo, true, -700, 150);
			UAnimGraphNode_LayeredBoneBlend* L = Capa(G, TEXT("clavicle_r"), 0.9f, false, -340, 0);
			if (VarPesoBrazo)
			{
				Unir(Variable(G, VarPesoBrazo, -700, 300), Pin(L, TEXT("BlendWeights_0")));
			}
			auto* Selector = Nodo<UAnimGraphNode_BlendListByBool>(G,-740,-280);
			auto* Buscar = Nodo<UAnimGraphNode_MotionMatching>(G,-1150,-580,[&](UAnimGraphNode_MotionMatching* N)
			{
				// Las propiedades del nodo de Epic son privadas pero editables en el grafo.
				auto* Campo = FindFProperty<FStructProperty>(N->GetClass(),TEXT("Node"));
				void* Datos = Campo->ContainerPtrToValuePtr<void>(N);
				FindFProperty<FObjectPropertyBase>(Campo->Struct,TEXT("Database"))->SetObjectPropertyValue_InContainer(Datos,Biblioteca);
				FindFProperty<FFloatProperty>(Campo->Struct,TEXT("BlendTime"))->SetPropertyValue_InContainer(Datos,.135f);
				FindFProperty<FFloatProperty>(Campo->Struct,TEXT("SearchThrottleTime"))->SetPropertyValue_InContainer(Datos,.033f);
				*FindFProperty<FStructProperty>(Campo->Struct,TEXT("PlayRate"))->ContainerPtrToValuePtr<FFloatInterval>(Datos)=FFloatInterval(.84f,b2D ? 1.16f : 1.42f);   // el trote de sprint acelera el paso para no patinar
			});
			// En la ninja la búsqueda elegía el trote por parecido y tapaba la carrera de Filo.
			Unir(Variable(G,b2D ? TEXT("bBusquedaActiva") : TEXT("bBusquedaSprint"),-1150,-270),Pin(Selector,TEXT("bActiveValue")));
			Unir(Salida(Buscar),Pin(Selector,TEXT("BlendPose_0")));
			Unir(Salida(Reserva),Pin(Selector,TEXT("BlendPose_1")));
			Unir(Salida(Selector), Pin(L, TEXT("BasePose")));
			Unir(Salida(PBrazo), Pin(L, TEXT("BlendPoses_0")));
			Unir(Salida(L), S->GetPoseSinkPinInsideState());
		};

		{
			// Filo y Archer comparten el grafo: cada uno espera con su propio reposo.
			UAnimStateNode* S = M.Estado(TEXT("Quieto"), 0, 0);
			UAnimSequence* Archer = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Personajes/Siro/Siro_Reposo.Siro_Reposo"));
			if (!Archer)
			{
				Fallo(TEXT("falta la animacion Siro_Reposo (Arte/Ritmo/ImportarRitmo.py -SoloReposos)"));
			}
			auto* Dos = Nodo<UAnimGraphNode_TwoWayBlend>(S->BoundGraph, -300, 0);
			Unir(Salida(Secuencia(S->BoundGraph, Archer, true, -650, -100)), Pin(Dos, TEXT("A")));
			Unir(Salida(Secuencia(S->BoundGraph, AnimFilo(TEXT("Filo_Idle")), true, -650, 100)), Pin(Dos, TEXT("B")));
			Unir(Variable(S->BoundGraph, TEXT("PesoDosManos"), -650, 300), Pin(Dos, TEXT("Alpha")));
			Unir(Salida(Dos), S->GetPoseSinkPinInsideState());
		}
		Simple(TEXT("ArrancarCorrer"), TEXT("Filo_ArrancarCorrer"), false, 350, -250, 1.f, GrupoPasos, TEXT("RitmoArranque"));
		Simple(TEXT("ArrancarCaminar"), TEXT("Filo_ArrancarCaminar"), false, 350, 250, 1.f, GrupoPasos, TEXT("RitmoArranque"));
		ConBrazo(TEXT("Mover"), BSMover, true, 700, 0);
		// Sprint: el brazo de la katana va fijo con el trote y bracea con la animacion ninja a medida que acelera.
		ConBrazo(TEXT("Sprint"), BSSprint, false, 1050, 0, TEXT("PesoBrazoSprint"));
		{
			// Frenar: la animacion avanza segun lo que frena el personaje (TiempoFrenar), asi los pies no patinan.
			UAnimStateNode* S = M.Estado(TEXT("Frenar"), 700, 400);
			UAnimGraphNode_SequenceEvaluator* E = Nodo<UAnimGraphNode_SequenceEvaluator>(S->BoundGraph, -300, 0, [&](UAnimGraphNode_SequenceEvaluator* N)
			{
				N->Node.SetSequence(AnimFilo(TEXT("Filo_FrenarCorrer")));
				N->Node.SetShouldLoop(false);
			});
			Unir(Variable(S->BoundGraph, TEXT("TiempoFrenar"), -600, 0), Pin(E, TEXT("ExplicitTime")));
			// En espejo si al frenar el pie de adelante es el izquierdo (bFrenarEspejo).
			UAnimGraphNode_Mirror* Esp = Nodo<UAnimGraphNode_Mirror>(S->BoundGraph, 0, 0, [&](UAnimGraphNode_Mirror* N)
			{
				N->Node.SetMirrorDataTable(Espejo);
			});
			Unir(Salida(E), Pin(Esp, TEXT("Source")));
			Unir(Variable(S->BoundGraph, TEXT("bFrenarEspejo"), -300, 150), Pin(Esp, TEXT("bMirror")));
			Unir(Salida(Esp), S->GetPoseSinkPinInsideState());
		}
		Simple(TEXT("GirarIzq"), TEXT("Filo_Giro90Izq"), false, -300, -300);
		Simple(TEXT("GirarDer"), TEXT("Filo_Giro90Der"), false, -300, 300);
		Simple(TEXT("Girar180Izq"), TEXT("Filo_Giro180Izq"), false, -600, -300);
		Simple(TEXT("Girar180Der"), TEXT("Filo_Giro180Der"), false, -600, 300);
		Simple(TEXT("SaltoInicio"), TEXT("Filo_Saltar"), false, 350, -700);
		Simple(TEXT("SaltoBucle"), TEXT("Filo_SaltoBucle"), true, 700, -700);
		Simple(TEXT("Caida"), TEXT("Filo_Caer"), true, 1050, -700);
		Simple(TEXT("DobleSalto"), TEXT("Filo_DobleSalto"), false, 700, -1000);
		Simple(TEXT("Aterrizar"), TEXT("Filo_Aterrizar"), false, 1050, -350);

		// Entrada: Quieto.
		if (M.Grafo->EntryNode)
		{
			UEdGraphPin* DeEntrada = M.Grafo->EntryNode->GetOutputPin();
			UAnimStateNode* Quieto = M.Estados.FindRef(TEXT("Quieto"));
			if (DeEntrada && Quieto)
			{
				DeEntrada->MakeLinkTo(Quieto->GetInputPin());
			}
		}

		// Transiciones (prioridad: el numero mas bajo gana si hay varias a la vez).
		M.Transicion(TEXT("Quieto"), TEXT("GirarIzq"), TEXT("bR_GirarIzq"), 0.f, 1);
		M.Transicion(TEXT("Quieto"), TEXT("GirarDer"), TEXT("bR_GirarDer"), 0.f, 1);
		M.Transicion(TEXT("Quieto"), TEXT("Girar180Izq"), TEXT("bR_Girar180Izq"), 0.f, 1);
		M.Transicion(TEXT("Quieto"), TEXT("Girar180Der"), TEXT("bR_Girar180Der"), 0.f, 1);
		M.Transicion(TEXT("Quieto"), TEXT("ArrancarCorrer"), TEXT("bR_ArrancarCorrer"), 0.1f, 2);
		M.Transicion(TEXT("Quieto"), TEXT("ArrancarCaminar"), TEXT("bR_ArrancarCaminar"), 0.12f, 2);
		M.Transicion(TEXT("Quieto"), TEXT("Mover"), TEXT("bR_QuietoMover"), 0.2f, 3);
		for (const TCHAR* G : { TEXT("GirarIzq"), TEXT("GirarDer"), TEXT("Girar180Izq"), TEXT("Girar180Der") })
		{
			M.Transicion(G, TEXT("Mover"), TEXT("bR_GiroMover"), 0.2f, 2);
			M.Transicion(G, TEXT("Quieto"), TEXT("bR_GiroQuieto"), 0.15f, 3);
		}
		M.Transicion(TEXT("ArrancarCorrer"), TEXT("Mover"), TEXT("bR_ArranqueMover"), 0.15f, 2);
		M.Transicion(TEXT("ArrancarCaminar"), TEXT("Mover"), TEXT("bR_ArranqueMover"), 0.15f, 2);
		M.Transicion(TEXT("Mover"), TEXT("Frenar"), TEXT("bR_Frenar"), 0.12f, 1);
		M.Transicion(TEXT("Mover"), TEXT("Sprint"), TEXT("bR_Sprint"), 0.2f, 2);
		M.Transicion(TEXT("Mover"), TEXT("Quieto"), TEXT("bR_MoverQuieto"), 0.25f, 3);
		M.Transicion(TEXT("Sprint"), TEXT("Frenar"), TEXT("bR_Frenar"), 0.12f, 1);
		M.Transicion(TEXT("Sprint"), TEXT("Mover"), TEXT("bR_SalirSprint"), 0.25f, 2);
		M.Transicion(TEXT("Sprint"), TEXT("Quieto"), TEXT("bR_MoverQuieto"), 0.25f, 3);
		M.Transicion(TEXT("Frenar"), TEXT("Mover"), TEXT("bR_FrenarMover"), 0.15f, 2);
		M.Transicion(TEXT("Frenar"), TEXT("Quieto"), TEXT("bR_FrenarQuieto"), 0.2f, 3);

		// Saltar y caer desde cualquier estado en el piso.
		for (const TCHAR* G : { TEXT("Quieto"), TEXT("ArrancarCorrer"), TEXT("ArrancarCaminar"), TEXT("Mover"), TEXT("Sprint"), TEXT("Frenar"),
				 TEXT("GirarIzq"), TEXT("GirarDer"), TEXT("Girar180Izq"), TEXT("Girar180Der"), TEXT("Aterrizar") })
		{
			M.Transicion(G, TEXT("SaltoInicio"), TEXT("bR_Saltar"), 0.08f, 0);
			M.Transicion(G, TEXT("Caida"), TEXT("bR_Caer"), 0.2f, 0);
		}
		M.Transicion(TEXT("SaltoInicio"), TEXT("SaltoBucle"), TEXT("bR_SaltoBucle"), 0.15f, 2);
		M.Transicion(TEXT("SaltoInicio"), TEXT("Caida"), TEXT("bR_HaciaCaida"), 0.2f, 3);
		M.Transicion(TEXT("SaltoBucle"), TEXT("Caida"), TEXT("bR_HaciaCaida"), 0.25f, 3);
		M.Transicion(TEXT("DobleSalto"), TEXT("Caida"), TEXT("bR_DobleSaltoCaida"), 0.2f, 3);
		for (const TCHAR* G : { TEXT("SaltoInicio"), TEXT("SaltoBucle"), TEXT("Caida") })
		{
			M.Transicion(G, TEXT("DobleSalto"), TEXT("bR_DobleSalto"), 0.05f, 0);
		}
		for (const TCHAR* G : { TEXT("SaltoInicio"), TEXT("SaltoBucle"), TEXT("Caida"), TEXT("DobleSalto") })
		{
			M.Transicion(G, TEXT("Aterrizar"), TEXT("bR_Aterrizar"), 0.06f, 1);
			M.Transicion(G, TEXT("Mover"), TEXT("bR_AterrizarSuaveMover"), 0.15f, 2);
			M.Transicion(G, TEXT("Quieto"), TEXT("bR_AterrizarSuaveQuieto"), 0.15f, 2);
		}
		M.Transicion(TEXT("Aterrizar"), TEXT("Mover"), TEXT("bR_AterrizajeMover"), 0.15f, 2);
		M.Transicion(TEXT("Aterrizar"), TEXT("Quieto"), TEXT("bR_AterrizajeQuieto"), 0.2f, 3);
		Anotar(FString::Printf(TEXT("Locomocion: %d estados"), M.Estados.Num()));
	}

	// ------------------------------------------------------------------------------------ fisica de bufanda, cinta y pelo
	// Cada pieza que cuelga es una cadena de huesos (hechos en Blender con la forma del modelo, ver Arte/Filo/rig.py)
	// movida por AnimDynamics. Simula en el espacio del personaje y recibe una parte de su movimiento en el mundo:
	// la velocidad la empuja hacia atras (como el aire), los arranques y frenadas la sacuden y los giros la abren.
	// Esferas en la cabeza, el pecho, la cintura y la cadera hacen que no atraviese el cuerpo.
	struct FCadenaFisica
	{
		const TCHAR* Nombre;   // los huesos se llaman <Nombre>_01, <Nombre>_02...
		int32 Huesos;
		float Gravedad;
		float Columpio;        // grados que se puede doblar cada tramo respecto del anterior
		float Grosor;          // radio de choque de cada tramo contra las esferas del cuerpo
	};

	FVector EnHueso(const FReferenceSkeleton& R, FName Hueso, const FVector& PuntoComponente)
	{
		const int32 I = R.FindBoneIndex(Hueso);
		return I == INDEX_NONE ? PuntoComponente
			: FAnimationRuntime::GetComponentSpaceTransformRefPose(R, I).InverseTransformPosition(PuntoComponente);
	}

	UEdGraphNode* ArmarFisicaCadenas(UEdGraph* AG, const FReferenceSkeleton& R, UEdGraphNode* Ultimo, int32& X, bool bManto = false)
	{
		// Capa y cintas de Archer (huesos de Arte/Archer/Tormenta/Capa.py). En la malla de Filo no existen y el nodo se salta.
		const TArray<FCadenaFisica> Cadenas = bManto ? TArray<FCadenaFisica>{
			{ TEXT("manto_der"), 4, 1.1f, 11.f, 3.f },
			{ TEXT("manto_medio"), 4, 1.1f, 11.f, 3.f },
			{ TEXT("manto_izq"), 4, 1.1f, 11.f, 3.f },
			{ TEXT("lazo_a"), 4, 0.8f, 30.f, 2.f },
			{ TEXT("lazo_b"), 4, 1.0f, 30.f, 2.f },
		} : TArray<FCadenaFisica>{
			{ TEXT("bufanda_frente"), 4, 1.3f, 24.f, 2.5f },
			{ TEXT("bufanda_atras"), 3, 0.75f, 27.f, 2.5f },
			{ TEXT("cinta_a"), 2, 1.1f, 32.f, 1.5f },
			{ TEXT("cinta_b"), 2, 1.1f, 32.f, 1.5f },
			{ TEXT("pelo_izq"), 2, 1.0f, 30.f, 2.f },
			{ TEXT("pelo_centro"), 2, 1.0f, 30.f, 2.f },
			{ TEXT("pelo_der"), 2, 1.0f, 30.f, 2.f },
		};
		// Esferas del cuerpo en el espacio del componente, en la pose de referencia (cm; +Y adelante, Z arriba).
		struct FEsfera { const TCHAR* Hueso; FVector Centro; float Radio; };
		TArray<FEsfera> Esferas = {
			{ TEXT("head"), FVector(0, 0, 165), 12.f },
			{ TEXT("spine_05"), FVector(0, 0.5f, 129), 14.f },
			{ TEXT("spine_02"), FVector(0, 0, 108), 12.f },
			{ TEXT("pelvis"), FVector(0, 0, 98), 13.f },
		};
		if (bManto)
		{
			// Al correr, las piernas empujan la capa en vez de cruzarla.
			Esferas.Append({
				{ TEXT("thigh_l"), FVector(11, 0, 78), 11.f }, { TEXT("thigh_r"), FVector(-11, 0, 78), 11.f },
				{ TEXT("calf_l"), FVector(12, 0, 48), 10.f }, { TEXT("calf_r"), FVector(-12, 0, 48), 10.f },
				{ TEXT("calf_l"), FVector(12, 0, 30), 9.f }, { TEXT("calf_r"), FVector(-12, 0, 30), 9.f },
			});
		}
		for (const FCadenaFisica& C : Cadenas)
		{
			TArray<int32> Indices;
			for (int32 i = 1; i <= C.Huesos; ++i)
			{
				Indices.Add(R.FindBoneIndex(FName(*FString::Printf(TEXT("%s_%02d"), C.Nombre, i))));
			}
			if (Indices.Contains(INDEX_NONE))
			{
				Fallo(FString::Printf(TEXT("faltan huesos de la cadena %s en SKM_Filo (reimportar con Tools/ImportarFilo.py)"), C.Nombre));
				continue;
			}
			// Tramo de cada hueso hacia el siguiente, en el espacio del hueso; el ultimo usa el del anterior
			// (todos los huesos de una cadena tienen los ejes igual de orientados).
			TArray<FVector> Tramos;
			for (int32 i = 0; i < Indices.Num(); ++i)
			{
				Tramos.Add(i + 1 < Indices.Num() ? FVector(R.GetRefBonePose()[Indices[i + 1]].GetTranslation()) : Tramos.Last());
			}
			UAnimGraphNode_AnimDynamics* D = Nodo<UAnimGraphNode_AnimDynamics>(AG, X, 0, [&](UAnimGraphNode_AnimDynamics* N)
			{
				FAnimNode_AnimDynamics& A = N->Node;
				A.bChain = true;
				A.BoundBone.BoneName = R.GetBoneName(Indices[0]);
				A.ChainEnd.BoneName = R.GetBoneName(Indices.Last());
				A.PhysicsBodyDefinitions.Reset();
				A.UpdateChainPhysicsBodyDefinitions(R);
				for (int32 i = 0; i < A.PhysicsBodyDefinitions.Num() && i < Tramos.Num(); ++i)
				{
					FAnimPhysBodyDefinition& B = A.PhysicsBodyDefinitions[i];
					const FVector T = Tramos[i];
					const FVector Abs = T.GetAbs();
					const int32 Eje = Abs.X >= Abs.Y && Abs.X >= Abs.Z ? 0 : (Abs.Y >= Abs.Z ? 1 : 2);
					// el cuerpo de cada tramo va en su mitad; la caja es larga en el eje del hueso
					B.LocalJointOffset = T * 0.5f;
					FVector Caja(10.f);   // cajas finas tienen muy poca inercia al girar sobre su largo y la simulacion tiembla
					Caja[Eje] = FMath::Max(T.Size(), 10.f);
					B.BoxExtents = Caja;
					B.CollisionType = AnimPhysCollisionType::CustomSphere;
					B.SphereCollisionRadius = C.Grosor;
					// sin estirarse (posicion fija en la union), se dobla hasta Columpio grados y no se tuerce
					B.ConstraintSetup.LinearXLimitType = AnimPhysLinearConstraintType::Limited;
					B.ConstraintSetup.LinearYLimitType = AnimPhysLinearConstraintType::Limited;
					B.ConstraintSetup.LinearZLimitType = AnimPhysLinearConstraintType::Limited;
					B.ConstraintSetup.LinearAxesMin = FVector::ZeroVector;
					B.ConstraintSetup.LinearAxesMax = FVector::ZeroVector;
					B.ConstraintSetup.AngularConstraintType = AnimPhysAngularConstraintType::Angular;
					B.ConstraintSetup.TwistAxis = static_cast<AnimPhysTwistAxis>(Eje);
					B.ConstraintSetup.AngularTargetAxis = static_cast<AnimPhysTwistAxis>(Eje);
					FVector Min(-C.Columpio), Max(C.Columpio);
					Min[Eje] = 0.f;
					Max[Eje] = 0.f;
					B.ConstraintSetup.AngularLimitsMin = Min;
					B.ConstraintSetup.AngularLimitsMax = Max;
				}
				A.SimulationSpace = AnimPhysSimSpaceType::Component;
				A.GravityScale = C.Gravedad;
				// lo que recibe del movimiento en el mundo (con tope, asi un teletransporte no la hace volar)
				A.ComponentLinearVelScale = FVector(1.2f, 1.2f, 0.2f);
				A.ComponentLinearAccScale = FVector(0.4f, 0.4f, 0.25f);
				A.ComponentAppliedLinearAccClamp = FVector(1100.f, 1100.f, 500.f);
				if (FString(C.Nombre).StartsWith(TEXT("manto")))
				{
					// La capa es larga: en la embestida de la daga llegaba horizontal hasta la cámara.
					A.ComponentLinearVelScale = FVector(0.8f, 0.8f, 0.2f);
					A.ComponentAppliedLinearAccClamp = FVector(650.f, 650.f, 350.f);
				}
				// En los cortes el torso gira de golpe: sin amortiguar, la tela subia recta y cruzaba el sombrero.
				A.bOverrideAngularDamping = true;
				A.AngularDampingOverride = 0.95f;   // fraccion por segundo: con 1 o mas la simulacion se rompe
				A.bOverrideLinearDamping = true;
				A.LinearDampingOverride = 0.8f;
				A.SimSpaceSettings.SimSpaceAngularAlpha = 1.f;
				A.SimSpaceSettings.MaxAngularVelocity = 5.f;
				A.SimSpaceSettings.MaxAngularAcceleration = 45.f;
				A.NumSolverIterationsPreUpdate = 4;
				A.NumSolverIterationsPostUpdate = 1;
				A.bUsePlanarLimit = false;
				A.bUseSphericalLimits = true;
				A.SphericalLimits.Reset();
				for (const FEsfera& E : Esferas)
				{
					FAnimPhysSphericalLimit& L = A.SphericalLimits.AddDefaulted_GetRef();
					L.DrivingBone.BoneName = E.Hueso;
					L.SphereLocalOffset = EnHueso(R, E.Hueso, E.Centro);
					L.LimitRadius = E.Radio;
					L.LimitType = ESphericalLimitType::Outer;
				}
				if (!bManto && !FString(C.Nombre).StartsWith(TEXT("pelo")))
				{
					// Plano bajo el ala del sombrero, mirando hacia abajo: la bufanda no lo cruza al agacharse en un corte.
					A.bUsePlanarLimit = true;
					A.PlanarLimits.Reset();
					FAnimPhysPlanarLimit& L = A.PlanarLimits.AddDefaulted_GetRef();
					L.DrivingBone.BoneName = TEXT("head");
					const FTransform Cabeza = FAnimationRuntime::GetComponentSpaceTransformRefPose(R, R.FindBoneIndex(TEXT("head")));
					L.PlaneTransform = FTransform(FQuat(FVector(1, 0, 0), PI), FVector(0, 0, 161)).GetRelativeTransform(Cabeza);
				}
			});
			Unir(Salida(Ultimo), Pin(D, TEXT("ComponentPose")));
			Anotar(FString::Printf(TEXT("fisica %s: %d tramos, tramo1=%s"), C.Nombre, Indices.Num(), *Tramos[0].ToCompactString()));
			Ultimo = D;
			X += 300;
		}
		return Ultimo;
	}

	UAnimBlueprint* CrearABP(USkeleton* Esq, USkeletalMesh* Malla, UBlendSpace* BSMover, UBlendSpace1D* BSSprint, UBlendSpace1D* BSKatana)
	{
		UAnimBlueprintFactory* F = NewObject<UAnimBlueprintFactory>();
		F->TargetSkeleton = Esq;
		F->ParentClass = UFiloAnimInstance::StaticClass();
		F->BlueprintType = BPTYPE_Normal;
		F->PreviewSkeletalMesh = Malla;
		UAnimBlueprint* ABP = CrearOReusar<UAnimBlueprint>(TEXT("ABP_Filo"), CarpetaAnimacion, UAnimBlueprint::StaticClass(), F);
		if (!ABP)
		{
			return nullptr;
		}
		UEdGraph* AG = nullptr;
		for (UEdGraph* G : ABP->FunctionGraphs)
		{
			if (G && G->GetFName() == UEdGraphSchema_K2::GN_AnimGraph)
			{
				AG = G;
			}
		}
		UAnimGraphNode_Root* Raiz = nullptr;
		for (UEdGraphNode* N : AG ? AG->Nodes : TArray<TObjectPtr<UEdGraphNode>>())
		{
			if (UAnimGraphNode_Root* R = Cast<UAnimGraphNode_Root>(N))
			{
				Raiz = R;
			}
		}
		if (!AG || !Raiz)
		{
			Fallo(TEXT("ABP_Filo sin AnimGraph"));
			return ABP;
		}
		// Si se esta rehaciendo: fuera todo lo anterior menos la salida.
		ABP->ParentClass = UFiloAnimInstance::StaticClass();
		TArray<UEdGraphNode*> Viejos;
		for (UEdGraphNode* N : AG->Nodes)
		{
			if (N && N != Raiz)
			{
				Viejos.Add(N);
			}
		}
		for (UEdGraphNode* N : Viejos)
		{
			FBlueprintEditorUtils::RemoveNode(ABP, N, true);
		}
		for (UEdGraphPin* P : Raiz->Pins)
		{
			P->BreakAllPinLinks();
		}
		if (Viejos.Num() > 0)
		{
			Anotar(FString::Printf(TEXT("ABP_Filo: %d nodos viejos quitados"), Viejos.Num()));
		}
		Raiz->NodePosX = 3200;
		Raiz->NodePosY = 0;

		// 1) Maquina de estados de locomocion -> se guarda como "Locomocion".
		UAnimGraphNode_StateMachine* SM = Nodo<UAnimGraphNode_StateMachine>(AG, -950, -500, [](UAnimGraphNode_StateMachine* N)
		{
			// Una transicion por cuadro: las reglas usan el tiempo en el estado, que se mide con el estado del cuadro anterior.
			N->Node.MaxTransitionsPerFrame = 1;
		});
		SM->OnRenameNode(TEXT("Locomocion"));
		FMaquina Maquina;
		Maquina.Grafo = SM->EditorStateMachineGraph;
		if (!Maquina.Grafo)
		{
			Fallo(TEXT("la maquina de estados no tiene grafo"));
			return ABP;
		}
		auto* Biblioteca = ConstruirBusqueda(Esq);
		ArmarEstados(Maquina, BSMover, BSSprint, BSKatana, CrearEspejo(Esq),Biblioteca);
		auto* Historial = Nodo<UAnimGraphNode_PoseSearchHistoryCollector>(AG,-620,-500,[](UAnimGraphNode_PoseSearchHistoryCollector* N)
		{
			auto* Campo = FindFProperty<FStructProperty>(N->GetClass(),TEXT("Node"));
			auto& H = *Campo->ContainerPtrToValuePtr<FAnimNode_PoseSearchHistoryCollector>(N);
			H.bGenerateTrajectory=true;
			H.PoseCount=12;
			H.SamplingInterval=.04f;
			H.PredictionSamplingInterval=.12f;
			H.TrajectoryPredictionCount=10;
		});
		Unir(Salida(SM),Pin(Historial,TEXT("Source")));
		// Inercializacion: las transiciones que vuelven a un estado que todavia se esta mezclando no saltan.
		UAnimGraphNode_Inertialization* Inercia = Nodo<UAnimGraphNode_Inertialization>(AG, -230, -500);
		Unir(Salida(Historial), Pin(Inercia, TEXT("Source")));
		UAnimGraphNode_SaveCachedPose* GuardaLoco = Nodo<UAnimGraphNode_SaveCachedPose>(AG, 100, -400, [](UAnimGraphNode_SaveCachedPose* N) { N->CacheName = TEXT("Locomocion"); });
		// En reposo baja la cadera. En movimiento la locomoción conserva las piernas.
		auto* Alerta = Secuencia(AG, AnimFilo(TEXT("Filo_EnArmas")), true, -620, -1060);
		auto* CacheAlerta = Nodo<UAnimGraphNode_SaveCachedPose>(AG,-300,-1060,[](UAnimGraphNode_SaveCachedPose* N){ N->CacheName=TEXT("EnArmas"); });
		// Filo espera con la guardia media a dos manos. Archer conserva su postura.
		auto* Media = Secuencia(AG, AnimFilo(TEXT("Filo_EnGuardia")), true, -900, -1200);
		auto* Postura = Nodo<UAnimGraphNode_TwoWayBlend>(AG,-460,-1060);
		Unir(Salida(Alerta),Pin(Postura,TEXT("A")));
		Unir(Salida(Media),Pin(Postura,TEXT("B")));
		Unir(Variable(AG,TEXT("PesoDosManos"),-900,-1300),Pin(Postura,TEXT("Alpha")));
		Unir(Salida(Postura),Pin(CacheAlerta,TEXT("Pose")));

		auto Usar = [&](UAnimGraphNode_SaveCachedPose* Guardado, int32 X, int32 Y)
		{
			return Nodo<UAnimGraphNode_UseCachedPose>(AG, X, Y, [&](UAnimGraphNode_UseCachedPose* N)
			{
				N->SaveCachedPoseNode = Guardado;
			});
		};

		auto* Apoyo = Nodo<UAnimGraphNode_TwoWayBlend>(AG,90,-770);
		if (auto* Siempre = FindFProperty<FBoolProperty>(FAnimNode_TwoWayBlend::StaticStruct(),TEXT("bAlwaysUpdateChildren")))
			Siempre->SetPropertyValue_InContainer(&Apoyo->BlendNode,true);
		Unir(Salida(Inercia),Pin(Apoyo,TEXT("A")));
		Unir(Salida(Usar(CacheAlerta,-220,-840)),Pin(Apoyo,TEXT("B")));
		Unir(Variable(AG,TEXT("PesoBaseCombate"),-220,-710),Pin(Apoyo,TEXT("Alpha")));
		auto* Listo = Capa(AG,TEXT("spine_01"),0.f,true,440,-770);
		Unir(Salida(Apoyo),Pin(Listo,TEXT("BasePose")));
		Unir(Salida(Usar(CacheAlerta,100,-1040)),Pin(Listo,TEXT("BlendPoses_0")));
		Unir(Variable(AG,TEXT("PesoEnArmas"),120,-930),Pin(Listo,TEXT("BlendWeights_0")));
		auto* Carrera = Capa(AG,TEXT("spine_01"),0.f,true,840,-770);
		// La misma postura que a toda velocidad: la hoja va fuera, a la derecha y hacia atrás.
		auto* Ciclo = Secuencia(AG,AnimFilo(TEXT("Filo_SprintKatana")),true,440,-1500,1.f,GrupoPasos);
		Ciclo->Node.SetGroupRole(EAnimGroupRole::AlwaysFollower);
		Unir(Salida(Listo),Pin(Carrera,TEXT("BasePose")));
		Unir(Salida(Ciclo),Pin(Carrera,TEXT("BlendPoses_0")));
		Unir(Variable(AG,TEXT("CarreraKatana"),540,-1300),Pin(Carrera,TEXT("BlendWeights_0")));
		auto* Guardar = Capa(AG,TEXT("spine_01"),0.f,true,1190,-770);
		Unir(Salida(Carrera),Pin(Guardar,TEXT("BasePose")));
		Unir(Salida(Secuencia(AG,AnimFilo(TEXT("Filo_Vaina")),true,450,-1160)),Pin(Guardar,TEXT("BlendPoses_0")));
		Unir(Variable(AG,TEXT("PesoVaina"),470,-935),Pin(Guardar,TEXT("BlendWeights_0")));
		GuardaLoco->NodePosX=1540;
		GuardaLoco->NodePosY=-770;
		Unir(Salida(Guardar),Pin(GuardaLoco,TEXT("Pose")));

		// 2) Ataques (DefaultSlot) sobre la locomocion -> "ConAtaque".
		UAnimGraphNode_Slot* SlotAtaque = Nodo<UAnimGraphNode_Slot>(AG, -100, -150, [](UAnimGraphNode_Slot* N) { N->Node.SlotName = SlotNormal; });
		SlotAtaque->Node.bAlwaysUpdateSourcePose=true;
		Unir(Salida(Usar(GuardaLoco, -400, -150)), Pin(SlotAtaque, TEXT("Source")));
		UAnimGraphNode_SaveCachedPose* GuardaAtaque = Nodo<UAnimGraphNode_SaveCachedPose>(AG, 200, -150, [](UAnimGraphNode_SaveCachedPose* N) { N->CacheName = TEXT("ConAtaque"); });
		Unir(Salida(SlotAtaque), Pin(GuardaAtaque, TEXT("Pose")));

		// 3) Moviendose, el ataque solo usa el torso (desde spine_01) y las piernas siguen la locomocion.
		UAnimGraphNode_LayeredBoneBlend* SoloTorso = Capa(AG, TEXT("spine_01"), 1.f, true, 300, 150);
		Unir(Salida(Usar(GuardaLoco, 0, 100)), Pin(SoloTorso, TEXT("BasePose")));
		Unir(Salida(Usar(GuardaAtaque, 0, 250)), Pin(SoloTorso, TEXT("BlendPoses_0")));
		UAnimGraphNode_TwoWayBlend* Mezclar = Nodo<UAnimGraphNode_TwoWayBlend>(AG, 650, 0);
		Unir(Salida(Usar(GuardaAtaque, 300, -50)), Pin(Mezclar, TEXT("A")));
		Unir(Salida(SoloTorso), Pin(Mezclar, TEXT("B")));
		Unir(Variable(AG, TEXT("PesoSoloTorso"), 400, 350), Pin(Mezclar, TEXT("Alpha")));

		// 4) Esquivar, ataque fuerte y muerte: cuerpo completo (con root motion).
		UAnimGraphNode_Slot* NodoCuerpo = Nodo<UAnimGraphNode_Slot>(AG, 950, 0, [](UAnimGraphNode_Slot* N) { N->Node.SlotName = ConstructorFilo::SlotCuerpo; });
		NodoCuerpo->Node.bAlwaysUpdateSourcePose=true;
		Unir(Salida(Mezclar), Pin(NodoCuerpo, TEXT("Source")));

		// 5) Giro en el sitio + inclinacion (hueso root) y torso hacia la camara.
		UAnimGraphNode_ModifyBone* Raiz1 = Hueso(AG, TEXT("root"), true, false, 1250, 0);
		Unir(Salida(NodoCuerpo), Pin(Raiz1, TEXT("ComponentPose")));
		Unir(Variable(AG, TEXT("GiroRaiz"), 1000, 300), Pin(Raiz1, TEXT("Rotation")));
		UAnimGraphNode_ModifyBone* Torso1 = Hueso(AG, TEXT("spine_02"), true, false, 1550, 0);
		Unir(Salida(Raiz1), Pin(Torso1, TEXT("ComponentPose")));
		UAnimGraphNode_ModifyBone* Torso2 = Hueso(AG, TEXT("spine_04"), true, false, 1850, 0);
		Unir(Salida(Torso1), Pin(Torso2, TEXT("ComponentPose")));
		Unir(Variable(AG, TEXT("GiroTorso"), 1350, 300), Pin(Torso1, TEXT("Rotation")));
		Unir(Variable(AG, TEXT("GiroTorso"), 1650, 300), Pin(Torso2, TEXT("Rotation")));

		// 6) Foot IK: los huesos ik_foot siguen a los pies, suben o bajan al piso medido y la pierna se ajusta.
		UEdGraphNode* Ultimo = Torso2;
		int32 X = 2150;
		for (const TCHAR* Lado : { TEXT("l"), TEXT("r") })
		{
			UAnimGraphNode_CopyBone* Copia = Nodo<UAnimGraphNode_CopyBone>(AG, X, 0, [&](UAnimGraphNode_CopyBone* N)
			{
				N->Node.SourceBone.BoneName = FName(*FString::Printf(TEXT("foot_%s"), Lado));
				N->Node.TargetBone.BoneName = FName(*FString::Printf(TEXT("ik_foot_%s"), Lado));
				N->Node.bCopyTranslation = true;
				N->Node.bCopyRotation = true;
				N->Node.bCopyScale = false;
				N->Node.ControlSpace = BCS_ComponentSpace;
			});
			Unir(Salida(Ultimo), Pin(Copia, TEXT("ComponentPose")));
			Ultimo = Copia;
			X += 250;
		}
		for (const TCHAR* Lado : { TEXT("l"), TEXT("r") })
		{
			UAnimGraphNode_ModifyBone* Pie = Hueso(AG, FName(*FString::Printf(TEXT("ik_foot_%s"), Lado)), false, true, X, 0);
			Unir(Salida(Ultimo), Pin(Pie, TEXT("ComponentPose")));
			Unir(Variable(AG, FString(Lado) == TEXT("l") ? TEXT("PieIzqIK") : TEXT("PieDerIK"), X - 150, 300), Pin(Pie, TEXT("Translation")));
			Ultimo = Pie;
			X += 250;
		}
		UAnimGraphNode_ModifyBone* Pelvis = Hueso(AG, TEXT("pelvis"), false, true, X, 0);
		Unir(Salida(Ultimo), Pin(Pelvis, TEXT("ComponentPose")));
		Unir(Variable(AG, TEXT("PelvisIK"), X - 150, 300), Pin(Pelvis, TEXT("Translation")));
		X += 250;
		// 7) Bloqueo de pies: el pie apoyado queda clavado en el piso aunque la animacion lo mueva (mezclas, arranques,
		// frenadas, giros); se suelta cuando la animacion lo levanta.
		UAnimGraphNode_BloqueoPies* Clavar = Nodo<UAnimGraphNode_BloqueoPies>(AG, X, 0, [](UAnimGraphNode_BloqueoPies* N)
		{
			N->Node.PieIzq.BoneName = TEXT("foot_l");
			N->Node.BolaIzq.BoneName = TEXT("ball_l");
			N->Node.ObjetivoIzq.BoneName = TEXT("ik_foot_l");
			N->Node.PieDer.BoneName = TEXT("foot_r");
			N->Node.BolaDer.BoneName = TEXT("ball_r");
			N->Node.ObjetivoDer.BoneName = TEXT("ik_foot_r");
		});
		Unir(Salida(Pelvis), Pin(Clavar, TEXT("ComponentPose")));
		Unir(Variable(AG, TEXT("bBloquearPies"), X - 150, 300), Pin(Clavar, TEXT("bActivo")));
		Unir(Variable(AG, TEXT("bAjustarApoyos"), X - 150, 420), Pin(Clavar, TEXT("bRecolocar")));
		Unir(Variable(AG, TEXT("ManosLibres"), X - 150, 540), Pin(Clavar, TEXT("CarreraLibre")));
		X += 300;
		UAnimGraphNode_LegIK* Piernas = Nodo<UAnimGraphNode_LegIK>(AG, X, 0, [](UAnimGraphNode_LegIK* N)
		{
			N->Node.LegsDefinition.Reset();
			for (const TCHAR* Lado : { TEXT("l"), TEXT("r") })
			{
				FAnimLegIKDefinition& D = N->Node.LegsDefinition.AddDefaulted_GetRef();
				D.IKFootBone.BoneName = FName(*FString::Printf(TEXT("ik_foot_%s"), Lado));
				D.FKFootBone.BoneName = FName(*FString::Printf(TEXT("foot_%s"), Lado));
				D.NumBonesInLimb = 2;
				D.bEnableRotationLimit = false;
				D.bEnableKneeTwistCorrection = false; // la rodilla sigue doblandose hacia donde la pone la animacion
			}
		});
		Unir(Salida(Clavar), Pin(Piernas, TEXT("ComponentPose")));
		Unir(Variable(AG, TEXT("AlfaPiesIK"), X - 150, 300), Pin(Piernas, TEXT("Alpha")));
		X += 350;
		// 8) Fisica de bufanda, cinta y pelo (sobre la pose final).
		UEdGraphNode* Final = ArmarFisicaCadenas(AG, Malla->GetRefSkeleton(), Piernas, X);
		if (USkeletalMesh* Eclipse = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Personajes/Eclipse/SKM_EclipseViento.SKM_EclipseViento")))
		{
			Final = ArmarFisicaCadenas(AG, Eclipse->GetRefSkeleton(), Final, X, true);
		}
		Raiz->NodePosX = X + 50;
		Unir(Salida(Final), Pin(Raiz, TEXT("Result")));
		return ABP;
	}
}

FString UConstructorAnimFilo::ConstruirAnimacionFilo()
{
	using namespace ConstructorFilo;
	Informe.Reset();
	Errores = 0;

	USkeleton* Esq = LoadObject<USkeleton>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SK_Mannequin.SK_Mannequin"));
	USkeletalMesh* Malla = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Personajes/Filo/SKM_Filo.SKM_Filo"));
	if (!Esq || !Malla)
	{
		Fallo(TEXT("falta el esqueleto SK_Mannequin o la malla SKM_Filo"));
		return Informe;
	}
	if (Malla->GetSkeleton() != Esq)
	{
		Fallo(TEXT("SKM_Filo no usa SK_Mannequin"));
	}
	// Slot de cuerpo completo (esquivar, ataque fuerte, muerte).
	if (!Esq->ContainsSlotName(SlotCuerpo))
	{
		Esq->RegisterSlotNode(SlotCuerpo);
		Esq->MarkPackageDirty();
		Anotar(TEXT("slot CuerpoCompleto agregado al esqueleto"));
	}

	// Las animaciones con avance en la raiz: fuera de los montajes la raiz queda fija en la capsula (la mueve el
	// movimiento del personaje, con la misma aceleracion con la que se hicieron); en los montajes es root motion.
	for (const TCHAR* Nombre : { TEXT("Filo_ArrancarCorrer"), TEXT("Filo_ArrancarCaminar"), TEXT("Filo_FrenarCorrer"), TEXT("Filo_CorteFuerte"), TEXT("Filo_Esquivar") })
	{
		UAnimSequence* A = AnimFilo(Nombre);
		if (A && (!A->bForceRootLock || !A->bEnableRootMotion))
		{
			A->Modify();
			A->bEnableRootMotion = true;
			A->bForceRootLock = true;
			A->MarkPackageDirty();
			Anotar(FString::Printf(TEXT("%s: raiz fija fuera de montajes"), Nombre));
		}
	}

	const bool SoloGrafo = FParse::Param(FCommandLine::Get(),TEXT("SoloBusquedaFilo"));
	UBlendSpace* BSMover = SoloGrafo ? LoadObject<UBlendSpace>(nullptr,TEXT("/Game/Personajes/Filo/Animacion/BS_Filo_Mover.BS_Filo_Mover")) : CrearMover(Esq);
	UBlendSpace1D* BSSprint = SoloGrafo ? LoadObject<UBlendSpace1D>(nullptr,TEXT("/Game/Personajes/Filo/Animacion/BS_Filo_Sprint.BS_Filo_Sprint")) : CrearSprint(Esq);
	UBlendSpace1D* BSKatana = CrearSprint(Esq, TEXT("BS_Filo_SprintKatana"), TEXT("Filo_SprintKatana"));
	{
		// Tablas de Arte/Katana. Una pulsacion toca una seccion; ComponenteCombateJE salta a la siguiente.
		UAnimMontage* Katana = CrearMontaje(TEXT("AM_Katana_Combo"), Esq, Malla, { AnimFilo(TEXT("Filo_Ataque1")), AnimFilo(TEXT("Filo_Ataque2")), AnimFilo(TEXT("Filo_Ataque3")) },
			{ TEXT("Attack1"), TEXT("Attack2"), TEXT("Attack3") }, SlotNormal, .05f, .22f, true);
		if (Katana && Katana->CompositeSections.Num() == 3)
		{
			// El tramo de avance de cada corte, hasta el contacto (cuadros 8, 9 y 13).
			const float Tramo[3][2] = { { 4.f, 7.f }, { 3.f, 8.f }, { 5.f, 12.f } };
			for (int32 i = 0; i < 3; ++i)
			{
				const float Inicio = Katana->CompositeSections[i].GetTime();
				PonerWarping(Katana, Inicio + Tramo[i][0]/30.f, Inicio + Tramo[i][1]/30.f, false);
			}
		}
		const TArray<FName> Rumbos = { TEXT("Frente"), TEXT("Atras"), TEXT("Izq"), TEXT("Der") };
		CrearMontaje(TEXT("AM_Filo_Dash"), Esq, Malla, { AnimFilo(TEXT("Filo_DashFrente")), AnimFilo(TEXT("Filo_DashAtras")), AnimFilo(TEXT("Filo_DashIzq")), AnimFilo(TEXT("Filo_DashDer")) },
			Rumbos, SlotCuerpo, .035f, .18f, true);
		CrearMontaje(TEXT("AM_Filo_Herida"), Esq, Malla, { AnimFilo(TEXT("Filo_HeridaFrente")), AnimFilo(TEXT("Filo_HeridaAtras")), AnimFilo(TEXT("Filo_HeridaIzq")), AnimFilo(TEXT("Filo_HeridaDer")) },
			Rumbos, SlotCuerpo, .035f, .18f, true);
	}
	if (!BSKatana || !BSMover || !BSSprint) Fallo(TEXT("Faltan las mezclas de locomocion"));
	if (!SoloGrafo)
	{
		CrearControles();

		CrearMontaje(TEXT("AM_Filo_Combo"), Esq, Malla, { AnimFilo(TEXT("Filo_Corte1")), AnimFilo(TEXT("Filo_Corte2")), AnimFilo(TEXT("Filo_Corte3")) },
			{ TEXT("Corte1"), TEXT("Corte2"), TEXT("Corte3") }, SlotNormal, 0.05f, 0.22f, true);
		UAnimMontage* Fuerte = CrearMontaje(TEXT("AM_Filo_Fuerte"), Esq, Malla, { AnimFilo(TEXT("Filo_CorteFuerte")) }, { TEXT("Fuerte") }, SlotCuerpo, 0.08f, 0.25f, true);
		// El salto del ataque fuerte (cuadros 6 a 20): ahi Motion Warping lo lleva hasta el monstruo apuntado.
		PonerWarping(Fuerte, 6.f / 30.f, 20.f / 30.f);
		CrearMontaje(TEXT("AM_Filo_Esquivar"), Esq, Malla, { AnimFilo(TEXT("Filo_Esquivar")) }, { TEXT("Esquivar") }, SlotCuerpo, 0.04f, 0.2f, true);
		CrearMontaje(TEXT("AM_Filo_Golpe"), Esq, Malla, { AnimFilo(TEXT("Filo_Golpe")) }, { TEXT("Golpe") }, SlotNormal, 0.04f, 0.2f, true);
		CrearMontaje(TEXT("AM_Filo_Muerte"), Esq, Malla, { AnimManiqui(TEXT("Death"), TEXT("MM_Death_Front_01")) }, { TEXT("Muerte") }, SlotCuerpo, 0.1f, 0.3f, false);

	}
	if (BSMover && BSSprint && BSKatana)
	{
		if (UAnimBlueprint* ABP = CrearABP(Esq, Malla, BSMover, BSSprint, BSKatana))
		{
			FCompilerResultsLog Log;
			FKismetEditorUtilities::CompileBlueprint(ABP, EBlueprintCompileOptions::None, &Log);
			for (const TSharedRef<FTokenizedMessage>& Msg : Log.Messages)
			{
				if (Msg->GetSeverity() <= EMessageSeverity::Warning)
				{
					Anotar(FString::Printf(TEXT("compilar: %s"), *Msg->ToText().ToString()));
				}
			}
			Anotar(FString::Printf(TEXT("ABP_Filo compilado: errores=%d avisos=%d estado=%d"), Log.NumErrors, Log.NumWarnings, (int32)ABP->Status));
			if (Log.NumErrors > 0 || ABP->Status == BS_Error)
			{
				Fallo(TEXT("ABP_Filo no compila"));
			}
			ABP->MarkPackageDirty();
		}
	}
	Anotar(FString::Printf(TEXT("FIN errores=%d"), Errores));
	return Informe;
}
