#include "NaveExterior.h"
#include "Distrito.h"
#include "IdiomaJE.h"
#include "RestauranteJE.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	// Medidas del casco (relativas al cuerpo: Z = 0 es la panza de la nave).
	constexpr float XCola = -1050.f;
	constexpr float XNariz = 880.f;
	constexpr float LargoRampa = 500.f;
	constexpr float AnchoRampa = 380.f;
	// Angulo de la rampa abierta: la punta toca el suelo (AlturaPiso por debajo de la panza).
	const float GiroRampaAbierta = FMath::RadiansToDegrees(FMath::Asin(ANaveExterior::AlturaPiso / LargoRampa));

	UStaticMesh* MallaExterior(const TCHAR* Nombre)
	{
		return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Nombre, Nombre));
	}

	void CajaExterior(UInstancedStaticMeshComponent* L, const FVector& Centro, const FVector& Tam, const FRotator& Giro = FRotator::ZeroRotator)
	{
		L->AddInstance(FTransform(Giro, Centro, Tam / 100.f));
	}

	// Cilindro acostado a lo largo de X.
	void CilX(UInstancedStaticMeshComponent* L, const FVector& Centro, float Diametro, float LargoX)
	{
		L->AddInstance(FTransform(FRotator(90.f, 0.f, 0.f), Centro, FVector(Diametro, Diametro, LargoX) / 100.f));
	}

	// Placa del casco entre dos puntos del corte (Y,Z), estirada a lo largo de X, rellenando hacia adentro.
	void Placa(UInstancedStaticMeshComponent* L, const FVector2D& De, const FVector2D& A, float X, float LargoX, float Grosor)
	{
		const FVector2D Medio = (De + A) * 0.5f;
		const FVector2D Dir = A - De;
		const float Roll = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
		const FVector2D Normal(-FMath::Sin(FMath::DegreesToRadians(Roll)), FMath::Cos(FMath::DegreesToRadians(Roll)));
		const FVector2D HaciaDentro = FVector2D(0.f, 250.f) - Medio;
		const FVector2D N = FVector2D::DotProduct(Normal, HaciaDentro) > 0.f ? Normal : -Normal;
		const FVector2D C = Medio + N * (Grosor * 0.5f - 4.f);
		L->AddInstance(FTransform(FRotator(0.f, 0.f, Roll), FVector(X, C.X, C.Y), FVector(LargoX, Dir.Size() + 6.f, Grosor) / 100.f));
	}
}

ANaveExterior::ANaveExterior()
{
	PrimaryActorTick.bCanEverTick = true;
	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);
	Raiz->SetMobility(EComponentMobility::Movable);
}

UInstancedStaticMeshComponent* ANaveExterior::Lote(const TCHAR* Nombre, UStaticMesh* M, USceneComponent* Padre, const FLinearColor& Color,
	float Brillo, float Metal, float Rugosidad, const TCHAR* Material)
{
	UInstancedStaticMeshComponent* L = NewObject<UInstancedStaticMeshComponent>(this, Nombre);
	L->SetMobility(EComponentMobility::Movable);
	L->SetupAttachment(Padre);
	L->SetStaticMesh(M);
	L->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	L->SetCanEverAffectNavigation(false);
	const FString Ruta = FString::Printf(TEXT("/Game/Nave/Materiales/%s.%s"), Material, Material);
	if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, *Ruta))
	{
		L->SetMaterial(0, Base);
		if (FString(Material) != TEXT("MI_Nave_VidrioNave"))
		{
			if (UMaterialInstanceDynamic* Mid = L->CreateDynamicMaterialInstance(0))
			{
				Mid->SetVectorParameterValue(TEXT("Color"), Color);
				Mid->SetScalarParameterValue(TEXT("Metallic"), Metal);
				Mid->SetScalarParameterValue(TEXT("Roughness"), Rugosidad);
				Mid->SetVectorParameterValue(TEXT("EmissiveColor"), Color);
				Mid->SetScalarParameterValue(TEXT("EmissiveStrength"), Brillo);
			}
		}
	}
	L->RegisterComponent();
	Lotes.Add(L);
	return L;
}

