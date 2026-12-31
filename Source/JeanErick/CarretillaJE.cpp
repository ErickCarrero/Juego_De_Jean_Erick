#include "CarretillaJE.h"
#include "IdiomaJE.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "AudioJE.h"
#include "Components/CapsuleComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Forja.h"
#include "KitFilo.h"
#include "MuestraVendible.h"
#include "NaveBase.h"
#include "PlanetaMinas.h"
#include "PlanetaSaldo.h"
#include "Sistema/EnemigoJE.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

ACarretillaJE::ACarretillaJE()
{
	auto* Caja=CreateDefaultSubobject<UBoxComponent>(TEXT("Bastidor"));
	SetRootComponent(Caja);
	PlataformaMovil=CreateDefaultSubobject<USceneComponent>(TEXT("SuspensionCarga"));
	PlataformaMovil->SetupAttachment(Caja);
	Caja->InitBoxExtent(FVector(76,59,33));
	Caja->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Caja->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
	Caja->CanCharacterStepUpOn=ECB_No;
	Caja->SetGenerateOverlapEvents(false);
}

void ACarretillaJE::BeginPlay()
{
	Super::BeginPlay();
	// Las ruedas giran sobre los pivotes originales. La banda se desplaza 13 cm en la malla
	// para apoyar sobre los rieles de 140 cm de ancho sin cambiar la física del carro.
	Distrito::FKit Remache(this);
	const bool Nuevo=!FParse::Param(FCommandLine::Get(),TEXT("RemacheOriginal")) &&
		Remache.Preparar({TEXT("RMCarro"),TEXT("RMRuedaI"),TEXT("RMRuedaD")});
	if(Cast<APlanetaSaldo>(GetOwner()))
		if(auto* Carro=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/SaldoFinal/Mallas/SM_S_CarroExpedicion.SM_S_CarroExpedicion")))
		{
			// El carro de compras lleva las ruedas en la propia malla.
			auto* C=NewObject<UStaticMeshComponent>(this,TEXT("CarroCompras"));
			C->SetStaticMesh(Carro);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCanEverAffectNavigation(false);
			C->SetupAttachment(PlataformaMovil);
			C->SetRelativeLocation(FVector(0,0,-42));
			C->RegisterComponent();
			Chasis=C;
			return;
		}
	Chasis=Forja::Movil(this,Nuevo?TEXT("RMCarro"):TEXT("F9Carretilla"),FVector(0,0,-42));
	if(Chasis.IsValid() && !Nuevo)
		if(auto* Tolva=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Minas/SM_M_VagonExpedicion.SM_M_VagonExpedicion")))
			Chasis->SetStaticMesh(Tolva);
	for(int X : {-50,50}) for(int Y : {-57,57})
	{
		const TCHAR* Rueda=Y<0?TEXT("RMRuedaI"):TEXT("RMRuedaD");
		Ruedas.Add(Forja::Movil(this,Nuevo?Rueda:TEXT("F9RuedaCarga"),FVector(X,Y,-21)));
	}
	if(Nuevo && Chasis.IsValid())
	{
		Chasis->SetCastShadow(true);
		for(auto R:Ruedas) if(R.IsValid()) R->SetCastShadow(true);
		UE_LOG(LogTemp,Display,TEXT("REMACHE_MOVIL ruedas=%d"),Ruedas.Num());
	}
	if(Chasis.IsValid()) Chasis->AttachToComponent(PlataformaMovil,FAttachmentTransformRules::KeepRelativeTransform);
	for(auto R:Ruedas) if(R.IsValid()) R->AttachToComponent(PlataformaMovil,FAttachmentTransformRules::KeepRelativeTransform);
}

void ACarretillaJE::Aparcar(FVector Lugar,FRotator Giro)
{
	Bajar(true);
	Soltar();
	Interrumpir(Ladron.Get());
	PlataformaMovil->SetRelativeRotation(FRotator::ZeroRotator);
	SetActorLocationAndRotation(Lugar+FVector(0,0,45),Giro,false,nullptr,ETeleportType::TeleportPhysics);
}

bool ACarretillaJE::Cerca(const APawn* P) const
{
	if(!P || FVector::Dist(P->GetActorLocation(),GetActorLocation())>209) return false;
	FCollisionQueryParams Q(NAME_None,false,this);
	Q.AddIgnoredActor(P);
	return !GetWorld()->LineTraceTestByChannel(P->GetActorLocation(),GetActorLocation(),ECC_Visibility,Q);
}

bool ACarretillaJE::Encima(const APawn* P) const
{
	if(!P) return false;
	const FVector Pie=GetActorTransform().InverseTransformPosition(P->GetActorLocation())-FVector(0,0,P->GetSimpleCollisionHalfHeight());
	return FMath::Abs(Pie.X)<81 && FMath::Abs(Pie.Y)<62 && Pie.Z>=30 && Pie.Z<60;
}

bool ACarretillaJE::EnMango(const APawn* P) const
{
	if(!P || Encima(P) || !Cerca(P)) return false;
	const FVector D=GetActorTransform().InverseTransformPosition(P->GetActorLocation());
	return D.X < -88 && FMath::Abs(D.Y)<82;
}

bool ACarretillaJE::EnRampa() const
{
	const auto* Mina=Cast<APlanetaJE>(GetOwner());
	return Mina && (FVector::Dist(GetActorLocation(),Mina->PosicionRampa())<470 ||
		FVector::Dist(GetActorLocation(),Mina->Apartadero())<300);
}

bool ACarretillaJE::Situar(APawn* P,float Dt)
{
	const FVector Antes=GetActorLocation();
	FRotator Giro(0,P->GetActorRotation().Yaw,0);
	float Pendiente=0;
	FVector Centro=P->GetActorLocation()+Giro.Vector()*140;
	if(bGuiado)
	{
		const auto* Mina=Cast<APlanetaMinas>(GetOwner());
		const FVector Pie=P->GetActorLocation()-FVector(0,0,P->GetSimpleCollisionHalfHeight());
		FVector Objetivo;
		if(Mina && Mina->SeguirVia(Pie,GetActorForwardVector(),140,Objetivo) && FVector::Dist2D(Pie,Objetivo)>110)
		{
			Giro=(Objetivo-Pie).GetSafeNormal2D().Rotation();
			// Conservar el ángulo que el jugador eligió respecto al manillar.
			if(auto* PC=P->GetController(); PC && Dt>0.f)
			{
				auto Vista=PC->GetControlRotation();
				Vista.Yaw+=FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw,Giro.Yaw);
				PC->SetControlRotation(Vista);
			}
			P->SetActorRotation(Giro);
			Centro=FVector(Objetivo.X,Objetivo.Y,Objetivo.Z+92);
			// Orientar la tolva, las ruedas y su contenido según el desnivel entre ejes.
			FVector Trasero,Delantero;
			if(Mina->SeguirVia(Pie,Giro.Vector(),90,Trasero) && Mina->SeguirVia(Pie,Giro.Vector(),190,Delantero))
				Pendiente=FMath::Clamp(float((Delantero-Trasero).Rotation().Pitch),-44.f,44.f);
		}
		else
		{
			UE_LOG(LogTemp,Verbose,TEXT("VAGON_SIN_GUIA pie=%s"),*Pie.ToString());
			bGuiado=false;
		}
	}
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RutaCarretilla),false,this);
	Q.AddIgnoredActor(P);
	if(Pasajero.IsValid()) Q.AddIgnoredActor(Pasajero.Get());
	FVector Destino;
	if(bGuiado)
	{
		// En un cambio de pendiente, el eje precede al jugador hasta 1,4 m.
		// Seguir la cota de la vía también sobre una junta del suelo.
		Destino=Centro-FVector(0,0,38);
	}
	else
	{
		FHitResult Suelo;
		if(!GetWorld()->LineTraceSingleByChannel(Suelo,Centro+FVector(0,0,25),Centro-FVector(0,0,195),ECC_Visibility,Q)
			|| Suelo.ImpactNormal.Z<.68 || FMath::Abs(Suelo.ImpactPoint.Z-P->GetActorLocation().Z+P->GetSimpleCollisionHalfHeight())>58) return false;
		Destino=Suelo.ImpactPoint+FVector(0,0,43);
	}
	if(Dt>0 && FVector::Dist(Antes,Destino)>115) return false;
	// Mantener el barrido del bastidor frente a los obstáculos laterales.
	FHitResult Bloqueo;
	if(GetWorld()->SweepSingleByChannel(Bloqueo,Antes+FVector(0,0,13),Destino+FVector(0,0,13),
		FRotator(Pendiente,Giro.Yaw,0).Quaternion(),ECC_Visibility,FCollisionShape::MakeBox(FVector(74,57,25)),Q))
	{
		UE_LOG(LogTemp,Verbose,TEXT("VAGON_BLOQUEO %s %s"),*GetNameSafe(Bloqueo.GetComponent()),*Bloqueo.ImpactNormal.ToString());
		return false;
	}
	if(auto* C=Pasajero.Get())
	{
		if(GetWorld()->SweepTestByChannel(C->GetActorLocation(),Asiento(Destino,Giro),FQuat::Identity,
			ECC_Pawn,C->GetCapsuleComponent()->GetCollisionShape(),Q)) return false;
	}
	SetActorLocationAndRotation(Destino,Giro);
	const float Inclinacion=FMath::FInterpTo(float(PlataformaMovil->GetRelativeRotation().Pitch),Pendiente,Dt,18.f);
	PlataformaMovil->SetRelativeRotation(FRotator(Inclinacion,0,0));
	const double Distancia=FVector::Dist2D(Antes,Destino);
	if(bGuiado && Dt>0 && Distancia>.05)
	{
		Rodado+=Distancia;
		if(Rodado>=184.f)
		{
			Rodado=FMath::Fmod(Rodado,184.f);
			AudioJE::Mundo(this,TEXT("Via_Rodaje"),Destino,.18f+.012f*Cantidad());
		}
	}
	GiroRuedas=FMath::Fmod(GiroRuedas-FMath::RadiansToDegrees(((Destino-Antes)|Giro.Vector())/21.),360.);
	for(auto R : Ruedas) if(R.IsValid()) R->SetRelativeRotation(FRotator(GiroRuedas,0,0));
	return true;
}

