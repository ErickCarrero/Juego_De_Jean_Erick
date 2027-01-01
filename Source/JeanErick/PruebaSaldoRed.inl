// Parte de RedVeta.cpp. -RedQA -RedAPieQA -RedSaldoQA -UserDir=<perfil>: los dos equipos van a Saldo Final, usan lo del planeta, pelean con el
// Gerente, uno cae y reaparece, y vuelven por el puerto y por Nadir. El anfitrion coloca a los dos; el invitado pulsa E de verdad donde lo dejan.
// Busca SALDO_RED_FIN en los dos logs y compara las lineas SALDO_RED_VE. Fotos en Saved/SaldoRed.
#if !UE_BUILD_SHIPPING
bool AExploradorVeta::ProbarSaldoRed(float Hora)
{
	static const bool Activa=FParse::Param(FCommandLine::Get(),TEXT("RedSaldoQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
	if(!Activa) return false;
	static int32 Paso=0,Fallos=0,Fotos=0,Subidas=0;
	static float Desde=0,Lista=0,Llego=0,Suelta=0;
	static FVector Sitio=FVector::ZeroVector;
	static bool Pulsada=true;
	auto* PC=Cast<APlayerController>(GetOwner());
	auto* Jefe=Capitan();
	auto* S=Puerto.IsValid() ? Puerto->Saldo.Get() : nullptr;
	if(!PC || !Jefe || !IsValid(Cuerpo) || !Mina.IsValid() || !S || !GEngine->GameViewport) return true;
	auto* G=S->Estado();
	const FTransform T=S->GetActorTransform();
	const FVector Pos=Cuerpo->GetActorLocation();
	const bool EnSaldo=ZonaRed==0 && Jefe->PlanetaRed==ANaveBase::MundoSaldo && !Jefe->EnPuerto;
	auto Foto=[&](const TCHAR* N){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("SaldoRed/%s%02d_%s.png"),EsInvitado?TEXT("i"):TEXT("a"),Fotos++,N),true,false); };
	auto Tecla=[&](EInputEvent Ev){ PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),EKeys::E,Ev,Ev==IE_Pressed?1.f:0.f,false,FPlatformTime::Cycles64())); };
	if(Hora>Lista)
	{
		Lista=Hora+5;
		int32 N=0; AClienteSaldo* Gordo=nullptr;
		for(TActorIterator<AClienteSaldo> It(GetWorld());It;++It) { N+=It->EstaVivo(); if(It->Variante()==AClienteSaldo::Gerente) Gordo=*It; }
		UE_LOG(LogTemp,Display,TEXT("SALDO_RED_VE invitado=%d zona=%d planeta=%d puerto=%d clientes=%d fase=%d oferta=%d linternas=%d tarjetas=%d puerta=%d jefe=%.0f en %s vencido=%d yo=%s"),EsInvitado,ZonaRed,Jefe->PlanetaRed,Jefe->EnPuerto,N,
			G?G->Fase:-1,G?G->Oferta:-1,G?G->Linternas:-1,G?G->Tarjetas:-1,G?G->bPuerta:0,Gordo?Gordo->VidaActual():-1.f,Gordo?*T.InverseTransformPosition(Gordo->GetActorLocation()).ToCompactString():TEXT("-"),G?G->bJefeVencido:0,*T.InverseTransformPosition(Pos).ToCompactString());
		if(EsInvitado && EnSaldo) Foto(TEXT("ve"));
	}
	if(EsInvitado)
	{
		// Una E por cada sitio nuevo donde lo dejan, cuando ya lleva un momento quieto.
		if(Suelta>0 && Hora>Suelta) { Tecla(IE_Released); Suelta=0; }
		if(FVector::Dist(Pos,Sitio)>250) { Sitio=Pos; Llego=Hora; Pulsada=false; }
		if(EnSaldo && !Pulsada && Hora-Llego>1.4f && !AccionE.IsEmpty() && T.InverseTransformPosition(Pos).X>-3900)
		{
			Pulsada=true; Tecla(IE_Pressed); Suelta=Hora+.1f;
			UE_LOG(LogTemp,Display,TEXT("SALDO_RED_E %s"),*AccionE.Replace(TEXT("\n"),TEXT(" / ")));
		}
		static bool Antes=false;
		if(EnSaldo && !Antes) { ++Subidas; Desde=Hora; }
		Antes=EnSaldo;
		// Segunda noche, sin linterna: a oscuras en una tienda y luego sube la escalera con su propio movimiento, sin que el anfitrion lo devuelva.
		static int32 Sube=0; static float Inicio=0; static double Tope=0,Atras=0; static bool Bien=true;
		const FVector Yo=T.InverseTransformPosition(Pos);
		auto Dice=[&](const TCHAR* N,bool Ok,const FString& D){ Bien&=Ok; UE_LOG(LogTemp,Display,TEXT("SALDO_RED_QA %s ok=%d %s"),N,Ok,*D); };
		if(EnSaldo && Subidas>=2)
		{
			if(Sube==0 && FVector::Dist2D(Yo,FVector(-700,-2700,0))<150 && Hora-Llego>2)
			{
				float Min,Max; const FString X=S->ClaridadQA(Cuerpo,Min,Max);
				Dice(TEXT("invitado_a_oscuras"),Max<.03f,X); Foto(TEXT("a_oscuras")); Sube=1;
			}
			if(Sube==1 && FVector::Dist2D(Yo,FVector(-1120,-1080,0))<120 && Hora-Llego>1) { Sube=2; Inicio=Hora; Tope=Yo.X; }
			if(Sube==2)
			{
				const FVector Rumbo=T.TransformVectorNoScale(FVector::ForwardVector);
				PC->SetControlRotation(FRotator(-10,Rumbo.Rotation().Yaw,0));
				Cuerpo->AddMovementInput(Rumbo,1.f);
				Atras=FMath::Max(Atras,Tope-Yo.X); Tope=FMath::Max(Tope,Yo.X);
				if(Yo.X>60 || Hora-Inicio>6) { Dice(TEXT("invitado_sube_escalera"),Yo.X>60 && Yo.Z>550 && Atras<25,FString::Printf(TEXT("yo=%s atras=%.0f t=%.1f"),*Yo.ToCompactString(),Atras,Hora-Inicio)); Foto(TEXT("arriba")); Sube=3; }
			}
		}
		if(Subidas>=2 && Hora-Desde>(Sube==3 ? 5 : 30) && Paso<100)
		{
			Paso=100; Desde=Hora;
			UE_LOG(LogTemp,Display,TEXT("SALDO_RED_FIN ok=%d invitado=1 linternas=%d estrella=%d puerta=%d"),Bien && Sube==3 && G && !G->bPuerta && !G->bJefeVencido && G->bEstrella,G?G->Linternas:-1,G?G->bEstrella:0,G?G->bPuerta:0);
		}
		if(Paso==100 && Hora-Desde>6) { Paso=101; GEngine->Exec(GetWorld(),TEXT("quit")); }
		return true;
	}
	AExploradorVeta* Otro=nullptr;
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->EsInvitado && It->Iniciado && IsValid(It->Cuerpo)) Otro=*It;
	if(Paso<100 && (!Otro || !G)) { if(Paso==0) Desde=Hora; else if(Hora-Desde>30) { UE_LOG(LogTemp,Display,TEXT("SALDO_RED_FIN ok=0 invitado=0 paso=%d sin_companero"),Paso); Paso=100; Desde=Hora; } return true; }
	const float Reloj=Hora-Desde;
	auto Nota=[&](const TCHAR* N,bool Ok,const FString& D=FString()){ Fallos+=!Ok; UE_LOG(LogTemp,Display,TEXT("SALDO_RED_QA %s ok=%d %s"),N,Ok,*D); };
	auto Sigue=[&](){ ++Paso; Desde=Hora; };
	auto Pon=[&](AExploradorVeta* Q,const FVector& L,float Yaw)
	{
		Q->Desconfiar();
		if(!Q->Cuerpo->TeleportTo(L,FRotator(0,Yaw,0))) UE_LOG(LogTemp,Display,TEXT("SALDO_RED_SITIO ocupado %s"),*L.ToCompactString());
		Q->Cuerpo->GetCharacterMovement()->StopMovementImmediately();
		if(auto* P2=Cast<APlayerController>(Q->GetOwner())) P2->ClientSetRotation(FRotator(-6,Yaw,0));
	};
	auto En=[&](AExploradorVeta* Q,const FVector& L,float Yaw){ Pon(Q,T.TransformPosition(L+FVector(0,0,102)),Yaw); };
	auto* Base=Puerto->Base.Get();
	auto Subir=[&](){ const auto* A=Suelo(); for(auto* Q:{this,Otro}) { Pon(Q,A->PosicionRampa()+FVector(155,Q==Otro?-205:-45,115),0); Q->ProximaPuerta=0; Q->Cruzar(0,false); } };
	auto Bajar=[&](){ for(auto* Q:{this,Otro}) { Pon(Q,Base->PosicionEscotilla()+Base->GetActorTransform().TransformVectorNoScale(FVector(120,Q==Otro?-70:70,0))+FVector(0,0,100),0); Q->ProximaPuerta=0; Q->Cruzar(1,false); } };
	auto Volar=[&](uint8 Destino,const TCHAR* N){ Pon(this,Base->PosicionConsolaCentral()+FVector(-210,85,100),0); Llegada=0; Cruzar(1,true,Destino); Nota(N,SegundosViaje>0,FString::Printf(TEXT("zonas=%d,%d"),ZonaRed,Otro->ZonaRed)); };
	auto Dano=[&](AEnemigoJE* E,float C){ FInfoDanoJE I; I.Cantidad=C; I.Origen=Pos; I.Causante=Cuerpo; E->RecibirDanoJE(I); };
	auto Curar=[&](){ for(auto* Q:{this,Otro}) if(auto* K=Q->Cuerpo->FindComponentByClass<UKitFilo>(); K && !K->EstaMuerto() && K->VidaActual()<K->VidaMaxima()*.6f) K->FijarVida(K->VidaMaxima()); };
	if(Otro && Paso!=15 && Paso!=16) Curar(); // al final el invitado ya se ha ido
	static int32 Cuenta=0; static TWeakObjectPtr<AClienteSaldo> Gran;
	if(Paso<100 && Reloj>60) { Nota(TEXT("tiempo"),false,FString::FromInt(Paso)); Paso=99; }
	switch(Paso)
	{
	case 0: if(Reloj>4) { Subir(); Sigue(); } break;
	case 1: if(Reloj>1.5f) { Volar(ANaveBase::MundoSaldo,TEXT("nadir_a_saldo")); Sigue(); } break;
	case 2: if(Reloj>5) { Nota(TEXT("en_orbita"),!EnPuerto && PlanetaRed==ANaveBase::MundoSaldo); Bajar(); S->ForzarQA(3); Sigue(); } break;
	case 3: if(Reloj<3) break;
		Nota(TEXT("bajan"),ZonaRed==0 && Otro->ZonaRed==0 && S->Contiene(Pos) && S->Contiene(Otro->Cuerpo->GetActorLocation()),T.InverseTransformPosition(Pos).ToCompactString());
		Foto(TEXT("llegada"));
		En(Otro,FVector(-1290,-560,0),0); En(this,FVector(-1900,490,0),90); Creditos.X=100; Sigue(); break;
	case 4: if(Reloj<3.5f) break;
		Nota(TEXT("linterna_invitado"),(G->Linternas&2)!=0);
		UltimaOperacion=-2; Operar(Patrulla::Mecanismo,nullptr);
		Nota(TEXT("linterna_comprada"),(G->Linternas&1) && Creditos.X==65,FString::FromInt(Creditos.X)); Sigue(); break;
	case 5: if(Reloj<1) break; En(this,FVector(-700,-2620,0),180); En(Otro,FVector(-700,-2820,0),180); Sigue(); break;
	case 6: if(Reloj<2.5f) break; Foto(TEXT("tienda_dos_linternas"));
		En(Otro,FVector(200,-900,0),0); Cuenta=Bodega; S->SoltarBotin(SaldoJE::Etiquetadora,T.TransformPosition(FVector(250,-900,60)),false); Sigue(); break;
	case 7: if(Reloj<3.5f) break;
		Nota(TEXT("invitado_recoge"),Otro->EnMano.IsValid());
		Otro->UltimaOperacion=-2; Pon(Otro,S->PosicionRampa()+FVector(155,-125,115),0); Otro->Operar(Patrulla::Extraer,nullptr); Sigue(); break;
	case 8: if(Reloj<1.5f) break;
		Nota(TEXT("invitado_extrae"),Bodega==Cuenta+1 && !Otro->EnMano.IsValid(),FString::Printf(TEXT("bodega=%d valor=%d"),Bodega,PorVender.Y));
		En(this,FVector(200,-1150,0),-90); En(Otro,FVector(60,-1150,0),-90); S->ForzarQA(11); S->ForzarQA(2); Sigue(); break;
	case 9: if(Reloj<9) break; Foto(TEXT("estampida")); S->ForzarQA(1); En(Otro,FVector(1800,0,0),0); En(this,FVector(1600,200,0),0); Sigue(); break;
	case 10: if(Reloj<5) break;
		Nota(TEXT("invitado_abre_puerta"),G->bPuerta);
		for(TActorIterator<AClienteSaldo> It(GetWorld());It;++It) if(It->Variante()==AClienteSaldo::Gerente) Gran=*It;
		Nota(TEXT("gerente"),Gran.IsValid());
		if(!Gran.IsValid()) { Paso=99; break; }
		En(this,FVector(5700,-200,-450),0); En(Otro,FVector(5700,200,-450),0); Sigue(); break;
	case 11: if(Reloj<9) break; Foto(TEXT("gerente")); if(Gran.IsValid()) Dano(Gran.Get(),Gran->VidaActual()-Gran->VidaMaxima()*.55f); Sigue(); break;
	case 12: if(Reloj<9) break; Foto(TEXT("gerente_cintas")); Nota(TEXT("cintas"),G->bCintas); if(Gran.IsValid()) Dano(Gran.Get(),Gran->VidaActual()-Gran->VidaMaxima()*.2f); Sigue(); break;
	case 13: if(Reloj<14) break; Foto(TEXT("gerente_cierre")); Nota(TEXT("cierre"),G->Cierre>0,FString::FromInt(G->Cierre)); if(Gran.IsValid()) Dano(Gran.Get(),99999); Sigue(); break;
	case 14: if(Reloj<2.5f) break; Nota(TEXT("gerente_vencido"),G->bJefeVencido);
		if(auto* K=Otro->Cuerpo->FindComponentByClass<UKitFilo>()) { K->Morir(); Otro->Salud=0; } Sigue(); break;
	case 15: if(Reloj<14) break;
	{
		auto* K=Otro->Cuerpo->FindComponentByClass<UKitFilo>();
		Nota(TEXT("invitado_reaparece"),K && !K->EstaMuerto() && Otro->ZonaRed==0 && S->Contiene(Otro->Cuerpo->GetActorLocation()),T.InverseTransformPosition(Otro->Cuerpo->GetActorLocation()).ToCompactString());
		Sigue(); break;
	}
	case 16: if(Reloj<1) break; Subir(); Sigue(); break;
	case 17: if(Reloj<1.5f) break; Volar(ANaveBase::MundoPuerto,TEXT("saldo_a_puerto")); Sigue(); break;
	case 18: if(Reloj<5) break; Nota(TEXT("en_puerto"),EnPuerto && !SegundosViaje); Bajar(); Sigue(); break;
	case 19: if(Reloj<2.5f) break; Nota(TEXT("en_tienda"),ZonaRed==2 && Otro->ZonaRed==2);
		{ Foto(TEXT("tienda")); const int32 C0=Creditos.Y; Pon(Otro,Puerto->PosicionVentas()+FVector(-120,0,100),0); Otro->UltimaOperacion=-2; Otro->Operar(Patrulla::Vender,nullptr); Nota(TEXT("invitado_vende"),Creditos.Y>C0,FString::FromInt(Creditos.Y-C0)); }
		Sigue(); break;
	case 20: if(Reloj<1.5f) break; for(auto* Q:{this,Otro}) { Pon(Q,Puerto->PosicionPuertaNave()+FVector(0,Q==Otro?-70:70,100),0); Q->ProximaPuerta=0; Q->Cruzar(2,false); } Sigue(); break;
	case 21: if(Reloj<1.5f) break; Volar(ANaveBase::MundoMinas,TEXT("puerto_a_nadir")); Sigue(); break;
	case 22: if(Reloj<5) break; Bajar(); Sigue(); break;
	case 23: if(Reloj<2.5f) break; Nota(TEXT("en_nadir"),ZonaRed==0 && Otro->ZonaRed==0 && Mina->Contiene(Pos) && Mina->Contiene(Otro->Cuerpo->GetActorLocation())); Foto(TEXT("nadir")); Subir(); Sigue(); break;
	case 24: if(Reloj<1.5f) break; Volar(ANaveBase::MundoSaldo,TEXT("nadir_a_saldo_2")); Sigue(); break;
	case 25: if(Reloj<5) break; Bajar(); Sigue(); break;
	case 26: if(Reloj<3) break; Nota(TEXT("segunda_noche"),ZonaRed==0 && Otro->ZonaRed==0 && G->Linternas==0 && !G->bPuerta && !G->bJefeVencido && S->Vivos()>25,FString::FromInt(S->Vivos())); Foto(TEXT("segunda"));
		AEnemigoJE::bTodosQuietos=true; En(Otro,FVector(-700,-2700,0),180); Sigue(); break;
	case 27: if(Reloj<5) break;
	{
		float Min,Max; const FString X=S->ClaridadQA(Otro->Cuerpo,Min,Max);
		Nota(TEXT("ve_invitado_a_oscuras"),Max<.03f,X);
		En(Otro,FVector(-1120,-1080,0),0); Sigue(); break;
	}
	case 28: if(Reloj<7) break;
	{
		const FVector L=T.InverseTransformPosition(Otro->Cuerpo->GetActorLocation());
		Nota(TEXT("ve_invitado_arriba"),L.X>0 && L.Z>550,L.ToCompactString()); AEnemigoJE::bTodosQuietos=false; Paso=99; break;
	}
	case 99: UE_LOG(LogTemp,Display,TEXT("SALDO_RED_FIN ok=%d invitado=0 fallos=%d"),Fallos==0,Fallos); Paso=100; Desde=Hora; break;
	case 100: if(Reloj>16) { Paso=101; GEngine->Exec(GetWorld(),TEXT("quit")); } break;
	}
	return true;
}
#endif