void ANaveExterior::BeginPlay()
{
	Super::BeginPlay();
	Armar();
	FijarEmpuje(0.f);
	FijarRampa(0.f);
	FijarPatas(1.f);
}

void ANaveExterior::Armar()
{
	auto Escena = [this](const TCHAR* Nombre, USceneComponent* Padre, const FVector& Donde)
	{
		USceneComponent* S = NewObject<USceneComponent>(this, Nombre);
		S->SetMobility(EComponentMobility::Movable);
		S->SetupAttachment(Padre);
		S->SetRelativeLocation(Donde);
		S->RegisterComponent();
		return S;
	};
	Cuerpo = Escena(TEXT("Cuerpo"), Raiz, FVector(0.f, 0.f, AlturaPiso));
	Bisagra = Escena(TEXT("Bisagra"), Cuerpo, FVector(XCola, 0.f, 0.f));
	Patas = Escena(TEXT("Patas"), Cuerpo, FVector::ZeroVector);

	UStaticMesh* Cubo = MallaExterior(TEXT("Cube"));
	UStaticMesh* Cil = MallaExterior(TEXT("Cylinder"));
	UStaticMesh* Cono = MallaExterior(TEXT("Cone"));
	UStaticMesh* Esfera = MallaExterior(TEXT("Sphere"));

	const FLinearColor Marino(.035f, .068f, .113f);
	const FLinearColor MarinoClaro(.07f, .116f, .154f);
	const FLinearColor ColorCobre(.76f, .35f, .11f);
	const FLinearColor ColorGrafito(.03f, .032f, .036f);
	const FLinearColor Turquesa(.025f, .72f, .56f);

	Casco = Lote(TEXT("Casco"), Cubo, Cuerpo, Marino, 0.f, .55f, .42f);
	CascoClaro = Lote(TEXT("CascoClaro"), Cubo, Cuerpo, MarinoClaro, 0.f, .45f, .5f);
	Cobre = Lote(TEXT("Cobre"), Cubo, Cuerpo, ColorCobre, 0.f, .9f, .3f);
	CobreCil = Lote(TEXT("CobreCil"), Cil, Cuerpo, ColorCobre, 0.f, .9f, .3f);
	Grafito = Lote(TEXT("Grafito"), Cubo, Cuerpo, ColorGrafito, 0.f, .6f, .55f);
	GrafitoCil = Lote(TEXT("GrafitoCil"), Cil, Cuerpo, ColorGrafito, 0.f, .6f, .55f);
	Vidrio = Lote(TEXT("Vidrio"), Cubo, Cuerpo, FLinearColor::White, 0.f, 0.f, 0.f, TEXT("MI_Nave_VidrioNave"));
	Guia = Lote(TEXT("Guia"), Cubo, Cuerpo, Turquesa, 2.2f, 0.f, .4f);
	Toberas = Lote(TEXT("Toberas"), Cil, Cuerpo, FLinearColor(.35f, .85f, 1.f), 3.f, 0.f, .4f);
	Llamas = Lote(TEXT("Llamas"), Cono, Cuerpo, FLinearColor(.12f, .7f, 1.f), 4.f, 0.f, .4f);
	RampaCasco = Lote(TEXT("RampaCasco"), Cubo, Bisagra, MarinoClaro, 0.f, .45f, .5f);
	RampaGuia = Lote(TEXT("RampaGuia"), Cubo, Bisagra, FLinearColor(1.f, .45f, .1f), 2.5f, 0.f, .4f);
	PatasMetal = Lote(TEXT("PatasMetal"), Cil, Patas, ColorGrafito, 0.f, .7f, .45f);
	Llamas->SetCastShadow(false);
	Toberas->SetCastShadow(false);
	Guia->SetCastShadow(false);
	MatLlamas = Cast<UMaterialInstanceDynamic>(Llamas->GetMaterial(0));
	MatToberas = Cast<UMaterialInstanceDynamic>(Toberas->GetMaterial(0));
	MatGuia = Cast<UMaterialInstanceDynamic>(Guia->GetMaterial(0));

	// ---------- Casco: corte octogonal como el interior ----------
	const float LargoCasco = XNariz - XCola;
	const float XMedio = (XNariz + XCola) * 0.5f;
	CajaExterior(Casco, FVector(XMedio, 0.f, 250.f), FVector(LargoCasco, 660.f, 500.f));
	CajaExterior(Casco, FVector(XMedio, 0.f, 230.f), FVector(LargoCasco, 1000.f, 140.f));
	for (float S : { -1.f, 1.f })
	{
		Placa(CascoClaro, FVector2D(S * 330.f, 500.f), FVector2D(S * 500.f, 300.f), XMedio, LargoCasco, 150.f);
		Placa(Casco, FVector2D(S * 300.f, 0.f), FVector2D(S * 500.f, 160.f), XMedio, LargoCasco, 125.f);
		// Franja de cobre y ventanillas turquesa a lo largo del costado.
		CajaExterior(Cobre, FVector(XMedio, S * 503.f, 178.f), FVector(LargoCasco - 40.f, 8.f, 14.f));
		for (int32 i = 0; i < 6; ++i)
		{
			CajaExterior(Guia, FVector(-560.f + i * 230.f, S * 504.f, 255.f), FVector(120.f, 6.f, 36.f));
		}
		// Luces del borde de arriba.
		CajaExterior(Guia, FVector(XMedio, S * 335.f, 503.f), FVector(LargoCasco - 200.f, 10.f, 6.f));
	}
	// Arcos de cobre cada 3 m (como los del interior).
	for (float X = XCola + 150.f; X < XNariz - 100.f; X += 300.f)
	{
		CajaExterior(Cobre, FVector(X, 0.f, 503.f), FVector(26.f, 670.f, 8.f));
		for (float S : { -1.f, 1.f })
		{
			Placa(Cobre, FVector2D(S * 334.f, 506.f), FVector2D(S * 506.f, 302.f), X, 26.f, 10.f);
			CajaExterior(Cobre, FVector(X, S * 506.f, 230.f), FVector(26.f, 10.f, 150.f));
		}
	}
	// Lomo: aleta de radar, antena y paneles.
	CajaExterior(Grafito, FVector(-300.f, 0.f, 540.f), FVector(900.f, 220.f, 80.f));
	CajaExterior(CascoClaro, FVector(-420.f, 0.f, 610.f), FVector(380.f, 30.f, 120.f), FRotator(-12.f, 0.f, 0.f));
	CajaExterior(Guia, FVector(-300.f, 0.f, 581.f), FVector(800.f, 40.f, 4.f));
	CobreCil->AddInstance(FTransform(FRotator::ZeroRotator, FVector(200.f, 120.f, 620.f), FVector(.06f, .06f, 1.6f)));
	CajaExterior(Guia, FVector(200.f, 120.f, 702.f), FVector(14.f, 14.f, 14.f));

	// ---------- Cabina: nariz baja y parabrisas inclinado ----------
	CajaExterior(Casco, FVector(XNariz + 130.f, 0.f, 170.f), FVector(260.f, 600.f, 300.f));
	CajaExterior(Grafito, FVector(XNariz + 280.f, 0.f, 150.f), FVector(80.f, 420.f, 200.f));
	CajaExterior(Cobre, FVector(XNariz + 322.f, 0.f, 150.f), FVector(10.f, 300.f, 24.f));
	CajaExterior(Vidrio, FVector(XNariz + 130.f, 0.f, 395.f), FVector(360.f, 560.f, 30.f), FRotator(-33.f, 0.f, 0.f));
	CajaExterior(Cobre, FVector(XNariz + 130.f, 0.f, 398.f), FVector(370.f, 14.f, 36.f), FRotator(-33.f, 0.f, 0.f));
	for (float S : { -1.f, 1.f })
	{
		CajaExterior(Casco, FVector(XNariz + 120.f, S * 300.f, 330.f), FVector(330.f, 60.f, 160.f), FRotator(-30.f, 0.f, 0.f));
		Placa(Casco, FVector2D(S * 300.f, 20.f), FVector2D(S * 430.f, 170.f), XNariz + 100.f, 220.f, 100.f);
		// Faros.
		CajaExterior(Toberas, FVector(XNariz + 322.f, S * 150.f, 200.f), FVector(6.f, 60.f, 22.f));
	}

	// ---------- Alas cortas y motores ----------
	for (float S : { -1.f, 1.f })
	{
		CajaExterior(CascoClaro, FVector(-350.f, S * 650.f, 170.f), FVector(800.f, 340.f, 50.f), FRotator(0.f, S * 6.f, S * -4.f));
		CajaExterior(Cobre, FVector(-350.f, S * 815.f, 170.f), FVector(760.f, 20.f, 56.f), FRotator(0.f, S * 6.f, S * -4.f));
		// Gondola del motor.
		const FVector Motor(-760.f, S * 720.f, 270.f);
		CilX(Casco, Motor, 300.f, 640.f);
		CilX(CobreCil, Motor + FVector(260.f, 0.f, 0.f), 316.f, 30.f);
		CilX(CobreCil, Motor + FVector(-200.f, 0.f, 0.f), 316.f, 30.f);
		CilX(GrafitoCil, Motor + FVector(-340.f, 0.f, 0.f), 250.f, 60.f);
		CilX(Toberas, Motor + FVector(-372.f, 0.f, 0.f), 200.f, 6.f);
		CajaExterior(Grafito, Motor + FVector(320.f, 0.f, 0.f), FVector(60.f, 200.f, 200.f), FRotator(0.f, 0.f, 45.f));
		CajaExterior(CascoClaro, FVector(-760.f, S * 600.f, 260.f), FVector(500.f, 160.f, 90.f));
		// Llama trasera (cono con la punta hacia -X).
		const FTransform Llama(FRotator(90.f, 0.f, 0.f), Motor + FVector(-600.f, 0.f, 0.f), FVector(1.8f, 1.8f, 4.6f));
		Llamas->AddInstance(Llama);
		LlamasBase.Add(Llama);
	}
	// Propulsores de abajo (aterrizaje): discos y llamas hacia el suelo.
	for (const FVector& P : { FVector(560.f, 260.f, 0.f), FVector(560.f, -260.f, 0.f), FVector(-560.f, 330.f, 0.f), FVector(-560.f, -330.f, 0.f) })
	{
		Toberas->AddInstance(FTransform(FRotator::ZeroRotator, P - FVector(0.f, 0.f, 3.f), FVector(1.3f, 1.3f, .06f)));
		const FTransform Llama(FRotator(180.f, 0.f, 0.f), P - FVector(0.f, 0.f, 150.f), FVector(1.1f, 1.1f, 2.6f));
		Llamas->AddInstance(Llama);
		LlamasBase.Add(Llama);
	}
	// Panza: placas oscuras.
	CajaExterior(Grafito, FVector(XMedio, 0.f, -4.f), FVector(LargoCasco - 200.f, 560.f, 12.f));

	// ---------- Cola: marco de la rampa ----------
	CajaExterior(Grafito, FVector(XCola - 10.f, 0.f, 250.f), FVector(24.f, 640.f, 500.f));
	for (float S : { -1.f, 1.f })
	{
		CajaExterior(Cobre, FVector(XCola - 24.f, S * (AnchoRampa * 0.5f + 18.f), LargoRampa * 0.5f), FVector(12.f, 20.f, LargoRampa));
		for (int32 i = 0; i < 4; ++i)
		{
			CajaExterior(Guia, FVector(XCola - 26.f, S * (AnchoRampa * 0.5f + 60.f), 60.f + i * 110.f), FVector(6.f, 30.f, 50.f));
		}
	}
	CajaExterior(Cobre, FVector(XCola - 24.f, 0.f, LargoRampa + 10.f), FVector(12.f, AnchoRampa + 56.f, 20.f));

	// ---------- Rampa (gira en la bisagra; la geometria va hacia -X) ----------
	CajaExterior(RampaCasco, FVector(-LargoRampa * 0.5f, 0.f, -10.f), FVector(LargoRampa, AnchoRampa, 20.f));
	for (int32 i = 1; i < 7; ++i)
	{
		CajaExterior(RampaGuia, FVector(-i * LargoRampa / 7.f, 0.f, 1.f), FVector(10.f, AnchoRampa - 60.f, 3.f));
	}
	for (float S : { -1.f, 1.f })
	{
		CajaExterior(RampaCasco, FVector(-LargoRampa * 0.5f, S * (AnchoRampa * 0.5f - 8.f), 8.f), FVector(LargoRampa, 16.f, 26.f));
	}

	// ---------- Patas de aterrizaje (se encogen al volar) ----------
	for (const FVector& P : { FVector(700.f, 380.f, 0.f), FVector(700.f, -380.f, 0.f), FVector(-650.f, 420.f, 0.f), FVector(-650.f, -420.f, 0.f) })
	{
		PatasMetal->AddInstance(FTransform(FRotator::ZeroRotator, P - FVector(0.f, 0.f, AlturaPiso * 0.5f), FVector(.34f, .34f, AlturaPiso / 100.f)));
		PatasMetal->AddInstance(FTransform(FRotator::ZeroRotator, P - FVector(0.f, 0.f, AlturaPiso - 6.f), FVector(1.3f, 1.3f, .12f)));
		PatasMetal->AddInstance(FTransform(FRotator(0.f, 0.f, P.Y > 0 ? -25.f : 25.f), P + FVector(0.f, P.Y > 0 ? -40.f : 40.f, -70.f), FVector(.16f, .16f, 1.5f)));
	}

	// ---------- Luces ----------
	for (float S : { -1.f, 1.f })
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(Cuerpo);
		L->SetRelativeLocation(FVector(-1250.f, S * 720.f, 270.f));
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(0.f);
		L->SetLightColor(FLinearColor(.4f, .85f, 1.f));
		L->SetAttenuationRadius(2400.f);
		L->SetSourceRadius(80.f);
		L->SetCastShadows(false);
		L->RegisterComponent();
		LucesMotor.Add(L);
	}
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(Cuerpo);
		L->SetRelativeLocation(FVector(0.f, 0.f, -60.f));
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(0.f);
		L->SetLightColor(FLinearColor(.4f, .85f, 1.f));
		L->SetAttenuationRadius(1600.f);
		L->SetCastShadows(false);
		L->RegisterComponent();
		LucesMotor.Add(L);
	}
	LuzRampa = NewObject<UPointLightComponent>(this);
	LuzRampa->SetupAttachment(Cuerpo);
	LuzRampa->SetRelativeLocation(FVector(XCola - 220.f, 0.f, 120.f));
	LuzRampa->SetIntensityUnits(ELightUnits::Candelas);
	LuzRampa->SetIntensity(0.f);
	LuzRampa->SetLightColor(FLinearColor(1.f, .62f, .32f));
	LuzRampa->SetAttenuationRadius(900.f);
	LuzRampa->SetCastShadows(false);
	LuzRampa->RegisterComponent();
	Vestir();
	(void)Esfera;
}

