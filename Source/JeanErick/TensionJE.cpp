#include "TensionJE.h"
#include "AudioJE.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Sistema/EnemigoJE.h"

namespace
{
	// Más cerca de esto ya se oyen sus pasos y su voz normal.
	constexpr float LejosMin=1500.f, LejosMax=5200.f;
	constexpr float CercaMax=1500.f, CercaMin=700.f;
	// Sin enemigos encima durante este tiempo, el siguiente encuentro vuelve a empezar en silencio.
	constexpr float CalmaParaSusto=12.f;
	constexpr float DuraSilencio=1.1f;
	// En plena pelea los enemigos sueltan al jugador un momento: no es calma todavía.
	constexpr float TrasPelea=4.f;

	// El objetivo de un enemigo solo existe en el anfitrión. El invitado mira su estado: si está cerca y ya no está quieto, va por alguien.
	bool VaPor(const AEnemigoJE* E, APawn* Oyente, float Dist)
	{
		if(E->HasAuthority()) return E->ApuntaA(Oyente);
		return Dist<1800.f && !E->ResumenQA().StartsWith(TEXT("estado=0"));
	}
}

void FTensionJE::Olvidar() { *this=FTensionJE(); }

void FTensionJE::Escuchar(APawn* Oyente, float Paso)
{
	if(!Oyente || !Oyente->GetWorld()) return;
	const FVector Oido=Oyente->GetActorLocation();
	bool bEncima=false;
	float Cercano=CercaMax;
	TArray<AEnemigoJE*,TInlineAllocator<16>> Lejos;
	for(TActorIterator<AEnemigoJE> It(Oyente->GetWorld());It;++It)
	{
		if(!It->EstaVivo() || It->IsHidden() || !It->DatosVivos()) continue;
		const FVector D=It->GetActorLocation()-Oido;
		const float Dist=float(D.Size());
		if(VaPor(*It,Oyente,Dist)) { bEncima=true; continue; }
		// Otro nivel del pozo no cuenta como cerca.
		if(FMath::Abs(D.Z)<450.f) Cercano=FMath::Min(Cercano,float(D.Size2D()));
		if(Dist>LejosMin && Dist<LejosMax && !It->EstaPreparando()) Lejos.Add(*It);
	}

	bPerseguido=bEncima;
	Silencio=FMath::Max(0.f,Silencio-Paso);
	if(bEncima)
	{
		if(!bVisto && Calma>=CalmaParaSusto)
		{
			Silencio=DuraSilencio;
			UE_LOG(LogTemp,Display,TEXT("TENSION_JE silencio calma=%.1f"),Calma);
		}
		bVisto=true;
		Calma=0.f;
	}
	else
	{
		bVisto=false;
		Calma+=Paso;
	}

	// La mina se calla alrededor de quien acecha: es una pista, no un truco.
	Aire=Silencio>0.f ? 0.f : bEncima || Calma<TrasPelea ? 1.f : FMath::GetMappedRangeValueClamped(FVector2f(CercaMin,CercaMax),FVector2f(.16f,1.f),Cercano);

	static float Anotado=1.f;
	if(FMath::Abs(Aire-Anotado)>.2f)
	{
		Anotado=Aire;
		UE_LOG(LogTemp,Display,TEXT("TENSION_JE aire=%.2f cercano=%.0f perseguido=%d"),Aire,Cercano,bEncima);
	}
	ProximaLlamada-=Paso;
	if(ProximaLlamada>0.f || Calma<TrasPelea || Lejos.IsEmpty()) return;
	const AEnemigoJE* Quien=Lejos[FMath::RandHelper(Lejos.Num())];
	const float Dist=float(FVector::Dist(Quien->GetActorLocation(),Oido));
	const auto* Datos=Quien->DatosVivos();
	const FName Voz=FMath::RandBool() ? Datos->SonidoReposo : Datos->SonidoDescubre;
	if(!Datos->BancoAudio.IsNone() && !Voz.IsNone())
		AudioJE::Lejano(Oyente,Datos->BancoAudio.ToString()+TEXT("_")+Voz.ToString(),Quien->GetActorLocation());
	ProximaLlamada=FMath::FRandRange(16.f,38.f);
	UE_LOG(LogTemp,Display,TEXT("TENSION_JE llamada=%s dist=%.0f"),*Datos->BancoAudio.ToString(),Dist);
}
