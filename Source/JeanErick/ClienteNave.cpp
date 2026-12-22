#include "ClienteNave.h"
#include "Distrito.h"

#include "NaveTiendaBlockout.h"
#include "MuestraVendible.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AClienteNave::AClienteNave()
{
	PrimaryActorTick.bCanEverTick = true;

	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cil(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Esf(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Blanco(TEXT("/Game/Nave/Materiales/MI_Nave_Papel.MI_Nave_Papel"));

	auto Pieza = [this](const TCHAR* Nombre, UStaticMesh* Malla, const FVector& Pos, const FVector& Escala)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Nombre);
		C->SetupAttachment(Raiz);
		C->SetStaticMesh(Malla);
		C->SetRelativeLocation(Pos);
		C->SetRelativeScale3D(Escala);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(true);
		return C;
	};

	// Cuerpo de bicho regordete, cabeza grande y dos ojos que brillan.
	Cuerpo = Pieza(TEXT("Cuerpo"), Cil.Object, FVector(0.f, 0.f, 50.f), FVector(0.6f, 0.6f, 1.0f));
	Cabeza = Pieza(TEXT("Cabeza"), Esf.Object, FVector(0.f, 0.f, 128.f), FVector(0.75f, 0.75f, 0.65f));
	OjoIzq = Pieza(TEXT("OjoIzq"), Esf.Object, FVector(30.f, -13.f, 135.f), FVector(0.16f));
	OjoDer = Pieza(TEXT("OjoDer"), Esf.Object, FVector(30.f, 13.f, 135.f), FVector(0.16f));
	if (Blanco.Succeeded())
	{
		OjoIzq->SetMaterial(0, Blanco.Object);
		OjoDer->SetMaterial(0, Blanco.Object);
	}

	Globo = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Globo"));
	Globo->SetupAttachment(Raiz);
	Globo->SetRelativeLocation(FVector(0.f, 0.f, 200.f));
	Globo->SetHorizontalAlignment(EHTA_Center);
	Globo->SetVerticalAlignment(EVRTA_TextCenter);
	Globo->SetWorldSize(20.f);
	Globo->SetTextRenderColor(FColor(255, 245, 225));
	Globo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Globo->SetVisibility(false);
}

namespace
{
	void VestirCliente(AClienteNave* Actor,UStaticMeshComponent* Torso,UStaticMeshComponent* Rostro)
	{
		if(auto* Abrigo=Distrito::Buscar(TEXT("Abrigo")))
		{
			Torso->SetStaticMesh(Abrigo);
			Torso->SetMaterial(0,Abrigo->GetMaterial(0));
		}
		if(auto* Forma=Distrito::Buscar(TEXT("Tocado")))
		{
			auto* Sombrero=NewObject<UStaticMeshComponent>(Actor);
			Sombrero->SetupAttachment(Rostro);
			Sombrero->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Sombrero->SetCanEverAffectNavigation(false);
			Sombrero->SetStaticMesh(Forma);
			Sombrero->RegisterComponent();
		}
	}
}

void AClienteNave::Iniciar(ANaveTiendaBlockout* InNave, const FString& Especie, const FString& InPrefiere, UMaterialInterface* Piel, bool bInEncargo)
{
	Nave = InNave;
	bEncargo = bInEncargo;
	NombreEspecie = Especie;
	Prefiere = InPrefiere;
	Fase = FMath::FRandRange(0.f, 6.f);
	Velocidad = FMath::FRandRange(170.f, 220.f);
	if (Piel)
	{
		Cuerpo->SetMaterial(0, Piel);
		Cabeza->SetMaterial(0, Piel);
	}
	VestirCliente(this,Cuerpo,Cabeza);
	Ruta = InNave->RutaEntrada();
	Paso = 0;
	Meta = EMeta::Entrar;
	Estado = EEstado::Caminando;
}