void ANaveExterior::Vestir()
{
	for (auto& C : Pieles) if (C) C->DestroyComponent();
	Pieles.Reset();
	Letras = nullptr;
	if (Techo)
	{
		Lotes.Remove(Techo);
		Techo->DestroyComponent();
		Techo = nullptr;
	}
	// Los mecanismos mantienen su pivote original. Solo se sustituyen sus superficies visibles.
	// Primera nave: reparto oxidado (Arte/Restaurante). Alisio queda guardada como el nivel siguiente.
	if (ARestauranteJE::NivelNave() == 0 && !FParse::Param(FCommandLine::Get(), TEXT("AlisioOriginal")) && !FParse::Param(FCommandLine::Get(), TEXT("AlisioArcher")) && ArmarReparto()) return;
	Distrito::FKit Alisio(this);
	if (!FParse::Param(FCommandLine::Get(),TEXT("AlisioOriginal")) &&
		Alisio.Preparar({TEXT("ALFuselaje"),TEXT("ALRadar"),TEXT("ALPuente"),TEXT("ALVisor"),
			TEXT("ALPropulsores"),TEXT("ALVentral"),TEXT("ALApoyos"),TEXT("ALEsclusa"),
			TEXT("ALPortalon"),TEXT("ALJet")}))
	{
		for (UInstancedStaticMeshComponent* L : Lotes)
		{
			if (!L || L == Llamas) continue;
			L->SetVisibility(false);
			L->SetCastShadow(false);
		}
		for (const auto& Pieza : Alisio.Modelos)
		{
			if (Pieza.Key == TEXT("ALJet"))
			{
				Llamas->SetStaticMesh(Pieza.Value);
				Llamas->SetMaterial(0,Pieza.Value->GetMaterial(0));
				continue;
			}
			USceneComponent* Eje=Cuerpo.Get();
			if (Pieza.Key == TEXT("ALPortalon")) Eje=Bisagra.Get();
			if (Pieza.Key == TEXT("ALApoyos")) Eje=Patas.Get();
			auto* Superficie=NewObject<UStaticMeshComponent>(this,MakeUniqueObjectName(this,UStaticMeshComponent::StaticClass(),FName(*Pieza.Key)));
			Pieles.Add(Superficie);
			Superficie->SetMobility(EComponentMobility::Movable);
			Superficie->SetupAttachment(Eje);
			Superficie->SetStaticMesh(Pieza.Value);
			Superficie->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Superficie->SetGenerateOverlapEvents(false);
			Superficie->SetCanEverAffectNavigation(false);
			Superficie->RegisterComponent();
		}
		UE_LOG(LogTemp,Display,TEXT("ALISIO_NAVE piezas=%d"),Alisio.Modelos.Num());
	}
	else if (UStaticMesh* Modelo = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Minas/SM_M_Lanzadera.SM_M_Lanzadera")))
	{
		UStaticMeshComponent* Piel = NewObject<UStaticMeshComponent>(this, MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), TEXT("LanzaderaExterior")));
		Pieles.Add(Piel);
		Piel->SetupAttachment(Cuerpo);
		Piel->SetMobility(EComponentMobility::Movable);
		Piel->SetStaticMesh(Modelo);
		Piel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piel->RegisterComponent();
		if (UStaticMesh* Tren = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Minas/SM_M_Tren.SM_M_Tren")))
		{
			UStaticMeshComponent* Amortiguadores = NewObject<UStaticMeshComponent>(this, MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), TEXT("TrenExterior")));
			Pieles.Add(Amortiguadores);
			Amortiguadores->SetupAttachment(Patas);
			Amortiguadores->SetMobility(EComponentMobility::Movable);
			Amortiguadores->SetStaticMesh(Tren);
			Amortiguadores->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Amortiguadores->RegisterComponent();
			PatasMetal->SetVisibility(false);
			PatasMetal->SetCastShadow(false);
		}
		for (UInstancedStaticMeshComponent* L : Lotes)
		{
			if (L && L != Toberas && L != Llamas && L->GetAttachParent() == Cuerpo)
			{
				L->SetVisibility(false);
				L->SetCastShadow(false);
			}
		}
	}
}

