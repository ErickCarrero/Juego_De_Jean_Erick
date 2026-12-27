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

// Blink, el salto de Destiny (Bungie, notas de la 6.2.0): se pulsa saltar en el aire y sustituye al doble salto.
// Hasta 5,25 m en la dirección de marcha, o hacia arriba sin dirección. La mira la sube hasta 5,25 m (decisión de Jean, Destiny usa 2,5) o la baja hasta 2,5 m.
// Lleva dos usos y ambos vuelven a la vez 2,2 s después del último. Corta la caída y se detiene ante un obstáculo.
bool UKitFilo::BlinkRecobrado() const
{
	// El servidor recibe los pasos con un poco de adelanto o de retraso respecto al dueño.
	const auto* C=Personaje();
	const float Margen=C && C->HasAuthority() && !C->IsLocallyControlled() ? .25f : 0.f;
	return Reloj-UltimoBlink>=Tempestad::BlinkRecarga-Margen;
}

bool UKitFilo::PuedeBlink() const
{
	const auto* C=Personaje();
	return C && bArcher && !EstaMuerto() && !bPasajero && !bEmpujaCarga && FinCenit<=0 && C->GetCharacterMovement()->IsFalling()
		&& Reloj-UltimoBlink>=.12f && (BlinkCargas>0 || BlinkRecobrado());
}

bool UKitFilo::Blink()
{
	if(!PuedeBlink()) return false;
	auto* C=Personaje();
	auto* Mov=C->GetCharacterMovement();
	const FVector Inicio=C->GetActorLocation();
	FVector Recorrido=FVector::UpVector*Tempestad::BlinkAlto;
	if(const FVector D=Mov->GetCurrentAcceleration().GetSafeNormal2D(); !D.IsNearlyZero())
	{
		// La cámara en tercera persona mira un poco hacia abajo: entre -20 y 5 grados el Blink sale recto.
		const float Mira=FRotator::NormalizeAxis(C->GetControlRotation().Pitch);
		const float Alto=Mira>5 ? FMath::Min(1.f,(Mira-5)/40) : Mira<-20 ? -FMath::Min(1.f,(-20-Mira)/40) : 0.f;
		Recorrido=D*Tempestad::BlinkLargo+FVector::UpVector*(Alto>0 ? Tempestad::BlinkAlto : Tempestad::BlinkBaja)*Alto;
	}
	const auto* Capsula=C->GetCapsuleComponent();
	const auto Forma=Capsula->GetCollisionShape();
	const auto Canal=Capsula->GetCollisionObjectType();
	const FCollisionResponseParams Respuesta(Capsula->GetCollisionResponseToChannels());
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BlinkArcher),false,C);
	auto Llegada=[&](const FVector& Tramo)
	{
		FHitResult H;
		if(!GetWorld()->SweepSingleByChannel(H,Inicio,Inicio+Tramo,FQuat::Identity,Canal,Forma,Q,Respuesta)) return Inicio+Tramo;
		return Inicio+Tramo.GetSafeNormal()*FMath::Max(0.,H.Distance-3.);
	};
	FVector Fin=Llegada(Recorrido);
	// Mirar al suelo no debe comerse el viaje: si la bajada choca antes, sale recto.
	if(Recorrido.Z<0)
		if(const FVector Recto=Llegada(FVector(Recorrido.X,Recorrido.Y,0)); FVector::Dist2D(Inicio,Recto)>FVector::Dist2D(Inicio,Fin)) Fin=Recto;
	if(FVector::Dist(Inicio,Fin)<40 || !C->SetActorLocation(Fin,false,nullptr,ETeleportType::TeleportPhysics)) return false;
	// Hacia arriba conserva lo que quedara de subida: pulsar pronto no resta altura. PROVISIONAL.
	Mov->Velocity.Z=Recorrido.Z>0 ? FMath::Max(0.,Mov->Velocity.Z) : 0.;
	if(BlinkRecobrado()) BlinkCargas=2;
	BlinkCargas=FMath::Max(0,BlinkCargas-1);
	UltimoBlink=Reloj;
	if(Movimiento) Movimiento->TrasBlink(Inicio-Fin);
	EfectosBlink(Inicio,Fin);
	if(Explorador.IsValid() && C->HasAuthority()) Explorador->VerBlink(Inicio,Fin);
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaBlink")) || FParse::Param(FCommandLine::Get(),TEXT("RedQA")))
		UE_LOG(LogTemp,Display,TEXT("BLINK autoridad=%d largo=%.0f alto=%.0f cargas=%d"),C->HasAuthority(),FVector::Dist2D(Inicio,Fin),Fin.Z-Inicio.Z,BlinkCargas);
	return true;
}

