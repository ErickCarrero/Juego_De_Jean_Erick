// Parte de RedVeta.cpp. -RedQA -RedAPieQA -UserDir=<perfil>: los dos equipos suben, viajan y vuelven solo con W, E y Enter en la consola.
// El anfitrión entra andando por el portón; el invitado pulsa E a media rampa. Busca RED_APIE_FIN en los dos logs.
#if !UE_BUILD_SHIPPING
void AExploradorVeta::ProbarAPie()
{
	static const bool Activa=FParse::Param(FCommandLine::Get(),TEXT("RedAPieQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
	static int32 Paso=0,Punto=0,Pulsos=0;
	static double Desde=FPlatformTime::Seconds(),Tecla=0,Suelta=0,Abierta=0;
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
	auto Usar=[&](){ if(!Suelta && Ahora>Tecla){ Pulsar(EKeys::E,IE_Pressed); Suelta=Ahora+.1; Tecla=Ahora+1; ++Pulsos; UE_LOG(LogTemp,Display,TEXT("RED_APIE_E aviso=%s"),*Accion); } };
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
		if(Ir(Ruta,40) && EsInvitado) Usar();
	};
	auto Mandos=[&](bool HaciaPuerto,const TCHAR* Nombre)
	{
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
				FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::Enter,FModifierKeysState(),0,false,0,0));
				FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(EKeys::Enter,FModifierKeysState(),0,false,0,0));
			}
			return;
		}
		Abierta=0;
		const bool Llego=Ir({Base->PosicionConsolaCentral()+Base->GetActorTransform().TransformVectorNoScale(FVector(-200,Lado,0))},60);
		// Solo el anfitrión manda; espera a que el compañero suba.
		if(Llego && !EsInvitado && !Jefe->SegundosViaje && TodosDentro()) Usar();
	};
	auto Bajar=[&](uint8 Zona,const TCHAR* Nombre)
	{
		if(ZonaRed==Zona){ Listo(Nombre); return; }
		if(Ir({Base->PosicionEscotilla()+Base->GetActorTransform().TransformVectorNoScale(FVector(120,Lado,0))},60)) Usar();
	};
	if(Paso<100 && Ahora-Desde>70){ UE_LOG(LogTemp,Display,TEXT("RED_APIE_ATASCO invitado=%d paso=%d pos=%s zona=%d punto=%d ayuda=%s"),EsInvitado,Paso,*Pos.ToCompactString(),ZonaRed,Punto,*Ayuda); Fin(false); }
	switch(Paso)
	{
	case 0: if(Ahora-Desde>3) Listo(TEXT("inicio")); break;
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