bool ANaveExterior::ArmarReparto()
{
	struct FParte { const TCHAR* Nombre; USceneComponent* Eje; };
	const FParte Partes[] = { { TEXT("Reparto"), Cuerpo.Get() }, { TEXT("RepartoPorton"), Bisagra.Get() }, { TEXT("RepartoPatas"), Patas.Get() } };
	UStaticMesh* Mallas[UE_ARRAY_COUNT(Partes)];
	for (int32 i = 0; i < UE_ARRAY_COUNT(Partes); ++i)
	{
		Mallas[i] = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Restaurante/Mallas/SM_L_%s.SM_L_%s"), Partes[i].Nombre, Partes[i].Nombre));
		if (!Mallas[i]) return false;
	}
	if (!Techo)
	{
		// El casco oculto acaba en Z=500 y el techo visible llega a 618: sin esto los pies se hundían.
		Techo = Lote(TEXT("TechoReparto"), MallaExterior(TEXT("Cube")), Cuerpo, FLinearColor::Black, 0.f, 0.f, 1.f);
		const FVector2D Arco[] = { {392,556}, {383,574}, {321,596}, {196,611}, {0,618} };
		for (int32 i = 0; i < 4; ++i)
			for (float S : { -1.f, 1.f })
				Placa(Techo, FVector2D(Arco[i].X * S, Arco[i].Y), FVector2D(Arco[i + 1].X * S, Arco[i + 1].Y), -369.f, 1338.f, 60.f);
		CajaExterior(Techo, FVector(-375, 0, 520), FVector(1350, 784, 72));
		CajaExterior(Techo, FVector(580, 0, 500), FVector(560, 640, 52));
		CajaExterior(Techo, FVector(560, 0, 549), FVector(190, 260, 46));
		CajaExterior(Techo, FVector(-300, 0, 720), FVector(520, 96, 160));
		CajaExterior(Techo, FVector(-850, -130, 646), FVector(150, 170, 80));
		CajaExterior(Techo, FVector(-870, 110, 662), FVector(120, 130, 104));
		CajaExterior(Techo, FVector(-740, 170, 635), FVector(90, 110, 58));
		Techo->SetCollisionProfileName(Casco->GetCollisionProfileName());
		Techo->SetCollisionEnabled(Casco->GetCollisionEnabled());
	}
	for (UInstancedStaticMeshComponent* L : Lotes)
	{
		if (!L || L == Llamas) continue;
		L->SetVisibility(false);
		L->SetCastShadow(false);
	}
	if (UStaticMesh* Jet = Distrito::Buscar(TEXT("ALJet")))
	{
		Llamas->SetStaticMesh(Jet);
		Llamas->SetMaterial(0, Jet->GetMaterial(0));
	}
	for (int32 i = 0; i < UE_ARRAY_COUNT(Partes); ++i)
	{
		auto* C = NewObject<UStaticMeshComponent>(this, MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), FName(Partes[i].Nombre)));
		Pieles.Add(C);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(Partes[i].Eje);
		C->SetStaticMesh(Mallas[i]);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->RegisterComponent();
	}
	Letras = NewObject<UStaticMeshComponent>(this, MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), TEXT("RepartoLetras")));
	Pieles.Add(Letras);
	Letras->SetMobility(EComponentMobility::Movable);
	Letras->SetupAttachment(Cuerpo.Get());
	Letras->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Letras->SetGenerateOverlapEvents(false);
	Letras->SetCanEverAffectNavigation(false);
	Letras->SetCastShadow(false);
	bLetrasEnIngles = IdiomaJE::Ingles();
	ARestauranteJE::PonerLetras(Letras, TEXT("Reparto"));
	Letras->RegisterComponent();
	UE_LOG(LogTemp, Display, TEXT("REPARTO_NAVE piezas=%d"), int32(UE_ARRAY_COUNT(Partes)));
	return true;
}