// Ángulos absolutos para que una actualización perdida no deje las ruedas desfasadas.
uint16 ACarretillaJE::RodajeRed() const
{
	const uint8 Eje=FRotator::CompressAxisToByte(GiroRuedas);
	const int32 Pendiente=FMath::Clamp(FMath::RoundToInt(PlataformaMovil->GetRelativeRotation().Pitch*2.),-90,90);
	return uint16(Eje) | (uint16(Pendiente+90)<<8);
}

void ACarretillaJE::MostrarRodaje(uint16 Estado)
{
	if(Estado==RodajeRed()) return;
	GiroRuedas=FRotator::DecompressAxisFromByte(uint8(Estado));
	PlataformaMovil->SetRelativeRotation(FRotator(((Estado>>8)-90)*.5f,0,0));
	for(auto R:Ruedas) if(R.IsValid()) R->SetRelativeRotation(FRotator(GiroRuedas,0,0));
}

bool ACarretillaJE::Agarrar(APawn* P)
{
	auto* C=Cast<ACharacter>(P);
	auto* K=C ? C->FindComponentByClass<UKitFilo>() : nullptr;
	if(!K || !K->PuedeEmpujar() || !EnMango(P) || !C->GetCharacterMovement()->IsMovingOnGround()) return false;
	const FRotator Giro(0,(GetActorLocation()-C->GetActorLocation()).Rotation().Yaw,0);
	const auto Antes=C->GetActorRotation();
	C->SetActorRotation(Giro);
	if(!Situar(P,0)) { C->SetActorRotation(Antes); return false; }
	if(auto* PC=C->GetController()) PC->SetControlRotation(FRotator(PC->GetControlRotation().Pitch,Giro.Yaw,0));
	C->GetCharacterMovement()->StopMovementImmediately();
	Conductor=P;
	const auto* Mina=Cast<APlanetaMinas>(GetOwner());
	FVector Guia;
	const FVector Pie=P->GetActorLocation()-FVector(0,0,P->GetSimpleCollisionHalfHeight());
	bGuiado=Mina && Mina->SeguirVia(Pie,Giro.Vector(),140,Guia) && FVector::Dist2D(Guia,GetActorLocation())<52;
	K->VagonGuiado=this;
	K->bEmpujaCarga=true;
	AudioJE::Local(P,TEXT("Objetos_Tomar"));
	return true;
}

