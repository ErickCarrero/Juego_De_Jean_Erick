#include "PartidaJE.h"
#include "AudioJE.h"
#include "ComponenteProgresionJE.h"
#include "AtributosJE.h"
#include "DatosJE.h"
#include "EtiquetasJE.h"
#include "EquipoJE.h"
#include "EnemigoJE.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/Package.h"

// =====================================================================
// Objetos de partida
// =====================================================================

namespace
{
	UDatosObjetoJE* CrearPrueba(const TCHAR* Id, const TCHAR* Nombre, const TCHAR* Descripcion, const FGameplayAttribute& Atributo, float Valor,
		const FGameplayTag& Rasgo)
	{
		UDatosReliquiaJE* R = NewObject<UDatosReliquiaJE>(GetTransientPackage(), FName(Id), RF_Transient);
		R->Nombre = FText::FromString(Nombre);
		R->Descripcion = FText::FromString(Descripcion);
		R->Rareza = ERarezaJE::Comun;
		R->Modificadores.Add(FModificadorJE(Atributo, Valor));
		R->Etiquetas.AddTag(Rasgo);
		return R;
	}
}

const TArray<UDatosObjetoJE*>& ULibreriaPartidaJE::ObjetosDePrueba()
{
	// PROVISIONALES: valores chicos para probar el apilado y los topes. Se reemplazan por Data Assets.
	static TArray<TStrongObjectPtr<UDatosObjetoJE>> Fuertes;
	static TArray<UDatosObjetoJE*> Lista;
	if (Lista.Num() == 0)
	{
		Fuertes.Add(TStrongObjectPtr<UDatosObjetoJE>(CrearPrueba(TEXT("PRUEBA_Botas"), TEXT("Botas de impulso"),
			TEXT("+12% velocidad al moverte. Cada copia rinde un poco menos."), UAtributosJE::GetVelocidadMovAttribute(), 0.12f, EtiquetasJE::Rasgo_Movilidad)));
		Fuertes.Add(TStrongObjectPtr<UDatosObjetoJE>(CrearPrueba(TEXT("PRUEBA_Resortes"), TEXT("Resortes"),
			TEXT("+20% altura de salto. Cada copia rinde un poco menos."), UAtributosJE::GetMultSaltoAttribute(), 0.2f, EtiquetasJE::Rasgo_Movilidad)));
		Fuertes.Add(TStrongObjectPtr<UDatosObjetoJE>(CrearPrueba(TEXT("PRUEBA_Afilador"), TEXT("Piedra de afilar"),
			TEXT("+10% de daño. Cada copia rinde un poco menos."), UAtributosJE::GetMultDanoAttribute(), 0.1f, EtiquetasJE::Rasgo_Filo)));
		Fuertes.Add(TStrongObjectPtr<UDatosObjetoJE>(CrearPrueba(TEXT("Veta_Micelio"), TEXT("Micelio reparador"),
			TEXT("Recupera 2 de vida por segundo tras 4 s sin recibir daño. Las copias tienen rendimiento decreciente."),
			UAtributosJE::GetRegeneracionAttribute(), 2.f, EtiquetasJE::Rasgo_Tiempo)));
		UDatosObjetoJE* Reloj = CrearPrueba(TEXT("PRUEBA_Reloj"), TEXT("Reloj de arena"),
			TEXT("-10% de enfriamiento de habilidades (tope 50%). Sinergia: con algo de Filo, +8% crítico."),
			UAtributosJE::GetReduccionEnfriamientoAttribute(), 0.1f, EtiquetasJE::Rasgo_Tiempo);
		// Sinergia de PRUEBA: el reloj con cualquier objeto de corte da critico (una vez, no por copia).
		FSinergiaJE Sinergia;
		Sinergia.Descripcion = FText::FromString(TEXT("Filo a tiempo: +8% de crítico si también llevas algo de corte."));
		Sinergia.Requiere.AddTag(EtiquetasJE::Rasgo_Filo);
		Sinergia.Modificadores.Add(FModificadorJE(UAtributosJE::GetProbCriticoAttribute(), 0.08f));
		Reloj->Sinergias.Add(Sinergia);
		Fuertes.Add(TStrongObjectPtr<UDatosObjetoJE>(Reloj));
		for (const TStrongObjectPtr<UDatosObjetoJE>& F : Fuertes)
		{
			Lista.Add(F.Get());
		}
	}
	return Lista;
}