void UKitFilo::EfectosBlink(FVector Inicio,FVector Fin)
{
	auto* C=Personaje();
	const FVector D=(Fin-Inicio).GetSafeNormal();
	// Desaparece en humo oscuro, el aire se cierra tras él y vuelve a salir al otro lado.
	OcultarBlink(true);
	FTimerHandle Volver;
	GetWorld()->GetTimerManager().SetTimer(Volver,FTimerDelegate::CreateWeakLambda(this,[this](){OcultarBlink(false);}),.075f,false);
	Orla(Inicio,D,92,.17f,true);
	Orla(Fin,D,54,.17f,false,-1);
	AEfectoNiebla::Crear(GetWorld(),Inicio,.95f,.46f,9,true);
	AEfectoNiebla::Crear(GetWorld(),Fin,.62f,.30f,7,true);
	const int32 N=FMath::CeilToInt32(FVector::Dist(Inicio,Fin)/110.);
	for(int32 I=1;I<N;++I)
		AEfectoNiebla::Crear(GetWorld(),FMath::Lerp(Inicio,Fin,double(I)/N)+FVector(0,0,FMath::FRandRange(-34.f,34.f)),.42f,.20f+.02f*I,3,true);
	if(C->IsLocallyControlled())
	{
		AudioJE::Local(C,TEXT("Archer_Blink"),.72f);
		Vibrar(.28f,.2f,.09f);
	}
	else AudioJE::Mundo(C,TEXT("Archer_Blink"),Fin,.7f);
}

// -PruebaTecho -ArcherQA: subir desde el muelle al techo de la nave con distintos ritmos de pulsación.
void UKitFilo::PrepararPruebaTecho()
{
	bPrueba=true;
	struct FIntento { const TCHAR* Nombre; float Arriba,Lado; };
	static const FIntento Intentos[]={{TEXT("en_lo_alto"),.95f,1.2f},{TEXT("rapido"),.2f,1.1f},{TEXT("tarde"),1.2f,1.5f},{TEXT("sin_segundo"),.5f,-1.f}};
	Despues(4.f,[this](){ if(!bArcher) ElegirArcher(true); });
	for(int32 I=0;I<4;++I)
	{
		const float T=6.f+I*6.f;
		const FIntento X=Intentos[I];
		auto Local=[this](FVector& Donde)->ANaveExterior*
		{
			for(TActorIterator<ANaveExterior> N(GetWorld());N;++N)
				if(!N->IsHidden()){ Donde=N->GetActorTransform().InverseTransformPosition(Personaje()->GetActorLocation()); return *N; }
			return nullptr;
		};
		auto Tocar=[this](){ if(auto* J=Cast<AJeanErickCharacter>(Personaje())){ J->DoJumpStart(); Despues(.05f,[J](){J->DoJumpEnd();}); } };
		Despues(T,[this,Local](){
			FVector P;
			auto* N=Local(P);
			if(!N) return;
			PruebaMover=FVector::ZeroVector;
			const FTransform M=N->GetActorTransform();
			Personaje()->GetCharacterMovement()->StopMovementImmediately();
			Personaje()->SetActorLocation(M.TransformPosition(FVector(200,620,110)),false,nullptr,ETeleportType::TeleportPhysics);
			if(auto* PC=Cast<APlayerController>(Personaje()->GetController())) PC->SetControlRotation(FRotator(-8,M.TransformVector(FVector(0,-1,0)).Rotation().Yaw,0));
		});
		Despues(T+.9f,[this,I](){Foto(FString::Printf(TEXT("techo_%d_a"),I));});
		Despues(T+1.f,Tocar);
		Despues(T+1.f+X.Arriba,Tocar);
		const float Avanza=X.Lado>0 ? X.Lado : X.Arriba+.15f;
		Despues(T+1.f+Avanza-.03f,[this,Local](){ FVector P; if(auto* N=Local(P)) PruebaMover=N->GetActorTransform().TransformVector(FVector(0,-1,0)); });
		if(X.Lado>0) Despues(T+1.f+X.Lado,Tocar);
		Despues(T+1.f+Avanza+.32f,[this](){PruebaMover=FVector::ZeroVector;});
		for(float Paso=0;Paso<2.4f;Paso+=.2f)
			Despues(T+1.f+Paso,[this,Local,X,Paso](){ FVector P; Local(P); UE_LOG(LogTemp,Display,TEXT("TECHO_PASO %s t=%.1f lado=%.0f pies=%.0f"),X.Nombre,Paso,P.Y,P.Z-96); });
		Despues(T+4.6f,[this,Local,X,I](){
			FVector P; Local(P);
			const float Pies=P.Z-96;
			UE_LOG(LogTemp,Display,TEXT("TECHO_PRUEBA %s ok=%d pies=%.0f lado=%.0f suelo=%d"),X.Nombre,Pies>700 && Personaje()->GetCharacterMovement()->IsMovingOnGround(),Pies,P.Y,Personaje()->GetCharacterMovement()->IsMovingOnGround());
			Foto(FString::Printf(TEXT("techo_%d_b"),I));
		});
	}
	Despues(31.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
}

void UKitFilo::OcultarBlink(bool Fuera)
{
	// Solo vuelve lo que se escondió aquí: el cuerpo de Filo sigue oculto mientras se juega con Archer.
	if(!Fuera)
	{
		for(auto Parte:OcultasBlink) if(Parte.IsValid()) Parte->SetHiddenInGame(false);
		OcultasBlink.Reset();
		return;
	}
	auto* C=Personaje();
	if(!C || !OcultasBlink.IsEmpty()) return;
	TInlineComponentArray<USkeletalMeshComponent*> Partes(C);
	for(auto* M:Partes) if(!M->bHiddenInGame) OcultasBlink.Add(M);
	for(auto Arma:ArmasArcher) if(Arma && !Arma->bHiddenInGame) OcultasBlink.Add(Arma);
	for(auto Parte:OcultasBlink) Parte->SetHiddenInGame(true);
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
