#include "MuestraVendible.h"
#include "SaldoBotin.h"
#include "ClienteSaldo.h"
#include "Sistema/BotinVeta.h"
#include "PlanetaMinas.h"
#include "RedVeta.h"
#include "CurvaBotin.h"
#include "KitFilo.h"
#include "GameFramework/Pawn.h"
#include "Components/SphereComponent.h"
#include "MonstruoPrueba.h"
#include "NaveTiendaBlockout.h"
#include "EngineUtils.h"
#include "AudioJE.h"
#include "Distrito.h"

#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AMuestraVendible::AMuestraVendible()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	RootComponent = Malla;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Esfera(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (Esfera.Succeeded())
	{
		Malla->SetStaticMesh(Esfera.Object);
	}
	Malla->SetWorldScale3D(FVector(0.35f));
	Malla->SetCollisionProfileName(TEXT("PhysicsActor"));
	Malla->SetSimulatePhysics(true);
	Malla->CanCharacterStepUpOn = ECB_No;
	Malla->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
}

void AMuestraVendible::NotifyActorBeginOverlap(AActor* Otro)
{
	Super::NotifyActorBeginOverlap(Otro);
	auto* P=Cast<APawn>(Otro);
	if(!P || !P->IsPlayerControlled() || Pesada() || bCargada || bEnJaula || !Malla->IsSimulatingPhysics()) return;
	const FVector V=P->GetVelocity();
	const FVector N=(GetActorLocation()-P->GetActorLocation()).GetSafeNormal2D();
	if(V.Size2D()<20 || FVector::DotProduct(V,N)<0) return;
	const FVector Dir=(N+.4*V.GetSafeNormal2D()).GetSafeNormal2D();
	const double Vel=FMath::Clamp(V.Size2D()*.24,58.,135.);
	Malla->SetPhysicsLinearVelocity(Dir*Vel+FVector(0,0,12));
	Malla->SetPhysicsAngularVelocityInRadians(FVector::CrossProduct(FVector::UpVector,Dir)*(Vel/16.));
	UE_LOG(LogTemp,Verbose,TEXT("Muestra rueda %s"),*Nombre);
}

void AMuestraVendible::BeginPlay()
{
	Super::BeginPlay();
	Malla->SetMassOverrideInKg(NAME_None,8.f,true);
	Malla->SetUseCCD(true);
	Malla->SetLinearDamping(0.8f);
	Malla->SetAngularDamping(3.8f);
}

static float CanalRecogida(float Tiempo,bool Pesada,int32 Canal)
{
	const float F=FMath::Clamp(Tiempo/(Pesada ? .51f : .37f),0.f,1.f)*19;
	const int32 I=FMath::Min(18,FMath::FloorToInt(F));
	return FMath::Lerp(CurvaBotin[I][Canal],CurvaBotin[I+1][Canal],F-I);
}

float AMuestraVendible::AjusteManos() const
{
	return CanalRecogida(TiempoRecogida,Pesada(),2);
}

void AMuestraVendible::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!bCargada || !GetAttachParentActor()) { SetActorTickEnabled(false); return; }
	TiempoRecogida += Dt;
	const bool Doble=Pesada();
	const float T=CanalRecogida(TiempoRecogida,Doble,0);
	const FVector Destino=Doble ? FVector(49,0,20) : FVector(39,-31,16);
	SetActorRelativeLocation(FMath::Lerp(OrigenRecogida,Destino,T)+FVector(0,0,CanalRecogida(TiempoRecogida,Doble,1)));
	if(TiempoRecogida>=(Doble ? .51f:.37f)) SetActorTickEnabled(false);
}

