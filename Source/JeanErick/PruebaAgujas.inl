if(FParse::Param(FCommandLine::Get(),TEXT("FotosFrentes")))
{
	Planeta->FijarPacifico(true);
	int32 N=0;
	for(int Nivel : {1740,3620,0,2}) for(int I : {3, Nivel>2 ? 19 : 5})
	{
		const bool Alto=Nivel>2;
		const int Paso=(I==3)==Alto ? 1 : -1;
		const int K=I+Paso;
		const double A=K*UE_DOUBLE_PI/12;
		const double R=Alto ? 4860 : 4580-110*Nivel;
		const double Z=Alto ? Nivel : -3980-1880*Nivel+300*FMath::Sin(3*A+Nivel);
		const FVector Pies(8450-R*FMath::Cos(A),-R*FMath::Sin(A),Z);
		const float Yaw=I*15+Paso*(Alto?97.5f:119.f);
		const float Inicio=.5f+N*1.8f;
		Despues(Inicio,[Ir,Pies,Yaw](){Ir(Pies,Yaw);});
		Despues(Inicio+1.3f,[this,N](){FotoViaje(FString::Printf(TEXT("Frente%d"),N));});
		++N;
	}
	Despues(16.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
	return;
}
if(FParse::Param(FCommandLine::Get(),TEXT("PruebaMango")) && Planeta->Carretilla.IsValid())
{
	Planeta->FijarPacifico(true);
	auto* V=Planeta->Carretilla.Get();
	auto Tecla=[this,PCV](float T,FKey K,float Duracion=.08f){
		for(bool Abajo:{true,false}) Despues(T+(Abajo?0.f:Duracion),[PCV,K,Abajo](){
			PCV->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),K,
				Abajo?IE_Pressed:IE_Released,Abajo?1.f:0.f,false,FPlatformTime::Cycles64()));
		});
	};
	auto Comprobar=[this,V,P](float T,const TCHAR* Id){
		Despues(T,[V,P,Id](){
			UE_LOG(LogTemp,Display,TEXT("MANGO_QA %s encima=%d asiento=%d empuja=%d guia=%d velocidad=%.1f"),Id,
				int(V->Encima(P)),int(V->Lleva(P)),int(V->Empujando()),int(V->SobreVia()),P->GetVelocity().Size2D());
		});
	};
	Despues(.4f,[Ir](){Ir(FVector(-4205,1737,123),-19);});
	Comprobar(.95f,TEXT("Sobre"));
	Tecla(1.f,EKeys::E);
	Comprobar(1.4f,TEXT("Sentado"));
	Despues(1.52f,[this](){FotoViaje(TEXT("MangoSentado"));});
	// Anden de prueba con un lateral sin suelo fisico y el opuesto transitable.
	if(FParse::Param(FCommandLine::Get(),TEXT("BordeQA")))
	{
		Despues(1.65f,[this,V,P](){
			if(!V->Lleva(P)) return;
			V->SetActorLocation(V->GetActorLocation()+FVector(0,0,1800),false,nullptr,ETeleportType::TeleportPhysics);
			auto Piso=[this,V](double Y,bool Solido){
				auto* B=NewObject<UStaticMeshComponent>(this);
				B->SetMobility(EComponentMobility::Movable);
				B->SetStaticMesh(MallaCubo.Get());
				B->SetCollisionProfileName(TEXT("BlockAllDynamic"));
				if(!Solido) B->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
				B->SetWorldLocationAndRotation(V->GetActorTransform().TransformPosition(FVector(0,Y,-55)),V->GetActorRotation());
				B->SetWorldScale3D(FVector(6,2,.2));
				B->RegisterComponent();
			};
			Piso(150,false);
			Piso(-150,true);
		});
		Despues(2.36f,[this,V,P](){
			const FVector Local=V->GetActorTransform().InverseTransformPosition(P->GetActorLocation());
			UE_LOG(LogTemp,Display,TEXT("BAJADA_QA seguro=%d lateral=%.1f vertical=%.1f"),!V->Lleva(P) && Local.Y<0 && Local.Z>0 && FMath::Abs(P->GetVelocity().Z)<1,Local.Y,Local.Z);
			FotoViaje(TEXT("MangoBorde"));
		});
		Despues(2.5f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
	}
	Tecla(1.9f,EKeys::E);
	Comprobar(2.25f,TEXT("Bajo"));
	Despues(2.6f,[Ir](){Ir(FVector(-4337,1783,0),-19.44f);});
	Tecla(3.2f,EKeys::E);
	Tecla(3.6f,EKeys::W,2.f);
	Tecla(4.f,EKeys::A,.7f);
	Comprobar(5.f,TEXT("Rail"));
	Despues(5.08f,[this](){FotoViaje(TEXT("MangoRail"));});
	Tecla(6.1f,EKeys::D,.12f);
	Comprobar(6.45f,TEXT("Toque"));
	Tecla(6.8f,EKeys::D,1.45f);
	Comprobar(8.f,TEXT("Libre"));
	Tecla(8.65f,EKeys::E);
	Comprobar(9.f,TEXT("Soltar"));
	Despues(9.3f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
	return;
}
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
	Marcha(1.6f,120,1);
	Despues(7.62f,[Estado](){Estado(TEXT("Recta"));});
	Marcha(7.8f,125,-1);
	Despues(13.96f,[Estado](){Estado(TEXT("Regreso"));});
	Despues(14.15f,Cambiar);
	Despues(14.6f,[Estado](){Estado(TEXT("Desvio"));});
	Marcha(14.8f,182,1);
	Despues(18.f,[Estado](){Estado(TEXT("Curva"));});
	Despues(24.f,[Estado](){Estado(TEXT("BajadaVia"));});
	Marcha(24.2f,182,-1);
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
	Despues(171.1f,[V,Estado](){
		Estado(TEXT("Fondo"));
		UE_LOG(LogTemp,Display,TEXT("VAGON_FINAL %s"),*V->AyudaMarcha());
	});
	if(FParse::Param(FCommandLine::Get(),TEXT("RegresoVagon")))
	{
		// La vía continúa al socavón. Soltar S en el apartadero de descarga.
		for(int J=0;J<7600;++J) Despues(171.4f+J/60.f,[this,V,P](){
			if(FVector::Dist2D(V->GetActorLocation(),Planeta->Apartadero())>106) V->Guiar(P,0,-1);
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
		UE_LOG(LogTemp,Display,TEXT("VIA_TOQUE protegido=%d"),int(V->SobreVia()));
	});
	for(int I=1;I<=34;++I) Despues(201.6f+I/60.f,[P,V](){V->Guiar(P,1,0);});
	Despues(202.2f,[V](){
		UE_LOG(LogTemp,Display,TEXT("VIA_LIBRE libre=%d"),int(!V->SobreVia() && V->Empujando()));
	});
	Despues(202.93f,[P,V](){
		V->Guiar(P,0,1);
		UE_LOG(LogTemp,Display,TEXT("VIA_LIBRE reenganche=%d"),int(V->SobreVia() && V->Empujando()));
	});
	Despues(203.3f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
	return;
}
