// Coordenadas locales de Pozo.py, Operaciones.py y las galerías. Cada propuesta
// se contrasta con la colisión del nivel ya montado antes de colocar nada.
namespace RepartoVeta
{
	enum ESector { Colonia, Tunel, Pozo, Galerias, Alta1, Alta2, Operaciones, Baja1, Baja2, Baja3, Gruta, Repisa, Sima, Total };
	// La rampa del segundo anillo inferior da hasta 4,4 cm en los apoyos.
	constexpr double ToleranciaPie(int32 Sector){return Sector==Baja2 ? 4.5 : 2.;}
	const TCHAR* const Nombres[]={TEXT("colonia"),TEXT("tunel"),TEXT("pozo"),TEXT("galerias"),
		TEXT("alta1"),TEXT("alta2"),TEXT("operaciones"),TEXT("baja1"),TEXT("baja2"),TEXT("baja3"),TEXT("gruta"),TEXT("repisa"),TEXT("sima")};

	struct FSitio { FVector Eje, Lateral; };
	FSitio Proponer(int32 Sector,FRandomStream& Azar,bool Fauna)
	{
		auto R=[&](float A,float B){return Azar.FRandRange(A,B);};
		const double S=Azar.RandRange(0,1)?1.:-1.;
		auto Recta=[&](FVector Eje,double D)->FSitio {return {Eje,Eje+FVector(0,S*D,0)};};
		switch(Sector)
		{
		case Colonia:
			return Recta(FVector(R(-2840,3320),0,0),R(240,735));
		case Tunel:
			return Recta(FVector(R(-11600,-8510),2350,0),R(180,345));
		case Pozo:
		{
			const int32 I=Azar.RandRange(0,11);
			const FVector Eje=DescansoVeta(I);
			return {Eje,EnPozo(I+.15,4500+S*R(190,283),Eje.Z)};
		}
		case Galerias:
		{
			const int32 Indices[]={5,8,10};
			const int32 I=Indices[Azar.RandRange(0,2)];
			const bool Fondo=Azar.RandRange(0,1)!=0;
			const double X=Fondo?R(3440,3940):R(1260,1690);
			const double Z=Fondo?550:0;
			return {EnGaleria(I,X,0,Z),EnGaleria(I,X,S*R(264,640),Z)};
		}
		case Alta1: case Alta2:
		{
			const double Z=Sector==Alta1?1740:3620;
			if(Fauna)
			{
				const int32 I=Azar.RandRange(3,18);
				// El tablero entre dos vértices es una cuerda recta.
				return Recta(FMath::Lerp(EnPozo(I,4860,Z),EnPozo(I+1,4860,Z),double(R(.08f,.92f))),0);
			}
			if(Azar.RandRange(0,2)!=0)
			{
				// Andenes al final de la vía (Frentes.py). La cara de apertura
				// queda del lado de la pasarela, fuera del tope y la maquinaria.
				const int32 K=S>0?3:19;
				const FVector Fin=EnPozo(K,4860,Z);
				const FRotator Giro(0,K*15+90*S,0);
				if(K==3) return {Fin+Giro.RotateVector(FVector(78,-132,0)),
					Fin+Giro.RotateVector(FVector(R(-31,98),R(-510,-362),0))};
				return {Fin+Giro.RotateVector(FVector(-136,-108,0)),
					Fin+Giro.RotateVector(FVector(R(86,254),R(-305,-163),0))};
			}
			// Puente transversal de cada vía. El carril ocupa el anillo exterior.
			const FVector Eje(10600,R(-3610,3610),Z);
			return {Eje-FVector(0,S*222,0),Eje+FVector(S*51,0,0)};
		}
		case Operaciones:
			return Recta(FVector(R(7230,9440),-1250,3620),R(220,639));
		case Baja1: case Baja2: case Baja3:
		{
			const int32 N=Sector-Baja1;
			const int32 I=Azar.RandRange(0,23);
			const double Radio=4580-110*N;
			auto Z=[&](double T){return -3980-1880*N+300*FMath::Sin(T*UE_DOUBLE_PI/4+N);};
			if((I==3 || I==4) && N!=1)
			{
				// Dejar el centro de los pequeños saltos de mantenimiento libre.
				const double T=I+(S>0?.25:.75);
				const FVector Eje=EnPozo(T,Radio,Z(T));
				return {Eje,EnPozo(T,Radio+S*114,Z(T))};
			}
			const double T=R(.09f,.91f);
			const FVector Eje=FMath::Lerp(EnPozo(I,Radio,Z(I)),EnPozo(I+1,Radio,Z(I+1)),T);
			const FVector Normal=(EnPozo(I+.5,1,0)-FVector(8450,0,0));
			return {Eje,Eje+Normal*(S*R(156,168))};
		}
		case Gruta:
			if(Azar.RandRange(0,3)==0) return Recta(FVector(R(13100,14550),0,-3000),R(210,655));
			return Recta(FVector(Azar.RandRange(0,1)?R(17250,20250):R(21250,22450),0,-3700),R(245,740));
		case Repisa:
			// La repisa de roca tras las tres losas abatibles es fija.
			return Recta(FVector(R(23400,23700),0,-3180),R(240,397));
		default:
			return Recta(BocaSima+FVector(R(795,8800),0,0),R(285,810));
		}
	}

