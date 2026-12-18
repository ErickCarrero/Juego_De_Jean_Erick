#include "CarretillaJE.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "AudioJE.h"
#include "Forja.h"
#include "KitFilo.h"
#include "MuestraVendible.h"
#include "NaveBase.h"
#include "PlanetaMinas.h"
#include "Sistema/EnemigoJE.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

ACarretillaJE::ACarretillaJE()
{
	auto* Caja=CreateDefaultSubobject<UBoxComponent>(TEXT("Bastidor"));
	SetRootComponent(Caja);
	Caja->InitBoxExtent(FVector(76,59,33));
	Caja->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Caja->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
	Caja->CanCharacterStepUpOn=ECB_No;
	Caja->SetGenerateOverlapEvents(false);
}

void ACarretillaJE::BeginPlay()
{
	Super::BeginPlay();
	Chasis=Forja::Movil(this,TEXT("F9Carretilla"),FVector(0,0,-42));
	if(Chasis.IsValid())
		if(auto* Tolva=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Minas/SM_M_VagonExpedicion.SM_M_VagonExpedicion")))
			Chasis->SetStaticMesh(Tolva);
	for(int X : {-50,50}) for(int Y : {-57,57})
		Ruedas.Add(Forja::Movil(this,TEXT("F9RuedaCarga"),FVector(X,Y,-21)));
}

void ACarretillaJE::Aparcar(FVector Lugar,FRotator Giro)
{
	Soltar();
	Interrumpir(Ladron.Get());
	SetActorLocationAndRotation(Lugar+FVector(0,0,45),Giro,false,nullptr,ETeleportType::TeleportPhysics);
}

bool ACarretillaJE::Cerca(const APawn* P) const
{
	if(!P || FVector::Dist(P->GetActorLocation(),GetActorLocation())>209) return false;
	FCollisionQueryParams Q(NAME_None,false,this);
	Q.AddIgnoredActor(P);
	return !GetWorld()->LineTraceTestByChannel(P->GetActorLocation(),GetActorLocation(),ECC_Visibility,Q);
}

bool ACarretillaJE::EnRampa() const
{
	const auto* Mina=Cast<APlanetaMinas>(GetOwner());
	return Mina && FVector::Dist(GetActorLocation(),Mina->PosicionRampa())<470;
}

bool ACarretillaJE::Situar(APawn* P,float Dt)
{
	const FVector Antes=GetActorLocation();
	const FRotator Giro(0,P->GetActorRotation().Yaw,0);
	const FVector Centro=P->GetActorLocation()+Giro.Vector()*140;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RutaCarretilla),false,this);
	Q.AddIgnoredActor(P);
	FHitResult Suelo;
	if(!GetWorld()->LineTraceSingleByChannel(Suelo,Centro+FVector(0,0,25),Centro-FVector(0,0,195),ECC_Visibility,Q)
		|| Suelo.ImpactNormal.Z<.68 || FMath::Abs(Suelo.ImpactPoint.Z-P->GetActorLocation().Z+P->GetSimpleCollisionHalfHeight())>58) return false;
	const FVector Destino=Suelo.ImpactPoint+FVector(0,0,43);
	if(Dt>0 && FVector::Dist(Antes,Destino)>115) return false;
	// Comprobar también el volumen al girar para no atravesar columnas ni paredes.
	if(GetWorld()->SweepTestByChannel(Antes+FVector(0,0,13),Destino+FVector(0,0,13),
		Giro.Quaternion(),ECC_Visibility,FCollisionShape::MakeBox(FVector(74,57,25)),Q)) return false;
	SetActorLocationAndRotation(Destino,Giro);
	GiroRuedas=FMath::Fmod(GiroRuedas-FMath::RadiansToDegrees(((Destino-Antes)|Giro.Vector())/21.),360.);
	for(auto R : Ruedas) if(R.IsValid()) R->SetRelativeRotation(FRotator(GiroRuedas,0,0));
	return true;
}

bool ACarretillaJE::Agarrar(APawn* P)
{
	auto* C=Cast<ACharacter>(P);
	auto* K=C ? C->FindComponentByClass<UKitFilo>() : nullptr;
	if(!K || !K->PuedeEmpujar() || !Cerca(P) || !C->GetCharacterMovement()->IsMovingOnGround()) return false;
	const FRotator Giro(0,(GetActorLocation()-C->GetActorLocation()).Rotation().Yaw,0);
	const auto Antes=C->GetActorRotation();
	C->SetActorRotation(Giro);
	if(!Situar(P,0)) { C->SetActorRotation(Antes); return false; }
	if(auto* PC=C->GetController()) PC->SetControlRotation(FRotator(PC->GetControlRotation().Pitch,Giro.Yaw,0));
	C->GetCharacterMovement()->StopMovementImmediately();
	Conductor=P;
	K->bEmpujaCarga=true;
	AudioJE::Local(P,TEXT("Objetos_Tomar"));
	return true;
}

void ACarretillaJE::Soltar()
{
	if(Conductor.IsValid())
		if(auto* K=Conductor->FindComponentByClass<UKitFilo>()) K->bEmpujaCarga=false;
	Conductor.Reset();
}

void ACarretillaJE::Actualizar(APawn* P,float Dt)
{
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
	if(!M || Cantidad()>=Capacidad) return false;
	const int32 I=Carga.Num();
	M->Encerrar(GetRootComponent(),GetActorTransform().TransformPosition(FVector(48*(I/2-1),I%2 ? 24:-24,28)));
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
	const int32 Antes=Cantidad();
	while(Nave && !Carga.IsEmpty() && Nave->Guardar(Carga.Last().Get())) Carga.Pop();
	return Antes-Cantidad();
}

FString ACarretillaJE::EstadoCarga() const
{
	FString Estado=FString::Printf(TEXT("Vagón   %d/%d"),Cantidad(),Capacidad);
	if(Robada.IsValid()) Estado+=FString::Printf(TEXT("   ·   ¡Recupera %s!  %.1f s"),*Robada->Nombre,8.f-TiempoHuida);
	else if(Intento>0) Estado+=FString::Printf(TEXT("   ·   ¡Robo!  %.1f s"),2.5f-Intento);
	else if(Ladron.IsValid()) Estado+=TEXT("   ·   ¡Defiende la carga!");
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
