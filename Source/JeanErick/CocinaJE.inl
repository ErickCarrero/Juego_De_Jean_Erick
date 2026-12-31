#include "MenuCocina.h"

FString AExploradorVeta::Carta() const
{
	FString Texto=CocinaJE::Estado(FilaPedidos,Receta);
	if(FilaPedidos.X>=15) Texto+=TEXT("\n")+CocinaJE::Carta(Receta,Servidos,FaseCocina,SegundosCocina,Hongos,Huevos,Brasas);
	if(Puerto.IsValid() && Puerto->Restaurante.IsValid() && Puerto->Restaurante->EsperaPedido())
		Texto+=IdiomaJE::Ingles()?TEXT("\nDrive-thru: car waiting"):TEXT("\nAutoservicio: auto esperando");
	return Texto;
}

// El anfitrión mueve los autos y manda su posición diez veces por segundo. El invitado solo los dibuja.
void AExploradorVeta::RutaRestaurante(float Hora)
{
	ARestauranteJE::AplicarMejoras(Puerto.Get(),(MejorasEquipo&1)!=0,(MejorasEquipo&2)!=0);
	auto* R=Puerto->Restaurante.Get();
	if(!R) return;
	auto* V=R->Visitas();
	const float Dt=GetWorld()->GetDeltaSeconds();
	if(!HasAuthority())
	{
		if(V) { V->Reflejar(VisitasRed); V->Actualizar(Dt,false,false); }
		R->ReflejarAutos(AutosRed,Dt);
		return;
	}
	if(V)
	{
		V->Actualizar(Dt,true,EnPuerto);
		const TArray<FVector4> Gente=V->Estado();
		if(Gente!=VisitasRed) { VisitasRed=Gente; ForceNetUpdate(); }
	}
	R->FijarAbierto(EnPuerto && !SegundosViaje);
	if(Hora<ProximoAutos) return;
	ProximoAutos=Hora+.1f;
	const TArray<FVector4> Ahora=R->EstadoAutos();
	if(Ahora!=AutosRed) AutosRed=Ahora;
}

// Cada jugador paga con su saldo. El aspecto es para los dos.
void AExploradorVeta::Mejorar_Implementation(uint8 Cual)
{
	auto* J=Capitan();
	auto* Base=Puerto.IsValid()?Puerto->Base.Get():nullptr;
	FMejoraNaveJE M;
	if(!J || !Base || Cual>1 || ZonaRed!=1 || Salud<=0 || !IsValid(Cuerpo) || (J->MejorasEquipo&(1<<Cual)) ||
		!Base->EnMandosDeViaje(Cuerpo->GetActorLocation()) ||
		!ULibreriaMejorasNaveJE::Buscar(Cual?TEXT("nave"):TEXT("restaurante"),M)) return;
	int32& Saldo=EsInvitado?J->Creditos.Y:J->Creditos.X;
	if(Saldo<M.Precio) { AvisarMejora(Cual,false,M.Precio-Saldo); return; }
	Saldo-=M.Precio;
	J->MejorasEquipo|=uint8(1<<Cual);
	J->GuardarCuentas();
	J->ForceNetUpdate();
	UE_LOG(LogTemp,Display,TEXT("MEJORA_RED cual=%d invitado=%d precio=%d saldo=%d"),Cual,EsInvitado,M.Precio,Saldo);
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) It->AvisarMejora(Cual,true,0);
}

void AExploradorVeta::AvisarMejora_Implementation(uint8 Cual,bool Comprada,int32 Faltan)
{
	const bool EN=IdiomaJE::Ingles();
	if(Cuerpo) AudioJE::Local(Cuerpo,Comprada?TEXT("Mercado_Cumplido"):TEXT("Mercado_Fondos"));
	if(!Comprada) Aviso=JE_FORMATO("Te faltan %d cr","You need %d cr more",Faltan);
	else if(Cual) Aviso=EN?TEXT("New ship: Alisio"):TEXT("Nave nueva: Alisio");
	else Aviso=EN?TEXT("Restaurant renovated"):TEXT("Restaurante renovado");
	Hasta=GetWorld()->GetTimeSeconds()+3;
}

