#include "MenuCocina.h"

FString AExploradorVeta::Carta() const
{
	FString Texto=CocinaJE::Estado(FilaPedidos,Receta);
	if(FilaPedidos.X>=15) Texto+=TEXT("\n")+CocinaJE::Carta(Receta,Servidos,FaseCocina,SegundosCocina,Hongos,Huevos,Brasas);
	return Texto;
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
	if(!J || !J->EnPuerto || J->SegundosViaje || Salud<=0 || J->TurnoCocina!=Version || Paso>5 || J->FilaPedidos.X<15) return;
	const int32 Puesto=PuestoCocina();
	const auto& R=CocinaJE::Menu[J->Receta];
	const int Objetivo=Paso==0?1:Paso==1?(R.Paso?1:2):Paso==3?3:R.Paso?4:2;
	if(Puesto!=Objetivo && !(Paso==0 && Puesto==2)) return;
	if(Paso==0 && !J->FaseCocina)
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
		const int Margen=R.Precio-J->Coste.X-J->Coste.Y;
		bool Dos=false;
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->EsInvitado && IsValid(It->Cuerpo)) Dos=true;
		const FIntPoint Pago=J->Coste+FIntPoint(Dos?Margen-Margen/2:Margen,Dos?Margen/2:0);
		// Alternar el crédito impar para que no siempre lo reciba el anfitrión.
		const int ParaInvitado=Dos ? (Extra+(J->Servidos%2))/2 : 0;
		const FIntPoint Bono(Extra-ParaInvitado,ParaInvitado);
		J->Creditos+=Pago+Bono;
		UE_LOG(LogTemp,Display,TEXT("PEDIDO_RED base=%d propina=%d reparto=%d,%d"),R.Precio,Extra,Bono.X,Bono.Y);
		CocinaJE::Despachar(J->FilaPedidos);
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
			It->ConfirmarVenta(It->EsInvitado?Pago.Y+Bono.Y:Pago.X+Bono.X,It->EsInvitado?Bono.Y:Bono.X);
		J->Coste=FIntPoint::ZeroValue;
		++J->Servidos;
		J->FaseCocina=0;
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
	if(Puesto!=3 && J->FilaPedidos.X<15)
	{
		Ayuda=EN?TEXT("Waiting for customers"):TEXT("Esperando clientes");
		return true;
	}
	if((Puesto==1 || Puesto==2) && !J->FaseCocina)
	{
		const bool Hay=J->Hongos.X+J->Hongos.Y>=R.Hongo && J->Huevos.X+J->Huevos.Y>=R.Huevo && J->Brasas.X+J->Brasas.Y>=R.Brasa;
		const bool Aqui=Puesto==(R.Paso?1:2);
		if(!Hay) Ayuda=EN?TEXT("Missing ingredients"):TEXT("Faltan ingredientes");
		else if(Aqui) Ayuda=R.Paso?(EN?TEXT("[E] Prep"):TEXT("[E] Preparar")):(EN?TEXT("[E] Auto blend"):TEXT("[E] Batida automática"));
		else Ayuda=R.Paso?(EN?TEXT("Go to prep"):TEXT("Ve a Preparar")):(EN?TEXT("Go to blender"):TEXT("Ve a Licuar"));
		Ayuda+=EN?TEXT(" · [Y] Skip order"):TEXT(" · [Y] Pasar pedido");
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
		if(J->FilaPedidos.X<CocinaJE::EnCaja)
		{
			Ayuda=EN?TEXT("Customer approaching"):TEXT("Cliente en camino");
			if(PC->WasInputKeyJustPressed(EKeys::Y)) Operar(Patrulla::VenderTodo,nullptr);
			return true;
		}
		Ayuda=EN?TEXT("[E] Serve order"):TEXT("[E] Servir pedido");
		if(E) Cocinar(J->TurnoCocina,3);
		else if(PC->WasInputKeyJustPressed(EKeys::Y)) Operar(Patrulla::VenderTodo,nullptr);
	}
	else return false;
	return true;
}
