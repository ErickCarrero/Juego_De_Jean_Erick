#include "ComponenteProgresionJE.h"
#include "AtributosJE.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "AbilitySystemInterface.h"
#include "Abilities/GameplayAbility.h"
#include "Engine/AssetManager.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

// =====================================================================
// Gameplay Effect generico de modificadores
// =====================================================================

UGEModificadoresJE::UGEModificadoresJE()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	for (const FGameplayAttribute& Atributo : UAtributosJE::Modificables())
	{
		FSetByCallerFloat PorLlamada;
		PorLlamada.DataName = FName(*Atributo.GetName());
		FGameplayModifierInfo Info;
		Info.Attribute = Atributo;
		Info.ModifierOp = EGameplayModOp::Additive;
		Info.ModifierMagnitude = FGameplayEffectModifierMagnitude(PorLlamada);
		Modifiers.Add(Info);
	}
}

// =====================================================================
// Componente
// =====================================================================

UComponenteProgresionJE::UComponenteProgresionJE()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UComponenteProgresionJE* UComponenteProgresionJE::Asegurar(AActor* Actor)
{
	if (!Actor)
	{
		return nullptr;
	}
	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor);
	if (!ASC)
	{
		ASC = NewObject<UAbilitySystemComponent>(Actor, TEXT("SistemaHabilidades"));
		ASC->SetIsReplicated(true);
		ASC->RegisterComponent();
	}
	if (!ASC->GetSet<UAtributosJE>())
	{
		ASC->AddAttributeSetSubobject(NewObject<UAtributosJE>(Actor, TEXT("AtributosJE")));
	}
	ASC->InitAbilityActorInfo(Actor, Actor);

	UComponenteProgresionJE* Prog = Actor->FindComponentByClass<UComponenteProgresionJE>();
	if (!Prog)
	{
		Prog = NewObject<UComponenteProgresionJE>(Actor, TEXT("ProgresionJE"));
		Prog->RegisterComponent();
	}
	return Prog;
}

UAbilitySystemComponent* UComponenteProgresionJE::SistemaHabilidades() const
{
	return UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
}

float UComponenteProgresionJE::Valor(FGameplayAttribute Atributo) const
{
	const UAbilitySystemComponent* ASC = SistemaHabilidades();
	return ASC && ASC->HasAttributeSetForAttribute(Atributo) ? ASC->GetNumericAttribute(Atributo) : 0.f;
}

float UComponenteProgresionJE::Base(FGameplayAttribute Atributo) const
{
	const UAbilitySystemComponent* ASC = SistemaHabilidades();
	return ASC && ASC->HasAttributeSetForAttribute(Atributo) ? ASC->GetNumericAttributeBase(Atributo) : 0.f;
}

void UComponenteProgresionJE::FijarBase(FGameplayAttribute Atributo, float Nuevo)
{
	if (UAbilitySystemComponent* ASC = SistemaHabilidades())
	{
		if (ASC->HasAttributeSetForAttribute(Atributo))
		{
			ASC->SetNumericAttributeBase(Atributo, Nuevo);
		}
	}
}

void UComponenteProgresionJE::AplicarPersonaje(const UDatosPersonajeJE* Personaje)
{
	if (!Personaje)
	{
		return;
	}
	EtiquetaPersonaje = Personaje->Etiqueta;
	for (const FModificadorJE& M : Personaje->AtributosIniciales)
	{
		FijarBase(M.Atributo, M.Valor);
	}
	if (Personaje->Pasiva)
	{
		Adquirir(Personaje->Pasiva);
	}
	for (UDatosHabilidadJE* H : Personaje->Habilidades)
	{
		Adquirir(H);
	}
}

FEstadoObjetoJE* UComponenteProgresionJE::Buscar(const UDatosObjetoJE* Objeto)
{
	return Inventario.FindByPredicate([Objeto](const FEstadoObjetoJE& E) { return E.Datos == Objeto; });
}

const FEstadoObjetoJE* UComponenteProgresionJE::Buscar(const UDatosObjetoJE* Objeto) const
{
	return Inventario.FindByPredicate([Objeto](const FEstadoObjetoJE& E) { return E.Datos == Objeto; });
}

int32 UComponenteProgresionJE::Copias(const UDatosObjetoJE* Objeto) const
{
	const FEstadoObjetoJE* E = Buscar(Objeto);
	return E ? E->Copias : 0;
}