// La terminal de la nave en patrulla: la pantalla es la de siempre, con las cuentas y los viajes del equipo.
void AExploradorVeta::UsarTerminal(APlayerController* PC,bool Rumbo)
{
	if(!Puerto.IsValid() || Puerto->Terminal.IsValid()) return;
	TWeakObjectPtr<AExploradorVeta> Yo(this);
	auto Bit=[](FName Id){ return Id==TEXT("restaurante")?0:Id==TEXT("nave")?1:-1; };
	ANaveTiendaBlockout::FTerminalRed T;
	T.Saldo=[Yo](){ const auto* J=Yo.IsValid()?Yo->Capitan():nullptr; return !J?0:Yo->EsInvitado?J->Creditos.Y:J->Creditos.X; };
	T.Tiene=[Yo,Bit](FName Id){ const auto* J=Yo.IsValid()?Yo->Capitan():nullptr; const int32 B=Bit(Id); return J && B>=0 && (J->MejorasEquipo&(1<<B))!=0; };
	T.Comprar=[Yo,Bit](FName Id)
	{
		const int32 B=Bit(Id);
		if(!Yo.IsValid() || B<0) return false;
		Yo->Mejorar(uint8(B));
		return true;
	};
	T.Viajar=[Yo](FString& Msg)
	{
		if(!Yo.IsValid() || !Yo->Capitan() || !Yo->Puerto.IsValid()) { Msg=TEXT("La nave no responde."); return false; }
		if(Yo->Capitan()->SegundosViaje) { Msg=TEXT("Ya estamos viajando."); return false; }
		if(!Yo->TodosDentro()) { Msg=TEXT("Esperando al compañero a bordo"); return false; }
		Msg=TEXT("Despegando...");
		const int32 Rumbo=Yo->Puerto->Base.IsValid()?Yo->Puerto->Base->Rumbo():ANaveBase::MundoPuerto;
		Yo->Puerto->PedirCierre();
		Yo->Cruzar(1,true,uint8(Rumbo));
		return true;
	};
	Puerto->TerminalRed=MoveTemp(T);
	CuentaTerminal=FIntPoint(-1,-1);
	Puerto->AbrirTerminal(PC,Rumbo);
	UE_LOG(LogTemp,Display,TEXT("TERMINAL_RED invitado=%d rumbo=%d abierta=%d"),EsInvitado,Rumbo,Puerto->Terminal.IsValid());
}

// Verdadero mientras la pantalla esté abierta. El compañero puede comprar o despegar entre tanto.
bool AExploradorVeta::AtenderTerminal()
{
	if(!Puerto.IsValid() || !Puerto->Terminal.IsValid()) return false;
	const auto* J=Capitan();
	const auto* K=IsValid(Cuerpo)?Cuerpo->FindComponentByClass<UKitFilo>():nullptr;
	if(!J || !K || K->EstaMuerto() || J->SegundosViaje || ZonaRed!=1) { Puerto->CerrarTerminal(); return true; }
	const FIntPoint Ahora(EsInvitado?J->Creditos.Y:J->Creditos.X,J->MejorasEquipo);
	if(CuentaTerminal!=Ahora) { CuentaTerminal=Ahora; Puerto->RefrescarPanelMejoras(); }
	return true;
}

