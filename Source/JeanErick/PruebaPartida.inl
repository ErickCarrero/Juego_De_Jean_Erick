// Vuelta completa jugada solo con teclas y cámara. Parte de NaveTiendaBlockout.cpp.
#if !UE_BUILD_SHIPPING
// -PruebaPartida -UserDir=<perfil nuevo>: menú, tienda, rampa, terminal, Veta-9, una muestra, regreso, venta y cobro.
// No teletransporta ni llama a las funciones del juego: mantiene W, gira la vista y pulsa E, Enter y flechas.
// -PartidaMando: lo mismo con palanca izquierda, cruceta y A, sin tocar el teclado.
// Busca PARTIDA_QA y PARTIDA_FIN en el log. -PartidaPorPie aborda con E al pie de la rampa en vez de subir andando.
void ANaveTiendaBlockout::PrepararPartidaQA()
{
	const FString Cmd=FCommandLine::Get();
	if(!FParse::Param(*Cmd,TEXT("PruebaPartida")) || !Cmd.Contains(TEXT("-UserDir="))) return;
	struct FEstado { int Paso=0,Punto=0,Veces=0,Quieto=0; double Desde=FPlatformTime::Seconds(),Tecla=0,Suelta=0; bool W=false,Abajo=false,Soltado=false,Guia=false; FVector Antes=FVector::ZeroVector; FString Aviso; TWeakObjectPtr<AMuestraVendible> Meta; };
	auto E=MakeShared<FEstado>();
	TWeakObjectPtr<ANaveTiendaBlockout> Yo(this);
	const bool Mando=FParse::Param(*Cmd,TEXT("PartidaMando"));
	const bool PorPie=FParse::Param(*Cmd,TEXT("PartidaPorPie"));
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Yo,E,PorPie,Mando](float)
	{
		auto* T=Yo.Get();
		auto* PC=T ? T->GetWorld()->GetFirstPlayerController() : nullptr;
		APawn* P=PC ? PC->GetPawn() : nullptr;
		if(!P || !T->Base.IsValid() || !T->Planeta.IsValid() || !GEngine->GameViewport) return T!=nullptr;
		const double Ahora=FPlatformTime::Seconds(),Reloj=Ahora-E->Desde;
		auto Juego=[&](const FKey& K,EInputEvent Ev){ PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),K,Ev,Ev==IE_Pressed?1.f:0.f,false,FPlatformTime::Cycles64())); };
		auto Menu=[&](FKey K)
		{
			if(Mando) K=K==EKeys::Enter ? EKeys::Gamepad_FaceButton_Bottom : K==EKeys::Up ? EKeys::Gamepad_DPad_Up : EKeys::Gamepad_DPad_Down;
			const FKeyEvent Ev(K,FModifierKeysState(),0,false,0,0);
			FSlateApplication::Get().ProcessKeyDownEvent(Ev);
			FSlateApplication::Get().ProcessKeyUpEvent(Ev);
		};
		const FKey TeclaUsar=Mando ? EKeys::Gamepad_DPad_Up : EKeys::E;
		auto Caminar=[&](bool Si){ if(Mando){ if(Si || E->W) PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),EKeys::Gamepad_LeftY,Si?1.f:0.f,1.f/60.f,1,FPlatformTime::Cycles64())); E->W=Si; return; }
			if(Si!=E->W){ Juego(EKeys::W,Si?IE_Pressed:IE_Released); E->W=Si; } };
		const FVector Pos=P->GetActorLocation();
		const FVector L=T->GetActorTransform().InverseTransformPosition(Pos),M=T->Planeta->GetActorTransform().InverseTransformPosition(Pos);
		if(E->Suelta>0 && Ahora>E->Suelta){ Juego(TeclaUsar,IE_Released); E->Suelta=0; }
		auto Usar=[&](){ if(E->Suelta==0 && Ahora>E->Tecla){ Juego(TeclaUsar,IE_Pressed); E->Suelta=Ahora+.1; E->Tecla=Ahora+.9; ++E->Veces; } };
		auto Foto=[&](const TCHAR* N){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Partida/%02d_%s.png"),E->Paso,N),true,false); };
		auto Listo=[&](const TCHAR* N,bool Ok=true)
		{
			UE_LOG(LogTemp,Display,TEXT("PARTIDA_QA %s ok=%d t=%.1f pulsaciones=%d tienda=%s mina=%s creditos=%d"),N,Ok,Reloj,E->Veces,*L.ToCompactString(),*M.ToCompactString(),T->Creditos);
			Foto(N);
			Caminar(false);
			++E->Paso; E->Punto=E->Veces=E->Quieto=0; E->Guia=false; E->Desde=Ahora; E->Tecla=Ahora+.4;
			if(!Ok){ UE_LOG(LogTemp,Display,TEXT("PARTIDA_FIN ok=0 paso=%s"),N); E->Paso=100; }
		};
		// Mira hacia el punto y mantiene W. Devuelve true al llegar al último.
		auto Ir=[&](const TArray<FVector>& Ruta,float Cerca)
		{
			if(E->Punto>=Ruta.Num()){ Caminar(false); return true; }
			const FVector D=Ruta[E->Punto]-Pos;
			if(D.Size2D()<(E->Punto==Ruta.Num()-1?Cerca:70.f)){ ++E->Punto; if(E->Punto==Ruta.Num()) Caminar(false); return false; }
			PC->SetControlRotation(FRotator(-10,D.Rotation().Yaw,0));
			Caminar(true);
			E->Quieto=FVector::DistSquared(Pos,E->Antes)<.05 ? E->Quieto+1 : 0;
			E->Antes=Pos;
			return false;
		};
		auto Lt=[&](double X,double Y){ return T->PuntoLocal(FVector(X,Y,0)); };
		const bool EnNave=FVector::Dist(Pos,T->Base->GetActorLocation())<2000;
		auto Rampa=[&](const ANaveExterior* N,TArray<FVector> Antes,const TCHAR* Nombre)
		{
			if(EnNave){ Listo(Nombre); return; }
			// Por la rampa hasta el portón, como quien quiere entrar andando.
			if(!PorPie) Antes.Add(N->GetActorTransform().TransformPosition(FVector(-950,0,0)));
			const bool Llego=Ir(Antes,PorPie?60:20);
			const FString Ayuda=T->TextoAviso;
			if(Llego || E->Quieto>25)
			{
				if(!E->Veces){ UE_LOG(LogTemp,Display,TEXT("PARTIDA_RAMPA %s nave=%s aviso=%s"),Nombre,*N->GetActorTransform().InverseTransformPosition(Pos).ToCompactString(),*Ayuda); Foto(TEXT("Rampa")); }
				Usar();
				if(E->Veces>6) Listo(Nombre,false);
			}
		};
		auto Mandos=[&](int32 Destino,const TCHAR* Nombre)
		{
			if(T->Viajando()){ Listo(Nombre); return; }
			if(T->Terminal.IsValid())
			{
				if(Ahora<E->Tecla) return;
				E->Tecla=Ahora+.7;
				if(!E->Veces++) return;
				if(E->Veces==3) Foto(TEXT("Terminal"));
				Menu(T->Base->Rumbo()==Destino || E->Veces%2==0 ? EKeys::Enter : Destino<T->Base->MundoActual() ? EKeys::Up : EKeys::Down);
				return;
			}
			if(Ir({T->Base->PosicionConsolaCentral()},185)) { Usar(); if(T->Terminal.IsValid()) E->Veces=0; }
		};
		// A mitad de camino: el paso de la guía y su marca.
		if((E->Paso==1 || E->Paso==4 || E->Paso==5 || E->Paso==9) && !E->Guia && Reloj>1.6){ E->Guia=true; Foto(TEXT("Guia")); }
		if(E->Paso<100 && Reloj>(E->Paso==11?170:45)){ Listo(TEXT("tiempo"),false); }
		switch(E->Paso)
		{
		case 0: if(Reloj<4) break; if(!UInterfazJE::HayMenu(T)){ Listo(TEXT("menu")); break; } if(Ahora>E->Tecla){ Menu(EKeys::Enter); E->Tecla=Ahora+1.5; } break;
		case 1: Rampa(T->Restaurante->NaveDelMuelle(),{Lt(-2300,0),Lt(-2900,0),Lt(-3050,-1500),Lt(-3190,-1860)},TEXT("abordar_en_tienda")); break;
		case 2: Mandos(ANaveBase::MundoMinas,TEXT("despegar")); break;
		case 3: if(!T->Viajando() && T->Base->MundoActual()==ANaveBase::MundoMinas && !EnNave && Reloj>1) Listo(TEXT("llegar_a_veta")); break;
		case 4:
			// Con mando, la primera vez lo suelta con la cruceta y lo vuelve a recoger.
			if(T->Cargada.IsValid() && Mando && !E->Soltado)
			{
				if(E->Suelta==0 && Ahora>E->Tecla){ E->Tecla=Ahora+.9; if(!E->Abajo){ Juego(EKeys::Gamepad_DPad_Down,IE_Pressed); E->Abajo=true; } else { Juego(EKeys::Gamepad_DPad_Down,IE_Released); E->Abajo=false; } }
				break;
			}
			if(E->Abajo){ Juego(EKeys::Gamepad_DPad_Down,IE_Released); E->Abajo=false; E->Soltado=true; E->Tecla=Ahora+.9; UE_LOG(LogTemp,Display,TEXT("PARTIDA_SOLTAR ok=1")); }
			if(T->Cargada.IsValid()){ Listo(TEXT("recoger")); break; }
			if(!E->Meta.IsValid())
			{
				double Mejor=1e9;
				for(TActorIterator<AMuestraVendible> It(T->GetWorld());It;++It)
					if(It->Nombre==TEXT("Hongo brillante") && FVector::Dist(It->GetActorLocation(),Pos)<Mejor){ Mejor=FVector::Dist(It->GetActorLocation(),Pos); E->Meta=*It; }
				UE_LOG(LogTemp,Display,TEXT("PARTIDA_MUESTRA distancia=%.0f"),Mejor);
				break;
			}
			// Frenar y volver a medir: la inercia o un golpe pueden apartarnos del hongo.
			if(FVector::Dist(Pos,E->Meta->GetActorLocation())<145.)
			{
				Caminar(false);
				Usar();
			}
			else
			{
				E->Punto=0;
				Ir({E->Meta->GetActorLocation()},85);
			}
			break;
		case 5: Rampa(T->Planeta->Nave(),{T->Planeta->Nave()->PieRampa()},TEXT("abordar_en_veta")); break;
		case 6: Mandos(ANaveBase::MundoPuerto,TEXT("regresar")); break;
		case 7: if(!T->Viajando() && T->Base->MundoActual()==ANaveBase::MundoPuerto && Reloj>1) Listo(TEXT("llegar_a_puerto"),T->Cargada.IsValid()); break;
		case 8: if(!EnNave){ Listo(TEXT("bajar_en_tienda")); break; } if(Ir({T->Base->PosicionEscotilla()},120)) Usar(); break;
		case 9: if(!T->Cargada.IsValid()){ Listo(TEXT("exhibir"),T->EnVenta[1].IsValid() || T->EnVenta[0].IsValid() || T->EnVenta[2].IsValid()); break; }
			if(Ir({Lt(-3050,-1500),Lt(-2900,0),Lt(-1900,0),T->PosicionExhibidor(1)+T->GetActorForwardVector()*-140},40)) Usar(); break;
		case 10: if(T->bTiendaAbierta){ Listo(TEXT("abrir_tienda")); break; } if(Ir({Lt(-2180,0)},60)) Usar(); break;
		case 11: if(T->VentasCiclo>0){ Listo(TEXT("cobrar")); break; }
			if(Ir({Lt(-900,-225),Lt(1000,-225),T->PosicionVentas()+T->GetActorTransform().TransformVectorNoScale(FVector(-150,-180,0))},60) && T->PrimeroEnFila()) Usar();
			break;
		case 12: if(Reloj<1.5) break; UE_LOG(LogTemp,Display,TEXT("PARTIDA_FIN ok=1 creditos=%d ventas=%d viajes=%d"),T->Creditos,T->VentasCiclo,T->ViajesCiclo); E->Paso=100; E->Desde=Ahora; break;
		case 100: if(Reloj>2){ E->Paso=101; GEngine->Exec(T->GetWorld(),TEXT("quit")); } break;
		}
		return E->Paso<101;
	}));
}
#endif
