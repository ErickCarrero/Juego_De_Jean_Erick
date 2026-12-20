FImpactosArcherJE UKitFilo::ImpactosArcher() const
{
	FImpactosArcherJE Info;
	if(!bArcher || EstaMuerto()) return Info;
	if(!GetOwner()->HasAuthority())
	{
		if(const auto* E=Explorador.Get()) return E->Impactos;
		return Info;
	}
	for(const auto& H:Heridas)
	{
		if(!H.Restantes || !H.Rival.IsValid() || !H.Rival->EstaVivo()) continue;
		uint8& Cuenta=H.Fuego?Info.Fuego:Info.Sangrado;
		if(Cuenta<255) ++Cuenta;
	}
	Info.Espalda=Reloj<FinConfirmacionEspalda;
	Info.Saltos=Reloj<FinConfirmacionRayo?SaltosConfirmados:0;
	Info.Aturdido=Reloj<FinConfirmacionAturde && BlancoAturdido.IsValid() &&
		BlancoAturdido->EstaVivo() && BlancoAturdido->EstaAturdido();
	return Info;
}

// Los efectos viven en el kit de quien disparó, por víctima y elemento.
// Renovar la duración sin reiniciar el reloj evita posponer el próximo pulso.
void UKitFilo::Herir(AEnemigoJE* Rival,bool Fuego)
{
	if(!IsValid(Rival) || !Rival->EstaVivo()) return;
	for(auto& H:Heridas)
	{
		if(H.Rival==Rival && H.Fuego==Fuego)
		{
			H.Restantes=Tempestad::Pulsos;
			return;
		}
	}
	Heridas.Add({Rival,Fuego,Tempestad::Pulsos,Reloj+Tempestad::Intervalo});
}

void UKitFilo::ActualizarHeridas()
{
	for(int I=Heridas.Num()-1;I>=0;--I)
	{
		auto& H=Heridas[I];
		auto* Rival=H.Rival.Get();
		while(Rival && Rival->EstaVivo() && H.Restantes && Reloj>=H.Proxima)
		{
			--H.Restantes;
			H.Proxima+=Tempestad::Intervalo;
			const FVector Centro=Rival->GetActorLocation()+FVector(0,0,Rival->AlturaIndicador()*.39f);
			AEfectoTajo::Crear(GetWorld(),Centro,FRotator(45,60*H.Restantes,70),48,
				H.Fuego ? FLinearColor(6,.72f,.03f) : FLinearColor(3,.025f,.19f),.18f,false,3.f);
			if(GetOwner()->HasAuthority())
			{
				FInfoDanoJE Info;
				Info.Causante=GetOwner();
				Info.Origen=Centro;
				Info.Cantidad=H.Fuego ? Tempestad::Quemadura : Tempestad::Sangrado;
				ULibreriaCombateJE::AplicarDano(Rival,Info);
			}
		}
		if(!H.Restantes || !Rival || !Rival->EstaVivo()) Heridas.RemoveAtSwap(I);
	}
}

void UKitFilo::ArcoElectrico(FVector A,FVector B)
{
	if(!LuzRayo || ArmasArcher.Num()<5) return;
	const FVector Eje=(B-A).GetSafeNormal();
	const FVector Normal=FVector::CrossProduct(Eje,FVector::UpVector).GetSafeNormal();
	FVector Inicio=A;
	for(int I=1;I<=6;++I)
	{
		FVector Fin=FMath::Lerp(A,B,I/6.);
		if(I!=6) Fin+=Normal*(I%2 ? 13.:-13.)+FVector::UpVector*(I==3 ? 19.:-6.);
		auto* Hilo=NewObject<UStaticMeshComponent>(Personaje());
		Hilo->SetStaticMesh(ArmasArcher[4]->GetStaticMesh());
		Hilo->SetMaterial(0,LuzRayo);
		Hilo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Hilo->SetCastShadow(false);
		Hilo->SetWorldLocationAndRotation(Fin,(Fin-Inicio).Rotation());
		Hilo->SetWorldScale3D(FVector((Fin-Inicio).Size()*.01,3.5,3.5));
		Hilo->RegisterComponent();
		// El destello también debe desaparecer si el atacante muere dentro de esos 160 ms.
		FTimerHandle Limpiar;
		GetWorld()->GetTimerManager().SetTimer(Limpiar,FTimerDelegate::CreateWeakLambda(Hilo,[Hilo](){
			Hilo->DestroyComponent();
		}),.16f,false);
		Inicio=Fin;
	}
}

