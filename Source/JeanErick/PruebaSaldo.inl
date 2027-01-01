// Vuelta completa a Saldo Final. Parte de NaveTiendaBlockout.cpp.
#if !UE_BUILD_SHIPPING
// -SinMenu -PruebaSaldo -UserDir=<perfil nuevo>: despega hacia Ganga, revisa el plano, fotografia el centro comercial con y sin
// linterna, prueba maniquies, ofertas, linterna, cajas, televisor, olla, captura, carro, almacen, Gerente y montacargas, vuelve,
// vende y baja otra vez. Fotos en Saved/Saldo. Busca SALDO_QA y SALDO_FIN ok=1. Con -SoloFotos termina tras las fotos.
// Con -Recorrido, en su lugar: anda de verdad, sin saltar de un sitio a otro, por rampa, escaleras y segundo piso, y empuja puerta y muebles.
// Con -Elenco, en su lugar: los cinco personajes a oscuras, con linterna y bajo una lampara que parpadea, y una muerte.
void ANaveTiendaBlockout::PrepararSaldoQA()
{
	const FString Cmd=FCommandLine::Get();
	if(!FParse::Param(*Cmd,TEXT("PruebaSaldo")) || !Cmd.Contains(TEXT("-UserDir="))) return;
	struct FEstado { int32 Paso=0,Fallos=0,Sub=0,N=0,M=0; double Desde=FPlatformTime::Seconds(),Aux=0; float Vida=0; FVector P0=FVector::ZeroVector; TWeakObjectPtr<AClienteSaldo> C; double Ms=0,Peor=0; int32 Cuadros=0; bool bSube=false; };
	auto E=MakeShared<FEstado>();
	TWeakObjectPtr<ANaveTiendaBlockout> Yo(this);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Yo,E](float)
	{
		auto* T=Yo.Get();
		auto* PC=T ? T->GetWorld()->GetFirstPlayerController() : nullptr;
		APawn* P=PC ? PC->GetPawn() : nullptr;
		if(!P || !T->Base.IsValid() || !T->Saldo.IsValid() || !T->Viaje.IsValid()) return T!=nullptr;
		APlanetaSaldo* S=T->Saldo.Get();
		AEstadoSaldo* G=S->Estado();
		auto* K=P->FindComponentByClass<UKitFilo>();
		const double Ahora=FPlatformTime::Seconds(),Reloj=Ahora-E->Desde;
		const int32 Mundo=T->Base->MundoActual();
		const FTransform M=S->GetActorTransform();
		if(K && !K->EstaMuerto() && K->VidaActual()<K->VidaMaxima()*.6f) K->FijarVida(K->VidaMaxima());
		auto Nota=[&](const TCHAR* N,bool Ok,const FString& Detalle=FString())
		{
			if(!Ok) ++E->Fallos;
			UE_LOG(LogTemp,Display,TEXT("SALDO_QA %s ok=%d %s"),N,Ok,*Detalle);
		};
		auto Sigue=[&](){ ++E->Paso; E->Desde=Ahora; E->Sub=0; };
		auto Fin=[&](const TCHAR* Donde)
		{
			UE_LOG(LogTemp,Display,TEXT("SALDO_FIN ok=%d fallos=%d paso=%s"),E->Fallos==0,E->Fallos,Donde);
			E->Paso=100; E->Desde=Ahora;
		};
		auto Foto=[&](const FString& N){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Saldo")/(N+TEXT(".png")),true,false); };
		auto Pon=[&](const FVector& L,float Giro,float Cab=-6)
		{
			const bool Si=P->TeleportTo(M.TransformPosition(L+FVector(0,0,P->GetSimpleCollisionHalfHeight()+6)),FRotator(0,Giro,0));
			PC->SetControlRotation(FRotator(Cab,Giro,0));
			return Si;
		};
		auto Usa=[&](){ FString A; int32 D=T->Creditos; const bool Si=S->Usar(P,true,A,T->Cargada,0,D); T->Creditos=D; UE_LOG(LogTemp,Display,TEXT("SALDO_USA %d %s"),Si,*IdiomaJE::Tr(A)); return Si; };
		auto EnNave=[&](){ return FVector::Dist(P->GetActorLocation(),T->Base->GetActorLocation())<2000; };
		auto Suelta=[&](){ if(T->Cargada.IsValid()) { T->Cargada->Destroy(); T->Cargada.Reset(); } };
		auto Local=[&](const AActor* A){ return M.InverseTransformPosition(A->GetActorLocation()); };
		if(E->Paso>=3 && E->Paso<20) { const double Ms=FApp::GetDeltaTime()*1000; E->Ms+=Ms; ++E->Cuadros; if(Reloj>1) E->Peor=FMath::Max(E->Peor,Ms); }
		if(E->Paso<100 && Reloj>110){ Nota(TEXT("tiempo"),false,FString::Printf(TEXT("paso=%d sub=%d"),E->Paso,E->Sub)); Fin(TEXT("tiempo")); }
		struct FVista { const TCHAR* N; float X,Y,Z,G; };
		static const FVista Vistas[]={{TEXT("01_llegada"),-4345,205,0,0},{TEXT("02_estacionamiento"),-6900,1500,0,-20},{TEXT("03_entrada"),-2700,0,0,0},{TEXT("04_plaza"),-1500,300,0,-15},
			{TEXT("05_pasillo_moda"),200,-1900,0,-90},{TEXT("06_pasillo_moda_fondo"),200,-5200,0,-90},{TEXT("07_tienda_trajes"),-700,-2700,0,180},{TEXT("08_tienda_electronica"),1250,-4500,0,0},
			{TEXT("09_gran_armario"),300,-7600,0,-60},{TEXT("10_pasillo_comidas"),200,2300,0,90},{TEXT("11_patio"),300,5600,0,60},{TEXT("12_super"),300,8700,0,60},{TEXT("13_puerta_almacen"),1100,0,0,0},{TEXT("14_almacen"),4300,0,-450,0},{TEXT("15_arena"),5200,-900,-450,25}};
		float CMin=1,CMax=1;
		auto Claro=[&](const TCHAR* N){ const FString X=APlanetaSaldo::ClaridadQA(P,CMin,CMax); Nota(N,CMin>.99f && CMax<1.01f,X); };
		switch(E->Paso)
		{
		case 0: if(Reloj<5) break;
			S->AuditarQA();
			T->Viajar(PC,P,true); Sigue(); break;
		case 1: if(Reloj<1) break;
		{
			FString Msg; const bool Si=T->Despegar(ANaveBase::MundoSaldo,Msg);
			Nota(TEXT("despegue"),Si,Msg); Sigue(); break;
		}
		case 2: if(T->Viajando() || Mundo!=ANaveBase::MundoSaldo || Reloj<2) { if(E->Sub==0 && Reloj>7) { E->Sub=1; Foto(TEXT("00_aterrizaje")); } if(E->Sub==1 && Reloj>9.4) { E->Sub=2; Foto(TEXT("00_posada")); } break; }
			Nota(TEXT("llegada"),!EnNave() && S->Contiene(P->GetActorLocation()) && G!=nullptr,Local(P).ToCompactString());
			S->ForzarQA(3);
			Sigue(); break;
		case 3: if(Reloj<4) break;
			Nota(TEXT("reparto"),S->RecursosVeta.Num()>30 && S->Vivos()>25,FString::Printf(TEXT("recursos=%d clientes=%d"),S->RecursosVeta.Num(),S->Vivos()));
			Nota(TEXT("a_oscuras"),G->Linternas==0);
			if(FParse::Param(FCommandLine::Get(),TEXT("Recorrido"))) { S->ForzarQA(0); AEnemigoJE::bTodosQuietos=true; E->Paso=40; E->Desde=Ahora; E->N=E->M=0; break; }
			if(FParse::Param(FCommandLine::Get(),TEXT("Elenco"))) { E->Paso=30; E->Desde=Ahora; E->N=E->M=0; E->Vida=9.f; break; }
			Sigue(); break;
		// Fotos: primero sin linterna y luego con ella.
		case 4: case 5:
		{
			if(E->Sub>=int32(UE_ARRAY_COUNT(Vistas))) { if(E->Paso==4) S->ForzarQA(0); Sigue(); break; }
			const auto& V=Vistas[E->Sub];
			const double Tramo=Reloj-E->Sub*2.4;
			if(Tramo>=0 && E->M!=E->Sub*2+1) { E->M=E->Sub*2+1; Pon(FVector(V.X,V.Y,V.Z),V.G); }
			if(Tramo>1.7 && E->M==E->Sub*2+1) { E->M=0; Foto(FString(V.N)+(E->Paso==4?TEXT("_a"):TEXT("_b"))); ++E->Sub; }
			break;
		}
		case 6:
			Nota(TEXT("fotos"),true,FString::Printf(TEXT("ms=%.1f peor=%.1f"),E->Ms/FMath::Max(1,E->Cuadros),E->Peor));
			if(FParse::Param(FCommandLine::Get(),TEXT("SoloFotos"))) { Fin(TEXT("fotos")); break; }
			Sigue(); break;
		// Maniqui: quieto si lo miro, se acerca si le doy la espalda.
		case 7:
			if(E->Sub==0)
			{
				double Mejor=1e12;
				for(const auto& C:S->ListaQA()) if(C.IsValid() && C->Variante()==AClienteSaldo::Maniqui)
					if(const double D=FVector::Dist2D(Local(C.Get()),FVector(300,-8450,0)); D<Mejor) { Mejor=D; E->C=C; }
				if(!E->C.IsValid()) { Nota(TEXT("maniqui"),false); Sigue(); break; }
				E->P0=E->C->GetActorLocation();
				const FVector L=Local(E->C.Get());
				Pon(L+FVector(0,650,0),-90); // delante, mirandolo
				E->Sub=1; break;
			}
			if(E->Sub==1 && Reloj>3) { E->Vida=FVector::Dist2D(E->C->GetActorLocation(),E->P0); Foto(TEXT("20_maniqui_mirado")); PC->SetControlRotation(FRotator(-4,90,0)); E->Sub=2; }
			if(E->Sub==2 && Reloj>5.5)
			{
				const float D=FVector::Dist2D(E->C->GetActorLocation(),E->P0);
				PC->SetControlRotation((E->C->GetActorLocation()-P->GetActorLocation()).Rotation());
				Nota(TEXT("maniqui"),E->Vida<5 && D>120,FString::Printf(TEXT("mirado=%.0f sin_mirar=%.0f"),E->Vida,D));
				E->Sub=3;
			}
			if(E->Sub==3 && Reloj>6.3) { Foto(TEXT("21_maniqui_acercado")); E->Sub=4; }
			if(E->Sub==4 && Reloj>7) { FInfoDanoJE I; I.Cantidad=9999; I.Origen=P->GetActorLocation(); I.Causante=P; E->C->RecibirDanoJE(I); E->Sub=5; }
			if(E->Sub==5 && Reloj>8.2) { Foto(TEXT("22_maniqui_caido")); Nota(TEXT("maniqui_muere"),!E->C->EstaVivo()); Sigue(); }
			break;
		// Cliente de cerca.
		case 8:
			if(E->Sub==0)
			{
				const int32 Tipos[]={AClienteSaldo::Comprador,AClienteSaldo::Carrito,AClienteSaldo::Promotora,AClienteSaldo::Acaparador,AClienteSaldo::Guardia};
				if(E->N>=5) { E->N=0; Sigue(); break; }
				E->C.Reset();
				for(const auto& C:S->ListaQA()) if(C.IsValid() && C->EstaVivo() && C->Variante()==Tipos[E->N] && Local(C.Get()).X>-2300) { E->C=C; break; }
				if(!E->C.IsValid()) { Nota(TEXT("cliente"),false,FString::FromInt(E->N)); ++E->N; break; }
				Pon(FVector(-600,-900,0),0);
				E->C->SetActorLocation(M.TransformPosition(FVector(-140,-900,3))); E->C->SetActorRotation((P->GetActorLocation()-E->C->GetActorLocation()).GetSafeNormal2D().Rotation()); // de cara: de espaldas no lo veria
				E->Vida=K->GolpesRecibidos; E->Aux=Ahora; E->Sub=1; break;
			}
			if(E->Sub==1 && E->C.IsValid()) PC->SetControlRotation((E->C->GetActorLocation()+FVector(0,0,60)-P->GetActorLocation()).Rotation());
			if(E->Sub==1 && Ahora-E->Aux>1.1) { Foto(FString::Printf(TEXT("30_cliente%d"),E->N)); E->Sub=2; }
			if(E->Sub==2 && Ahora-E->Aux>(K->GolpesRecibidos>E->Vida ? 5 : 9)) { Foto(FString::Printf(TEXT("31_cliente%d"),E->N)); Nota(TEXT("cliente_pega"),K->GolpesRecibidos>E->Vida,FString::Printf(TEXT("tipo=%d golpes=%d"),E->N,int32(K->GolpesRecibidos-E->Vida))); E->Sub=3; }
			if(E->Sub==3 && Ahora-E->Aux>5.6) { if(E->C.IsValid()) { FInfoDanoJE I; I.Cantidad=9999; I.Origen=P->GetActorLocation(); I.Causante=P; E->C->RecibirDanoJE(I); if(E->C->EstaVivo()) E->C->RecibirDanoJE(I); } E->Sub=4; }
			if(E->Sub==4 && Ahora-E->Aux>7) { ++E->N; E->Sub=0; }
			break;
		// Oferta: la horda corre hacia la tienda anunciada.
		case 9:
		{
			// Por cliente: lo que le queda de camino, que hace y a que velocidad va desde la marca anterior.
			static TMap<uint32,FVector> Antes; static double Marca=0;
			auto Horda=[&](const TCHAR* Cuando)
			{
				int32 Nodo=INDEX_NONE; FVector D; if(!S->DestinoHorda(Nodo,D)) { Nodo=INDEX_NONE; }
				int32 Atascados=0;
				for(const auto& C:S->ListaQA())
				{
					if(!C.IsValid() || !C->EstaVivo() || (C->Variante()!=AClienteSaldo::Comprador && C->Variante()!=AClienteSaldo::Carrito)) continue;
					const FVector A=C->GetActorLocation(); const FVector* V=Antes.Find(C->GetUniqueID());
					const float Vel=V && Ahora>Marca ? FVector::Dist2D(A,*V)/(Ahora-Marca) : -1.f;
					float Ruta=-1.f;
					if(Nodo!=INDEX_NONE)
					{
						int32 N=S->NodoCercano(A); Ruta=FVector::Dist2D(A,S->Nodo(N));
						for(int32 i=0;i<64 && N!=Nodo;++i) { const int32 Otro=S->SiguienteNodo(N,Nodo); if(Otro==INDEX_NONE) { Ruta=-2.f; break; } Ruta+=FVector::Dist2D(S->Nodo(N),S->Nodo(Otro)); N=Otro; }
						if(Ruta>=0) Ruta+=FVector::Dist2D(S->Nodo(Nodo),D);
					}
					const bool Llego=Nodo!=INDEX_NONE && FVector::Dist2D(A,D)<1500, Quieto=Vel>=0 && Vel<30 && !Llego && !C->Ocupado() && Nodo!=INDEX_NONE;
					Atascados+=Quieto;
					UE_LOG(LogTemp,Display,TEXT("SALDO_HORDA %s id=%u tipo=%d ruta=%.0f vel=%.0f estado=%s"),Cuando,C->GetUniqueID(),C->Variante(),Ruta,Vel,C->ApuntaA(P) ? TEXT("persigue") : C->Ocupado() ? TEXT("rastro") : Llego ? TEXT("llego") : Quieto ? TEXT("atascado") : TEXT("viaja"));
				}
				Antes.Reset(); for(const auto& C:S->ListaQA()) if(C.IsValid()) Antes.Add(C->GetUniqueID(),C->GetActorLocation());
				Marca=Ahora; return Atascados;
			};
			if(E->Sub==0) { Pon(FVector(-1290,-560,0),-36); S->ForzarQA(10+1); // a un lado: en la boca del pasillo la horda se para a pelear con el
				E->Sub=1; break; }
			if(E->Sub==1 && Reloj>1.5) { Foto(TEXT("40_oferta_anuncio")); S->ForzarQA(2); Horda(TEXT("sale")); E->Sub=2; break; }
			if(E->Sub==2 && Reloj>12) { Foto(TEXT("41_estampida")); Horda(TEXT("12s")); E->Sub=3; }
			if(E->Sub==3 && Reloj>32) { Horda(TEXT("32s")); E->Sub=4; }
			if(E->Sub==4 && Reloj>34)
			{
				int32 Hay=0,Total=0,Nodo=0,Peleando=0; FVector D; const bool Si=S->DestinoHorda(Nodo,D);
				for(const auto& C:S->ListaQA()) if(C.IsValid() && C->EstaVivo() && (C->Variante()==AClienteSaldo::Comprador || C->Variante()==AClienteSaldo::Carrito)) { ++Total; Peleando+=C->Ocupado(); if(FVector::Dist2D(C->GetActorLocation(),D)<1500) ++Hay; }
				Nota(TEXT("estampida"),Si && Hay*2>=Total,FString::Printf(TEXT("en_tienda=%d de=%d peleando=%d atascados=%d"),Hay,Total,Peleando,Horda(TEXT("34s"))));
				Foto(TEXT("42_estampida_tienda"));
				Sigue();
			}
			break;
		}
		case 10: if(Reloj<8) break;
			Nota(TEXT("oferta_termina"),G->Fase==0,FString::Printf(TEXT("fase=%d resta=%d"),G->Fase,G->Resta));
			S->ForzarQA(3);
			// Linterna del suelo, compra, caja, television, tarjetas y olla con la misma E del juego.
			G->Linternas=0;
			Pon(FVector(-1290,-560,0),0); Usa(); Nota(TEXT("linterna_suelo"),(G->Linternas&1) && G->Recogidas==1);
			G->Linternas=0; { const int32 C0=T->Creditos; T->Creditos=100; Pon(FVector(-1900,490,0),90); Usa(); Nota(TEXT("linterna_compra"),(G->Linternas&1) && T->Creditos==65,FString::FromInt(T->Creditos)); T->Creditos=C0; }
			{ const int32 C0=T->Creditos; Pon(FVector(-1100,-2260,0),180); Usa(); Nota(TEXT("caja"),T->Creditos>C0 && G->Cajas==1,FString::FromInt(T->Creditos-C0)); }
			Pon(FVector(1800,-4500,0),0); Usa(); Nota(TEXT("tele_con_alarma"),T->Cargada.IsValid() && !G->bEstrella && G->Alarma>0);
			Sigue(); break;
		case 11: if(Reloj<1.3) break;
			Foto(TEXT("50_televisor")); Sigue(); break;
		case 12: if(Reloj<.5) break;
			Nota(TEXT("tele_pesa"),T->Cargada.IsValid() && T->Cargada->Valor==220);
			Suelta();
			for(int32 I=0;I<2;++I) { Pon(I?FVector(1500,9950,0):FVector(1980,-9430,0),I?90:-90); Usa(); }
			Nota(TEXT("tarjetas"),G->Tarjetas==3,FString::FromInt(G->Tarjetas));
			for(int32 I=0;I<2;++I) { Pon(FVector(1750,6500,0),0); T->Cargada=S->SoltarBotin(I?SaldoJE::Lata:SaldoJE::Espora,P->GetActorLocation(),false); if(T->Cargada.IsValid()) T->Cargada->Recoger(P); Usa(); }
			Nota(TEXT("olla"),G->Coccion>0 && !T->Cargada.IsValid(),FString::FromInt(G->Coccion));
			E->N=0; for(const auto& R:S->RecursosVeta) if(R.IsValid() && R->Nombre==TEXT("Combo familiar")) ++E->N;
			Sigue(); break;
		case 13: if(Reloj<7.5) break;
		{
			int32 N=0; for(const auto& R:S->RecursosVeta) if(R.IsValid() && R->Nombre==TEXT("Combo familiar")) ++N;
			Nota(TEXT("plato"),N==E->N+1); Foto(TEXT("51_cocina"));
			// Captura: la misma jaula que en Nadir.
			for(const auto& C:S->ListaQA()) if(C.IsValid() && C->EstaVivo() && C->Variante()==AClienteSaldo::Comprador)
			{
				auto* J=AMuestraVendible::Capturable(C.Get()) ? AMuestraVendible::CrearVeta(C.Get(),P->GetActorLocation(),true) : nullptr;
				Nota(TEXT("jaula"),J && J->Valor==210,J ? J->Nombre : FString());
				if(J) { C->Destroy(); J->Recoger(P); T->Cargada=J; }
				break;
			}
			E->N=0; Sigue(); break;
		}
		case 14: if(Reloj<1) break;
			if(E->Sub==0) { Foto(TEXT("52_jaula")); E->Sub=1; E->Desde=Ahora; break; }
			if(auto* Carro=S->Carretilla.Get())
			{
				const bool Va=T->Cargada.IsValid() && Carro->Guardar(T->Cargada.Get());
				if(Va) T->Cargada.Reset();
				Nota(TEXT("carro"),Va && S->CargaPendiente()==1);
				Pon(Local(Carro)+FVector(-190,0,-45),0);
			}
			Sigue(); break;
		case 15: if(Reloj<.8) break;
			// El mango se agarra con los pies ya en el suelo, un momento despues de colocarse.
			if(auto* Carro=S->Carretilla.Get())
			{
				if(E->Sub==0) { Nota(TEXT("empuja"),Carro->Agarrar(P)); E->Sub=1; break; }
				if(Reloj<1.4) break;
				Foto(TEXT("53_carro")); Carro->Soltar();
			}
			Sigue(); break;
		case 16: if(Reloj<.6) break;
			Pon(FVector(1800,0,0),0); Usa(); Nota(TEXT("puerta"),G->bPuerta); Sigue(); break;
		case 17: if(Reloj<4) break;
			Foto(TEXT("60_puerta_abierta"));
			E->C.Reset(); for(const auto& C:S->ListaQA()) if(C.IsValid() && C->Variante()==AClienteSaldo::Gerente) E->C=C;
			Nota(TEXT("gerente"),E->C.IsValid());
			if(!E->C.IsValid()) { Fin(TEXT("gerente")); break; }
			Pon(FVector(5700,0,-450),0); E->P0=E->C->GetActorLocation(); E->N=0; Sigue(); break;
		// Pelea: baja la vida por tramos y fotografia cada fase.
		case 18:
		{
			if(!E->C.IsValid()) { Fin(TEXT("gerente_perdido")); break; }
			const FVector D=E->C->GetActorLocation()+FVector(0,0,140)-P->GetActorLocation();
			PC->SetControlRotation(D.Rotation());
			if(E->C->AvisoRestante()>0 && E->C->AvisoRestante()<.35f && Ahora-E->Aux>1.2 && E->N<14) { E->Aux=Ahora; Foto(FString::Printf(TEXT("61_gerente_%02d"),E->N++)); }
			const float Meta=Reloj>62 ? 0.f : Reloj>32 ? .25f : Reloj>16 ? .6f : 1.f;
			if(E->C->EstaVivo() && E->C->VidaActual()/E->C->VidaMaxima()>Meta+.02f)
			{
				FInfoDanoJE I; I.Cantidad=FMath::Max(1.f,E->C->VidaActual()-Meta*E->C->VidaMaxima()+1); I.Origen=P->GetActorLocation(); I.Causante=P; E->C->RecibirDanoJE(I);
			}
			if(E->Sub==0 && Reloj>17) { Nota(TEXT("fase_cintas"),G->bCintas); E->Sub=1; }
			if(E->Sub==1 && Reloj>48) { Nota(TEXT("fase_cierre"),G->Cierre>10,FString::FromInt(G->Cierre)); Foto(TEXT("62_cierre")); E->Sub=2; }
			if(Reloj>63) { Nota(TEXT("gerente_vencido"),G->bJefeVencido && !G->bCintas && G->Cierre==0); Foto(TEXT("63_gerente_cae")); Sigue(); }
			break;
		}
		case 19: if(Reloj<2) break;
			Pon(FVector(9100,0,-450),0); Usa(); E->P0=Local(P); Nota(TEXT("montacargas_sube"),E->P0.X<-2500 && E->P0.X>-3400,E->P0.ToCompactString());
			Pon(FVector(-2850,1900,0),0); Usa(); E->P0=Local(P); Nota(TEXT("montacargas_baja"),E->P0.X>8000,E->P0.ToCompactString());
			Sigue(); break;
		// Caida fuera del edificio y muerte.
		case 20: if(Reloj<.5) break;
			P->TeleportTo(M.TransformPosition(FVector(-6000,9000,-1500)),FRotator::ZeroRotator,false,true); Sigue(); break;
		case 21: if(Reloj<1.2) break;
			Nota(TEXT("caida"),FVector::Dist(P->GetActorLocation(),S->PuntoLlegada())<900,Local(P).ToCompactString());
			// Un botin a bordo y de vuelta.
			T->Cargada=S->SoltarBotin(SaldoJE::Etiquetadora,P->GetActorLocation(),false); if(T->Cargada.IsValid()) T->Cargada->Recoger(P);
			P->TeleportTo(S->PosicionRampa()+FVector(0,0,100),S->GiroLlegada()); T->Interactuar(PC,P); Sigue(); break;
		case 22: if(Reloj<1) break;
		{
			Nota(TEXT("a_bordo"),EnNave() && T->Cargada.IsValid());
			FString Msg; bool Si=T->Despegar(ANaveBase::MundoPuerto,Msg);
			Nota(TEXT("aviso_carga"),!Si,Msg); // queda una jaula en el carro
			Si=T->Despegar(ANaveBase::MundoPuerto,Msg); Nota(TEXT("regreso"),Si,Msg); Sigue(); break;
		}
		case 23: if(T->Viajando() || Mundo!=ANaveBase::MundoPuerto || Reloj<2) break;
			P->TeleportTo(T->Base->PosicionEscotilla()+FVector(0,0,100),T->Base->GiroLlegada()); T->Interactuar(PC,P); Sigue(); break;
		case 24: if(Reloj<1) break;
		{
			const int32 C0=T->Creditos;
			P->TeleportTo(T->PosicionVentas()+FVector(-150,0,100),FRotator::ZeroRotator);
			if(T->Cargada.IsValid()) T->Vender(P);
			Nota(TEXT("venta"),T->Creditos-C0>=260,FString::FromInt(T->Creditos-C0));
			Claro(TEXT("claridad_tienda")); Foto(TEXT("70_tienda")); Sigue(); break;
		}
		case 25: if(Reloj<1.5) break;
			T->Viajar(PC,P,true); Sigue(); break;
		case 26: if(Reloj<1) break;
		{
			// Nadir despues de Saldo Final: que cada planeta conserve lo suyo.
			FString Msg; const bool Si=T->Despegar(ANaveBase::MundoMinas,Msg); Nota(TEXT("a_nadir"),Si,Msg); Sigue(); break;
		}
		case 27: if(T->Viajando() || Mundo!=ANaveBase::MundoMinas || Reloj<2) break;
			Nota(TEXT("nadir"),!APlanetaSaldo::De(P) && T->Planeta->Contiene(P->GetActorLocation())); Claro(TEXT("claridad_nadir")); E->Sub=0; Foto(TEXT("71_nadir")); Sigue(); break;
		case 28: if(Reloj<2) break;
		{
			P->TeleportTo(T->Planeta->PosicionRampa()+FVector(0,0,100),T->Planeta->GiroLlegada()); T->Interactuar(PC,P);
			FString Msg; const bool Si=T->Despegar(ANaveBase::MundoSaldo,Msg); Nota(TEXT("nadir_a_saldo"),Si,Msg); Sigue(); break;
		}
		case 29: if(T->Viajando() || Mundo!=ANaveBase::MundoSaldo) { E->Sub=0; break; }
			// El reparto llega medio segundo despues de aterrizar: se cuenta desde la llegada.
			if(E->Sub==0) { E->Sub=1; E->Desde=Ahora; break; }
			if(Reloj<4) break;
			Nota(TEXT("segunda_noche"),S->RecursosVeta.Num()>30 && S->Vivos()>25 && !G->bPuerta && !G->bJefeVencido && G->bEstrella && G->Linternas==0 && S->CargaPendiente()==0,
				FString::Printf(TEXT("recursos=%d clientes=%d"),S->RecursosVeta.Num(),S->Vivos()));
			Fin(TEXT("completo")); break;
		// Elenco: N personaje, M vista. La ultima vista mide el parpadeo de la lampara.
		case 30:
		{
			static const TCHAR* Quien[]={TEXT("filo"),TEXT("archer"),TEXT("vado"),TEXT("brasa"),TEXT("giro")};
			static const FVista Sitios[]={{TEXT("07_tienda_trajes_a"),-700,-2700,0,180},{TEXT("14_almacen_a"),4300,0,-450,0},{TEXT("05_pasillo_moda_a"),200,-1900,0,-90},{TEXT("07_tienda_trajes_b"),-700,-2700,0,180},{TEXT("16_parpadeo"),0,0,0,-90}};
			if(E->N>=5) { S->ForzarQA(4); E->Paso=31; E->Desde=Ahora; E->Sub=0; break; }
			AEnemigoJE::bTodosQuietos=true; // que nadie estorbe la foto
			if(E->Sub==0)
			{
				if(!K->ElegirPersonaje(E->N)) { if(Reloj>12) { Nota(TEXT("elegir"),false,Quien[E->N]); ++E->N; E->Desde=Ahora; } break; }
				S->ForzarQA(E->M==3 ? 0 : 4);
				auto V=Sitios[E->M]; if(E->M==4) { const FVector L=S->ParpadeoQA(); V.X=L.X; V.Y=L.Y; }
				Pon(FVector(V.X,V.Y,V.Z),V.G); E->Sub=1; E->Desde=Ahora; E->Vida=9.f; E->P0.X=-1.; break;
			}
			if(Reloj<1.1) break;
			const FString X=APlanetaSaldo::ClaridadQA(P,CMin,CMax);
			E->Vida=FMath::Min(E->Vida,CMin); E->P0.X=FMath::Max(E->P0.X,double(CMax));
			if(E->Sub==1) { Foto(FString::Printf(TEXT("%s_%s"),Sitios[E->M].N,Quien[E->N])); E->Sub=2; }
			if(Reloj<(E->M==4 ? 4.2 : 1.4)) break;
			const bool Juntos=CMax-CMin<.02f;
			const bool Bien=Juntos && (E->M==0 ? CMax<.03f : E->M==4 ? E->P0.X-E->Vida>.2 : true);
			Nota(*FString::Printf(TEXT("claridad_%s_%s"),Quien[E->N],Sitios[E->M].N),Bien,X+FString::Printf(TEXT(" desde=%.2f hasta=%.2f"),E->Vida,E->P0.X));
			E->Sub=0; E->Desde=Ahora; if(++E->M>=5) { E->M=0; ++E->N; }
			break;
		}
		// Recorrido: N tramo, M punto. Los que tienen que llegar llegan andando; los demas empujan contra algo que debe parar.
		case 40:
		{
			struct FTramo { const TCHAR* N; bool bLlega; TArray<FVector> Ruta; };
			const double B=480,F=-450;
			static const TArray<FTramo> Tramos={
				{TEXT("puerta_centro"),false,{{1800,0,0},{2300,0,0}}},{TEXT("puerta_canto_izq"),false,{{1850,-140,0},{2300,-140,0}}},{TEXT("puerta_canto_der"),false,{{1850,140,0},{2300,140,0}}},
				{TEXT("puerta_lado_izq"),false,{{1850,-215,0},{2300,-215,0}}},{TEXT("puerta_lado_der"),false,{{1850,215,0},{2300,215,0}}},{TEXT("puerta_borde_izq"),false,{{1850,-280,0},{2300,-280,0}}},{TEXT("puerta_borde_der"),false,{{1850,280,0},{2300,280,0}}},
				{TEXT("rampa_baja"),true,{{2300,0,0},{2900,0,0},{3500,0,-223},{4400,0,F}}},{TEXT("rampa_sube"),true,{{4400,120,F},{3500,120,-223},{2300,120,0}}},{TEXT("rampa_orilla"),true,{{2850,-240,0},{4300,-240,F},{2850,-240,0}}},
				{TEXT("escalera_moda"),true,{{-1120,-1080,0},{-450,-1080,240},{130,-1080,B},{130,-1400,B}}},{TEXT("segundo_piso"),true,{{130,-1400,B},{1680,-1400,B},{1680,1400,B},{130,1400,B},{-900,1300,B}}},
				{TEXT("escalera_comidas_baja"),true,{{130,1400,B},{130,1080,B},{-450,1080,240},{-1120,1080,0}}},{TEXT("escalera_comidas"),true,{{-1120,1080,0},{-450,1080,240},{130,1080,B},{130,1400,B}}},{TEXT("escalera_moda_baja"),true,{{130,-1400,B},{130,-1080,B},{-1120,-1080,0}}},
				{TEXT("baranda"),false,{{-600,-1400,B},{-600,-1000,B}}},{TEXT("costado_escalera"),false,{{-750,-700,0},{-750,-1200,0}}},{TEXT("vitrina"),false,{{200,-3200,0},{-300,-3200,0}}},{TEXT("gondola"),false,{{-790,8500,0},{-1100,8500,0}}},
				{TEXT("estanteria"),false,{{4600,-1950,F},{4600,-2350,F}}},{TEXT("auto"),false,{{-7360,-2850,0},{-7360,-3300,0}}},{TEXT("fuente"),false,{{-150,60,0},{400,60,0}}},{TEXT("hongo_grande"),false,{{-7300,2600,0},{-7300,2850,0}}},{TEXT("mostrador"),false,{{-1050,-2300,0},{-1300,-2300,0}}},{TEXT("tabique"),false,{{-800,-7650,0},{-800,-8000,0}}}};
			if(E->N>=Tramos.Num()) { Sigue(); break; }
			const FTramo& Tr=Tramos[E->N];
			const FVector Pies=Local(P)-FVector(0,0,P->GetSimpleCollisionHalfHeight());
			if(E->Sub==0) { const FVector D=Tr.Ruta[1]-Tr.Ruta[0]; Nota(*FString::Printf(TEXT("sitio_%s"),Tr.N),Pon(Tr.Ruta[0],D.Rotation().Yaw,-10)); E->M=1; E->Sub=1; E->Desde=Ahora; E->Aux=0; break; }
			if(Reloj<.7) break;
			const FVector Meta=Tr.Ruta[E->M],Falta=Meta-Pies;
			const FVector Hacia=M.TransformVectorNoScale(FVector(Falta.X,Falta.Y,0)).GetSafeNormal();
			PC->SetControlRotation(FRotator(-10,Hacia.Rotation().Yaw,0));
			P->AddMovementInput(Hacia,1.f);
			// A media marcha, una foto de lo que se ve bajo los pies.
			if(E->Aux==0 && Reloj>(Tr.bLlega ? 2.2 : 1.6)) { E->Aux=1; Foto(FString::Printf(TEXT("90_%s"),Tr.N)); }
			const bool Ahi=Falta.Size2D()<(E->M+1<Tr.Ruta.Num() ? 60 : 45) && FMath::Abs(Falta.Z)<45;
			if(Ahi && E->M+1<Tr.Ruta.Num()) { ++E->M; break; }
			if(!Ahi && Reloj<(Tr.bLlega ? 30. : 2.6)) break;
			if(!E->Aux) Foto(FString::Printf(TEXT("90_%s"),Tr.N));
			Nota(Tr.N,Ahi==Tr.bLlega,FString::Printf(TEXT("pies=%s punto=%d/%d t=%.1f"),*Pies.ToCompactString(),E->M,Tr.Ruta.Num()-1,Reloj));
			++E->N; E->Sub=0; E->Desde=Ahora; break;
		}
		// Un comprador que esta al pie de la escalera tiene que subir hasta quien se ha ido al segundo piso.
		case 41:
			if(E->Sub==0)
			{
				Pon(FVector(700,-1420,480),180);
				E->C.Reset(); for(const auto& C:S->ListaQA()) if(C.IsValid() && C->EstaVivo() && C->Variante()==AClienteSaldo::Comprador) { E->C=C; break; }
				if(!E->C.IsValid()) { Nota(TEXT("sube_cliente"),false,TEXT("sin comprador")); Fin(TEXT("recorrido")); break; }
				E->C->SetActorLocation(M.TransformPosition(FVector(-1120,-1000,3))); E->Vida=0; E->Sub=1; E->Desde=Ahora; break;
			}
			if(E->Sub==1 && Reloj>1) { AEnemigoJE::bTodosQuietos=false; E->Sub=2; }
			if(!E->C.IsValid()) { Nota(TEXT("sube_cliente"),false,TEXT("perdido")); Fin(TEXT("recorrido")); break; }
			if(E->Sub==2) { E->C->Atraer(P->GetActorLocation(),20.f); E->Sub=3; }
			E->Vida=FMath::Max(E->Vida,float(Local(E->C.Get()).Z));
			// Arriba del todo deja los nodos y sigue recto: no basta con la escalera, tiene que llegar hasta el.
			if(const bool Llega=E->Vida>475 && FVector::Dist2D(E->C->GetActorLocation(),P->GetActorLocation())<300; Llega || Reloj>35) { Nota(TEXT("sube_cliente"),Llega,FString::Printf(TEXT("alto=%.0f t=%.1f en=%s"),E->Vida,Reloj,*Local(E->C.Get()).ToCompactString())); Foto(TEXT("91_sube_cliente")); Fin(TEXT("recorrido")); }
			break;
		// Muere a oscuras y vuelve a la nave; alli tiene que verse como siempre.
		case 31:
			if(E->Sub==0) { if(!K->ElegirPersonaje(0)) break; Pon(FVector(-700,-2700,0),180); E->Sub=1; E->Desde=Ahora; break; }
			if(E->Sub==1 && Reloj>1.2) { K->RecibirGolpe(nullptr,99999.f,true); if(K->EstaMuerto()) { E->Sub=2; E->Desde=Ahora; } break; }
			if(E->Sub==2 && Reloj>1 && !K->EstaMuerto()) { E->Sub=3; E->Desde=Ahora; }
			if(E->Sub==3 && Reloj>1.5)
			{
				const bool Aqui=S->Contiene(P->GetActorLocation()); const FString X=APlanetaSaldo::ClaridadQA(P,CMin,CMax);
				Nota(TEXT("tras_morir"),CMax-CMin<.02f && (Aqui || CMin>.99f),X+FString::Printf(TEXT(" en_saldo=%d"),Aqui));
				Foto(TEXT("80_tras_morir"));
				P->TeleportTo(S->PosicionRampa()+FVector(0,0,100),S->GiroLlegada()); if(Aqui) T->Interactuar(PC,P); E->Sub=4; E->Desde=Ahora;
			}
			if(E->Sub==4 && Reloj>3.5) { Claro(TEXT("claridad_nave")); Foto(TEXT("81_nave")); E->Sub=5; }
			if(E->Sub==5 && Reloj>4) Fin(TEXT("elenco"));
			break;
		case 100: if(Reloj>1.5){ E->Paso=101; GEngine->Exec(T->GetWorld(),TEXT("quit")); } break;
		}
		return E->Paso<101;
	}));
}
#endif
