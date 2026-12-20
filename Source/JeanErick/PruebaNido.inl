// Solo para partidas con perfil de prueba. Las entradas pasan por el controlador de Unreal.
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaGestos")) && FParse::Value(FCommandLine::Get(),TEXT("UserDir="),DirectorioVeta) && !DirectorioVeta.IsEmpty())
	{
		FOpcionesJE::Get().bIngles=FParse::Param(FCommandLine::Get(),TEXT("GestosEN"));
		auto Tecla=[this](FKey B,bool On){
			GetWorld()->GetFirstPlayerController()->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
				B,On?IE_Pressed:IE_Released,On?1.f:0.f,false,FPlatformTime::Cycles64()));
		};
		Despues(.7f,[this](){
			auto* PC=GetWorld()->GetFirstPlayerController();
			PC->GetPawn()->FindComponentByClass<UKitFilo>()->ElegirArcher(true);
			PC->SetControlRotation(FRotator(-86,PC->GetPawn()->GetActorRotation().Yaw,0));
		});
		Despues(1.26f,[this](){FotoViaje(TEXT("Cenital"));});
		Despues(1.5f,[Tecla](){Tecla(EKeys::V,true);});
		Despues(1.65f,[Tecla](){Tecla(EKeys::V,false);});
		for(int I=0;I<5;++I)
		{
			const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
			const auto Key=Keys[I];
			const float T=2.f+2.f*I;
			Despues(T,[Tecla](){Tecla(EKeys::B,true);});
			Despues(T+.11f,[Tecla,Key](){Tecla(Key,true);});
			if(!I) Despues(T+.07f,[this](){FotoViaje(TEXT("RuedaCentro"));});
			Despues(T+.29f,[this,I](){FotoViaje(I ? FString::Printf(TEXT("Rueda%d"),I) : FString(TEXT("Rueda")));});
			Despues(T+.39f,[Tecla,Key](){Tecla(Key,false);Tecla(EKeys::B,false);});
			Despues(T+1.21f,[this,I](){FotoViaje(FString::Printf(TEXT("Gesto_%d"),I));});
		}
		// Cancelar con el número de selección aún pulsado y soltar B después.
		Despues(11.38f,[Tecla](){Tecla(EKeys::B,true);});
		Despues(11.48f,[Tecla](){Tecla(EKeys::Two,true);});
		Despues(11.59f,[Tecla](){Tecla(EKeys::Zero,true);});
		Despues(11.69f,[Tecla](){Tecla(EKeys::Zero,false);Tecla(EKeys::Two,false);Tecla(EKeys::B,false);});
		Despues(11.85f,[this](){
			UE_LOG(LogTemp,Display,TEXT("CANCELAR_GESTO miraLibre=%d"),!GetWorld()->GetFirstPlayerController()->IsLookInputIgnored());
			FotoViaje(TEXT("Cancelado"));
		});
		Despues(12.f,[Tecla](){Tecla(EKeys::W,true);});
		Despues(12.27f,[Tecla](){Tecla(EKeys::W,false);});
		Despues(12.81f,[this](){GetWorld()->GetFirstPlayerController()->GetPawn()->FindComponentByClass<UKitFilo>()->ElegirArcher(false);});
		Despues(13.2f,[Tecla](){Tecla(EKeys::B,true);});
		Despues(13.32f,[Tecla](){Tecla(EKeys::Three,true);});
		Despues(13.58f,[Tecla](){Tecla(EKeys::Three,false);Tecla(EKeys::B,false);});
		Despues(14.52f,[this](){FotoViaje(TEXT("BaileFilo"));});
		Despues(15.f,[this](){UE_LOG(LogTemp,Display,TEXT("GESTOS_FIN"));GEngine->Exec(GetWorld(),TEXT("quit"));});
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("PruebaBalance")) && FParse::Value(FCommandLine::Get(),TEXT("UserDir="),DirectorioVeta) && !DirectorioVeta.IsEmpty())
	{
		Despues(1.f,[this](){
			APawn* P=GetWorld()->GetFirstPlayerController()->GetPawn();
			auto* K=P ? P->FindComponentByClass<UKitFilo>() : nullptr;
			if (!K || !K->DatosProgresion()) return;
			for (bool Arquero : {false,true,false})
			{
				K->ElegirArcher(Arquero);
				auto D=ULibreriaCombateJE::CalcularDano(P,20.f,FGameplayTag(),P->GetActorLocation());
				UE_LOG(LogTemp,Display,TEXT("BALANCE archer=%d golpe=%.1f"),K->EsArcher(),D.Cantidad);
			}
			K->DatosProgresion()->FijarBase(UAtributosJE::GetVidaAttribute(),60.f);
		});
		Despues(7.f,[this](){
			auto* K=GetWorld()->GetFirstPlayerController()->GetPawn()->FindComponentByClass<UKitFilo>();
			if(!K || !K->DatosPartida()) return;
			UE_LOG(LogTemp,Display,TEXT("BALANCE sin=%.1f"),K->VidaActual());
			K->DatosPartida()->Ganar(ULibreriaPartidaJE::Buscar(TEXT("Veta_Micelio")));
		});
		Despues(10.f,[this](){
			auto* K=GetWorld()->GetFirstPlayerController()->GetPawn()->FindComponentByClass<UKitFilo>();
			UE_LOG(LogTemp,Display,TEXT("BALANCE con=%.1f"),K ? K->VidaActual() : -1.f);
			GEngine->Exec(GetWorld(),TEXT("quit"));
		});
	}

	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaNido")) && FParse::Value(FCommandLine::Get(),TEXT("UserDir="),DirectorioVeta)
		&& !DirectorioVeta.IsEmpty() && Planeta.IsValid() && Base.IsValid())
	{
		const bool Arquero=FParse::Param(FCommandLine::Get(),TEXT("NidoArcher"));
		const bool Corta=FParse::Param(FCommandLine::Get(),TEXT("NidoCorto"));
		Base->FijarMundoActual(ANaveBase::MundoMinas);
		Planeta->MostrarNave(true);
		Despues(1.f,[this,Arquero,Corta](){
			auto* Control=GetWorld()->GetFirstPlayerController();
			if(!Control || !Control->GetPawn()) return;
			auto* Inicial=Control->GetPawn()->FindComponentByClass<UKitFilo>();
			if(!Inicial) return;
			Inicial->ElegirArcher(Arquero);
			struct FRonda
			{
				double Inicio=FPlatformTime::Seconds();
				int32 Paso=-1, Tramo=-1, Ultima=-1, Muertes=0;
				int32 Intentos=0, Pasos=0, Ocultos=0;
				int32 Busquedas=0, Recuperados=0, Bloqueados=0;
				double Siguiente=0, Limite=0;
				bool EnRuta=false;
				FVector Meta=FVector::ZeroVector;
				float Recarga=0;
				TArray<FHabilidadHudFilo> Habilidades;
				bool Caido=false;
				TSet<FKey> Pulsadas;
				FTimerHandle Timer;
				TWeakObjectPtr<AMuestraVendible> Cristal;
				FVector Punto;
			};
			auto R=MakeShared<FRonda>();
			GetWorldTimerManager().SetTimer(R->Timer,FTimerDelegate::CreateWeakLambda(this,[this,Arquero,R,Corta](){
				auto* PCN=GetWorld()->GetFirstPlayerController();
				APawn* P=PCN ? PCN->GetPawn():nullptr;
				auto* K=P ? P->FindComponentByClass<UKitFilo>():nullptr;
				if(!K || !Planeta.IsValid()) return;
				const double T=FPlatformTime::Seconds()-R->Inicio;
				const int32 J=FMath::FloorToInt(T*10.);
				if(J==R->Paso) return;
				R->Paso=J;
				auto Boton=[&](FKey B,bool On){
					if(R->Pulsadas.Contains(B)==On) return;
					if(On) R->Pulsadas.Add(B); else R->Pulsadas.Remove(B);
					PCN->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
						B,On ? IE_Pressed:IE_Released,On?1.f:0.f,false,FPlatformTime::Cycles64()));
				};
				if(T>=(Corta?32.:300.))
				{
					for(auto B:R->Pulsadas.Array()) Boton(B,false);
					UE_LOG(LogTemp,Display,TEXT("NIDO_PASOS intentos=%d activaciones=%d descartes=%d"),R->Intentos,R->Pasos,R->Ocultos);
					UE_LOG(LogTemp,Display,TEXT("NIDO_ANGULO rutas=%d recuperados=%d descartes=%d"),R->Busquedas,R->Recuperados,R->Bloqueados);
					UE_LOG(LogTemp,Display,TEXT("NIDO_FIN archer=%d segundos=%.2f muertes=%d"),K->EsArcher(),T,R->Muertes);
					GetWorldTimerManager().ClearTimer(R->Timer);
					GEngine->Exec(GetWorld(),TEXT("quit"));
					return;
				}
				const int32 Tramo=T<8?0:T<14?1:2+int32((T-14)/57);
				const bool Cambio=R->Tramo!=Tramo;
				const bool Regreso=R->Caido && !K->EstaMuerto();
				if(!R->Caido && K->EstaMuerto()) ++R->Muertes;
				R->Caido=K->EstaMuerto();
				if(Cambio || Regreso)
				{
					for(auto B:R->Pulsadas.Array()) Boton(B,false);
					if(Cambio && Tramo>=3) Planeta->PrepararExpedicion();
					R->Tramo=Tramo;
					const FVector Local=Tramo==0 ? FVector(-2800,0,110) : Tramo==1 ? Planeta->PuntoBotinQA(true)+FVector(0,0,102) :
						Tramo%2==0 ? FVector(2690,-240,105) : FVector(20850,0,-3592);
					P->TeleportTo(Planeta->GetActorTransform().TransformPosition(Local),Planeta->GetActorRotation());
					PCN->SetControlRotation(Planeta->GetActorRotation()+FRotator(-12,0,0));
					if(Tramo==0)
					{
						R->Punto=P->GetActorLocation()+P->GetActorForwardVector()*150-FVector(0,0,60);
						R->Cristal=GetWorld()->SpawnActor<AMuestraVendible>(R->Punto,FRotator::ZeroRotator);
						if(R->Cristal.IsValid()) R->Cristal->Configurar(TEXT("Cristal de ensayo"),30,MallaCubo.Get(),nullptr,FVector(.32),false);
					}
				}
				AMonstruoPrueba* Blanco=nullptr;
				AMonstruoPrueba* Referencia=nullptr;
				float Cerca=5000;
				float Dist=2500;
				FVector PuntoBlanco=FVector::ZeroVector;
				FVector Camara;
				FRotator VistaActual;
				PCN->GetPlayerViewPoint(Camara,VistaActual);
				for(TActorIterator<AMonstruoPrueba> It(GetWorld());It;++It)
				{
					if(!It->EstaVivo() || It->IsHidden() || It->GetOwner()!=Planeta.Get()) continue;
					const float D=P->GetDistanceTo(*It);
					if(FMath::Abs(P->GetActorLocation().Z-It->GetActorLocation().Z)>=300) continue;
					if(D<Cerca){Cerca=D;Referencia=*It;}
					if(D>=Dist) continue;
					FVector A,B;
					float Radio;
					if(!It->CuerpoGolpeJE(A,B,Radio)) continue;
					const FVector Centro=(A+B)*.5;
					FCollisionQueryParams Q(SCENE_QUERY_STAT(NidoVista),false,P);
					Q.AddIgnoredActor(*It);
					if(GetWorld()->LineTraceTestByChannel(P->GetActorLocation()+FVector(0,0,35),Centro,ECC_Visibility,Q)
						|| (Arquero && GetWorld()->LineTraceTestByChannel(Camara,Centro,ECC_Visibility,Q)))
					{
						++R->Ocultos;
						continue;
					}
					Dist=D;
					Blanco=*It;
					PuntoBlanco=Centro;
				}
				const bool Lucha=Tramo>=2 && !R->Caido && Blanco;
				if(Cambio || Regreso || R->Caido) { R->EnRuta=false; R->Siguiente=T; }
				if(Lucha && R->EnRuta)
				{
					if(++R->Recuperados==1) FotoViaje(TEXT("Nido_Reencuentro"));
					R->EnRuta=false;
				}
				const FVector Aqui=P->GetActorLocation();
				if(R->EnRuta && (T>=R->Limite || FVector::Dist2D(Aqui,R->Meta)<85. ||
					!Planeta->PasoNidoQA(P,R->Meta))) R->EnRuta=false;
				if(!Lucha && Tramo>=2 && !R->Caido && !R->EnRuta && T>=R->Siguiente)
				{
					R->Siguiente=T+.55;
					const FVector Referente=Referencia?Referencia->GetActorLocation():Planeta->GetActorTransform().TransformPosition(
						Tramo%2==0?FVector(1900,0,100):FVector(19200,0,-3600));
					const FRotator Rumbo=(Referente-Aqui).GetSafeNormal2D().Rotation();
					double Mejor=-1.e9;
					FCollisionQueryParams Q(SCENE_QUERY_STAT(NidoAngulo),false,P);
					if(Referencia) Q.AddIgnoredActor(Referencia);
					for(int I=0;I<12;++I)
					{
						const FVector Dir=FRotator(0,Rumbo.Yaw+30*I,0).Vector();
						for(double Largo:{520.,240.})
						{
							FVector Meta=Aqui+Dir*Largo;
							if(!Planeta->PasoNidoQA(P,Meta)){++R->Bloqueados; continue;}
							const FVector Ojo=Meta+FVector(0,0,35);
							const bool Ve=Referencia && !GetWorld()->LineTraceTestByChannel(Ojo,Referente+FVector(0,0,80),ECC_Visibility,Q);
							const double Puntaje=(Ve?1800.:0.)-FVector::Dist2D(Meta,Referente);
							if(Puntaje>Mejor){ Mejor=Puntaje; R->Meta=Meta; R->EnRuta=true; }
						}
					}
					if(R->EnRuta)
					{
						R->Limite=T+1.8;
						if(++R->Busquedas==1) FotoViaje(TEXT("Nido_Busqueda"));
					}
				}
				if(R->EnRuta) PCN->SetControlRotation(FRotator(-13,(R->Meta-Aqui).Rotation().Yaw,0));
				if(Lucha)
				{
					auto Vista=(PuntoBlanco-(Arquero?Camara:P->GetActorLocation())).Rotation();
					Vista.Pitch=FMath::Clamp(Vista.Pitch,-35.,25.);
					PCN->SetControlRotation(Vista);
				}
				Boton(EKeys::W,R->EnRuta || (T>.6 && T<2.1) || (Lucha && Dist>(Arquero?850:207)));
				Boton(EKeys::S,Lucha && Arquero && Dist<380 && J%55<32);
				Boton(EKeys::A,Lucha && J%80<18);
				Boton(EKeys::D,Lucha && J%80>=40 && J%80<58);
				Boton(EKeys::LeftMouseButton,Lucha && J%(Arquero?16:6)<(Arquero?13:3));
				Boton(EKeys::RightMouseButton,Lucha && J%130>=117);
				Boton(EKeys::F,Lucha && J%42<3);
				Boton(EKeys::Q,Lucha && J%91<3);
				Boton(EKeys::R,Lucha && J%167<3);
				Boton(EKeys::SpaceBar,Lucha && J%121<3);
				// El perfil limpio usa C. Confirmar el inicio real de la recarga, no solo la tecla.
				R->Habilidades.Reset();
				K->HabilidadesHud(R->Habilidades);
				for(const auto& H:R->Habilidades)
				{
					if(H.Icono!=EIconoHabilidadFilo::Paso) continue;
					if(H.Restante>0 && R->Recarga<=0)
					{
						++R->Pasos;
						if(R->Pasos==1) FotoViaje(TEXT("Nido_Paso"));
					}
					R->Recarga=H.Restante;
					break;
				}
				const bool Paso=Lucha && R->Recarga<=0 && (Blanco->EstaPreparando() || Dist>700) && J%21<4;
				if(Paso && !R->Pulsadas.Contains(EKeys::C)) ++R->Intentos;
				Boton(EKeys::C,Paso);
				const int32 Seg=int32(T);
				if(J==85 || J==89) FotoViaje(J==85 ? TEXT("Nido_Aviso"):TEXT("Nido_Explosion"));
				if(Seg!=R->Ultima)
				{
					R->Ultima=Seg;
					UE_LOG(LogTemp,Display,TEXT("NIDO t=%d archer=%d vida=%.0f tramo=%d distancia=%.0f rival=%.0f vel=%.0f arco=%.2f cristal=%.0f"),
						Seg,K->EsArcher(),K->VidaActual(),Tramo,Dist,Blanco?Blanco->VidaActual():0.f,P->GetVelocity().Size2D(),K->TensionArco(),
						R->Cristal.IsValid()?FVector::Dist2D(R->Cristal->GetActorLocation(),R->Punto):0.);
					if(Seg==2 || Seg==8 || Seg==15 || Seg%15==3 || Seg%57==16)
						FotoViaje(FString::Printf(TEXT("Nido_%03d"),Seg));
				}
			}),.08f,true);
		});
	}
#endif