AMuestraVendible* AMuestraVendible::Soltar(AActor* Animal,FName Especie)
{
	auto* Mina=Animal ? Cast<APlanetaMinas>(Animal->GetOwner()) : nullptr;
	if(!Mina || !Animal->HasAuthority()) return nullptr;
	const auto* D=BotinVeta::Elegir(Especie,FMath::RandRange(0,99));
	if(!D) return nullptr;
	const FVector P=Animal->GetActorLocation();
	FHitResult H;
	auto* W=Animal->GetWorld();
	if(!W->LineTraceSingleByChannel(H,P+FVector(0,0,45),P-FVector(0,0,1200),ECC_WorldStatic,
		FCollisionQueryParams(NAME_None,false,Animal)) || H.ImpactNormal.Z<.55f) return nullptr;
	auto* M=W->SpawnActor<AMuestraVendible>(H.ImpactPoint+FVector(0,0,43),FRotator::ZeroRotator);
	if(!M) return nullptr;
	M->Configurar(D->Nombre,D->Precio,LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")),
		LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Nave/Materiales/MI_Nave_%s.MI_Nave_%s"),D->Material,D->Material)),
		FVector(.32,.32,.38),D->Viva);
	if(W->GetNetMode()!=NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("RedVeta")))
	{
		if(auto* B=W->SpawnActor<ACargaPatrulla>()) B->Vincular(M);
		else { M->Destroy(); return nullptr; }
	}
	Mina->RecursosVeta.Add(M);
	return M;
}

bool AMuestraVendible::Capturable(const AEnemigoJE* E)
{
	if(const auto* C=Cast<AClienteSaldo>(E)) return C->NombreJaula()!=nullptr && !C->bDeJefe;
	return Cast<AMonstruoPrueba>(E)!=nullptr;
}

