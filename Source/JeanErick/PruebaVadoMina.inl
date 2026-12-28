// -SinMenu -ValidarVeta -PruebaVadoMina -UserDir=<perfil>: Paso doble en la mina real, con teclas. Un portal junto a la llegada y el otro en
// el fondo; cruza de ida y de vuelta, y al pasar a la nave se cierran. Mira VADO_MINA en el registro.
#if !UE_BUILD_SHIPPING
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaVadoMina")))
		{
			auto* K=P->FindComponentByClass<UKitFilo>();
			auto Errores=MakeShared<int32>(0);
			auto Cerca=MakeShared<FVector>(FVector::ZeroVector);
			auto Lejos=MakeShared<FVector>(FVector::ZeroVector);
			auto Tecla=[this,PCV](float T,FKey Cual,float Dura=.09f)
			{
				for(int32 I=0;I<2;++I) Despues(T+I*Dura,[PCV,Cual,I]()
				{
					PCV->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),Cual,
						I ? IE_Released : IE_Pressed,I ? 0.f : 1.f,false,FPlatformTime::Cycles64()));
				});
			};
			auto Verificar=[this,K,P,Errores](const TCHAR* Caso,int32 Sitio,bool Ok)
			{
				if(!Ok) ++*Errores;
				const auto* M=CastChecked<ACharacter>(P)->GetCharacterMovement();
				UE_LOG(LogTemp,Display,TEXT("VADO_MINA %s sitio=%d ok=%d puertas=%d zona=%d suelo=%d lugar=%s"),Caso,Sitio,Ok,K->PuertasQA(),int32(K->Zona()),
					M->IsMovingOnGround(),*Planeta->GetActorTransform().InverseTransformPosition(P->GetActorLocation()).ToCompactString());
			};
			auto EnPie=[P](){ return CastChecked<ACharacter>(P)->GetCharacterMovement()->IsMovingOnGround(); };
			Despues(.5f,[this,K](){ Planeta->FijarPacifico(true); K->ElegirPersonaje(2); });
			const double A=10.5*UE_DOUBLE_PI/12.;
			const FVector Sitios[]={Planeta->ArenaQA()+FVector(-900,0,0),FVector(8450-4360*FMath::Cos(A),-4360*FMath::Sin(A),-7740),FVector(8450-4500*FMath::Cos(9.5*UE_DOUBLE_PI/12),-4500*FMath::Sin(9.5*UE_DOUBLE_PI/12),-2550)};
			for(int32 I=0;I<3;++I)
			{
				const float T=2.f+I*11.f;
				const FVector Sitio=Sitios[I];
				Despues(T,[this,P,PCV](){ P->TeleportTo(Planeta->PuntoLlegada()+FVector(0,0,20),Planeta->GiroLlegada()); PCV->SetControlRotation(Planeta->GiroLlegada()); });
				Tecla(T+1.f,EKeys::C);
				Despues(T+1.4f,[this,K,P,I,Cerca,Verificar](){ *Cerca=P->GetActorLocation(); Verificar(TEXT("primera"),I,K->PuertasQA()==1); if(!I) FotoViaje(TEXT("VadoMina_primera")); });
				Despues(T+1.6f,[Ir,Sitio](){ Ir(Sitio,0); });
				Tecla(T+3.6f,EKeys::C);
				Despues(T+4.1f,[this,K,P,I,Cerca,Lejos,Verificar](){
					*Lejos=P->GetActorLocation();
					Verificar(TEXT("segunda"),I,K->PuertasQA()==2);
					UE_LOG(LogTemp,Display,TEXT("VADO_MINA metros=%.0f"),FVector::Dist(*Cerca,*Lejos)/100);
					FotoViaje(FString::Printf(TEXT("VadoMina_segunda%d"),I));
				});
				Tecla(T+4.3f,EKeys::W,.6f);
				Despues(T+5.5f,[this,P,I,Cerca,EnPie,Verificar](){ Verificar(TEXT("ida"),I,EnPie() && FVector::Dist(P->GetActorLocation(),*Cerca)<700); FotoViaje(FString::Printf(TEXT("VadoMina_ida%d"),I)); });
				Tecla(T+5.8f,EKeys::S,.9f);
				Despues(T+7.6f,[this,P,I,Lejos,EnPie,Verificar](){ Verificar(TEXT("vuelta"),I,EnPie() && FVector::Dist(P->GetActorLocation(),*Lejos)<900); FotoViaje(FString::Printf(TEXT("VadoMina_vuelta%d"),I)); });
				if(I<2)
				{
					Tecla(T+8.f,EKeys::C);
					Despues(T+8.4f,[K,I,Verificar](){ Verificar(TEXT("cierra"),I,K->PuertasQA()==0); });
				}
			}
			// La nave en orbita es otra zona: no se puede volver a la mina por un portal olvidado.
			Despues(32.5f,[this,P](){ P->TeleportTo(Base->GetActorLocation()+FVector(0,0,150),FRotator::ZeroRotator); });
			Despues(33.3f,[this,K,Errores,Verificar](){
				Verificar(TEXT("zona_cierra"),3,K->PuertasQA()==0 && K->Zona()==UKitFilo::EZona::Nave);
				UE_LOG(LogTemp,Display,TEXT("VADO_MINA_FIN ok=%d errores=%d"),!*Errores,*Errores);
				GEngine->Exec(GetWorld(),TEXT("quit"));
			});
			return;
		}
#endif
