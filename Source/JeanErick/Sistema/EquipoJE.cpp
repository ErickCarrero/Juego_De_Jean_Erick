#include "EquipoJE.h"
#include "BotinNahra.h"
#include "KitFilo.h"
#include "EnemigoJE.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "ComponenteProgresionJE.h"
#include "PartidaJE.h"
#include "AtributosJE.h"
#include "EtiquetasJE.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"
#include "Misc/PackageName.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/Package.h"
#include "AnimationRuntime.h"
#if WITH_EDITORONLY_DATA
#include "Rendering/SkeletalMeshModel.h"
#include "Rendering/SkeletalMeshLODModel.h"
#endif

// =====================================================================
// Datos
// =====================================================================

UDatosEquipoJE::UDatosEquipoJE()
{
	// Una sola por jugador; al apilar no rinde distinto.
	Restricciones.MaxCopias = 1;
	FactorApilado = 0.f;
}

namespace
{
	UDatosObjetoJE* CrearEquipoPrueba(const TCHAR* Id, const TCHAR* Nombre, const TCHAR* Descripcion, ERanuraEquipoJE Ranura,
		const TCHAR* Malla, const TArray<FModificadorJE>& Mods)
	{
		UDatosEquipoJE* E = NewObject<UDatosEquipoJE>(GetTransientPackage(), FName(Id), RF_Transient);
		E->Nombre = FText::FromString(Nombre);
		E->Descripcion = FText::FromString(Descripcion);
		E->Rareza = ERarezaJE::PocoComun;
		E->Ranura = Ranura;
		E->Malla = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(FString::Printf(TEXT("/Game/Personajes/Filo/Equipo/%s.%s"), Malla, Malla)));
		E->Modificadores = Mods;
		if (Ranura == ERanuraEquipoJE::Arma)
		{
			E->Etiquetas.AddTag(EtiquetasJE::Rasgo_Filo);
		}
		return E;
	}
}

const TArray<UDatosObjetoJE*>& UDatosEquipoJE::DePrueba()
{
	// PROVISIONALES: bonos chicos; lo que importa es que se vean y que se pierdan al terminar la partida.
	static TArray<TStrongObjectPtr<UDatosObjetoJE>> Fuertes;
	static TArray<UDatosObjetoJE*> Lista;
	if (Lista.Num() == 0)
	{
		Fuertes.Add(TStrongObjectPtr<UDatosObjetoJE>(CrearEquipoPrueba(TEXT("PRUEBA_Nodachi"), TEXT("Nodachi (PRUEBA)"),
			TEXT("Hoja mas larga: +12% dano, -6% velocidad de ataque."), ERanuraEquipoJE::Arma, TEXT("SKM_Arma_Nodachi"),
			{ FModificadorJE(UAtributosJE::GetMultDanoAttribute(), 0.12f), FModificadorJE(UAtributosJE::GetVelocidadAtaqueAttribute(), -0.06f) })));
		Fuertes.Add(TStrongObjectPtr<UDatosObjetoJE>(CrearEquipoPrueba(TEXT("PRUEBA_Casco"), TEXT("Casco (PRUEBA)"),
			TEXT("+15 de defensa."), ERanuraEquipoJE::Casco, TEXT("SKM_Equipo_Casco"),
			{ FModificadorJE(UAtributosJE::GetDefensaAttribute(), 15.f) })));
		Fuertes.Add(TStrongObjectPtr<UDatosObjetoJE>(CrearEquipoPrueba(TEXT("PRUEBA_Grebas"), TEXT("Grebas (PRUEBA)"),
			TEXT("+8 de defensa y +4% velocidad."), ERanuraEquipoJE::Botas, TEXT("SKM_Equipo_Grebas"),
			{ FModificadorJE(UAtributosJE::GetDefensaAttribute(), 8.f), FModificadorJE(UAtributosJE::GetVelocidadMovAttribute(), 0.04f) })));
		for (const TStrongObjectPtr<UDatosObjetoJE>& F : Fuertes)
		{
			Lista.Add(F.Get());
		}
	}
	return Lista;
}

// =====================================================================
// Componente
// =====================================================================

UComponenteEquipoJE::UComponenteEquipoJE()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

UComponenteEquipoJE* UComponenteEquipoJE::Asegurar(AActor* Actor, const TCHAR* Cuerpo, const TCHAR* ArmaBaseRuta)
{
	if (!Actor)
	{
		return nullptr;
	}
	UComponentePartidaJE* Partida = UComponentePartidaJE::Asegurar(Actor);
	UComponenteEquipoJE* E = Actor->FindComponentByClass<UComponenteEquipoJE>();
	if (!E)
	{
		E = NewObject<UComponenteEquipoJE>(Actor, TEXT("EquipoJE"));
		E->RegisterComponent();
		E->PrepararCuerpo(Cuerpo, ArmaBaseRuta);
		E->LeerVeta();
		if (Partida)
		{
			// Los bonos de la expedición se limpian antes de restaurar el arsenal.
			TWeakObjectPtr<UComponenteEquipoJE> Debil(E);
			Partida->AlEmpezarPartida.AddLambda([Debil](int32) { if (Debil.IsValid()) { Debil->QuitarTodo(); Debil->RestaurarVeta(); } });
		}
	}
	return E;
}