FString ACarretillaJE::AyudaMarcha() const
{
	if(Cast<APlanetaSaldo>(GetOwner())) return TEXT("Carro de compras   ·   [E] Soltar");
	if(!bGuiado) return TEXT("Libre   ·   Alinea el vagón con la vía para volver   ·   [E] Soltar");
	if(Freno>0 && bFinDelante) return TEXT("Fin de vía   ·   [S] Retroceder   ·   [E] Soltar");
	if(Freno>0) return TEXT("Paso cerrado   ·   [S] Retroceder   ·   [E] Soltar");
	if(Freno<0) return TEXT("Fin de vía   ·   [W] Avanzar   ·   [E] Soltar");
	return TEXT("[W/S] Avanzar / retroceder   ·   Mantén A/D sin W/S para salir   ·   [E] Soltar");
}

bool ACarretillaJE::Frenar(int32 Sentido,bool FinDelante)
{
	bFinDelante=FinDelante;
	if(auto* C=Cast<ACharacter>(Conductor.Get())) C->GetCharacterMovement()->StopMovementImmediately();
	if(Freno!=Sentido) AudioJE::Mundo(this,TEXT("Via_Freno"),GetActorLocation(),.44f);
	Freno=Sentido;
	return true;
}

bool ACarretillaJE::Guiar(APawn* P,float Lateral,float Avance)
{
	if(P!=Conductor.Get()) return false;
	const double Ahora=GetWorld()->GetTimeSeconds();
	if(FMath::Abs(Lateral)>.65f && FMath::Abs(Avance)<.15f)
	{
		if(!bGuiado) return false;
		const int32 Lado=Lateral>0?1:-1;
		if(LadoSalida!=Lado || Ahora-UltimoLateral>.12) InicioSalida=Ahora;
		UltimoLateral=Ahora;
		LadoSalida=Lado;
		if(Ahora-InicioSalida<.5) return true;
		bGuiado=false;
		LibreHasta=Ahora+.65;
		Freno=LadoSalida=0;
		return false;
	}
	LadoSalida=0;
	if(!bGuiado && FMath::Abs(Lateral)>.5f) return false;
	if(FMath::IsNearlyZero(Avance)) return bGuiado;
	auto* Mina=Cast<APlanetaMinas>(GetOwner());
	const FVector Pie=P->GetActorLocation()-FVector(0,0,P->GetSimpleCollisionHalfHeight());
	FVector Punto,Frente;
	if(!bGuiado)
	{
		if(!Mina || Avance<=0 || GetWorld()->GetTimeSeconds()<LibreHasta ||
			!Mina->SeguirVia(Pie,GetActorForwardVector(),140,Frente) ||
			FVector::Dist2D(Frente,GetActorLocation())>21) return false;
		bGuiado=true;
		AudioJE::Mundo(this,TEXT("Via_Freno"),GetActorLocation(),.25f);
	}
	if(!Mina || !Mina->SeguirVia(Pie,GetActorForwardVector(),Avance>0?55:-55,Punto)) return false;
	if(Avance>0)
	{
		// Anticipar el tope o una tolva estacionada antes del barrido físico.
		bool FinDelante=false;
		if(Mina->SeguirVia(Pie,GetActorForwardVector(),185,Frente,&FinDelante) && FVector::Dist2D(Frente,Pie)<166)
			return Frenar(1,FinDelante);
		FCollisionQueryParams Filtro(SCENE_QUERY_STAT(FrenoVagon),false,this);
		Filtro.AddIgnoredActor(P);
		if(Pasajero.IsValid()) Filtro.AddIgnoredActor(Pasajero.Get());
		const FVector Origen=GetActorLocation()+FVector(0,0,23);
		// Proyectar el barrido en la pendiente, también al entrar desde una meseta.
		FVector Morro;
		if(!Mina->SeguirVia(Pie,GetActorForwardVector(),263,Morro)) return Frenar(1);
		const FRotator Orientacion=(Morro-GetActorLocation()+FVector(0,0,54)).Rotation();
		FHitResult Impacto;
		if(GetWorld()->SweepSingleByChannel(Impacto,Origen,Origen+Orientacion.Vector()*48,
			Orientacion.Quaternion(),ECC_Visibility,FCollisionShape::MakeBox(FVector(75,57,18)),Filtro))
		{
			if(!Freno) UE_LOG(LogTemp,Verbose,TEXT("VAGON_FRENO %s %s"),*GetNameSafe(Impacto.GetComponent()),*Impacto.ImpactNormal.ToString());
			return Frenar(1);
		}
	}
	if(FVector::Dist2D(Punto,Pie)<=4) return Frenar(Avance>0?1:-1);
	Freno=0;
	P->AddMovementInput((Punto-Pie).GetSafeNormal2D(),FMath::Abs(Avance));
	return true;
}


