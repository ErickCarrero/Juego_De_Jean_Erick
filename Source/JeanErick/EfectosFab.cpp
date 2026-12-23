// PRUEBA / PROVISIONAL: ver EfectosFab.h.
#include "EfectosFab.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Misc/ConfigCacheIni.h"
#include "ComponenteCombateJE.h"
#include "EquipoJE.h"
#include "PlanetaMinas.h"
#include "NaveBase.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "Misc/PackageName.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

static double GUltimoGolpeFab = -100.0;

namespace EfectosFab
{
	UNiagaraSystem* Sistema(const TCHAR* Clave)
	{
		static TMap<FString, TWeakObjectPtr<UNiagaraSystem>> Cache;
		if (TWeakObjectPtr<UNiagaraSystem>* Ya = Cache.Find(Clave))
		{
			return Ya->Get();
		}
		FString Ruta;
		UNiagaraSystem* S = nullptr;
		if (GConfig->GetString(TEXT("EfectosFab"), Clave, Ruta, GGameIni) && !Ruta.IsEmpty())
		{
			// Los paquetes de Fab son opcionales. No solicitar una carga síncrona de un paquete ausente.
			if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Ruta)))
			{
				UE_LOG(LogTemp,Display,TEXT("EFECTOS_FAB %s sin paquete opcional, usar efecto local"),Clave);
				Cache.Add(Clave,nullptr);
				return nullptr;
			}
			S = LoadObject<UNiagaraSystem>(nullptr, *Ruta);
			UE_LOG(LogTemp, Display, TEXT("EFECTOS_FAB %s=%s %s"), Clave, *Ruta, S ? TEXT("ok") : TEXT("NO_CARGA"));
			if (S)
			{
				S->AddToRoot();
				TArray<FNiagaraVariable> Vars;
				S->GetExposedParameters().GetUserParameters(Vars);
				for (const FNiagaraVariable& V : Vars)
					UE_LOG(LogTemp, Display, TEXT("EFECTOS_FAB_PARAM %s %s (%s)"), Clave, *V.GetName().ToString(), *V.GetType().GetName());
			}
		}
		else UE_LOG(LogTemp, Display, TEXT("EFECTOS_FAB %s sin ruta en %s"), Clave, *GGameIni);
		Cache.Add(Clave, S);
		return S;
	}

	float Numero(const TCHAR* Clave, float PorDefecto)
	{
		float V = PorDefecto;
		GConfig->GetFloat(TEXT("EfectosFab"), Clave, V, GGameIni);
		return V;
	}

	static void Colorear(UNiagaraComponent* C, const FLinearColor& Color)
	{
		if (!C) return;
		for (const TCHAR* N : { TEXT("Color A"), TEXT("Color B"), TEXT("Color"), TEXT("Base Color"), TEXT("Tint") })
		{
			C->SetVariableLinearColor(FName(N), Color);
		}
	}

	void Golpe(const UObject* Contexto, const FVector& Donde, const FRotator& Giro)
	{
		UWorld* W = Contexto ? Contexto->GetWorld() : nullptr;
		if (!W) return;
		Asegurar(W);
		if (UNiagaraSystem* S = Sistema(TEXT("Impacto")))
		{
			const float E = Numero(TEXT("ImpactoEscala"), 1.f);
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(W, S, Donde, Giro, FVector(E));
			GUltimoGolpeFab = W->GetTimeSeconds();
		}
	}

	void Sangre(const UObject* Contexto, const FVector& Donde, const FVector& Dir, float Fuerza, const FLinearColor& Color)
	{
		UWorld* W = Contexto ? Contexto->GetWorld() : nullptr;
		if (!W) return;
		Asegurar(W);
		if (UNiagaraSystem* S = Sistema(TEXT("Sangre")))
		{
			const float E = Numero(TEXT("SangreEscala"), 1.f) * FMath::Clamp(0.6f + 0.25f * Fuerza, 0.6f, 1.4f);
			const FRotator Giro = Dir.IsNearlyZero() ? FRotator::ZeroRotator : Dir.Rotation();
			UNiagaraComponent* C = UNiagaraFunctionLibrary::SpawnSystemAtLocation(W, S, Donde, Giro, FVector(E));
			// Los colores del juego son oscuros (pensados para mallas); a Niagara le van mas vivos.
			Colorear(C, Color * Numero(TEXT("SangreBrillo"), 2.5f));
			GUltimoGolpeFab = W->GetTimeSeconds();
		}
	}

	void Ambientar(AActor* Lugar, bool)
	{
		if (Lugar) Asegurar(Lugar->GetWorld());
	}

	void Asegurar(UWorld* World)
	{
		if (!World || !World->IsGameWorld()) return;
		for (TActorIterator<AGestorEfectosFab> It(World); It; ++It) return;
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		World->SpawnActor<AGestorEfectosFab>(AGestorEfectosFab::StaticClass(), FTransform::Identity, P);
		UE_LOG(LogTemp, Display, TEXT("EFECTOS_FAB gestor creado"));
	}
}


AGestorEfectosFab::AGestorEfectosFab()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	SetActorTickEnabled(true);
}

