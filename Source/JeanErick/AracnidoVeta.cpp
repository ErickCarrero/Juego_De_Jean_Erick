#include "AracnidoVeta.h"
#include "KitFilo.h"
#include "PlanetaMinas.h"
#include "MuestraVendible.h"
#include "RedVeta.h"
#include "Sistema/BotinNahra.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

void AAracnidoVeta::AlMorir()
{
	Super::AlMorir();
	auto* Planeta=Cast<APlanetaMinas>(GetOwner());
	if(!HasAuthority() || !Planeta) return;
	Planeta->SortearLlave(GetActorLocation(),Casta==ECasta::Matriarca ? 2 : 0);
	if(Casta!=ECasta::Matriarca)
	{
		AMuestraVendible::Soltar(this,ClaveAjustes());
		return;
	}
	Planeta->RegistrarNahra(this);
	FActorSpawnParameters Params;
	Params.Owner=Planeta;
	Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BotinNahra),false,this);
	{
		const auto& P=BotinNahra::Tabla[FMath::RandRange(3,4)];
		FVector Punto=GetActorLocation();
		for(int J=0;J<9;++J)
		{
			const FVector Delta=FVector(0,86,0).RotateAngleAxis(J*45,FVector::UpVector);
			const FVector Candidato=Punto+(J==8?FVector::ZeroVector:Delta);
			FHitResult H;
			if(GetWorld()->LineTraceSingleByChannel(H,Punto+FVector(0,0,70),Candidato+FVector(0,0,70),ECC_WorldStatic,Q)) continue;
			if(GetWorld()->LineTraceSingleByChannel(H,Candidato+FVector(0,0,68),Candidato-FVector(0,0,145),ECC_WorldStatic,Q) && H.ImpactNormal.Z>.72)
			{ Punto=H.ImpactPoint;break; }
		}
		if(auto* M=GetWorld()->SpawnActor<AMuestraVendible>(Punto+FVector(0,0,48),FRotator::ZeroRotator,Params))
		{
			M->Configurar(P.Nombre,P.Precio,LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")),nullptr,P.Tamano,P.Id==11);
			Planeta->RecursosVeta.Add(M);
			if(GetNetMode()==NM_ListenServer && FParse::Param(FCommandLine::Get(),TEXT("RedVeta")))
				if(auto* B=GetWorld()->SpawnActor<ACargaPatrulla>()) B->Vincular(M);
			UE_LOG(LogTemp,Display,TEXT("NAHRA_BOTIN id=%d valor=%d"),P.Id,P.Precio);
		}
	}
}
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"

