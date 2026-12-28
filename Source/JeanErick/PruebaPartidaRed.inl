// Parte de RedVeta.cpp. -RedQA -RedAPieQA -UserDir=<perfil>: los dos equipos suben, viajan y vuelven solo con W, E y Enter en la consola.
// El anfitrión entra andando por el portón; el invitado pulsa E a media rampa. Busca RED_APIE_FIN en los dos logs.
#if !UE_BUILD_SHIPPING
void AExploradorVeta::ProbarAPie()
{
	static const bool Activa=FParse::Param(FCommandLine::Get(),TEXT("RedAPieQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
	static int32 Paso=0,Punto=0,Pulsos=0;
	static double Desde=FPlatformTime::Seconds(),Tecla=0,Suelta=0,Abierta=0,Juntos=0;
	static int32 Extra=0;
	static bool W=false;
	auto* PC=Cast<APlayerController>(GetOwner());
	auto* Jefe=Capitan();
	if(!Activa || !PC || !Jefe || !Cuerpo || !Puerto.IsValid() || !Puerto->Base.IsValid() || !Mina->Nave() || !GEngine->GameViewport) return;
	const ANaveExterior* NaveMuelle=Puerto->Restaurante.IsValid() ? Puerto->Restaurante->NaveDelMuelle() : nullptr;
	if(!NaveMuelle) return;
	auto* Base=Puerto->Base.Get();
	const double Ahora=FPlatformTime::Seconds();
	const FVector Pos=Cuerpo->GetActorLocation();
	const double Lado=EsInvitado?-70:70;
	auto Pulsar=[&](const FKey& T,EInputEvent Ev){ PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),T,Ev,Ev==IE_Pressed?1.f:0.f,false,FPlatformTime::Cycles64())); };
	auto Caminar=[&](bool Si){ if(Si!=W){ Pulsar(EKeys::W,Si?IE_Pressed:IE_Released); W=Si; } };
	auto Usar=[&](){ if(!Suelta && Ahora>Tecla){ Pulsar(EKeys::E,IE_Pressed); Suelta=Ahora+.1; Tecla=Ahora+1; ++Pulsos; UE_LOG(LogTemp,Display,TEXT("RED_APIE_E aviso=%s"),*AccionE); } };
	if(Suelta && Ahora>Suelta){ Pulsar(EKeys::E,IE_Released); Suelta=0; }
	auto Fin=[&](bool Ok){ Caminar(false); UE_LOG(LogTemp,Display,TEXT("RED_APIE_FIN ok=%d invitado=%d paso=%d"),Ok,EsInvitado,Paso); Paso=100; Desde=Ahora; };
	auto Listo=[&](const TCHAR* N)
	{
		UE_LOG(LogTemp,Display,TEXT("RED_APIE %s invitado=%d t=%.1f pulsaciones=%d zona=%d puerto=%d"),N,EsInvitado,Ahora-Desde,Pulsos,ZonaRed,Jefe->EnPuerto);
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("APie/%02d_%s.png"),Paso,N),true,false);
		Caminar(false); ++Paso; Punto=Pulsos=0; Desde=Ahora; Tecla=Ahora+.8;
	};
	auto Ir=[&](const TArray<FVector>& Ruta,float Cerca)
	{
		if(Punto>=Ruta.Num()){ Caminar(false); return true; }
		const FVector D=Ruta[Punto]-Pos;
		if(D.Size2D()<(Punto==Ruta.Num()-1?Cerca:80.f)){ ++Punto; return false; }
		PC->SetControlRotation(FRotator(-10,D.Rotation().Yaw,0));
		Caminar(true);
		return false;
	};
	auto EnTienda=[&](double X,double Y){ return Puerto->GetActorTransform().TransformPosition(FVector(X,Y,0)); };
	auto Rampa=[&](const ANaveExterior* N,TArray<FVector> Ruta,const TCHAR* Nombre)
	{
		if(ZonaRed==1){ Listo(Nombre); return; }
		const FTransform T=N->GetActorTransform();
		Ruta.Add(T.TransformPosition(FVector(-1700,Lado,0)));
		Ruta.Add(T.TransformPosition(FVector(EsInvitado?-1300:-950,Lado,0)));
		// La primera vez el invitado tarda en subir: el anfitrión prueba la consola sin él.
		if(Ir(Ruta,40) && EsInvitado && (Paso!=1 || Ahora-Desde>22)) Usar();
	};
	auto Enter=[&](const FKey& T)
	{
		FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(T,FModifierKeysState(),0,false,0,0));
		FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(T,FModifierKeysState(),0,false,0,0));
	};
	auto Retrato=[&](const TCHAR* N){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("APie/%s.png"),N),true,false); };
	// Abre una pantalla con E, le hace una foto y la cierra con Escape. Con Despegar pulsa Enter antes: sin el compañero no debe viajar.
	auto Ensayo=[&](const TArray<FVector>& Sitio,const TCHAR* N,bool Despegar)
	{
		const bool Hay=Puerto->Terminal.IsValid();
		if(Extra==0 && Hay){ Caminar(false); Extra=1; Abierta=Ahora; }
		else if(Extra==0 && Ir(Sitio,60)) Usar();
		else if(Extra==1 && Ahora-Abierta>1){ if(Despegar) Enter(EKeys::Enter); Extra=2; }
		else if(Extra==2 && Ahora-Abierta>1.6){ Retrato(N); Extra=3; }
		else if(Extra==3 && Ahora-Abierta>2.4){ Enter(EKeys::Escape); Extra=4; }
		else if(Extra==4 && Ahora-Abierta>3.4)
		{
			UE_LOG(LogTemp,Display,TEXT("RED_APIE %s ok=%d invitado=%d"),N,!Hay && !Jefe->SegundosViaje && !Jefe->EnPuerto,EsInvitado);
			if(Hay || Jefe->SegundosViaje || Jefe->EnPuerto) Fin(false);
			Extra=5; Abierta=0; Punto=0;
		}
		return Extra>=5;
	};
	// Sitios alrededor de la mesa del holograma, que se rodea para llegar a la pared.
	const FTransform TB=Base->GetActorTransform();
	// La rampa del puente va por el centro, entre dos barandas.
	const FVector Pared=Base->PosicionTerminal()-TB.TransformVectorNoScale(FVector(150,0,0)), Rampa0=Base->PosicionTerminal()-TB.TransformVectorNoScale(FVector(450,0,0));
	auto Mesa=[&](double X,double Y){ return Base->PosicionConsolaCentral()+TB.TransformVectorNoScale(FVector(X,Y,0)); };
	auto Mandos=[&](bool HaciaPuerto,const TCHAR* Nombre)
	{
		if(Paso==2 && Extra<5)
		{
			if(EsInvitado) Ensayo({Mesa(-300,-290),Mesa(120,-290),Rampa0,Pared},TEXT("mejoras_invitado"),false);
			else if(Extra>0 || !TodosDentro()) Ensayo({Mesa(-200,Lado)},TEXT("consola_sin_companero"),true);
			else { UE_LOG(LogTemp,Display,TEXT("RED_APIE consola_sin_companero ok=0 invitado=0")); Fin(false); }
			return;
		}
		if(Jefe->EnPuerto==HaciaPuerto && !Jefe->SegundosViaje){ Listo(Nombre); return; }
		// La E abre la consola con el rumbo ya elegido. Enter, como lo pulsaría el jugador, despega.
		if(Puerto->Terminal.IsValid())
		{
			if(!Abierta)
			{
				Abierta=Ahora;
				Caminar(false);
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("APie/consola_%d.png"),Paso),true,false);
			}
			else if(Ahora-Abierta>1.5)
			{
				Abierta=Ahora;
				Enter(EKeys::Enter);
			}
			return;
		}
		Abierta=0;
		const bool Llego=Ir(Paso==2 && EsInvitado ? TArray<FVector>{Rampa0,Mesa(120,-290),Mesa(-300,-290),Mesa(-280,Lado)} : TArray<FVector>{Mesa(-200,Lado)},60);
		// Solo el anfitrión manda; espera a que el compañero suba y, la primera vez, a que pruebe la terminal de la pared.
		if(!TodosDentro()) Juntos=Ahora;
		if(Llego && !EsInvitado && !Jefe->SegundosViaje && TodosDentro() && (Paso!=2 || Ahora-Juntos>14)) Usar();
	};
	auto Bajar=[&](uint8 Zona,const TCHAR* Nombre)
	{
		if(ZonaRed==Zona){ Listo(Nombre); return; }
		if(Ir({Base->PosicionEscotilla()+Base->GetActorTransform().TransformVectorNoScale(FVector(120,Lado,0))},60)) Usar();
	};
	if(Paso<100 && Ahora-Desde>70){ UE_LOG(LogTemp,Display,TEXT("RED_APIE_ATASCO invitado=%d paso=%d pos=%s zona=%d punto=%d ayuda=%s"),EsInvitado,Paso,*Pos.ToCompactString(),ZonaRed,Punto,*Ayuda); Fin(false); }
	switch(Paso)
	{
	case 0:
	{
		// Con uno solo ya están "todos" a bordo: se empieza cuando los dos tienen cuerpo.
		int32 Dos=0;
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) Dos+=It->Iniciado && IsValid(It->Cuerpo);
		if(Dos<2) Desde=Ahora;
		else if(Ahora-Desde>3) Listo(TEXT("inicio"));
		break;
	}
	case 1: Rampa(Mina->Nave(),{Mina->Nave()->GetActorTransform().TransformPosition(FVector(-2300,Lado,0))},TEXT("subir_en_veta")); break;
	case 2: Mandos(true,TEXT("viajar_a_puerto")); break;
	case 3: Bajar(2,TEXT("bajar_en_tienda")); break;
	case 4: Rampa(NaveMuelle,{EnTienda(-3050,-1500),EnTienda(-2900,Lado),EnTienda(-3050,-1500)},TEXT("subir_en_tienda")); break;
	case 5: Mandos(false,TEXT("volver_a_veta")); break;
	case 6: Bajar(0,TEXT("bajar_en_veta")); break;
	case 7: Fin(true); break;
	case 100: if(Ahora-Desde>(EsInvitado?3:8)){ Paso=101; GEngine->Exec(GetWorld(),TEXT("quit")); } break;
	}
}
#endif