// El borde frontal deja libre el manillar y las dos hileras de carga.
FVector ACarretillaJE::Asiento(const FVector& Centro,const FRotator& Giro) const
{
	return Centro+Giro.RotateVector(FVector(68,0,85));
}

bool ACarretillaJE::Montar(ACharacter* C,bool Replica)
{
	if(!C || Pasajero.IsValid() || C==Conductor.Get() || (!Replica && !Encima(C))) return false;
	auto* K=C->FindComponentByClass<UKitFilo>();
	auto* Mov=C->GetCharacterMovement();
	auto* Anim=C->GetMesh()->GetAnimInstance();
	if(!K || K->bPasajero || !Anim || (!Replica && (!K->PuedeEmpujar() || K->ManosOcupadas() || !Mov->IsMovingOnGround()))) return false;
	const FVector Pos=Asiento(GetActorLocation(),GetActorRotation());
	FCollisionQueryParams Q(NAME_None,false,this);
	Q.AddIgnoredActor(C);
	if(!Replica && GetWorld()->SweepTestByChannel(C->GetActorLocation(),Pos,FQuat::Identity,ECC_Pawn,C->GetCapsuleComponent()->GetCollisionShape(-2),Q)) return false;
	auto* Sec=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Personajes/Siro/Gesto_Pasajero.Gesto_Pasajero"));
	if(!Sec) return false;
	auto* Gesto=Anim->PlaySlotAnimationAsDynamicMontage(Sec,TEXT("DefaultSlot"),.22f,.16f,1.f,9999);
	if(!Gesto) return false;
	Mov->StopMovementImmediately();
	Mov->DisableMovement();
	C->SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
	C->AttachToActor(this,FAttachmentTransformRules::KeepWorldTransform);
	C->SetActorLocationAndRotation(Pos,GetActorRotation(),false,nullptr,ETeleportType::TeleportPhysics);
	K->bPasajero=true;
	Pasajero=C;
	Viaje=Gesto;
	AudioJE::Mundo(this,TEXT("Objetos_Colocar"),Pos,.3f);
	return true;
}

