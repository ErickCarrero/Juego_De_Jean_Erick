#include "RedVeta.h"
#include "Sistema/DatosJE.h"
#include "AudioJE.h"
#include "KitFilo.h"
#include "Sistema/PartidaJE.h"
#include "PlanetaMinas.h"
#include "CarretillaJE.h"
#include "InterfazJE.h"
#include "MovimientoFilo.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameSession.h"
#include "Net/UnrealNetwork.h"
#include "Sistema/EnemigoJE.h"
#include "UnrealClient.h"

APartidaVeta::APartidaVeta()
{
	static ConstructorHelpers::FClassFinder<AGameModeBase> Plantilla(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonGameMode"));
	if(Plantilla.Succeeded())
	{
		auto* M=Plantilla.Class->GetDefaultObject<AGameModeBase>();
		DefaultPawnClass=M->DefaultPawnClass;
		PlayerControllerClass=M->PlayerControllerClass;
	}
}
void APartidaVeta::PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage)
{
	Super::PreLogin(Options,Address,UniqueId,ErrorMessage);
	FString Clave;
	if(!FParse::Value(FCommandLine::Get(),TEXT("ClaveVeta="),Clave) || Clave.Len()<8 ||
		UGameplayStatics::ParseOption(Options,TEXT("Clave"))!=Clave) ErrorMessage=TEXT("Clave incorrecta");
	else if(GetNumPlayers()>=2) ErrorMessage=TEXT("Partida llena");
}
void APartidaVeta::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	if(GetNumPlayers()>2){GameSession->KickPlayer(NewPlayer,FText::FromString(TEXT("Partida llena"))); return;}
	FActorSpawnParameters Datos;
	Datos.Owner=NewPlayer;
	auto* E=GetWorld()->SpawnActor<AExploradorVeta>(Datos);
	E->Arquero=!NewPlayer->IsLocalController();
	UE_LOG(LogTemp,Display,TEXT("RED_VETA entrada=%d remoto=%d"),GetNumPlayers(),E->Arquero);
}
void APartidaVeta::Logout(AController* Exiting)
{
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
		if(It->GetOwner()==Exiting) It->Destroy();
	Super::Logout(Exiting);
}
AExploradorVeta::AExploradorVeta()
{
	bReplicates=true;
	bAlwaysRelevant=true;
	PrimaryActorTick.bCanEverTick=true;
	SetNetUpdateFrequency(30);
}
void AExploradorVeta::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AExploradorVeta,Cuerpo);
	DOREPLIFETIME(AExploradorVeta,Claves);
	DOREPLIFETIME(AExploradorVeta,Arquero);
	DOREPLIFETIME(AExploradorVeta,Salud);
	DOREPLIFETIME(AExploradorVeta,Bajas);
	DOREPLIFETIME(AExploradorVeta,Acciones);
	DOREPLIFETIME(AExploradorVeta,Montado);
	DOREPLIFETIME(AExploradorVeta,Conduce);
	DOREPLIFETIME(AExploradorVeta,UbicacionFilo);
	DOREPLIFETIME(AExploradorVeta,RelojEquipo);
	DOREPLIFETIME(AExploradorVeta,NivelEquipo);
	DOREPLIFETIME(AExploradorVeta,CarroPos);
	DOREPLIFETIME(AExploradorVeta,CarroYaw);
}
void AExploradorVeta::Enviar_Implementation(uint8 Pulsos)
{
	Acciones=Pulsos&127;
	Ultimo=GetWorld()->GetTimeSeconds();
}
void AExploradorVeta::AlternarAsiento_Implementation()
{
	const float T=GetWorld()->GetTimeSeconds();
	if(T-Uso<.35f || !Arquero || !Cuerpo || !Mina.IsValid()) return;
	Uso=T;
	if(auto* V=Mina->Carretilla.Get())
	{
		if(V->Lleva(Cuerpo)) V->Bajar();
		else V->Montar(Cuerpo);
	}
}