TArray<UDatosObjetoJE*> ULibreriaPartidaJE::ObjetosDePartida()
{
	TArray<UDatosObjetoJE*> L = UComponenteProgresionJE::CargarTodos(TEXT("Reliquia"));
	L.Append(UComponenteProgresionJE::CargarTodos(TEXT("Equipo")));
	L.Append(ObjetosDePrueba());
	L.Append(UDatosEquipoJE::DePrueba());
	return L;
}

UDatosObjetoJE* ULibreriaPartidaJE::Buscar(const FString& Nombre)
{
	for (UDatosObjetoJE* O : ObjetosDePartida())
	{
		if (O && (O->GetName().Equals(Nombre, ESearchCase::IgnoreCase) || O->GetName().Equals(TEXT("PRUEBA_") + Nombre, ESearchCase::IgnoreCase)))
		{
			return O;
		}
	}
	return nullptr;
}

// =====================================================================
// Componente
// =====================================================================

UComponentePartidaJE::UComponentePartidaJE()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UComponentePartidaJE* UComponentePartidaJE::Asegurar(AActor* Actor)
{
	if (!Actor)
	{
		return nullptr;
	}
	UComponenteProgresionJE::Asegurar(Actor);
	UComponentePartidaJE* P = Actor->FindComponentByClass<UComponentePartidaJE>();
	if (!P)
	{
		P = NewObject<UComponentePartidaJE>(Actor, TEXT("PartidaJE"));
		P->RegisterComponent();
	}
	return P;
}

UComponenteProgresionJE* UComponentePartidaJE::Progresion() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UComponenteProgresionJE>() : nullptr;
}

void UComponentePartidaJE::BeginPlay()
{
	Super::BeginPlay();
	if (UComponenteProgresionJE* Prog = Progresion())
	{
		ManejadorEvento = Prog->AlEvento.AddUObject(this, &UComponentePartidaJE::AlEvento);
	}
	EmpezarPartida();
}

void UComponentePartidaJE::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UComponenteProgresionJE* Prog = Progresion())
	{
		Prog->AlEvento.Remove(ManejadorEvento);
	}
	Super::EndPlay(EndPlayReason);
}

float UComponentePartidaJE::Tiempo() const
{
	return float(TiempoActivo);
}

float UComponentePartidaJE::FraccionNivel() const
{
	return FMath::Clamp(Experiencia / FMath::Max(ExperienciaParaSubir(NivelPartida), 1.f), 0.f, 1.f);
}

int32 UComponentePartidaJE::NivelEnemigos() const
{
#if !UE_BUILD_SHIPPING
	// -NivelQA=N: comprobar el daño a un nivel alto sin esperar.
	static const int32 Fijo=[](){ int32 N=0; FParse::Value(FCommandLine::Get(),TEXT("NivelQA="),N); return N; }();
	if(Fijo>0) return Fijo;
#endif
	return 1 + FMath::FloorToInt(Tiempo() / 90.f);
}

float UComponentePartidaJE::ExperienciaPorBaja(const AActor* Enemigo)
{
	const AEnemigoJE* E = Cast<AEnemigoJE>(Enemigo);
	switch (E ? E->Tipo() : ETipoEnemigoJE::Normal)
	{
	case ETipoEnemigoJE::Especial: return 25.f;
	case ETipoEnemigoJE::MiniJefe: return 60.f;
	case ETipoEnemigoJE::Jefe:     return 150.f;
	default:                       return 10.f;
	}
}

float UComponentePartidaJE::ExperienciaParaSubir(int32 N)
{
	// Nivel 2 a las 2 bajas normales; cada nivel pide 35% mas que el anterior.
	return 20.f * FMath::Pow(1.35f, float(FMath::Max(N, 1) - 1));
}

void UComponentePartidaJE::EmpezarPartida()
{
	// Se quita solo lo ganado en la partida (lo que el personaje trae de base no se toca).
	if (UComponenteProgresionJE* Prog = Progresion())
	{
		for (int32 i = 0; i < Ganados.Num(); ++i)
		{
			for (int32 c = 0; c < CopiasGanadas[i]; ++c)
			{
				Prog->Quitar(Ganados[i]);
			}
		}
	}
	const FString Antes = Resumen();
	Ganados.Reset();
	CopiasGanadas.Reset();
	BajasPartida = 0;
	++NumeroPartida;
	NivelPartida = 1;
	Experiencia = 0.f;
	TiempoActivo = 0.0;
	UE_LOG(LogTemp, Display, TEXT("PARTIDA_NUEVA numero=%d (se pierde: %s)"), NumeroPartida, Antes.IsEmpty() ? TEXT("nada") : *Antes);
	AlEmpezarPartida.Broadcast(NumeroPartida);
}

