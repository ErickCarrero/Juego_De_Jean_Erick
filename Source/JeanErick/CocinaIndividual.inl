// Los pedidos individuales usan la mercancía real del perfil, sin duplicar existencias.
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
	RotularCocina(FaseSolo,Segundos,PlatoSolo);
	CartaSolo.Reset();
	const FVector Local=GetActorTransform().InverseTransformPosition(Peon->GetActorLocation());
	if(!Base.IsValid() || Base->MundoActual()!=ANaveBase::MundoPuerto || Local.SizeSquared()>FMath::Square(3200.)) return false;
	const bool EnSala=Local.X>-165 && Local.X<1335 && Local.Y<-990 && Local.Y>-2700;
	const bool Caja=FVector::Dist2D(Peon->GetActorLocation(),PosicionVentas())<DistanciaVender;
	if(!EnSala && !FaseSolo && !FilaSolo.X) return false;
	if(!FilaSolo.X)
	{
		CartaSolo=EN?TEXT("Open the shop to take orders"):TEXT("Abre la tienda para recibir pedidos");
		return false;
	}
	int Puesto=0;
	for(int I=1;I<=3;++I)
	{
		const FVector D=GetActorTransform().InverseTransformVector(Peon->GetActorLocation()-PuestoPuerto(I));
		if(D.Size()<237 && FMath::Abs(D.Y)<181) Puesto=I;
	}
	FIntPoint H(0,0),V(0,0),B(0,0);
	AMuestraVendible* Ingrediente=nullptr;
	auto Contar=[&](AMuestraVendible* M)
	{
		if(!IsValid(M)) return;
		if(M->Nombre==TEXT("Hongo brillante")) { ++H.X; if(R.Hongo && !Ingrediente) Ingrediente=M; }
		if(M->Nombre==TEXT("Huevo de bicho")) { ++V.X; if(R.Huevo && !Ingrediente) Ingrediente=M; }
		if(M->Nombre==TEXT("Brasa de fundidor")) { ++B.X; if(R.Brasa && !Ingrediente) Ingrediente=M; }
	};
	if(!FaseSolo)
	{
		Contar(Cargada.Get());
		for(int I=0;I<Base->NumGuardadas();++I) Contar(Base->GuardadaEnOrden(I));
	}
	CartaSolo=CocinaJE::Estado(FilaSolo,PlatoSolo);
	if(FilaSolo.X<15) return false;
	CartaSolo+=TEXT("\n")+CocinaJE::Carta(PlatoSolo,ServidosSolo,FaseSolo,Segundos,H,V,B);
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
		if(!Ingrediente) AyudaCarretilla=EN?TEXT("Bring ingredient in hand or locker"):TEXT("Trae el ingrediente en mano o en el casillero");
		else if(!Aqui) AyudaCarretilla=R.Paso?(EN?TEXT("Prep first"):TEXT("Ve a Preparar")):(EN?TEXT("Use blender"):TEXT("Ve a Licuar"));
		else AyudaCarretilla=R.Paso?(EN?TEXT("[E] Prepare"):TEXT("[E] Preparar")):(EN?TEXT("[E] Auto blend"):TEXT("[E] Batida automática"));
		AyudaCarretilla+=EN?TEXT(" · [Y] Skip order"):TEXT(" · [Y] Pasar pedido");
		if(Cambiar)
		{
			CocinaJE::Despachar(FilaSolo);
			PlatoSolo=CocinaJE::Siguiente(PlatoSolo,Ciclo);
		}
		else if(Usar && Aqui && Ingrediente)
		{
			if(Cargada.Get()==Ingrediente) Cargada.Reset();
			else if(!Base->RetirarIngrediente(Ingrediente)) return true;
			Ingrediente->Destroy();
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
