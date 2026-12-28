// F7 de patrulla. El cliente pide una operación, nunca entrega una clase, cantidad o posición arbitraria.
void AExploradorVeta::RespuestaLab_Implementation(bool Exito)
{
#if JE_PANEL_PRUEBAS
	auto* UI=GetWorld()->GetSubsystem<UInterfazJE>();
	if(!UI) return;
	UI->ResultadoPrueba=Exito ? (IdiomaJE::Ingles()?TEXT("Applied"):TEXT("Aplicado")) :
		(IdiomaJE::Ingles()?TEXT("Action unavailable here"):TEXT("Acción no disponible aquí"));
#endif
}

void AExploradorVeta::AplicarLab_Implementation(ELabRed Orden,int32 Valor)
{
#if JE_PANEL_PRUEBAS
	if(HasAuthority() || !Cuerpo) return;
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	if(!K) return;
	if(Orden==ELabRed::Recargar) K->CdPaso=K->CdPicada=K->CdHumo=K->CdCirculo=K->CdEsquivar=0;
	if(Orden==ELabRed::Atributo) UInterfazJE::AjustarBaseLab(K,BasesLab,Valor/1000000,(Valor%1000000)*.01f);
#endif
}

void AExploradorVeta::ProbarRed_Implementation(ELabRed Orden,int32 Valor,FName Objeto)
{
#if JE_PANEL_PRUEBAS
	const double Ahora=GetWorld()->GetTimeSeconds();
	// Ráfaga breve para los controles numéricos y tope sostenido de 8 acciones/s.
	if(SiguienteLab>Ahora+.5) return;
	SiguienteLab=FMath::Max(Ahora,SiguienteLab)+.125;
	auto* PC=Cast<APlayerController>(GetOwner());
	if(!PC || !IsValid(Cuerpo) || PC->GetPawn()!=Cuerpo || !Mina.IsValid()) return;
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	auto Aplicar=[&]()->bool
	{
		if(!K || K->EstaMuerto()) return false;
		switch(Orden)
		{
		case ELabRed::Curar:
		case ELabRed::Herir:
			K->FijarVida(K->VidaMaxima()*(Orden==ELabRed::Curar?1.f:.25f));
			Salud=K->VidaActual(); return true;
		case ELabRed::Inmortal: VentajasLab^=1; return true;
		case ELabRed::Recargas: VentajasLab^=2; return true;
		case ELabRed::Rapidez:
			if(Valor<50 || Valor>800) return false;
			RitmoLab=Valor*.01f; return true;
		case ELabRed::Llaves:
			if(Valor<0 || Valor>4) return false;
			for(int I=0;I<3;++I) Claves[I]=Valor==4?0:FMath::Min(999,Claves[I]+(Valor==3?5:int32(Valor==I)));
			return true;
		case ELabRed::FijarLlave:
			if(Valor<0 || Valor>=3000) return false;
			Claves[Valor/1000]=Valor%1000; return true;
		case ELabRed::Vida:
			K->FijarVida(K->VidaMaxima()*(FMath::Clamp(Valor,100,10000)*.0001f));
			Salud=K->VidaActual(); return true;
		case ELabRed::Atributo:
			if(Valor<0 || Valor>9000000 || !K->DatosProgresion()) return false;
			UInterfazJE::AjustarBaseLab(K,BasesLab,Valor/1000000,(Valor%1000000)*.01f);
			AplicarLab(Orden,Valor); return true;
		case ELabRed::Recargar:
			K->CdPaso=K->CdPicada=K->CdHumo=K->CdCirculo=K->CdEsquivar=0;
			AplicarLab(Orden,Valor); return true;
		case ELabRed::Reset:
			RitmoLab=1; VentajasLab=0; return true;
		case ELabRed::Congelar:
			if(auto* L=Capitan()){L->QuietosLab=!L->QuietosLab;L->ForceNetUpdate();return true;}
			return false;
		case ELabRed::Oleadas:
			Mina->bSinNuevos=!Mina->bSinNuevos; return true;
		case ELabRed::Premio:
			if(K->DatosPartida() && !Objeto.IsNone())
				{
				auto Opciones=ULibreriaPartidaJE::ObjetosDePartida();
				for(int32 J=0;J<UComponenteEquipoJE::TotalVeta;++J)
					Opciones.AddUnique(UComponenteEquipoJE::PiezaVeta(J));
				for(auto* D:Opciones)
					if(IsValid(D) && D->GetFName()==Objeto && K->DatosPartida()->Ganar(D))
					{
						Premiar(D->GetName());
						return true;
					}
			}
			return false;
		case ELabRed::Paz:
			if(auto* Lider=Capitan())
			{
				Mina->FijarPacifico(!Mina->Pacifico());
				Lider->PacificoPatrulla=Mina->Pacifico();
				Lider->ForceNetUpdate();
				return true;
			}
			return false;
		case ELabRed::Viajar:
		{
			if(K->bPasajero || K->bEmpujaCarga || K->CargaManual.IsValid() || K->VagonGuiado.IsValid() || Cuerpo->GetAttachParentActor()) return false;
			auto* Mov=Cuerpo->GetCharacterMovement();
			if(Valor==0 && !(VentajasLab&4))
			{
				if(!Mov->IsMovingOnGround()) return false;
				DespegueRed=Cuerpo->GetActorLocation();
				ZonaVuelo=ZonaRed;
				Mov->StopMovementImmediately();
				VentajasLab|=4;
				return true;
			}
			if(Valor==8)
			{
				if(!Mov->IsMovingOnGround()) return false;
				MarcaLab=Cuerpo->GetActorTransform();
				ZonaMarcaLab=ZonaRed;
				return true;
			}
			FVector Fin;
			if(Valor==9 && MarcaLab.IsSet() && ZonaMarcaLab==ZonaRed) Fin=MarcaLab.GetValue().GetLocation();
			else if(Valor==1 && DespegueRed.IsSet() && ZonaVuelo==ZonaRed) Fin=DespegueRed.GetValue();
			else if(Valor==11 && K->PuntoReaparicion && K->Zona) Fin=K->PuntoReaparicion(K->Zona()).GetLocation();
			else if(Valor==0 || Valor==7)
			{
				FVector Desde=Cuerpo->GetActorLocation(), Hasta=Desde-FVector(0,0,50000);
				if(Valor==7)
				{
					FRotator Vista;
					PC->GetPlayerViewPoint(Desde,Vista);
					Hasta=Desde+Vista.Vector()*30000;
				}
				FHitResult H;
				if(!GetWorld()->LineTraceSingleByChannel(H,Desde,Hasta,ECC_Visibility,FCollisionQueryParams(NAME_None,false,Cuerpo)) || !Mov->IsWalkable(H)) return false;
				Fin=H.ImpactPoint+FVector(0,0,Cuerpo->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3);
			}
			else return false;
			if(!Cuerpo->TeleportTo(Fin,Cuerpo->GetActorRotation())) return false;
			VentajasLab&=~4;
			Mov->StopMovementImmediately();
			IniciarMarcha();
			return true;
		}
		case ELabRed::Iris:
			if(ZonaRed || !Mina->bDormida || K->bPasajero || K->bEmpujaCarga || Cuerpo->GetAttachParentActor()) return false;
			for(int I=0;I<8;++I)
			{
				const FVector D=FRotator(0,45*I+(EsInvitado?180:0),0).Vector();
				const FVector Fin=Mina->GetActorTransform().TransformPosition(Mina->ArenaIria+D*130+FVector(0,0,106));
				if(Cuerpo->TeleportTo(Fin,(-D).Rotation()))
				{
					Cuerpo->GetCharacterMovement()->StopMovementImmediately();
					IniciarMarcha();
					return true;
				}
			}
			return false;
		case ELabRed::Crear:
		{
			const int32 Id=Valor%100, Nivel=Valor/100;
			if(Nivel<1 || Nivel>50 || Id<0 || Id>12 || Id==6 || Id==7) return false;
			FString Mensaje;
			PruebasLab.RemoveAll([](const auto& M){return !M.IsValid();});
			const int32 Antes=PruebasLab.Num();
			UInterfazJE::FaunaLab(GetWorld(),Cuerpo,PC,Id,Nivel,PruebasLab,Mensaje);
			return Id==8 || Id==11 || PruebasLab.Num()>Antes;
		}
		default: return false;
		}
	};
	const bool Exito=Aplicar();
	if(Exito) ForceNetUpdate();
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("IrisDuoQA")))
		UE_LOG(LogTemp,Display,TEXT("LAB_DUO invitado=%d orden=%d ok=%d"),EsInvitado,int32(Orden),Exito);
#endif
	RespuestaLab(Exito);
#endif
}
