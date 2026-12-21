// Una comanda compartida. Cada paso exige estación, fase y versión vigentes.
namespace CocinaJE
{
	struct FReceta { const TCHAR* ES; const TCHAR* EN; int Hongo,Huevo,Precio; };
	constexpr FReceta Menu[]={
		{TEXT("Brillo azul"),TEXT("Blue glow"),1,0,85},
		{TEXT("Malteada solar"),TEXT("Solar shake"),0,1,155},
		{TEXT("Eclipse doble"),TEXT("Double eclipse"),1,1,240}
	};
}

FString AExploradorVeta::Carta() const
{
	const auto& R=CocinaJE::Menu[Receta];
	const bool EN=IdiomaJE::Ingles();
	const FString Titulo=FString::Printf(TEXT("#%d  %s · %d cr"),Servidos+1,EN?R.EN:R.ES,R.Precio);
	if(FaseCocina==1) return Titulo+(EN?TEXT("\nReady for blender"):TEXT("\nPreparado · Ve a licuadora"));
	if(FaseCocina==2) return Titulo+FString::Printf(TEXT("\n%s · %d s"),EN?TEXT("Blending"):TEXT("Licuando"),SegundosCocina);
	if(FaseCocina==3) return Titulo+(EN?TEXT("\nServe at SALES"):TEXT("\nSirve en VENTAS"));
	FString Necesita;
	if(R.Hongo) Necesita=FString::Printf(TEXT("%s %d/%d"),EN?TEXT("Mushroom"):TEXT("Hongo"),Hongos.X+Hongos.Y,R.Hongo);
	if(R.Huevo)
	{
		if(!Necesita.IsEmpty()) Necesita+=TEXT(" · ");
		Necesita+=FString::Printf(TEXT("%s %d/%d"),EN?TEXT("Egg"):TEXT("Huevo"),Huevos.X+Huevos.Y,R.Huevo);
	}
	return Titulo+TEXT("\n")+Necesita;
}

int32 AExploradorVeta::PuestoCocina() const
{
	if(ZonaRed!=2 || !Puerto.IsValid() || !IsValid(Cuerpo)) return 0;
	for(int I=1;I<=2;++I)
		if(FVector::Dist(Cuerpo->GetActorLocation(),Puerto->PuestoPuerto(I))<220) return I;
	return EnCaja()?3:0;
}

void AExploradorVeta::Cocinar_Implementation(int32 Version,uint8 Paso)
{
	auto* J=Capitan();
	if(!J || !J->EnPuerto || J->SegundosViaje || Salud<=0 || J->TurnoCocina!=Version || Paso>3) return;
	const int32 Puesto=PuestoCocina();
	if(Puesto!=(Paso==0?1:Paso)) return;
	const auto& R=CocinaJE::Menu[J->Receta];
	if(Paso==0 && !J->FaseCocina)
		J->Receta=(J->Receta+1)%3;
	else if(Paso==1 && !J->FaseCocina)
	{
		if(J->Hongos.X+J->Hongos.Y<R.Hongo || J->Huevos.X+J->Huevos.Y<R.Huevo) return;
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
		J->FaseCocina=1;
	}
	else if(Paso==2 && J->FaseCocina==1)
	{
		J->FaseCocina=2;
		J->SegundosCocina=3;
		J->FinCocina=GetWorld()->GetTimeSeconds()+3;
	}
	else if(Paso==3 && J->FaseCocina==3)
	{
		const int Margen=R.Precio-J->Coste.X-J->Coste.Y;
		bool Dos=false;
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->EsInvitado && IsValid(It->Cuerpo)) Dos=true;
		const FIntPoint Pago=J->Coste+FIntPoint(Dos?Margen/2:Margen,Dos?Margen/2:0);
		J->Creditos+=Pago;
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
			It->ConfirmarVenta(It->EsInvitado?Pago.Y:Pago.X);
		J->Coste=FIntPoint::ZeroValue;
		++J->Servidos;
		J->FaseCocina=0;
		J->Receta=(J->Receta+1)%3;
	}
	else return;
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
	if(Puesto==1 && !J->FaseCocina)
	{
		const auto& R=CocinaJE::Menu[J->Receta];
		const bool Hay=J->Hongos.X+J->Hongos.Y>=R.Hongo && J->Huevos.X+J->Huevos.Y>=R.Huevo;
		Ayuda=Hay?(EN?TEXT("[E] Prepare · [Y] Next order"):TEXT("[E] Preparar · [Y] Otro pedido")):
			(EN?TEXT("Missing ingredients · [Y] Next order"):TEXT("Faltan ingredientes · [Y] Otro pedido"));
		if(PC->WasInputKeyJustPressed(EKeys::Y)) Cocinar(J->TurnoCocina,0);
		else if(E && Hay) Cocinar(J->TurnoCocina,1);
	}
	else if(Puesto==2 && J->FaseCocina==1)
	{
		Ayuda=EN?TEXT("[E] Blend"):TEXT("[E] Licuar");
		if(E) Cocinar(J->TurnoCocina,2);
	}
	else if(Puesto<3 && J->FaseCocina)
	{
		if(J->FaseCocina==1) Ayuda=EN?TEXT("Go to 02 · Blend"):TEXT("Ve a 02 · Licuar");
		if(J->FaseCocina==2) Ayuda=EN?TEXT("Blending…"):TEXT("Licuando…");
		if(J->FaseCocina==3) Ayuda=EN?TEXT("Serve at SALES"):TEXT("Sirve en VENTAS");
	}
	else if(Puesto==3 && J->FaseCocina==3)
	{
		Ayuda=EN?TEXT("[E] Serve order"):TEXT("[E] Servir pedido");
		if(E) Cocinar(J->TurnoCocina,3);
		else if(PC->WasInputKeyJustPressed(EKeys::Y)) Operar(Patrulla::Vender,nullptr);
	}
	else return false;
	return true;
}
