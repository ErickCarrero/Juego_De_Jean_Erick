#if !UE_BUILD_SHIPPING
// -ValidarVeta -FotosGuia: los mismos encuadres con y sin -GuiaOriginal.
if(FParse::Param(FCommandLine::Get(),TEXT("FotosGuia")) && !DirectorioVeta.IsEmpty())
{
	Planeta->FijarPacifico(true);
	auto Espiral=[](double I){ const double A=I*UE_DOUBLE_PI/12.; return FVector(8450-4500*FMath::Cos(A),-4500*FMath::Sin(A),-300*FMath::Clamp(I-1.,0.,10.)); };
	struct FToma { FVector Pie; float Yaw; int32 Historia; };
	const TArray<FToma> Tomas={{{-3000,-600,0},100,0},{{-160,568,0},0,1},{{2400,0,0},0,1},{{3750,0,0},30,1},{Espiral(2),-70,1},{Espiral(4),-40,1},{Espiral(7),20,1},{Espiral(9.5),55,1},{Espiral(12),0,1},{{15300,0,-3150},0,1},{{4300,900,0},25,2}};
	for(int32 I=0;I<Tomas.Num();++I)
	{
		const FToma T=Tomas[I];
		Despues(1.f+I*2.f,[this,Ir,PCV,T](){ Planeta->FijarHistoria(T.Historia); Ir(T.Pie,T.Yaw); PCV->SetControlRotation(FRotator(-9,T.Yaw,0)); });
		Despues(2.7f+I*2.f,[this,I](){ FotoViaje(FString::Printf(TEXT("Guia%02d"),I)); });
	}
	Despues(1.f+Tomas.Num()*2.f,[P](){ if(auto* K=P->FindComponentByClass<UKitFilo>()) if(K->Hud.IsValid()) K->Hud->bForzarPanel=true; });
	Despues(2.2f+Tomas.Num()*2.f,[this](){ FotoViaje(TEXT("Guia99")); });
	Despues(3.f+Tomas.Num()*2.f,[this](){ GEngine->Exec(GetWorld(),TEXT("quit")); });
	return;
}
if(FParse::Param(FCommandLine::Get(),TEXT("CazaVias")) && !DirectorioVeta.IsEmpty())
{
	Planeta->FijarPacifico(true);
	auto Pasan=MakeShared<int>(0);
	for(int Caso=0;Caso<14;++Caso)
	{
		const float Inicio=1.f+Caso*7.f;
		Despues(Inicio,[this,P,PCV,Ir,Caso,Pasan](){
			auto* K=P->FindComponentByClass<UKitFilo>();
			if(!K) return;
			K->FijarVida(K->VidaMaxima());
			const bool Vano=Caso>=10;
			const int Nivel=Vano?(Caso<12?2:4):Caso/2;
			auto Eje=[Nivel,Vano](double A){
				const int N=Nivel-2;
				auto Nodo=[N](double I){
					const double R=N<0?4860.:4580.-110*N;
					const double H=N<0?(N==-2?1740.:3620.):-3980.-1880*N+300*FMath::Sin(I*UE_DOUBLE_PI/4+N);
					return FVector(8450-R*FMath::Cos(I*UE_DOUBLE_PI/12),-R*FMath::Sin(I*UE_DOUBLE_PI/12),H);
				};
				if(Vano) return Nodo(A);
				const int I=FMath::FloorToInt(A);
				return FMath::Lerp(Nodo(I),Nodo(I+1),A-I);
			};
			const double Lado=(Caso%2?1:-1)*(Vano?.25:.56);
			const double Curva=Vano?3.5:Nivel<2?10.:Nivel==4?10.5:11.5;
			FVector Pie=Eje(Curva+Lado),Salida=Eje(Curva-Lado);
			// En las islas, situar a ambos dentro del alcance de carga pero separados por el hueco.
			if(Vano)
			{
				const FVector Paso=(Salida-Pie).GetSafeNormal2D()*64.;
				Pie+=Paso;
				Salida-=Paso;
			}
			const FTransform Mundo=Planeta->GetActorTransform();
			const FRotator Mirada=(Salida-Pie).Rotation();
			Ir(Pie,Mirada.Yaw);
			PCV->SetControlRotation(FRotator(Mirada.Pitch-24,Mirada.Yaw-30,0));
			FActorSpawnParameters Params;
			Params.Owner=Planeta.Get();
			Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			TWeakObjectPtr<AMonstruoPrueba> M=GetWorld()->SpawnActor<AMonstruoPrueba>(Mundo.TransformPosition(Salida+FVector(0,0,55)),(-Mirada.Vector()).Rotation(),Params);
			if(!M.IsValid()) return;
			M->PausarHostilidad(false);
			auto SinApoyo=MakeShared<int>(0);
			for(int J=1;J<=60;++J)
			{
				Despues(J*.1f,[this,M,P,K,Caso,J,Pasan,SinApoyo,Mundo,Pie,Vano,Salida](){
					if(!M.IsValid()) return;
					const FVector Pos=M->GetActorLocation();
					const FVector Local=Mundo.InverseTransformPosition(Pos);
					const FVector Meta=Mundo.InverseTransformPosition(P->GetActorLocation());
					const double D=FVector::Dist2D(Local,Meta);
					if(!GetWorld()->LineTraceTestByChannel(Pos+FVector(0,0,18),Pos-FVector(0,0,35),ECC_Visibility,
						FCollisionQueryParams(NAME_None,false,M.Get()))) ++*SinApoyo;
					if(J==13 || J==26 || J==55) FotoViaje(FString::Printf(TEXT("Caza%d_%d"),Caso,J));
					const bool Golpe=K->VidaActual()<K->VidaMaxima();
					if(!Golpe && J<60) return;
					const bool Llego=Vano?(!Golpe && FVector::Dist2D(Local,Salida)<210 && D>240 && D<=538):(Golpe && D<=245);
					const bool Ok=Llego && !*SinApoyo && FVector::Dist2D(Meta,Pie)<115 && FMath::Abs(Meta.Z-Pie.Z-92)<70
						&& FMath::Abs(Meta.Z-Local.Z)<320;
					if(Ok) ++*Pasan;
					UE_LOG(LogTemp,Display,TEXT("CAZA_QA caso=%d ok=%d t=%d distancia=%.0f sinApoyo=%d pie=%s meta=%s"),Caso,Ok,J,D,*SinApoyo,*Local.ToString(),*Meta.ToString());
					M->Destroy();
				});
			}
		});
	}
	Despues(99.f,[this,Pasan](){
		UE_LOG(LogTemp,Display,TEXT("CAZA_FIN aprobadas=%d/14"),*Pasan);
		GEngine->Exec(GetWorld(),TEXT("quit"));
	});
	return;
}
#endif
// Dentro de ValidarVeta, con perfil de pruebas explícito. Duración de reloj real.
if(FParse::Param(FCommandLine::Get(),TEXT("RecorridoVeta")) && !DirectorioVeta.IsEmpty())
{
	Despues(1.f,[this,P,PCV](){
		Planeta->FijarPacifico(true);
		struct FPaseo
		{
			double Inicio=FPlatformTime::Seconds(),Ultimo=0;
			bool FotoTorno=false;
			bool Explanada=FParse::Param(FCommandLine::Get(),TEXT("SoloExplanada"));
			bool Nave=FParse::Param(FCommandLine::Get(),TEXT("RutaNave"));
			bool Tunel=FParse::Param(FCommandLine::Get(),TEXT("SoloTunel"));
			bool Orilla=Tunel || FParse::Param(FCommandLine::Get(),TEXT("SoloOrilla"));
			bool Anillos=FParse::Param(FCommandLine::Get(),TEXT("CompletarAnillos"));
			bool Salas=FParse::Param(FCommandLine::Get(),TEXT("SoloSalas"));
			int32 Zona=-1,Indice=0,Foto=-1,Anillo=9,Fallos=0,FallosAlEntrar=0,Completos=0;
			bool Finalizado=false;
			FVector Control=FVector::ZeroVector;
			TArray<FVector> Ruta;
		};
		auto R=MakeShared<FPaseo>();
		if(R->Explanada || R->Nave || R->Salas || R->Orilla || R->Anillos) R->Inicio=GetWorld()->GetTimeSeconds();
		FTimerHandle Timer;
		GetWorldTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(this,[this,P,PCV,R](){
			const double T=(R->Explanada || R->Nave || R->Salas || R->Orilla || R->Anillos?GetWorld()->GetTimeSeconds():FPlatformTime::Seconds())-R->Inicio;
			if(R->Finalizado) return;
			if(T>=(R->Explanada?80.:R->Nave?320.:R->Orilla?44.:R->Salas?99.:R->Anillos?1200.:600.) || R->Anillo>13)
			{
				R->Finalizado=true;
				if(R->Anillos) UE_LOG(LogTemp,Display,TEXT("ANILLO_QA completos=%d fallos=%d"),R->Completos,R->Fallos);
				UE_LOG(LogTemp,Display,TEXT("PASEO_FIN segundos=%.2f"),T);
				GEngine->Exec(GetWorld(),TEXT("quit"));
				return;
			}
			auto Polar=[](double I,double Radio,double Z){
				const double A=I*UE_DOUBLE_PI/12.;
				return FVector(8450-Radio*FMath::Cos(A),-Radio*FMath::Sin(A),Z);
			};
			const FTransform M=Planeta->GetActorTransform();
			const FVector L=M.InverseTransformPosition(P->GetActorLocation());
			const int32 Z=R->Explanada?0:R->Nave?16:R->Orilla?15:R->Salas?4+int32(T/33):R->Anillos?R->Anillo:int32(T/37.5);
			auto& Ruta=R->Ruta;
			auto Saltar=[&](FVector Pie){
				P->GetMovementComponent()->StopMovementImmediately();
				P->TeleportTo(M.TransformPosition(Pie+FVector(0,0,109)),P->GetActorRotation());
				R->Ultimo=T;
			};
			if(Z!=R->Zona)
			{
				R->Zona=Z; Ruta.Reset(); R->Indice=1; R->FallosAlEntrar=R->Fallos;
				if(R->Explanada)
				{
					// Sondear el tramo original a la altura del centro del tambor.
					FHitResult H;
					if(GetWorld()->LineTraceSingleByChannel(H,M.TransformPosition(FVector(-3440,590,81)),M.TransformPosition(FVector(-2390,590,81)),ECC_Pawn,FCollisionQueryParams(NAME_None,false,P)))
					{
						const auto* Pieza=Cast<UStaticMeshComponent>(H.GetComponent());
						UE_LOG(LogTemp,Display,TEXT("EXPLANADA_TOPE actor=%s componente=%s malla=%s local=%s"),
							*GetNameSafe(H.GetActor()),*GetNameSafe(H.GetComponent()),*GetNameSafe(Pieza?Pieza->GetStaticMesh():nullptr),*M.InverseTransformPosition(H.ImpactPoint).ToString());
					}
				}
				// Evitar el eje del carrete y el haz de tubos. En la vuelta probar el lado del riel.
				if(Z==0) Ruta={{-4120,0,0},{-3440,512,0},{-3270,360,0},{-2290,360,0},{-1010,535,0},{-160,568,0},{630,410,0},{1830,0,0},{2200,0,0},{3900,0,0}};
				if(Z==1) Ruta={{-4200,-505,0},{-2530,-710,0},{-1920,-533,0},{-770,-600,0},{0,-1380,0},{-1550,-1840,0},{-3780,-1720,0}};
				if(Z==2 || Z==3)
				{
					for(int J=0;J<=48;++J){
						double I=(Z==2?J:48-J)*.25;
						Ruta.Add(Polar(I,4500,-300*FMath::Clamp(I-1.,0.,10.)));
					}
				}
				if(Z>=4 && Z<=6)
				{
					const int K=Z==4?5:Z==5?8:10;
					auto Gal=[&](double X,double Y,double H){
						const double I=K+.035*12/UE_DOUBLE_PI;
						if(K==10 && X>=1200){X=660+.45*X;Y*=.8;H*=.8;}
						return Polar(I,5270+X,H-300*(K-1))+FRotator(0,15*I-90,0).Vector()*Y;
					};
					double Y=K==8?-748:748;
					Ruta={Gal(-760,0,0),Gal(0,0,0),Gal(1350,0,0),Gal(1500,Y,0),Gal(1710,Y,0),Gal(3320,Y,550),Gal(3550,Y,550),Gal(3730,0,550)};
				}
				if(Z==7 || Z==8)
				{
					const double A=Z==7?3.15:7.5,B=Z==7?7.5:3.5,H=Z==7?-600:1740,F=Z==7?1740:3620,D=Z==7?3390:2760;
					Ruta.Add(Polar(A,Z==7?4500:4780,H));
					for(int I=0;I<=24;++I) Ruta.Add(Polar(A+(B-A)*I/24.,D,H+(F-H)*I/24.));
					Ruta.Add(Polar(B,4800,F));
				}
				if(Z==9 || Z==10) for(int I=0;I<=60;++I) Ruta.Add(Polar((R->Anillos?18.5-.25*I:3.5+.25*I),4860,Z==9?1740:3620));
				if(Z>=11 && Z<=13) for(int I=0;I<=96;++I)
				{
					const double J=I*.25+(R->Anillos?11.:0.);
					// Los vanos 3 y 4 solo tienen apoyos en .25 y .75. Apuntar al centro de cada isla.
					if(R->Anillos && Z!=12 && I>=64 && I<=72 && I%2==0) continue;
					Ruta.Add(Polar(J,4580-110*(Z-11),-3980-1880*(Z-11)+300*FMath::Sin(J*UE_DOUBLE_PI/4+Z-11)));
				}
				if(Z==14) Ruta={{12950,0,-3000},{14500,0,-3000},{15600,0,-3300},{17100,0,-3700},{18500,0,-3700},{20500,0,-3700},{22300,0,-3700}};
				if(Z==15) Ruta={{17000,-380,-3700},{18600,-680,-3700},{20600,-460,-3700},{22200,-320,-3700},{22600,470,-3700},{20900,630,-3700},{18800,650,-3700},{17000,450,-3700}};
				if(R->Nave)
				{
					Ruta={M.InverseTransformPosition(Planeta->PosicionRampa()),{-3440,0,0},{-2390,0,0},{-1010,0,0},{-160,568,0},{630,410,0},{1830,0,0},{2890,0,0},{3640,-238,0},{3928,-560,0}};
					for(int J=3;J<=48;++J)
					{
						const double I=J*.25;
						Ruta.Add(Polar(I,4500,-300*FMath::Clamp(I-1.,0.,10.)));
					}
					Ruta.Append(TArray<FVector>{{14500,0,-3000},{15600,0,-3300},{17100,0,-3700},{18500,0,-3700},{20500,0,-3700},{22300,0,-3700}});
				}
				if(R->Tunel) Ruta={{-7960,2140,0},{-9230,2140,0},{-10400,2140,0},{-12050,2140,0}};
				for(int I=Ruta.Num()-2;I>=0;--I)
				{
					FVector Vuelta=Ruta[I];
					if(Z==0 && (I==2 || I==3)) Vuelta.Y=830;
					Ruta.Add(Vuelta);
				}
				Saltar(Ruta[0]);
				return;
			}
			if(R->Explanada && !R->FotoTorno && T>=3) { R->FotoTorno=true; FotoViaje(TEXT("ExplanadaTorno")); }
			if(R->Foto!=int(T/6))
			{
				R->Foto=int(T/6);
				FotoViaje(FString::Printf(TEXT("%s%03d"),R->Nave?TEXT("Travesia"):R->Orilla?TEXT("Costa"):R->Salas?TEXT("Salida"):R->Anillos?TEXT("Anillo"):TEXT("Paseo"),R->Foto));
				UE_LOG(LogTemp,Display,TEXT("PASEO t=%.1f zona=%d punto=%d local=%s"),T,Z,R->Indice,*L.ToString());
			}
			const FVector Delta=Ruta[R->Indice]-L;
			auto* Caminante=Cast<ACharacter>(P);
			const bool SaltoIsla=R->Anillos && (Z==11 || Z==13) && R->Indice>0 && FVector::Dist2D(Ruta[R->Indice],Ruta[R->Indice-1])>420;
			if(Delta.Size2D()<65 && FMath::Abs(Delta.Z+95)<170 && (!SaltoIsla || (Caminante && Caminante->GetCharacterMovement()->IsMovingOnGround())))
			{
				if((R->Nave || R->Explanada) && R->Indice==Ruta.Num()-1)
				{
					R->Finalizado=true;
					if(R->Explanada) { UE_LOG(LogTemp,Display,TEXT("EXPLANADA_OK segundos=%.2f puntos=%d"),T,R->Indice); }
					else { UE_LOG(LogTemp,Display,TEXT("PASEO_NAVE_OK segundos=%.2f puntos=%d"),T,R->Indice); }
					GEngine->Exec(GetWorld(),TEXT("quit"));
					return;
				}
				if(R->Tunel && R->Indice==Ruta.Num()-1)
				{
					UE_LOG(LogTemp,Display,TEXT("PASEO_TUNEL_OK segundos=%.2f"),T);
					GEngine->Exec(GetWorld(),TEXT("quit"));
					return;
				}
				if(R->Indice==Ruta.Num()-1)
				{
					UE_LOG(LogTemp,Display,TEXT("REGRESO_QA zona=%d"),Z);
					if(R->Anillos)
					{
						if(R->Fallos==R->FallosAlEntrar) ++R->Completos;
						++R->Anillo;
						return;
					}
				}
				R->Indice=(R->Indice+1)%Ruta.Num();
				R->Ultimo=T;
				return;
			}
			if(FVector::Dist2D(R->Control,L)>55){ R->Control=L; R->Ultimo=T; }
			if(T-R->Ultimo>1.6 || Delta.Size2D()>4100 || FMath::Abs(Delta.Z)>1050)
			{
				++R->Fallos;
				if(R->Nave || R->Explanada)
				{
					FHitResult Tope;
					const FVector Desde=P->GetActorLocation()-FVector(0,0,24);
					if(GetWorld()->SweepSingleByChannel(Tope,Desde,Desde+M.TransformVectorNoScale(Delta.GetSafeNormal2D())*120,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(38,54),FCollisionQueryParams(NAME_None,false,P)))
						UE_LOG(LogTemp,Display,TEXT("OBSTACULO %s %s normal=%s"),*GetNameSafe(Tope.GetActor()),*GetNameSafe(Tope.GetComponent()),*Tope.ImpactNormal.ToString());
				}
				UE_LOG(LogTemp,Display,TEXT("ATASCO t=%.1f zona=%d punto=%d local=%s destino=%s"),T,Z,R->Indice,*L.ToString(),*Ruta[R->Indice].ToString());
				if(R->Explanada || R->Nave || R->Tunel){ R->Finalizado=true; GEngine->Exec(GetWorld(),TEXT("quit")); return; }
				if(R->Anillos && R->Indice==Ruta.Num()-1){ ++R->Anillo; return; }
				Saltar(Ruta[R->Indice]);
				R->Indice=(R->Indice+1)%Ruta.Num();
				return;
			}
			const FVector Dir=M.TransformVectorNoScale(Delta.GetSafeNormal2D());
			if(SaltoIsla && Caminante)
			{
				auto* Mov=Caminante->GetCharacterMovement();
				if(Mov->IsMovingOnGround() && Delta.Size2D()>310) Caminante->Jump();
				else Caminante->StopJumping();
				const FVector Rumbo=M.TransformVectorNoScale((Ruta[R->Indice]-Ruta[R->Indice-1]).GetSafeNormal2D());
				PCV->SetControlRotation(FRotator(-22,Rumbo.Rotation().Yaw,0));
				// Frenar al acercarse al centro de la isla para aterrizar antes del siguiente salto.
				const FVector Objetivo=Dir*FMath::Min(400.,Delta.Size2D()*3.);
				const FVector Error=Objetivo-Caminante->GetVelocity().GetSafeNormal2D()*Caminante->GetVelocity().Size2D();
				if(P->GetPendingMovementInputVector().IsNearlyZero()) P->AddMovementInput(Error.GetSafeNormal2D(),FMath::Clamp(float(Error.Size2D()/100.),0.f,1.f));
				return;
			}
			if(!R->Anillos && (Z==11 || Z==13))
			{
				// Saltar al detectar un hueco, sin alterar la gravedad ni el impulso.
				if(auto* Ch=Cast<ACharacter>(P))
				{
					const FVector Frente=P->GetActorLocation()+Dir*93;
					if(Ch->GetCharacterMovement()->IsMovingOnGround() &&
						!GetWorld()->LineTraceTestByChannel(Frente,Frente-FVector(0,0,196),ECC_Visibility,FCollisionQueryParams(NAME_None,false,P)))
						Ch->Jump();
					else Ch->StopJumping();
				}
			}
			PCV->SetControlRotation(FRotator(-21,Dir.Rotation().Yaw+17*FMath::Sin(T*.81),0));
			// Una sola entrada por cuadro aun con varios disparos del temporizador.
			if(P->GetPendingMovementInputVector().IsNearlyZero()) P->AddMovementInput(Dir,.68f);
		}),.003f,true);
	});
	return;
}
