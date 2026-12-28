// Comedor y salida al muelle. Parte de NaveTiendaBlockout.cpp.
FTransform ANaveTiendaBlockout::LlegadaDesdeNave() const
{
	const FTransform T=GetActorTransform();
	if(!Restaurante.IsValid())
		return FTransform(FRotator(-6.f,GetActorRotation().Yaw+154.f,0.f),T.TransformPosition(FVector(Largo*.5f-595.f,-Ancho*.5f+475.f,100.f)));
	return FTransform(FRotator(-4.f,GetActorRotation().Yaw+60.f,0.f),T.TransformPosition(ARestauranteJE::PieDeRampa+FVector(130.f,170.f,100.f)));
}

void ANaveTiendaBlockout::MontarComedor()
{
	auto Malla=[](const TCHAR* N){ return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Restaurante/Mallas/SM_L_%s.SM_L_%s"),N,N)); };
	auto Lote=[this](UStaticMesh* M)
	{
		auto* C=NewObject<UInstancedStaticMeshComponent>(this);
		C->SetupAttachment(GetRootComponent());
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(M);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		return C;
	};
	UStaticMesh *Mesa=Malla(TEXT("Reservado")),*Banco=Malla(TEXT("Taburete"));
	if(!Mesa || !Banco) return;
	auto *Mesas=Lote(Mesa),*Bancos=Lote(Banco);
	// Los reservados dejan libre el pasillo central, la cola de clientes y la puerta de entrenamiento.
	for(const FVector& P : {FVector(-1720,-840,3),FVector(-1420,-840,3),FVector(-1120,-840,3),FVector(-1320,860,3),FVector(-1020,860,3)})
	{
		Mesas->AddInstance(FTransform(P));
		Forja::Limite(this,P+FVector(0,0,55),FVector(150,240,110));
		Forja::Luz(this,P+FVector(0,0,245),FLinearColor(1,.6f,.3f),17,360);
	}
	// Taburetes a los lados de la caja. La cola llega por el centro.
	for(float Y : {-205.f,205.f})
	{
		const FVector P(2035,Y,3);
		Bancos->AddInstance(FTransform(P));
		Forja::Limite(this,P+FVector(0,0,40),FVector(42,42,80));
	}
	// Las ventanas de atrás ya no traen la luz del decorado: el salón la recibe de lámparas cálidas.
	for(float X : {-1500.f,-350.f,800.f,1750.f}) Forja::Luz(this,FVector(X,0,430),FLinearColor(1,.72f,.46f),110,1350);
	Forja::Luz(this,FVector(585,-2420,350),FLinearColor(1,.66f,.36f),55,620);
	Mesas->RegisterComponent(); Bancos->RegisterComponent();
	if(ARestauranteJE::NivelLocal()>0) { ARestauranteJE::Limpiar(Mesas); ARestauranteJE::Limpiar(Bancos); }
}

#if !UE_BUILD_SHIPPING
// -MejorasQA -UserDir=<perfil de prueba>: compra los dos aspectos y guarda. Al repetir con el mismo perfil
// comprueba que siguen comprados. Busca MEJORAS_QA en el log.
bool ANaveTiendaBlockout::PrepararMejorasQA(APlayerController* PC)
{
	const FString Cmd=FCommandLine::Get();
	if(!FParse::Param(*Cmd,TEXT("MejorasQA")) || !Cmd.Contains(TEXT("-UserDir="))) return false;
	TWeakObjectPtr<APlayerController> Mando(PC);
	auto Foto=[](const TCHAR* N){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/N,true,false); };
	auto Mirar=[this,Mando](const FVector& Ojo,const FVector& Mira)
	{
		if(!Mando.IsValid()) return;
		const FVector P=PuntoLocal(Ojo);
		auto* C=GetWorld()->SpawnActor<ACameraActor>(P,(PuntoLocal(Mira)-P).Rotation());
		if(C) { C->GetCameraComponent()->SetFieldOfView(85); Mando->SetViewTarget(C); }
	};
	Despues(3.f,[this,Mando,Mirar]()
	{
		if(Mando.IsValid()) JugadorTerminal=Mando;
		const bool Guardadas=Compradas.Contains(TEXT("restaurante")) && Compradas.Contains(TEXT("nave"));
		if(Guardadas)
		{
			UE_LOG(LogTemp,Display,TEXT("MEJORAS_QA cargadas ok=%d saldo=%d"),ARestauranteJE::NivelLocal()==1 && ARestauranteJE::NivelNave()==1 && Creditos==100,Creditos);
			return;
		}
		FString M;
		Creditos=599;
		const bool Rechazo=!ComprarMejora(TEXT("restaurante"),M) && Creditos==599 && ARestauranteJE::NivelLocal()==0;
		UE_LOG(LogTemp,Display,TEXT("MEJORAS_QA rechazo ok=%d %s"),Rechazo,*M);
		Mirar(FVector(-6300,2300,700),FVector(-2600,-700,200));
	});
	Despues(5.f,[Foto](){ Foto(TEXT("Antes.png")); });
	Despues(6.f,[this]()
	{
		if(Compradas.Contains(TEXT("nave"))) return;
		FString A,B,C;
		Creditos=1600;
		const bool Uno=ComprarMejora(TEXT("restaurante"),A), Dos=ComprarMejora(TEXT("nave"),B), Otra=ComprarMejora(TEXT("nave"),C);
		UE_LOG(LogTemp,Display,TEXT("MEJORAS_QA compra ok=%d saldo=%d local=%d nave=%d"),Uno && Dos && !Otra && Creditos==100,Creditos,ARestauranteJE::NivelLocal(),ARestauranteJE::NivelNave());
	});
	Despues(7.5f,[Mirar](){ Mirar(FVector(-6300,2300,700),FVector(-2600,-700,200)); });
	Despues(9.f,[Foto](){ Foto(TEXT("Despues.png")); });
	Despues(9.5f,[Mirar](){ Mirar(FVector(-2150,300,260),FVector(1800,-200,160)); });
	Despues(11.f,[Foto](){ Foto(TEXT("Comedor.png")); });
	Despues(11.5f,[this,Mando]()
	{
		if(!Mando.IsValid() || !Mando->GetPawn()) return;
		Mando->SetViewTarget(Mando->GetPawn());
		Mando->GetPawn()->TeleportTo(Base->PosicionTerminal()+Base->GetActorTransform().TransformVectorNoScale(FVector(-150,0,100)),Base->GetActorRotation());
		AbrirTerminal(Mando.Get());
	});
	Despues(14.f,[Foto](){ Foto(TEXT("Terminal.png")); });
	Despues(15.f,[this](){ UE_LOG(LogTemp,Display,TEXT("MEJORAS_QA_FIN")); GEngine->Exec(GetWorld(),TEXT("quit")); });
	return true;
}