// La hoja sale del puño a 35 grados de los dedos. El ancla es el origen desde el que se mide el largo.
const FVector UComponenteEquipoJE::AgarreAncla(2.39,3.57,-12.45);
const FVector UComponenteEquipoJE::AgarreEje(-.5766,.0082,.8170);
const FVector UComponenteEquipoJE::AgarreArriba(-.6587,.6849,-.3114);

namespace
{
	/** Filo de un arma en el espacio de hand_r (cm). */
	struct FHojaLocalJE
	{
		FVector Base = FVector::ZeroVector;
		FVector Punta = FVector::ZeroVector;
		bool bOk = false;
	};
	const FName HuesoArmaJE(TEXT("hand_r"));
	/** Mango de la katana (cm): de aqui para arriba corta (Arte/Filo/equipo.py usa el mismo largo). */
	constexpr float MangoJE = 22.f;

	FHojaLocalJE MedirHoja(const USkeletalMesh* Malla)
	{
		static TMap<FSoftObjectPath, FHojaLocalJE> Medidas;
		if (!Malla)
		{
			return FHojaLocalJE();
		}
		if (const FHojaLocalJE* Ya = Medidas.Find(FSoftObjectPath(Malla)))
		{
			return *Ya;
		}
		FHojaLocalJE H;
#if WITH_EDITORONLY_DATA
		// Los vertices en la pose de referencia, llevados al espacio de la mano: la punta es el mas lejano.
		const FReferenceSkeleton& Ref = Malla->GetRefSkeleton();
		const int32 Indice = Ref.FindBoneIndex(HuesoArmaJE);
		const FSkeletalMeshModel* Modelo = const_cast<USkeletalMesh*>(Malla)->GetImportedModel();
		if (Indice != INDEX_NONE && Modelo && Modelo->LODModels.Num() > 0)
		{
			const FTransform Mano = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Indice);
			float Mejor = 0.f;
			for (const FSkelMeshSection& S : Modelo->LODModels[0].Sections)
			{
				for (const FSoftSkinVertex& V : S.SoftVertices)
				{
					const FVector P = Mano.InverseTransformPosition(FVector(V.Position));
					const float Lejos = FVector::DistSquared(P, UComponenteEquipoJE::AgarreAncla);
					if (Lejos > Mejor)
					{
						Mejor = Lejos;
						H.Punta = P;
					}
				}
			}
			const float Largo = FMath::Sqrt(Mejor);
			if (Largo > MangoJE + 20.f && Largo < 400.f)
			{
				H.Base = UComponenteEquipoJE::AgarreAncla + (H.Punta - UComponenteEquipoJE::AgarreAncla) / Largo * MangoJE;
				H.bOk = true;
			}
		}
#endif
		if (!H.bOk)
		{
			// Sin datos del editor (juego empaquetado): la katana de Filo medida en el editor (ver HOJA_MEDIDA en el log).
			float Largo = 105.1f;
			if(Malla->GetName()==TEXT("SKM_Veta_Aguijon") || Malla->GetName()==TEXT("SKM_Veta_Colmillo")) Largo*=1.103f;
			if(Malla->GetName()==TEXT("SKM_Arma_Nodachi")) Largo*=1.237f;
			H.Punta = UComponenteEquipoJE::AgarreAncla + UComponenteEquipoJE::AgarreEje * Largo;
			H.Base = UComponenteEquipoJE::AgarreAncla + UComponenteEquipoJE::AgarreEje * MangoJE;
			H.bOk = true;
			UE_LOG(LogTemp, Display, TEXT("HOJA_MEDIDA %s sin datos del editor: se usa la katana de siempre"), *Malla->GetName());
		}
		else
		{
			UE_LOG(LogTemp, Display, TEXT("HOJA_MEDIDA %s punta=(%.1f, %.1f, %.1f) largo=%.1f cm"), *Malla->GetName(), H.Punta.X, H.Punta.Y, H.Punta.Z, FVector::Dist(H.Punta, UComponenteEquipoJE::AgarreAncla));
		}
		Medidas.Add(FSoftObjectPath(Malla), H);
		return H;
	}
}

