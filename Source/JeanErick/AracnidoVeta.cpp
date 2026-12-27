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
	// Modelos de Arte/Aracnidas. Sin ellos, o con -AracnidoOriginal, salen los anteriores.
	auto Nuevo=[&Nombre](const FString& Id)
	{
		return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Fauna/Aracnidas/SM_%s_%s.SM_%s_%s"),*Nombre,*Id,*Nombre,*Id),nullptr,LOAD_NoWarn|LOAD_Quiet);
	};
	bNueva=!FParse::Param(FCommandLine::Get(),TEXT("AracnidoOriginal")) && Nuevo(TEXT("Torax")) && Nuevo(TEXT("Abdomen")) && Nuevo(TEXT("Tramo3"));
	LeerPlano();
	const TCHAR* Carpeta=bNueva ? TEXT("Fauna/Aracnidas") : TEXT("Minas/Aracnidos");
	auto Forma=[&](const FString& Pieza)
	{
		if(bNueva) return Nuevo(Pieza);
		const FString Vieja=(Pieza.StartsWith(TEXT("Tramo")) && !Jefa ? FString(TEXT("Menor")) : Nombre)+TEXT("_")+Pieza;
		return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Minas/Aracnidos/SM_A_%s.SM_A_%s"),*Vieja,*Vieja));
	};
	Piel=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,
		*FString::Printf(TEXT("/Game/%s/MI_%s.MI_%s"),Carpeta,*Nombre,*Nombre)),this);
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
	Malla->SetStaticMesh(Forma(TEXT("Torax")));
	if(Piel) Malla->SetMaterial(0,Piel);
	Abdomen=Pieza(TEXT("Abdomen"),Malla);
	Colmillos[0]=Pieza(TEXT("ColmilloI"),Malla);
	Colmillos[1]=Pieza(TEXT("ColmilloD"),Malla);
	if(bNueva) for(auto& C:Palpos) C=Pieza(TEXT("Palpo"),Malla);
	for(int32 I=0;I<8;++I)
		for(int32 J=1;J<=3;++J)
		{
			const FString Frente=FString::Printf(TEXT("Frente%d"),J);
			Patas.Add(Pieza(bNueva && I%4==0 && Nuevo(Frente) ? Frente : FString::Printf(TEXT("Tramo%d"),J),Raiz));
		}
	Fase=FMath::FRandRange(0.f,20.f);
	Anterior=GetActorLocation();
	ActualizarCuerpo(0);
}

