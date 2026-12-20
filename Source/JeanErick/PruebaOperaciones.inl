#if !UE_BUILD_SHIPPING
// Llamar desde cada anden, cruzar la puerta a pie y viajar al piso vecino.
if(FParse::Param(FCommandLine::Get(),TEXT("PruebaMuelles")) && !DirectorioVeta.IsEmpty())
{
	Planeta->FijarPacifico(true);
	if(FParse::Param(FCommandLine::Get(),TEXT("MuellesEN"))) FOpcionesJE::Get().bIngles=true;
	const double Z[]={0.,3620.,-4236.066,-6087.605,-7729.884};
	int Desde=0;
	float T=1.f;
	auto Fallos=MakeShared<int>(0);
	for(int I : {1,2,3,4,0})
	{
		const int J=I==0?1:I<=2?0:I-1;
		const FVector Anden=I==1?FVector(6150,1340,Z[I]):FVector(5640,1850,Z[I]);
		const FVector Meta(6150,1850,Z[I]);
		const FVector Dir=Planeta->GetActorTransform().TransformVectorNoScale((Meta-Anden).GetSafeNormal());
		Despues(T,[Ir,Anden,Dir](){Ir(Anden,Dir.Rotation().Yaw);});
		Despues(T+.55f,[this,P,I,Fallos](){
			FString A;
			const bool Ok=Planeta->UsarElevador(P,true,A) && A.Contains(IdiomaJE::Ingles()?TEXT("Call lift"):TEXT("Llamar")) && !Planeta->UsarElevador(P,true,A);
			if(!Ok) ++*Fallos;
			UE_LOG(LogTemp,Display,TEXT("MUELLE_QA llamada=%d ok=%d"),I,Ok);
		});
		Despues(T+1.f,[this,P,I,Fallos](){
			const FString Estado=Planeta->EstadoElevador(P);
			if(!Estado.StartsWith(IdiomaJE::Ingles()?TEXT("Lift"):TEXT("Ascensor"))) ++*Fallos;
			UE_LOG(LogTemp,Display,TEXT("MUELLE_QA espera=%s"),*Estado);
			FotoViaje(FString::Printf(TEXT("Llamada%d"),I));
		});
		T+=1.45f+FMath::Max(4.,FMath::Abs(Z[I]-Z[Desde])/452.5);
		for(int K=0;K<120;++K)
			Despues(T+K/60.f,[this,P,Dir,Meta](){
				if(FVector::Dist2D(Planeta->GetActorTransform().InverseTransformPosition(P->GetActorLocation()),Meta)>55)
					P->AddMovementInput(Dir,.68f);
			});
		Despues(T+2.35f,[this,P,I,Meta,Fallos](){
			FString A;
			const FVector Pie=Planeta->GetActorTransform().InverseTransformPosition(P->GetActorLocation())-FVector(0,0,P->GetSimpleCollisionHalfHeight());
			const bool Ok=FVector::Dist(Pie,Meta)<140 && Planeta->UsarElevador(P,true,A);
			if(!Ok) ++*Fallos;
			UE_LOG(LogTemp,Display,TEXT("MUELLE_QA entrada=%d pie=%s ok=%d"),I,*Pie.ToString(),Ok);
		});
		Despues(T+4.3f,[this,P,I,Fallos](){
			if(Planeta->EstadoElevador(P).IsEmpty()) ++*Fallos;
			FotoViaje(FString::Printf(TEXT("Cabina%d"),I));
		});
		T+=3.2f+FMath::Max(4.,FMath::Abs(Z[I]-Z[J])/452.5);
		const FVector Fin(6150,1850,Z[J]);
		Despues(T,[this,P,J,Fin,Fallos](){
			const FVector Pie=Planeta->GetActorTransform().InverseTransformPosition(P->GetActorLocation())-FVector(0,0,P->GetSimpleCollisionHalfHeight());
			FString A;
			const bool Ok=FVector::Dist(Pie,Fin)<140 && FMath::Abs(Pie.Z-Fin.Z)<12 && Planeta->EstadoElevador(P).IsEmpty() && Planeta->UsarElevador(P,false,A);
			if(!Ok) ++*Fallos;
			UE_LOG(LogTemp,Display,TEXT("MUELLE_QA llegada=%d pie=%s ok=%d"),J,*Pie.ToString(),Ok);
		});
		Desde=J;
		T+=.5f;
	}
	Despues(T,[this,Fallos](){
		UE_LOG(LogTemp,Display,TEXT("MUELLE_QA fallos=%d"),*Fallos);
		GEngine->Exec(GetWorld(),TEXT("quit"));
	});
	return;
}
#endif
// Con -ValidarVeta -PruebaOperaciones y un UserDir de pruebas.
if(FParse::Param(FCommandLine::Get(),TEXT("PruebaOperaciones")) && !DirectorioVeta.IsEmpty())
{
	Despues(.5f,[this,Ir](){
		for(bool Activo:{true,false,true})
		{
			Planeta->FijarPacifico(Activo);
			int Total=0, Suspendidos=0;
			for(TActorIterator<AMonstruoPrueba> It(GetWorld());It;++It)
			{
				++Total;
				if(It->IsHidden() && !It->IsActorTickEnabled() && !It->GetActorEnableCollision() && !It->EstaVivo()) ++Suspendidos;
			}
			UE_LOG(LogTemp,Display,TEXT("PAZ_QA modo=%d total=%d suspendidos=%d"),Activo,Total,Suspendidos);
		}
		Ir(FVector(6150,1850,0),-90);
	});
	auto Activar=[this,P](){
		FString A;
		const bool Uso=Planeta->UsarElevador(P,true,A);
		UE_LOG(LogTemp,Display,TEXT("ASCENSOR_QA uso=%d %s"),Uso,*A);
	};
	auto Altura=[this,P](int Esperado){
		const FVector L=Planeta->GetActorTransform().InverseTransformPosition(P->GetActorLocation());
		UE_LOG(LogTemp,Display,TEXT("VIAJE_QA piso=%d local=%s ok=%d"),Esperado,*L.ToString(),FMath::Abs(L.Z-Esperado-96)<16);
	};
	Despues(1.1f,Activar);
	Despues(5.f,[this](){FotoViaje(TEXT("Izado"));});
	Despues(9.6f,[Altura](){Altura(3620);});
	Despues(9.7f,[this](){FotoViaje(TEXT("PuenteControl"));});
	Despues(10.f,[this,P,PCV,Ir,Activar,Altura](){
		struct FControl
		{
			TArray<FVector> Puntos;
			int I=0;
			double Inicio=0;
			int Fallos=0;
			FTimerHandle Tick;
		};
		auto C=MakeShared<FControl>();
		C->Puntos={{6150,-1250,3620},{7100,-1250,3620},{8330,-1250,3620},{8330,-580,3620},
			{8330,-1250,3620},{9880,-1250,3620},{10550,-1250,3620},{8330,-1250,3620},{6150,-1250,3620},{6150,1850,3620}};
		C->Inicio=GetWorld()->GetTimeSeconds();
		GetWorldTimerManager().SetTimer(C->Tick,FTimerDelegate::CreateWeakLambda(this,[this,C,P,PCV,Ir,Activar,Altura](){
			const double Ahora=GetWorld()->GetTimeSeconds();
			const FTransform Tr=Planeta->GetActorTransform();
			const FVector L=Tr.InverseTransformPosition(P->GetActorLocation());
			const FVector D=C->Puntos[C->I]-L;
			if(D.Size2D()<49 || Ahora-C->Inicio>10)
			{
				const bool Bien=D.Size2D()<49 && FMath::Abs(D.Z+96)<45;
				if(!Bien){ ++C->Fallos; Ir(C->Puntos[C->I],0); }
				UE_LOG(LogTemp,Display,TEXT("PUENTE_QA tramo=%d local=%s ok=%d"),C->I,*L.ToString(),Bien);
				if(C->I==1) FotoViaje(TEXT("CentroControl"));
				if(C->I==3) { PCV->SetControlRotation(FRotator(-30,90,0)); FotoViaje(TEXT("Ventanal")); }
				++C->I;
				C->Inicio=Ahora;
				if(C->I==C->Puntos.Num())
				{
					GetWorldTimerManager().ClearTimer(C->Tick);
					FTimerHandle Bajar;
					GetWorldTimerManager().SetTimer(Bajar,FTimerDelegate::CreateWeakLambda(this,[Activar](){Activar();}),.55f,false);
					FTimerHandle Fin;
					GetWorldTimerManager().SetTimer(Fin,FTimerDelegate::CreateWeakLambda(this,[this,Altura](){
						Altura(0);
						GEngine->Exec(GetWorld(),TEXT("quit"));
					}),9.3f,false);
				}
				return;
			}
			const FVector Dir=Tr.TransformVectorNoScale(D.GetSafeNormal2D());
			PCV->SetControlRotation(FRotator(C->I==3?-29:-12,Dir.Rotation().Yaw,0));
			P->AddMovementInput(Dir,1.f);
		}),.015f,true);
	});
	return;
}