// Atajos junto a la terminal: los aspectos también se compran con Y y U sin abrirla.
void AExploradorVeta::AtenderMejoras(APlayerController* PC)
{
	auto* J=Capitan();
	if(!J || J->MejorasEquipo>=3 || FVector::Dist(Cuerpo->GetActorLocation(),Puerto->Base->PosicionTerminal())>=270) return;
	const bool EN=IdiomaJE::Ingles();
	for(uint8 Cual=0;Cual<2;++Cual)
	{
		FMejoraNaveJE M;
		if((J->MejorasEquipo&(1<<Cual)) || !ULibreriaMejorasNaveJE::Buscar(Cual?TEXT("nave"):TEXT("restaurante"),M)) continue;
		const TCHAR* Tecla=GuiaCruceta ? (Cual?(EN?TEXT("D-pad left"):TEXT("Cruceta izquierda")):(EN?TEXT("D-pad right"):TEXT("Cruceta derecha"))) : Cual?TEXT("U"):TEXT("Y");
		// Se traduce ya armado: el HUD no conoce una línea con precio.
		Ayuda=IdiomaJE::Tr(Ayuda)+FString::Printf(TEXT("\n[%s] %s · %d cr"),Tecla,Cual?(EN?TEXT("New ship"):TEXT("Nave nueva")):(EN?TEXT("Renovate diner"):TEXT("Renovar local")),M.Precio);
		if(MandoJE::Pulso(PC,Cual?EKeys::U:EKeys::Y,Cual?EKeys::Gamepad_DPad_Left:EKeys::Gamepad_DPad_Right)) Mejorar(Cual);
	}
}

int32 AExploradorVeta::CicloRed() const
{
	return CocinaJE::CicloDeMeta(300,MetaCuota);
}

bool AExploradorVeta::ComprasRed(FString& Texto) const
{
	return CocinaJE::Compras(Receta,CicloRed(),FaseCocina!=0,FIntVector(Hongos.X+Hongos.Y,Huevos.X+Huevos.Y,Brasas.X+Brasas.Y),Texto);
}

int32 AExploradorVeta::ValorIngredientes(bool Invitado) const
{
	const int I=Invitado?1:0;
	return 35*Hongos[I]+95*Huevos[I]+55*Brasas[I];
}

int32 AExploradorVeta::PuestoCocina() const
{
	if(ZonaRed!=2 || !Puerto.IsValid() || !IsValid(Cuerpo)) return 0;
	const int Id=CocinaJE::Estacion(Cuerpo->GetActorLocation(),[this](int I){ return Puerto->PuestoPuerto(I); });
	if(Id) return Id==3?4:Id;
	if(Puerto->Restaurante.IsValid() && Puerto->Restaurante->EnVentanilla(Puerto->GetActorTransform().InverseTransformPosition(Cuerpo->GetActorLocation()))) return 5;
	return EnCaja()?3:0;
}

