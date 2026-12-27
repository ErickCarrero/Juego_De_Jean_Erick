#include "SalaEntrenamiento.h"
#include "Forja.h"
#include "IdiomaJE.h"
#include "ArteOrbital.h"

#include "MonstruoPrueba.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Medidas (locales, origen en el centro del piso). La puerta de salida esta en la pared -X;
	// al fondo (+X) el muro de honor con el estandarte rojo y el gong.
	constexpr float SL = ASalaEntrenamiento::Largo * 0.5f;
	constexpr float SA = ASalaEntrenamiento::Ancho * 0.5f;
	constexpr float SH = ASalaEntrenamiento::Alto;
	constexpr float GrosorSala = 40.f;           // grosor de las paredes
	constexpr float AnchoPuerta = 260.f;
	constexpr float AltoPuerta = 330.f;

	const FVector PosSalida(-SL + 150.f, 0.f, 0.f);
	const FVector PosGong(SL - 260.f, -SA + 360.f, 0.f);

	// Donde esperan los monstruos (sobre el tatami).
	const FVector PuestosEntrenamiento[] = { FVector(350.f, -450.f, 0.f), FVector(550.f, 300.f, 0.f), FVector(-50.f, 520.f, 0.f), FVector(150.f, -50.f, 0.f) };
}

ASalaEntrenamiento::ASalaEntrenamiento()
{
	PrimaryActorTick.bCanEverTick = true;
	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cubo(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cil(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Esf(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	Piso = Pieza(TEXT("Piso"), Cubo.Object, TEXT("MI_Nave_Suelo"), true);
	Paredes = Pieza(TEXT("Paredes"), Cubo.Object, TEXT("MI_Nave_Paredes"), true);
	Madera = Pieza(TEXT("Madera"), Cubo.Object, TEXT("MI_Nave_MaderaOscura"), true);
	MaderaClara = Pieza(TEXT("MaderaClara"), Cubo.Object, TEXT("MI_Nave_ProductoA"), true);
	Tatami = Pieza(TEXT("Tatami"), Cubo.Object, TEXT("MI_Nave_ProductoB"), false);
	Metal = Pieza(TEXT("Metal"), Cubo.Object, TEXT("MI_Nave_Metal"), false);
	MetalCil = Pieza(TEXT("MetalCil"), Cil.Object, TEXT("MI_Nave_Metal"), false);
	Papel = Pieza(TEXT("Papel"), Cubo.Object, TEXT("MI_Nave_Papel"), false);
	Lampara = Pieza(TEXT("Lampara"), Cil.Object, TEXT("MI_Nave_Lampara"), false);
	Rojo = Pieza(TEXT("Rojo"), Cubo.Object, TEXT("MI_Nave_Tapete"), false);
	Oro = Pieza(TEXT("Oro"), Cubo.Object, TEXT("MI_Nave_Oro"), false);
	OroCil = Pieza(TEXT("OroCil"), Cil.Object, TEXT("MI_Nave_Oro"), false);
	Hojas = Pieza(TEXT("Hojas"), Esf.Object, TEXT("MI_Nave_Hojas"), false);
	Lampara->SetCastShadow(false);
	Papel->SetCastShadow(false);

	// Faroles de papel: luz calida, suave.
	for (int32 i = 0; i < 6; ++i)
	{
		UPointLightComponent* P = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("LuzSala%d"), i + 1));
		P->SetupAttachment(Raiz);
		P->SetIntensityUnits(ELightUnits::Candelas);
		P->SetIntensity(22.f);
		P->SetLightColor(FLinearColor(1.f, 0.82f, 0.6f));
		P->SetAttenuationRadius(1500.f);
		P->SetSourceRadius(30.f);
		Luces.Add(P);
	}

	auto Cartel = [this](const TCHAR* Nombre, float Tam, const FColor& Color)
	{
		UTextRenderComponent* T = CreateDefaultSubobject<UTextRenderComponent>(Nombre);
		T->SetupAttachment(Raiz);
		T->SetHorizontalAlignment(EHTA_Center);
		T->SetVerticalAlignment(EVRTA_TextCenter);
		T->SetWorldSize(Tam);
		T->SetTextRenderColor(Color);
		T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Carteles.Add(T);
		return T;
	};
	Cartel(TEXT("CartelTitulo"), 70.f, FColor(255, 225, 170))->SetText(FText::FromString(TEXT("SALA DE ENTRENAMIENTO")));
	Cartel(TEXT("CartelSalida"), 30.f, FColor(150, 230, 255))->SetText(FText::FromString(TEXT("A LA TIENDA")));
	Cartel(TEXT("CartelGong"), 24.f, FColor(255, 215, 120))->SetText(FText::FromString(TEXT("GONG: monstruos nuevos")));
}

UInstancedStaticMeshComponent* ASalaEntrenamiento::Pieza(const TCHAR* Nombre, UStaticMesh* Malla, const TCHAR* Material, bool bColision)
{
	UInstancedStaticMeshComponent* P = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Nombre);
	P->SetupAttachment(Raiz);
	P->SetStaticMesh(Malla);
	const FString Ruta = FString::Printf(TEXT("/Game/Nave/Materiales/%s.%s"), Material, Material);
	ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(*Ruta);
	if (Mat.Succeeded())
	{
		P->SetMaterial(0, Mat.Object);
	}
	if (!bColision)
	{
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	return P;
}

void ASalaEntrenamiento::Caja(UInstancedStaticMeshComponent* P, const FVector& Base, const FVector& Tam)
{
	P->AddInstance(FTransform(FRotator::ZeroRotator, Base + FVector(0.f, 0.f, Tam.Z * 0.5f), Tam / 100.f));
}

void ASalaEntrenamiento::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Armar();
}

