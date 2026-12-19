if(FParse::Param(FCommandLine::Get(),TEXT("PruebaRamales")) && Planeta->Carretilla.IsValid())
{
	Planeta->FijarPacifico(true);
	auto* V=Planeta->Carretilla.Get();
	for(int J=0;J<2;++J)
	{
		const float T=J*166.f;
		Despues(T+.5f,[this,Ir,V,J](){
			Planeta->RecibirVias(J?((1u<<0)|(1u<<3)|(1u<<11)|(1u<<14)):((1u<<0)|(1u<<1)|(1u<<8)|(1u<<9)));
			V->Aparcar(Planeta->GetActorTransform().TransformPosition(FVector(2760,0,0)),Planeta->GiroLlegada());
			Ir(FVector(2620,0,0),0);
		});
		Despues(T+1.f,[V,P](){V->Agarrar(P);});
		for(int I=0;I<9750;++I) Despues(T+1.4f+I/60.f,[V,P](){V->Guiar(P,0,1);});
		for(int I=1;I<=32;++I) Despues(T+1.5f+I*5,[this,V,J,I](){
			const FVector L=Planeta->GetActorTransform().InverseTransformPosition(V->GetActorLocation());
			UE_LOG(LogTemp,Display,TEXT("RAMAL_QA ruta=%d paso=%d guiado=%d empuja=%d local=%s"),J,I,int(V->SobreVia()),int(V->Empujando()),*L.ToString());
		});
	}
	Despues(332.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
	return;
}
if(FParse::Param(FCommandLine::Get(),TEXT("PruebaAndenes")) && Planeta->Carretilla.IsValid())
{
	Planeta->FijarPacifico(true);
	auto* V=Planeta->Carretilla.Get();
	auto Pulsa=[this,P](){
		FString Mensaje;
		const bool Ok=Planeta->UsarElevador(P,true,Mensaje);
		UE_LOG(LogTemp,Display,TEXT("ANDEN_QA uso=%d %s"),int(Ok),*Mensaje);
	};
	auto Medir=[this,P](int Piso){
		const FVector L=Planeta->GetActorTransform().InverseTransformPosition(P->GetActorLocation());
		UE_LOG(LogTemp,Display,TEXT("ANDEN_QA esperado=%d local=%s ok=%d"),Piso,*L.ToString(),int(FMath::Abs(L.Z-Piso-96)<16));
	};
	Despues(.4f,[Ir](){Ir(FVector(-4337,1783,0),-19.44f);});
	Despues(1.f,[V,P](){V->Agarrar(P);});
	Despues(1.4f,[this](){FotoViaje(TEXT("Apartadero"));});
	for(int I=0;I<1700;++I) Despues(1.6f+I/60.f,[V,P](){V->Guiar(P,0,1);});
	for(int I=1;I<=7;++I) Despues(1.7f+I*4,[this,V,I](){
		const FVector L=Planeta->GetActorTransform().InverseTransformPosition(V->GetActorLocation());
		UE_LOG(LogTemp,Display,TEXT("DERECHA_QA paso=%d guiado=%d empuja=%d local=%s"),I,int(V->SobreVia()),int(V->Empujando()),*L.ToString());
	});
	Despues(30.f,[Ir,V](){V->Soltar();Ir(FVector(5540,1850,-4236),0);});
	Despues(31.f,Pulsa);
	Despues(41.f,[this,Medir](){Medir(-4236);FotoViaje(TEXT("Anden"));});
	Despues(42.f,[Ir](){Ir(FVector(6150,1990,-4236),0);});
	Despues(43.f,Pulsa);
	Despues(48.f,[Medir](){Medir(-6088);});
	Despues(49.f,Pulsa);
	Despues(54.f,[Medir](){Medir(-7730);});
	Despues(55.f,[Ir](){Ir(FVector(6150,1850,-7730),180);});
	Despues(56.f,Pulsa);
	Despues(61.f,[Medir](){Medir(-6088);});
	Despues(62.f,Pulsa);
	Despues(67.f,[Medir](){Medir(-4236);});
	Despues(68.f,Pulsa);
	Despues(78.f,[Medir](){Medir(0);});
	Despues(79.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
	return;
}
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
	Despues(34.f,[this,Ir,V](){
		V->Aparcar(Planeta->Apartadero(),Planeta->GiroLlegada()+FRotator(0,-19.44,0));
		Ir(FVector(-4337,1783,0),-19.44f);
	});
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
		// La vía continúa al socavón. Soltar S en el apartadero de descarga.
		for(int J=0;J<7600;++J) Despues(171.4f+J/60.f,[this,V,P](){
			if(FVector::Dist2D(V->GetActorLocation(),Planeta->Apartadero())>65) V->Guiar(P,0,-1);
		});
		for(int J=1;J<=12;++J) Despues(171.4f+10.f*J,[Estado,J](){Estado(*FString::Printf(TEXT("Subida%d"),J));});
		Despues(298.5f,[this,V,Estado](){
			Estado(TEXT("LlegadaNave"));
			UE_LOG(LogTemp,Display,TEXT("VUELTA_VAGON rampa=%d carga=%d guiado=%d"),int(V->EnRampa()),V->Cantidad(),int(V->SobreVia()));
		});
		Despues(299.6f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
		return;
	}
	Despues(171.5f,[V](){V->Soltar();});
	const FVector Sitios[]={
		{2640,0,0},{5300,-3140,-600},{7285,-4350,-1200},{9620,-4300,-1800},{10700,-3900,-2100},
		{12320,-2200,-2700},{13180,-60,-3000},{10100,-3990,1740},{9425,-3240,1690},{5790,-3540,3620},
		{5150,-2550,-3724},{5995,-2345,-3630},{9970,-3680,-5702},{5350,-2435,-7943},{9620,-2820,-5702}};
	for(int J=0;J<UE_ARRAY_COUNT(Sitios);++J)
	{
		const float T=171.8f+J*1.85f;
		Despues(T,[Ir,L=Sitios[J]](){Ir(L,0);});
		Despues(T+.42f,[this,J,Cambiar](){
			const uint32 Antes=Planeta->EstadoVias();
			Cambiar();
			UE_LOG(LogTemp,Display,TEXT("MANDO_QA id=%d ok=%d"),J,int((Antes^Planeta->EstadoVias())==(1u<<J)));
		});
		Despues(T+1.f,[this,J](){FotoViaje(FString::Printf(TEXT("Palanca%d"),J));});
		Despues(T+1.25f,Cambiar);
	}
	// Probar salida manual y nuevo enganche sobre el mismo tramo recto.
	Despues(201.f,[Preparar](){Preparar(FVector(1940,0,0));});
	Despues(201.6f,[P,V](){
		V->Agarrar(P);
		V->Guiar(P,1,0);
		UE_LOG(LogTemp,Display,TEXT("VIA_LIBRE libre=%d"),int(!V->SobreVia() && V->Empujando()));
	});
	Despues(202.35f,[P,V](){
		V->Guiar(P,0,1);
		UE_LOG(LogTemp,Display,TEXT("VIA_LIBRE reenganche=%d"),int(V->SobreVia() && V->Empujando()));
	});
	Despues(203.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
	return;
}