	int32 Escalar(int32 Base,int32 Jugadores)
	{
		return Base+FMath::DivideAndRoundUp(Base*(Jugadores-1),2);
	}
}

bool APlanetaMinas::SoporteVeta(const FHitResult& H) const
{
	const UPrimitiveComponent* C=H.GetComponent();
	return C && H.GetActor()==this && C!=PisoElevador && C!=CoronaVeta &&
		!Plataformas.ContainsByPredicate([C](const FPlataforma& T){return T.Pieza==C;});
}

void APlanetaMinas::CompletarCofres(int32 Meta,const TArray<FVector>& Anteriores)
{
	namespace RV=RepartoVeta;
	const FTransform Mundo=GetActorTransform();
	FCollisionQueryParams Q(SCENE_QUERY_STAT(AccesoCofre),false);
	auto Piso=[&](FVector Local,FVector& Salida){
		const FVector W=Mundo.TransformPosition(Local);
		FHitResult H;
		if(!GetWorld()->LineTraceSingleByChannel(H,W+FVector(0,0,105),W-FVector(0,0,96),ECC_Visibility,Q)
			|| H.bStartPenetrating || H.ImpactNormal.Z<.89f || !SoporteVeta(H)) return false;
		Salida=Mundo.InverseTransformPosition(H.ImpactPoint);
		return FMath::Abs(Salida.Z-Local.Z)<39;
	};
	auto Acceso=[&](int32 Sector,const RV::FSitio& Sitio,FVector& Pos,FVector& Frente,FVector& Inicio){
		if(!Piso(Sitio.Lateral,Pos)) return false;
		for(int X:{-68,68}) for(int Y:{-42,42})
		{
			FVector Apoyo;
			if(!Piso(Pos+FVector(X,Y,0),Apoyo) || FMath::Abs(Apoyo.Z-Pos.Z)>12) return false;
		}
		// Las esquinas exteriores no coinciden con las cuatro patas de CrearBotin.py.
		// Rechazar los bordes de rampa que dejan una pata suspendida o enterrada.
		for(int X:{-54,54}) for(int Y:{-28,28})
		{
			FVector Pie;
			if(!Piso(Pos+FVector(X,Y,0),Pie) || FMath::Abs(Pie.Z-Pos.Z)>RV::ToleranciaPie(Sector)) return false;
		}
		if(GetWorld()->OverlapBlockingTestByChannel(Mundo.TransformPosition(Pos+FVector(0,0,86)),
			Mundo.GetRotation(),ECC_Pawn,FCollisionShape::MakeBox(FVector(79,59,79)),Q)) return false;
		const FVector HaciaEje=(Sitio.Eje-Pos).GetSafeNormal2D();
		const FVector Destino=Pos+HaciaEje*144.;
		// El apoyo más cercano puede estar en un lateral de un puente muy estrecho.
		if(!Piso(FVector::Dist2D(Sitio.Eje,Pos)<144 ? Destino : Sitio.Eje,Inicio)) return false;
		const int32 Pasos=FMath::Max(1,FMath::CeilToInt(FVector::Dist2D(Inicio,Destino)/42.));
		Frente=Inicio;
		for(int32 I=1;I<=Pasos;++I)
		{
			FVector Actual;
			if(!Piso(FMath::Lerp(Inicio,Destino,double(I)/Pasos),Actual) || FMath::Abs(Actual.Z-Frente.Z)>28.) return false;
			const FVector Altura(0,0,106);
			if(GetWorld()->SweepTestByChannel(Mundo.TransformPosition(Frente+Altura),Mundo.TransformPosition(Actual+Altura),
				FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(44,96),Q)) return false;
			Frente=Actual;
		}
		// Comprobar tambien el acceso recto entre los extremos en las pendientes de la gruta.
		const FVector Centro(0,0,106);
		if(GetWorld()->SweepTestByChannel(Mundo.TransformPosition(Inicio+Centro),Mundo.TransformPosition(Frente+Centro),
			FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(44,96),Q)) return false;
		return FMath::Abs(Frente.Z-Pos.Z)<=30 && !GetWorld()->LineTraceTestByChannel(
			Mundo.TransformPosition(Frente+FVector(0,0,96)),Mundo.TransformPosition(Pos+FVector(0,0,114)),ECC_Visibility,Q);
	};

	static_assert(UE_ARRAY_COUNT(BotinVeta::Grado)==UComponenteEquipoJE::TotalVeta);
	int32 Premios[]={0,1,2,3,5};
	// Dos comunes, dos raros y un épico por tanda. No repetir trofeos hasta agotar la bolsa.
	TArray<int32> Trofeos;
	TArray<int32> Orden;
	for(int32 I=0;I<RV::Total;++I) Orden.Add(I);
	auto Barajar=[&](){
		for(int32 I=Orden.Num()-1;I>0;--I) Orden.Swap(I,AzarFauna.RandRange(0,I));
	};
	Barajar();
	if(Cofres.IsEmpty())
	{
		// Garantizar un primer hallazgo en superficie y acceso a las dos ramas
		// del ferrocarril, sin que el tamaño de una zona absorba todo el botín.
		Orden.Swap(0,Orden.Find(RV::Colonia));
		Orden.Swap(1,Orden.Find(AzarFauna.RandRange(RV::Alta1,RV::Alta2)));
		Orden.Swap(2,Orden.Find(AzarFauna.RandRange(RV::Baja1,RV::Baja3)));
	}
	else
	{
		// Un segundo jugador abre primero las zonas que quedaron sin botín.
		Orden.StableSort([&](int32 A,int32 B){
			auto Ocupado=[&](int32 I){return Cofres.ContainsByPredicate([&](const FCofreVeta& C){return C.Sector==I;});};
			return !Ocupado(A) && Ocupado(B);
		});
	}
	const bool Red=FParse::Param(FCommandLine::Get(),TEXT("RedVeta"));
	for(int32 Vuelta=0;Vuelta<4 && Cofres.Num()<Meta;++Vuelta)
	{
		if(Vuelta) Barajar();
		for(const int32 Preferido:Orden)
		{
			if(Cofres.Num()>=Meta) break;
			// Si el primer anillo queda descartado por pendientes o barandas,
			// probar los otros dos antes de ceder el puesto a una sala.
			const bool BuscarAnillo=Preferido>=RV::Baja1 && Preferido<=RV::Baja3 &&
				!Cofres.ContainsByPredicate([](const FCofreVeta& C){return C.Sector>=RV::Baja1 && C.Sector<=RV::Baja3;});
			for(int32 Intento=0;Intento<(BuscarAnillo?192:64);++Intento)
			{
				const int32 Sector=BuscarAnillo ? RV::Baja1+(Preferido-RV::Baja1+Intento/64)%3 : Preferido;
				if(!Vuelta && Cofres.ContainsByPredicate([&](const FCofreVeta& C){return C.Sector==Sector;})) break;
				const auto Sitio=RV::Proponer(Sector,AzarFauna,false);
				const FVector& Lugar=Sitio.Lateral;
				if(Cofres.ContainsByPredicate([&](const FCofreVeta& C){return FVector::Dist(Lugar,C.Pos)<(Vuelta>1?680:1350);})
					|| Anteriores.ContainsByPredicate([&](FVector A){return FVector::Dist(A,Lugar)<(Intento<44?700:160);})
					|| Trampas.ContainsByPredicate([&](const FTrampaVeta& M){return FVector::Dist(M.Pos,Lugar)<420;})
					|| (bDormida && FVector::Dist(ArenaIria,Lugar)<665)
					|| Monstruos.ContainsByPredicate([&](const auto& M){return M.IsValid() && M->EstaVivo()
						&& FVector::Dist(M->GetActorLocation(),Mundo.TransformPosition(Lugar))<330;})) continue;
				if(Rieles.ContainsByPredicate([&](const FTramoVia& T){
					return FVector::DistSquared(Lugar,FMath::ClosestPointOnSegment(Lugar,T.A,T.B))<155*155;})) continue;
				FVector Pos,Frente,Inicio;
				if(!Acceso(Sector,Sitio,Pos,Frente,Inicio)) continue;
				// E atiende primero al cofre. Separar su alcance abierto (257 cm)
				// del de una muestra (200 cm), incluso en el frente de acceso.
				const FVector CentroCofre=Mundo.TransformPosition(Pos);
				if(RecursosVeta.ContainsByPredicate([&](const auto& R){
					return R.IsValid() && !R->EstaCargada() && !R->bEnJaula
						&& FVector::DistSquared(CentroCofre,R->GetActorLocation())<465.*465.;
				})) continue;
				const int32 Turno=Cofres.Num()%UE_ARRAY_COUNT(Premios);
				if(Turno==0) for(int32 I=UE_ARRAY_COUNT(Premios)-1;I>0;--I) Swap(Premios[I],Premios[AzarFauna.RandRange(0,I)]);
				FCofreVeta& C=Cofres.AddDefaulted_GetRef();
				C.Id=Premios[Turno];
				if(C.Id==5)
				{
					if(Trofeos.IsEmpty()) for(int32 Id:BotinVeta::Epicos) Trofeos.Add(Id);
					const int32 Indice=AzarFauna.RandRange(0,Trofeos.Num()-1);
					C.Id=Trofeos[Indice];
					Trofeos.RemoveAtSwap(Indice);
				}
				C.Pos=Pos; C.Grado=BotinVeta::Grado[C.Id]; C.Acceso=Inicio; C.Frente=Frente; C.Sector=Sector;
				UE_LOG(LogTemp,Display,TEXT("VETA_SORTEO id=%d grado=%d pos=%s zona=%s"),C.Id,C.Grado,*Pos.ToString(),RV::Nombres[Sector]);
				if(Red) ABotinRedVeta::Crear(this,Pos,C.Grado,true,Inicio.Y>Pos.Y,C.Id);
				else
				{
					C.Caja=PiezaBotin(this,TEXT("Cofre"),Pos,C.Grado);
					C.Tapa=PiezaBotin(this,TEXT("Tapa"),Pos+FVector(0,0,61),C.Grado);
					auto* Caja=NewObject<UBoxComponent>(this);
					Caja->SetupAttachment(Raiz);
					Caja->SetRelativeLocation(Pos+FVector(0,0,44));
					Caja->SetBoxExtent(FVector(71,46,44));
					Caja->SetCollisionProfileName(TEXT("BlockAllDynamic"));
					Caja->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
					Caja->RegisterComponent();
					C.Tope=Caja;
				}
				break;
			}
		}
	}
#if !UE_BUILD_SHIPPING
	if((FParse::Param(FCommandLine::Get(),TEXT("GaleriaArcherQA")) || FParse::Param(FCommandLine::Get(),TEXT("GaleriaFiloQA"))) && FParse::Param(FCommandLine::Get(),TEXT("PruebaMinaViva")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		const int32 Indice=Cofres.IndexOfByPredicate([](const FCofreVeta& C){return C.Sector==RepartoVeta::Galerias;});
		if(Indice!=INDEX_NONE) Cofres.Swap(0,Indice);
		UE_LOG(LogTemp,Display,TEXT("GALERIA_QA indice=%d"),Indice);
	}
#endif
	if(Cofres.Num()<Meta) UE_LOG(LogTemp,Warning,TEXT("VETA_SORTEO sin apoyo suficiente: %d/%d"),Cofres.Num(),Meta);
}

void APlanetaMinas::CrearCentinela()
{
	namespace RV=RepartoVeta;
	Guardianes[0].Reset();
	TArray<int32> Sectores={RV::Pozo,RV::Galerias,RV::Operaciones,RV::Gruta,RV::Tunel,RV::Colonia};
	while(!Sectores.IsEmpty())
	{
		const int32 I=AzarFauna.RandRange(0,Sectores.Num()-1);
		const int32 Sector=Sectores[I];
		Sectores.RemoveAtSwap(I);
		for(int32 J=0;J<32;++J)
		{
			auto Sitio=RV::Proponer(Sector,AzarFauna,true);
			FVector Pos=Sitio.Lateral;
			if(FVector::Dist(Pos,Plataforma)<4200 || FVector::Dist(Pos,ArenaIria)<950
				|| (J<24 && FVector::Dist(Pos,UltimoCentinela)<1650)
				|| Rieles.ContainsByPredicate([&](const FTramoVia& Tramo){
					return FVector::DistSquared(Pos,FMath::ClosestPointOnSegment(Pos,Tramo.A,Tramo.B))<175*175;})
				|| !LugarFauna(Pos,101)) continue;
			const FTransform Mundo=GetActorTransform();
			const FVector Frente=Mundo.TransformPosition(Sitio.Eje+FVector(0,0,96));
			const FVector Centro=Mundo.TransformPosition(Pos+FVector(0,0,96));
			if(GetWorld()->LineTraceTestByChannel(Centro,Frente,ECC_Visibility)) continue;
			const FTransform T(FRotator(0,(Frente-Centro).Rotation().Yaw,0),Mundo.TransformPosition(Pos+FVector(0,0,48)),FVector(1.45));
			auto* M=GetWorld()->SpawnActorDeferred<AMonstruoPrueba>(AMonstruoPrueba::StaticClass(),T,this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			if(!M) continue;
			M->RangoVeta=ETipoEnemigoJE::MiniJefe;
			M->FinishSpawning(T);
			if(bPacifico) M->PausarHostilidad(true);
			Guardianes[0]=M;
			Monstruos.Add(M);
			UltimoCentinela=Pos;
			UE_LOG(LogTemp,Display,TEXT("CENTINELA_VETA zona=%s pos=%s"),RV::Nombres[Sector],*Pos.ToString());
			return;
		}
	}
	UE_LOG(LogTemp,Warning,TEXT("CENTINELA_VETA sin espacio en los sectores previstos"));
}

void APlanetaMinas::PoblarFauna(int32 Cantidad)
{
	namespace RV=RepartoVeta;
	TArray<int32> Sectores;
	// La Sima tiene su población propia, que despierta al abrir el pozo.
	for(int32 I=0;I<RV::Sima;++I) Sectores.Add(I);
	const int32 Inicio=Monstruos.Num();
	for(int32 Ronda=0;Ronda<4 && Monstruos.Num()-Inicio<Cantidad;++Ronda)
	{
		for(int32 I=Sectores.Num()-1;I>0;--I) Sectores.Swap(I,AzarFauna.RandRange(0,I));
		for(const int32 Sector:Sectores)
		{
			if(Monstruos.Num()-Inicio>=Cantidad) break;
			for(int32 Intento=0;Intento<10;++Intento)
			{
				const auto Sitio=RV::Proponer(Sector,AzarFauna,true);
				const bool Lateral=Sector==RV::Repisa || Sector==RV::Galerias || Sector==RV::Gruta || Sector==RV::Operaciones || Sector==RV::Colonia;
				if(!CrearFauna(Lateral?Sitio.Lateral:Sitio.Eje,FMath::Max(1,NivelActual),false)) continue;
				const FVector Pos=GetActorTransform().InverseTransformPosition(Monstruos.Last()->GetActorLocation());
				UE_LOG(LogTemp,Display,TEXT("PATRULLA_VETA zona=%s pos=%s"),RV::Nombres[Sector],*Pos.ToString());
				break;
			}
		}
	}
	UE_LOG(LogTemp,Display,TEXT("REPARTO_VETA jugadores=%d cofres=%d nuevos=%d objetivo=%d"),MaxJugadores,Cofres.Num(),Monstruos.Num()-Inicio,Cantidad);
}

void APlanetaMinas::ActualizarPatrulla(float Dt)
{
	TArray<APawn*,TInlineAllocator<2>> Activos;
	TArray<UComponentePartidaJE*,TInlineAllocator<2>> Relojes;
	bool EnMision=false;
	int32 Jugadores=0;
	for(auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
	{
		if(!It->IsValid()) continue;
		APawn* P=It->Get()->GetPawn();
		if(!P) continue;
		auto* K=P->FindComponentByClass<UKitFilo>();
		if(!K) continue;
		++Jugadores;
		if(K->EnPatrulla() && K->DatosPartida()) Relojes.Add(K->DatosPartida());
		if(K->EstaMuerto() || K->EsperandoSalida() || !K->Zona || K->Zona()!=UKitFilo::EZona::Veta || K->ControlBloqueado()) continue;
		EnMision=true;
		if(Contiene(P->GetActorLocation()) && GetActorTransform().InverseTransformPosition(P->GetActorLocation()).Z>CotaPaso) Activos.Add(P);
	}
	// Un reloj por patrulla. No acelerar con dos jugadores ni perder niveles al
	// cambiar el foco de las oleadas, morir uno o llegar tarde a la partida.
	if(!Relojes.IsEmpty())
	{
		if(EnMision) TiempoPatrulla+=Dt;
		for(auto* P:Relojes) P->SincronizarTiempoPatrulla(TiempoPatrulla);
	}
	if(Jugadores>MaxJugadores)
	{
		// Solo añadir la diferencia una vez por expedición, aunque alguien se reconecte.
		const int32 Extra=RepartoVeta::Escalar(19,Jugadores)-RepartoVeta::Escalar(19,MaxJugadores);
		MaxJugadores=Jugadores;
		CompletarCofres(RepartoVeta::Escalar(10,Jugadores),{});
		PoblarFauna(Extra);
		if(bNidoPoblado) PoblarSima();
#if !UE_BUILD_SHIPPING
		// Ensayo en servidor aislado, sin esperar los 60 s del taladro.
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaReparto")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA"))
			&& FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
		{
			PoblarSima();
			PoblarSima();
			UE_LOG(LogTemp,Display,TEXT("NIDO_REPARTO jugadores=%d aranas=%d nahra=%d"),MaxJugadores,Aranas.Num(),Matriarca.IsValid());
		}
#endif
	}
	if(bPacifico || Activos.IsEmpty()) return;
	APawn* Foco=Activos[TurnoOla%Activos.Num()];
	const FVector Pie=GetActorTransform().InverseTransformPosition(Foco->GetActorLocation()-FVector(0,0,Foco->GetSimpleCollisionHalfHeight()));
	Reforzar(Dt,Foco,Pie,Jugadores);
}

#if !UE_BUILD_SHIPPING
// Repartos independientes sobre el nivel ya montado. Medir con todos los topes presentes.
// Solo para el piloto de ensayo. Comprobar cada tramo con la cápsula del jugador.
bool APlanetaMinas::PasoNidoQA(APawn* P,FVector& Destino) const
{
	const FVector Inicio=P->GetActorLocation();
	const double Alto=P->GetSimpleCollisionHalfHeight(), Radio=P->GetSimpleCollisionRadius();
	const FCollisionShape Forma=FCollisionShape::MakeCapsule(Radio,Alto-5.);
	const FCollisionQueryParams Q(SCENE_QUERY_STAT(NidoPaso),false,P);
	const int N=FMath::Max(1,FMath::CeilToInt(FVector::Dist2D(Inicio,Destino)/80.));
	FVector Anterior=Inicio;
	for(int I=1;I<=N;++I)
	{
		FVector Centro=FMath::Lerp(Inicio,Destino,double(I)/N);
		Centro.Z=Anterior.Z-Alto;
		FHitResult Piso;
		if(!GetWorld()->LineTraceSingleByChannel(Piso,Centro+FVector(0,0,38),Centro-FVector(0,0,38),ECC_Visibility,Q)
			|| !SoporteVeta(Piso) || Piso.ImpactNormal.Z<.85) return false;
		const FVector Local=GetActorTransform().InverseTransformPosition(Piso.ImpactPoint);
		for(const auto& M:Trampas)
			if(M.Reloj>=0 && FVector::DistSquared(Local,M.Pos)<260.*260.) return false;
		Centro=Piso.ImpactPoint+FVector(0,0,Alto+2.);
		if(GetWorld()->SweepTestByChannel(Anterior,Centro,FQuat::Identity,ECC_Pawn,Forma,Q)) return false;
		Anterior=Centro;
	}
	Destino=Anterior;
	return true;
}

void APlanetaMinas::RevisarRepartos()
{
	namespace RV=RepartoVeta;
	const FTransform Mundo=GetActorTransform();
	const FRandomStream Original=AzarFauna;
	int Fallos=0,Total=0,Minas=0,Cercanas=0,PeorSemilla=0;
	int Desnivelados=0;
	double MaxHueco=0;
	auto Hueco=[&](FVector Base,UBoxComponent* Tope){
		FCollisionQueryParams Q(SCENE_QUERY_STAT(PatasCofreQA),false);
		if(Tope) Q.AddIgnoredComponent(Tope);
		double Error=0;
		for(int X:{-54,54}) for(int Y:{-28,28})
		{
			const FVector Pie=Mundo.TransformPosition(Base+FVector(X,Y,0));
			FHitResult H;
			if(!GetWorld()->LineTraceSingleByChannel(H,Pie+FVector(0,0,18),Pie-FVector(0,0,18),ECC_Visibility,Q)
				|| !SoporteVeta(H)) return 99.;
			Error=FMath::Max(Error,FMath::Abs(Pie.Z-H.ImpactPoint.Z));
		}
		return Error;
	};
	double Minima=1.e9,Gruta=1.e9;
	TSet<int32> Sectores;
	int32 Cantidad=32;
	FParse::Value(FCommandLine::Get(),TEXT("SemillasQA="),Cantidad);
	Cantidad=FMath::Clamp(Cantidad,1,256);
	for(int Semilla=1;Semilla<=Cantidad;++Semilla)
	{
		AzarFauna.Initialize(Semilla);
		DistribuirBotin(Semilla);
		bool Alta=false,Baja=false,Colonia=false;
		int Bloqueados=0,Inseguras=0;
		for(const auto& C:Cofres)
		{
			Sectores.Add(C.Sector);
			for(const auto& R:RecursosVeta)
			{
				if(!R.IsValid() || R->EstaCargada() || R->bEnJaula) continue;
				const double D=FVector::Dist(Mundo.TransformPosition(C.Pos),R->GetActorLocation());
				if(D<=457.)
				{
					++Inseguras;
					UE_LOG(LogTemp,Display,TEXT("COFRE_MUESTRA_QA semilla=%d distancia=%.1f"),Semilla,D);
				}
			}
			const double Error=Hueco(C.Pos,C.Tope.Get());
			if(Error>MaxHueco) UE_LOG(LogTemp,Display,TEXT("PATAS_QA semilla=%d zona=%s cm=%.2f pos=%s"),Semilla,RV::Nombres[C.Sector],Error,*C.Pos.ToString());
			MaxHueco=FMath::Max(MaxHueco,Error);
			if(Error>RV::ToleranciaPie(C.Sector)){++Desnivelados; ++Inseguras;}
			Alta|=C.Sector==RV::Alta1 || C.Sector==RV::Alta2;
			Baja|=C.Sector>=RV::Baja1 && C.Sector<=RV::Baja3;
			Colonia|=C.Sector==RV::Colonia;
			const FVector Inicio=Mundo.TransformPosition(C.Acceso+FVector(0,0,106));
			const FVector Fin=Mundo.TransformPosition(C.Frente+FVector(0,0,106));
			if(GetWorld()->SweepTestByChannel(Inicio,Fin,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(44,96)) ||
				GetWorld()->LineTraceTestByChannel(Fin,Mundo.TransformPosition(C.Pos+FVector(0,0,114)),ECC_Visibility))
			{
				++Bloqueados;
				UE_LOG(LogTemp,Display,TEXT("ACCESO_QA n=%d zona=%s acceso=%s frente=%s pos=%s"),Semilla,RV::Nombres[C.Sector],*C.Acceso.ToString(),*C.Frente.ToString(),*C.Pos.ToString());
			}
		}
		for(const auto& M:Trampas)
		{
			double Margen=1.e9;
			for(const auto& R:RecursosVeta)
			{
				if(!R.IsValid()) continue;
				const FVector Pieza=Mundo.InverseTransformPosition(R->GetActorLocation());
				if(FMath::Abs(Pieza.Z-M.Pos.Z)>250.) continue;
				const double D=FVector::Dist2D(Pieza,M.Pos);
				Margen=FMath::Min(Margen,D);
				if(Pieza.X>22100 && D<Gruta){Gruta=D;PeorSemilla=Semilla;}
			}
			Minima=FMath::Min(Minima,Margen);
			if(Margen<420.){++Cercanas;++Inseguras;}
			FHitResult H;
			const FVector W=Mundo.TransformPosition(M.Pos);
			if(!GetWorld()->LineTraceSingleByChannel(H,W+FVector(0,0,8),W-FVector(0,0,8),ECC_Visibility) ||
				!SoporteVeta(H) || Rieles.ContainsByPredicate([&](const FTramoVia& R){
					return FVector::DistSquared(M.Pos,FMath::ClosestPointOnSegment(M.Pos,R.A,R.B))<200*200;}))
			{
				++Inseguras;
				UE_LOG(LogTemp,Display,TEXT("APOYO_QA n=%d pos=%s base=%s"),Semilla,*M.Pos.ToString(),*GetNameSafe(H.GetComponent()));
			}
		}
		Total+=Cofres.Num();
		Minas+=Trampas.Num();
		if(Cofres.Num()!=10 || !Alta || !Baja || !Colonia || Bloqueados || Inseguras || Trampas.Num()!=5)
		{
			++Fallos;
			UE_LOG(LogTemp,Display,TEXT("SEMILLA_QA n=%d cofres=%d alta=%d baja=%d colonia=%d bloqueados=%d minas=%d inseguras=%d"),
				Semilla,Cofres.Num(),Alta,Baja,Colonia,Bloqueados,Trampas.Num(),Inseguras);
		}
	}
	UE_LOG(LogTemp,Display,TEXT("SEPARACION_QA recursos=%d cercanas=%d minimo=%.1f gruta=%.1f semilla=%d"),RecursosVeta.Num(),Cercanas,Minima,Gruta,PeorSemilla);
	int32 Foto=PeorSemilla;
	FParse::Value(FCommandLine::Get(),TEXT("SemillaFotoQA="),Foto);
	if(Foto>0 && Foto<=Cantidad && FParse::Param(FCommandLine::Get(),TEXT("FotoCristalQA")))
	{
		AzarFauna.Initialize(Foto);
		DistribuirBotin(Foto);
		for(const auto& M:Trampas) UE_LOG(LogTemp,Display,TEXT("FOTO_CRISTAL n=%d pos=%s"),Foto,*M.Pos.ToString());
	}
	AzarFauna=Original;
	if(Cantidad>=256 && Sectores.Num()!=RV::Total) ++Fallos;
	UE_LOG(LogTemp,Display,TEXT("APOYO_COFRES desnivelados=%d maximo=%.2f"),Desnivelados,MaxHueco);
	UE_LOG(LogTemp,Display,TEXT("SERIE_QA cofres=%d minas=%d sectores=%d fallos=%d"),Total,Minas,Sectores.Num(),Fallos);
}
#endif