void AAracnidoVeta::LlenarDatosPorDefecto(UDatosEnemigoJE* Perfil) const
{
	const bool Jefa=Casta==ECasta::Matriarca;
	const bool Toxica=Casta==ECasta::Viuda;
	Perfil->Nombre=FText::FromString(Jefa?TEXT("NAHRA · MATRIARCA DE LA SIMA"):Toxica?TEXT("Viuda de cobre"):TEXT("Huso"));
	Perfil->BancoAudio=Jefa?TEXT("Nahra"):Toxica?TEXT("Viuda"):TEXT("Huso");
	Perfil->Tipo=Jefa?ETipoEnemigoJE::Jefe:ETipoEnemigoJE::Normal;
	Perfil->VidaMax=Jefa?2500.f:Toxica?95.f:110.f;
	Perfil->Velocidad=Jefa?395: Toxica?340:355;
	Perfil->RadioCuerpo=Jefa?145:42;
	Perfil->AltoCuerpo=Jefa?316:91;
	Perfil->AlturaBarra=Jefa?352:113;
	// PROVISIONAL: percepcion y persecucion. Se ajustan en vivo con F7 > Enemigos.
	Perfil->RadioDeteccion=Jefa?2640:Toxica?1500:1700;
	Perfil->RadioOlvido=Jefa?3650:Toxica?2400:2700;
	Perfil->AlturaVision=420;
	Perfil->RadioOido=Jefa?0:1910;
	Perfil->RadioAlerta=Jefa?0:Toxica?900:1500;
	Perfil->Rastreo=Jefa?3.f:Toxica?2.f:2.8f;
	Perfil->Memoria=Jefa?10.f:Toxica?6.f:8.f;
	Perfil->RitmoBusqueda=.95f;
	Perfil->Territorio=Jefa?0:Toxica?4500:5500;
	Perfil->Aguante=Jefa?480:54;
	Perfil->ResistenciaEmpuje=Jefa?.94f:.32f;
	Perfil->PausaEntreAtaques=Jefa ? FVector2D(.7,1.2) : FVector2D(1.1,1.8);
	Perfil->ColorSangre=Jefa || Toxica ? FLinearColor(.2f,.62f,.03f) : FLinearColor(.03f,.34f,.5f);
	auto& Mordida=Perfil->Ataques.AddDefaulted_GetRef();
	Mordida.Nombre=TEXT("Quelíceros");
	Mordida.DistanciaParaUsar=Jefa?326:158;
	Mordida.AlcanceGolpe=Jefa?414:208;
	Mordida.Dano=Jefa?17:Toxica?7:10;
	Mordida.Telegrafo=Jefa?.72f:.55f;
	Mordida.Recuperacion=Jefa?.79f:.53f;
	if(!Jefa) return;
	auto& Salto=Perfil->Ataques.AddDefaulted_GetRef();
	Salto.Nombre=TEXT("Avalancha");
	Salto.SonidoAtaque=TEXT("Avalancha");
	Salto.Forma=EFormaAtaqueEnemigoJE::Embestida;
	Salto.DistanciaMinima=480;
	Salto.DistanciaParaUsar=1140;
	Salto.DistanciaEmbestida=914;
	Salto.AlcanceGolpe=265;
	Salto.Dano=14;
	Salto.Enfriamiento=6;
	Salto.Recuperacion=1.35f;
	auto& Barrido=Perfil->Ataques.AddDefaulted_GetRef();
	Barrido.Nombre=TEXT("Corona rota");
	Barrido.SonidoAtaque=TEXT("Corona");
	Barrido.Forma=EFormaAtaqueEnemigoJE::Area;
	Barrido.Peso=2;
	Barrido.DistanciaParaUsar=466;
	Barrido.AlcanceGolpe=506;
	Barrido.Enfriamiento=5;
	Barrido.Dano=12;
	Barrido.Telegrafo=.95f;
	Barrido.Recuperacion=1.38f;
	Perfil->Fases.AddDefaulted_GetRef().UmbralVida=.48f;
}

#include "Net/UnrealNetwork.h"
void AAracnidoVeta::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAracnidoVeta,VarianteRed);
}
void AAracnidoVeta::BeginPlay()
{
	if(HasAuthority()) VarianteRed=uint8(Casta); else Casta=ECasta(VarianteRed);
	Super::BeginPlay();
	const bool Jefa=Casta==ECasta::Matriarca;
	const FString Nombre=Jefa?TEXT("Nahra"):Casta==ECasta::Viuda?TEXT("Viuda"):TEXT("Huso");
	auto Forma=[](const FString& Pieza)
	{
		return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Minas/Aracnidos/SM_A_%s.SM_A_%s"),*Pieza,*Pieza));
	};
	Piel=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,
		*FString::Printf(TEXT("/Game/Minas/Aracnidos/MI_%s.MI_%s"),*Nombre,*Nombre)),this);
	auto Pieza=[&](const FString& Id,USceneComponent* Padre)
	{
		auto* C=NewObject<UStaticMeshComponent>(this);
		C->SetupAttachment(Padre);
		C->SetStaticMesh(Forma(Id));
		if(Piel) C->SetMaterial(0,Piel);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetGenerateOverlapEvents(false);
		C->RegisterComponent();
		return C;
	};
	Malla->SetStaticMesh(Forma(Nombre+TEXT("_Torax")));
	if(Piel) Malla->SetMaterial(0,Piel);
	Abdomen=Pieza(Nombre+TEXT("_Abdomen"),Malla);
	Colmillos[0]=Pieza(Nombre+TEXT("_ColmilloI"),Malla);
	Colmillos[1]=Pieza(Nombre+TEXT("_ColmilloD"),Malla);
	for(int32 I=0;I<8;++I)
		for(int32 J=1;J<=3;++J)
			Patas.Add(Pieza(FString::Printf(TEXT("%s_Tramo%d"),Jefa?TEXT("Nahra"):TEXT("Menor"),J),Raiz));
	Fase=FMath::FRandRange(0.f,20.f);
	Anterior=GetActorLocation();
	ActualizarCuerpo(0);
}