// -FotosNave -RestauranteQA -UserDir=<perfil de prueba>: camina de la caja a la nave, sube, baja, vende por la
// ventanilla y se cae por el borde. Busca RESTAURANTE_QA en el log.
bool ANaveTiendaBlockout::PrepararRestauranteQA(APlayerController* PC)
{
	const FString Cmd=FCommandLine::Get();
	if(!FParse::Param(*Cmd,TEXT("RestauranteQA")) || !Cmd.Contains(TEXT("-UserDir=")) || !Restaurante.IsValid()) return false;
	struct FEstado { int Paso=0; float Reloj=0; int Punto=0; int Fallos=0; int Saldo=0; };
	auto E=MakeShared<FEstado>();
	TWeakObjectPtr<APlayerController> Mando(PC);
	auto Anotar=[E](const TCHAR* Que,bool Ok){ E->Fallos+=!Ok; UE_LOG(LogTemp,Display,TEXT("RESTAURANTE_QA %s ok=%d t=%.1f"),Que,Ok,E->Reloj); ++E->Paso; E->Reloj=0; };
	FTimerHandle Id;
	GetWorldTimerManager().SetTimer(Id,FTimerDelegate::CreateWeakLambda(this,[this,E,Mando,Anotar]()
	{
		auto* PC2=Mando.Get();
		auto* C=PC2?Cast<ACharacter>(PC2->GetPawn()):nullptr;
		if(!C || !Base.IsValid()) return;
		E->Reloj+=.02f;
		const FVector L=GetActorTransform().InverseTransformPosition(C->GetActorLocation());
		auto Andar=[&](const TArray<FVector>& Ruta)
		{
			if(E->Punto>=Ruta.Num()) return true;
			const FVector D=Ruta[E->Punto]-L;
			if(D.Size2D()<70) ++E->Punto; else C->AddMovementInput(GetActorTransform().TransformVectorNoScale(D.GetSafeNormal2D()));
			return false;
		};
		switch(E->Paso)
		{
		case 0: // con la tienda cerrada, la puerta debe abrirse sola
			if(E->Reloj<1.f) break;
			// La prueba camina a 50 pasos por segundo: con más cuadros que eso, el personaje frena entre paso y paso.
			GEngine->SetMaxFPS(45);
			C->TeleportTo(PuntoLocal(FVector(-1200,0,110)),GetActorRotation()); E->Punto=0; Anotar(TEXT("inicio"),!bTiendaAbierta); break;
		case 1:
			if(Andar({FVector(-2300,0,0),FVector(-2900,0,0),FVector(-3050,-1500,0),ARestauranteJE::PieDeRampa+FVector(60,60,0)})) Anotar(TEXT("caminar_a_la_nave"),CercaDe(C,PosicionPuertaNave()));
			else if(E->Reloj>14) { UE_LOG(LogTemp,Display,TEXT("RESTAURANTE_QA atasco %s"),*L.ToString()); Anotar(TEXT("caminar_a_la_nave"),false); }
			break;
		case 2: Interactuar(PC2,C); Anotar(TEXT("subir"),FVector::Dist(C->GetActorLocation(),Base->GetActorLocation())<2000); break;
		case 3: if(E->Reloj<1) break; C->TeleportTo(Base->PosicionEscotilla()+FVector(100,0,60),C->GetActorRotation()); Interactuar(PC2,C);
			Anotar(TEXT("bajar"),FVector::Dist2D(C->GetActorLocation(),PosicionPuertaNave())<330); break;
		case 4: if(E->Reloj<1) break; Anotar(TEXT("de_pie_en_el_muelle"),L.Z>60 && L.Z<140 && C->GetCharacterMovement()->IsMovingOnGround()); E->Punto=0; break;
		case 5:
			if(Andar({FVector(-3050,-400,0),FVector(-2900,0,0),FVector(-1900,0,0),FVector(400,-650,0),FVector(585,-1300,0),FVector(585,-2480,0)}))
			{
				if(!bTiendaAbierta) AbrirCerrarTienda();
				Anotar(TEXT("caminar_a_la_ventanilla"),Restaurante->EnVentanilla(GetActorTransform().InverseTransformPosition(C->GetActorLocation())));
			}
			else if(E->Reloj>22) { UE_LOG(LogTemp,Display,TEXT("RESTAURANTE_QA atasco %s"),*L.ToString()); Anotar(TEXT("caminar_a_la_ventanilla"),false); }
			break;
		case 6: // el auto llega y pide solo
			PC2->SetControlRotation(FRotator(-6,GetActorRotation().Yaw-90,0));
			if(Restaurante->EsperaPedido() && FilaSolo.X>0) { Anotar(TEXT("auto_en_la_ventanilla"),true); }
			else if(E->Reloj>45) Anotar(TEXT("auto_en_la_ventanilla"),false);
			break;
		case 7:
			if(E->Reloj<.6f) break;
			if(E->Punto!=-1)
			{
				E->Punto=-1;
				TArray<FString> FilasHud;
				if(!EnRestaurante(C) || (FilaSolo.X>=15 && CartaSolo.ParseIntoArrayLines(FilasHud,true)<4))
				{
					UE_LOG(LogTemp,Error,TEXT("RESTAURANTE_QA pedido incompleto"));
					++E->Fallos;
				}
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Ventanilla.png"),true,false);
				break;
			}
			if(E->Reloj<1.f) break;
			E->Saldo=Creditos; FaseSolo=3; AtenderPedido(C,true,false);
			Anotar(TEXT("entrega"),Creditos>E->Saldo && !FaseSolo && !Restaurante->EsperaPedido()); break;
		case 8: if(E->Reloj<9) break; Anotar(TEXT("clientes"),Clientes.Num()+Comensales.Num()>0); C->TeleportTo(PuntoLocal(FVector(-7600,0,-900)),GetActorRotation()); break;
		case 9: if(E->Reloj<1) break; Anotar(TEXT("rescate"),FMath::Abs(L.X+2900)<200 && L.Z>0); break;
		case 10: UE_LOG(LogTemp,Display,TEXT("RESTAURANTE_QA_FIN fallos=%d"),E->Fallos); ++E->Paso; GEngine->Exec(GetWorld(),TEXT("quit")); break;
		}
	}),.02f,true);
	return true;
}
#endif
