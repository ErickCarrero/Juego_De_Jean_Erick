// Segunda visita a un planeta y despegue con carga. Parte de NaveTiendaBlockout.cpp.
#if !UE_BUILD_SHIPPING
// -SinMenu -PruebaRegreso -UserDir=<perfil nuevo>: baja a Nadir, lo deja a medio saquear con carga en la carretilla,
// comprueba el aviso al despegar, vuelve al puerto y baja otra vez. La mina debe repartirse de nuevo una sola vez.
// Busca REGRESO_QA (cantidades) y REGRESO_FIN ok=1 en el log.
void ANaveTiendaBlockout::PrepararRegresoQA()
{
	const FString Cmd=FCommandLine::Get();
	if(!FParse::Param(*Cmd,TEXT("PruebaRegreso")) || !Cmd.Contains(TEXT("-UserDir="))) return;
	struct FEstado { int Paso=0,Fallos=0; double Desde=FPlatformTime::Seconds(); APlanetaMinas::FRecuentoQA Inicio,Saqueo; TWeakObjectPtr<AMuestraVendible> Guardada; };
	auto E=MakeShared<FEstado>();
	TWeakObjectPtr<ANaveTiendaBlockout> Yo(this);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Yo,E](float)
	{
		auto* T=Yo.Get();
		auto* PC=T ? T->GetWorld()->GetFirstPlayerController() : nullptr;
		APawn* P=PC ? PC->GetPawn() : nullptr;
		if(!P || !T->Base.IsValid() || !T->Planeta.IsValid() || !T->Viaje.IsValid()) return T!=nullptr;
		APlanetaMinas* Mina=T->Planeta.Get();
		const double Ahora=FPlatformTime::Seconds(),Reloj=Ahora-E->Desde;
		const int32 Mundo=T->Base->MundoActual();
		auto Nota=[&](const TCHAR* N,bool Ok,const FString& Detalle)
		{
			if(!Ok) ++E->Fallos;
			UE_LOG(LogTemp,Display,TEXT("REGRESO_QA %s ok=%d %s"),N,Ok,*Detalle);
		};
		auto Contar=[&](const APlanetaMinas::FRecuentoQA& R)
		{
			return FString::Printf(TEXT("mundo=%d viajes=%d repartos=%d fauna=%d/%d recursos=%d/%d cofres=%d abiertos=%d carretilla=%d"),
				Mundo,T->ViajesCiclo,R.Repartos,R.Fauna,R.FaunaMundo,R.Recursos,R.RecursosMundo,R.Cofres,R.Abiertos,
				Mina->Carretilla.IsValid()?Mina->Carretilla->Cantidad():-1);
		};
		auto Sigue=[&](){ ++E->Paso; E->Desde=Ahora; };
		auto Fin=[&](const TCHAR* Donde)
		{
			UE_LOG(LogTemp,Display,TEXT("REGRESO_FIN ok=%d fallos=%d paso=%s"),E->Fallos==0,E->Fallos,Donde);
			E->Paso=100; E->Desde=Ahora;
		};
		auto Partir=[&](int32 Destino,const TCHAR* N,bool Espera)
		{
			FString Msg;
			const bool Si=T->Despegar(Destino,Msg);
			const bool Aviso=Msg.Contains(TEXT("carga en el vag"));
			Nota(N,Si==Espera && Aviso!=Espera && T->Viajando()==Espera && Mundo==T->Base->MundoActual(),FString::Printf(TEXT("despega=%d mundo=%d mensaje=%s"),Si,Mundo,*Msg));
		};
		auto Subir=[&](){ P->TeleportTo(Mina->PosicionRampa()+FVector(0,0,100),Mina->GiroLlegada()); T->Interactuar(PC,P); };
		auto EnNave=[&](){ return FVector::Dist(P->GetActorLocation(),T->Base->GetActorLocation())<2000; };
		auto Llego=[&](int32 M){ return !T->Viajando() && Mundo==M && Reloj>1.5; };
		if(E->Paso<100 && Reloj>45){ Nota(TEXT("tiempo"),false,FString::Printf(TEXT("paso=%d mundo=%d"),E->Paso,Mundo)); Fin(TEXT("tiempo")); }
		switch(E->Paso)
		{
		case 0: if(Reloj<5) break;
			E->Inicio=Mina->RecuentoQA();
			Nota(TEXT("inicio"),Mundo==ANaveBase::MundoPuerto && E->Inicio.Repartos==1 && E->Inicio.Fauna>0 && E->Inicio.Recursos>0 && E->Inicio.Cofres>0,Contar(E->Inicio));
			T->Viajar(PC,P,true);
			Sigue(); break;
		case 1: if(Reloj<1) break; Partir(ANaveBase::MundoMinas,TEXT("despegue_1"),true); Sigue(); break;
		case 2: if(!Llego(ANaveBase::MundoMinas)) break;
		{
			const auto R=Mina->RecuentoQA();
			// La primera bajada usa lo que ya estaba repartido.
			Nota(TEXT("visita_1"),R.Repartos==1 && T->ViajesCiclo==1 && !EnNave() && R.Recursos==E->Inicio.Recursos && R.Fauna==R.FaunaMundo,Contar(R));
			// Saqueo: una muestra al casillero, dos a la carretilla, y faltan bichos, un recurso y un cofre.
			int32 N=0;
			for(auto M:Mina->RecursosVeta)
			{
				if(!M.IsValid() || M->bEnJaula) continue;
				if(N==0){ if(T->Base->Guardar(M.Get())) E->Guardada=M; }
				else Mina->Carretilla->Guardar(M.Get());
				if(++N==3) break;
			}
			Mina->SaquearQA(5);
			Sigue(); break;
		}
		case 3: if(Reloj<1) break;
			E->Saqueo=Mina->RecuentoQA();
			Nota(TEXT("saqueada"),E->Guardada.IsValid() && Mina->Carretilla->Cantidad()==2 && E->Saqueo.Recursos==E->Inicio.Recursos-4 && E->Saqueo.Abiertos==1 && E->Saqueo.Repartos==1,Contar(E->Saqueo));
			Subir(); Sigue(); break;
		case 4: if(Reloj<1) break;
			Nota(TEXT("subir_1"),EnNave(),TEXT(""));
			Partir(ANaveBase::MundoPuerto,TEXT("aviso_carga"),false); Sigue(); break;
		// Pasados los 6 s la confirmación caduca y vuelve a avisar.
		case 5: if(Reloj<6.5) break; Partir(ANaveBase::MundoPuerto,TEXT("aviso_caducado"),false); Sigue(); break;
		case 6: if(Reloj<1) break; Partir(ANaveBase::MundoPuerto,TEXT("despegue_con_carga"),true); Sigue(); break;
		case 7: if(!Llego(ANaveBase::MundoPuerto)) break;
		{
			const auto R=Mina->RecuentoQA();
			Nota(TEXT("puerto_1"),R.Repartos==1 && T->ViajesCiclo==1 && EnNave(),Contar(R));
			Partir(ANaveBase::MundoMinas,TEXT("despegue_2"),true); Sigue(); break;
		}
		case 8: if(!Llego(ANaveBase::MundoMinas)) break;
		{
			const auto R=Mina->RecuentoQA();
			const int32 Viejas=R.Piezas.Intersect(E->Saqueo.Piezas).Num();
			Nota(TEXT("visita_2"),R.Repartos==2 && T->ViajesCiclo==2 && !EnNave() && Viejas==0 && R.Recursos==E->Inicio.Recursos && R.RecursosMundo==R.Recursos
				&& R.Fauna==R.FaunaMundo && R.Fauna>E->Saqueo.Fauna && R.Cofres==E->Inicio.Cofres && R.Abiertos==0 && Mina->Carretilla->Cantidad()==0 && E->Guardada.IsValid(),
				Contar(R)+FString::Printf(TEXT(" viejas=%d casillero=%d"),Viejas,E->Guardada.IsValid()));
			Sigue(); break;
		}
		case 9: if(Reloj<3) break;
			Nota(TEXT("un_solo_reparto"),Mina->RecuentoQA().Repartos==2,Contar(Mina->RecuentoQA()));
			Subir(); Sigue(); break;
		case 10: if(Reloj<1) break;
			Nota(TEXT("subir_2"),EnNave(),TEXT(""));
			Partir(ANaveBase::MundoPuerto,TEXT("despegue_vacio"),true); Sigue(); break;
		case 11: if(!Llego(ANaveBase::MundoPuerto)) break;
			P->TeleportTo(T->Base->PosicionEscotilla()+FVector(0,0,100),T->Base->GiroLlegada());
			T->Interactuar(PC,P);
			Sigue(); break;
		case 12: if(Reloj<1) break;
			Nota(TEXT("tienda"),!EnNave() && Mina->RecuentoQA().Repartos==2 && T->ViajesCiclo==2,Contar(Mina->RecuentoQA()));
			Fin(TEXT("completo")); break;
		case 100: if(Reloj>1){ E->Paso=101; GEngine->Exec(T->GetWorld(),TEXT("quit")); } break;
		}
		return E->Paso<101;
	}));
}
#endif