void ANaveExterior::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Tiempo += DeltaSeconds;
	if (Letras && bLetrasEnIngles != IdiomaJE::Ingles())
	{
		bLetrasEnIngles = IdiomaJE::Ingles();
		ARestauranteJE::PonerLetras(Letras, TEXT("Reparto"));
	}
	if (!Llamas || LlamasBase.Num() == 0)
	{
		return;
	}
	// Las llamas tiemblan un poco y crecen con el empuje.
	const float Base = Empuje > 0.01f ? Empuje : 0.f;
	for (int32 i = 0; i < LlamasBase.Num(); ++i)
	{
		FTransform T = LlamasBase[i];
		const float Temblor = 1.f + 0.12f * FMath::Sin(Tiempo * 37.f + i * 1.7f) + 0.06f * FMath::Sin(Tiempo * 61.f + i);
		FVector Escala = T.GetScale3D();
		const float LargoLlama = FMath::Max(0.001f, Escala.Z * Base * Temblor);
		// El cono crece desde la tobera: se corre el centro para que la base no se mueva.
		const FVector Eje = T.GetRotation().GetUpVector();
		const FVector Tobera = T.GetLocation() - Eje * (Escala.Z * 50.f);
		T.SetScale3D(FVector(Escala.X * FMath::Max(0.001f, FMath::Sqrt(Base)), Escala.Y * FMath::Max(0.001f, FMath::Sqrt(Base)), LargoLlama));
		T.SetLocation(Tobera + Eje * (LargoLlama * 50.f));
		Llamas->UpdateInstanceTransform(i, T, false, i == LlamasBase.Num() - 1, true);
	}
	for (int32 i = 0; i < LucesMotor.Num(); ++i)
	{
		const float Parpadeo = 1.f + 0.15f * FMath::Sin(Tiempo * 43.f + i);
		LucesMotor[i]->SetIntensity((i < 2 ? 400.f : 260.f) * Base * Parpadeo);
	}
	if (MatGuia)
	{
		// Las luces del casco laten despacio.
		MatGuia->SetScalarParameterValue(TEXT("EmissiveStrength"), 1.8f + 0.6f * FMath::Sin(Tiempo * 2.f));
	}
}