bool UComponenteEquipoJE::LineaHoja(FVector& Base, FVector& Punta) const
{
	USkeletalMeshComponent* Cuerpo = CuerpoPrincipal();
	if (!Cuerpo)
	{
		return false;
	}
	// El arma que se ve: la de la ranura Arma, o la de siempre.
	const USkeletalMeshComponent* Arma = nullptr;
	if (const TObjectPtr<USkeletalMeshComponent>* M = Mallas.Find(ERanuraEquipoJE::Arma))
	{
		Arma = M->Get();
	}
	if (!Arma && ArmaBase && ArmaBase->IsVisible())
	{
		Arma = ArmaBase;
	}
	const FHojaLocalJE H = MedirHoja(Arma ? Arma->GetSkeletalMeshAsset() : nullptr);
	if (!H.bOk || Cuerpo->GetBoneIndex(HuesoArmaJE) == INDEX_NONE)
	{
		return false;
	}
	const FTransform Mano = Cuerpo->GetSocketTransform(HuesoArmaJE, RTS_World);
	Base = Mano.TransformPosition(H.Base);
	Punta = Mano.TransformPosition(H.Punta);
	return true;
}

void UComponenteEquipoJE::Envainar(bool bNueva)
{
	if (bNueva == bEnvainada)
	{
		return;
	}
	bEnvainada = bNueva;
	AplicarVaina(ArmaBase);
	if (const TObjectPtr<USkeletalMeshComponent>* M = Mallas.Find(ERanuraEquipoJE::Arma))
	{
		AplicarVaina(M->Get());
	}
}

void UComponenteEquipoJE::AplicarVaina(USkeletalMeshComponent* Arma)
{
	USkeletalMeshComponent* Cuerpo = CuerpoPrincipal();
	const USkeletalMesh* Malla = Arma ? Arma->GetSkeletalMeshAsset() : nullptr;
	if (!Cuerpo || !Malla)
	{
		return;
	}
	if (!bEnvainada && !bArcoVisible)
	{
		// En la mano: vuelve a seguir la pose del cuerpo hueso por hueso.
		Arma->AttachToComponent(Cuerpo, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		Arma->SetRelativeTransform(FTransform::Identity);
		Arma->SetLeaderPoseComponent(Cuerpo);
		return;
	}
	ColocarEnCintura(Cuerpo,Arma,Vaina);
}

void UComponenteEquipoJE::ColocarEnCintura(USkeletalMeshComponent* Cuerpo,USkeletalMeshComponent* Arma,FVector Desplazamiento)
{
	const USkeletalMesh* Malla=Arma ? Arma->GetSkeletalMeshAsset() : nullptr;
	if(!Cuerpo || !Malla) return;
	// A la cintura, del lado izquierdo: deja de seguir la pose (queda en la pose de referencia) y se cuelga de la
	// pelvis con la empunadura adelante y la punta hacia atras y abajo.
	const FReferenceSkeleton& Ref = Malla->GetRefSkeleton();
	const int32 Mano = Ref.FindBoneIndex(HuesoArmaJE);
	static const FName Pelvis(TEXT("pelvis"));
	const int32 IPelvis = Ref.FindBoneIndex(Pelvis);
	if (Mano == INDEX_NONE || IPelvis == INDEX_NONE)
	{
		return;
	}
	const FTransform ManoRef = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Mano);
	const FTransform PelvisActor = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, IPelvis) * Cuerpo->GetRelativeTransform();
	const FHojaLocalJE H = MedirHoja(Malla);
	const FVector Hoja = H.bOk ? (H.Punta - AgarreAncla).GetSafeNormal() : AgarreEje;
	// En el espacio del personaje (X adelante, Y derecha, Z arriba).
	const FVector Empunadura = PelvisActor.GetLocation() + Desplazamiento;
	const FVector Hacia = FVector(-0.86f, -0.12f, -0.5f).GetSafeNormal();
	const FQuat RotHoja = FRotationMatrix::MakeFromXZ(Hoja, AgarreArriba).ToQuat();
	const FQuat RotDeseada = FRotationMatrix::MakeFromXZ(Hacia, FVector(0.f, -1.f, 0.f)).ToQuat();
	const FQuat GiroMano = RotDeseada * RotHoja.Inverse();
	const FTransform ManoActor(GiroMano, Empunadura - GiroMano.RotateVector(AgarreAncla));
	const FTransform Componente = ManoRef.Inverse() * ManoActor;
	Arma->SetLeaderPoseComponent(nullptr);
	Arma->AttachToComponent(Cuerpo, FAttachmentTransformRules::KeepWorldTransform, Pelvis);
	Arma->SetRelativeTransform(Componente * PelvisActor.Inverse());
}

USkeletalMeshComponent* UComponenteEquipoJE::CuerpoPrincipal() const
{
	const ACharacter* C = Cast<ACharacter>(GetOwner());
	return C ? C->GetMesh() : nullptr;
}

