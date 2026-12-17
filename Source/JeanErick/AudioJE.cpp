#include "AudioJE.h"
#include "InterfazJE.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundMix.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundConcurrency.h"
#include "UObject/StrongObjectPtr.h"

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

	static void Emitir(const UObject* Contexto,const FString& Evento,const FVector& Punto,float Ganancia,bool UI)
	{
		if (!Contexto || Evento.IsEmpty() || !Contexto->GetWorld()) return;
		if (!UI && (Evento.EndsWith(TEXT("_Reposo")) || Evento.EndsWith(TEXT("_Paso"))))
		{
			const auto* Camara=UGameplayStatics::GetPlayerCameraManager(Contexto,0);
			if (Camara && FVector::DistSquared(Camara->GetCameraLocation(),Punto)>FMath::Square(2400.)) return;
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
			(Evento.StartsWith(TEXT("Pies_")) || Evento.EndsWith(TEXT("_Paso"))) ? 1 : 0;
		if (UI) UGameplayStatics::PlaySound2D(Contexto,S,G,T,0,Voces(3));
		else UGameplayStatics::PlaySoundAtLocation(Contexto,S,Punto,FRotator::ZeroRotator,G,T,0,Espacio(),Voces(Grupo));
		static const bool Prueba=FCString::Stristr(FCommandLine::Get(),TEXT("-Prueba"))!=nullptr;
		if (Prueba) UE_LOG(LogTemp,Display,TEXT("SONIDO_JE evento=%s toma=%d fuente=%s cuadro=%llu"),*Evento,Toma,*Contexto->GetName(),GFrameCounter);
	}

	void Mundo(const UObject* Contexto,const FString& Evento,const FVector& Punto,float Ganancia)
	{
		Emitir(Contexto,Evento,Punto,Ganancia,false);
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
