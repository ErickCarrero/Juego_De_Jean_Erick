if(FParse::Param(FCommandLine::Get(),TEXT("PruebaAgujas")) && Planeta->Carretilla.IsValid())
{
	Planeta->FijarPacifico(true);
	auto* V=Planeta->Carretilla.Get();
	auto Estado=[this,V](const TCHAR* Nombre){
		const FVector X=Planeta->GetActorTransform().InverseTransformPosition(V->GetActorLocation());
		UE_LOG(LogTemp,Display,TEXT("CAMBIO_QA %s guiado=%d empuja=%d local=%s"),Nombre,int(V->SobreVia()),int(V->Empujando()),*X.ToString());
		FotoViaje(Nombre);
	};
	auto Marcha=[this,P,V](float Inicio,int Pasos,float Signo){
		for(int J=0;J<Pasos;++J) Despues(Inicio+J/60.f,[V,P,Signo](){V->Guiar(P,0,Signo);});
	};
	auto Preparar=[this,V,Ir](FVector Pie){
		V->Aparcar(Planeta->GetActorTransform().TransformPosition(Pie+FVector(140,0,0)),Planeta->GiroLlegada());
		Ir(Pie,0);
	};
	auto Cambiar=[this,P](){
		FString Msg;
		const bool Resultado=Planeta->UsarPalanca(P,true,Msg);
		UE_LOG(LogTemp,Display,TEXT("PALANCA_QA usar=%d %s"),int(Resultado),*Msg);
	};
	Despues(.4f,[Preparar](){Preparar(FVector(2620,0,0));});
	Despues(1.f,[V,P](){V->Agarrar(P);});
	Despues(1.4f,[Estado](){Estado(TEXT("Puente"));});
	Marcha(1.6f,355,1);
	Despues(7.62f,[Estado](){Estado(TEXT("Recta"));});
	Marcha(7.8f,367,-1);
	Despues(13.96f,[Estado](){Estado(TEXT("Regreso"));});
	Despues(14.15f,Cambiar);
	Despues(14.6f,[Estado](){Estado(TEXT("Desvio"));});
	Marcha(14.8f,545,1);
	Despues(18.f,[Estado](){Estado(TEXT("Curva"));});
	Despues(24.f,[Estado](){Estado(TEXT("BajadaVia"));});
	Marcha(24.2f,540,-1);
	Despues(33.4f,[Estado](){Estado(TEXT("Volver"));});
	Despues(34.f,[Preparar](){Preparar(FVector(-4345,205,0));});
	Despues(34.55f,[this,V,P](){
		if(auto* M=GetWorld()->SpawnActor<AMuestraVendible>()) V->Guardar(M);
		V->Agarrar(P);
	});
	Marcha(34.7f,1900,1);
	for(int J=1;J<=6;++J) Despues(34.7f+5.f*J,[Estado,J](){Estado(*FString::Printf(TEXT("Mision%d"),J));});
	// Recorrido continuado por las pendientes y mesetas hasta el fondo.
	Marcha(66.55f,6260,1);
	for(int J=1;J<=10;++J) Despues(66.55f+10.f*J,[Estado,J](){Estado(*FString::Printf(TEXT("Pozo%d"),J));});
	Despues(171.1f,[Estado](){Estado(TEXT("Fondo"));});
	if(FParse::Param(FCommandLine::Get(),TEXT("RegresoVagon")))
	{
		Marcha(171.4f,7600,-1);
		for(int J=1;J<=12;++J) Despues(171.4f+10.f*J,[Estado,J](){Estado(*FString::Printf(TEXT("Subida%d"),J));});
		Despues(298.5f,[this,V,Estado](){
			Estado(TEXT("LlegadaNave"));
			UE_LOG(LogTemp,Display,TEXT("VUELTA_VAGON rampa=%d carga=%d guiado=%d"),int(V->EnRampa()),V->Cantidad(),int(V->SobreVia()));
		});
		Despues(299.6f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
		return;
	}
	Despues(171.5f,[V](){V->Soltar();});
	const FVector Sitios[]={FVector(-205,262,0),FVector(2640,0,0),FVector(7285,-4350,-1200),FVector(10700,-3900,-2100),FVector(12320,-2200,-2700),FVector(13180,-60,-3000)};
	for(int J=0;J<6;++J)
	{
		const float T=171.8f+J*1.85f;
		Despues(T,[Ir,L=Sitios[J]](){Ir(L,0);});
		Despues(T+.42f,Cambiar);
		Despues(T+1.f,[this,J](){FotoViaje(FString::Printf(TEXT("Palanca%d"),J));});
		Despues(T+1.25f,Cambiar);
	}
	// Probar salida manual y nuevo enganche sobre el mismo tramo recto.
	Despues(183.f,[Preparar](){Preparar(FVector(1940,0,0));});
	Despues(183.6f,[P,V](){
		V->Agarrar(P);
		V->Guiar(P,1,0);
		UE_LOG(LogTemp,Display,TEXT("VIA_LIBRE libre=%d"),int(!V->SobreVia() && V->Empujando()));
	});
	Despues(184.35f,[P,V](){
		V->Guiar(P,0,1);
		UE_LOG(LogTemp,Display,TEXT("VIA_LIBRE reenganche=%d"),int(V->SobreVia() && V->Empujando()));
	});
	Despues(185.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
	return;
}