void UComponenteEquipoJE::PrepararCuerpo(const TCHAR* Cuerpo, const TCHAR* Arma)
{
	USkeletalMeshComponent* Principal = CuerpoPrincipal();
	if (!Principal || !Cuerpo || !Arma)
	{
		return;
	}
	auto Cargar = [](const TCHAR* Ruta) -> USkeletalMesh*
	{
		const FString Paquete = FPackageName::ObjectPathToPackageName(FString(Ruta));
		return FPackageName::DoesPackageExist(Paquete) ? LoadObject<USkeletalMesh>(nullptr, Ruta) : nullptr;
	};
	USkeletalMesh* MallaCuerpo = Cargar(Cuerpo);
	USkeletalMesh* MallaArma = Cargar(Arma);
	if (!MallaCuerpo || !MallaArma)
	{
		UE_LOG(LogTemp, Display, TEXT("Equipo: sin cuerpo/arma separados (%s); el arma no cambia de aspecto (corre Tools/ImportarEquipoFilo.py)"), Cuerpo);
		return;
	}
	Principal->SetSkeletalMeshAsset(MallaCuerpo);
	ArmaBase = CrearMalla(MallaArma, TEXT("ArmaBase"));
	UE_LOG(LogTemp, Display, TEXT("Equipo: cuerpo %s con arma aparte %s"), *MallaCuerpo->GetName(), *MallaArma->GetName());
}

USkeletalMeshComponent* UComponenteEquipoJE::CrearMalla(USkeletalMesh* Malla, FName Nombre)
{
	USkeletalMeshComponent* Principal = CuerpoPrincipal();
	if (!Principal || !Malla)
	{
		return nullptr;
	}
	USkeletalMeshComponent* M = NewObject<USkeletalMeshComponent>(GetOwner(), MakeUniqueObjectName(GetOwner(), USkeletalMeshComponent::StaticClass(), Nombre));
	M->SetupAttachment(Principal);
	M->SetSkeletalMeshAsset(Malla);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetGenerateOverlapEvents(false);
	M->RegisterComponent();
	// Sigue la pose del cuerpo hueso por hueso (mismo esqueleto): no tiene animacion propia.
	M->SetLeaderPoseComponent(Principal);
	return M;
}

void UComponenteEquipoJE::VestirArcher(bool Activo)
{
	bArcoVisible=Activo;
	if(auto* Arma=Mallas.FindRef(ERanuraEquipoJE::Arma).Get()) AplicarVaina(Arma);
	RestaurarVeta();
	if(auto* Arma=Mallas.Find(ERanuraEquipoJE::Arma)) AplicarVaina(Arma->Get());
	ActualizarArmaBase();
}

void UComponenteEquipoJE::ActualizarArmaBase()
{
	if(auto* ArmaExtra=Mallas.Find(ERanuraEquipoJE::Arma); ArmaExtra && *ArmaExtra)
		(*ArmaExtra)->SetVisibility(!bArcoVisible);
	if (ArmaBase)
	{
		ArmaBase->SetVisibility(!bArcoVisible && !Puesto.Contains(ERanuraEquipoJE::Arma));
	}
}

void UComponenteEquipoJE::RetirarPieza(ERanuraEquipoJE Ranura)
{
	if(auto* Antes=EnRanura(Ranura))
		if(auto* Prog=GetOwner()->FindComponentByClass<UComponenteProgresionJE>()) Prog->Quitar(Antes);
	Puesto.Remove(Ranura);
	if(auto* M=Mallas.Find(Ranura); M && *M) (*M)->DestroyComponent();
	Mallas.Remove(Ranura);
	ActualizarArmaBase();
}

bool UComponenteEquipoJE::Equipar(UDatosEquipoJE* Equipo)
{
	UComponenteProgresionJE* Prog = GetOwner() ? GetOwner()->FindComponentByClass<UComponenteProgresionJE>() : nullptr;
	if (!Prog || !Equipo || !Prog->PuedeAdquirir(Equipo) || EnRanura(Equipo->Ranura) == Equipo)
	{
		return false;
	}
	if(!Equipo->Malla.LoadSynchronous() || !CuerpoPrincipal() || (Equipo->Ranura==ERanuraEquipoJE::Arma && !ArmaSeparada())) return false;
	UDatosEquipoJE* Anterior=EnRanura(Equipo->Ranura);
	RetirarPieza(Equipo->Ranura);
	if (!Prog->Adquirir(Equipo))
	{
		if(Anterior) Equipar(Anterior);
		ActualizarArmaBase();
		return false;
	}
	Puesto.Add(Equipo->Ranura, Equipo);
	// El arma solo cambia de aspecto si el cuerpo vino sin la suya; la armadura se ve siempre.
	if (Equipo->Ranura != ERanuraEquipoJE::Arma || ArmaSeparada())
	{
		if (USkeletalMesh* Malla = Equipo->Malla.LoadSynchronous())
		{
			Mallas.Add(Equipo->Ranura, CrearMalla(Malla, Equipo->GetFName()));
			if (Equipo->Ranura == ERanuraEquipoJE::Arma && (bEnvainada || bArcoVisible))
			{
				AplicarVaina(Mallas[Equipo->Ranura]);
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("Equipo: %s no tiene malla importada (%s)"), *Equipo->Nombre.ToString(), *Equipo->Malla.ToString());
		}
	}
	ActualizarArmaBase();
	UE_LOG(LogTemp, Display, TEXT("EQUIPO_PUESTO %s ranura=%d malla=%s"), *Equipo->Nombre.ToString(), (int32)Equipo->Ranura,
		Mallas.Contains(Equipo->Ranura) ? TEXT("si") : TEXT("no"));
	return true;
}