void AClienteNave::IniciarEmpleado(ANaveTiendaBlockout* InNave, UMaterialInterface* Uniforme)
{
	Nave = InNave;
	NombreEspecie = TEXT("Empleado");
	Fase = 0.f;
	if (Uniforme)
	{
		Cuerpo->SetMaterial(0, Uniforme);
	}
	if (UMaterialInterface* Piel = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Nave/Materiales/MI_Nave_Hojas.MI_Nave_Hojas")))
	{
		Cabeza->SetMaterial(0, Piel);
	}
	VestirCliente(this,Cuerpo,Cabeza);
	Ruta.Reset();
	Estado = EEstado::Quieto;
}

void AClienteNave::Decir(const FString& Texto, float Segundos)
{
	Globo->SetText(FText::FromString(Texto));
	Globo->SetVisibility(true);
	TiempoGlobo = Segundos;
}

void AClienteNave::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ANaveTiendaBlockout* N = Nave.Get();
	if (!N)
	{
		Destroy();
		return;
	}

	// Cuando la tienda cierra, dejar pasar a quienes ya estaban dentro.
	if(!N->bTiendaAbierta && (Meta==EMeta::Salir || Meta==EMeta::Entrar) && Estado!=EEstado::Quieto)
	{
		const FVector Local=N->GetActorTransform().InverseTransformPosition(GetActorLocation());
		if(Local.X<-1900 && Local.X>-2720 && FMath::Abs(Local.Y)<240) N->PasoClientes=.6f;
	}
	// Globo de texto: mira a la camara y se apaga solo (menos al esperar en caja).
	if (APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		FVector Dir = Cam->GetCameraLocation() - Globo->GetComponentLocation();
		Dir.Z = 0.f;
		Globo->SetWorldRotation(Dir.Rotation());
	}
	if (TiempoGlobo > 0.f && Estado != EEstado::Esperando)
	{
		TiempoGlobo -= DeltaSeconds;
		if (TiempoGlobo <= 0.f)
		{
			Globo->SetVisibility(false);
		}
	}

	FVector Destino = GetActorLocation();
	bool bMoverse = false;
	if (Estado == EEstado::Caminando && Ruta.IsValidIndex(Paso))
	{
		Destino = Ruta[Paso];
		bMoverse = true;
	}
	else if (Estado == EEstado::Esperando)
	{
		// En la fila del mostrador: se acomoda en su puesto.
		Destino = N->PuestoEnFila(this);
		bMoverse = FVector::Dist2D(Destino, GetActorLocation()) > 10.f;
	}
	else if (Estado == EEstado::Quieto)
	{
		Fase += DeltaSeconds * 2.f;
	}
	else if (Estado == EEstado::Mirando)
	{
		Espera -= DeltaSeconds;
		if (Espera <= 0.f)
		{
			Llegar();
		}
	}

	// Caminar: en linea recta al siguiente punto, girando hacia donde va y con un rebote.
	float Rebote = 0.f;
	if (bMoverse)
	{
		FVector Hacia = Destino - GetActorLocation();
		Hacia.Z = 0.f;
		const float Dist = Hacia.Size();
		const float Avance = FMath::Min(Dist, Velocidad * DeltaSeconds);
		if (Dist > 1.f)
		{
			const FVector Dir = Hacia / Dist;
			SetActorLocation(GetActorLocation() + Dir * Avance);
			const FRotator Giro = FMath::RInterpTo(GetActorRotation(), Dir.Rotation(), DeltaSeconds, 8.f);
			SetActorRotation(FRotator(0.f, Giro.Yaw, 0.f));
		}
		Fase += DeltaSeconds * 11.f;
		Rebote = FMath::Abs(FMath::Sin(Fase)) * 7.f;
		if (Estado == EEstado::Caminando && Dist - Avance < 5.f)
		{
			++Paso;
			if (!Ruta.IsValidIndex(Paso))
			{
				Llegar();
			}
		}
	}
	if (Estado == EEstado::Quieto)
	{
		Rebote = FMath::Sin(Fase) * 2.5f; // respira
	}
	Cuerpo->SetRelativeLocation(FVector(0.f, 0.f, 50.f + Rebote));
	Cabeza->SetRelativeLocation(FVector(0.f, 0.f, 128.f + Rebote * 1.3f));
	OjoIzq->SetRelativeLocation(FVector(30.f, -13.f, 135.f + Rebote * 1.3f));
	OjoDer->SetRelativeLocation(FVector(30.f, 13.f, 135.f + Rebote * 1.3f));
}