bool ACarretillaJE::TocarBocina(APawn* P)
{
	const float Ahora=GetWorld()->GetTimeSeconds();
	if(!Lleva(P) || Ahora<OtraBocina) return false;
	OtraBocina=Ahora+1.8f;
	AudioJE::Mundo(this,TEXT("Via_Bocina"),P->GetActorLocation(),.23f);
	return true;
}

bool ACarretillaJE::Bajar(bool Forzar)
{
	ACharacter* C=Pasajero.Get();
	if(!C) return false;
	FCollisionQueryParams Q(NAME_None,false,this);
	Q.AddIgnoredActor(C);
	// El apoyo y el trayecto deben bloquear la capsula real, no solo la camara.
	const auto* Capsula=C->GetCapsuleComponent();
	const ECollisionChannel Canal=Capsula->GetCollisionObjectType();
	const FCollisionResponseParams Respuestas(Capsula->GetCollisionResponseToChannels());
	FVector Destino=C->GetActorLocation();
	bool Libre=false;
	for(const FVector& D : {FVector(22,145,0),FVector(22,-145,0),FVector(172,0,0),FVector(-90,150,0),FVector(-90,-150,0)})
	{
		FHitResult Piso;
		const FVector Punto=GetActorLocation()+GetActorQuat().RotateVector(D);
		if(!GetWorld()->LineTraceSingleByChannel(Piso,Punto+FVector(0,0,54),Punto-FVector(0,0,110),Canal,Q,Respuestas)
			|| !C->GetCharacterMovement()->IsWalkable(Piso)) continue;
		const FVector Meta=Piso.ImpactPoint+FVector(0,0,C->GetSimpleCollisionHalfHeight()+4);
		if(GetWorld()->SweepTestByChannel(C->GetActorLocation(),Meta,FQuat::Identity,Canal,Capsula->GetCollisionShape(),Q,Respuestas)) continue;
		Destino=Meta;
		Libre=true;
		break;
	}
	if(!Libre && !Forzar)
	{
		AudioJE::Mundo(this,TEXT("Via_Freno"),GetActorLocation(),.28f);
		return false;
	}
	C->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	if(auto* K=C->FindComponentByClass<UKitFilo>()) K->bPasajero=false;
	if(auto* Anim=C->GetMesh()->GetAnimInstance(); Anim && Viaje.IsValid()) Anim->Montage_Stop(.16f,Viaje.Get());
	C->SetActorLocation(Destino,false,nullptr,ETeleportType::TeleportPhysics);
	auto* Mov=C->GetCharacterMovement();
	Mov->StopMovementImmediately();
	if(Mov->MovementMode==MOVE_None) Mov->SetMovementMode(MOVE_Falling);
	Pasajero.Reset();
	Viaje.Reset();
	return true;
}