void ASalaEntrenamiento::Armar()
{
	for (UInstancedStaticMeshComponent* P : { Piso.Get(), Paredes.Get(), Madera.Get(), MaderaClara.Get(), Tatami.Get(), Metal.Get(), MetalCil.Get(),
		Papel.Get(), Lampara.Get(), Rojo.Get(), Oro.Get(), OroCil.Get(), Hojas.Get() })
	{
		P->ClearInstances();
	}

	// ---------- Piso, techo y paredes ----------
	Caja(Piso, FVector(0.f, 0.f, -20.f), FVector(Largo + 2.f * GrosorSala, Ancho + 2.f * GrosorSala, 20.f));
	Caja(Paredes, FVector(0.f, 0.f, SH), FVector(Largo + 2.f * GrosorSala, Ancho + 2.f * GrosorSala, 30.f));
	Caja(Paredes, FVector(SL + GrosorSala * 0.5f, 0.f, 0.f), FVector(GrosorSala, Ancho + 2.f * GrosorSala, SH));        // fondo
	Caja(Paredes, FVector(0.f, -SA - GrosorSala * 0.5f, 0.f), FVector(Largo, GrosorSala, SH));                // izquierda
	Caja(Paredes, FVector(0.f, SA + GrosorSala * 0.5f, 0.f), FVector(Largo, GrosorSala, SH));                 // derecha
	// Pared de la puerta, con el hueco al centro.
	const float Tramo = (Ancho - AnchoPuerta) * 0.5f;
	Caja(Paredes, FVector(-SL - GrosorSala * 0.5f, -(AnchoPuerta * 0.5f + Tramo * 0.5f), 0.f), FVector(GrosorSala, Tramo, SH));
	Caja(Paredes, FVector(-SL - GrosorSala * 0.5f, (AnchoPuerta * 0.5f + Tramo * 0.5f), 0.f), FVector(GrosorSala, Tramo, SH));
	Caja(Paredes, FVector(-SL - GrosorSala * 0.5f, 0.f, AltoPuerta), FVector(GrosorSala, AnchoPuerta, SH - AltoPuerta));

	// ---------- Tatami al centro, con orilla de madera y franja roja ----------
	const float TX = Largo - 700.f;
	const float TY = Ancho - 500.f;
	const int32 NX = 6;
	const int32 NY = 4;
	for (int32 i = 0; i < NX; ++i)
	{
		for (int32 j = 0; j < NY; ++j)
		{
			const float X = -TX * 0.5f + TX / NX * (i + 0.5f) + 150.f;
			const float Y = -TY * 0.5f + TY / NY * (j + 0.5f);
			Caja(Tatami, FVector(X, Y, 0.f), FVector(TX / NX - 8.f, TY / NY - 8.f, 4.f));
		}
	}
	Caja(Madera, FVector(150.f, 0.f, 0.f), FVector(TX + 40.f, TY + 40.f, 3.f));
	Caja(Rojo, FVector(150.f, -TY * 0.5f - 45.f, 0.f), FVector(TX + 40.f, 30.f, 3.5f));
	Caja(Rojo, FVector(150.f, TY * 0.5f + 45.f, 0.f), FVector(TX + 40.f, 30.f, 3.5f));

	// ---------- Paredes: zocalo, columnas, biombos de papel con reticula ----------
	auto ParedLarga = [&](float Y, float Hacia)
	{
		// Hacia = +1 si la pared mira hacia +Y (pared izquierda), -1 si mira hacia -Y.
		const float YIn = Y + Hacia * 4.f;
		Caja(Madera, FVector(0.f, YIn, 0.f), FVector(Largo, 8.f, 110.f));
		Caja(Madera, FVector(0.f, YIn + Hacia * 2.f, 110.f), FVector(Largo, 14.f, 10.f));
		Caja(Madera, FVector(0.f, YIn + Hacia * 2.f, SH - 120.f), FVector(Largo, 16.f, 20.f));
		for (float X = -SL; X <= SL + 1.f; X += 400.f)
		{
			Caja(Madera, FVector(FMath::Clamp(X, -SL + 20.f, SL - 20.f), Y + Hacia * 20.f, 0.f), FVector(40.f, 40.f, SH));
		}
		for (float X = -SL + 200.f; X < SL; X += 400.f)
		{
			// Biombo de papel entre dos columnas.
			Caja(Papel, FVector(X, YIn + Hacia * 1.f, 150.f), FVector(330.f, 4.f, 380.f));
			for (int32 k = 0; k <= 3; ++k)
			{
				Caja(Madera, FVector(X - 165.f + k * 110.f, YIn + Hacia * 4.f, 150.f), FVector(5.f, 5.f, 380.f));
			}
			for (int32 k = 0; k <= 4; ++k)
			{
				Caja(Madera, FVector(X, YIn + Hacia * 4.f, 150.f + k * 95.f - 2.5f), FVector(330.f, 5.f, 5.f));
			}
		}
	};
	ParedLarga(-SA, 1.f);
	ParedLarga(SA, -1.f);

	// Fondo: muro de honor con el estandarte rojo, el emblema dorado y el gong.
	Caja(Madera, FVector(SL - 4.f, 0.f, 0.f), FVector(8.f, Ancho, 110.f));
	Caja(Madera, FVector(SL - 6.f, 0.f, SH - 120.f), FVector(16.f, Ancho, 20.f));
	for (const float Y : { -SA + 20.f, -400.f, 400.f, SA - 20.f })
	{
		Caja(Madera, FVector(SL - 20.f, Y, 0.f), FVector(40.f, 40.f, SH));
	}
	Caja(Madera, FVector(SL - 12.f, 0.f, 120.f), FVector(10.f, 560.f, 440.f));        // marco del estandarte
	Caja(Rojo, FVector(SL - 18.f, 0.f, 140.f), FVector(6.f, 500.f, 400.f));            // estandarte
	Caja(Oro, FVector(SL - 22.f, 0.f, 300.f), FVector(4.f, 160.f, 16.f));              // emblema: dos espadas cruzadas
	Caja(Oro, FVector(SL - 22.f, 0.f, 230.f), FVector(4.f, 16.f, 160.f));
	OroCil->AddInstance(FTransform(FRotator(0.f, 0.f, 90.f), FVector(SL - 22.f, 0.f, 310.f), FVector(1.2f, 1.2f, 0.05f)));
	Caja(Madera, FVector(SL - 60.f, 0.f, 0.f), FVector(80.f, 700.f, 40.f));              // tarima
	// Bonsais a los lados de la tarima.
	for (const float Y : { -300.f, 300.f })
	{
		Caja(Madera, FVector(SL - 60.f, Y, 40.f), FVector(50.f, 50.f, 30.f));
		Hojas->AddInstance(FTransform(FRotator::ZeroRotator, FVector(SL - 60.f, Y, 110.f), FVector(0.9f, 0.9f, 0.6f)));
	}

	// Gong: marco de madera y el disco dorado.
	Caja(Madera, FVector(PosGong.X, PosGong.Y - 110.f, 0.f), FVector(20.f, 20.f, 280.f));
	Caja(Madera, FVector(PosGong.X, PosGong.Y + 110.f, 0.f), FVector(20.f, 20.f, 280.f));
	Caja(Madera, FVector(PosGong.X, PosGong.Y, 280.f), FVector(24.f, 260.f, 20.f));
	Caja(Rojo, FVector(PosGong.X, PosGong.Y - 40.f, 200.f), FVector(4.f, 4.f, 80.f));
	Caja(Rojo, FVector(PosGong.X, PosGong.Y + 40.f, 200.f), FVector(4.f, 4.f, 80.f));
	OroCil->AddInstance(FTransform(FRotator(0.f, 0.f, 90.f), FVector(PosGong.X, PosGong.Y, 150.f), FVector(1.5f, 1.5f, 0.06f)));
	MetalCil->AddInstance(FTransform(FRotator(0.f, 0.f, 90.f), FVector(PosGong.X, PosGong.Y, 150.f), FVector(0.4f, 0.4f, 0.08f)));

	// Estante de armas de practica (espadas de madera) en la pared izquierda.
	{
		const float X0 = -250.f;
		const float Y0 = -SA + 30.f;
		Caja(Madera, FVector(X0, Y0 + 20.f, 0.f), FVector(400.f, 40.f, 20.f));
		Caja(Madera, FVector(X0, Y0 + 10.f, 150.f), FVector(400.f, 20.f, 12.f));
		for (int32 k = 0; k < 6; ++k)
		{
			Caja(MaderaClara, FVector(X0 - 160.f + k * 64.f, Y0 + 26.f, 20.f), FVector(6.f, 6.f, 175.f));
		}
	}

	// ---------- Puerta de salida (pared -X), por dentro ----------
	const float XP = -SL;
	Caja(Madera, FVector(XP + 10.f, -(AnchoPuerta * 0.5f + 14.f), 0.f), FVector(20.f, 28.f, AltoPuerta + 20.f));
	Caja(Madera, FVector(XP + 10.f, (AnchoPuerta * 0.5f + 14.f), 0.f), FVector(20.f, 28.f, AltoPuerta + 20.f));
	Caja(Madera, FVector(XP + 12.f, 0.f, AltoPuerta), FVector(24.f, AnchoPuerta + 90.f, 26.f));
	for (int32 i = 0; i < 4; ++i)
	{
		Caja(MaderaClara, FVector(XP - 8.f, -AnchoPuerta * 0.5f + 32.5f + i * 65.f, 0.f), FVector(8.f, 63.f, AltoPuerta));
	}
	for (const float Z : { 60.f, AltoPuerta - 80.f })
	{
		Caja(Metal, FVector(XP - 2.f, 0.f, Z), FVector(4.f, AnchoPuerta - 10.f, 12.f));
	}
	MetalCil->AddInstance(FTransform(FRotator::ZeroRotator, FVector(XP + 2.f, 70.f, 145.f), FVector(0.08f, 0.08f, 0.3f)));
	Caja(Rojo, PosSalida + FVector(-20.f, 0.f, 0.f), FVector(220.f, 300.f, 2.f));        // tapete

	// ---------- Techo: vigas y faroles de papel ----------
	for (float X = -SL + 200.f; X < SL; X += 400.f)
	{
		Caja(Madera, FVector(X, 0.f, SH - 50.f), FVector(36.f, Ancho, 50.f));
	}
	Caja(Madera, FVector(0.f, 0.f, SH - 34.f), FVector(Largo, 30.f, 34.f));
	for (int32 i = 0; i < Luces.Num(); ++i)
	{
		const FVector P((i % 3 - 1) * 800.f + 150.f, (i < 3 ? -1.f : 1.f) * 420.f, SH - 220.f);
		Lampara->AddInstance(FTransform(FRotator::ZeroRotator, P, FVector(0.6f, 0.6f, 0.8f)));
		Caja(Madera, P + FVector(0.f, 0.f, 40.f), FVector(50.f, 50.f, 8.f));
		Caja(Madera, P - FVector(0.f, 0.f, 48.f), FVector(50.f, 50.f, 8.f));
		Caja(Metal, P + FVector(0.f, 0.f, 48.f), FVector(3.f, 3.f, SH - P.Z - 98.f));
		Luces[i]->SetRelativeLocation(P - FVector(0.f, 0.f, 60.f));
	}

	// ---------- Carteles ----------
	Carteles[0]->SetRelativeLocation(FVector(SL - 40.f, 0.f, SH - 70.f));
	Carteles[0]->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
	Carteles[1]->SetRelativeLocation(FVector(XP + 30.f, 0.f, AltoPuerta + 60.f));
	Carteles[1]->SetRelativeRotation(FRotator(0.f, 0.f, 0.f));
	Carteles[2]->SetRelativeLocation(PosGong + FVector(-30.f, 0.f, 330.f));
	Carteles[2]->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
}