void AAracnidoVeta::LeerPlano()
{
	Plano=FPlano();
	if(Casta==ECasta::Matriarca) Plano.E=4.45f;
	if(!bNueva) return;
	auto Largos=[this](float A,float B,float C){ Plano.L[0]=A; Plano.L[1]=B; Plano.L[2]=C; };
	auto Caderas=[this](float X,float Paso,float Y,float Z){ Plano.CaderaX=X; Plano.CaderaPaso=Paso; Plano.CaderaY=Y; Plano.CaderaZ=Z; };
	switch(Casta)
	{
	case ECasta::Huso:
		Largos(33,19,41); Caderas(17,10,11.5f,27);
		Plano.Cintura=FVector(3,0,28); Plano.Boca=FVector(32,4.6f,23.5f); Plano.Palpo=FVector(30,7.4f,24.5f); Plano.Alza=5; Plano.Radio=50;
		break;
	case ECasta::Viuda:
		Largos(27,17.5f,34); Caderas(17,10.5f,14,26);
		Plano.Cintura=FVector(1,0,28); Plano.Boca=FVector(29,6.2f,20.5f); Plano.Palpo=FVector(27,10.5f,21); Plano.Alza=2; Plano.Radio=44;
		break;
	default:
		Largos(31,19,39); Caderas(18,11,14.5f,27);
		Plano.Cintura=FVector(0,0,28); Plano.Boca=FVector(33,7,21.5f); Plano.Palpo=FVector(30,12.5f,22); Plano.Alza=4; Plano.Radio=50;
		break;
	}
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
	const float E=Plano.E;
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
		if(bNueva)
		{
			// Ojos, veneno y brasas laten; suben con el aviso del ataque y se apagan al morir.
			const float Latido=1.f+.16f*FMath::Sin((Tiempo+Fase)*(Furia?6.f:2.4f));
			Piel->SetScalarParameterValue(TEXT("Brillo"),((Furia?1.6f:1.f)*Latido*(EstaAturdido()?.55f:1.f)+2.1f*Aviso*Aviso+(EstaAturdido()?0.f:1.8f*FMath::Min(1.f,Rugido)))*Vivo+.06f);
		}
		else Piel->SetScalarParameterValue(TEXT("BrilloOjosYVeneno"),((Furia?11.f:7.f)+9.f*Aviso*Aviso+(EstaAturdido()?0.f:8.f*FMath::Min(1.f,Rugido)))*Vivo+.25f);
		Piel->SetScalarParameterValue(TEXT("Golpe"),.22f*FuerzaGolpeado());
	}

	// El balanceo del cuerpo avanza con la distancia recorrida, no con el reloj.
	Marcha=FMath::Fmod(Marcha+float(Ritmo.Size())*Dt/(26.f*E)*PI,2000.f*PI);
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
	Postura.Clavar=FMath::Lerp(Postura.Clavar,Meta.Clavar,K);
	Postura.Hinchar=FMath::Lerp(Postura.Hinchar,Meta.Hinchar,K);

	if(bNueva && Dt>1e-4f)
	{
		// Pendiente medida con los pies que ya están puestos.
		const FTransform Mundo=GetActorTransform();
		float Lados[4]={0,0,0,0};
		for(int32 I=0;I<8;++I)
		{
			const float Z=float(Mundo.InverseTransformPositionNoScale(Pies[I].Apoyo).Z)/8.f;
			Lados[0]+=I%4<2 ? 2*Z : 0.f; Lados[1]+=I%4>=2 ? 2*Z : 0.f;
			Lados[2]+=I<4 ? 2*Z : 0.f; Lados[3]+=I>=4 ? 2*Z : 0.f;
		}
		const bool Apoyada=!bReplantar && EstaVivo() && Estado!=EEstadoEnemigoJE::Atacando;
		const FVector2D MetaCuesta=Apoyada ? FVector2D(
			FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Lados[0]-Lados[1],52.f*E)),-26.f,26.f),
			FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Lados[3]-Lados[2],78.f*E)),-20.f,20.f)) : FVector2D::ZeroVector;
		Cuesta=FMath::Lerp(Cuesta,MetaCuesta,1.f-FMath::Exp(-6.f*Dt));
		// El abdomen pesa: se queda atrás al arrancar, al frenar y al girar.
		const FVector Tiron=(GetActorTransform().InverseTransformVectorNoScale(Ritmo-RitmoAntes)/Dt).GetClampedToMaxSize(4000.f);
		const float Guina=FMath::Clamp(FMath::FindDeltaAngleDegrees(GiroAntes,float(GetActorRotation().Yaw))/Dt,-360.f,360.f);
		const float Masa=Jefa ? .55f : 1.f;
		const FVector2D MetaCola(FMath::Clamp(-float(Tiron.X)*.008f*Masa,-14.f,14.f),FMath::Clamp(-Guina*.075f*Masa-float(Tiron.Y)*.004f,-18.f,18.f));
		const float Dureza=Jefa ? 58.f : 130.f;
		for(float Resta=FMath::Min(Dt,.1f);Resta>0.f;Resta-=.0125f)
		{
			const float H=FMath::Min(Resta,.0125f);
			ColaRapidez+=((MetaCola-Cola)*Dureza-ColaRapidez*(Jefa?6.f:9.f))*H;
			Cola+=ColaRapidez*H;
		}
	}
	RitmoAntes=Ritmo;
	GiroAntes=float(GetActorRotation().Yaw);

	// El cuerpo gira alrededor de su centro, a 28 unidades del suelo.
	const FVector Centro(0,0,28);
	const FQuat Q=FRotator(Cuesta.X,0,Cuesta.Y).Quaternion()*(FRotator(Postura.Giro.X,Postura.Giro.Y,Postura.Giro.Z)+LadeoGolpe()*(Jefa?.55f:1.f)).Quaternion();
	const FVector Sitio=(Centro+FVector(0,0,EstaVivo()?Plano.Alza:0.f)+Postura.Lugar-Q.RotateVector(Centro))*E+DesplazamientoGolpe()*(Jefa?1.7f:1.f);
	Malla->SetRelativeTransform(FTransform(Q,Sitio,FVector(E)));
	const float Vaiven=1.8f*FMath::Sin(Tiempo*2.1f+Fase)*(EstaVivo()?1.f:0.f);
	const float Bombeo=1.f+Postura.Hinchar+(EstaVivo() ? .014f*FMath::Sin((Tiempo+Fase)*2.4f) : 0.f);
	if(bNueva) Abdomen->SetRelativeTransform(FTransform(FRotator(-Postura.Abdomen+float(Cola.X),Vaiven+float(Cola.Y)+3.f*Caminar*FMath::Sin(Marcha),0),Plano.Cintura,FVector(1.f+(Bombeo-1.f)*.4f,Bombeo,Bombeo)));
	else Abdomen->SetRelativeLocationAndRotation(Plano.Cintura,FRotator(-Postura.Abdomen,Vaiven*(1.f+2.4f*Caminar),0));
	const float Mascar=(1.f+FMath::Sin(Tiempo*(Furia?9.f:5.f)+Fase))*.5f*(EstaVivo()?3.f:0.f);
	for(int32 I=0;I<2;++I)
	{
		const float S=I?1.f:-1.f;
		Colmillos[I]->SetRelativeLocationAndRotation(FVector(Plano.Boca.X,Plano.Boca.Y*S,Plano.Boca.Z),
			FRotator(Postura.Boca*24.f+Mascar,S*(Postura.Boca*26.f+(I?Mascar:3.f-Mascar)),0));
	}
	for(int32 I=0;I<2;++I) if(Palpos[I])
	{
		// Los palpos tantean cada uno a su ritmo y se abren con la boca.
		const float S=I?1.f:-1.f, R=(Tiempo+Fase)*(Furia?8.f:4.6f)+I*2.1f, Vivos=EstaVivo()?1.f:0.f;
		Palpos[I]->SetRelativeLocationAndRotation(FVector(Plano.Palpo.X,Plano.Palpo.Y*S,Plano.Palpo.Z),
			FRotator((7.f*FMath::Sin(R)+3.f*FMath::Sin(R*2.3f))*Vivos+Postura.Boca*30.f,S*(16.f+6.f*FMath::Sin(R*.7f)*Vivos+Postura.Boca*20.f),0));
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
	P.Lugar.Z=(Jefa?.8f:.9f)*FMath::Sin(R*(Jefa?1.7f:3.1f))+Correr*.9f*(bNueva ? FMath::Sin(Marcha*2.f) : FMath::Sin(R*(Jefa?11.f:19.f)))-1.2f*Correr;
	P.Giro=FVector(-3.f*Correr,0,1.5f*Correr*(bNueva ? 1.6f*FMath::Sin(Marcha) : FMath::Sin(R*(Jefa?5.5f:9.5f))));
	const bool Huso=bNueva && Casta==ECasta::Huso, Viuda=bNueva && Casta==ECasta::Viuda;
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
			if(Huso)
			{
				// Alza las dos agujas y arquea el huso sobre la espalda, como un escorpión.
				P.Lugar=FVector(-10,0,7+.35f*Tension)*S; P.Giro=FVector(24,0,Tension)*S; P.Abdomen=26*S; P.Boca=.6f*S;
			}
			else if(Viuda)
			{
				// Se agacha de frente y bombea veneno: el vientre sube y se hincha.
				P.Lugar=FVector(-8,0,-3+.3f*Tension)*S; P.Giro=FVector(-9,0,.8f*Tension)*S; P.Alzar=.55f*S; P.Abrir=.5f*S;
				P.Abdomen=20*S; P.Hinchar=.11f*S+.02f*Tension;
			}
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
			if(bNueva) P.Clavar=C; // las guadañas quedan clavadas donde rompió el suelo
		}
		else
		{
			const float C=1.f-FMath::SmoothStep(.13f,FMath::Min(.5f,Dura*.85f),T);
			// El cuerpo llega hasta la presa en vez de morder el aire.
			float Lanza=17.f;
			if(const APawn* V=PresaVisual())
			{
				Lanza=FMath::Clamp((float(FVector::Dist2D(V->GetActorLocation(),GetActorLocation()))-40.f)/Plano.E-Plano.Boca.X-10.f,2.f,Jefa?34.f:Viuda?35.f:46.f);
			}
			P.Lugar+=FVector(Lanza,0,-5)*C; P.Giro.X-=15*C; P.Abdomen-=9*C;
			P.Boca=T<0.f?1.f:0.f;
			if(Huso) { P.Clavar=C; P.Lugar.X-=9*C; P.Lugar.Z+=4*C; P.Abdomen-=6*C; }
			else if(Viuda) { P.Giro.X+=9*C; P.Abdomen-=8*C; P.Hinchar=-.1f*C; }
			else if(bNueva) P.Clavar=.8f*C;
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
		if(bNueva)
		{
			const float Lado=Fase>10?1:-1;
			if(Jefa)
			{
				// Demasiado grande para volcar: se desploma, rebota una vez y queda de costado sobre la puesta.
				const float Bote=FMath::Exp(-FMath::Max(0.f,T-.42f)*5.f)*FMath::Abs(FMath::Sin(FMath::Max(0.f,T-.42f)*9.f));
				P.Lugar=FVector(-4*Cae,Lado*5*Vuelca,-15*Cae+5*Bote-74*Hunde);
				P.Giro=FVector(-11*Cae+4*Bote,0,Lado*(19*Vuelca+2*Espasmo));
				P.Abdomen=8*Cae-6*Bote; P.Recoger=.55f*FMath::SmoothStep(.7f,1.9f,T)+.05f*Espasmo; P.Abrir=1.5f*Cae;
			}
			else if(Viuda)
			{
				// Panza arriba: queda apoyada en el lomo del vientre, que se vacía.
				P.Lugar=FVector(-4*Cae,Lado*12*Vuelca,-10*Cae*(1-Vuelca)+4*Vuelca-72*Hunde);
				P.Giro=FVector(-8*Cae*(1-Vuelca),0,Lado*(150*Vuelca+4*Espasmo)); P.Hinchar=-.16f*FMath::SmoothStep(.5f,1.8f,T);
				P.Abdomen=0;
			}
			else { P.Giro.Z=Lado*(96*Vuelca+4*Espasmo); P.Lugar.Z=-9*Cae+1.f*Vuelca-62*Hunde; P.Abdomen=-6*Vuelca; }
		}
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
			Error=FMath::Max(Error,float(FVector::Dist(Patas[I*3+2]->GetComponentTransform().TransformPosition(FVector(Plano.L[2],0,0)),Pies[I].Apoyo)));
	}
	const auto* A=AtaqueActual();
	const APawn* V=PresaVisual();
	const float Boca=V ? float(FVector::Dist2D(Malla->GetComponentTransform().TransformPosition(FVector(Plano.Boca.X+10,0,Plano.Boca.Z-3)),V->GetActorLocation())) : -1.f;
	return FString::Printf(TEXT("dist=%.0f boca=%.0f estado=%d ataque=%d T=%.2f reloj=%.2f v=%.0f aire=%d error=%.1f fase=%d"),V?FVector::Dist2D(V->GetActorLocation(),GetActorLocation()):-1.,Boca,int32(Estado),A?int32(A->Forma):-1,
		ProgresoTelegrafo(),Reloj,Ritmo.Size(),EnAire,Error,int32(bFuria));
}