void UComponenteEquipoJE::QuitarTodo()
{
	UComponenteProgresionJE* Prog = GetOwner() ? GetOwner()->FindComponentByClass<UComponenteProgresionJE>() : nullptr;
	for (const TPair<ERanuraEquipoJE, TObjectPtr<UDatosEquipoJE>>& P : Puesto)
	{
		if (Prog && P.Value)
		{
			Prog->Quitar(P.Value);
		}
	}
	for (const TPair<ERanuraEquipoJE, TObjectPtr<USkeletalMeshComponent>>& P : Mallas)
	{
		if (P.Value)
		{
			P.Value->DestroyComponent();
		}
	}
	Veneno.Reset();
	LimpiarCrias();
	ProximaCamada=0;
	Puesto.Reset();
	Mallas.Reset();
	ActualizarArmaBase();
}

UDatosEquipoJE* UComponenteEquipoJE::EnRanura(ERanuraEquipoJE Ranura) const
{
	const TObjectPtr<UDatosEquipoJE>* P = Puesto.Find(Ranura);
	return P ? P->Get() : nullptr;
}

FString UComponenteEquipoJE::Resumen() const
{
	TArray<FString> Partes;
	for (const TPair<ERanuraEquipoJE, TObjectPtr<UDatosEquipoJE>>& P : Puesto)
	{
		if (P.Value)
		{
			Partes.Add(P.Value->Nombre.ToString());
		}
	}
	return FString::Join(Partes, TEXT(", "));
}

// Identificadores persistentes. No reordenar los índices de piezas publicadas.
UDatosEquipoJE* UComponenteEquipoJE::PiezaVeta(int32 Id)
{
	static TArray<TStrongObjectPtr<UDatosObjetoJE>> Piezas;
	if(Piezas.IsEmpty())
	{
		using R=ERanuraEquipoJE;
		auto Add=[](const TCHAR* Clave,const TCHAR* Nombre,const TCHAR* Efecto,R Ranura,const TCHAR* Modelo,FGameplayAttribute A,float Valor)
		{
			Piezas.Emplace(CrearEquipoPrueba(Clave,Nombre,Efecto,Ranura,Modelo,{FModificadorJE(A,Valor)}));
		};
		Add(TEXT("Veta_Botas"),TEXT("Grebas de prospector"),TEXT("+10 defensa"),R::Botas,TEXT("SKM_Veta_Grebas"),UAtributosJE::GetDefensaAttribute(),10);
		Add(TEXT("Veta_Nodachi"),TEXT("Nodachi de escoria"),TEXT("+18% daño · +4% velocidad de ataque"),R::Arma,TEXT("SKM_Arma_Nodachi"),UAtributosJE::GetMultDanoAttribute(),.18f);
		Add(TEXT("Veta_Sode"),TEXT("Hombreras de basalto"),TEXT("+12 defensa"),R::Hombros,TEXT("SKM_Veta_Sode"),UAtributosJE::GetDefensaAttribute(),12);
		Add(TEXT("Veta_Pecho"),TEXT("Coraza de quitina"),TEXT("+20 defensa · +4% movimiento"),R::Pecho,TEXT("SKM_Veta_Coraza"),UAtributosJE::GetDefensaAttribute(),20);
		Add(TEXT("Veta_Aguijon"),TEXT("Aguijón de Iria"),TEXT("+30% daño · +10% crítico · habilidades ×1,2"),R::Arma,TEXT("SKM_Veta_Aguijon"),UAtributosJE::GetMultDanoAttribute(),.30f);
		Add(TEXT("Veta_Guantes"),TEXT("Guantes de fundición"),TEXT("+12% velocidad de ataque · +5% crítico"),R::Guantes,TEXT("SKM_Veta_Guantes"),UAtributosJE::GetVelocidadAtaqueAttribute(),.12f);
		Add(TEXT("Veta_Centinela"),TEXT("Yelmo del Centinela"),TEXT("+16 defensa · -10% enfriamiento"),R::Casco,TEXT("SKM_Veta_Centinela"),UAtributosJE::GetDefensaAttribute(),16);
		Add(TEXT("Veta_Colmillo"),TEXT("Colmillo de Nahra"),TEXT("+20% daño · veneno ×3, hasta 36 en 3 s"),R::Arma,TEXT("SKM_Veta_Colmillo"),UAtributosJE::GetMultDanoAttribute(),.20f);
		Add(TEXT("Veta_Nahra"),TEXT("Coraza de la Matriarca"),TEXT("+24 defensa · -60% daño por veneno"),R::Pecho,TEXT("SKM_Veta_Nahra"),UAtributosJE::GetDefensaAttribute(),24);
		auto* Cor=CastChecked<UDatosEquipoJE>(CrearEquipoPrueba(TEXT("Veta_Corazon"),TEXT("Corazón de la Sima"),TEXT("Invoca dos crías al golpear · 8 s"),R::Artefacto,TEXT("SKM_Corazon"),{}));
		Cor->Malla=TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/BotinNahra/SKM_Corazon.SKM_Corazon")));
		Piezas.Emplace(Cor);
		for(int32 I=Colmillo;I<=Corazon;++I)
		{
			const auto& F=BotinNahra::Tabla[I-Colmillo];
			check(F.Id==I);
			Piezas[I]->PesoAparicion=0;
			Piezas[I]->Icono=TSoftObjectPtr<UTexture2D>(FSoftObjectPath(FString::Printf(TEXT("/Game/BotinNahra/T_%s.T_%s"),F.Modelo,F.Modelo)));
		}
		using G=ERarezaJE;
		constexpr G Grados[]={G::Comun,G::Rara,G::PocoComun,G::Rara,G::Legendaria,G::Epica,G::Legendaria,G::Unica,G::Unica,G::Unica};
		static_assert(UE_ARRAY_COUNT(Grados)==TotalVeta);
		check(Piezas.Num()==TotalVeta);
		for(int32 I=0;I<TotalVeta;++I) Piezas[I]->Rareza=Grados[I];
		Piezas[1]->Modificadores.Emplace(UAtributosJE::GetVelocidadAtaqueAttribute(),.04f);
		Piezas[3]->Modificadores.Emplace(UAtributosJE::GetVelocidadMovAttribute(),.04f);
		Piezas[4]->Modificadores.Emplace(UAtributosJE::GetProbCriticoAttribute(),.10f);
		Piezas[5]->Modificadores.Emplace(UAtributosJE::GetProbCriticoAttribute(),.05f);
		Piezas[6]->Modificadores.Emplace(UAtributosJE::GetReduccionEnfriamientoAttribute(),.10f);
	}
	return Piezas.IsValidIndex(Id) ? Cast<UDatosEquipoJE>(Piezas[Id].Get()) : nullptr;
}

