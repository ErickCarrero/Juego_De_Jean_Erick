#include "AudioJE.h"
#include "InterfazJE.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundMix.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundConcurrency.h"
#include "UObject/StrongObjectPtr.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"

namespace AudioJE
{
	template<class T>
	static T* Recurso(const FString& Nombre)
	{
		static TMap<FString,TStrongObjectPtr<T>> Banco;
		if (auto* Existente = Banco.Find(Nombre)) return Existente->Get();
		const FString Ruta = TEXT("/Game/Audio/Pulido/")+Nombre;
		T* Valor = FPackageName::DoesPackageExist(Ruta) ? LoadObject<T>(nullptr,*(Ruta+TEXT(".")+Nombre)) : nullptr;
		Banco.Add(Nombre,TStrongObjectPtr<T>(Valor));
		return Valor;
	}

	// El banco entero entra en segundo plano al empezar. Antes cada sonido se leía del disco en su primer golpe.
	void Precargar()
	{
		static TSharedPtr<FStreamableHandle> Banco;
		if(Banco.IsValid()) return;
		TArray<FAssetData> Hay;
		auto& Registro=FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
		// En -game el registro todavía puede estar leyendo el disco cuando aparece el personaje.
		Registro.ScanPathsSynchronous({TEXT("/Game/Audio/Pulido")});
		Registro.GetAssetsByPath(TEXT("/Game/Audio/Pulido"),Hay,true);
		TArray<FSoftObjectPath> Rutas;
		for(const auto& A:Hay) Rutas.Add(A.GetSoftObjectPath());
		if(Rutas.IsEmpty()){ UE_LOG(LogTemp,Warning,TEXT("AUDIO_PRECARGA vacia")); return; }
		const int32 N=Rutas.Num();
		Banco=UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Rutas),
			FStreamableDelegate::CreateLambda([N](){ UE_LOG(LogTemp,Display,TEXT("AUDIO_PRECARGA sonidos=%d"),N); }));
	}

	USoundClass* Clase(const TCHAR* Canal)
	{
		return Recurso<USoundClass>(FString(TEXT("SC_"))+Canal);
	}

	void Mezclar(const UObject* Contexto)
	{
		static TStrongObjectPtr<USoundMix> Mezcla(NewObject<USoundMix>());
		static TWeakObjectPtr<UWorld> MundoActivo;
		if (MundoActivo.Get()!=Contexto->GetWorld())
		{
			MundoActivo=Contexto->GetWorld();
			UGameplayStatics::PushSoundMixModifier(Contexto,Mezcla.Get());
		}
		auto Ajustar=[Contexto](const TCHAR* Canal,float Volumen)
		{
			if (auto* Bus=Clase(Canal))
				UGameplayStatics::SetSoundMixClassOverride(Contexto,Mezcla.Get(),Bus,FMath::Clamp(Volumen,0.f,1.f),1.f,.08f,false);
		};
		const auto& O=FOpcionesJE::Get();
		Ajustar(TEXT("Efectos"),O.Efectos);
		Ajustar(TEXT("Musica"),O.Musica);
		Ajustar(TEXT("Interfaz"),O.Interfaz);
		Ajustar(TEXT("Ambiente"),O.Ambiente);
	}

	USoundAttenuation* Espacio()
	{
		static TStrongObjectPtr<USoundAttenuation> Radio(NewObject<USoundAttenuation>());
		auto& A=Radio->Attenuation;
		A.bSpatialize=true;
		A.bAttenuate=true;
		A.AttenuationShapeExtents=FVector(490,0,0);
		A.FalloffDistance=1850;
		return Radio.Get();
	}

	static USoundConcurrency* Voces(int32 Grupo)
	{
		static TStrongObjectPtr<USoundConcurrency> Limites[4];
		if (!Limites[Grupo].IsValid())
		{
			Limites[Grupo].Reset(NewObject<USoundConcurrency>());
			auto& R=Limites[Grupo]->Concurrency;
			const int32 Maximos[]={14,4,5,3}; // mundo, pasos, avisos, interfaz
			R.MaxCount=Maximos[Grupo];
			R.ResolutionRule=EMaxConcurrentResolutionRule::StopLowestPriority;
		}
		return Limites[Grupo].Get();
	}

	void Original(const UObject* Contexto, USoundBase* Sonido, const FVector& Punto, float Ganancia)
	{
		if (Sonido) UGameplayStatics::PlaySoundAtLocation(Contexto,Sonido,Punto,FRotator::ZeroRotator,
			Ganancia*FOpcionesJE::Get().Efectos,FMath::FRandRange(.97f,1.03f),0,Espacio(),Voces(0));
	}

	UAudioComponent* Tensar(AActor* Actor)
	{
		if(!Actor) return nullptr;
		auto* S=Recurso<USoundBase>(FString::Printf(TEXT("Archer_Tensar_%d"),FMath::RandRange(0,2)));
		return S ? UGameplayStatics::SpawnSoundAttached(S,Actor->GetRootComponent(),NAME_None,FVector::ZeroVector,
			EAttachLocation::KeepRelativeOffset,true,.72f,1.f,0,Espacio(),Voces(0)) : nullptr;
	}

	static void Emitir(const UObject* Contexto,const FString& Evento,const FVector& Punto,float Ganancia,bool UI)
	{
		if (!Contexto || Evento.IsEmpty() || !Contexto->GetWorld()) return;
		// Agrupar contactos casi simultáneos. Los pasos de la fauna ceden espacio a la acción.
		const bool Paso=Evento.EndsWith(TEXT("_Paso"));
		const bool Leve=Paso || Evento.EndsWith(TEXT("_Reposo"));
		const bool Fondo=Evento.StartsWith(TEXT("Fondo_"));
		const bool Mina=Evento==TEXT("Mina_Aviso");
		const auto* MundoAudio=Contexto->GetWorld();
		static TWeakObjectPtr<const UWorld> Escena;
		static TMap<FString,double> Ultimo;
		static double PrioridadHasta=0;
		if(Escena.Get()!=MundoAudio){ Escena=MundoAudio; Ultimo.Reset(); PrioridadHasta=0; }
		const double Ahora=MundoAudio->GetTimeSeconds();
		if(!UI)
		{
			const auto* Camara=UGameplayStatics::GetPlayerCameraManager(Contexto,0);
			const double Dist=Camara ? FVector::Dist(Camara->GetCameraLocation(),Punto) : 0.;
			if(Dist>(Leve ? 1350. : 2340.)) return;
			double& Anterior=Ultimo.FindOrAdd(Evento,-1.);
			if(Ahora>=Anterior && Ahora-Anterior<(Paso?.128:Leve?.45:Evento.EndsWith(TEXT("_Descubre"))?.6:Mina?.015:.042)) return;
			Anterior=Ahora;
			if(Mina || Evento==TEXT("Jugador_Herida") || Evento==TEXT("Nido_Fase"))
				PrioridadHasta=Ahora+(Mina?.78:.36);
			if(Ahora<PrioridadHasta && (Leve || Fondo || Evento.StartsWith(TEXT("Pies_")))) Ganancia*=.29f;
			if(Leve) Ganancia*=1.f-FMath::SmoothStep(480.f,1360.f,float(Dist));
		}
		static TMap<FString,int32> Ultimas;
		int32& Anterior=Ultimas.FindOrAdd(Evento,-1);
		const int32 Toma=(Anterior<0 ? FMath::RandRange(0,2) : (Anterior+FMath::RandRange(1,2))%3);
		auto* S=Recurso<USoundBase>(FString::Printf(TEXT("%s_%d"),*Evento,Toma));
		if (!S) return;
		Anterior=Toma;
		const float G=Ganancia*FMath::FRandRange(.92f,1.f);
		const float T=FMath::FRandRange(.964f,1.038f);
		const int32 Grupo=Evento.EndsWith(TEXT("_Aviso")) ? 2 :
			(Evento.StartsWith(TEXT("Pies_")) || Leve) ? 1 : 0;
		if (UI) UGameplayStatics::PlaySound2D(Contexto,S,G,T,0,Voces(3));
		else UGameplayStatics::PlaySoundAtLocation(Contexto,S,Punto,FRotator::ZeroRotator,G,T,0,Espacio(),Voces(Grupo));
		static const bool Prueba=FCString::Stristr(FCommandLine::Get(),TEXT("-Prueba"))!=nullptr;
		if (Prueba) UE_LOG(LogTemp,Display,TEXT("SONIDO_JE evento=%s toma=%d fuente=%s cuadro=%llu"),*Evento,Toma,*Contexto->GetName(),GFrameCounter);
	}

	void Mundo(const UObject* Contexto,const FString& Evento,const FVector& Punto,float Ganancia)
	{
		Emitir(Contexto,Evento,Punto,Ganancia,false);
	}

	void Lejano(const UObject* Contexto,const FString& Evento,const FVector& Punto,float Ganancia)
	{
		if(!Contexto || !Contexto->GetWorld()) return;
		static TStrongObjectPtr<USoundAttenuation> Radio;
		if(!Radio.IsValid())
		{
			Radio.Reset(NewObject<USoundAttenuation>());
			auto& A=Radio->Attenuation;
			A.bSpatialize=true;
			A.bAttenuate=true;
			A.AttenuationShapeExtents=FVector(1100,0,0);
			A.FalloffDistance=5200;
			// Los agudos se pierden en la roca: se nota que está lejos y no que suena bajito.
			A.bAttenuateWithLPF=true;
			A.LPFRadiusMin=1200;
			A.LPFRadiusMax=5200;
			A.LPFFrequencyAtMin=5200;
			A.LPFFrequencyAtMax=900;
		}
		auto* S=Recurso<USoundBase>(FString::Printf(TEXT("%s_%d"),*Evento,FMath::RandRange(0,2)));
		if(S) UGameplayStatics::PlaySoundAtLocation(Contexto,S,Punto,FRotator::ZeroRotator,Ganancia,FMath::FRandRange(.82f,.94f),0,Radio.Get(),Voces(0));
	}

	void Local(const AActor* Actor,const FString& Evento,float Ganancia)
	{
		if (Actor) Mundo(Actor,Evento,Actor->GetActorLocation(),Ganancia);
	}

	void Interfaz(const UObject* Contexto,const FString& Evento)
	{
		Emitir(Contexto,TEXT("UI_")+Evento,FVector::ZeroVector,.41f,true);
	}
}
