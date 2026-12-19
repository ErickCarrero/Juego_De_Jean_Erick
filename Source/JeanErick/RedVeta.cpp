#include "RedVeta.h"
#include "MuestraVendible.h"
#include "AracnidoVeta.h"
#include "Components/StaticMeshComponent.h"
#include "Sistema/DatosJE.h"
#include "AudioJE.h"
#include "KitFilo.h"
#include "Sistema/PartidaJE.h"
#include "PlanetaMinas.h"
#include "NaveBase.h"
#include "Camera/PlayerCameraManager.h"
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

ACargaPatrulla::ACargaPatrulla()
{
	bReplicates=true;
	bAlwaysRelevant=true;
	PrimaryActorTick.bCanEverTick=true;
	SetNetUpdateFrequency(15);
}
void ACargaPatrulla::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACargaPatrulla,Nombre);
	DOREPLIFETIME(ACargaPatrulla,Valor);
	DOREPLIFETIME(ACargaPatrulla,Escala);
	DOREPLIFETIME(ACargaPatrulla,Viva);
	DOREPLIFETIME(ACargaPatrulla,Lugar);
	DOREPLIFETIME(ACargaPatrulla,Giro);
	DOREPLIFETIME(ACargaPatrulla,Mano);
	DOREPLIFETIME(ACargaPatrulla,EnVagon);
}
void ACargaPatrulla::Vincular(AMuestraVendible* M)
{
	Pieza=M;
	Nombre=M->Nombre;
	Valor=M->Valor;
	Escala=M->EscalaBase;
	Viva=M->bVivo;
	Lugar=M->GetActorLocation();
	Giro=M->GetActorRotation();
}
void ACargaPatrulla::EndPlay(const EEndPlayReason::Type Reason)
{
	if(Pieza.IsValid() && Reason==EEndPlayReason::Destroyed) Pieza->Destroy();
	Super::EndPlay(Reason);
}
bool ACargaPatrulla::Cerca(ACharacter* P) const
{
	auto* M=Pieza.Get();
	if(!M || !P || EnVagon || Mano || M->EstaCargada() || M->bEnJaula || M->GetDistanceTo(P)>195) return false;
	FCollisionQueryParams Q(NAME_None,false,P);
	Q.AddIgnoredActor(M);
	return !GetWorld()->LineTraceTestByChannel(P->GetActorLocation(),M->GetActorLocation(),ECC_Visibility,Q);
}
void ACargaPatrulla::Tick(float Dt)
{
	Super::Tick(Dt);
	auto* M=Pieza.Get();
	if(HasAuthority())
	{
		if(!M){Destroy();return;}
		if(M->EstaCargada())
		{
			auto* C=Cast<ACharacter>(M->GetAttachParentActor());
			auto* K=C?C->FindComponentByClass<UKitFilo>():nullptr;
			if(!K || K->EstaMuerto() || !C->GetController()) M->DejarEnSuelo(M->GetActorLocation());
		}
		Mano=M->EstaCargada()?Cast<ACharacter>(M->GetAttachParentActor()):nullptr;
		EnVagon=M->bEnJaula;
		if(!Mano){Lugar=M->GetActorLocation();Giro=M->GetActorRotation();}
		return;
	}
	if(Nombre.IsEmpty()) return;
	if(!M)
	{
		M=GetWorld()->SpawnActor<AMuestraVendible>(Lugar,Giro);
		if(!M) return;
		Pieza=M;
		M->Configurar(Nombre,Valor,nullptr,nullptr,Escala,Viva);
		M->Malla->SetSimulatePhysics(false);
		M->SetActorEnableCollision(false);
	}
	if(Mano)
	{
		if(Mano->FindComponentByClass<UKitFilo>() && M->GetAttachParentActor()!=Mano) M->Recoger(Mano);
		return;
	}
	if(M->EstaCargada()) M->Encerrar(nullptr,Lugar);
	M->bEnJaula=EnVagon;
	M->SetActorLocationAndRotation(FMath::VInterpTo(M->GetActorLocation(),Lugar,Dt,28),Giro);
}
namespace Patrulla
{
	enum : uint8 { Mecanismo, Tomar, Dejar, Guardar, Retirar, Extraer, Vender, Diez, Cincuenta, Completar };
}
void AExploradorVeta::Liquidar(AExploradorVeta& Equipo,uint8 Accion)
{
	using namespace Patrulla;
	// El RPC pertenece al jugador que lo envÃ­a. El servidor elige la cuenta y el importe.
	int32& Saldo=Arquero?Equipo.Creditos.Y:Equipo.Creditos.X;
	int32& Aporte=Arquero?Equipo.Aportes.Y:Equipo.Aportes.X;
	int32& Precio=Arquero?Equipo.PorVender.Y:Equipo.PorVender.X;
	int32& Unidades=Arquero?Equipo.Existencias.Y:Equipo.Existencias.X;
	if(Accion==Vender)
	{
		if(Precio<=0 || Unidades<=0) return;
		Saldo+=Precio;
		Equipo.Bodega-=Unidades;
		Equipo.ValorBodega-=Precio;
		Unidades=Precio=0;
	}
	else
	{
		const int32 Falta=Equipo.MetaCuota-Equipo.Aportes.X-Equipo.Aportes.Y;
		const int32 Solicitado=Accion==Diez?10:Accion==Cincuenta?50:Accion==Completar?Falta:0;
		const int32 Pago=FMath::Min3(Solicitado,Saldo,Falta);
		if(Pago<=0) return;
		Saldo-=Pago;
		Aporte+=Pago;
	}
	Equipo.ForceNetUpdate();
	UE_LOG(LogTemp,Display,TEXT("ECONOMIA_RED archer=%d saldo=%d aporte=%d cuota=%d/%d"),Arquero,Saldo,Aporte,Equipo.Aportes.X+Equipo.Aportes.Y,Equipo.MetaCuota);
}
void AExploradorVeta::Operar_Implementation(uint8 Accion,ACargaPatrulla* Objetivo)
{
	using namespace Patrulla;
	const float Ahora=GetWorld()->GetTimeSeconds();
	if(!IsValid(Cuerpo) || !Mina.IsValid() || Ahora-UltimaOperacion<.21f) return;
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	if(!K || K->EstaMuerto() || K->bPasajero || K->bEmpujaCarga) return;
	UltimaOperacion=Ahora;
	auto* V=Mina->Carretilla.Get();
	auto* M=EnMano.IsValid()?EnMano->Pieza.Get():nullptr;
	if(M && M->GetAttachParentActor()!=Cuerpo) {EnMano.Reset();M=nullptr;}
	if(Accion>=Vender)
	{
		if(FVector::Dist(Cuerpo->GetActorLocation(),Mina->PosicionRampa())>=390) return;
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
			if(!It->Arquero){Liquidar(**It,Accion);break;}
		return;
	}
	if(Accion==Mecanismo)
	{
		FString A;
		if(!Mina->UsarElevador(Cuerpo,true,A)) Mina->UsarTaladro(Cuerpo,true,A);
	}
	else if(Accion==Tomar && !M && IsValid(Objetivo) && Objetivo->Cerca(Cuerpo))
	{
		Objetivo->Pieza->Recoger(Cuerpo);
		EnMano=Objetivo;
	}
	else if(Accion==Dejar && M && M->Soltar(Cuerpo->GetActorLocation()+Cuerpo->GetActorForwardVector()*110)) EnMano.Reset();
	else if(Accion==Guardar && M && V && V->Cerca(Cuerpo) && V->Guardar(M)){ M->GuardadaPorArcher=Arquero; EnMano.Reset(); }
	else if(Accion==Retirar && !M && V && V->Cerca(Cuerpo) && V->Cantidad()>0)
	{
		auto* Ultima=V->UltimaCarga();
		for(TActorIterator<ACargaPatrulla> It(GetWorld());It;++It)
			if(Ultima && It->Pieza.Get()==Ultima){ V->Sacar(); Ultima->Recoger(Cuerpo); EnMano=*It; break; }
	}
	else if(Accion==Extraer && FVector::Dist(Cuerpo->GetActorLocation(),Mina->PosicionRampa())<390)
	{
		for(TActorIterator<AExploradorVeta> Equipo(GetWorld());Equipo;++Equipo) if(!Equipo->Arquero)
		{
			auto Asegurar=[&](AMuestraVendible* Objeto)
			{
				if(!IsValid(Objeto)) return;
				const bool DeArcher=Objeto==M?Arquero:Objeto->GuardadaPorArcher;
				(DeArcher?Equipo->PorVender.Y:Equipo->PorVender.X)+=Objeto->Valor;
				++(DeArcher?Equipo->Existencias.Y:Equipo->Existencias.X);
				Equipo->Bodega++;
				Equipo->ValorBodega+=Objeto->Valor;
				Objeto->Destroy();
			};
			if(M){ Asegurar(M); EnMano.Reset(); }
			if(V && V->EnRampa() && V->Cerca(Cuerpo)) while(V->Cantidad()) Asegurar(V->Sacar());
			Equipo->ForceNetUpdate();
			UE_LOG(LogTemp,Display,TEXT("PATRULLA_BODEGA unidades=%d valor=%d"),Equipo->Bodega,Equipo->ValorBodega);
			break;
		}
	}
}
void AExploradorVeta::Interacciones(float Hora,UKitFilo* K,APlayerController* PC)
{
	using namespace Patrulla;
	EnRampa=false;
	if(K->EstaMuerto() || K->bPasajero || K->bEmpujaCarga || UInterfazJE::HayMenu(this)) return;
	if(ModoNave() && EnNave()) return;
	const AExploradorVeta* EquipoBordo=ModoNave()?EquipoNave():nullptr;
	const bool Subir=EquipoBordo && EquipoBordo->Nave==1 && !EquipoBordo->bEnVuelo && FVector::Dist(Cuerpo->GetActorLocation(),Mina->PosicionRampa())<300;
	auto* V=Mina->Carretilla.Get();
	const bool Carro=V && V->Cerca(Cuerpo);
	const bool Lleva=K->ManosOcupadas()>0;
	const bool Rampa=FVector::Dist(Cuerpo->GetActorLocation(),Mina->PosicionRampa())<390;
	EnRampa=Rampa;
	if(Rampa)
	{
		if(PC->WasInputKeyJustPressed(EKeys::Y)){Operar(Vender,nullptr);return;}
		if(PC->WasInputKeyJustPressed(EKeys::U)){Operar(Diez,nullptr);return;}
		if(PC->WasInputKeyJustPressed(EKeys::I)){Operar(Cincuenta,nullptr);return;}
		if(PC->WasInputKeyJustPressed(EKeys::O)){Operar(Completar,nullptr);return;}
	}
	ACargaPatrulla* Mejor=nullptr;
	if(!Lleva) for(TActorIterator<ACargaPatrulla> It(GetWorld());It;++It)
		if(It->Cerca(Cuerpo) && (!Mejor || It->Pieza->GetDistanceTo(Cuerpo)<Mejor->Pieza->GetDistanceTo(Cuerpo))) Mejor=*It;
	FString Texto;
	const bool Maquina=Mina->UsarElevador(Cuerpo,false,Texto) || Mina->UsarTaladro(Cuerpo,false,Texto);
	if(!Maquina && !Cercano.IsValid())
	{
		if(Mejor) Texto=TEXT("[E] ")+Mejor->Nombre;
		if(Carro && (Lleva || EnCarro>0)) Texto+=Lleva?TEXT(" [T] Cargar"):TEXT(" [G] Retirar");
		if(Lleva) Texto+=TEXT(" [G] Soltar");
		if(Rampa && (Lleva || (Carro && EnCarro>0 && V->EnRampa()))) Texto+=TEXT(" [X] Extraer");
		if(Subir && !Mejor) Texto+=TEXT(" [E] Subir a la nave");
	}
	if(!Texto.IsEmpty() && Hora>=Hasta) Ayuda=Texto;
	if(PC->WasInputKeyJustPressed(EKeys::E))
	{
		if(Maquina) Operar(Mecanismo,nullptr);
		else if(Cercano.IsValid()) Abrir(Cercano.Get());
		else if(Mejor) Operar(Tomar,Mejor);
		else if(Subir) Bordo(2);
	}
	else if(PC->WasInputKeyJustPressed(EKeys::G)) Operar(Lleva?Dejar:Retirar,nullptr);
	else if(PC->WasInputKeyJustPressed(EKeys::X)) Operar(Extraer,nullptr);
	else if(Lleva && PC->WasInputKeyJustPressed(EKeys::T)) Operar(Guardar,nullptr);
}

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
	if(auto* Meta=IConsoleManager::Get().FindConsoleVariable(TEXT("je.CuotaInicial")))
		E->MetaCuota=FMath::Clamp(Meta->GetInt(),1,1000000);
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
	DOREPLIFETIME(AExploradorVeta,Creditos);
	DOREPLIFETIME(AExploradorVeta,Aportes);
	DOREPLIFETIME(AExploradorVeta,PorVender);
	DOREPLIFETIME(AExploradorVeta,MetaCuota);
	DOREPLIFETIME(AExploradorVeta,Bodega);
	DOREPLIFETIME(AExploradorVeta,ValorBodega);
	DOREPLIFETIME(AExploradorVeta,EnCarro);
	DOREPLIFETIME(AExploradorVeta,Maquinas);
	DOREPLIFETIME(AExploradorVeta,Bajas);
	DOREPLIFETIME(AExploradorVeta,Acciones);
	DOREPLIFETIME(AExploradorVeta,Montado);
	DOREPLIFETIME(AExploradorVeta,Conduce);
	DOREPLIFETIME(AExploradorVeta,UbicacionFilo);
	DOREPLIFETIME(AExploradorVeta,RelojEquipo);
	DOREPLIFETIME(AExploradorVeta,NivelEquipo);
	DOREPLIFETIME(AExploradorVeta,CarroPos);
	DOREPLIFETIME(AExploradorVeta,CarroYaw);
	DOREPLIFETIME(AExploradorVeta,Nave);
	DOREPLIFETIME(AExploradorVeta,bEnVuelo);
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
		else if(auto* K=Cuerpo->FindComponentByClass<UKitFilo>(); K && !K->EstaMuerto() && !K->ManosOcupadas()) V->Montar(Cuerpo);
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
		const TCHAR* Grado=I==2?TEXT("Ã©pica"):I==1?TEXT("rara"):TEXT("comÃºn");
		Ayuda=FString(Claves[I]>0?TEXT("[E] Abrir Â· llave "):TEXT("Falta llave "))+Grado;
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
	if(ModoNave() && !Base.IsValid())
	{
		for(TActorIterator<ANaveBase> It(GetWorld());It;++It){Base=*It;break;}
		if(!Base.IsValid()) return;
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
			if(ModoNave())
			{
				const FTransform N=PuestoNave();
				Cuerpo->TeleportTo(N.GetLocation(),N.Rotator());
			}
			else Cuerpo->TeleportTo(L,FRotator::ZeroRotator);
#if !UE_BUILD_SHIPPING
			if(Arquero && FParse::Param(FCommandLine::Get(),TEXT("RedCargaQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
				Cuerpo->TeleportTo(T.TransformPosition(FVector(-4240,60,104)),FRotator::ZeroRotator);
#endif
			PC->ClientSetRotation(ModoNave()?FRotator(-12,Base->GiroLlegada().Yaw,0):FRotator(-12,0,0));
			Cuerpo->bAlwaysRelevant=true;
			Cuerpo->SetReplicateMovement(true);
		}
		if(!K)
		{
			K=NewObject<UKitFilo>(Cuerpo,TEXT("KitFilo"));
			K->Zona=[](){return UKitFilo::EZona::Veta;};
			K->PuntoReaparicion=[T,J2=Arquero,Yo=TWeakObjectPtr<AExploradorVeta>(this)](UKitFilo::EZona){
				// Con la nave en Ã³rbita se reaparece a bordo.
				const AExploradorVeta* E=Yo.IsValid()?Yo->EquipoNave():nullptr;
				if(ModoNave() && E && E->Nave==0 && Yo->Base.IsValid()) return Yo->PuestoNave();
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
	if(HasAuthority())
	{
		EnCarro=V?V->Cantidad():0;
		if(!Arquero) Maquinas=FIntVector(Mina->EnMarcha || Mina->AvanceElevador>0 ? (Mina->Subiendo?1:-1):0,FMath::RoundToInt(Mina->AvanceElevador*8000.),FMath::RoundToInt(Mina->SegundosSondeo*1000.f));
	}
	else if(!Arquero && Maquinas!=Visto)
	{
		Mina->SincronizarMaquinas(Maquinas);
		Visto=Maquinas;
	}
	const bool TeniaCarga=K->ManosOcupadas()!=0;
	if(Local && PC) Interacciones(Hora,K,PC);
	if(ModoNave())
	{
		if(Local && PC) Cabina(Hora,K,PC);
		if(HasAuthority() && !Arquero && bEnVuelo && Hora>=FinVuelo) TerminarVuelo();
#if !UE_BUILD_SHIPPING
		PruebaNave(Hora);
#endif
	}
#if !UE_BUILD_SHIPPING
	const bool Ensayo=FParse::Param(FCommandLine::Get(),TEXT("RedCargaQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
	const bool EconomiaQA=Ensayo && FParse::Param(FCommandLine::Get(),TEXT("RedEconomiaQA"));
	if(EconomiaQA && Local)
	{
		using namespace Patrulla;
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(!It->Arquero)
		{
			if(!Arquero && !PasoQA)
			{
				// Saldo de pruebas para comprobar el Ãºltimo aporte con sobrante.
				Creditos.X=260;
				PasoQA=1;
			}
			if(Arquero && PasoQA==5 && Hora>6 && It->PorVender.Y==70){Operar(Vender,nullptr);PasoQA++;}
			else if(Arquero && PasoQA==6 && Hora>6.5f){Operar(Vender,nullptr);PasoQA++;}
			else if(Arquero && PasoQA==7 && Hora>7){Operar(Cincuenta,nullptr);PasoQA++;}
			else if(Arquero && PasoQA==8 && Hora>7.5f){Operar(Diez,nullptr);PasoQA++;}
			else if(!Arquero && PasoQA==1 && Aportes.Y==60){Operar(Completar,nullptr);PasoQA++;}
			else if(Arquero && PasoQA==9 && Hora>8.5f){Operar(Completar,nullptr);PasoQA++;}
			if(int(Hora)!=int(Hora-Dt))
				UE_LOG(LogTemp,Display,TEXT("CUOTA_QA saldos=%d,%d aportes=%d,%d bodega=%d valor=%d"),It->Creditos.X,It->Creditos.Y,It->Aportes.X,It->Aportes.Y,It->Bodega,It->ValorBodega);
			if(Arquero && int(Hora)==10 && int(Hora-Dt)==9) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Cuota.png"),true,false);
		}
	}
	if(Ensayo && !EconomiaQA && HasAuthority() && !Arquero && GetWorld()->GetNumPlayerControllers()==2)
	{
		if(!InicioQA) InicioQA=Hora;
		const float t=Hora-InicioQA;
		if((PasoQA==0 && t>9) || (PasoQA==1 && t>22))
		{
			for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->Cuerpo)
			{
				const FVector Destino=PasoQA==0?FVector(6150,It->Arquero?1760:1940,100):FVector(It->Arquero?8300:8100,-1570,3720);
				It->Cuerpo->TeleportTo(T.TransformPosition(Destino),FRotator::ZeroRotator);
			}
			++PasoQA;
		}
	}
	if(Ensayo && HasAuthority() && !Arquero && PasoQA==2 && Mina->SegundosSondeo>11)
	{
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->Cuerpo)
			It->Cuerpo->TeleportTo(T.TransformPosition(FVector(6150,It->Arquero?1760:1940,3720)),FRotator::ZeroRotator);
		PasoQA=3;
	}
	if(Ensayo && HasAuthority() && !Arquero && PasoQA==3 && Mina->SegundosSondeo>13)
	{
		Operar(Patrulla::Mecanismo,nullptr);
		PasoQA=4;
	}
	if(Ensayo && HasAuthority() && !Arquero && PasoQA==4 && Mina->SegundosSondeo>=62)
	{
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->Cuerpo)
			It->Cuerpo->TeleportTo(T.TransformPosition(FVector(It->Arquero?8720:8450,-170,-4100)),FRotator::ZeroRotator,false,true);
		PasoQA=5;
	}
	if(Ensayo && Local && Arquero)
	{
		const FVector L=T.InverseTransformPosition(Cuerpo->GetActorLocation());
		if(PasoQA==0 && Hora>1)
		{
			for(TActorIterator<ACargaPatrulla> It(GetWorld());It;++It)
				if(It->Cerca(Cuerpo)){ Operar(Patrulla::Tomar,*It);++PasoQA;break; }
		}
		else if(PasoQA==1 && Hora>2 && K->ManosOcupadas()){Operar(Patrulla::Guardar,nullptr);++PasoQA;}
		else if(PasoQA==2 && Hora>3 && EnCarro){Operar(Patrulla::Retirar,nullptr);++PasoQA;}
		else if(PasoQA==3 && Hora>4 && K->ManosOcupadas()){Operar(Patrulla::Guardar,nullptr);++PasoQA;}
		else if(PasoQA==4 && Hora>5 && EnCarro){Operar(Patrulla::Extraer,nullptr);++PasoQA;}
		if(L.X>6000 && L.X<6300 && L.Z<115 && Hora>8 && PasoQA<6){Operar(Patrulla::Mecanismo,nullptr);PasoQA=6;}
		if(L.X>8000 && PasoQA<7){Operar(Patrulla::Mecanismo,nullptr);PasoQA=7;}
	}
	if(Ensayo && int(Hora)!=int(Hora-Dt))
	{
		if(Local && Mina->SegundosSondeo>=63)
		{
			int32 N=0,J=0;
			for(TActorIterator<AAracnidoVeta> It(GetWorld());It;++It){++N; if(It->Casta==AAracnidoVeta::ECasta::Matriarca) ++J;}
			int32 Objetos=0;
			for(TActorIterator<ACargaPatrulla> It(GetWorld());It;++It) if(T.InverseTransformPosition(It->Lugar).Z<-12000) ++Objetos;
			UE_LOG(LogTemp,Display,TEXT("SIMARED aranas=%d matriarcas=%d muestras=%d"),N,J,Objetos);
			if(HasAuthority() && PasoQA==5 && Hora-InicioQA>90 && J==1)
			{
				for(TActorIterator<AAracnidoVeta> It(GetWorld());It;++It)
					if(It->Casta==AAracnidoVeta::ECasta::Matriarca)
					{
						FInfoDanoJE Golpe;
						Golpe.Cantidad=It->VidaMaxima()*100;
						Golpe.Causante=Cuerpo;
						Golpe.Origen=Cuerpo->GetActorLocation();
						It->RecibirDanoJE(Golpe);
						PasoQA=6;
					}
			}
		}
		if(Local && (int(Hora)==14 || int(Hora)==30 || int(Hora)==88)) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Operacion%d.png"),int(Hora)),true,false);
		UE_LOG(LogTemp,Display,TEXT("CARGA_QA t=%d archer=%d z=%.1f mano=%d carro=%d bodega=%d altura=%.1f taladro=%.2f paso=%d"),int(Hora),Arquero,T.InverseTransformPosition(Cuerpo->GetActorLocation()).Z,K->ManosOcupadas(),EnCarro,Bodega,Mina->AlturaElevador,Mina->SegundosSondeo,PasoQA);
	}
#else
	const bool Ensayo=false,EconomiaQA=false;
#endif

	if(Local && PC)
	{
		uint8 M=0;
		const UInputAction* Atajos[]={K->IALigero,K->IAGuardia,K->IAFuerte,K->IAPaso,K->IACirculo,K->IAEsquivar};
		for(int i=0;i<6;i++) if(UMovimientoFilo::Pulsada(Cuerpo,Atajos[i])) M|=1<<i;
		if(K->Movimiento && K->Movimiento->EnSprint()) M|=64;
		if(UInterfazJE::HayMenu(this)) M=0;
		if(Arquero && !K->ManosOcupadas() && PC->WasInputKeyJustPressed(EKeys::Z)) AlternarAsiento();
		if(!Arquero && V)
		{
			if(!TeniaCarga && !K->ManosOcupadas() && !UInterfazJE::HayMenu(this) && PC->WasInputKeyJustPressed(EKeys::T))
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
			else if(!Ensayo && Arquero && Hora<4 && !FParse::Param(FCommandLine::Get(),TEXT("RedBotinQA"))) Cuerpo->AddMovementInput(FVector::ForwardVector);
			if(!Ensayo && Arquero && !Montado && Hora>4)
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
			if(!Ensayo && Arquero && (!FParse::Param(FCommandLine::Get(),TEXT("RedCarroQA")) || Hora>10.5) && FMath::Fmod(Hora,1.4f)<1) M|=1;
			if(!Arquero && Hora>(EconomiaQA?35:Ensayo?106:45)) GEngine->Exec(GetWorld(),TEXT("quit"));
			if(Arquero && Hora>(EconomiaQA?13:Ensayo?96:15)) GEngine->Exec(GetWorld(),TEXT("quit"));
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
			// Al entrar con una base mÃ³vil ya asignada, puede llegar primero el movimiento
			// relativo al suelo. Corregir tambiÃ©n si el proxy ya estÃ¡ cayendo.
			const double Desfase=FVector::Dist(Cuerpo->GetActorLocation(),UbicacionFilo);
			if(!UbicacionFilo.IsNearlyZero() && (Desfase>600 || (Desfase>25 && !Mina->EnMarcha && Cuerpo->GetVelocity().IsNearlyZero())))
			{
				if(Desfase>600)
				{
					Cuerpo->SetBase(static_cast<UPrimitiveComponent*>(nullptr));
					Cuerpo->GetCharacterMovement()->StopMovementImmediately();
				}
				Cuerpo->SetActorLocation(UbicacionFilo,false,nullptr,ETeleportType::TeleportPhysics);
			}
			const uint8 Inicio=Acciones&~Anterior;
			if(!Conduce && !K->EstaMuerto())
			{
				if(Inicio&32) K->TocarMontaje(K->AMEsquivar,1.f);
				else if(Inicio&16) K->TocarAnim(K->AnimCirculoCarga,1.f);
				else if(Inicio&8) K->TocarAnim(K->AnimPaso,1.38f);
				else if(Inicio&4) K->TocarMontaje(K->AMFuerte,1.f);
				else if(Inicio&2) K->TocarAnim(K->AnimGuardia,1.f);
				else if((Inicio&1) && K->AnimCortes.Num()) K->TocarAnim(K->AnimCortes[CorteRed++%K->AnimCortes.Num()],1.3f);
			}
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

// =====================================================================
// Nave compartida (-RedNave). PRUEBA: la patrulla empieza en Ã³rbita dentro de la nave.
// La consola central despega, la escotilla baja a Veta-9 y la rampa de la mina sube a bordo.
// Regla de Fred: no se despega si algÃºn jugador vivo no estÃ¡ dentro. Un jugador muerto no bloquea
// y al llegar a la Ã³rbita vuelve a bordo con los demÃ¡s.
// =====================================================================
bool AExploradorVeta::ModoNave()
{
	return FParse::Param(FCommandLine::Get(),TEXT("RedNave"));
}
AExploradorVeta* AExploradorVeta::EquipoNave() const
{
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(!It->Arquero) return *It;
	return nullptr;
}
bool AExploradorVeta::EnNave() const
{
	if(!Base.IsValid() || !IsValid(Cuerpo)) return false;
	const FVector L=Base->GetActorTransform().InverseTransformPosition(Cuerpo->GetActorLocation());
	return FMath::Abs(L.X)<ANaveBase::Largo*.5f+80 && FMath::Abs(L.Y)<ANaveBase::Ancho*.5f+80 && L.Z>-120 && L.Z<ANaveBase::Alto+200;
}
FTransform AExploradorVeta::PuestoNave() const
{
	if(!Base.IsValid()) return FTransform::Identity;
	const FRotator Giro=Base->GiroLlegada();
	const FVector Lado=FRotationMatrix(Giro).GetUnitAxis(EAxis::Y)*(Arquero?-90.f:90.f);
	return FTransform(FRotator(0,Giro.Yaw,0),Base->PuntoLlegada()+Lado);
}
void AExploradorVeta::CambioNave()
{
	if(Mina.IsValid()) Mina->MostrarNave(Nave==1);
	else for(TActorIterator<APlanetaMinas> It(GetWorld());It;++It){It->MostrarNave(Nave==1);break;}
}
void AExploradorVeta::Cabeceo_Implementation(uint8 Fase,const FString& Texto)
{
	auto* PC=Cast<APlayerController>(GetOwner());
	if(PC && PC->PlayerCameraManager)
	{
		if(Fase==0) PC->PlayerCameraManager->StartCameraFade(0.f,1.f,1.8f,FLinearColor::Black,false,true);
		else if(Fase==1) PC->PlayerCameraManager->StartCameraFade(1.f,0.f,1.2f,FLinearColor::Black,false,false);
	}
	if(Fase==0 && Cuerpo) AudioJE::Local(Cuerpo,TEXT("Cabina_Despegue"));
	if(Fase==1 && Cuerpo) AudioJE::Local(Cuerpo,TEXT("Cabina_Puerta"));
	if(!Texto.IsEmpty())
	{
		Aviso=Texto;
		Hasta=GetWorld()->GetTimeSeconds()+4;
		Ayuda=Texto;
	}
}
void AExploradorVeta::Cabina(float Hora,UKitFilo* K,APlayerController* PC)
{
	const AExploradorVeta* Equipo=EquipoNave();
	if(!Equipo || !Base.IsValid() || !EnNave() || K->EstaMuerto() || UInterfazJE::HayMenu(this)) return;
	const FVector P=Cuerpo->GetActorLocation();
	FString Texto;
	uint8 Accion=255;
	if(Equipo->bEnVuelo) Texto=Equipo->Nave?TEXT("Despegando hacia la Ã³rbita..."):TEXT("Descendiendo a Veta-9...");
	else if(FVector::Dist2D(P,Base->PosicionConsolaCentral())<260)
	{
		Texto=Equipo->Nave?TEXT("[E] Despegar a la Ã³rbita"):TEXT("[E] Despegar a Veta-9");
		Accion=0;
	}
	else if(FVector::Dist2D(P,Base->PosicionEscotilla())<240)
	{
		if(Equipo->Nave){Texto=TEXT("[E] Bajar a Veta-9");Accion=1;}
		else Texto=TEXT("Escotilla sellada: estamos en Ã³rbita");
	}
	if(!Texto.IsEmpty() && Hora>=Hasta) Ayuda=Texto;
	if(Accion!=255 && PC->WasInputKeyJustPressed(EKeys::E)) Bordo(Accion);
}
void AExploradorVeta::Bordo_Implementation(uint8 Accion)
{
	AExploradorVeta* Equipo=EquipoNave();
	if(!Equipo || !IsValid(Cuerpo) || !Mina.IsValid() || !Base.IsValid() || Equipo->bEnVuelo) return;
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	if(!K || K->EstaMuerto() || K->bPasajero) return;
	const FVector P=Cuerpo->GetActorLocation();
	auto* PC=Cast<APlayerController>(GetOwner());
	if(Accion==1)
	{
		if(Equipo->Nave!=1 || FVector::Dist2D(P,Base->PosicionEscotilla())>=300) return;
		const FRotator Giro=Mina->GiroLlegada();
		const FVector Lado=FRotationMatrix(Giro).GetUnitAxis(EAxis::Y)*(Arquero?-80.f:80.f);
		Cuerpo->TeleportTo(Mina->PuntoLlegada()+Lado,FRotator(0,Giro.Yaw,0));
		if(PC) PC->ClientSetRotation(FRotator(-8,Giro.Yaw,0));
		Cabeceo(1,TEXT("Veta-9"));
		UE_LOG(LogTemp,Display,TEXT("RED_NAVE bajar archer=%d"),Arquero);
		return;
	}
	if(Accion==2)
	{
		if(Equipo->Nave!=1 || FVector::Dist(P,Mina->PosicionRampa())>=330) return;
		const FTransform N=PuestoNave();
		Cuerpo->TeleportTo(N.GetLocation(),N.Rotator());
		if(PC) PC->ClientSetRotation(FRotator(-12,N.Rotator().Yaw,0));
		Cabeceo(1,TEXT("A bordo"));
		UE_LOG(LogTemp,Display,TEXT("RED_NAVE subir archer=%d"),Arquero);
		return;
	}
	if(Accion!=0 || FVector::Dist2D(P,Base->PosicionConsolaCentral())>=320) return;
	int32 Jugadores=0;
	FString Falta;
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
	{
		if(!IsValid(It->Cuerpo)) continue;
		++Jugadores;
		auto* Otro=It->Cuerpo->FindComponentByClass<UKitFilo>();
		const bool Muerto=!Otro || Otro->EstaMuerto() || It->Salud<=0;
		if(!Muerto && !It->EnNave()) Falta=It->Arquero?TEXT("Archer"):TEXT("Filo");
	}
	if(Jugadores<2 && !FParse::Param(FCommandLine::Get(),TEXT("RedNaveSolo")))
	{
		Cabeceo(2,TEXT("Despegue bloqueado: falta tu compaÃ±ero en la nave"));
		UE_LOG(LogTemp,Display,TEXT("RED_NAVE bloqueado jugadores=%d"),Jugadores);
		return;
	}
	if(!Falta.IsEmpty())
	{
		Cabeceo(2,FString::Printf(TEXT("Despegue bloqueado: %s no estÃ¡ en la nave"),*Falta));
		UE_LOG(LogTemp,Display,TEXT("RED_NAVE bloqueado falta=%s"),*Falta);
		return;
	}
	Equipo->bEnVuelo=true;
	Equipo->FinVuelo=GetWorld()->GetTimeSeconds()+4.f;
	Equipo->ForceNetUpdate();
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
		It->Cabeceo(0,Equipo->Nave?TEXT("Despegando hacia la Ã³rbita"):TEXT("Rumbo a Veta-9"));
	UE_LOG(LogTemp,Display,TEXT("RED_NAVE despegue desde=%d archer=%d jugadores=%d"),Equipo->Nave,Arquero,Jugadores);
}
void AExploradorVeta::TerminarVuelo()
{
	bEnVuelo=false;
	Nave=Nave?0:1;
	CambioNave();
	ForceNetUpdate();
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
	{
		// Al subir a la Ã³rbita nadie se queda en el planeta: el que estaba muerto vuelve a bordo.
		if(Nave==0 && IsValid(It->Cuerpo) && !It->EnNave())
		{
			const FTransform N=It->PuestoNave();
			It->Cuerpo->TeleportTo(N.GetLocation(),N.Rotator(),false,true);
		}
		It->Cabeceo(1,Nave?TEXT("Aterrizaje en Veta-9 Â· baja por la escotilla"):TEXT("En Ã³rbita"));
	}
	UE_LOG(LogTemp,Display,TEXT("RED_NAVE llegada nave=%d"),Nave);
}
#if !UE_BUILD_SHIPPING
// Prueba local de dos procesos: -RedVeta -RedNave -RedNaveQA -UserDir=<carpeta>.
void AExploradorVeta::PruebaNave(float Hora)
{
	const FString Cmd=FCommandLine::Get();
	// Sin -RedQA: esa bandera activa la rutina de combate de la patrulla y su propio cierre.
	if(!FParse::Param(*Cmd,TEXT("RedNaveQA")) || !Cmd.Contains(TEXT("-UserDir="))) return;
	const bool Local=Cuerpo && Cuerpo->IsLocallyControlled();
	if(Local && Arquero && Hora>2.f && Hora<4.f && Cuerpo) Cuerpo->AddMovementInput(Cuerpo->GetActorForwardVector());
	if(Local && int(Hora)!=int(Hora-GetWorld()->GetDeltaSeconds()))
	{
		const AExploradorVeta* E=EquipoNave();
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->Cuerpo)
			UE_LOG(LogTemp,Display,TEXT("RED_NAVE_QA t=%d visto_por=%d jugador=%d pos=%s a_bordo=%d nave=%d vuelo=%d"),int(Hora),Arquero,It->Arquero,
				*It->Cuerpo->GetActorLocation().ToString(),It->EnNave(),E?E->Nave:-1,E?E->bEnVuelo:0);
		if(Arquero && int(Hora)==6) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("NaveRed_Archer.png"),true,false);
		if(Arquero && Hora>45) GEngine->Exec(GetWorld(),TEXT("quit"));
	}
	if(!HasAuthority() || Arquero || GetWorld()->GetNumPlayerControllers()<2) return;
	if(!InicioNaveQA) InicioNaveQA=Hora;
	const float t=Hora-InicioNaveQA;
	AExploradorVeta* Archer=nullptr;
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->Arquero) Archer=*It;
	if(!Archer || !IsValid(Archer->Cuerpo) || !IsValid(Cuerpo)) return;
	const FTransform Consola(FRotator::ZeroRotator,Base->PosicionConsolaCentral()+FVector(0,0,110));
	auto Estado=[&](const TCHAR* Que){
		UE_LOG(LogTemp,Display,TEXT("RED_NAVE_PASO %s nave=%d vuelo=%d filo_a_bordo=%d archer_a_bordo=%d"),Que,Nave,bEnVuelo,EnNave(),Archer->EnNave());
	};
	switch(PasoNaveQA)
	{
	case 0: if(t>7){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("NaveRed_Filo.png"),true,false); Estado(TEXT("inicio")); Archer->Cuerpo->TeleportTo(Mina->PuntoLlegada(),FRotator::ZeroRotator); ++PasoNaveQA; } break;
	case 1: if(t>9){ Cuerpo->TeleportTo(Consola.GetLocation(),FRotator::ZeroRotator); ++PasoNaveQA; } break;
	case 2: if(t>10){ Bordo(0); Estado(TEXT("archer_fuera_bloqueo")); ++PasoNaveQA; } break;
	case 3: if(t>11){ const FTransform N=Archer->PuestoNave(); Archer->Cuerpo->TeleportTo(N.GetLocation(),N.Rotator()); ++PasoNaveQA; } break;
	case 4: if(t>13){ Bordo(0); Estado(TEXT("los_dos_despegue")); ++PasoNaveQA; } break;
	case 5: if(!bEnVuelo && Nave==1){ Estado(TEXT("aterrizaje")); Archer->Cuerpo->TeleportTo(Base->PosicionEscotilla()+FVector(0,0,110),FRotator::ZeroRotator); ++PasoNaveQA; } break;
	case 6: if(t>21){ Archer->Bordo(1); ++PasoNaveQA; } break;
	case 7: if(t>23){ Bordo(0); Estado(TEXT("archer_en_mina_bloqueo")); ++PasoNaveQA; } break;
	case 8: if(t>24){ if(auto* K=Archer->Cuerpo->FindComponentByClass<UKitFilo>()){ K->FijarVida(0); K->Morir(); } ++PasoNaveQA; } break;
	case 9: if(t>24.5f){ Bordo(0); Estado(TEXT("archer_muerto_despegue")); ++PasoNaveQA; } break;
	case 10: if(!bEnVuelo && Nave==0){ Estado(TEXT("orbita")); InicioNaveQA=Hora-100; ++PasoNaveQA; } break;
	case 11: if(t>106){ Estado(TEXT("fin")); UE_LOG(LogTemp,Display,TEXT("RED_NAVE_FIN")); GEngine->Exec(GetWorld(),TEXT("quit")); ++PasoNaveQA; } break;
	default: break;
	}
}
#endif