const TCHAR* UComponenteEquipoJE::FuenteVeta(int32 Id)
{
	static const TCHAR* Fuentes[]={TEXT("Cofre común"),TEXT("Cofre raro"),TEXT("Cofre común"),TEXT("Cofre raro"),
		TEXT("Iria"),TEXT("Cofre épico"),TEXT("Centinela"),TEXT("Nahra · extracción"),TEXT("Nahra · extracción"),TEXT("Nahra · extracción")};
	static_assert(UE_ARRAY_COUNT(Fuentes)==TotalVeta);
	return Id>=0 && Id<TotalVeta ? Fuentes[Id] : TEXT("");
}

bool UComponenteEquipoJE::Lleva(int32 Id) const
{
	auto* P=PiezaVeta(Id);
	return P && EnRanura(P->Ranura)==P;
}

bool UComponenteEquipoJE::VisibleVeta(int32 Id) const
{
	if(!Lleva(Id)) return false;
	auto* M=Mallas.FindRef(PiezaVeta(Id)->Ranura).Get();
	return M && M->IsVisible() && !M->bHiddenInGame && M->GetSkeletalMeshAsset()!=nullptr;
}

namespace
{
	bool PerfilArsenal(const AActor* Actor)
	{
		const auto* P=Cast<APawn>(Actor);
		if(P && P->GetNetMode()!=NM_Standalone && !P->IsLocallyControlled()) return false;
		const FString Cmd=FCommandLine::Get();
		if(!GConfig) return false;
		FString Perfil;
		if(FParse::Param(*Cmd,TEXT("PruebaArsenal")) && FParse::Value(*Cmd,TEXT("UserDir="),Perfil) && Perfil.Contains(TEXT("QAArsenal"))) return true;
		return !Cmd.Contains(TEXT("-Prueba")) && !Cmd.Contains(TEXT("-Fotos")) && !Cmd.Contains(TEXT("-Validar"));
	}
	constexpr const TCHAR* SeccionArsenal=TEXT("JeanErick.Arsenal");
}

