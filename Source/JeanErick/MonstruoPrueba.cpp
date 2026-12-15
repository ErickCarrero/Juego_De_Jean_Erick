#include "MonstruoPrueba.h"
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
	// Cuerpo: respira, se infla al preparar el golpe, tiembla cuando lo golpean, se ladea tambaleando en el
	// stagger y se desinfla al morir.
	float Inflado = 1.f + 0.25f * ProgresoTelegrafo();
	if (Estado == EEstadoEnemigoJE::Muerto)
	{
		Inflado = FMath::Max(0.01f, RestanteMuerte());
	}
	const float Resp = 1.f + FMath::Sin(Tiempo * 3.f) * 0.03f;
	// Reaccion al golpe: se va hacia atras, se ladea y se aplasta un poco (en vez de temblar al azar).
	const FVector Temblor = DesplazamientoGolpe();
	Inflado *= 1.f - 0.07f * FuerzaGolpeado();
	const bool bTambalea = Estado == EEstadoEnemigoJE::Stagger;
	const FRotator Ladeo = bTambalea ? FRotator(-14.f, 0.f, 10.f * FMath::Sin(Tiempo * 12.f)) : FRotator::ZeroRotator;
	Cuerpo->SetRelativeScale3D(FVector(1.6f, 1.4f, 1.3f * Resp) * Inflado);
	Cuerpo->SetRelativeLocation(FVector(0.f, 0.f, 75.f) + Temblor);
	Cuerpo->SetRelativeRotation(Ladeo + LadeoGolpe());
	Cabeza->SetRelativeLocation(FVector(55.f * Inflado, 0.f, (bTambalea ? 100.f : 120.f) * Inflado) + Temblor);
	const float Ojo = EstaPreparando() ? 0.22f : 0.13f;
	OjoIzq->SetRelativeScale3D(FVector(Ojo));
	OjoDer->SetRelativeScale3D(FVector(Ojo));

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