void AAracnidoVeta::AlImpactarJugador(APawn* P)
{
	if(!HasAuthority() || !IsValid(P) || Casta==ECasta::Huso || !EstaVivo()) return;
	// Otro impacto refresca solo a su víctima, incluso en un barrido de Nahra.
	Venenos.Add(P,FVeneno{Tiempo+1.2f,3});
}

void AAracnidoVeta::ActualizarCuerpo(float Dt)
{
	if(!Venenos.IsEmpty())
	{
		if(!EstaVivo()) Venenos.Reset();
		TArray<TWeakObjectPtr<UKitFilo>,TInlineAllocator<4>> Afectados;
		for(auto It=Venenos.CreateIterator();It;++It)
		{
			auto& V=It.Value();
			if(Tiempo<V.Proximo) continue;
			auto* P=It.Key().Get();
			auto* K=P?P->FindComponentByClass<UKitFilo>():nullptr;
			if(!K || K->EstaMuerto() || FVector::DistSquared(P->GetActorLocation(),GetActorLocation())>3600.f*3600.f)
			{
				It.RemoveCurrent();
				continue;
			}
			V.Proximo=Tiempo+1.2f;
			if(--V.Dosis==0) It.RemoveCurrent();
			Afectados.Add(K);
		}
		// Una muerte puede pausar la zona y vaciar la tabla.
		for(auto K:Afectados)
			if(K.IsValid()) K->RecibirVeneno(Casta==ECasta::Matriarca?3.f:2.f);
	}
	if(Patas.Num()!=24 || !Abdomen) return;
	const bool Jefa=Casta==ECasta::Matriarca;
	const float E=Jefa?4.45f:1.32f;
	// Lejos de la cámara no hace falta calcular el paso. Al volver se replantan los pies.
	TiempoSinVer=Malla->WasRecentlyRendered(.4f) ? 0.f : TiempoSinVer+Dt;
	if(TiempoSinVer>1.f)
	{
		Anterior=GetActorLocation();
		bReplantar=true;
		return;
	}
	const FVector Delta=GetActorLocation()-Anterior;
	Anterior=GetActorLocation();
	if(Delta.SizeSquared()>FMath::Square(Dt*3400.f+60.f)) bReplantar=true;
	const FVector Medida=Dt>1e-4f ? FVector(Delta.X,Delta.Y,0).GetClampedToMaxSize(Dt*1300.f)/Dt : FVector::ZeroVector;
	Ritmo=FMath::Lerp(Ritmo,Medida,1.f-FMath::Exp(-14.f*Dt));
	const float Caminar=FMath::Clamp(float(Ritmo.Size())/260.f,0.f,1.f);

	// Segunda fase de Nahra: un rugido corto y los ojos más encendidos. Solo visual.
	const bool Furia=Jefa && EstaVivo() && VidaActual()<=VidaMaxima()*.48f;
	if(Furia && !bFuria) Rugido=1.45f;
	bFuria=Furia;
	// El golpe que la enfurece suele aturdirla: ruge al levantarse.
	if(!EstaAturdido()) Rugido=FMath::Max(0.f,Rugido-Dt);
	const float TrasMuerte=Estado==EEstadoEnemigoJE::Muerto && D() ? D()->TiempoMuerte-Reloj : 0.f;
	if(Piel)
	{
		const float Aviso=ProgresoTelegrafo();
		const float Vivo=1.f-FMath::SmoothStep(.1f,1.1f,TrasMuerte);
		Piel->SetScalarParameterValue(TEXT("BrilloOjosYVeneno"),((Furia?11.f:7.f)+9.f*Aviso*Aviso+(EstaAturdido()?0.f:8.f*FMath::Min(1.f,Rugido)))*Vivo+.25f);
		Piel->SetScalarParameterValue(TEXT("Golpe"),.22f*FuerzaGolpeado());
	}

	float Rapidez=12.f;
	const FPostura Meta=PosturaDeseada(Rapidez);
	const float K=Dt>0.f ? 1.f-FMath::Exp(-Rapidez*Dt) : 1.f;
	Postura.Lugar=FMath::Lerp(Postura.Lugar,Meta.Lugar,K);
	Postura.Giro=FMath::Lerp(Postura.Giro,Meta.Giro,K);
	Postura.Abdomen=FMath::Lerp(Postura.Abdomen,Meta.Abdomen,K);
	Postura.Boca=FMath::Lerp(Postura.Boca,Meta.Boca,K);
	Postura.Alzar=FMath::Lerp(Postura.Alzar,Meta.Alzar,K);
	Postura.Alzar2=FMath::Lerp(Postura.Alzar2,Meta.Alzar2,K);
	Postura.Recoger=FMath::Lerp(Postura.Recoger,Meta.Recoger,K);
	Postura.Abrir=FMath::Lerp(Postura.Abrir,Meta.Abrir,K);

	// El cuerpo gira alrededor de su centro, a 28 unidades del suelo.
	const FVector Centro(0,0,28);
	const FQuat Q=(FRotator(Postura.Giro.X,Postura.Giro.Y,Postura.Giro.Z)+LadeoGolpe()*(Jefa?.55f:1.f)).Quaternion();
	const FVector Sitio=(Centro+Postura.Lugar-Q.RotateVector(Centro))*E+DesplazamientoGolpe()*(Jefa?1.7f:1.f);
	Malla->SetRelativeTransform(FTransform(Q,Sitio,FVector(E)));
	Abdomen->SetRelativeLocationAndRotation(FVector(3,0,28),FRotator(-Postura.Abdomen,
		1.8f*FMath::Sin(Tiempo*2.1f+Fase)*(1.f+2.4f*Caminar),0));
	const float Mascar=(1.f+FMath::Sin(Tiempo*(Furia?9.f:5.f)+Fase))*.5f*(EstaVivo()?3.f:0.f);
	for(int32 I=0;I<2;++I)
	{
		const float S=I?1.f:-1.f;
		Colmillos[I]->SetRelativeLocationAndRotation(FVector(28,9*S,21.5f),
			FRotator(Postura.Boca*24.f+Mascar,S*(Postura.Boca*26.f+(I?Mascar:3.f-Mascar)),0));
	}
	MoverPatas(Dt,E,Malla->GetRelativeTransform(),Caminar);
}