void ASalaEntrenamiento::BeginPlay()
{
	Super::BeginPlay();
	Distrito::FKit Dojo(this);
	if(Dojo.Preparar({TEXT("F9Octava"),TEXT("F9Turbina"),TEXT("F9Costilla"),TEXT("F9Diana"),TEXT("F9Letrero"),TEXT("F9Techo")}))
	{
		Tatami->SetHiddenInGame(true);
		Lampara->SetHiddenInGame(true);
		Dojo.Poner(TEXT("F9Octava"),FVector::ZeroVector);
		Dojo.Poner(TEXT("F9Diana"),FVector(SL-88,0,258),0,FVector(.68));
		Dojo.Poner(TEXT("F9Letrero"),FVector(SL-164,0,530),0,FVector(1,1.64,.85));
		Carteles[0]->SetWorldSize(49.f);
		Carteles[0]->SetRelativeLocation(FVector(SL-195,0,530));
		for(int32 K=0;K<6;++K)
		{
			const float X=-1165.f+466.f*K;
			Dojo.Poner(TEXT("F9Techo"),FVector(X,0,0),0,FVector(.94,.91,1.16));
			for(int32 S : {-1,1}) Dojo.Poner(TEXT("F9Turbina"),FVector(X,S*1176,0),S*90,FVector(1,.96,1));
		}
		for(int32 S : {-1,1})
		{
			Forja::Limite(this,FVector(0,S*1139,329),FVector(2798,126,658));
			for(float Y : {546.f,1007.f}) Dojo.Poner(TEXT("F9Turbina"),FVector(1375,S*Y,0),0,FVector(.77,.96,1));
			Forja::Luz(this,FVector(985,S*394,361),FLinearColor(1,.34f,.09f),95,650);
			Forja::Luz(this,FVector(0,S*778,342),FLinearColor(.22f,.68f,1),123,714);
		}
		for(float X : {-996.f,-460.f,460.f,996.f})
			Dojo.Poner(TEXT("F9Costilla"),FVector(X,0,0),0,FVector(1,.91,1.16));
		Dojo.Montar();
		for(int32 Indice=0;Indice<Luces.Num();++Indice)
		{
			auto* LuzSala=Luces[Indice].Get();
			LuzSala->SetCastShadows(false);
			LuzSala->SetIntensity(Indice<3 ? 80.f : 65.f);
			LuzSala->SetLightColor(Indice<3 ? FLinearColor(1.f,.67f,.42f) : FLinearColor(.54f,.78f,1.f));
			LuzSala->SetSourceRadius(53.f);
		}
	}
	Orbital::Tinte(Paredes,FLinearColor(.115f,.155f,.21f));
	Orbital::Tinte(Tatami,FLinearColor(.21f,.32f,.25f));
	Orbital::Tinte(Rojo,FLinearColor(.57f,.038f,.028f));
	Orbital::FLote Anillo(this,TEXT("Oro"),FLinearColor(.9f,.49f,.15f),.18f);
	for(float Radio : {145.f,157.f,455.f,465.f}) Anillo.Orbita(FVector(0,0,4.45),Radio,Radio,4);
	for(int32 I=0;I<8;++I)
	{
		const float A=I*PI/4;
		Anillo.Pieza(FVector(118*FMath::Cos(A),118*FMath::Sin(A),4.45),FVector(25,25,.5),FRotator(0,45+45*I,0));
	}
	Anillo.Terminar();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	int32 TurnoVeta=0;
	for (const FVector& P : PuestosEntrenamiento)
	{
		const int32 TipoVeta=TurnoVeta++%3;
		UClass* ClaseVeta=TipoVeta==1 ? AFundidorVeta::StaticClass() : TipoVeta==2 ? APolillaVeta::StaticClass() : AMonstruoPrueba::StaticClass();
		if (AMonstruoPrueba* M = GetWorld()->SpawnActor<AMonstruoPrueba>(ClaseVeta,
			GetActorTransform().TransformPosition(P + FVector(0.f, 0.f, 20.f)), GetActorRotation() + FRotator(0.f, 180.f, 0.f), Params))
		{
			Monstruos.Add(M);
		}
	}
}