void UComponenteEquipoJE::LeerVeta()
{
	if(!PerfilArsenal(GetOwner())) return;
	GConfig->GetInt(SeccionArsenal,TEXT("Coleccion"),ColeccionVeta,GGameUserSettingsIni);
	ColeccionVeta&=(1<<TotalVeta)-1;
	GConfig->GetBool(SeccionArsenal,TEXT("Vestir"),VestirVeta,GGameUserSettingsIni);
	int32 Leido=0;
	if(!GConfig->GetInt(SeccionArsenal,TEXT("SeleccionV2"),Leido,GGameUserSettingsIni))
	{
		// V1 guardaba una espada y un interruptor global para las tres placas.
		GConfig->GetInt(SeccionArsenal,TEXT("Espada"),EspadaVeta,GGameUserSettingsIni);
		Leido=(1<<0)|(1<<2)|(1<<3);
		if(EspadaVeta==1 || EspadaVeta==4) Leido|=1<<EspadaVeta;
	}
	SeleccionVeta=0;
	EspadaVeta=-1;
	TSet<ERanuraEquipoJE> Vistas;
	for(int32 I=0;I<TotalVeta;++I)
	{
		if(!Posee(I) || !(Leido&(1<<I))) continue;
		auto R=PiezaVeta(I)->Ranura;
		if(Vistas.Contains(R)) continue;
		Vistas.Add(R);
		SeleccionVeta|=1<<I;
		if(R==ERanuraEquipoJE::Arma) EspadaVeta=I;
	}
	RestaurarVeta();
}

void UComponenteEquipoJE::GuardarVeta() const
{
	if(!PerfilArsenal(GetOwner())) return;
	GConfig->SetBool(SeccionArsenal,TEXT("Vestir"),VestirVeta,GGameUserSettingsIni);
	GConfig->SetInt(SeccionArsenal,TEXT("Coleccion"),ColeccionVeta,GGameUserSettingsIni);
	GConfig->SetInt(SeccionArsenal,TEXT("Espada"),EspadaVeta,GGameUserSettingsIni);
	GConfig->SetInt(SeccionArsenal,TEXT("SeleccionV2"),SeleccionVeta,GGameUserSettingsIni);
	GConfig->Flush(false,GGameUserSettingsIni);
}

void UComponenteEquipoJE::RestaurarVeta()
{
	for(int32 I=0;I<TotalVeta;++I)
	{
		if(!Posee(I)) continue;
		auto* P=PiezaVeta(I);
		const bool Usar=(SeleccionVeta&(1<<I)) && (VestirVeta || P->Ranura==ERanuraEquipoJE::Arma);
		if(Usar && !Lleva(I)) Equipar(P);
		if(!Usar && Lleva(I)) RetirarPieza(P->Ranura);
	}
}

bool UComponenteEquipoJE::AlternarPieza(int32 Id)
{
	if(!Posee(Id)) return false;
	auto* P=PiezaVeta(Id);
	const bool Poner=!Lleva(Id);
	if(Poner && !Equipar(P)) return false;
	if(!Poner) RetirarPieza(P->Ranura);
	if(P->Ranura==ERanuraEquipoJE::Arma) EspadaVeta=Poner ? Id : -1;
	else if(!VestirVeta)
	{
		VestirVeta=true;
		SeleccionVeta=EspadaVeta>=0 ? 1<<EspadaVeta : 0;
	}
	for(int32 I=0;I<TotalVeta;++I)
		if(PiezaVeta(I)->Ranura==P->Ranura) SeleccionVeta&=~(1<<I);
	if(Poner) SeleccionVeta|=1<<Id;
	GuardarVeta();
	return true;
}

bool UComponenteEquipoJE::ObtenerVeta(int32 Id)
{
	auto* P=PiezaVeta(Id);
	if(!P || Posee(Id) || (Id>=Colmillo && !P->Malla.LoadSynchronous())) return false;
	ColeccionVeta|=1<<Id;
	// Nunca sustituir una elección del jugador al abrir un cofre.
	if(!EnRanura(P->Ranura) && (VestirVeta || P->Ranura==ERanuraEquipoJE::Arma) && AlternarPieza(Id)) return true;
	GuardarVeta();
	return true;
}

FString UComponenteEquipoJE::AlternarEspada(bool Cambiar)
{
	int32 Otra=-1;
	for(int32 I=EspadaVeta+1;I<TotalVeta;++I)
		if(Posee(I) && PiezaVeta(I)->Ranura==ERanuraEquipoJE::Arma){ Otra=I; break; }
	if(Otra<0 && EspadaVeta<0) return {};
	if(Cambiar && !AlternarPieza(Otra<0 ? EspadaVeta : Otra)) return TEXT("Arma no disponible");
	return Otra<0 ? FString(TEXT("[E] Volver al arma inicial")) : TEXT("[E] Equipar ")+PiezaVeta(Otra)->Nombre.ToString();
}

int32 UComponenteEquipoJE::DosisActivas() const
{
	int32 N=0;
	for(const auto& D:Veneno) if(D.Blanco.IsValid()) N=FMath::Max(N,D.Cargas);
	return N;
}

float UComponenteEquipoJE::RecargaCamada() const
{
	return ProximaCamada>0 && Lleva(Corazon) ? FMath::Max(0.f,ProximaCamada-GetWorld()->GetTimeSeconds()) : 0.f;
}

void UComponenteEquipoJE::LimpiarCrias()
{
	for(auto& C:Crias) if(C.IsValid()) C->DestroyComponent();
	Crias.Reset();
	Presa.Reset();
}