AAracnidoVeta::FPostura AAracnidoVeta::PosturaDeseada(float& Rapidez) const
{
	const bool Jefa=Casta==ECasta::Matriarca;
	FPostura P;
	const float R=Tiempo+Fase;
	// Respiración: el cuerpo sube, el abdomen late y al andar se balancea con el paso.
	const float Correr=FMath::Clamp(float(Ritmo.Size())/300.f,0.f,1.f);
	P.Lugar.Z=(Jefa?.8f:.9f)*FMath::Sin(R*(Jefa?1.7f:3.1f))+Correr*.9f*FMath::Sin(R*(Jefa?11.f:19.f))-1.2f*Correr;
	P.Giro=FVector(-3.f*Correr,0,1.5f*Correr*FMath::Sin(R*(Jefa?5.5f:9.5f)));
	P.Abdomen=2.5f*FMath::Sin(R*2.3f)+5.f*Correr;
	P.Boca=.08f;
	if(Rugido>0.f && EstaVivo() && !EstaAturdido())
	{
		const float F=FMath::SmoothStep(0.f,.22f,1.45f-Rugido)*FMath::SmoothStep(0.f,.35f,Rugido);
		P.Lugar+=FVector(-7,0,7+.7f*FMath::Sin(R*48))*F;
		P.Giro.X+=21*F;
		P.Alzar=F; P.Alzar2=.35f*F; P.Boca=FMath::Max(P.Boca,F); P.Abdomen-=16*F;
		Rapidez=16.f;
	}
	const FAtaqueEnemigoJE* A=AtaqueActual();
	const EFormaAtaqueEnemigoJE Forma=A?A->Forma:EFormaAtaqueEnemigoJE::Frontal;
	// Se lanza unas centésimas antes: al llegar el daño los quelíceros ya se cierran o las patas ya tocan el suelo.
	const bool Cierra=Estado==EEstadoEnemigoJE::Telegrafiando && Forma!=EFormaAtaqueEnemigoJE::Embestida && Reloj<.07f;
	switch(Cierra ? EEstadoEnemigoJE::Recuperando : Estado)
	{
	case EEstadoEnemigoJE::Telegrafiando:
	{
		const float T=ProgresoTelegrafo();
		const float S=FMath::SmoothStep(0.f,.58f,T);
		const float Tension=FMath::SmoothStep(.6f,1.f,T)*FMath::Sin(R*55.f);
		Rapidez=Jefa?17.f:26.f;
		if(Forma==EFormaAtaqueEnemigoJE::Embestida)
		{
			// Se agazapa, echa el peso atrás y tiembla antes de soltarse.
			P.Lugar=FVector(-12,0,-11+.5f*Tension)*S;
			P.Giro=FVector(-7,0,1.2f*Tension)*S;
			P.Abdomen=-26*S; P.Boca=.65f*S; P.Abrir=.45f*S;
		}
		else if(Forma==EFormaAtaqueEnemigoJE::Area)
		{
			// Corona rota: se levanta entera con cuatro patas en alto.
			P.Lugar=FVector(-6,0,14+.6f*Tension)*S;
			P.Giro=FVector(25,-10,1.5f*Tension)*S;
			P.Alzar=P.Alzar2=S; P.Abdomen=22*S; P.Boca=S; P.Abrir=.25f*S;
		}
		else
		{
			P.Lugar=FVector(-7,0,5+.35f*Tension)*S;
			P.Giro=FVector(17,0,Tension)*S;
			P.Alzar=S; P.Abdomen=11*S; P.Boca=S;
		}
		break;
	}
	case EEstadoEnemigoJE::Atacando:
	{
		// Avalancha: arco en el aire con las patas delanteras buscando a la presa.
		const float V=FMath::Clamp(1.f-Reloj/.35f,0.f,1.f);
		P.Lugar=FVector(6,0,30*4*V*(1-V)-3);
		P.Giro=FVector(16-34*V,0,0);
		P.Alzar=1.f-FMath::SmoothStep(.7f,1.f,V); P.Alzar2=.55f*P.Alzar; P.Boca=1; P.Abdomen=-12+24*V;
		Rapidez=38.f;
		break;
	}
	case EEstadoEnemigoJE::Recuperando:
	{
		const float T=Cierra?-Reloj:A?FMath::Max(0.f,A->Recuperacion-Reloj):1.f;
		const float Dura=A?A->Recuperacion:1.f;
		if(Forma==EFormaAtaqueEnemigoJE::Embestida)
		{
			const float C=1.f-FMath::SmoothStep(.12f,FMath::Min(.8f,Dura*.8f),T);
			P.Lugar+=FVector(4,0,-13)*C; P.Giro.X-=9*C; P.Abdomen+=20*C*FMath::Cos(T*13); P.Abrir=C; P.Boca=.5f*C;
		}
		else if(Forma==EFormaAtaqueEnemigoJE::Area)
		{
			const float C=1.f-FMath::SmoothStep(.2f,FMath::Min(1.f,Dura*.8f),T);
			P.Lugar+=FVector(5,0,-14)*C; P.Giro+=FVector(-8,34*FMath::Exp(-T*5)*FMath::Sin(FMath::Min(T*11,3.14f)),0)*C;
			P.Abrir=C; P.Abdomen-=14*C*FMath::Cos(T*12);
		}
		else
		{
			const float C=1.f-FMath::SmoothStep(.13f,FMath::Min(.5f,Dura*.85f),T);
			// El cuerpo llega hasta la presa en vez de morder el aire.
			float Lanza=17.f;
			if(const APawn* V=PresaVisual())
			{
				const float E=Jefa?4.45f:1.32f;
				Lanza=FMath::Clamp((float(FVector::Dist2D(V->GetActorLocation(),GetActorLocation()))-40.f)/E-38.f,2.f,Jefa?34.f:46.f);
			}
			P.Lugar+=FVector(Lanza,0,-5)*C; P.Giro.X-=15*C; P.Abdomen-=9*C;
			P.Boca=T<0.f?1.f:0.f;
		}
		Rapidez=T<.2f?46.f:13.f;
		break;
	}
	case EEstadoEnemigoJE::Stagger:
	case EEstadoEnemigoJE::Aturdido:
		// Vencida: el vientre casi toca el suelo y la cabeza se balancea.
		P.Lugar=FVector(-3+1.4f*FMath::Sin(R*2.7f),2.2f*FMath::Sin(R*3.6f),-13);
		P.Giro=FVector(-10+3*FMath::Sin(R*2.7f),5*FMath::Sin(R*1.9f),7*FMath::Sin(R*3.6f));
		P.Abdomen=13+3*FMath::Sin(R*3); P.Abrir=1; P.Boca=.7f+.2f*FMath::Sin(R*4);
		Rapidez=15.f;
		break;
	case EEstadoEnemigoJE::Muerto:
	{
		const float T=D()?D()->TiempoMuerte-Reloj:1.f;
		const float Cae=FMath::SmoothStep(0.f,.3f,T), Vuelca=FMath::SmoothStep(.18f,.8f,T);
		const float Hunde=FMath::Square(FMath::Clamp((T-1.9f)/1.1f,0.f,1.f));
		const float Espasmo=FMath::Exp(-FMath::Max(0.f,T-.7f)*3.1f)*FMath::Sin(T*37.f)*FMath::SmoothStep(.6f,.8f,T);
		P.Lugar=FVector(-5*Cae,(Fase>10?1:-1)*9*Vuelca,-9*Cae+3*Vuelca-62*Hunde);
		P.Giro=FVector(-9*Cae*(1-Vuelca),0,(Fase>10?1:-1)*(108*Vuelca+3*Espasmo));
		P.Recoger=FMath::SmoothStep(.22f,1.05f,T)+.07f*Espasmo;
		P.Abdomen=18*Vuelca; P.Boca=.5f; P.Abrir=Cae*(1-Vuelca);
		Rapidez=30.f;
		break;
	}
	default: break;
	}
	return P;
}