void AExploradorVeta::Premiar_Implementation(const FString& Id)
{
	if(!Cuerpo) return;
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	auto* R=ULibreriaPartidaJE::Buscar(Id);
	if(!K || !K->DatosPartida() || !R) return;
	if(!HasAuthority() && !K->DatosPartida()->Ganar(R)) return;
	Aviso=R->Nombre.ToString();
	Hasta=GetWorld()->GetTimeSeconds()+3;
}
void AExploradorVeta::Abrir_Implementation(ABotinRedVeta* B)
{
	if(!IsValid(B) || B->Tipo<3 || B->Tipo>=6 || !B->Alcance(Cuerpo)) return;
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	const int32 I=B->Tipo%3;
	if(!K || K->EstaMuerto() || K->bPasajero || K->bEmpujaCarga || Claves[I]<=0 || !K->DatosPartida()) return;
	auto* R=K->DatosPartida()->ElegirAlAzar();
	if(!R || !K->DatosPartida()->Ganar(R)) return;
	--Claves[I];
	B->Tipo+=3;
	B->Mostrar();
	B->ForceNetUpdate();
	Premiar(R->GetName());
	int32 Premios=1;
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
	{
		if(*It==this || !It->Cuerpo) continue;
		auto* Otro=It->Cuerpo->FindComponentByClass<UKitFilo>();
		if(!Otro || Otro->EstaMuerto() || !Otro->DatosPartida()) continue;
		auto* Extra=Otro->DatosPartida()->ElegirAlAzar();
		if(Extra && Otro->DatosPartida()->Ganar(Extra)){ It->Premiar(Extra->GetName()); ++Premios; }
	}
	UE_LOG(LogTemp,Display,TEXT("RED_COFRE archer=%d grado=%d quedan=%d premios=%d"),Arquero,I,Claves[I],Premios);
}
void AExploradorVeta::Botin(float Hora,bool Local,UKitFilo* K,APlayerController* PC)
{
	if(!Local && !HasAuthority()) return;
	if(K->EstaMuerto())
	{
		if(HasAuthority()) Claves=FIntVector::ZeroValue;
		Ayuda.Reset();
		return;
	}
	if(Hora<ProximaBusqueda) return;
	ProximaBusqueda=Hora+.09f;
	Cercano=nullptr;
	if(Local) Ayuda=Hora<Hasta ? Aviso : FString();
	if(K->bPasajero || K->bEmpujaCarga) return;
	int32 Abiertos=0,Total=0;
	for(TActorIterator<ABotinRedVeta> It(GetWorld());It;++It)
	{
		if(It->Tipo>=3) ++Total;
		if(It->Tipo>=6){++Abiertos;continue;}
		if(!It->Alcance(Cuerpo)) continue;
		if(It->Tipo<3)
		{
			if(!HasAuthority()) continue;
			++Claves[It->Tipo];
			UE_LOG(LogTemp,Display,TEXT("RED_LLAVE archer=%d grado=%d"),Arquero,It->Tipo);
			It->Destroy();
		}
		else if(Local && (!Cercano.IsValid() || It->GetDistanceTo(Cuerpo)<Cercano->GetDistanceTo(Cuerpo))) Cercano=*It;
	}
	if(!Local) return;
	if(Cercano.IsValid())
	{
		const int32 I=Cercano->Tipo%3;
		const TCHAR* Grado=I==2?TEXT("épica"):I==1?TEXT("rara"):TEXT("común");
		Ayuda=FString(Claves[I]>0?TEXT("[E] Abrir · llave "):TEXT("Falta llave "))+Grado;
	}
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("RedBotinQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		if(Arquero && Hora>2 && !PruebaSubio && Cercano.IsValid())
		{
			Abrir(Cercano.Get());
			Abrir(Cercano.Get());
			PruebaSubio=true;
		}
		if(Hora>4 && !PruebaBajo)
		{
			UE_LOG(LogTemp,Display,TEXT("RED_BOTIN archer=%d abiertos=%d total=%d saldo=%d premio=%s"),Arquero,Abiertos,Total,Claves.X,*Aviso);
			PruebaBajo=true;
		}
	}
#endif
}

