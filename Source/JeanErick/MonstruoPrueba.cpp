#include "MonstruoPrueba.h"
#include "Distrito.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AMonstruoPrueba::AMonstruoPrueba()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Esf(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Con(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Piel(TEXT("/Game/Nave/Materiales/MI_Nave_FrascoMorado.MI_Nave_FrascoMorado"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Hueso(TEXT("/Game/Nave/Materiales/MI_Nave_Papel.MI_Nave_Papel"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Brillo(TEXT("/Game/Nave/Materiales/MI_Nave_Lampara.MI_Nave_Lampara"));

	auto Pieza = [this](const TCHAR* Nombre, UStaticMesh* M, UMaterialInterface* Mat, const FVector& Pos, const FVector& Escala, const FRotator& Giro = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Nombre);
		C->SetupAttachment(Raiz);
		C->SetStaticMesh(M);
		C->SetMaterial(0, Mat);
		C->SetRelativeLocation(Pos);
		C->SetRelativeRotation(Giro);
		C->SetRelativeScale3D(Escala);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return C;
	};
	// Bicho redondo y gordo, con cuernos de hueso y ojos que brillan.
	Cuerpo = Pieza(TEXT("Cuerpo"), Esf.Object, Piel.Object, FVector(0.f, 0.f, 75.f), FVector(1.6f, 1.4f, 1.3f));
	Cabeza = Pieza(TEXT("Cabeza"), Esf.Object, Piel.Object, FVector(55.f, 0.f, 120.f), FVector(0.85f));
	CuernoIzq = Pieza(TEXT("CuernoIzq"), Con.Object, Hueso.Object, FVector(55.f, -28.f, 165.f), FVector(0.2f, 0.2f, 0.5f), FRotator(20.f, 0.f, -25.f));
	CuernoDer = Pieza(TEXT("CuernoDer"), Con.Object, Hueso.Object, FVector(55.f, 28.f, 165.f), FVector(0.2f, 0.2f, 0.5f), FRotator(20.f, 0.f, 25.f));
	OjoIzq = Pieza(TEXT("OjoIzq"), Esf.Object, Brillo.Object, FVector(92.f, -16.f, 130.f), FVector(0.13f));
	OjoDer = Pieza(TEXT("OjoDer"), Esf.Object, Brillo.Object, FVector(92.f, 16.f, 130.f), FVector(0.13f));
	for (int32 i = 0; i < 3; ++i)
	{
		UStaticMeshComponent* E = Pieza(*FString::Printf(TEXT("Estrella%d"), i), Esf.Object, Brillo.Object, FVector(0.f, 0.f, 200.f), FVector(0.1f));
		E->SetVisibility(false);
		Estrellas.Add(E);
	}
}

void AMonstruoPrueba::BeginPlay()
{
	Super::BeginPlay();
	auto Vestir=[](UStaticMeshComponent* Parte,const TCHAR* Id)
	{
		if(UStaticMesh* Forma=Distrito::Buscar(Id))
		{
			Parte->SetStaticMesh(Forma);
			Parte->SetMaterial(0,Forma->GetMaterial(0));
		}
	};
	Vestir(Cuerpo,TEXT("Caparazon"));
	Vestir(Cabeza,TEXT("Mascara"));
	Vestir(CuernoIzq,TEXT("Cuerno"));
	Vestir(CuernoDer,TEXT("Cuerno"));
}

void AMonstruoPrueba::LlenarDatosPorDefecto(UDatosEnemigoJE* Dd) const
{
	// Los mismos valores de siempre: 300 de vida, golpe de 18 al frente tras inflarse 0.75 s, se recupera 1.1 s.
	// Nuevo: aguante (al llenarlo de golpes se tambalea) y reaparece a los 5 s de morir.
	Dd->Nombre = FText::FromString(TEXT("Monstruo de prueba"));
	Dd->Tipo = ETipoEnemigoJE::Normal;
	Dd->VidaMax = VidaMax;
	Dd->Aguante = Aguante;
	Dd->DuracionStagger = 1.4f;
	Dd->Velocidad = 260.f;
	Dd->RadioDeteccion = 1400.f;
	Dd->RadioOlvido = 2200.f;
	Dd->bReaparece = true;
	Dd->TiempoMuerte = 5.f;
	FAtaqueEnemigoJE Golpe;
	Golpe.Nombre = TEXT("Cabezazo");
	Golpe.Forma = EFormaAtaqueEnemigoJE::Frontal;
	Golpe.DistanciaParaUsar = 190.f;
	Golpe.AlcanceGolpe = 290.f;
	Golpe.AnchoArco = 0.3f;
	Golpe.Telegrafo = TiempoPreparar;
	Golpe.Dano = Dano;
	Golpe.Recuperacion = 1.1f;
	Dd->Ataques.Add(Golpe);
}