FString AAracnidoVeta::ResumenQA() const
{
	int32 EnAire=0;
	float Error=0;
	for(int32 I=0;I<8;++I)
	{
		if(Pies[I].Paso<1.f || Pies[I].Gesto>.05f) {++EnAire;continue;}
		// Punta real del tercer tramo frente al apoyo guardado.
		if(Patas.IsValidIndex(I*3+2))
			Error=FMath::Max(Error,float(FVector::Dist(Patas[I*3+2]->GetComponentTransform().TransformPosition(FVector(36.52f,0,0)),Pies[I].Apoyo)));
	}
	const auto* A=AtaqueActual();
	const APawn* V=PresaVisual();
	const float Boca=V ? float(FVector::Dist2D(Malla->GetComponentTransform().TransformPosition(FVector(38,0,20)),V->GetActorLocation())) : -1.f;
	return FString::Printf(TEXT("dist=%.0f boca=%.0f estado=%d ataque=%d T=%.2f reloj=%.2f v=%.0f aire=%d error=%.1f fase=%d"),V?FVector::Dist2D(V->GetActorLocation(),GetActorLocation()):-1.,Boca,int32(Estado),A?int32(A->Forma):-1,
		ProgresoTelegrafo(),Reloj,Ritmo.Size(),EnAire,Error,int32(bFuria));
}