bool ACarretillaJE::Lleva(const APawn* P) const { return P && Pasajero.Get()==P; }

void ACarretillaJE::Soltar()
{
	if(Conductor.IsValid())
		if(auto* K=Conductor->FindComponentByClass<UKitFilo>()){ K->bEmpujaCarga=false; K->VagonGuiado.Reset(); }
	bGuiado=false;
	Freno=LadoSalida=0; Rodado=0; LibreHasta=0;
	Conductor.Reset();
}

void ACarretillaJE::Actualizar(APawn* P,float Dt)
{
	if(auto* C=Pasajero.Get())
	{
		auto* K=C->FindComponentByClass<UKitFilo>();
		if(!K || K->EstaMuerto() || C->GetAttachParentActor()!=this) Bajar(true);
	}
	if(Chasis.IsValid()) Chasis->SetRelativeRotation(FRotator(0,0,3.f*FMath::Sin(Intento*17.f)));
	Descanso=FMath::Max(0.f,Descanso-Dt);
	Carga.RemoveAll([](const auto& M){return !M.IsValid();});
	if(Empujando())
	{
		const auto* K=P->FindComponentByClass<UKitFilo>();
		if(P!=Conductor.Get() || !K || K->EstaMuerto() || !Situar(P,Dt)) Soltar();
	}
	if(Ladron.IsValid() && (!Ladron->EstaVivo() || Ladron->EstaAturdido())) Interrumpir(Ladron.Get());
	if(!Ladron.IsValid() && Robada.IsValid()) Interrumpir(nullptr);
}

bool ACarretillaJE::Guardar(AMuestraVendible* M)
{
	if(!IsValid(M) || Cantidad()>=Capacidad || Carga.ContainsByPredicate([M](const auto& Item){ return Item.Get()==M; })) return false;
	const int32 I=Carga.Num();
	M->Encerrar(PlataformaMovil,PlataformaMovil->GetComponentTransform().TransformPosition(FVector(48*(I/2-1),I%2 ? 24:-24,28)));
	M->SetActorRelativeRotation(FRotator::ZeroRotator);
	Carga.Add(M);
	AudioJE::Mundo(this,TEXT("Objetos_Colocar"),GetActorLocation());
	return true;
}