void AExploradorVeta::Cocinar_Implementation(int32 Version,uint8 Paso)
{
	auto* J=Capitan();
	if(!J || !J->EnPuerto || J->SegundosViaje || Salud<=0 || J->TurnoCocina!=Version || Paso>6 || (Paso!=6 && J->FilaPedidos.X<15)) return;
	const int32 Puesto=PuestoCocina();
	const auto& R=CocinaJE::Menu[J->Receta];
	const int Objetivo=Paso==6?5:Paso==0?1:Paso==1?(R.Paso?1:2):Paso==3?3:R.Paso?4:2;
	if(Puesto!=Objetivo && !(Paso==0 && Puesto==2)) return;
	// Reparte el plato entre los dos: cada uno recupera sus ingredientes y se divide el resto.
	auto Cobrar=[&](int Extra)
	{
		const int Margen=R.Precio-J->Coste.X-J->Coste.Y;
		bool Dos=false;
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->EsInvitado && IsValid(It->Cuerpo)) Dos=true;
		const FIntPoint Pago=J->Coste+FIntPoint(Dos?Margen-Margen/2:Margen,Dos?Margen/2:0);
		// Alternar el crédito impar para que no siempre lo reciba el anfitrión.
		const int ParaInvitado=Dos ? (Extra+(J->Servidos%2))/2 : 0;
		const FIntPoint Bono(Extra-ParaInvitado,ParaInvitado);
		J->Creditos+=Pago+Bono;
		UE_LOG(LogTemp,Display,TEXT("PEDIDO_RED base=%d propina=%d reparto=%d,%d auto=%d"),R.Precio,Extra,Bono.X,Bono.Y,Paso==6);
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
			It->ConfirmarVenta(It->EsInvitado?Pago.Y+Bono.Y:Pago.X+Bono.X,It->EsInvitado?Bono.Y:Bono.X);
		J->Coste=FIntPoint::ZeroValue;
		J->FaseCocina=0;
	};
	if(Paso==6)
	{
		// Autoservicio (PRUEBA): cualquier plato listo sirve. El cliente de la caja sigue esperando el suyo.
		auto* Local=Puerto->Restaurante.Get();
		if(J->FaseCocina!=3 || !Local || !Local->EsperaPedido()) return;
		Cobrar((R.Precio*Local->Entregar()+50)/100);
		J->ProximoAutos=0;
	}
	else if(Paso==0 && !J->FaseCocina)
	{
		CocinaJE::Despachar(J->FilaPedidos);
		J->Receta=CocinaJE::Siguiente(J->Receta,J->CicloRed());
	}
	else if(Paso==1 && !J->FaseCocina)
	{
		if(J->Hongos.X+J->Hongos.Y<R.Hongo || J->Huevos.X+J->Huevos.Y<R.Huevo || J->Brasas.X+J->Brasas.Y<R.Brasa) return;
		// Prioridad al cocinero cuando ambos aportaron el mismo ingrediente.
		auto Usar=[&](FIntPoint& Stock,int Valor)
		{
			const int I=Stock[EsInvitado?1:0]>0 ? (EsInvitado?1:0) : (EsInvitado?0:1);
			--Stock[I]; --J->Existencias[I]; --J->Bodega;
			J->PorVender[I]-=Valor;
			J->ValorBodega-=Valor;
			J->Coste[I]+=Valor;
		};
		if(R.Hongo) Usar(J->Hongos,35);
		if(R.Huevo) Usar(J->Huevos,95);
		if(R.Brasa) Usar(J->Brasas,55);
		J->FaseCocina=R.Paso?1:2;
		if(!R.Paso)
		{
			J->SegundosCocina=3;
			J->FinCocina=GetWorld()->GetTimeSeconds()+3;
		}
	}
	else if(Paso==2 && J->FaseCocina==1)
	{
		J->FaseCocina=2;
		J->SegundosCocina=3;
		J->FinCocina=GetWorld()->GetTimeSeconds()+3;
	}
	else if(Paso==4 && R.Paso && J->FaseCocina==4)
	{
		J->FaseCocina=5;
		J->SegundosCocina=J->Receta==6?4:2;
		J->FinCocina=GetWorld()->GetTimeSeconds()+J->SegundosCocina;
	}
	else if(Paso==5 && R.Paso && J->FaseCocina==6) J->FaseCocina=3;
	else if(Paso==3 && J->FaseCocina==3)
	{
		if(J->FilaPedidos.X<CocinaJE::EnCaja) return;
		const int Extra=CocinaJE::Propina(J->Receta,J->FilaPedidos.X);
		Cobrar(Extra);
		CocinaJE::Despachar(J->FilaPedidos);
		++J->Servidos;
		J->Receta=CocinaJE::Siguiente(J->Receta,J->CicloRed());
	}
	else return;
	if(Paso) J->bCocinaInvitado=EsInvitado;
	++J->TurnoCocina;
	J->GuardarCuentas();
	J->ForceNetUpdate();
}