float AAracnidoVeta::Piso(const FVector& P) const
{
	const float E=Casta==ECasta::Matriarca?4.45f:1.32f;
	const float Z=GetActorLocation().Z;
	FHitResult H;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(PieAracnido),false,this);
	const FVector Alto(P.X,P.Y,Z+26*E);
	if(GetWorld()->LineTraceSingleByChannel(H,Alto,FVector(P.X,P.Y,Z-20*E),ECC_Visibility,Q) && !H.bStartPenetrating && H.ImpactNormal.Z>.55f)
		return H.ImpactPoint.Z;
	return Z;
}

void AAracnidoVeta::MoverPatas(float Dt,float E,const FTransform& Tronco,float Caminar)
{
	// Longitudes de los tres tramos de Aracnidos.py.
	constexpr float L1=29.73f, L2=17.8f, L3=36.52f;
	const FTransform Mundo=GetActorTransform();
	const bool Vuela=Estado==EEstadoEnemigoJE::Atacando;
	const bool Muerta=Estado==EEstadoEnemigoJE::Muerto;
	const float V=float(Ritmo.Size());
	const float Tp=FMath::Clamp(22.f*E/FMath::Max(V,1.f),.085f,.27f);
	const FVector Adelanto=(Ritmo*Tp*.5f).GetClampedToMaxSize(12.f*E);
	bool Ocupado[2]={false,false};
	for(int32 I=0;I<8;++I) if(Pies[I].Paso<.7f) Ocupado[(I+I/4)%2]=true;
	for(int32 I=0;I<8;++I)
	{
		FPie& Pie=Pies[I];
		const int32 Par=I%4, Grupo=(I+I/4)%2;
		const float S=I<4?1.f:-1.f;
		const FVector Cadera(18-11*Par,S*13,27);
		const float Rumbo=FMath::DegreesToRadians(39.f+34.f*Par);
		const FVector Fuera(FMath::Cos(Rumbo),S*FMath::Sin(Rumbo),0);
		// Reposo del pie en el plano del suelo.
		FVector Casilla=Mundo.TransformPositionNoScale((FVector(Cadera.X,Cadera.Y,0)+Fuera*(46.f+7.f*Postura.Abrir))*E);
		if(bReplantar || Dt<=0.f)
		{
			Pie.Apoyo=FVector(Casilla.X,Casilla.Y,Piso(Casilla));
			Pie.Paso=1.f;
			Pie.Gesto=0.f;
		}
		// Gesto: posición del pie respecto al cuerpo cuando no se apoya.
		float G=Muerta ? Postura.Recoger : Par==0 ? Postura.Alzar : Par==1 ? Postura.Alzar2 : 0.f;
		FVector Aire;
		if(Muerta) Aire=FVector(23-14*Par,S*(13+3*FMath::Sin(Par*2.f+S)),-17+5*(Par%2));
		else if(Vuela)
		{
			G=1.f;
			Aire=Par<2 ? Cadera+FVector(43-22*Par,S*(12+16*Par),4-16*Par) : Cadera+FVector(-30-8*Par,S*(16+4*Par),-20);
		}
		else Aire=Cadera+(Par==0 ? FVector(35,S*(9+3*FMath::Sin(Tiempo*7+I)),27) : FVector(17,S*37,20));
		G=FMath::Clamp(G,0.f,1.f);
		if(Pie.Gesto>.5f && G<=.5f)
		{
			// Baja a su sitio natural, no al apoyo que dejó antes del gesto.
			Pie.Apoyo=FVector(Casilla.X,Casilla.Y,Piso(Casilla));
			Pie.Paso=1.f;
		}
		Pie.Gesto=G;
		if(Pie.Paso>=1.f && G<.05f && !Muerta)
		{
			const float Lejos=float(FVector::Dist2D(Pie.Apoyo,Casilla-Adelanto*.85f));
			const float Atras=float(FVector::Dist2D(Pie.Apoyo,Casilla));
			const float Umbral=V>25.f ? FMath::Max(4.5f*E,float(Adelanto.Size())*.85f) : 5.f*E;
			if((Atras>Umbral && Lejos<Atras+1.f && !Ocupado[1-Grupo]) || Atras>21.f*E)
			{
				Pie.Desde=Pie.Apoyo;
				Pie.Paso=0.f;
				Pie.Altura=Piso(Casilla+Adelanto*2);
				Ocupado[Grupo]=true;
			}
		}
		FVector Punta=Pie.Apoyo;
		if(Pie.Paso<1.f)
		{
			const float Antes=Pie.Paso;
			Pie.Paso=FMath::Min(1.f,Pie.Paso+Dt/Tp);
			FVector Meta=Casilla+Ritmo*(1.f-Pie.Paso)*Tp+Adelanto;
			if(Antes<.6f && Pie.Paso>=.6f) Pie.Altura=Piso(Meta);
			Meta.Z=Pie.Altura;
			const float U=Pie.Paso*Pie.Paso*(3-2*Pie.Paso);
			Punta=FMath::Lerp(Pie.Desde,Meta,U);
			Punta.Z+=E*(6.f+6.f*Caminar)*4*Pie.Paso*(1-Pie.Paso);
			if(Pie.Paso>=1.f)
			{
				Pie.Apoyo=Meta;
				EmitirVoz(D()->SonidoPaso,Casta==ECasta::Matriarca?.5f:.26f);
			}
		}
		// Todo en unidades del modelo y en el espacio del actor.
		FVector Pata=Mundo.InverseTransformPositionNoScale(Punta);
		const FVector Alzada=Tronco.TransformPosition(Aire);
		Pata=FMath::Lerp(Pata,Alzada,G)/E;
		const FVector C=Tronco.TransformPosition(Cadera)/E;
		const FVector Arriba=FMath::Lerp(FVector::UpVector,Tronco.GetUnitAxis(EAxis::Z),Muerta?1.f:.5f).GetSafeNormal();
		FVector Plano=FVector::VectorPlaneProject(Pata-C,Arriba);
		const float Alcance=float(Plano.Size());
		Plano=Alcance>1.f ? Plano/Alcance : Tronco.TransformVectorNoScale(Fuera).GetSafeNormal();
		FVector N[4]={C,C+Plano*22+Arriba*20,FVector::ZeroVector,Pata};
		const float Inclina=FMath::Clamp(12.f*Alcance/48.f,1.f,22.f);
		N[2]=Pata-Plano*Inclina+Arriba*FMath::Sqrt(L3*L3-Inclina*Inclina);
		for(int32 K=0;K<7;++K)
		{
			N[3]=Pata;
			N[2]=N[3]+(N[2]-N[3]).GetSafeNormal()*L3;
			N[1]=N[2]+(N[1]-N[2]).GetSafeNormal()*L2;
			N[0]=C;
			N[1]=N[0]+(N[1]-N[0]).GetSafeNormal()*L1;
			N[2]=N[1]+(N[2]-N[1]).GetSafeNormal()*L2;
			N[3]=N[2]+(N[3]-N[2]).GetSafeNormal()*L3;
		}
		for(int32 J=0;J<3;++J)
			Patas[I*3+J]->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromXZ(N[J+1]-N[J],Arriba).ToQuat(),N[J]*E,FVector(E)));
	}
	bReplantar=false;
}
