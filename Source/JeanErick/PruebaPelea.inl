// Peleas medidas con un jugador simulado que se equivoca: tarda en reaccionar, apunta con error y esquiva a veces.
// -SinMenu -PruebaPelea [-PeleaArcher] [-PeleaNivel=N] [-PeleaSemilla=N] [-PeleaTorpe] [-PeleaParte=1|2|3 (3 = solo Iria, en la caverna abierta; con -PeleaNido, en su nido)] [-PeleaFotos] [-PeleaBlink] [-PeleaBasica] [-PeleaDefensa=N] -UseFixedTimeStep -FPS=60 -UserDir=<perfil>
// Contra Iria, Filo usa también la guardia y el Paso fantasma para bajarla; con -PeleaBasica solo corta y esquiva, como antes.
// -PeleaParte=4 mide la fluidez: 14 enemigos a la vez contra un jugador que no muere, 75 s. Sin -UseFixedTimeStep. Mirar MULTITUD_FPS.
// Mirar PELEA (una linea por pelea) y PELEA_RESUMEN en el log.
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaPelea")) && FParse::Value(FCommandLine::Get(),TEXT("UserDir="),DirectorioVeta)
		&& !DirectorioVeta.IsEmpty() && Planeta.IsValid() && Base.IsValid())
	{
		struct FPelea
		{
			struct FCaso { const TCHAR* Nombre; TArray<int32> Clases; float Limite; bool Ataca; int32 Veces; };
			struct FCuenta { int32 N=0,Ganadas=0,Muertes=0,Golpes=0,Tiros=0; float Tiempo=0,Dano=0; };
			TArray<FCaso> Casos;
			TArray<FCuenta> Cuentas;
			int32 Caso=0, Vez=-1, Nivel=1, Paso=0;
			bool Activa=false;
			float Inicio=0, Espera=0, VidaAntes=0, CambioLado=0, Lado=1, Dano=0, EsquivaEn=-1, ErrorHasta=0;
			bool bParar=false;
			float Huye=-1;
			FRotator Error=FRotator::ZeroRotator;
			FVector LugarJefa=FVector::ZeroVector;
			int32 Golpes0=0, Tiros=0;
			TSet<FKey> Pulsadas;
			TSet<AEnemigoJE*> Volando;
			TMap<AEnemigoJE*,bool> Avisados;
			TArray<TWeakObjectPtr<AEnemigoJE>> Rivales;
			FRandomStream Azar;
			FTimerHandle Timer;
		};
		auto R=MakeShared<FPelea>();
		// 0 Acechador, 1 Fundidor, 2 Polilla, 3 Huso, 4 Viuda, 9 Centinela
		R->Casos={{TEXT("Acechador"),{0},25,true,4},{TEXT("Fundidor"),{1},25,true,3},{TEXT("Polilla"),{2},25,true,4},{TEXT("Huso"),{3},25,true,3},
			{TEXT("Grupo"),{0,1,2},40,true,5},{TEXT("Centinela"),{9},70,true,2},
			{TEXT("PunteriaPolilla"),{2},22,false,1},{TEXT("PunteriaFundidor"),{1},22,false,1},{TEXT("Iria"),{10},240,true,2},
			{TEXT("Multitud"),{9,0,0,0,0,1,1,1,2,2,2,2,3,3},75,true,1}};
		R->Cuentas.SetNum(R->Casos.Num());
		int32 Semilla=7;
		FParse::Value(FCommandLine::Get(),TEXT("PeleaSemilla="),Semilla);
		FParse::Value(FCommandLine::Get(),TEXT("PeleaNivel="),R->Nivel);
		R->Azar.Initialize(Semilla);
		// Jugador que empieza: reacciona tarde, apunta peor y deja huecos entre ataques.
		const bool Torpe=FParse::Param(FCommandLine::Get(),TEXT("PeleaTorpe"));
		const bool Basica=FParse::Param(FCommandLine::Get(),TEXT("PeleaBasica"));
		int32 Parte=0;
		FParse::Value(FCommandLine::Get(),TEXT("PeleaParte="),Parte);
		const bool Multitud=Parte==4;
		for(int32 I=0;I<R->Casos.Num();++I) if(I==9 ? !Multitud : Multitud || (I==8)!=(Parte==3) || (Parte<3 && Parte>0 && (I<4)!=(Parte==1))) R->Casos[I].Veces=0;
		// -PeleaTiro repite los dos ejercicios laterales sin las peleas previas.
		if(FParse::Param(FCommandLine::Get(),TEXT("PeleaTiro")) && !Multitud && Parte!=3)
			for(auto& Caso:R->Casos) Caso.Veces=FString(Caso.Nombre).StartsWith(TEXT("Punteria"))?3:0;
		Base->FijarMundoActual(ANaveBase::MundoMinas);
		Planeta->MostrarNave(true);
		const bool Arquero=FParse::Param(FCommandLine::Get(),TEXT("PeleaArcher"));
		Despues(1.5f,[this,Arquero,Torpe,Basica,Multitud,R](){
			auto* Primero=GetWorld()->GetFirstPlayerController()->GetPawn()->FindComponentByClass<UKitFilo>();
			Primero->ElegirArcher(Arquero);
			Planeta->bSinNuevos=true;
			R->Espera=GetWorld()->GetTimeSeconds()+1.f;
			GetWorldTimerManager().SetTimer(R->Timer,FTimerDelegate::CreateWeakLambda(this,[this,Arquero,Torpe,Basica,Multitud,R](){
				auto* PCN=GetWorld()->GetFirstPlayerController();
				APawn* P=PCN ? PCN->GetPawn() : nullptr;
				auto* K=P ? P->FindComponentByClass<UKitFilo>() : nullptr;
				if(!K || !Planeta.IsValid()) return;
				const float T=GetWorld()->GetTimeSeconds();
				auto Boton=[&](FKey B,bool On){
					if(R->Pulsadas.Contains(B)==On) return;
					if(On) R->Pulsadas.Add(B); else R->Pulsadas.Remove(B);
					PCN->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
						B,On?IE_Pressed:IE_Released,On?1.f:0.f,false,FPlatformTime::Cycles64()));
				};
				auto Soltar=[&](){ for(auto B:R->Pulsadas.Array()) Boton(B,false); };
				if(!R->Activa)
				{
					if(T<R->Espera || K->EstaMuerto()) return;
					++R->Vez;
					while(R->Casos.IsValidIndex(R->Caso) && R->Vez>=R->Casos[R->Caso].Veces) { R->Vez=0; ++R->Caso; }
					if(!R->Casos.IsValidIndex(R->Caso))
					{
						for(int32 I=0;I<R->Casos.Num();++I)
						{
							const auto& C=R->Cuentas[I];
							const float N=FMath::Max(1,C.N);
							UE_LOG(LogTemp,Display,TEXT("PELEA_RESUMEN archer=%d nivel=%d %s n=%d ganadas=%d muertes=%d tiempo=%.1f golpes=%.1f dano=%.0f tiros=%d acierto=%.0f%%"),
								K->EsArcher(),R->Nivel,R->Casos[I].Nombre,C.N,C.Ganadas,C.Muertes,C.Tiempo/N,C.Golpes/N,C.Dano/N,C.Tiros,C.Tiros?100.f*C.Golpes/C.Tiros:0.f);
						}
						// Limpiar el reloj borra esta función y lo que capturó: guardar el mundo antes.
						UWorld* Mundo=GetWorld();
						GetWorldTimerManager().ClearTimer(R->Timer);
						GEngine->Exec(Mundo,TEXT("quit"));
						return;
					}
					for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It) It->Destroy();
					P->TeleportTo(Planeta->GetActorTransform().TransformPosition(R->Casos[R->Caso].Clases[0]==10 || Multitud ? (FParse::Param(FCommandLine::Get(),TEXT("PeleaNido")) ? Planeta->ArenaQA()+FVector(180,0,105) : FVector(10500,0,-14765)) : FVector(2690,-240,105)),Planeta->GetActorRotation());
					// Siempre con lo puesto al empezar: sin niveles ni objetos de la pelea anterior.
					if(K->DatosPartida()) K->DatosPartida()->EmpezarPartida();
					K->DatosProgresion()->FijarBase(UAtributosJE::GetVidaAttribute(),100.f);
					float DefensaQA=0;
					if(FParse::Value(FCommandLine::Get(),TEXT("PeleaDefensa="),DefensaQA)) K->DatosProgresion()->FijarBase(UAtributosJE::GetDefensaAttribute(),DefensaQA);
					R->Rivales.Reset();
					for(int32 Id:R->Casos[R->Caso].Clases)
					{
						// Un sitio a la vista, entre 6 y 11 m, con suelo hasta alli.
						FVector Meta=FVector::ZeroVector;
						bool Hay=false;
						for(int32 I=0;I<90 && !Hay;++I)
						{
							Meta=P->GetActorLocation()+FRotator(0,R->Azar.FRandRange(-180,180),0).Vector()*R->Azar.FRandRange(I<60?600:350,1100);
							Hay=Planeta->PasoNidoQA(P,Meta);
							for(auto& O:R->Rivales) if(O.IsValid() && FVector::Dist2D(O->GetActorLocation(),Meta)<230) Hay=false;
						}
						if(Id==10 && !Hay) { Meta=Planeta->GetActorTransform().TransformPosition(FVector(11200,0,-14810)); Hay=true; }
						for(int32 I=0;Multitud && I<48 && !Hay;++I)
						{
							// En la caverna abierta no vale la búsqueda del nido: anillos de 5 a 12 m sobre suelo firme.
							const FVector Alto=P->GetActorLocation()+FRotator(0,I*45.f+I/8*22.f,0).Vector()*(500.f+I/8*140.f)+FVector(0,0,250);
							FHitResult Piso;
							if(!GetWorld()->LineTraceSingleByChannel(Piso,Alto,Alto-FVector(0,0,700),ECC_Visibility,FCollisionQueryParams(NAME_None,false,P)) || Piso.ImpactNormal.Z<.8f) continue;
							Meta=Piso.ImpactPoint+FVector(0,0,62);
							Hay=true;
							for(auto& O:R->Rivales) if(O.IsValid() && FVector::Dist2D(O->GetActorLocation(),Meta)<200) Hay=false;
						}
						if(!Hay) { UE_LOG(LogTemp,Warning,TEXT("PELEA sin sitio")); continue; }
						const FTransform Sitio((P->GetActorLocation()-Meta).GetSafeNormal2D().Rotation(),Meta-FVector(0,0,60),FVector(Id==10?1.85f:Id==9?1.45f:1.f));
						UClass* Clase=Id==1?AFundidorVeta::StaticClass():Id==2?APolillaVeta::StaticClass():Id==3||Id==4?AAracnidoVeta::StaticClass():AMonstruoPrueba::StaticClass();
						auto* E=GetWorld()->SpawnActorDeferred<AEnemigoJE>(Clase,Sitio,Planeta.Get(),nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
						if(Id==9) CastChecked<AMonstruoPrueba>(E)->RangoVeta=ETipoEnemigoJE::MiniJefe;
						if(Id==10) CastChecked<AMonstruoPrueba>(E)->RangoVeta=ETipoEnemigoJE::Jefe;
						if(Id==3 || Id==4) CastChecked<AAracnidoVeta>(E)->Casta=Id==3?AAracnidoVeta::ECasta::Huso:AAracnidoVeta::ECasta::Viuda;
						E->FinishSpawning(Sitio);
						E->EscalarNivel(R->Nivel);
						R->Rivales.Add(E);
					}
					R->Activa=true; R->Inicio=T; R->VidaAntes=K->VidaActual(); R->Dano=0; R->Golpes0=K->GolpesRecibidos; R->Tiros=0;
					R->EsquivaEn=R->Huye=-1; R->Volando.Reset(); R->Avisados.Reset();
					return;
				}
				++R->Paso;
				if(Multitud && R->Paso==25)
				{
					// Dos segundos para que carguen efectos y luego se cuenta cada cuadro.
					auto M=MakeShared<TArray<float>>(); auto G=MakeShared<double>(0); auto Ju=MakeShared<double>(0); auto Di=MakeShared<double>(0);
					FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this,R,M,G,Ju,Di,Antes=FPlatformTime::Seconds()](float) mutable
					{
						const double Ya=FPlatformTime::Seconds();
						if(R->Activa)
						{
							M->Add(float((Ya-Antes)*1000)); Antes=Ya;
							if(M->Last()>40.f) UE_LOG(LogTemp,Display,TEXT("TIRON t=%.2f ms=%.0f juego=%.0f dibujo=%.0f gpu=%.0f"),GetWorld()->GetTimeSeconds()-R->Inicio,M->Last(),
								FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
							*G+=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()); *Ju+=FPlatformTime::ToMilliseconds(GGameThreadTime); *Di+=FPlatformTime::ToMilliseconds(GRenderThreadTime);
							return true;
						}
						M->Sort();
						const int32 C=FMath::Max(1,M->Num()), Cola=FMath::Max(1,C/100);
						double Suma=0,Peor=0; for(float F:*M) Suma+=F;
						for(int32 I=0;I<Cola;++I) Peor+=(*M)[C-1-I];
						int32 Vivos=0; for(auto& W:R->Rivales) Vivos+=W.IsValid() && W->EstaVivo();
						UE_LOG(LogTemp,Display,TEXT("MULTITUD_FPS cuadros=%d media=%.0f peor1=%.0f max_ms=%.1f juego=%.2f dibujo=%.2f gpu=%.2f enemigos=%d vivos=%d"),
							C,1000.*C/Suma,1000.*Cola/Peor,M->Last(),*Ju/C,*Di/C,*G/C,R->Rivales.Num(),Vivos);
						return false;
					}));
				}
				const auto& Caso=R->Casos[R->Caso];
				AEnemigoJE* Blanco=nullptr;
				float Dist=1.e6;
				bool Visible=false;
				const bool BuscarLinea=Arquero && Caso.Ataca && !Multitud;
				const FVector DesdeQA=P->GetActorLocation()+FVector(0,0,45);
				for(auto& W:R->Rivales)
				{
					AEnemigoJE* E=W.Get();
					if(!E || !E->EstaVivo()) continue;
					const float D=P->GetDistanceTo(E);
					bool Libre=true;
					if(BuscarLinea)
					{
						FVector A,B;
						float Radio;
						const FVector Centro=E->CuerpoGolpeJE(A,B,Radio)?(A+B)*.5:E->GetActorLocation()+FVector(0,0,70);
						FCollisionQueryParams Q(SCENE_QUERY_STAT(LineaQA),false,P);
						Q.AddIgnoredActor(E);
						Libre=!GetWorld()->LineTraceTestByChannel(DesdeQA,Centro,ECC_Visibility,Q);
					}
					if(!Blanco || (Libre!=Visible ? Libre : D<Dist)) { Dist=D; Blanco=E; Visible=Libre; }
					if(E->EnVuelo() && !R->Volando.Contains(E)) { R->Volando.Add(E); ++R->Tiros; }
					if(!E->EnVuelo()) R->Volando.Remove(E);
					// Ve el aviso y reacciona tarde, y no siempre.
					const bool Avisa=E->EstaPreparando();
					bool& Antes=R->Avisados.FindOrAdd(E);
					if(Avisa && !Antes && R->Azar.FRand()<(Torpe?.35f:.5f)) R->EsquivaEn=T+(Torpe?R->Azar.FRandRange(.34f,.58f):R->Azar.FRandRange(.24f,.42f));
					// Los avisos de la jefa duran un segundo: quien los ve espera al golpe, con su error, en vez de esquivar al principio.
					if(Avisa && !Antes && R->EsquivaEn>T && Caso.Clases[0]==10)
						R->EsquivaEn=FMath::Max(R->EsquivaEn,T+E->AvisoRestante()-R->Azar.FRandRange(.02f,.3f));
					// Unas veces para con la katana y otras esquiva. Del pulso, que no se puede parar, sale andando si lo vio.
					if(Avisa && !Antes && !Arquero && !Basica && Caso.Clases[0]==10)
					{
						const bool Pulso=E->ResumenQA().Contains(TEXT("ataque=3"));
						R->bParar=!Pulso && R->Azar.FRand()<.4f;
						if(Pulso && R->EsquivaEn>T) R->Huye=T+R->Azar.FRandRange(.25f,.45f);
					}
					if(!Avisa) R->Huye=-1;
					Antes=Avisa;
				}
				if(K->VidaActual()<R->VidaAntes)
				{
					// Quien pega: el que estaba atacando o con un tiro en el aire hace un instante.
					FString Quien;
					for(auto& W:R->Rivales) if(W.IsValid() && T-W->HoraAtaque<2.2f) Quien+=W->ClaveAjustes().ToString()+TEXT(" ");
					UE_LOG(LogTemp,Display,TEXT("PELEA_GOLPE %.0f %s"),R->VidaAntes-K->VidaActual(),*Quien);
				}
				R->Dano+=FMath::Max(0.f,R->VidaAntes-K->VidaActual());
				if((!Caso.Ataca || Multitud) && !K->EstaMuerto()) K->DatosProgresion()->FijarBase(UAtributosJE::GetVidaAttribute(),100.f);
				R->VidaAntes=K->VidaActual();
				if(Caso.Clases[0]==10 && !R->Rivales.IsEmpty() && R->Rivales[0].IsValid() && R->Rivales[0]->EstaVivo())
				{
					// Cómo se mueve la jefa: rapidez, distancia y altura cada 0,08 s.
					AEnemigoJE* J0=R->Rivales[0].Get();
					const FVector L0=J0->GetActorLocation();
					UE_LOG(LogTemp,Display,TEXT("VUELO_QA t=%.2f rapidez=%.0f dist=%.0f alto=%.0f nivel=%.0f vida=%.2f %s"),T-R->Inicio,FVector::Dist2D(L0,R->LugarJefa)/.08f,
						FVector::Dist2D(L0,P->GetActorLocation()),J0->Elevacion()-70.f,L0.Z-P->GetActorLocation().Z,J0->VidaActual()/J0->VidaMaxima(),*J0->ResumenQA());
					R->LugarJefa=L0;
					if(FParse::Param(FCommandLine::Get(),TEXT("PeleaFotos")) && R->Vez==0 && R->Paso%3==0 && J0->Elevacion()>100.f) FotoViaje(FString::Printf(TEXT("V%04d"),R->Paso/3));
				}
				const bool Muerto=K->EstaMuerto();
				if(Muerto || !Blanco || T-R->Inicio>Caso.Limite)
				{
					if(Blanco && !Muerto && Caso.Ataca && !Multitud)
						FotoViaje(FString::Printf(TEXT("Limite_%s_%d"),Caso.Nombre,R->Vez));
					Soltar();
					auto& C=R->Cuentas[R->Caso];
					const int32 G=K->GolpesRecibidos-R->Golpes0;
					++C.N; C.Ganadas+=!Muerto && !Blanco; C.Muertes+=Muerto; C.Tiempo+=T-R->Inicio; C.Golpes+=G; C.Dano+=R->Dano; C.Tiros+=R->Tiros;
					UE_LOG(LogTemp,Display,TEXT("PELEA %s gana=%d muere=%d t=%.1f golpes=%d dano=%.0f tiros=%d"),Caso.Nombre,!Muerto && !Blanco,Muerto,T-R->Inicio,G,R->Dano,R->Tiros);
					R->Activa=false;
					R->Espera=T+1.2f;
					return;
				}
				FVector A,B; float Radio=0;
				FVector Punto=Blanco->GetActorLocation()+FVector(0,0,80);
				if(Blanco->CuerpoGolpeJE(A,B,Radio)) Punto=(A+B)*.5;
				FVector Camara; FRotator Vista;
				PCN->GetPlayerViewPoint(Camara,Vista);
				if(T>R->ErrorHasta)
				{
					R->ErrorHasta=T+R->Azar.FRandRange(.25f,.6f);
					R->Error=FRotator(R->Azar.FRandRange(-1.6f,1.6f),R->Azar.FRandRange(-2.6f,2.6f),0)*(Torpe?1.7f:1.f);
				}
				const FRotator Meta=(Punto-(Arquero?Camara:P->GetActorLocation())).Rotation()+R->Error;
				FRotator Mira=FMath::RInterpTo(PCN->GetControlRotation(),Meta,.08f,9.f);
				Mira.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Mira.Pitch),-35.,25.);
				PCN->SetControlRotation(Mira);
				if(T>R->CambioLado) { R->CambioLado=T+R->Azar.FRandRange(.6f,1.5f); R->Lado=R->Azar.FRand()<.5f?-1:1; }
				const bool Lejos=Arquero || !Caso.Ataca;
				const bool Fuera=R->Huye>0 && T>=R->Huye;
				Boton(EKeys::W,Caso.Ataca && !Fuera && Dist>(Arquero?1000.f:190.f));
				Boton(EKeys::S,(Lejos && Dist<480) || Fuera);
				const bool Cruza=Lejos || Dist>330;
				// Si pierde al blanco tras un poste, mantener la salida lateral antes de volver a apuntar.
				const float LadoQA=BuscarLinea && !Visible ? (FMath::FloorToInt((T-R->Inicio)/1.8f)%2==0?1.f:-1.f) : R->Lado;
				Boton(EKeys::A,Cruza && LadoQA<0);
				Boton(EKeys::D,Cruza && LadoQA>0);
				const int32 J=R->Paso;
				const bool Alcanza=Arquero ? Visible : Dist<290;
				Boton(EKeys::LeftMouseButton,Caso.Ataca && !Fuera && Alcanza && (!Torpe || J%38<24) && J%(Arquero?14:5)<(Arquero?11:2));
				Boton(EKeys::R,Caso.Ataca && Visible && !Fuera && Dist<(Arquero?1500:380) && J%110<3);
				// Dos saltos seguidos: con Archer el segundo es un Blink.
				if(FParse::Param(FCommandLine::Get(),TEXT("PeleaBlink"))) Boton(EKeys::SpaceBar,J%45<2 || (J%45>=4 && J%45<6));
				const bool Esquiva=R->EsquivaEn>0 && T>=R->EsquivaEn;
				const bool Para=Esquiva && R->bParar;
				Boton(EKeys::RightMouseButton,Para && T<R->EsquivaEn+.32f);
				Boton(EKeys::Q,!Arquero && Esquiva && !Para && T<R->EsquivaEn+.17f);
				Boton(EKeys::C,Caso.Ataca && (Arquero ? Esquiva && T<R->EsquivaEn+.17f && Dist<500 : (Dist>550 || (!Basica && Caso.Clases[0]==10 && !Fuera && Dist>200 && Blanco->Elevacion()>150.f)) && J%40<3));
				if(R->EsquivaEn>0 && T>R->EsquivaEn+(Para ? .32f : .17f)) R->EsquivaEn=-1;
				if(J%140==40 && R->Vez==0 && !Multitud) FotoViaje(FString::Printf(TEXT("Pelea_%s_%d"),Caso.Nombre,J));
			}),.08f,true);
		});
	}
#endif
