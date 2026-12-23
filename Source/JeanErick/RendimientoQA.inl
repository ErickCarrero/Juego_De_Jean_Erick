// -RendimientoQA (con -RedQA): expedición larga para medir. Los dos recorren la mina por paradas y cada PC
// anota cuadro medio, peor 1 %, tirones, tiempos de juego/dibujo/GPU, memoria y actores vivos.
#if !UE_BUILD_SHIPPING
namespace RendimientoVeta
{
	const FVector Paradas[]={{-3400,-900,0},{630,410,0},{3300,-500,0},{8450,-4500,-1500},{3950,0,0},{12950,0,-3000},{18500,0,-3700},{21500,300,-3700}};
	const TCHAR* Nombres[]={TEXT("Explanada"),TEXT("Boca"),TEXT("Muelle"),TEXT("Pozo"),TEXT("Espiral"),TEXT("Empalme"),TEXT("Gruta"),TEXT("Lago")};
	constexpr int32 N=UE_ARRAY_COUNT(Paradas);
	constexpr float Pausa=20.f;

	void Recorrer(ACharacter* C,const APlanetaMinas* Mina,bool Invitado,float Hora)
	{
		static int32 Ultima[2]={-1,-1};
		const int32 P=int32(FMath::Max(0.f,Hora-6)/Pausa);
		if(Hora<6) return;
		if(Ultima[Invitado]!=P)
		{
			Ultima[Invitado]=P;
			// La mitad de las vueltas van separados: es el caso más caro para quien aloja.
			const int32 I=(P+((P/N)%2 && Invitado ? N/2 : 0))%N;
			C->GetCharacterMovement()->StopMovementImmediately();
			C->TeleportTo(Mina->GetActorTransform().TransformPosition(Paradas[I]+FVector(0,Invitado?160:0,115)),FRotator(0,Hora*47,0));
		}
	}

	void Medir(UWorld* W,const TCHAR* Quien,float Hora)
	{
		static TArray<float> Cuadros;
		static double Antes=0,Juego=0,Dibujo=0,Gpu=0;
		static int32 Tramo=-1;
		const double Ya=FPlatformTime::Seconds();
		const int32 T=int32(FMath::Max(0.f,Hora-6)/Pausa);
		const float Dentro=FMath::Fmod(FMath::Max(0.f,Hora-6),Pausa);
		if(T!=Tramo)
		{
			if(Cuadros.Num()>30)
			{
				Cuadros.Sort();
				double Suma=0; int32 Tirones=0;
				for(float F:Cuadros){ Suma+=F; if(F>33.4f) ++Tirones; }
				int32 Actores=0,Fieras=0;
				for(TActorIterator<AActor> It(W);It;++It) ++Actores;
				for(TActorIterator<AEnemigoJE> It(W);It;++It) if(It->EstaVivo()) ++Fieras;
				const int32 C=Cuadros.Num();
				UE_LOG(LogTemp,Display,TEXT("RENDIMIENTO %s t=%d parada=%s fps=%.0f ms=%.2f p99=%.2f max=%.1f tirones=%d juego=%.2f dibujo=%.2f gpu=%.2f mem=%d actores=%d fieras=%d objetos=%d"),
					Quien,int32(Hora),Nombres[FMath::Max(0,Tramo)%N],1000.*C/Suma,Suma/C,Cuadros[FMath::Min(C-1,C*99/100)],Cuadros.Last(),Tirones,Juego/C,Dibujo/C,Gpu/C,
					int32(FPlatformMemory::GetStats().UsedPhysical>>20),Actores,Fieras,GUObjectArray.GetObjectArrayNumMinusAvailable());
			}
			Cuadros.Reset(); Juego=Dibujo=Gpu=0; Tramo=T;
		}
		if(Antes>0 && Dentro>1.5f)
		{
			Cuadros.Add(float((Ya-Antes)*1000));
			Juego+=FPlatformTime::ToMilliseconds(GGameThreadTime);
			Dibujo+=FPlatformTime::ToMilliseconds(GRenderThreadTime);
			Gpu+=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
		}
		Antes=Ya;
	}
}
#endif