void UKitFilo::Encadenar(AEnemigoJE* Primero,FVector Origen,float Dano)
{
	TArray<AEnemigoJE*,TInlineAllocator<4>> Alcanzados;
	Alcanzados.Add(Primero);
	uint8 Saltos=0;
	for(int Salto=0;Salto<Tempestad::Saltos;++Salto)
	{
		FCollisionQueryParams Q(SCENE_QUERY_STAT(RayoArcher),false,GetOwner());
		Q.AddIgnoredActor(Alcanzados.Last());
		double Mejor=Tempestad::Cadena;
		AEnemigoJE* Siguiente=nullptr;
		FVector Punto=Origen;
		for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
		{
			FVector A,B; float R;
			if(!It->EstaVivo() || Alcanzados.Contains(*It) || !It->CuerpoGolpeJE(A,B,R)) continue;
			const FVector Centro=(A+B)*.5;
			const double Dist=FVector::Dist(Origen,Centro);
			if(Dist>Mejor) continue;
			FHitResult Hit;
			if(GetWorld()->LineTraceSingleByChannel(Hit,Origen,Centro,ECC_Visibility,Q) && Hit.GetActor()!=*It) continue;
			Mejor=Dist;
			Punto=Centro;
			Siguiente=*It;
		}
		if(!Siguiente) break;
		Alcanzados.Add(Siguiente);
		ArcoElectrico(Origen,Punto);
		if(GetOwner()->HasAuthority())
		{
			const float Salud=Siguiente->VidaActual();
			Golpear(Siguiente,Dano*Tempestad::Fraccion,Origen,EtiquetasJE::Ataque_Habilidad,FImpactoJE(),false);
			if(!IsValid(Siguiente) || Siguiente->VidaActual()<Salud) ++Saltos;
		}
		Origen=Punto;
	}
	if(Saltos)
	{
		SaltosConfirmados=Saltos;
		FinConfirmacionRayo=Reloj+1.1f;
	}
}

bool UKitFilo::PideRetroceso() const
{
	const auto* C=Personaje();
	if(!C) return false;
	const FVector Frente=FRotator(0,C->GetControlRotation().Yaw,0).Vector();
	FVector D=Movimiento ? Movimiento->DireccionPedida() : FVector::ZeroVector;
	if(D.IsNearlyZero()) D=C->GetLastMovementInputVector();
	return FVector::DotProduct(D,Frente)<-.3;
}

bool UKitFilo::SaltarUmbral(FVector D)
{
	auto* C=Personaje();
	const FVector Inicio=C->GetActorLocation();
	const auto* Capsula=C->GetCapsuleComponent();
	const auto Forma=Capsula->GetCollisionShape();
	const auto Canal=Capsula->GetCollisionObjectType();
	const FCollisionResponseParams Respuesta(Capsula->GetCollisionResponseToChannels());
	FCollisionQueryParams Q(SCENE_QUERY_STAT(SaltoUmbral),false,C);
	FHitResult Bloqueo;
	float Alcance=Tempestad::Paso;
	// Barrer la cápsula completa antes de mover al jugador. Retroceder hasta
	// encontrar apoyo si el destino cae en el vacío o en una pendiente vertical.
	if(GetWorld()->SweepSingleByChannel(Bloqueo,Inicio,Inicio+D*Alcance,FQuat::Identity,Canal,Forma,Q,Respuesta))
		Alcance=Bloqueo.Distance-4.f;
	auto* Mov=C->GetCharacterMovement();
	for(;Alcance>=40;Alcance-=25)
	{
		FVector Fin=Inicio+D*Alcance;
		if(Mov->IsMovingOnGround())
		{
			FHitResult Piso;
			if(!GetWorld()->SweepSingleByChannel(Piso,Fin,Fin-FVector(0,0,Mov->MaxStepHeight+6),FQuat::Identity,Canal,Forma,Q,Respuesta)
				|| !Mov->IsWalkable(Piso) || Cast<APawn>(Piso.GetActor())) continue;
			Fin.Z=Piso.Location.Z+2.;
		}
		if(GetWorld()->OverlapBlockingTestByChannel(Fin,FQuat::Identity,Canal,Forma,Q,Respuesta)) continue;
		if(!C->SetActorLocation(Fin,false,nullptr,ETeleportType::TeleportPhysics)) return false;
		Orla(Fin,-D,103,.24f,true);
		return true;
	}
	return false;
}