void AMonstruoPrueba::ActualizarCuerpo(float Dt)
{
	// Pose continua en el mismo reloj que resuelve el impacto.
	const float T = ProgresoTelegrafo();
	const float Carga = FMath::SmoothStep(0.f,.82f,T);
	const float Ataque = FMath::SmoothStep(.82f,1.f,T);
	const float Salida = Estado==EEstadoEnemigoJE::Recuperando && AtaqueActual()
		? 1.f-FMath::SmoothStep(.025f,.36f,AtaqueActual()->Recuperacion-Reloj) : 0.f;
	const float Golpe = Ataque+Salida;
	const float Recoge = Carga*(1.f-Ataque);
	const bool bTambalea = Estado == EEstadoEnemigoJE::Stagger;
	const float Vivo = FMath::Max(.01f,FMath::SmoothStep(.75f,1.f,RestanteMuerte()));
	const float Susto = FuerzaGolpeado();
	const float Paso = Estado==EEstadoEnemigoJE::Persiguiendo ? FMath::Sin(Tiempo*10.f) : 0.f;
	const float Aire = FMath::Sin(Tiempo*3.f);
	const float Vertical = 1.f+.034f*Aire+.052f*Paso-.14f*Recoge+.09f*Golpe-.11f*Susto;
	const float Ancho = 1.f+.2f*Recoge+.06f*Susto-.025f*Paso;
	const FVector Centro = DesplazamientoGolpe()+FVector(8*Golpe,0,(65*Vertical+6)*Vivo);
	const FRotator Giro = LadeoGolpe()+FRotator(9*Recoge-13*Golpe-(bTambalea ? 14.f : 0.f),0,
		(bTambalea ? 10.f*FMath::Sin(Tiempo*12.f) : Paso*4.f)+32*(1-Vivo));
	Cuerpo->SetRelativeScale3D(FVector(1.6f*Ancho,1.4f*Ancho,1.3f*Vertical)*Vivo);
	Cuerpo->SetRelativeLocationAndRotation(Centro,Giro);
	const FVector Frente=Centro+Giro.RotateVector(FVector(55-21*Recoge+36*Golpe,0,48+4*Aire-9*Recoge)*Vivo);
	const FRotator Mira=Giro+FRotator(8*Recoge-9*Golpe,0,0);
	Cabeza->SetRelativeLocationAndRotation(Frente,Mira);
	Cabeza->SetRelativeScale3D(FVector(.85f*Vivo));
	for(int32 S : {-1,1})
	{
		auto* Ojo=S<0 ? OjoIzq.Get() : OjoDer.Get();
		auto* Cuerno=S<0 ? CuernoIzq.Get() : CuernoDer.Get();
		Ojo->SetRelativeLocationAndRotation(Frente+Mira.RotateVector(FVector(38,16*S,10)*Vivo),Mira+FRotator(0,0,S*19));
		Ojo->SetRelativeScale3D(FVector(.13f,.174f,.117f+.086f*Recoge-.061f*Susto)*Vivo);
		Cuerno->SetRelativeLocationAndRotation(Frente+Mira.RotateVector(FVector(0,28*S,45)*Vivo),Mira.Quaternion()*FRotator(20,0,S*25).Quaternion());
		Cuerno->SetRelativeScale3D(FVector(.2,.2,.5)*Vivo);
	}

	// Estrellitas girando cuando esta aturdido o tambaleando.
	const bool bEstrellas = EstaAturdido();
	for (int32 i = 0; i < Estrellas.Num(); ++i)
	{
		Estrellas[i]->SetVisibility(bEstrellas);
		if (bEstrellas)
		{
			const float A = Tiempo * (bTambalea ? 8.f : 5.f) + i * 2.094f;
			Estrellas[i]->SetRelativeLocation(FVector(FMath::Cos(A) * 45.f, FMath::Sin(A) * 45.f, 190.f));
		}
	}
}