void UComponenteEquipoJE::ImpactoVeta(AActor* Blanco)
{
	if(!GetOwner()->HasAuthority() || !Cast<AEnemigoJE>(Blanco) || !(ColeccionVeta & ((1<<Colmillo)|(1<<Corazon)))) return;
	if(Lleva(Colmillo))
	{
		auto* D=Veneno.FindByPredicate([Blanco](const FDosis& F){return F.Blanco.Get()==Blanco;});
		if(!D){D=&Veneno.AddDefaulted_GetRef();D->Blanco=Blanco;}
		D->Cargas=FMath::Min(D->Cargas+1,3);
		D->Pulsos=4;
		SetComponentTickEnabled(true);
	}
	if(!Lleva(Corazon) || GetWorld()->GetTimeSeconds()<ProximaCamada) return;
	LimpiarCrias();
	Presa=Blanco;
	ProximaCamada=GetWorld()->GetTimeSeconds()+8;
	EdadCamada=0;
	Mordidas=0;
	auto* Huso=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Minas/SM_M_Huso.SM_M_Huso"));
	auto* Pata=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Minas/SM_M_Pata.SM_M_Pata"));
	for(int I=0;I<18;++I)
	{
		const int J=I%9;
		auto* M=NewObject<UStaticMeshComponent>(GetOwner());
		M->SetStaticMesh(J?Pata:Huso);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCanEverAffectNavigation(false);
		if(!J)
		{
			M->SetWorldLocation(Blanco->GetActorLocation());
			M->SetWorldScale3D(FVector(.56));
		}
		else
		{
			M->SetupAttachment(Crias[I-J].Get());
			M->SetRelativeLocation(FVector(18-11*((J-1)%4),J<=4?13:-13,27));
		}
		M->RegisterComponent();
		Crias.Add(M);
	}
	SetComponentTickEnabled(true);
}

void UComponenteEquipoJE::TickComponent(float Dt,ELevelTick Tipo,FActorComponentTickFunction* Funcion)
{
	Super::TickComponent(Dt,Tipo,Funcion);
	const auto* K=GetOwner()->FindComponentByClass<UKitFilo>();
	if(K && K->EstaMuerto()){Veneno.Reset();LimpiarCrias();}
	auto Pulso=[this](AActor* Blanco,float Cantidad)
	{
		FInfoDanoJE Info;
		Info.Causante=GetOwner();
		Info.Origen=GetOwner()->GetActorLocation();
		Info.Cantidad=Cantidad;
		ULibreriaCombateJE::AplicarDano(Blanco,Info);
	};
	for(int I=Veneno.Num()-1;I>=0;--I)
	{
		auto& D=Veneno[I];
		if(!D.Blanco.IsValid() || !ULibreriaCombateJE::PuedeRecibirDano(D.Blanco.Get())){Veneno.RemoveAtSwap(I);continue;}
		D.Tiempo+=Dt;
		if(D.Tiempo>=.75f)
		{
			D.Tiempo-=.75f;
			auto* Blanco=D.Blanco.Get();
			const int32 N=D.Cargas;
			if(--D.Pulsos<=0) Veneno.RemoveAtSwap(I);
			Pulso(Blanco,3.f*N);
		}
	}
	if(Presa.IsValid() && ULibreriaCombateJE::PuedeRecibirDano(Presa.Get()) && Lleva(Corazon) && EdadCamada<2.5f)
	{
		EdadCamada+=Dt;
		for(int I=0;I<Crias.Num();++I)
		{
			auto* M=Crias[I].Get();
			if(!M) continue;
			const int J=I%9;
			const float A=EdadCamada*3+I/9*PI;
			if(!J)
			{
				const FVector D=FVector(FMath::Cos(A),FMath::Sin(A),0);
				M->SetWorldLocationAndRotation(Presa->GetActorLocation()+D*(62+19*FMath::Cos(EdadCamada*4*PI))+FVector(0,0,4),(-D).Rotation());
			}
			else M->SetRelativeRotation(FRotator(16*FMath::Sin(26*EdadCamada+J*PI),(J<=4?1:-1)*(39+((J-1)%4)*34),0));
		}
		if(Mordidas<4 && EdadCamada>=(Mordidas+1)*.5f){++Mordidas;Pulso(Presa.Get(),12);}
	}
	else if(!Crias.IsEmpty()) LimpiarCrias();
	if(Crias.IsEmpty() && Veneno.IsEmpty()) SetComponentTickEnabled(false);
}

FString UComponenteEquipoJE::AlternarArmadura(bool Cambiar)
{
	if(!(SeleccionVeta & ~(EspadaVeta>=0 ? 1<<EspadaVeta : 0))) return {};
	if(Cambiar)
	{
		VestirVeta=!VestirVeta;
		RestaurarVeta();
		GuardarVeta();
	}
	return VestirVeta ? TEXT("[E] Volver al atuendo original") : TEXT("[E] Vestir mi armadura");
}