void AClienteNave::SeguirPedido(FVector Destino,int Puesto,int Edad,const TCHAR* Producto,float Dt)
{
	Estado=EEstado::Quieto;
	if(Edad<27 && Nave.IsValid()) Nave->PasoClientes=.6f;
	const FVector Antes=GetActorLocation();
	const FVector P=FMath::VInterpConstantTo(Antes,Destino,Dt,375.f);
	SetActorLocation(P);
	if((P-Antes).SizeSquared2D()>.001)
	{
		Fase+=Dt*9.f;
		SetActorRotation(FMath::RInterpTo(GetActorRotation(),(P-Antes).Rotation(),Dt,10.f));
	}
	const int Orden=Edad<15?-1:Puesto;
	if(Orden!=UltimoPuesto)
	{
		UltimoPuesto=Orden;
		if(Orden<0) return;
		Globo->SetRelativeLocation(FVector(0,0,210+Puesto*35));
		Globo->SetTextRenderColor(Puesto?FColor(146,235,255):FColor(255,211,103));
		Decir(FString::Printf(TEXT("%d · %s\n%s"),Puesto+1,*NombreEspecie,Producto),0.f);
	}
}

void AClienteNave::SalirDeCocina()
{
	auto* N=Nave.Get();
	if(!N){ Destroy(); return; }
	Globo->SetVisibility(false);
	const FVector Local=N->GetActorTransform().InverseTransformPosition(GetActorLocation());
	Ruta.Reset();
	if(Local.X>650)
	{
		Ruta.Add(N->PuntoLocal(FVector(Local.X,-680,3)));
		Ruta.Add(N->PuntoLocal(FVector(-1200,-680,3)));
	}
	else if(Local.X>-1200) Ruta.Add(N->PuntoLocal(FVector(-1200,-225,3)));
	Ruta.Add(N->PuntoLocal(FVector(-2120,65,3)));
	Ruta.Add(N->PuntoLocal(FVector(-2760,65,3)));
	Velocidad=335;
	Paso=0;
	Meta=EMeta::Salir;
	Estado=EEstado::Caminando;
}

