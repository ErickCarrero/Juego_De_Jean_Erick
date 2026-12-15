#include "EquipoJE.h"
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
	PrimaryComponentTick.bCanEverTick = false;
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
		if (Partida)
		{
			// Partida nueva: el equipo se pierde con ella.
			TWeakObjectPtr<UComponenteEquipoJE> Debil(E);
			Partida->AlEmpezarPartida.AddLambda([Debil](int32) { if (Debil.IsValid()) { Debil->QuitarTodo(); } });
		}
	}
	return E;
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

void UComponenteEquipoJE::ActualizarArmaBase()
{
	if (ArmaBase)
	{
		ArmaBase->SetVisibility(!Puesto.Contains(ERanuraEquipoJE::Arma));
	}
}

bool UComponenteEquipoJE::Equipar(UDatosEquipoJE* Equipo)
{
	UComponenteProgresionJE* Prog = GetOwner() ? GetOwner()->FindComponentByClass<UComponenteProgresionJE>() : nullptr;
	if (!Prog || !Equipo || EnRanura(Equipo->Ranura) == Equipo)
	{
		return false;
	}
	// Lo que habia en la ranura se va (con sus bonos).
	if (UDatosEquipoJE* Antes = EnRanura(Equipo->Ranura))
	{
		Prog->Quitar(Antes);
		Puesto.Remove(Equipo->Ranura);
	}
	if (TObjectPtr<USkeletalMeshComponent>* Vieja = Mallas.Find(Equipo->Ranura))
	{
		if (*Vieja)
		{
			(*Vieja)->DestroyComponent();
		}
		Mallas.Remove(Equipo->Ranura);
	}
	if (!Prog->Adquirir(Equipo))
	{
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
