// Los pedidos individuales usan la mercancía real del perfil, sin duplicar existencias.
void ANaveTiendaBlockout::ActualizarMorral(APawn* Peon)
{
	const FString Cmd=FCommandLine::Get();
	const bool Ensayo=(Cmd.Contains(TEXT("-Prueba")) || Cmd.Contains(TEXT("-Fotos")) || Cmd.Contains(TEXT("-ValidarVeta"))) && !Cmd.Contains(TEXT("-MorralQA"));
	if(Ensayo || !Base.IsValid() || GetNetMode()!=NM_Standalone || FParse::Param(*Cmd,TEXT("RedVeta"))) return;
	// Al empezar en el puerto y en cada regreso la tienda abre sola, igual que en patrulla. E en la puerta la cierra.
	if(const int32 Mundo=Base->MundoActual();Mundo!=MundoVisto)
	{
#if !UE_BUILD_SHIPPING
		// Perfil aislado para recorrer la cocina a pie con E desde una partida vacía.
		if(Mundo==ANaveBase::MundoPuerto && Cmd.Contains(TEXT("-UserDir=")) &&
			FParse::Param(*Cmd,TEXT("CocinaTeclasQA")) && FParse::Param(*Cmd,TEXT("DespensaQA")) && !EnMorral())
			Morral=FIntVector(2,2,2);
#endif
		MundoVisto=Mundo;
		if(Mundo==ANaveBase::MundoPuerto && !bTiendaAbierta) AbrirCerrarTienda();
	}
	auto* K=Peon->FindComponentByClass<UKitFilo>();
	if(!K || !K->Zona || K->Zona()!=UKitFilo::EZona::Veta) return;
	const bool EN=IdiomaJE::Ingles();
	if(K->EstaMuerto())
	{
		if(!EnMorral()) return;
		Morral=FIntVector::ZeroValue;
		ResumenCiclo=EN?TEXT("Ingredients lost"):TEXT("Perdiste los ingredientes del morral");
		HastaResumen=GetWorld()->GetTimeSeconds()+5;
		GuardarEconomia();
		return;
	}
	if(EnMorral()>=CupoMorral) return;
	for(TActorIterator<AMuestraVendible> It(GetWorld());It;++It)
	{
		if(It->EstaCargada() || It->bEnJaula || It->bSoltadaAMano || It->GetAttachParentActor()) continue;
		if(FVector::DistSquared(It->GetActorLocation(),Peon->GetActorLocation())>FMath::Square(190.)) continue;
		const int I=It->Nombre==TEXT("Hongo brillante")?0:It->Nombre==TEXT("Huevo de bicho")?1:It->Nombre==TEXT("Brasa de fundidor")?2:-1;
		if(I<0) continue;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(MorralVeta),false,Peon);
		Q.AddIgnoredActor(*It);
		if(GetWorld()->LineTraceTestByChannel(Peon->GetActorLocation()+FVector(0,0,35),It->GetActorLocation(),ECC_Visibility,Q)) continue;
		++Morral[I];
		ResumenCiclo=FString::Printf(TEXT("+1 %s"),*IdiomaJE::Tr(It->Nombre));
		HastaResumen=GetWorld()->GetTimeSeconds()+3;
		AudioJE::Local(Peon,TEXT("Objetos_Tomar"));
		UE_LOG(LogTemp,Display,TEXT("MORRAL %d,%d,%d"),Morral.X,Morral.Y,Morral.Z);
		It->Destroy();
		GuardarEconomia();
		return;
	}
}

AMuestraVendible* ANaveTiendaBlockout::SacarDelMorral()
{
	const int I=Morral.X?0:Morral.Y?1:Morral.Z?2:-1;
	auto* M=I<0?nullptr:GetWorld()->SpawnActor<AMuestraVendible>();
	if(!M) return nullptr;
	--Morral[I];
	M->Configurar(I==0?TEXT("Hongo brillante"):I==1?TEXT("Huevo de bicho"):TEXT("Brasa de fundidor"),I==0?35:I==1?95:55,
		MallaCubo.Get(),nullptr,FVector(.32,.32,.38),true);
	return M;
}

bool ANaveTiendaBlockout::EnSalaCocina(const FVector& Local) const
{
	if(Restaurante.IsValid() && Local.X>-1165 && Local.X<=-165 && Local.Y<-1470 && Local.Y>-2670) return true;
	return Local.X>-165 && Local.X<1335 && Local.Y<-990 && Local.Y>-2700;
}

bool ANaveTiendaBlockout::EnRestaurante(const AActor* Jugador) const
{
	if(!IsValid(Jugador)) return false;
	const FVector L=GetActorTransform().InverseTransformPosition(Jugador->GetActorLocation());
	return FMath::Abs(L.Z)<300 && (EnSalaCocina(L) || (Restaurante.IsValid() && Restaurante->EnVentanilla(L)));
}