void ANaveExterior::FijarEmpuje(float Valor)
{
	Empuje = FMath::Clamp(Valor, 0.f, 1.f);
	if (MatToberas)
	{
		MatToberas->SetScalarParameterValue(TEXT("EmissiveStrength"), 1.f + 14.f * Empuje);
	}
	Llamas->SetVisibility(Empuje > 0.01f);
}

void ANaveExterior::FijarRampa(float Valor)
{
	Rampa = FMath::Clamp(Valor, 0.f, 1.f);
	const float Suave = Rampa * Rampa * (3.f - 2.f * Rampa);
	Bisagra->SetRelativeRotation(FRotator(FMath::Lerp(-90.f, GiroRampaAbierta, Suave), 0.f, 0.f));
	if (LuzRampa)
	{
		LuzRampa->SetIntensity(30.f * Suave);
	}
}

void ANaveExterior::FijarPatas(float Valor)
{
	const float P = FMath::Clamp(Valor, 0.f, 1.f);
	Patas->SetRelativeScale3D(FVector(1.f, 1.f, FMath::Max(0.05f, P)));
}

void ANaveExterior::FijarColision(bool bSi)
{
	for (UInstancedStaticMeshComponent* L : { Casco.Get(), CascoClaro.Get(), Grafito.Get(), RampaCasco.Get(), PatasMetal.Get(), Techo.Get() })
	{
		if (L)
		{
			L->SetCollisionEnabled(bSi ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
			L->SetCollisionProfileName(bSi ? TEXT("BlockAll") : TEXT("NoCollision"));
		}
	}
}

FVector ANaveExterior::PieRampa() const
{
	return GetActorTransform().TransformPosition(FVector(XCola - LargoRampa - 160.f, 0.f, 100.f));
}

bool ANaveExterior::EnRampa(const FVector& Punto) const
{
	const FVector L = GetActorTransform().InverseTransformPosition(Punto);
	return !IsHidden() && Rampa > .9f && L.X < XCola + 60.f && L.X > XCola - LargoRampa - 160.f && FMath::Abs(L.Y) < AnchoRampa * .5f + 90.f
		&& L.Z > 0.f && L.Z < AlturaPiso + 330.f;
}

bool ANaveExterior::EnPorton(const FVector& Punto) const
{
	// El casco detiene al jugador a unos 57 cm de la cola.
	const FVector L = GetActorTransform().InverseTransformPosition(Punto);
	return EnRampa(Punto) && L.X > XCola - 85.f && FMath::Abs(L.Y) < AnchoRampa * .5f && L.Z > AlturaPiso;
}