void AExploradorVeta::Tick(float Dt)
{
	Super::Tick(Dt);
	if(!Mina.IsValid())
	{
		for(TActorIterator<APlanetaMinas> It(GetWorld());It;++It){Mina=*It;break;}
		if(!Mina.IsValid()) return;
	}
	auto* PC=Cast<APlayerController>(GetOwner());
	if(HasAuthority() && !Cuerpo && PC) Cuerpo=PC->GetCharacter();
	if(!IsValid(Cuerpo) || (PC && PC->GetPawn()!=Cuerpo)) return;
	const bool Local=Cuerpo->IsLocallyControlled();
	if(!HasAuthority() && Arquero && !Local) return;
	const auto T=Mina->GetActorTransform();
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	if(!Iniciado)
	{
		if(HasAuthority())
		{
			const FVector L=T.TransformPosition(FVector(-4345,Arquero?5:205,104));
			Cuerpo->TeleportTo(L,FRotator::ZeroRotator);
			PC->ClientSetRotation(FRotator(-12,0,0));
			Cuerpo->bAlwaysRelevant=true;
			Cuerpo->SetReplicateMovement(true);
		}
		if(!K)
		{
			K=NewObject<UKitFilo>(Cuerpo,TEXT("KitFilo"));
			K->Zona=[](){return UKitFilo::EZona::Veta;};
			K->PuntoReaparicion=[T,J2=Arquero](UKitFilo::EZona){
				return FTransform(FRotator::ZeroRotator,T.TransformPosition(FVector(-4345,J2?5:205,104)));
			};
			K->RegisterComponent();
		}
		if(!K->ElegirArcher(Arquero)) return;
		Iniciado=true;
		UE_LOG(LogTemp,Display,TEXT("RED_VETA listo autoridad=%d local=%d archer=%d"),HasAuthority(),Local,Arquero);
	}
	if(!K) return;
	const float Hora=GetWorld()->GetTimeSeconds();
	auto* V=Mina->Carretilla.Get();
	Botin(Hora,Local,K,PC);
	if(Local && PC && Cercano.IsValid() && !UInterfazJE::HayMenu(this) && PC->WasInputKeyJustPressed(EKeys::E)) Abrir(Cercano.Get());
	if(Local && PC)
	{
		uint8 M=0;
		const UInputAction* Atajos[]={K->IALigero,K->IAGuardia,K->IAFuerte,K->IAPaso,K->IACirculo,K->IAEsquivar};
		for(int i=0;i<6;i++) if(UMovimientoFilo::Pulsada(Cuerpo,Atajos[i])) M|=1<<i;
		if(K->Movimiento && K->Movimiento->EnSprint()) M|=64;
		if(UInterfazJE::HayMenu(this)) M=0;
		if(Arquero && PC->WasInputKeyJustPressed(EKeys::Z)) AlternarAsiento();
		if(!Arquero && V)
		{
			if(PC->WasInputKeyJustPressed(EKeys::T))
			{
				if(V->Empujando()) V->Soltar(); else V->Agarrar(Cuerpo);
			}
			V->Actualizar(Cuerpo,Dt);
			Conduce=V->Empujando();
			CarroPos=V->GetActorLocation();
			CarroYaw=V->GetActorRotation().Yaw;
		}
#if !UE_BUILD_SHIPPING
		if(FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
		{
			if(FParse::Param(FCommandLine::Get(),TEXT("RedCarroQA")) && V)
			{
				if(!Arquero && Hora>1 && !V->Empujando()) V->Agarrar(Cuerpo);
				if(!Arquero && Hora>1)
					for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
						if(It->Arquero && It->Montado) V->Guiar(Cuerpo,0,1);
				if(Arquero && Hora<2 && !Montado && !PruebaSubio)
				{
					const FVector Ruta=V->GetActorLocation()-V->GetActorRightVector()*150-Cuerpo->GetActorLocation();
					if(Ruta.Size2D()>46) Cuerpo->AddMovementInput(Ruta.GetSafeNormal2D());
				}
				if(Arquero && Hora>2.5 && !PruebaSubio){AlternarAsiento();PruebaSubio=true;}
				if(Arquero && Hora>10 && !PruebaBajo){AlternarAsiento();PruebaBajo=true;}
			}
			else if(Arquero && Hora<4 && !FParse::Param(FCommandLine::Get(),TEXT("RedBotinQA"))) Cuerpo->AddMovementInput(FVector::ForwardVector);
			if(Arquero && !Montado && Hora>4)
			{
				FVector Ojo; FRotator R;
				PC->GetPlayerViewPoint(Ojo,R);
				double Mejor=3000;
				for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
				{
					FVector A,B; float Radio;
					const double D=It->GetDistanceTo(Cuerpo);
					if(D<Mejor && It->EstaVivo() && It->CuerpoGolpeJE(A,B,Radio))
					{ Mejor=D; PC->SetControlRotation(((A+B)*.5-Ojo).Rotation()); }
				}
			}
			if(Arquero && (!FParse::Param(FCommandLine::Get(),TEXT("RedCarroQA")) || Hora>10.5) && FMath::Fmod(Hora,1.4f)<1) M|=1;
			if(!Arquero && Hora>45) GEngine->Exec(GetWorld(),TEXT("quit"));
			if(Arquero && Hora>15) GEngine->Exec(GetWorld(),TEXT("quit"));
		}
#endif
		Espera-=Dt;
		if(Anterior!=M || Espera<=0)
		{
			Enviar(M);
			Anterior=M;
			Espera=.06f;
		}
		K->EntradaRed=M;
	}
	else if(HasAuthority())
	{
		if(Hora-Ultimo>.35f) Acciones=0;
		K->EntradaRed=Acciones;
	}
	if(HasAuthority())
	{
		Salud=K->VidaActual();
		if(K->DatosPartida())
		{
			Bajas=K->DatosPartida()->Bajas();
			if(!Arquero)
			{
				UbicacionFilo=Cuerpo->GetActorLocation();
				RelojEquipo=FMath::FloorToFloat(K->DatosPartida()->Tiempo());
				NivelEquipo=K->DatosPartida()->NivelEnemigos();
			}
		}
		Montado=K->bPasajero;
	}
	else
	{
		if(Local && Salud<=0 && !K->EstaMuerto()) K->Morir();
		if(Local && K->EstaMuerto()) K->Muerto=Salud>0 ? .001f : FMath::Max(.25f,K->Muerto);
		if(!FMath::IsNearlyEqual(Salud,K->VidaActual())) K->FijarVida(Salud);
		if(!Arquero && !Local)
		{
			K->bEmpujaCarga=Conduce;
			if(!UbicacionFilo.IsNearlyZero() && Cuerpo->GetVelocity().IsNearlyZero() &&
				FVector::Dist(Cuerpo->GetActorLocation(),UbicacionFilo)>25)
				Cuerpo->SetActorLocation(UbicacionFilo,false,nullptr,ETeleportType::TeleportPhysics);
			if((Acciones&1) && !(Anterior&1) && K->AnimCortes.Num()) K->TocarAnim(K->AnimCortes[0],1.3f);
			Anterior=Acciones;
		}
		if(!Arquero && V && !CarroPos.IsNearlyZero()) V->SetActorLocationAndRotation(CarroPos,FRotator(0,CarroYaw,0));
		if(Arquero && V && Montado!=K->bPasajero)
		{
			if(Montado) V->Montar(Cuerpo,true);
			else V->Bajar(true);
		}
	}
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && int(Hora)!=int(Hora-Dt))
	{
		int Enemigos=0;
		for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It) if(It->EstaVivo()) ++Enemigos;
		UE_LOG(LogTemp,Display,TEXT("RED_QA t=%.1f archer=%d pos=%s vida=%.1f entrada=%d enemigos=%d asiento=%d"),Hora,Arquero,
			*T.InverseTransformPosition(Cuerpo->GetActorLocation()).ToString(),Salud,Acciones,Enemigos,K->bPasajero);
		if(Local && ((Arquero && int(Hora)==7) || (!Arquero && int(Hora)==16))) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Red.png"),true,false);
	}
#endif
}
