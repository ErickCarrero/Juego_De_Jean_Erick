// Guía del primer ciclo de cuota: un solo paso cada vez y el sitio al que hay que ir. Parte de NaveTiendaBlockout.cpp.
// Solo en solitario. Al cumplir la primera cuota desaparece. Mirar GUIA_JE en el log.

bool ANaveTiendaBlockout::GuiaInicio(FString& Texto, FVector& Donde) const
{
	Texto.Reset();
	Donde=FVector::ZeroVector;
	const APawn* P=UGameplayStatics::GetPlayerPawn(this,0);
	if(Ciclo!=1 || GetNetMode()!=NM_Standalone || FParse::Param(FCommandLine::Get(),TEXT("RedVeta")) || !P || !Base.IsValid() || !Planeta.IsValid() || Viajando())
		return false;
	if(Base->MundoActual()==ANaveBase::MundoSaldo) return false; // ese planeta trae sus propios objetivos
	const FVector Pos=P->GetActorLocation();
	const bool EnNave=FVector::Dist(Pos,Base->GetActorLocation())<2000;
	const bool Lleva=Cargada.IsValid();
	const int32 Guardadas=Base->NumGuardadas();
	const FVector Consola=Base->PosicionConsolaCentral(),Escotilla=Base->PosicionEscotilla();

	if(Base->MundoActual()==ANaveBase::MundoMinas)
	{
		// Un punto del planeta a mucha altura o en la sala de entrenamiento no es Nadir.
		if(!EnNave && FVector::Dist(Pos,Planeta->GetActorLocation())>26000) return false;
		int32 EnVagon=0;
		if(const AActor* Carro=Planeta->Carretilla.Get())
			for(TActorIterator<AMuestraVendible> It(GetWorld());It;++It) EnVagon+=It->GetAttachParentActor()==Carro;
		const bool Tiene=Lleva || Guardadas || EnVagon || EnMorral();
		if(EnNave)
		{
			Texto=Tiene ? TEXT("Vuelve a Puerto Dudoso desde la consola") : TEXT("Sal por la escotilla a explorar");
			Donde=Tiene ? Consola : Escotilla;
			return true;
		}
		const auto* Nave=Planeta->Nave();
		if(Tiene)
		{
			Texto=Lleva ? TEXT("Lleva tu hallazgo a la nave") : TEXT("Recoge más o vuelve a la nave");
			if(Nave) Donde=Nave->PieRampa();
			return true;
		}
		Texto=TEXT("Recoge algo para vender en tu tienda");
		double Mejor=9000;
		for(TActorIterator<AMuestraVendible> It(GetWorld());It;++It)
		{
			if(It->EstaCargada() || It->bEnJaula || It->IsHidden() || It->GetAttachParentActor()) continue;
			// Solo lo que está más o menos a la misma altura: el resto exige bajar al pozo.
			if(FMath::Abs(It->GetActorLocation().Z-Pos.Z)>400) continue;
			const double D=FVector::Dist(It->GetActorLocation(),Pos);
			if(D<Mejor){ Mejor=D; Donde=It->GetActorLocation(); }
		}
		return true;
	}
	if(Base->MundoActual()!=ANaveBase::MundoPuerto) return false;

	const FVector L=GetActorTransform().InverseTransformPosition(Pos);
	if(!EnNave && (FMath::Abs(L.X)>9000 || FMath::Abs(L.Y)>9000)) return false;
	const bool Dentro=!EnNave && L.X>-Largo*.5f && FMath::Abs(L.Y)<Ancho*.5f;
	// Desde el otro lado de la pared, primero la puerta.
	auto EnTienda=[&](const FVector& Sitio){ return Dentro ? Sitio : EnNave ? Escotilla : PosicionPuertaTienda(); };

	int32 Expuestas=0,Libre=INDEX_NONE;
	for(int32 I=0;I<NumExhibidores();++I)
		if(EnVenta[I].IsValid()) ++Expuestas; else if(Libre==INDEX_NONE) Libre=I;

	if(Lleva && Libre!=INDEX_NONE)
	{
		Texto=TEXT("Pon tu hallazgo en un exhibidor de la tienda");
		Donde=EnTienda(PosicionExhibidor(Libre));
	}
	else if(!Lleva && FilaCaja.Num()>0)
	{
		Texto=TEXT("Cobra en la caja al cliente que espera");
		Donde=EnTienda(PosicionVentas());
	}
	else if(!Lleva && Guardadas>0 && Libre!=INDEX_NONE)
	{
		Texto=TEXT("Saca del casillero de la nave lo que quieras vender");
		if(EnNave) Donde=Base->PosicionCasillero();
		else if(Dentro) Donde=PosicionPuertaTienda();
		else if(Restaurante.IsValid() && Restaurante->NaveDelMuelle()) Donde=Restaurante->NaveDelMuelle()->PieRampa();
	}
	else if(Expuestas>0 && !bTiendaAbierta)
	{
		Texto=TEXT("Abre la puerta de la tienda para que entren clientes");
		Donde=EnNave ? Escotilla : PosicionPuertaTienda();
	}
	else if(Expuestas>0)
		Texto=TEXT("Espera: un cliente elegirá algo y pasará por la caja");
	else if(!Lleva && ViajesCiclo<3)
	{
		Texto=EnNave ? TEXT("Elige Nadir en la consola para viajar") : TEXT("Sube a la nave por la rampa para viajar a Nadir");
		if(EnNave) Donde=Consola;
		else if(Dentro) Donde=PosicionPuertaTienda();
		else if(Restaurante.IsValid() && Restaurante->NaveDelMuelle()) Donde=Restaurante->NaveDelMuelle()->PieRampa();
	}
	return !Texto.IsEmpty();
}

FString ANaveTiendaBlockout::GuiaCuota() const
{
	const int32 Viajes=FMath::Max(0,3-ViajesCiclo);
	return Viajes==1 ? JE_FORMATO("Cuota: vende %d cr más. Te queda 1 viaje","Quota: sell %d cr more. 1 trip left",FMath::Max(0,MetaCiclo()-VentasCiclo))
		: JE_FORMATO("Cuota: vende %d cr más. Te quedan %d viajes","Quota: sell %d cr more. %d trips left",FMath::Max(0,MetaCiclo()-VentasCiclo),Viajes);
}