AMuestraVendible* ACarretillaJE::Sacar()
{
	return Carga.IsEmpty() ? nullptr : Carga.Pop().Get();
}

int32 ACarretillaJE::Descargar(ANaveBase* Nave)
{
	Carga.RemoveAll([](const auto& Item){ return !Item.IsValid(); });
	const int32 Antes=Cantidad();
	while(Nave && !Carga.IsEmpty() && Nave->Guardar(Carga.Last().Get())) Carga.Pop();
	return Antes-Cantidad();
}

FString ACarretillaJE::EstadoCarga() const
{
	FString Estado=JE_FORMATO("Vagón   %d/%d", "Cart   %d/%d",Cantidad(),Capacidad);
	if(Robada.IsValid()) Estado+=JE_FORMATO("   ·   ¡Recupera %s!  %.1f s", "   ·   Get the %s back!  %.1f s",*IdiomaJE::Tr(Robada->Nombre),8.f-TiempoHuida);
	else if(Intento>0) Estado+=JE_FORMATO("   ·   ¡Robo!  %.1f s", "   ·   Theft!  %.1f s",2.5f-Intento);
	else if(Ladron.IsValid()) Estado+=IdiomaJE::Tr(TEXT("   ·   ¡Defiende la carga!"));
	return Estado;
}

void ACarretillaJE::Interrumpir(AEnemigoJE* M)
{
	if(Ladron.Get()!=M) return;
	if(Robada.IsValid())
	{
		auto* Objeto=Robada.Get();
		if(!Guardar(Objeto)) Objeto->DejarEnSuelo(GetActorLocation()+FVector(0,0,80));
		Robada.Reset();
	}
	Ladron.Reset();
	Intento=TiempoHuida=0;
	Descanso=4.f;
}

bool ACarretillaJE::Saquear(AEnemigoJE* M,float Dt,TFunctionRef<void(const FVector&)> Mover,float Rapidez)
{
	if(Descanso>0 || (Ladron.IsValid() && Ladron.Get()!=M)) return false;
	const FVector Delta=GetActorLocation()-M->GetActorLocation();
	const float Dist=Delta.Size2D();
	if(Robada.IsValid())
	{
		TiempoHuida+=Dt;
		M->SetActorRotation(Huida.Rotation());
		Mover(Huida*Rapidez*Dt*.75f);
		if(TiempoHuida>=8.f)
		{
			Robada->Destroy();
			Robada.Reset();
			Interrumpir(M);
			Descanso=12;
		}
		return true;
	}
	if(Carga.IsEmpty() || EnRampa() || Dist>1050 || FMath::Abs(Delta.Z)>215)
	{
		if(Ladron.Get()==M) Interrumpir(M);
		return false;
	}
	FCollisionQueryParams Q(NAME_None,false,this);
	Q.AddIgnoredActor(M);
	if(Conductor.IsValid()) Q.AddIgnoredActor(Conductor.Get());
	if(GetWorld()->LineTraceTestByChannel(M->GetActorLocation()+FVector(0,0,65),GetActorLocation()+FVector(0,0,20),ECC_Visibility,Q))
	{
		if(Ladron.Get()==M) Interrumpir(M);
		return false;
	}
	const FVector Frente=Delta.GetSafeNormal2D();
	if(!Ladron.IsValid())
	{
		Ladron=M;
		M->EmitirVoz(TEXT("Aviso"));
	}
	M->SetActorRotation(Frente.Rotation());
	if(Dist>158)
	{
		Intento=0;
		Mover(Frente*Rapidez*Dt);
	}
	else
	{
		if(Intento==0) AudioJE::Mundo(this,TEXT("Mercado_Fondos"),GetActorLocation());
		Intento+=Dt;
		if(Intento>=2.5f)
		{
			Robada=Sacar();
			Robada->Encerrar(M->GetRootComponent(),M->GetActorLocation()+FVector(0,0,M->AlturaIndicador()*.8));
			Huida=-Frente;
			Intento=0;
			AudioJE::Mundo(this,TEXT("Objetos_Tomar"),GetActorLocation());
		}
	}
	return true;
}