TArray<UDatosObjetoJE*> UComponenteProgresionJE::Objetos() const
{
	TArray<UDatosObjetoJE*> Lista;
	for (const FEstadoObjetoJE& E : Inventario)
	{
		Lista.Add(E.Datos);
	}
	return Lista;
}

FGameplayTagContainer UComponenteProgresionJE::EtiquetasTotales() const
{
	FGameplayTagContainer Total;
	if (EtiquetaPersonaje.IsValid())
	{
		Total.AddTag(EtiquetaPersonaje);
	}
	for (const FEstadoObjetoJE& E : Inventario)
	{
		if (E.Datos)
		{
			Total.AppendTags(E.Datos->Etiquetas);
		}
	}
	return Total;
}

bool UComponenteProgresionJE::PuedeAdquirir(const UDatosObjetoJE* Objeto) const
{
	if (!Objeto)
	{
		return false;
	}
	const FRestriccionesJE& R = Objeto->Restricciones;
	if (R.MaxCopias > 0 && Copias(Objeto) >= R.MaxCopias)
	{
		return false;
	}
	const FGameplayTagContainer Tengo = EtiquetasTotales();
	if (!R.Requiere.IsEmpty() && !Tengo.HasAll(R.Requiere))
	{
		return false;
	}
	if (!R.IncompatibleCon.IsEmpty() && Tengo.HasAny(R.IncompatibleCon))
	{
		return false;
	}
	return true;
}

FActiveGameplayEffectHandle UComponenteProgresionJE::AplicarModificadores(const TArray<FModificadorJE>& Modificadores)
{
	UAbilitySystemComponent* ASC = SistemaHabilidades();
	if (!ASC || Modificadores.Num() == 0)
	{
		return FActiveGameplayEffectHandle();
	}
	FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(UGEModificadoresJE::StaticClass(), 1.f, ASC->MakeEffectContext());
	if (!Spec.IsValid())
	{
		return FActiveGameplayEffectHandle();
	}
	// Todos en cero y luego los que trae el objeto (un atributo que no esta en la lista no se puede modificar asi).
	for (const FGameplayAttribute& A : UAtributosJE::Modificables())
	{
		Spec.Data->SetSetByCallerMagnitude(FName(*A.GetName()), 0.f);
	}
	for (const FModificadorJE& M : Modificadores)
	{
		if (UAtributosJE::Modificables().Contains(M.Atributo))
		{
			const FName Nombre(*M.Atributo.GetName());
			Spec.Data->SetSetByCallerMagnitude(Nombre, Spec.Data->GetSetByCallerMagnitude(Nombre, false, 0.f) + M.Valor);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("Progresion: el atributo %s no se puede modificar con Modificadores (usa un Gameplay Effect)."), *M.Atributo.GetName());
		}
	}
	return ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
}

bool UComponenteProgresionJE::Adquirir(UDatosObjetoJE* Objeto)
{
	UAbilitySystemComponent* ASC = SistemaHabilidades();
	if (!ASC || !PuedeAdquirir(Objeto))
	{
		return false;
	}
	FEstadoObjetoJE* E = Buscar(Objeto);
	if (!E)
	{
		E = &Inventario.AddDefaulted_GetRef();
		E->Datos = Objeto;
		// Las habilidades se dan una sola vez.
		for (const TSubclassOf<UGameplayAbility>& Clase : Objeto->Habilidades)
		{
			if (Clase)
			{
				E->Habilidades.Add(ASC->GiveAbility(FGameplayAbilitySpec(Clase, 1, INDEX_NONE, this)));
			}
		}
	}
	++E->Copias;
	// Rendimiento decreciente: cada copia nueva suma un poco menos que la anterior.
	TArray<FModificadorJE> DeEstaCopia = Objeto->Modificadores;
	const float Rinde = RendimientoCopia(Objeto->FactorApilado, E->Copias);
	for (FModificadorJE& M : DeEstaCopia)
	{
		M.Valor *= Rinde;
	}
	const FActiveGameplayEffectHandle H = AplicarModificadores(DeEstaCopia);
	if (H.IsValid())
	{
		E->Efectos.Add(H);
	}
	for (const TSubclassOf<UGameplayEffect>& Clase : Objeto->Efectos)
	{
		if (Clase)
		{
			const FActiveGameplayEffectHandle HE = ASC->ApplyGameplayEffectToSelf(Clase.GetDefaultObject(), 1.f, ASC->MakeEffectContext());
			if (HE.IsValid())
			{
				E->Efectos.Add(HE);
			}
		}
	}
	const int32 N = E->Copias;
	for (const FActivacionJE& A : Objeto->Activaciones)
	{
		if (A.Efecto)
		{
			A.Efecto->Adquirido(this, N);
		}
	}
	RecalcularSinergias();
	AlCambiarObjeto.Broadcast(Objeto, N);
	return true;
}