void AGestorEfectosFab::Tick(float Dt)
{
	Super::Tick(Dt);
	// Solo el holograma tiene energia permanente.
	if (!bNaveLista)
	{
		for (TActorIterator<ANaveBase> It(GetWorld()); It; ++It)
		{
			ANaveBase* Nave = *It;
			static int32 Avisos = 0;
			if (Avisos++ % 300 == 0) UE_LOG(LogTemp, Display, TEXT("EFECTOS_FAB_NAVE_ESPERA %s modulos=%d"), *Nave->GetName(), Nave->NumModulos());
			if (Nave->NumModulos() <= 0) continue;
			bNaveLista = true;
			TInlineComponentArray<UStaticMeshComponent*> Mallas(Nave);
			for (UStaticMeshComponent* M : Mallas)
				if (M && M->GetName() == TEXT("Holograma"))
					if (UNiagaraSystem* N = EfectosFab::Sistema(TEXT("EnergiaHolo")))
						UNiagaraFunctionLibrary::SpawnSystemAttached(N, M, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator, FVector(EfectosFab::Numero(TEXT("EnergiaHoloEscala"), 1.f)), EAttachLocation::KeepRelativeOffset, false, ENCPoolMethod::None, true, true);
			UE_LOG(LogTemp, Display, TEXT("EFECTOS_FAB_NAVE modulos=%d"), Nave->NumModulos());
			break;
		}
	}
	static int32 Fotos = 0;
	static double UltimaFoto = 0.0;
	const bool bFotos=FParse::Param(FCommandLine::Get(), TEXT("FotosFab"));
	if (bFotos && Fotos < (int32)EfectosFab::Numero(TEXT("FotosMax"), 16.f))
	{
		const double T = GetWorld()->GetTimeSeconds();
		if (T - GUltimoGolpeFab < 0.12 && T - UltimaFoto > EfectosFab::Numero(TEXT("FotoCada"), 0.9f))
		{
			UltimaFoto = T;
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("FotosFab") / FString::Printf(TEXT("golpe_%02d.png"), Fotos++), false, false);
		}
	}
	UNiagaraSystem* S = EfectosFab::Sistema(TEXT("Estela"));
	if (!S)
	{
		if(bNaveLista && !bFotos)
		{
			SetActorTickEnabled(false);
			UE_LOG(LogTemp,Display,TEXT("EFECTOS_FAB gestor inactivo sin estela externa"));
		}
		return;
	}
	const float Punto = EfectosFab::Numero(TEXT("EstelaPunto"), 0.55f);
	const int32 Eje = (int32)EfectosFab::Numero(TEXT("EstelaEje"), 0.f);
	const float Escala = EfectosFab::Numero(TEXT("EstelaEscala"), 1.f);
	const bool bSiempre = EfectosFab::Numero(TEXT("EstelaSiempre"), 0.f) > 0.f;
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		ACharacter* C = *It;
		const UComponenteEquipoJE* Equipo = C->FindComponentByClass<UComponenteEquipoJE>();
		const UComponenteCombateJE* Combate = C->FindComponentByClass<UComponenteCombateJE>();
		if (!Equipo || !Combate || !C->IsPlayerControlled()) continue;
		FVector Base, Punta;
		if (!Equipo->LineaHoja(Base, Punta)) continue;
		const int32 Copias = FMath::Clamp((int32)EfectosFab::Numero(TEXT("EstelaCopias"), 1.f), 1, 8);
		const float Desde = EfectosFab::Numero(TEXT("EstelaDesde"), Punto);
		float& R = Resto.FindOrAdd(FObjectKey(C));
		R = (Combate->Atacando() || bSiempre) ? 0.12f : R - Dt;
		if (R > 0.f && Combate->Atacando()) GUltimoGolpeFab = GetWorld()->GetTimeSeconds();
		for (int32 K = 0; K < Copias; ++K)
		{
			TWeakObjectPtr<UNiagaraComponent>& Ref = Estelas.FindOrAdd(FObjectKey(C), {}).FindOrAdd(K);
			if (!Ref.IsValid())
			{
				UNiagaraComponent* NN = UNiagaraFunctionLibrary::SpawnSystemAttached(S, C->GetMesh(), NAME_None, FVector::ZeroVector,
					FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, false, false, ENCPoolMethod::None, true);
				if (!NN) continue;
				NN->SetUsingAbsoluteLocation(true);
				NN->SetUsingAbsoluteRotation(true);
				NN->SetUsingAbsoluteScale(true);
				NN->SetWorldScale3D(FVector(Escala));
				Ref = NN;
			}
			UNiagaraComponent* N = Ref.Get();
			const float Alfa = Copias == 1 ? Punto : FMath::Lerp(Desde, Punto, K / float(Copias - 1));
			const FVector Dir = (Punta - Base).GetSafeNormal();
			const FRotator Giro = Eje == 0 ? FRotationMatrix::MakeFromX(Dir).Rotator() : FRotationMatrix::MakeFromZ(Dir).Rotator();
			N->SetWorldLocationAndRotation(FMath::Lerp(Base, Punta, Alfa), Giro);
			if (R > 0.f && !N->IsActive()) N->Activate(true);
			else if (R <= 0.f && N->IsActive()) N->Deactivate();
		}
	}
}