void AClienteNave::Llegar()
{
	ANaveTiendaBlockout* N = Nave.Get();
	if (!N)
	{
		return;
	}
	switch (Meta)
	{
	case EMeta::Entrar:
		if (bEncargo)
		{
			Ruta = N->RutaAMisiones();
			Paso = 0;
			Meta = EMeta::Misiones;
			Estado = EEstado::Caminando;
			break;
		}
		Exhibidor = N->ReservarExhibidor(Prefiere);
		if (Exhibidor == INDEX_NONE)
		{
			Decir(TEXT("Hmm... no hay nada para mi"));
			Irse();
		}
		else
		{
			Ruta = N->RutaAExhibidor(Exhibidor);
			Paso = 0;
			Meta = EMeta::Exhibidor;
			Estado = EEstado::Caminando;
		}
		break;

	case EMeta::Exhibidor:
		if (Estado == EEstado::Caminando)
		{
			// Se queda mirando el producto un momento antes de decidirse.
			Estado = EEstado::Mirando;
			Espera = 1.6f;
			const FVector Mirar = N->PosicionExhibidor(Exhibidor) - GetActorLocation();
			SetActorRotation(FRotator(0.f, Mirar.Rotation().Yaw, 0.f));
			Decir(TEXT("Ooh..."), 1.6f);
			return;
		}
		if (AMuestraVendible* Muestra = N->TomarDeExhibidor(Exhibidor))
		{
			Compra = Muestra;
			const int32 OrigenCompra=Exhibidor;
			Exhibidor = INDEX_NONE; // ya no lo tiene reservado
			Precio = N->PrecioDe(Muestra);
			Muestra->Encerrar(Raiz, GetActorLocation() + GetActorForwardVector() * 40.f + FVector(0.f, 0.f, 80.f));
			Decir(Muestra->Nombre == Prefiere ? TEXT("Justo lo que buscaba!") : TEXT("Me lo llevo"));
			Ruta = N->RutaAlMostrador(OrigenCompra);
			Paso = 0;
			Meta = EMeta::Mostrador;
			Estado = EEstado::Caminando;
		}
		else
		{
			Decir(TEXT("Ya no esta..."));
			Irse();
		}
		break;

	case EMeta::Mostrador:
		Estado = EEstado::Esperando;
		N->EntrarFila(this);
		Decir(FString::Printf(TEXT("Cobrame: %d cr"), Precio), 999.f);
		break;

	case EMeta::Misiones:
		if (Estado == EEstado::Caminando)
		{
			// Le cuenta al empleado lo que necesita.
			const FVector Mirar = N->PosicionEmpleado() - GetActorLocation();
			SetActorRotation(FRotator(0.f, Mirar.Rotation().Yaw, 0.f));
			MuestraEncargo = N->PedirEncargo(Prefiere, CantidadEncargo);
			Decir(FString::Printf(TEXT("Necesito %d x %s"), CantidadEncargo, *MuestraEncargo), 3.f);
			Estado = EEstado::Mirando;
			Espera = 3.f;
			return;
		}
		if (N->RegistrarEncargo(NombreEspecie, MuestraEncargo, CantidadEncargo))
		{
			if (N->Empleado.IsValid())
			{
				N->Empleado->Decir(TEXT("Anotado! Queda en el tablero"), 3.f);
			}
			Decir(TEXT("Gracias!"));
		}
		else if (N->Empleado.IsValid())
		{
			N->Empleado->Decir(TEXT("Lo siento, el tablero esta lleno"), 3.f);
		}
		Irse();
		break;

	case EMeta::Salir:
		Destroy();
		break;
	}
}

AMuestraVendible* AClienteNave::CompraPendiente() const
{
	return Compra.Get();
}

void AClienteNave::Cobrado()
{
	if (ANaveTiendaBlockout* N = Nave.Get())
	{
		N->SalirFila(this);
	}
	if (AMuestraVendible* Muestra = Compra.Get())
	{
		// Se guarda la compra (desaparece de la mano).
		Muestra->Destroy();
	}
	Compra = nullptr;
	Decir(TEXT("Gracias!"));
	Irse();
}

void AClienteNave::Irse()
{
	ANaveTiendaBlockout* N = Nave.Get();
	if (!N)
	{
		Destroy();
		return;
	}
	if (Exhibidor != INDEX_NONE && !Compra.IsValid())
	{
		N->LiberarExhibidor(Exhibidor);
	}
	N->SalirFila(this);
	Ruta = N->RutaSalida(GetActorLocation());
	Paso = 0;
	Meta = EMeta::Salir;
	Estado = EEstado::Caminando;
}

void AClienteNave::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Si se va sin pagar (o se destruye), lo que llevaba vuelve a desaparecer con el.
	if (ANaveTiendaBlockout* N = Nave.Get())
	{
		N->SalirFila(this);
	}
	if (AMuestraVendible* Muestra = Compra.Get())
	{
		Muestra->Destroy();
	}
	Super::EndPlay(EndPlayReason);
}
