#include "MuestraVendible.h"
#include "MonstruoPrueba.h"
#include "AudioJE.h"
#include "Distrito.h"

#include "Components/StaticMeshComponent.h"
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

void AMuestraVendible::BeginPlay()
{
	Super::BeginPlay();
	Malla->SetMassOverrideInKg(NAME_None,8.f,true);
	Malla->SetUseCCD(true);
	Malla->SetLinearDamping(0.8f);
	Malla->SetAngularDamping(3.8f);
}

void AMuestraVendible::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!bCargada || !GetAttachParentActor()) { SetActorTickEnabled(false); return; }
	TiempoRecogida += Dt;
	const float T = FMath::SmoothStep(0.f,0.21f,TiempoRecogida);
	const FVector Destino(74.f,0.f,20.f);
	SetActorRelativeLocation(FMath::Lerp(OrigenRecogida,Destino,T) + FVector(0,0,12.f*FMath::Sin(T*PI)));
	if (T >= 1.f) SetActorTickEnabled(false);
}

AMuestraVendible* AMuestraVendible::CrearVeta(AMonstruoPrueba* Animal, FVector Pos, bool bCaptura)
{
	const bool Aire=Animal->IsA<APolillaVeta>(), Metal=Animal->IsA<AFundidorVeta>();
	const FString Tipo=Aire ? TEXT("Polilla") : Metal ? TEXT("Fundidor") : TEXT("Acechador");
	const FString Material=bCaptura ? TEXT("FrascoVerde") : Aire ? TEXT("FrascoMorado") : Metal ? TEXT("Metal") : TEXT("FrascoAmbar");
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto* M=Animal->GetWorld()->SpawnActor<AMuestraVendible>(Pos,FRotator::ZeroRotator,Params);
	if (!M) return nullptr;
	const int32 Valor=Aire ? 70 : Metal ? 45 : 95;
	M->Configurar(bCaptura ? FString(TEXT("Jaula · "))+Tipo : FString(Aire ? TEXT("Cristal raro") : Metal ? TEXT("Chatarra") : TEXT("Huevo de bicho")),
		bCaptura ? Valor*3 : Valor, LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")),
		LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Nave/Materiales/MI_Nave_%s.MI_Nave_%s"),*Material,*Material)),
		bCaptura ? FVector(.42,.36,.48) : FVector(.32,.32,.38), bCaptura || (!Metal && !Aire));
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
	// Detalles únicamente visuales. La forma primaria conserva la física y el tamaño de recogida.
	TArray<USceneComponent*> Anteriores;
	Malla->GetChildrenComponents(false,Anteriores);
	for (USceneComponent* Hijo : Anteriores)
		if (Hijo && Hijo->ComponentHasTag(TEXT("DetalleMuestra"))) Hijo->DestroyComponent();
	const TCHAR* NombreModelo=Nombre.StartsWith(TEXT("Hongo")) ? TEXT("Hongo") :
		Nombre.StartsWith(TEXT("Huevo")) ? TEXT("Huevo") :
		Nombre.StartsWith(TEXT("Cristal")) ? TEXT("Cristal") :
		Nombre.StartsWith(TEXT("Chatarra")) ? TEXT("Carga") : nullptr;
	Malla->SetHiddenInGame(false);
	if(NombreModelo)
	{
		if(auto* Modelo=Distrito::Buscar(NombreModelo))
		{
			auto* Vista=NewObject<UStaticMeshComponent>(this);
			Vista->ComponentTags.Add(TEXT("DetalleMuestra"));
			Vista->SetupAttachment(Malla);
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
		for(int Z : {-46,46}) Detalle(TEXT("Cube"),TEXT("Metal"),FVector(0,0,Z),FVector(112,112,10));
		for(int X : {-51,51}) for(int Y : {-51,0,51})
			Detalle(TEXT("Cube"),TEXT("Metal"),FVector(X,Y,0),FVector(7,7,94));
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

void AMuestraVendible::Recoger(AActor* Portador)
{
	if (!Portador)
	{
		return;
	}
	AudioJE::Local(Portador,TEXT("Objetos_Tomar"));
	SetOwner(nullptr);
	bCargada = true;
	bEnJaula = false;
	Malla->SetSimulatePhysics(false);
	Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AttachToActor(Portador, FAttachmentTransformRules::KeepWorldTransform);
	// Delante del pecho del personaje.
	OrigenRecogida = Malla->GetRelativeLocation();
	TiempoRecogida = 0.f;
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