bool ANaveTiendaBlockout::AtenderPedido(APawn* Peon,bool Usar,bool Cambiar)
{
	const bool EN=IdiomaJE::Ingles();
	if(!FaseSolo && FilaSolo.X>=CocinaJE::Paciencia)
	{
		CocinaJE::Despachar(FilaSolo);
		PlatoSolo=CocinaJE::Siguiente(PlatoSolo,Ciclo);
		ResumenCiclo=EN?TEXT("A customer got tired of waiting"):TEXT("Un cliente se cansó de esperar");
		HastaResumen=GetWorld()->GetTimeSeconds()+4;
		UE_LOG(LogTemp,Display,TEXT("PEDIDO_PERDIDO siguiente=%d"),PlatoSolo);
		GuardarEconomia();
	}
	const auto& R=CocinaJE::Menu[PlatoSolo];
	const float Ahora=GetWorld()->GetTimeSeconds();
	int Segundos=0;
	if(FaseSolo==2 || FaseSolo==5)
	{
		Segundos=FMath::Max(0,FMath::CeilToInt(FinSolo-Ahora));
		if(!Segundos)
		{
			FaseSolo=FaseSolo==5?6:R.Paso?4:3;
			GuardarEconomia();
		}
	}
	RotularCocina(FaseSolo,Segundos,PlatoSolo,Cast<ACharacter>(Peon));
	CartaSolo.Reset();
	const FVector Local=GetActorTransform().InverseTransformPosition(Peon->GetActorLocation());
	if(!Base.IsValid() || Base->MundoActual()!=ANaveBase::MundoPuerto || Local.SizeSquared()>FMath::Square(3200.)) return false;
	const bool EnSala=EnSalaCocina(Local);
	const bool Caja=FVector::Dist2D(Peon->GetActorLocation(),PosicionVentas())<DistanciaVender;
	if(!EnSala && !FaseSolo && !FilaSolo.X) return false;
	if(!FilaSolo.X)
	{
		CartaSolo=bTiendaAbierta?CocinaJE::Estado(FilaSolo,PlatoSolo):EN?TEXT("Open the shop to take orders"):TEXT("Abre la tienda para recibir pedidos");
		if(bTiendaAbierta) return false;
		// La cocina no se queda muda con la tienda cerrada: se abre desde cualquier estación.
		for(int I=1;I<=3;++I)
			if(FVector::Dist(Peon->GetActorLocation(),PuestoPuerto(I))<237)
			{
				AyudaCarretilla=EN?TEXT("[E] Open the shop"):TEXT("[E] Abrir la tienda");
				if(Usar) AbrirCerrarTienda();
				return true;
			}
		return false;
	}
	const int Puesto=CocinaJE::Estacion(Peon->GetActorLocation(),[this](int I){ return PuestoPuerto(I); });
	FIntPoint H(Morral.X,0),V(Morral.Y,0),B(Morral.Z,0);
	const int DelMorral=R.Hongo&&Morral.X?0:R.Huevo&&Morral.Y?1:R.Brasa&&Morral.Z?2:-1;
	AMuestraVendible* Ingrediente=nullptr;
	auto Contar=[&](AMuestraVendible* M)
	{
		if(!IsValid(M)) return;
		if(M->Nombre==TEXT("Hongo brillante")) { ++H.X; if(R.Hongo && !Ingrediente) Ingrediente=M; }
		if(M->Nombre==TEXT("Huevo de bicho")) { ++V.X; if(R.Huevo && !Ingrediente) Ingrediente=M; }
		if(M->Nombre==TEXT("Brasa de fundidor")) { ++B.X; if(R.Brasa && !Ingrediente) Ingrediente=M; }
	};
	if(FaseSolo) H=V=B=FIntPoint::ZeroValue;
	else
	{
		Contar(Cargada.Get());
		for(int I=0;I<Base->NumGuardadas();++I) Contar(Base->GuardadaEnOrden(I));
	}
	CartaSolo=CocinaJE::Estado(FilaSolo,PlatoSolo);
	// Autoservicio (PRUEBA): acepta cualquier plato terminado. El cliente de la caja sigue esperando el suyo.
	const bool AutoEsperando=Restaurante.IsValid() && Restaurante->EsperaPedido();
	if(AutoEsperando)
	{
		CartaSolo+=EN?TEXT("\nDrive-thru: car waiting"):TEXT("\nAutoservicio: auto esperando");
	}
	// La entrega puede terminar la interacción antes de procesar la caja.
	// Mantén la receta visible también junto a la ventanilla.
	if(FilaSolo.X>=15) CartaSolo+=TEXT("\n")+CocinaJE::Carta(PlatoSolo,ServidosSolo,FaseSolo,Segundos,H,V,B);
	if(AutoEsperando)
	{
		if(Restaurante->EnVentanilla(Local) && !Cargada.IsValid() && !PrimeroEnFila())
		{
			if(FaseSolo!=3)
			{
				AyudaCarretilla=EN?TEXT("Cook any dish and bring it here"):TEXT("Cocina cualquier plato y tráelo aquí");
				return true;
			}
			AyudaCarretilla=EN?TEXT("[E] Hand over to-go order"):TEXT("[E] Entregar para llevar");
			if(Usar)
			{
				const int Extra=(R.Precio*Restaurante->Entregar()+50)/100;
				FaseSolo=0;
				Creditos+=R.Precio+Extra;
				RegistrarVenta(R.Precio+Extra);
				MostrarGanancia(FString::Printf(TEXT("+%d cr · %s +%d"),R.Precio,EN?TEXT("Tip"):TEXT("Propina"),Extra));
				UE_LOG(LogTemp,Display,TEXT("AUTOSERVICIO_VENTA base=%d propina=%d plato=%d"),R.Precio,Extra,PlatoSolo);
				AudioJE::Local(Peon,TEXT("Mercado_Venta"));
				ActualizarTablero();
				GuardarEconomia();
			}
			return true;
		}
	}
	if(FilaSolo.X<15) return false;
	if(Caja && FaseSolo==3 && !Cargada.IsValid())
	{
		if(FilaSolo.X<CocinaJE::EnCaja)
		{
			AyudaCarretilla=EN?TEXT("Customer approaching"):TEXT("Cliente en camino");
			return !PrimeroEnFila();
		}
		AyudaCarretilla=EN?TEXT("[E] Serve order"):TEXT("[E] Servir pedido");
		if(Usar)
		{
			FaseSolo=0;
			++ServidosSolo;
			const int Extra=CocinaJE::Propina(PlatoSolo,FilaSolo.X);
			PlatoSolo=CocinaJE::Siguiente(PlatoSolo,Ciclo);
			CocinaJE::Despachar(FilaSolo);
			Creditos+=R.Precio+Extra;
			RegistrarVenta(R.Precio+Extra);
			MostrarGanancia(FString::Printf(TEXT("+%d cr · %s +%d"),R.Precio,EN?TEXT("Tip"):TEXT("Propina"),Extra));
			UE_LOG(LogTemp,Display,TEXT("PEDIDO_SOLO base=%d propina=%d fila=%d"),R.Precio,Extra,Comensales.Num());
			AudioJE::Local(Peon,TEXT("Mercado_Venta"));
			ActualizarTablero();
		}
		return true;
	}
	if(!Puesto) return false;
	if(!FaseSolo && Puesto!=3)
	{
		const bool Aqui=Puesto==(R.Paso?1:2);
		const bool Hay=Ingrediente || DelMorral>=0;
		if(!Hay) AyudaCarretilla=CocinaJE::Alternativa(PlatoSolo,Ciclo,H,V,B);
		else
		{
			if(!Aqui) AyudaCarretilla=R.Paso?(EN?TEXT("Prep counter on the right"):TEXT("Preparar a la derecha")):(EN?TEXT("Blender on the left"):TEXT("Licuadora a la izquierda"));
			else AyudaCarretilla=R.Paso?(EN?TEXT("[E] Prepare"):TEXT("[E] Preparar")):(EN?TEXT("[E] Auto blend"):TEXT("[E] Batida automática"));
			AyudaCarretilla+=EN?TEXT(" · [Y] Skip order"):TEXT(" · [Y] Pasar pedido");
		}
		if(Cambiar)
		{
			CocinaJE::Despachar(FilaSolo);
			PlatoSolo=CocinaJE::Siguiente(PlatoSolo,Ciclo);
		}
		else if(Usar && Aqui && Hay)
		{
			// Primero lo que está en la mano, después el morral y por último el casillero.
			if(Ingrediente && Cargada.Get()==Ingrediente) { Cargada.Reset(); Ingrediente->Destroy(); }
			else if(DelMorral>=0) --Morral[DelMorral];
			else if(!Base->RetirarIngrediente(Ingrediente)) return true;
			else Ingrediente->Destroy();
			FaseSolo=R.Paso?1:2;
			FinSolo=Ahora+3;
		}
		else return true;
	}
	else if(Puesto==3 && (FaseSolo==1 || FaseSolo==4 || FaseSolo==6))
	{
		if(FaseSolo==1) AyudaCarretilla=EN?TEXT("[E] Light stove"):TEXT("[E] Encender");
		if(FaseSolo==4) AyudaCarretilla=FString(TEXT("[E] "))+(EN?R.Step:R.Paso);
		if(FaseSolo==6) AyudaCarretilla=EN?TEXT("[E] Plate"):TEXT("[E] Emplatar");
		if(!Usar) return true;
		FinSolo=Ahora+(FaseSolo==4?(PlatoSolo==6?4:2):3);
		FaseSolo=FaseSolo==1?2:FaseSolo==4?5:3;
	}
	else
	{
		if(FaseSolo==3) AyudaCarretilla=EN?TEXT("Serve at SALES"):TEXT("Sirve en VENTAS");
		else if(FaseSolo==2 || FaseSolo==5) AyudaCarretilla=R.Paso?(EN?TEXT("Cooking"):TEXT("Cocinando")):(EN?TEXT("Blending"):TEXT("Licuando"));
		else if(FaseSolo) AyudaCarretilla=EN?TEXT("Go to stove"):TEXT("Ve a la estufa");
		else AyudaCarretilla=R.Paso?(EN?TEXT("Prep first"):TEXT("Ve a Preparar")):(EN?TEXT("Use blender"):TEXT("Ve a Licuar"));
		return true;
	}
	GuardarEconomia();
	return true;
}
