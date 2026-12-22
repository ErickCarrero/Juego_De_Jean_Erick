// Una comanda compartida. Cada paso exige estación, fase y versión vigentes.
namespace CocinaJE
{
	struct FReceta { const TCHAR* ES; const TCHAR* EN; int Hongo,Huevo,Precio; int Brasa=0; const TCHAR* Paso=nullptr; const TCHAR* Step=nullptr; };
	constexpr FReceta Menu[]={
		{TEXT("Brillo azul"),TEXT("Blue glow"),1,0,85},
		{TEXT("Malteada solar"),TEXT("Solar shake"),0,1,155},
		{TEXT("Eclipse doble"),TEXT("Double eclipse"),1,1,240}, // solo pedidos ya preparados en VETA2
		{TEXT("Sol de brasa"),TEXT("Ember shake"),0,0,125,1},
		{TEXT("Crema de polilla"),TEXT("Moth soup"),1,0,145,0,TEXT("Remover"),TEXT("Stir")},
		{TEXT("Tortilla acechador"),TEXT("Stalker omelet"),0,1,225,0,TEXT("Voltear"),TEXT("Flip")},
		{TEXT("Asado fundidor"),TEXT("Smelter roast"),0,0,185,1,TEXT("Sellar"),TEXT("Sear")}
	};
	constexpr int SiguientePedido[]={4,5,0,6,1,3,0};
	constexpr const TCHAR* Clientes[]={TEXT("Lía"),TEXT("Taro"),TEXT("Nela"),TEXT("Kai"),TEXT("Uma"),TEXT("Sol")};
}

FString AExploradorVeta::Carta() const
{
	const auto& R=CocinaJE::Menu[Receta];
	const bool EN=IdiomaJE::Ingles();
	const FString Titulo=FString::Printf(TEXT("%s #%d · %s · %d cr"),CocinaJE::Clientes[Receta==2?0:Receta>2?Receta-1:Receta],Servidos+1,EN?R.EN:R.ES,R.Precio);
	if(R.Paso)
	{
		if(FaseCocina==1) return Titulo+(EN?TEXT("\nStart the stove"):TEXT("\nEnciende la estufa"));
		if(FaseCocina==2 || FaseCocina==5) return Titulo+FString::Printf(TEXT("\n%s · %d s"),EN?TEXT("Cooking"):TEXT("Cocinando"),SegundosCocina);
		if(FaseCocina==4) return Titulo+TEXT("\n")+(EN?R.Step:R.Paso);
		if(FaseCocina==6) return Titulo+(EN?TEXT("\nPlate at stove"):TEXT("\nEmplata en la estufa"));
	}
	if(FaseCocina==1) return Titulo+(EN?TEXT("\nReady for blender"):TEXT("\nPreparado · Ve a licuadora"));
	if(FaseCocina==2) return Titulo+FString::Printf(TEXT("\n%s · %d s"),EN?TEXT("Blending"):TEXT("Licuando"),SegundosCocina);
	if(FaseCocina==3) return Titulo+(EN?TEXT("\nServe at SALES"):TEXT("\nSirve en VENTAS"));
	FString Necesita;
	if(R.Brasa) Necesita=FString::Printf(TEXT("%s %d/1"),EN?TEXT("Ember"):TEXT("Brasa"),Brasas.X+Brasas.Y);
	if(R.Hongo) Necesita=FString::Printf(TEXT("%s %d/%d"),EN?TEXT("Mushroom"):TEXT("Hongo"),Hongos.X+Hongos.Y,R.Hongo);
	if(R.Huevo)
	{
		if(!Necesita.IsEmpty()) Necesita+=TEXT(" · ");
		Necesita+=FString::Printf(TEXT("%s %d/%d"),EN?TEXT("Egg"):TEXT("Huevo"),Huevos.X+Huevos.Y,R.Huevo);
	}
	return Titulo+TEXT("\n")+(R.Paso?(EN?TEXT("Prep · "):TEXT("Preparar · ")):(EN?TEXT("Blend · "):TEXT("Licuar · ")))+Necesita;
}

int32 AExploradorVeta::PuestoCocina() const
{
	if(ZonaRed!=2 || !Puerto.IsValid() || !IsValid(Cuerpo)) return 0;
	for(int I=1;I<=3;++I)
	{
		const FVector Delta=Cuerpo->GetActorLocation()-Puerto->PuestoPuerto(I);
		if(Delta.Size()<237 && FMath::Abs(Delta.Y)<181) return I==3?4:I;
	}
	return EnCaja()?3:0;
}

void AExploradorVeta::Cocinar_Implementation(int32 Version,uint8 Paso)
{
	auto* J=Capitan();
	if(!J || !J->EnPuerto || J->SegundosViaje || Salud<=0 || J->TurnoCocina!=Version || Paso>5) return;
	const int32 Puesto=PuestoCocina();
	const auto& R=CocinaJE::Menu[J->Receta];
	const int Objetivo=Paso==0?1:Paso==1?(R.Paso?1:2):Paso==3?3:R.Paso?4:2;
	if(Puesto!=Objetivo && !(Paso==0 && Puesto==2)) return;
	if(Paso==0 && !J->FaseCocina)
		J->Receta=CocinaJE::SiguientePedido[J->Receta];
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
		const int Margen=R.Precio-J->Coste.X-J->Coste.Y;
		bool Dos=false;
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->EsInvitado && IsValid(It->Cuerpo)) Dos=true;
		const FIntPoint Pago=J->Coste+FIntPoint(Dos?Margen-Margen/2:Margen,Dos?Margen/2:0);
		J->Creditos+=Pago;
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
			It->ConfirmarVenta(It->EsInvitado?Pago.Y:Pago.X);
		J->Coste=FIntPoint::ZeroValue;
		++J->Servidos;
		J->FaseCocina=0;
		J->Receta=CocinaJE::SiguientePedido[J->Receta];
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
	const auto& R=CocinaJE::Menu[J->Receta];
	if((Puesto==1 || Puesto==2) && !J->FaseCocina)
	{
		const bool Hay=J->Hongos.X+J->Hongos.Y>=R.Hongo && J->Huevos.X+J->Huevos.Y>=R.Huevo && J->Brasas.X+J->Brasas.Y>=R.Brasa;
		const bool Aqui=Puesto==(R.Paso?1:2);
		if(!Hay) Ayuda=EN?TEXT("Missing ingredients"):TEXT("Faltan ingredientes");
		else if(Aqui) Ayuda=R.Paso?(EN?TEXT("[E] Prep"):TEXT("[E] Preparar")):(EN?TEXT("[E] Auto blend"):TEXT("[E] Batida automática"));
		else Ayuda=R.Paso?(EN?TEXT("Go to prep"):TEXT("Ve a Preparar")):(EN?TEXT("Go to blender"):TEXT("Ve a Licuar"));
		Ayuda+=EN?TEXT(" · [Y] Next request"):TEXT(" · [Y] Otro pedido");
		if(PC->WasInputKeyJustPressed(EKeys::Y)) Cocinar(J->TurnoCocina,0);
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
		Ayuda=EN?TEXT("[E] Serve order"):TEXT("[E] Servir pedido");
		if(E) Cocinar(J->TurnoCocina,3);
		else if(PC->WasInputKeyJustPressed(EKeys::Y)) Operar(Patrulla::Vender,nullptr);
	}
	else return false;
	return true;
}