bool UComponenteProgresionJE::Quitar(UDatosObjetoJE* Objeto)
{
	UAbilitySystemComponent* ASC = SistemaHabilidades();
	FEstadoObjetoJE* E = Buscar(Objeto);
	if (!ASC || !E || E->Copias <= 0)
	{
		return false;
	}
	// Cada copia aplico los mismos efectos: se quitan los de la ultima.
	const int32 PorCopia = (Objeto->Modificadores.Num() > 0 ? 1 : 0) + Objeto->Efectos.Num();
	for (int32 i = 0; i < PorCopia && E->Efectos.Num() > 0; ++i)
	{
		ASC->RemoveActiveGameplayEffect(E->Efectos.Pop());
	}
	--E->Copias;
	const int32 N = E->Copias;
	for (const FActivacionJE& A : Objeto->Activaciones)
	{
		if (A.Efecto)
		{
			A.Efecto->Quitado(this, N);
		}
	}
	if (N <= 0)
	{
		for (const FGameplayAbilitySpecHandle& H : E->Habilidades)
		{
			ASC->ClearAbility(H);
		}
		Inventario.RemoveAll([Objeto](const FEstadoObjetoJE& X) { return X.Datos == Objeto; });
	}
	RecalcularSinergias();
	AlCambiarObjeto.Broadcast(Objeto, N);
	return true;
}

float UComponenteProgresionJE::TiempoDesdeProc(const UDatosObjetoJE* Objeto,int32 Indice) const
{
	const float* Ultima=UltimaActivacion.Find(TPair<const UDatosObjetoJE*,int32>(Objeto,Indice));
	return Ultima && GetWorld() ? GetWorld()->GetTimeSeconds()-*Ultima : -1.f;
}

void UComponenteProgresionJE::RecalcularSinergias()
{
	UAbilitySystemComponent* ASC = SistemaHabilidades();
	if (!ASC)
	{
		return;
	}
	for (const FActiveGameplayEffectHandle& H : EfectosSinergia)
	{
		ASC->RemoveActiveGameplayEffect(H);
	}
	EfectosSinergia.Reset();
	SinergiasActivas.Reset();
	for (const FEstadoObjetoJE& E : Inventario)
	{
		if (!E.Datos || E.Datos->Sinergias.Num() == 0)
		{
			continue;
		}
		// Etiquetas de los OTROS objetos (y del personaje): un objeto no hace sinergia consigo mismo.
		FGameplayTagContainer Otros;
		if (EtiquetaPersonaje.IsValid())
		{
			Otros.AddTag(EtiquetaPersonaje);
		}
		for (const FEstadoObjetoJE& O : Inventario)
		{
			if (O.Datos && O.Datos != E.Datos)
			{
				Otros.AppendTags(O.Datos->Etiquetas);
			}
		}
		for (const FSinergiaJE& S : E.Datos->Sinergias)
		{
			if (S.Requiere.IsEmpty() || !Otros.HasAll(S.Requiere))
			{
				continue;
			}
			SinergiasActivas.Add(E.Datos.Get());
			const FActiveGameplayEffectHandle H = AplicarModificadores(S.Modificadores);
			if (H.IsValid())
			{
				EfectosSinergia.Add(H);
			}
			for (const TSubclassOf<UGameplayEffect>& Clase : S.Efectos)
			{
				if (Clase)
				{
					const FActiveGameplayEffectHandle HE = ASC->ApplyGameplayEffectToSelf(Clase.GetDefaultObject(), 1.f, ASC->MakeEffectContext());
					if (HE.IsValid())
					{
						EfectosSinergia.Add(HE);
					}
				}
			}
		}
	}
}

float UComponenteProgresionJE::RendimientoCopia(float Factor, int32 Copia)
{
	return 1.f / (1.f + FMath::Max(0.f, Factor) * FMath::Max(0, Copia - 1));
}