bool AExploradorVeta::AtenderCocina(APlayerController* PC,bool E)
{
	auto* J=Capitan();
	const int32 Puesto=PuestoCocina();
	if(!Puesto || !J) return false;
	const bool EN=IdiomaJE::Ingles();
	const auto& R=CocinaJE::Menu[J->Receta];
	if(Puesto==5)
	{
		if(!Puerto->Restaurante->EsperaPedido()) return false;
		if(J->FaseCocina!=3) Ayuda=EN?TEXT("Cook any dish and bring it here"):TEXT("Cocina cualquier plato y tráelo aquí");
		else
		{
			Ayuda=EN?TEXT("[E] Hand over to-go order"):TEXT("[E] Entregar para llevar");
			if(E) Cocinar(J->TurnoCocina,6);
		}
		return true;
	}
	if(Puesto!=3 && J->FilaPedidos.X<15)
	{
		Ayuda=EN?TEXT("Waiting for customers"):TEXT("Esperando clientes");
		return true;
	}
	if((Puesto==1 || Puesto==2) && !J->FaseCocina)
	{
		const bool Hay=J->Hongos.X+J->Hongos.Y>=R.Hongo && J->Huevos.X+J->Huevos.Y>=R.Huevo && J->Brasas.X+J->Brasas.Y>=R.Brasa;
		const bool Aqui=Puesto==(R.Paso?1:2);
		if(!Hay) Ayuda=CocinaJE::Alternativa(J->Receta,J->CicloRed(),J->Hongos,J->Huevos,J->Brasas);
		else if(Aqui) Ayuda=R.Paso?(EN?TEXT("[E] Prep"):TEXT("[E] Preparar")):(EN?TEXT("[E] Auto blend"):TEXT("[E] Batida automática"));
		else Ayuda=R.Paso?(EN?TEXT("Prep counter on the right"):TEXT("Preparar a la derecha")):(EN?TEXT("Blender on the left"):TEXT("Licuadora a la izquierda"));
		if(Hay) Ayuda+=EN?TEXT(" · [Y] Skip order"):TEXT(" · [Y] Pasar pedido");
		if(MandoJE::Pulso(PC,EKeys::Y,EKeys::Gamepad_DPad_Right)) Cocinar(J->TurnoCocina,0);
		else if(E && Hay && Aqui) Cocinar(J->TurnoCocina,1);
	}
	else if(Puesto!=3)
	{
		const int F=J->FaseCocina;
		if(F==3) Ayuda=EN?TEXT("Serve at SALES"):TEXT("Sirve en VENTAS");
		else if(F==2 || F==5) Ayuda=R.Paso?(EN?TEXT("Cooking…"):TEXT("Cocinando…")):(EN?TEXT("Blending…"):TEXT("Licuando…"));
		else if(!F) Ayuda=R.Paso?(EN?TEXT("Go to prep"):TEXT("Ve a Preparar")):(EN?TEXT("Go to blender"):TEXT("Ve a Licuar"));
		else if(Puesto==(R.Paso?4:2))
		{
			if(F==1) Ayuda=R.Paso?(EN?TEXT("[E] Light stove"):TEXT("[E] Encender")):(EN?TEXT("[E] Blend"):TEXT("[E] Licuar"));
			if(F==4) Ayuda=FString(TEXT("[E] "))+(EN?R.Step:R.Paso);
			if(F==6) Ayuda=EN?TEXT("[E] Plate"):TEXT("[E] Emplatar");
			if(E) Cocinar(J->TurnoCocina,F==1?2:F==4?4:5);
		}
		else Ayuda=R.Paso?(EN?TEXT("Go to stove"):TEXT("Ve a la estufa")):(EN?TEXT("Go to blender"):TEXT("Ve a Licuar"));
	}
	else if(Puesto==3 && J->FaseCocina==3)
	{
		if(J->FilaPedidos.X<CocinaJE::EnCaja)
		{
			Ayuda=EN?TEXT("Customer approaching"):TEXT("Cliente en camino");
			if(MandoJE::Pulso(PC,EKeys::Y,EKeys::Gamepad_DPad_Right)) Operar(Patrulla::VenderTodo,nullptr);
			return true;
		}
		Ayuda=EN?TEXT("[E] Serve order"):TEXT("[E] Servir pedido");
		if(E) Cocinar(J->TurnoCocina,3);
		else if(MandoJE::Pulso(PC,EKeys::Y,EKeys::Gamepad_DPad_Right)) Operar(Patrulla::VenderTodo,nullptr);
	}
	else return false;
	return true;
}