void ASalaEntrenamiento::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bRotulosEnIngles != IdiomaJE::Ingles())
	{
		bRotulosEnIngles = IdiomaJE::Ingles();
		Carteles[0]->SetText(IdiomaJE::Texto(TEXT("SALA DE ENTRENAMIENTO")));
		Carteles[1]->SetText(IdiomaJE::Texto(TEXT("A LA TIENDA")));
		Carteles[2]->SetText(IdiomaJE::Texto(TEXT("GONG: monstruos nuevos")));
	}
	// Los monstruos se quedan dentro de la sala (al empujarlos o perseguirte no atraviesan las paredes).
	const FTransform T = GetActorTransform();
	for (const TWeakObjectPtr<AMonstruoPrueba>& M : Monstruos)
	{
		if (!M.IsValid())
		{
			continue;
		}
		FVector L = T.InverseTransformPosition(M->GetActorLocation());
		const FVector Antes = L;
		L.X = FMath::Clamp(L.X, -SL + 120.f, SL - 160.f);
		L.Y = FMath::Clamp(L.Y, -SA + 120.f, SA - 120.f);
		if (!L.Equals(Antes, 0.1f))
		{
			M->SetActorLocation(T.TransformPosition(L));
		}
	}
}

void ASalaEntrenamiento::ReiniciarMonstruos()
{
	for (int32 i = 0; i < Monstruos.Num(); ++i)
	{
		if (Monstruos[i].IsValid())
		{
			Monstruos[i]->Destroy();
		}
	}
	Monstruos.Reset();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	int32 TurnoVeta=0;
	for (const FVector& P : PuestosEntrenamiento)
	{
		const int32 TipoVeta=TurnoVeta++%3;
		UClass* ClaseVeta=TipoVeta==1 ? AFundidorVeta::StaticClass() : TipoVeta==2 ? APolillaVeta::StaticClass() : AMonstruoPrueba::StaticClass();
		if (AMonstruoPrueba* M = GetWorld()->SpawnActor<AMonstruoPrueba>(ClaseVeta,
			GetActorTransform().TransformPosition(P + FVector(0.f, 0.f, 20.f)), GetActorRotation() + FRotator(0.f, 180.f, 0.f), Params))
		{
			Monstruos.Add(M);
		}
	}
}

FVector ASalaEntrenamiento::PosicionSalida() const
{
	return GetActorTransform().TransformPosition(PosSalida);
}

FVector ASalaEntrenamiento::PosicionGong() const
{
	return GetActorTransform().TransformPosition(PosGong + FVector(-80.f, 0.f, 0.f));
}

FVector ASalaEntrenamiento::PuntoLlegada() const
{
	return GetActorTransform().TransformPosition(PosSalida + FVector(400.f, 0.f, 100.f));
}

FRotator ASalaEntrenamiento::GiroLlegada() const
{
	return FRotator(0.f, GetActorRotation().Yaw, 0.f);
}