void UComponentePartidaJE::SonarPremio()
{
	if (CuadroPremio==GFrameCounter) return;
	CuadroPremio=GFrameCounter;
	AudioJE::Local(GetOwner(),TEXT("Objetos_Premio"));
}

bool UComponentePartidaJE::Ganar(UDatosObjetoJE* Objeto)
{
	UComponenteProgresionJE* Prog = Progresion();
	// El equipo va a su ranura (reemplaza al anterior); se pierde igual al empezar otra partida.
	if (UDatosEquipoJE* Equipo = Cast<UDatosEquipoJE>(Objeto))
	{
		UComponenteEquipoJE* E = GetOwner() ? GetOwner()->FindComponentByClass<UComponenteEquipoJE>() : nullptr;
		if (!E || !E->Equipar(Equipo))
		{
			return false;
		}
		UE_LOG(LogTemp, Display, TEXT("PARTIDA_EQUIPO %s"), *Equipo->Nombre.ToString());
		SonarPremio();
		AlGanarObjeto.Broadcast(Objeto, 1);
		return true;
	}
	if (!Prog || !Objeto || !Prog->Adquirir(Objeto))
	{
		return false;
	}
	int32 i = Ganados.IndexOfByKey(Objeto);
	if (i == INDEX_NONE)
	{
		i = Ganados.Add(Objeto);
		CopiasGanadas.Add(0);
	}
	++CopiasGanadas[i];
	UE_LOG(LogTemp, Display, TEXT("PARTIDA_OBJETO %s x%d"), *Objeto->Nombre.ToString(), CopiasGanadas[i]);
	SonarPremio();
	AlGanarObjeto.Broadcast(Objeto, CopiasGanadas[i]);
	return true;
}

int32 UComponentePartidaJE::Copias(const UDatosObjetoJE* Objeto) const
{
	const int32 i = Ganados.IndexOfByKey(Objeto);
	return i == INDEX_NONE ? 0 : CopiasGanadas[i];
}

UDatosObjetoJE* UComponentePartidaJE::ElegirAlAzar() const
{
	const UComponenteProgresionJE* Prog = Progresion();
	TArray<UDatosObjetoJE*> Candidatos;
	float Total = 0.f;
	for (UDatosObjetoJE* O : ULibreriaPartidaJE::ObjetosDePartida())
	{
		if (O && O->IsA<UDatosReliquiaJE>() && O->PesoAparicion > 0.f && O->Rareza != ERarezaJE::Unica && (!Prog || Prog->PuedeAdquirir(O)))
		{
			Candidatos.Add(O);
			Total += O->PesoAparicion;
		}
	}
	float Tiro = FMath::FRand() * Total;
	for (UDatosObjetoJE* O : Candidatos)
	{
		Tiro -= O->PesoAparicion;
		if (Tiro <= 0.f)
		{
			return O;
		}
	}
	return Candidatos.Num() > 0 ? Candidatos.Last() : nullptr;
}

FString UComponentePartidaJE::Resumen() const
{
	TArray<FString> Partes;
	for (int32 i = 0; i < Ganados.Num(); ++i)
	{
		if (Ganados[i])
		{
			Partes.Add(FString::Printf(TEXT("%s x%d"), *Ganados[i]->Nombre.ToString(), CopiasGanadas[i]));
		}
	}
	if (const auto* Equipo = GetOwner()->FindComponentByClass<UComponenteEquipoJE>())
	{
		const FString Lista = Equipo->Resumen();
		if (!Lista.IsEmpty()) Partes.Add(Lista);
	}
	return FString::Join(Partes, TEXT(", "));
}

void UComponentePartidaJE::AlEvento(const FInfoEventoJE& Evento)
{
	if (!Evento.Evento.MatchesTagExact(EtiquetasJE::Evento_Matar.GetTag()))
	{
		return;
	}
	++BajasPartida;
	Experiencia += ExperienciaPorBaja(Evento.Objetivo);
	while (Experiencia >= ExperienciaParaSubir(NivelPartida))
	{
		Experiencia -= ExperienciaParaSubir(NivelPartida);
		++NivelPartida;
		AudioJE::Local(GetOwner(),TEXT("Jugador_Nivel"));
		UE_LOG(LogTemp, Display, TEXT("PARTIDA_NIVEL nivel=%d bajas=%d"), NivelPartida, BajasPartida);
	}
	// Las bajas conceden experiencia. El equipo y las reliquias salen de los cofres.
}