float AAracnidoVeta::Piso(const FVector& P) const
{
	const float E=Plano.E;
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
	const float L1=Plano.L[0], L2=Plano.L[1], L3=Plano.L[2];
	// Quieta y sin pelear, de vez en cuando tantea el suelo con una pata delantera.
	const float Curiosa=bNueva && Estado==EEstadoEnemigoJE::Quieto && Ritmo.Size()<20.f ? FMath::Fmod(Tiempo*.23f+Fase,1.f) : 1.f;
	const float Tanteo=Curiosa<.2f ? FMath::Sin(Curiosa/.2f*PI) : 0.f;
	const int32 PataCuriosa=int32(Tiempo*.23f+Fase)%2 ? 0 : 4;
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
		const FVector Cadera(Plano.CaderaX-Plano.CaderaPaso*Par,S*Plano.CaderaY,Plano.CaderaZ);
		const float Rumbo=FMath::DegreesToRadians(39.f+34.f*Par);
		const FVector Fuera(FMath::Cos(Rumbo),S*FMath::Sin(Rumbo),0);
		// Reposo del pie en el plano del suelo.
		FVector Casilla=Mundo.TransformPositionNoScale((FVector(Cadera.X,Cadera.Y,0)+Fuera*(Plano.Radio+7.f*Postura.Abrir))*E);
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
		if(!Muerta && !Vuela && Par==0)
		{
			if(I==PataCuriosa && Tanteo>0.f && G<.05f) { G=.42f*Tanteo; Aire=Cadera+FVector(36,S*14,2); }
			if(Postura.Clavar>.02f)
			{
				// Punta clavada delante, a la altura del suelo aunque el cuerpo se incline.
				const FVector Hoja=Tronco.InverseTransformPosition(FVector((Plano.CaderaX+(Casta==ECasta::Huso?50.f:44.f)+Postura.Lugar.X)*E,S*(Casta==ECasta::Matriarca?20.f:7.f)*E,(Casta==ECasta::Huso?9.f:1.f)*E));
				Aire=FMath::Lerp(Aire,Hoja,FMath::Min(1.f,Postura.Clavar*1.4f));
				G=FMath::Max(G,FMath::Min(1.f,Postura.Clavar*1.6f));
			}
		}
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
		FVector Hacia=FVector::VectorPlaneProject(Pata-C,Arriba);
		const float Alcance=float(Hacia.Size());
		Hacia=Alcance>1.f ? Hacia/Alcance : Tronco.TransformVectorNoScale(Fuera).GetSafeNormal();
		FVector N[4]={C,C+Hacia*22+Arriba*20,FVector::ZeroVector,Pata};
		const float Inclina=FMath::Clamp(12.f*Alcance/48.f,1.f,22.f);
		N[2]=Pata-Hacia*Inclina+Arriba*FMath::Sqrt(L3*L3-Inclina*Inclina);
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