AMuestraVendible* AMuestraVendible::CrearVeta(AEnemigoJE* Animal, FVector Pos, bool bCaptura)
{
	if(!bCaptura) return Soltar(Animal,Animal->ClaveAjustes());
	if(const auto* Cliente=Cast<AClienteSaldo>(Animal))
	{
		FActorSpawnParameters Suyo;
		Suyo.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		auto* J=Animal->GetWorld()->SpawnActor<AMuestraVendible>(Pos,FRotator::ZeroRotator,Suyo);
		if(J) J->Configurar(Cliente->NombreJaula(),Cliente->PrecioJaula(),LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")),
			LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Nave/Materiales/MI_Nave_FrascoVerde.MI_Nave_FrascoVerde")),FVector(.46,.46,.62),true);
		return J;
	}
	const bool Aire=Animal->IsA<APolillaVeta>(), Metal=Animal->IsA<AFundidorVeta>();
	const FString Tipo=Aire ? TEXT("Polilla") : Metal ? TEXT("Fundidor") : TEXT("Acechador");
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto* M=Animal->GetWorld()->SpawnActor<AMuestraVendible>(Pos,FRotator::ZeroRotator,Params);
	if(M) M->Configurar(FString(TEXT("Jaula · "))+Tipo,(Aire ? 70 : Metal ? 45 : 95)*3,
		LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")),
		LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Nave/Materiales/MI_Nave_FrascoVerde.MI_Nave_FrascoVerde")),
		FVector(.42,.36,.48),true);
	return M;
}

void AMuestraVendible::Configurar(const FString& InNombre, int32 InValor, UStaticMesh* Forma, UMaterialInterface* Material, const FVector& Escala, bool bInVivo)
{
	Nombre = InNombre;
	Valor = InValor;
	ValorBase = InValor;
	bVivo = bInVivo;
	EscalaBase = Escala;
	if (Forma)
	{
		Malla->SetStaticMesh(Forma);
	}
	if (Material)
	{
		Malla->SetMaterial(0, Material);
	}
	Malla->SetWorldScale3D(Escala);
	TArray<USceneComponent*> Previos;
	Malla->GetChildrenComponents(false,Previos);
	for(auto* Hijo:Previos) if(Hijo && Hijo->ComponentHasTag(TEXT("SensorRodar"))) Hijo->DestroyComponent();
	Malla->SetCollisionResponseToChannel(ECC_Pawn,Pesada()?ECR_Block:ECR_Ignore);
	// Separar el sensor del cuerpo físico. CharacterMovement repele cuerpos solapados
	// y de otro modo lanza la muestra varios metros por delante del jugador.
	Malla->SetGenerateOverlapEvents(false);
	if(!Pesada())
	{
		auto* Sensor=NewObject<USphereComponent>(this);
		Sensor->ComponentTags.Add(TEXT("SensorRodar"));
		Sensor->SetupAttachment(Malla);
		Sensor->InitSphereRadius(52.f);
		Sensor->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Sensor->SetCollisionObjectType(ECC_WorldDynamic);
		Sensor->SetCollisionResponseToAllChannels(ECR_Ignore);
		Sensor->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap);
		Sensor->SetCanEverAffectNavigation(false);
		Sensor->RegisterComponent();
	}
	Malla->SetMassOverrideInKg(NAME_None,Pesada()?8.f:1.25f,true);
	Malla->SetAngularDamping(Pesada()?3.8f:2.8f);
	Malla->SetLinearDamping(Pesada()?.8f:2.15f);
	// Detalles únicamente visuales. La forma primaria conserva la física y el tamaño de recogida.
	TArray<USceneComponent*> Anteriores;
	Malla->GetChildrenComponents(false,Anteriores);
	for (USceneComponent* Hijo : Anteriores)
		if (Hijo && Hijo->ComponentHasTag(TEXT("DetalleMuestra"))) Hijo->DestroyComponent();
	const auto* Premio=BotinNahra::Buscar(Nombre);
	const TCHAR* NombreModelo=Premio ? Premio->Modelo : Nombre.StartsWith(TEXT("Hongo")) ? TEXT("Hongo") :
		Nombre.StartsWith(TEXT("Huevo")) ? TEXT("Huevo") :
		Nombre.StartsWith(TEXT("Cristal")) ? TEXT("Cristal") :
		Nombre.StartsWith(TEXT("Chatarra")) ? TEXT("Carga") : nullptr;
	Malla->SetHiddenInGame(false);
	auto DeSaldo=[this](const FString& Id,const FVector& Medio,double K)
	{
		auto* Modelo=LoadObject<UStaticMesh>(nullptr,*SaldoJE::RutaMalla(Id),nullptr,LOAD_NoWarn|LOAD_Quiet);
		if(!Modelo) return false;
		auto* Vista=NewObject<UStaticMeshComponent>(this);
		Vista->ComponentTags.Add(TEXT("DetalleMuestra"));
		Vista->SetupAttachment(Malla);
		Vista->SetStaticMesh(Modelo);
		Vista->SetCanEverAffectNavigation(false);
		Vista->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		// Se deshace la escala de la caja: la malla ya viene en centimetros.
		Vista->SetRelativeScale3D(FVector(K)/EscalaBase);
		Vista->SetRelativeLocation((Medio-Modelo->GetBoundingBox().GetCenter()*K)/EscalaBase);
		Vista->RegisterComponent();
		return true;
	};
	if(const auto* B=SaldoJE::Buscar(Nombre); B && DeSaldo(B->Malla,FVector::ZeroVector,1.))
	{
		if(!Pesada()) Malla->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));
		Malla->SetHiddenInGame(true,false);
		return;
	}
	if(NombreModelo)
	{
		if(auto* Modelo=Premio ? LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/BotinNahra/SM_%s.SM_%s"),NombreModelo,NombreModelo)) : Distrito::Buscar(NombreModelo))
		{
			auto* Vista=NewObject<UStaticMeshComponent>(this);
			Vista->ComponentTags.Add(TEXT("DetalleMuestra"));
			Vista->SetupAttachment(Malla);
			// El aspecto lo da Vista. Un núcleo redondo evita las aristas de la caja al rodar.
			if(!Pesada()) Malla->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));
			Vista->SetStaticMesh(Modelo);
			Vista->SetCanEverAffectNavigation(false);
			Vista->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			const FBox Caja=Modelo->GetBoundingBox();
			const FVector Ajuste=FVector(100)/Caja.GetSize();
			Vista->SetRelativeScale3D(Ajuste);
			Vista->SetRelativeLocation(-Caja.GetCenter()*Ajuste);
			Vista->RegisterComponent();
			Malla->SetHiddenInGame(true,false);
			return;
		}
	}
	auto Detalle=[this](const TCHAR* FormaDetalle,const TCHAR* Acabado,FVector Local,FVector Tam,FRotator Giro=FRotator::ZeroRotator)
	{
		auto* Parte=NewObject<UStaticMeshComponent>(this);
		Parte->ComponentTags.Add(TEXT("DetalleMuestra"));
		Parte->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Parte->SetGenerateOverlapEvents(false);
		Parte->SetCanEverAffectNavigation(false);
		Parte->SetCastShadow(false);
		Parte->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),FormaDetalle,FormaDetalle)));
		Parte->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Nave/Materiales/MI_Nave_%s.MI_Nave_%s"),Acabado,Acabado)));
		Parte->SetupAttachment(Malla);
		Parte->SetRelativeTransform(FTransform(Giro,Local,Tam/100.f));
		Parte->RegisterComponent();
	};
	if (Nombre.StartsWith(TEXT("Jaula")))
	{
		const bool Aire=Nombre.Contains(TEXT("Polilla")), Metal=Nombre.Contains(TEXT("Fundidor"));
		const TCHAR* Banda=Aire ? TEXT("FrascoMorado") : Metal ? TEXT("FrascoAmbar") : TEXT("FrascoVerde");
		auto Pieza=[this](const TCHAR* Id,FVector Centro,double Largo)
		{
			auto* Modelo=Distrito::Buscar(Id);
			if(!Modelo) return false;
			const FBox Caja=Modelo->GetBoundingBox();
			const double K=Largo/FMath::Max(1.,Caja.GetSize().GetMax());
			auto* Vista=NewObject<UStaticMeshComponent>(this);
			Vista->ComponentTags.Add(TEXT("DetalleMuestra"));
			Vista->SetupAttachment(Malla);
			Vista->SetStaticMesh(Modelo);
			Vista->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Vista->SetCanEverAffectNavigation(false);
			Vista->SetCastShadow(false);
			Vista->SetRelativeScale3D(FVector(K));
			if(FCString::Strcmp(Id,TEXT("F9SiroFundidor"))==0) Centro.Z=-41.+Caja.GetExtent().Z*K;
			Vista->SetRelativeLocation(Centro-Caja.GetCenter()*K);
			Vista->RegisterComponent();
			return true;
		};
		// La misma criatura que se capturó, viva y a escala de la jaula.
		auto Bestia=[this](const TCHAR* Tipo)
		{
			auto* Modelo=Distrito::Bestia<USkeletalMesh>(FString(TEXT("SKM_"))+Tipo);
			auto* Clip=Distrito::Bestia<UAnimSequence>(FString::Printf(TEXT("AN_%s_Reposo"),Tipo));
			if(!Modelo || !Clip) return false;
			const FBoxSphereBounds Caja=Modelo->GetImportedBounds();
			// La malla mira hacia +Y: al girarla, su largo queda en X y su ancho en Y.
			const FVector Medida(Caja.BoxExtent.Y*2.,Caja.BoxExtent.X*2.,Caja.BoxExtent.Z*2.);
			const FVector Hueco=EscalaBase*FVector(88,88,80);
			const double K=(Hueco/Medida.ComponentMax(FVector(1))).GetMin()*(Tipo[0]==TEXT('A')?1.75:1.);
			auto* Vista=NewObject<USkeletalMeshComponent>(this);
			Vista->ComponentTags.Add(TEXT("DetalleMuestra"));
			Vista->SetupAttachment(Malla);
			Vista->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Vista->SetGenerateOverlapEvents(false);
			Vista->SetCanEverAffectNavigation(false);
			Vista->SetCastShadow(false);
			Vista->SetSkeletalMeshAsset(Modelo);
			Vista->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
			const FRotator Giro(0,-90,0);
			FVector Centro=Giro.RotateVector(Caja.Origin)*K;
			Centro.Z=(Caja.Origin.Z-Caja.BoxExtent.Z)*K;
			// La jaula no es un cubo: se deshace su escala para no deformar al animal.
			Vista->SetRelativeScale3D(FVector(K)/EscalaBase);
			Vista->SetRelativeLocationAndRotation(FVector(0,0,-41)-Centro/EscalaBase,Giro);
			Vista->RegisterComponent();
			Vista->PlayAnimation(Clip,true);
			return true;
		};
		// Los clientes de Saldo Final van de medio cuerpo, apretados en su jaula.
		const bool Mq=Nombre.Contains(TEXT("Maniquí"));
		bool Dentro=false;
		if(Mq || Nombre.Contains(TEXT("Comprador")) || Nombre.Contains(TEXT("Carrito")) || Nombre.Contains(TEXT("Promotora")))
		{
			const bool Rosa=Nombre.Contains(TEXT("Promotora"));
			Dentro=DeSaldo(Mq ? TEXT("MqTorso0") : Rosa ? TEXT("Torso2") : TEXT("Torso0"),FVector(0,0,-11),.36);
			DeSaldo(Mq ? TEXT("MqCabeza") : Rosa ? TEXT("CabezaR") : TEXT("Cabeza0"),FVector(1,0,12),.36);
			if(!Mq && !Rosa) DeSaldo(TEXT("Gorro0"),FVector(1,0,19),.36);
		}
		else Dentro=Bestia(Aire ? TEXT("Polilla") : Metal ? TEXT("Fundidor") : TEXT("Acechador"));
		if(Dentro) {}
		else if(Aire || Metal) Dentro=Pieza(Aire ? TEXT("F9SiroPolilla") : TEXT("F9SiroFundidor"),FVector::ZeroVector,80);
		else if(Nombre.Contains(TEXT("Acechador")))
		{
			Dentro=Pieza(TEXT("F9Quitina"),FVector(-10,0,-9),55);
			Pieza(TEXT("F9Testa"),FVector(19,0,-4),37);
			for(int Y : {-1,1})
			{
				Pieza(TEXT("F9Colmillo"),FVector(34,Y*10,-11),18);
				auto Tramo=[this](const TCHAR* Id,FVector A,FVector B)
				{
					auto* Modelo=Distrito::Buscar(Id);
					if(!Modelo) return;
					auto* Segmento=NewObject<UStaticMeshComponent>(this);
					Segmento->ComponentTags.Add(TEXT("DetalleMuestra"));
					Segmento->SetupAttachment(Malla);
					Segmento->SetStaticMesh(Modelo);
					Segmento->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					Segmento->SetCanEverAffectNavigation(false);
					Segmento->SetCastShadow(false);
					Segmento->SetRelativeLocationAndRotation(A,(B-A).Rotation());
					Segmento->SetRelativeScale3D(FVector((B-A).Size()/100.,.43,.43));
					Segmento->RegisterComponent();
				};
				for(int I : {-1,0,1})
				{
					const FVector Rodilla(-6+I*24,Y*29,-4);
					Tramo(TEXT("F9Femur"),FVector(-6+I*15,Y*9,-13),Rodilla);
					Tramo(TEXT("F9Garra"),Rodilla,FVector(-6+I*30,Y*37,-41));
				}
			}
		}
		Malla->SetHiddenInGame(Dentro,false);
		for(int Z : {-46,46})
		{
			Detalle(TEXT("Cube"),TEXT("Metal"),FVector(0,0,Z),FVector(102,102,9));
			Detalle(TEXT("Cube"),Banda,FVector(0,0,Z),FVector(104,104,3));
		}
		for(int X : {-46,46}) for(int Y : {-46,46})
			Detalle(TEXT("Cube"),TEXT("Metal"),FVector(X,Y,0),FVector(8,8,85));
		for(int I : {-1,1})
		{
			Detalle(TEXT("Cube"),TEXT("Metal"),FVector(0,48*I,-12),FVector(90,4,5));
			Detalle(TEXT("Cube"),TEXT("Papel"),FVector(49*I,0,39),FVector(6,26,16));
			Detalle(TEXT("Cube"),Banda,FVector(53*I,0,39),FVector(3,16,6));
		}
	}
	else if (Nombre.StartsWith(TEXT("Hongo")))
	{
		for(int32 I=0;I<6;++I)
		{
			const float A=PI*I/3;
			Detalle(TEXT("Sphere"),TEXT("Papel"),FVector(30*FMath::Cos(A),30*FMath::Sin(A),38),FVector(16,16,11));
		}
		Detalle(TEXT("Sphere"),TEXT("Papel"),FVector(0,0,48),FVector(23,23,10));
	}
	else if (Nombre.StartsWith(TEXT("Huevo")))
	{
		for(int32 I=0;I<5;++I)
		{
			const float A=PI*I*.4f;
			Detalle(TEXT("Sphere"),TEXT("FrascoVerde"),FVector(48*FMath::Cos(A),48*FMath::Sin(A),8),FVector(13,13,20));
		}
	}
	else if (Nombre.StartsWith(TEXT("Cristal")))
	{
		for(float Signo : {-1.f,1.f})
			Detalle(TEXT("Cone"),TEXT("FrascoMorado"),FVector(29*Signo,0,-14),FVector(40,40,63),FRotator(0,0,Signo*26));
	}
	else if (Nombre.StartsWith(TEXT("Chatarra")))
	{
		for(float Signo : {-1.f,1.f}) Detalle(TEXT("Cube"),TEXT("Oro"),FVector(Signo*27,0,0),FVector(11,103,103));
		Detalle(TEXT("Cube"),TEXT("FrascoVerde"),FVector(0,0,50),FVector(23,49,4));
	}
}