void UComponenteProgresionJE::NotificarEvento(const FInfoEventoJE& Evento)
{
	AlEvento.Broadcast(Evento);
	const UWorld* World = GetWorld();
	const float Ahora = World ? World->GetTimeSeconds() : 0.f;
	// Copia: un efecto podria dar o quitar objetos mientras recorremos.
	const TArray<FEstadoObjetoJE> Lista = Inventario;
	for (const FEstadoObjetoJE& E : Lista)
	{
		if (!E.Datos)
		{
			continue;
		}
		for (int32 i = 0; i < E.Datos->Activaciones.Num(); ++i)
		{
			const FActivacionJE& A = E.Datos->Activaciones[i];
			if (!A.Efecto || !A.Evento.IsValid() || !Evento.Evento.MatchesTag(A.Evento))
			{
				continue;
			}
			if (!A.SoloSiGolpeTiene.IsEmpty())
			{
				FGameplayTagContainer DelGolpe = Evento.Dano.Etiquetas;
				if (Evento.Dano.Tipo.IsValid())
				{
					DelGolpe.AddTag(Evento.Dano.Tipo);
				}
				if (!DelGolpe.HasAny(A.SoloSiGolpeTiene))
				{
					continue;
				}
			}
			const TPair<const UDatosObjetoJE*, int32> Clave(E.Datos, i);
			if (A.Enfriamiento > 0.f)
			{
				if (const float* Ultima = UltimaActivacion.Find(Clave))
				{
					if (Ahora - *Ultima < A.Enfriamiento)
					{
						continue;
					}
				}
			}
			const float Prob = FMath::Clamp(A.Probabilidad + A.ProbabilidadPorCopia * (E.Copias - 1), 0.f, 1.f);
			if (Prob < 1.f && FMath::FRand() >= Prob)
			{
				continue;
			}
			UltimaActivacion.Add(Clave, Ahora);
			A.Efecto->Activar(this, Evento, E.Copias);
		}
	}
}

// =====================================================================
// Elegir al azar
// =====================================================================

TArray<UDatosObjetoJE*> UComponenteProgresionJE::CargarTodos(FName Tipo)
{
	TArray<UDatosObjetoJE*> Lista;
	if (!UAssetManager::IsInitialized())
	{
		return Lista;
	}
	UAssetManager& AM = UAssetManager::Get();
	TArray<FPrimaryAssetId> Ids;
	AM.GetPrimaryAssetIdList(FPrimaryAssetType(Tipo), Ids);
	for (const FPrimaryAssetId& Id : Ids)
	{
		if (UDatosObjetoJE* D = Cast<UDatosObjetoJE>(AM.GetPrimaryAssetPath(Id).TryLoad()))
		{
			Lista.Add(D);
		}
	}
	return Lista;
}

TArray<UDatosObjetoJE*> UComponenteProgresionJE::ElegirAlAzar(FName Tipo, int32 Cantidad, const TMap<ERarezaJE, float>& PesosRareza)
{
	static const TMap<ERarezaJE, float> PesosPorDefecto = {
		{ ERarezaJE::Comun, 60.f }, { ERarezaJE::PocoComun, 25.f }, { ERarezaJE::Rara, 10.f },
		{ ERarezaJE::Epica, 4.f }, { ERarezaJE::Legendaria, 1.f }, { ERarezaJE::Unica, 0.f } };
	const TMap<ERarezaJE, float>& Pesos = PesosRareza.Num() > 0 ? PesosRareza : PesosPorDefecto;

	TArray<UDatosObjetoJE*> Candidatos;
	TArray<float> Peso;
	for (UDatosObjetoJE* D : CargarTodos(Tipo))
	{
		const float* PR = Pesos.Find(D->Rareza);
		const float P = (PR ? *PR : 0.f) * D->PesoAparicion;
		if (P > 0.f && PuedeAdquirir(D))
		{
			Candidatos.Add(D);
			Peso.Add(P);
		}
	}
	TArray<UDatosObjetoJE*> Elegidos;
	while (Elegidos.Num() < Cantidad && Candidatos.Num() > 0)
	{
		float Total = 0.f;
		for (float P : Peso)
		{
			Total += P;
		}
		float Tiro = FMath::FRand() * Total;
		int32 i = 0;
		for (; i < Candidatos.Num() - 1; ++i)
		{
			Tiro -= Peso[i];
			if (Tiro <= 0.f)
			{
				break;
			}
		}
		Elegidos.Add(Candidatos[i]);
		Candidatos.RemoveAt(i);
		Peso.RemoveAt(i);
	}
	return Elegidos;
}
