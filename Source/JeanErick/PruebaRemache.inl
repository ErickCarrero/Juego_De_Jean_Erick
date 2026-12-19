// Tomas reproducibles desde el jugador. Solo se incluye en la validación de Veta con perfil de pruebas.
#if !UE_BUILD_SHIPPING
if(FParse::Param(FCommandLine::Get(),TEXT("FotosRemache")) && Planeta->Carretilla.IsValid())
{
	Planeta->FijarPacifico(true);
	auto* V=Planeta->Carretilla.Get();
	if(FParse::Param(FCommandLine::Get(),TEXT("RemacheArcher")))
	{
		Despues(.4f,[P](){
			auto* Kit=P->FindComponentByClass<UKitFilo>();
			if(!Kit || !Kit->ElegirArcher(true)) UE_LOG(LogTemp,Error,TEXT("REMACHE selección de Archer"));
		});
	}
	const bool Medir=FParse::Param(FCommandLine::Get(),TEXT("MedirRemache"));
	int32 Indice=0;
	auto Toma=[this,P,PCV,Medir,&Indice](FVector Pos,float Yaw,float Angulo=-18.f){
		const float T=1.1f+1.55f*Indice;
		Despues(T,[this,P,PCV,Pos,Yaw,Angulo,Indice](){
			const FTransform Marco=Planeta->GetActorTransform();
			const bool Ok=P->TeleportTo(Marco.TransformPosition(Pos+FVector(0,0,106)),FRotator(0,Yaw,0));
			PCV->SetControlRotation(FRotator(Angulo,Yaw,0));
			UE_LOG(LogTemp,Display,TEXT("REMACHE_VISTA i=%d acceso=%d pos=%s"),Indice,Ok,*Marco.InverseTransformPosition(P->GetActorLocation()).ToString());
		});
		Despues(T+1.28f,[this,Medir,Indice](){if(!Medir) FotoViaje(FString::Printf(TEXT("Remache%d"),Indice));});
		++Indice;
	};
	Toma(FVector(-4440,1660,6),-22);
	Toma(FVector(-4100,1950,6),-72);
	Toma(FVector(-4010,1490,6),95,-13);
	Toma(FVector(-4337,1783,3),-19.44f,-26);
	Toma(FVector(-5810,2130,5),164,-9);
	Toma(FVector(-6000,2352,5),177,-10);
	Toma(FVector(-5080,1880,6),74,-9);
	Toma(FVector(-4060,2220,5),70,-7);
	Toma(FVector(-3290,2050,6),26,-10);
	Toma(FVector(5020,-74,5),8,-9);
	Toma(FVector(7390,-62,5),5,-10);
	Toma(FVector(9690,-74,5),8,-8);
	Toma(FVector(13850,334,-2997),5,-11);
	Toma(FVector(7110,-5850,-1197),85,-10);
	Toma(FVector(-4205,1737,123),-19,-16);
	const float T=1.1f+1.55f*Indice;
	Despues(T,[V,P,PCV](){
		const bool Ok=V->Montar(Cast<ACharacter>(P));
		PCV->SetControlRotation(FRotator(-6,125,0));
		UE_LOG(LogTemp,Display,TEXT("REMACHE_ASIENTO ok=%d"),Ok);
	});
	Despues(T+1.3f,[this,Medir](){if(!Medir) FotoViaje(TEXT("Remache15"));});
	Despues(T+1.6f,[V,PCV](){
		V->Bajar(true);
		PCV->SetControlRotation(FRotator(-15,-71,0));
	});
	Despues(T+2.f,[this,V,P](){
		for(int I=0;I<6;++I)
		{
			auto* Obj=GetWorld()->SpawnActor<AMuestraVendible>();
			if(!Obj) continue;
			Obj->Configurar(I%2 ? TEXT("Cristal raro"):TEXT("Hongo brillante"),55,nullptr,nullptr,FVector(.33));
			V->Guardar(Obj);
		}
		P->TeleportTo(Planeta->GetActorTransform().TransformPosition(FVector(-4100,1950,112)),FRotator(0,-71,0));
		UE_LOG(LogTemp,Display,TEXT("REMACHE_CARGA n=%d"),V->Cantidad());
	});
	Despues(T+3.3f,[this,Medir](){if(!Medir) FotoViaje(TEXT("Remache16"));});
	Despues(T+3.6f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
	return;
}
#endif