void AMuestraVendible::Recoger(AActor* Portador,bool Sonar)
{
	if (!Portador)
	{
		return;
	}
	if(Sonar) AudioJE::Local(Portador,TEXT("Objetos_Tomar"));
	SetOwner(nullptr);
	bCargada = true;
	bEnJaula = false;
	Malla->SetSimulatePhysics(false);
	Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AttachToActor(Portador, FAttachmentTransformRules::KeepWorldTransform);
	// Delante del pecho del personaje.
	OrigenRecogida = Malla->GetRelativeLocation();
	TiempoRecogida = Sonar ? 0.f : 1.f;
	if(auto* K=Portador->FindComponentByClass<UKitFilo>()) K->TomarCarga(this);
	SetActorTickEnabled(true);
	SetActorRelativeRotation(FRotator::ZeroRotator);
}

bool AMuestraVendible::Soltar(const FVector& Donde)
{
	AActor* Portador = GetAttachParentActor();
	if (!Portador || !bCargada) return false;
	const FVector Origen = Portador->GetActorLocation()+FVector(0,0,20);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(SoltarMuestra),false,this);
	Q.AddIgnoredActor(Portador);
	const FVector Extension = Malla->Bounds.BoxExtent + FVector(2);
	const FCollisionShape Caja = FCollisionShape::MakeBox(Extension);
	const float Dist = FMath::Max(90.f, 50.f+float(Extension.Size2D()));
	for (float Angulo : {0.f, 35.f, -35.f, 75.f, -75.f})
	{
		const FVector Destino = Origen + (Donde-Origen).GetSafeNormal2D().RotateAngleAxis(Angulo,FVector::UpVector)*Dist;
		if (GetWorld()->SweepTestByChannel(Origen,Destino,FQuat::Identity,ECC_PhysicsBody,Caja,Q)) continue;
		SetActorTickEnabled(false);
		bCargada = false;
		bSoltadaAMano = true;
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		AudioJE::Mundo(this,TEXT("Objetos_Soltar"),Destino);
		SetActorLocation(Destino,false,nullptr,ETeleportType::TeleportPhysics);
		Malla->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Malla->SetSimulatePhysics(true);
		Malla->SetPhysicsLinearVelocity(Portador->GetVelocity().GetClampedToMaxSize(125.f)*0.4f);
		Malla->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		return true;
	}
	return false;
}

void AMuestraVendible::DejarEnSuelo(FVector Punto)
{
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	bCargada=bEnJaula=false;
	SetActorLocation(Punto,false,nullptr,ETeleportType::TeleportPhysics);
	Malla->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Malla->SetSimulatePhysics(true);
}

void AMuestraVendible::Encerrar(USceneComponent* Donde, const FVector& Posicion)
{
	bCargada = false;
	bEnJaula = true;
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Malla->SetSimulatePhysics(false);
	Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (Donde)
	{
		AttachToComponent(Donde, FAttachmentTransformRules::KeepWorldTransform);
	}
	SetActorLocation(Posicion);
	SetActorRotation(FRotator::ZeroRotator);
}
