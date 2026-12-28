#include "CocinaViva.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "TimerManager.h"

#include "AudioJE.h"
#include "IdiomaJE.h"
#include "Components/BoxComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/TextRenderComponent.h"
#include "KitFilo.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"

namespace
{
	// Coordenadas de la nave-tienda. +X se aleja de quien cocina, +Y es su derecha.
	const FVector Tabla(1194,-1570,102.5), Jarra(1212,-2350,132), Hornilla(1202,-1896,107), Olla(1202,-1896,111);
	const FVector PlatoFogon(1186,-1936,107), PlatoBarra(1186,-2306,102.5);
	const FQuat HaciaCocinero=FRotator(0,90,0).Quaternion();
	UStaticMesh* Malla(const FString& N) { return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Nave/Cocina/SM_C_%s.SM_C_%s"),*N,*N)); }
	// 0 hongo, 1 huevo, 2 brasa
	int32 Ingrediente(int32 Plato) { return Plato==1 || Plato==5 ? 1 : Plato==3 || Plato==6 ? 2 : 0; }
	int32 Vaso(int32 Plato) { return Plato==2 ? 0 : Plato; }
	float Rampa(float T,float A,float B) { return FMath::SmoothStep(A,B,T); }
	float Brote(float K) { return K<=0 ? 0.f : K>=1 ? 1.f : 1.f-FMath::Pow(1.f-K,3.f)*FMath::Cos(K*7.f); }
	const TCHAR* NombreIng[]={TEXT("Hongo"),TEXT("Huevo"),TEXT("Brasa")};
}

ACocinaViva::ACocinaViva()
{
	PrimaryActorTick.bCanEverTick=true;
	// Después de la animación: los utensilios y el plato siguen a la mano del mismo cuadro.
	PrimaryActorTick.TickGroup=TG_PostUpdateWork;
	auto* R=CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	R->SetMobility(EComponentMobility::Movable);
	SetRootComponent(R);
}

UStaticMesh* ACocinaViva::Comida(int32 Plato) { return Malla(FString::Printf(TEXT("Plato%d"),Vaso(Plato))); }

UStaticMeshComponent* ACocinaViva::Pieza(const TCHAR* Nombre,UMaterialInterface* Material)
{
	auto* C=NewObject<UStaticMeshComponent>(this);
	C->SetupAttachment(GetRootComponent());
	C->SetStaticMesh(Nombre[0]=='/' ? LoadObject<UStaticMesh>(nullptr,Nombre) : Malla(Nombre));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	if(Material) { C->SetMaterial(0,Material); C->SetCastShadow(false); }
	C->SetVisibility(false);
	C->RegisterComponent();
	return C;
}

void ACocinaViva::BeginPlay()
{
	Super::BeginPlay();
	// El volumen afecta a la cámara que cruza el umbral, nunca a la sala de clientes.
	auto* Sala=NewObject<UBoxComponent>(this);
	Sala->SetupAttachment(GetRootComponent());
	Sala->InitBoxExtent(FVector(720,665,260));
	Sala->SetRelativeLocation(FVector(585,-2040,235));
	Sala->SetCollisionResponseToAllChannels(ECR_Ignore);
	Sala->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Sala->SetGenerateOverlapEvents(false);
	Sala->SetCanEverAffectNavigation(false);
	Sala->SetHiddenInGame(true);
	Sala->RegisterComponent();
	auto* Ambiente=NewObject<UPostProcessComponent>(this);
	Ambiente->SetupAttachment(Sala);
	Ambiente->bUnbound=false;
	Ambiente->Priority=18.f;
	Ambiente->BlendWeight=.42f;
	Ambiente->BlendRadius=175.f;
	auto& Lab=Ambiente->Settings;
	Lab.bOverride_AutoExposureBias=true;
	Lab.AutoExposureBias=-1.35f;
	Lab.bOverride_SceneColorTint=true;
	Lab.SceneColorTint=FLinearColor(.54f,.83f,.74f);
	Lab.bOverride_ColorGainShadows=true;
	Lab.ColorGainShadows=FVector4(.68,.94,1,.83);
	Lab.bOverride_VignetteIntensity=true;
	Lab.VignetteIntensity=.48f;
	Ambiente->RegisterComponent();
	auto Decorar=[this](const TCHAR* Nombre,FVector Pos,float Giro,float Escala)
	{
		auto* Objeto=Pieza(Nombre);
		Objeto->SetRelativeTransform(FTransform(FRotator(0,Giro,0),Pos,FVector(Escala)));
		Objeto->SetVisibility(true);
		return Objeto;
	};
	Decorar(TEXT("Acceso"),FVector(585,-1203,391),0,.90f);
	auto* Placa=NewObject<UTextRenderComponent>(this);
	Placa->SetupAttachment(GetRootComponent());
	Placa->SetRelativeLocationAndRotation(FVector(585,-1196,391),FRotator(0,90,0));
	Placa->SetHorizontalAlignment(EHTA_Center);
	Placa->SetVerticalAlignment(EVRTA_TextCenter);
	Placa->SetText(FText::FromString(IdiomaJE::Ingles()?TEXT("STAFF ONLY"):TEXT("SOLO PERSONAL")));
	Placa->SetTextRenderColor(FColor(255,172,87));
	Placa->SetWorldSize(16);
	Placa->RegisterComponent();
	for(int I=0;I<2;++I)
	{
		const FVector P(1211,I?-1754:-2166,102.6);
		Decorar(TEXT("Incubadora"),P,90,.88f);
		Decorar(TEXT("Cultivo"),P+FVector(-13,I?65:-65,0),I?113:65,I?.93f:.76f);
		auto& Cuba=Cubas.AddDefaulted_GetRef();
		Cuba.Centro=P+FVector(0,0,74);
		Cuba.Aire=Decorar(TEXT("Esporas"),P+FVector(0,0,37),90,.84f);
		auto* C=Decorar(I?TEXT("/Game/Distrito/Forja/SM_D_F9SiroFundidor.SM_D_F9SiroFundidor"):
			TEXT("/Game/Distrito/Forja/SM_D_F9SiroPolilla.SM_D_F9SiroPolilla"),Cuba.Centro,180,1);
		Cuba.Muestra=C;
		if(UStaticMesh* Modelo=C->GetStaticMesh())
		{
			const FBoxSphereBounds B=Modelo->GetBounds();
			const double Tam=25./FMath::Max(0.01,B.BoxExtent.Size2D());
			const FQuat R=FRotator(I?-12:8,160,I?-16:10).Quaternion();
			C->SetRelativeTransform(FTransform(R,Cuba.Centro-R.RotateVector(B.Origin*Tam),FVector(Tam)));
		}
		auto* Luz=NewObject<UPointLightComponent>(this);
		Luz->SetupAttachment(GetRootComponent());
		Luz->SetRelativeLocation(P+FVector(-19,0,41));
		Luz->SetIntensityUnits(ELightUnits::Candelas);
		Luz->SetLightColor(I?FLinearColor(.66f,.035f,.48f):FLinearColor(.015f,1.f,.57f));
		Luz->SetAttenuationRadius(230);
		Luz->SetCastShadows(false);
		Luz->SetIntensity(2.3f);
		Luz->RegisterComponent();
		// Luces de lectura: alcance corto para no lavar el fondo de las cubas.
		auto* Lector=NewObject<UPointLightComponent>(this);
		Lector->SetupAttachment(GetRootComponent());
		Lector->SetRelativeLocation(FVector(1195,I?-1570:-2350,236));
		Lector->SetIntensityUnits(ELightUnits::Candelas);
		Lector->SetLightColor(FLinearColor(.68f,1.f,.93f));
		Lector->SetAttenuationRadius(145);
		Lector->SetCastShadows(false);
		Lector->SetIntensity(4.5f);
		Lector->RegisterComponent();
	}
	for(const TCHAR* N:{TEXT("Tabla"),TEXT("Cuchillo"),TEXT("Parrilla"),TEXT("Olla"),TEXT("Sarten"),TEXT("Cuchara"),TEXT("Espatula"),TEXT("Jarra"),TEXT("Tapa"),TEXT("Aspas"),
		TEXT("Hongo"),TEXT("Huevo"),TEXT("Brasa"),TEXT("Caldo"),TEXT("Revuelto"),TEXT("Asado"),TEXT("Jugo0"),TEXT("Jugo1"),TEXT("Jugo3")}) Cosas.Add(N,Pieza(N));
	auto* Vapor=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Nave/Cocina/M_Vapor.M_Vapor"));
	for(int I=0;I<6;++I) Trozos.Add(Pieza(TEXT("TrozoHongo")));
	for(int I=0;I<10;++I) Llamas.Add(Pieza(TEXT("/Engine/BasicShapes/Cone.Cone"),Vapor));
	for(int I=0;I<22;++I) Nubes.Add(Pieza(TEXT("/Engine/BasicShapes/Sphere.Sphere"),Vapor));
	for(int I=0;I<8;++I) Burbujas.Add(Pieza(TEXT("/Engine/BasicShapes/Sphere.Sphere"),Vapor));
	Vivas.SetNum(Nubes.Num());
	// Ingredientes a la vista en las bandejas: hongos, huevos y brasas de verdad.
	for(int Est=0;Est<2;++Est) for(int S:{-1,1}) for(int N=0;N<6;++N)
	{
		const int Tipo=Est ? N/2 : S<0 ? 0 : N<3 ? 1 : 2;
		auto* C=Pieza(NombreIng[Tipo]);
		const float Tam=.72f+.12f*((N*5+Est*3+S+1)%3);
		C->SetRelativeTransform(FTransform(FRotator(0,71*N+40*Est,0),FVector(1230-26+21*(N%3)+4*(N/3)-(Est?0:0),(Est?-2350:-1570)+S*78+(N<3?-9:10),Est?102.5:118),FVector(Tam)));
		C->SetVisibility(true);
	}
	Servido=Pieza(TEXT("Plato0"));
	Servido->SetUsingAbsoluteLocation(true);
	Servido->SetUsingAbsoluteRotation(true);
	Resplandor=NewObject<UPointLightComponent>(this);
	Resplandor->SetupAttachment(GetRootComponent());
	Resplandor->SetRelativeLocation(Hornilla+FVector(-34,0,30));
	Resplandor->SetIntensityUnits(ELightUnits::Candelas);
	Resplandor->SetLightColor(FLinearColor(1.f,.46f,.14f));
	Resplandor->SetAttenuationRadius(260);
	Resplandor->SetCastShadows(false);
	Resplandor->SetIntensity(0);
	Resplandor->RegisterComponent();
	UltimoPlato=GetActorTransform().TransformPosition(PlatoFogon);
}

void ACocinaViva::MontarDespiece()
{
	if(auto* Sala=FindComponentByClass<UBoxComponent>())
	{
		Sala->SetBoxExtent(FVector(1220,665,260));
		Sala->SetRelativeLocation(FVector(85,-2040,235));
	}
	auto Colocar=[this](const TCHAR* Nombre,FVector Pos,float Giro,float Escala)
	{
		auto* C=Pieza(Nombre);
		C->SetRelativeTransform(FTransform(FRotator(0,Giro,0),Pos,FVector(Escala)));
		C->SetVisibility(true);
		return C;
	};
	const TCHAR* Fundidor=TEXT("/Game/Distrito/Forja/SM_D_F9SiroFundidor.SM_D_F9SiroFundidor");
	const TCHAR* Polilla=TEXT("/Game/Distrito/Forja/SM_D_F9SiroPolilla.SM_D_F9SiroPolilla");
	for(int S:{-1,1})
	{
		const FVector P(-1040,-2070+S*313,2);
		Colocar(TEXT("Incubadora"),P,-90,1.86f);
		Colocar(TEXT("Cultivo"),FVector(-874,-2070+S*526,116),90*S,1.48f);
		auto& Cuba=Cubas.AddDefaulted_GetRef();
		Cuba.Centro=P+FVector(0,0,156);
		Cuba.Aire=Colocar(TEXT("Esporas"),Cuba.Centro,-90,1.65f);
		auto* C=Colocar(S<0?Fundidor:Polilla,Cuba.Centro,0,1);
		Cuba.Muestra=C;
		if(UStaticMesh* Modelo=C->GetStaticMesh())
		{
			const auto B=Modelo->GetBounds();
			const double Tam=54./FMath::Max(.01,B.BoxExtent.Size2D());
			const FQuat R=FRotator(-13,S*28,S*23).Quaternion();
			C->SetRelativeTransform(FTransform(R,Cuba.Centro-R.RotateVector(B.Origin*Tam),FVector(Tam)));
		}
	}
	auto* Especimen=Colocar(Fundidor,FVector::ZeroVector,0,1);
	if(UStaticMesh* Modelo=Especimen->GetStaticMesh())
	{
		const FQuat R=FRotator(0,90,90).Quaternion();
		const auto B=Modelo->GetBounds().TransformBy(FTransform(R));
		const double Tam=FMath::Min(44./FMath::Max(.01,B.BoxExtent.X),87./FMath::Max(.01,B.BoxExtent.Y));
		Especimen->SetRelativeTransform(FTransform(R,FVector(-678,-2059,105+B.BoxExtent.Z*Tam)-B.Origin*Tam,FVector(Tam)));
	}
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("DespieceQA")))
	{
		for(int I=0;I<=6;++I)
		{
			FTimerHandle H;
			GetWorldTimerManager().SetTimer(H,FTimerDelegate::CreateWeakLambda(this,[this,I]()
			{
				auto* PC=GetWorld()->GetFirstPlayerController();
				if(!PC || !PC->GetPawn()) return;
				if(I==6){ PC->ConsoleCommand(TEXT("quit")); return; }
				if(I%2)
				{
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Sala%d.png"),I),true,false);
					return;
				}
				const FTransform T=GetActorTransform();
				auto W=[T](FVector P){return T.TransformPosition(P);};
				APawn* J=PC->GetPawn();
				const FVector Pos=I==0?FVector(50,-2060,104):I==2?FVector(-394,-1850,104):FVector(-1990,-2420,104);
				const FRotator Rot=T.Rotator()+FRotator(0,I==0?180:I==2?219:19,0);
				J->SetActorLocationAndRotation(W(Pos),Rot,false,nullptr,ETeleportType::TeleportPhysics);
				PC->SetControlRotation(Rot+FRotator(-9,0,0));
				if(I==0)
				{
					const FVector Ruta[]={{430,-2070,104},{-395,-2070,104},{-395,-1780,104},{-879,-1780,104},{-879,-2360,104},{-395,-2360,104},{-395,-2070,104}};
					int Fallos=0;
					for(int K=1;K<(int)UE_ARRAY_COUNT(Ruta);++K)
					{
						FHitResult Hit;
						if(GetWorld()->SweepSingleByChannel(Hit,W(Ruta[K-1]),W(Ruta[K]),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(42,90),FCollisionQueryParams(NAME_None,false,J)))
						{
							++Fallos;
							UE_LOG(LogTemp,Warning,TEXT("DESPIECE tramo=%d %s %s"),K,*GetNameSafe(Hit.GetActor()),*GetNameSafe(Hit.GetComponent()));
						}
					}
					UE_LOG(LogTemp,Display,TEXT("DESPIECE_QA fallos=%d"),Fallos);
				}
			}),6.f+I*2.f,false);
		}
	}
#endif
}

void ACocinaViva::EndPlay(const EEndPlayReason::Type Motivo)
{
	if(Quien.IsValid()) if(auto* K=Quien->FindComponentByClass<UKitFilo>()) K->Trabajo=UKitFilo::FTrabajoManos();
	Super::EndPlay(Motivo);
}

void ACocinaViva::Mostrar(int32 Fase,int32 Plato,ACharacter* Cocinero)
{
	if(Cocinero!=Quien.Get())
	{
		if(Quien.IsValid()) if(auto* K=Quien->FindComponentByClass<UKitFilo>()) K->Trabajo=UKitFilo::FTrabajoManos();
		Quien=Cocinero;
	}
	// Con la fase libre la receta ya es la del siguiente cliente.
	if(Fase) PlatoActual=Plato;
	if(Fase==FaseActual) return;
	// Al cargar una partida a medio cocinar se entra en el estado final de esa fase, sin repetir el gesto.
	T=Antes=FaseActual<0 ? 60.f : 0.f;
	FaseActual=Fase;
	ProximoBucle=0;
	bEnMano=false;
}

void ACocinaViva::Poner(UStaticMeshComponent* C,const FVector& P,const FRotator& Giro,const FVector& Escala)
{
	C->SetRelativeTransform(FTransform(Giro.Quaternion()*HaciaCocinero,P,Escala));
	C->SetVisibility(true);
}

void ACocinaViva::Nube(const FVector& P,const FVector& V,float Dura,float R0,float R1,float Alfa,const FLinearColor& Color,float Peso)
{
	auto& N=Vivas[SiguienteNube++%Vivas.Num()];
	N.P=P; N.V=V; N.Color=Color; N.T=0; N.Dura=Dura; N.R0=R0; N.R1=R1; N.Alfa=Alfa; N.Peso=Peso;
}

void ACocinaViva::Sonar(const TCHAR* Evento,const FVector& P,float Ganancia)
{
	AudioJE::Mundo(this,FString(TEXT("Cocina_"))+Evento,GetActorTransform().TransformPosition(P),Ganancia);
}

bool ACocinaViva::EnTienda(const ACharacter* C) const
{
	return C && GetActorTransform().InverseTransformPosition(C->GetActorLocation()).SizeSquared()<FMath::Square(3200.);
}

void ACocinaViva::Manos(float Dt,bool bDer,const FVector& Der,const FVector& DedosDer,bool bIzq,const FVector& Izq,const FVector& DedosIzq)
{
	auto* C=Quien.Get();
	auto* K=C ? C->FindComponentByClass<UKitFilo>() : nullptr;
	if(!K) return;
	auto& M=K->Trabajo;
	const auto& Nave=GetActorTransform();
	const bool bQuieto=C->GetVelocity().Size2D()<90 && !K->EstaMuerto() && !K->ManosOcupadas();
	const bool bUso[]={bIzq,bDer};
	const FVector* Punto[]={&Izq,&Der};
	const FVector* Dedos[]={&DedosIzq,&DedosDer};
	for(int I=0;I<2;++I)
	{
		float Meta=0;
		if(bUso[I] && bQuieto)
		{
			const FVector P=Nave.TransformPosition(*Punto[I]);
			const FVector Hombro=C->GetMesh()->GetSocketLocation(I ? TEXT("upperarm_r") : TEXT("upperarm_l"));
			const FVector Hacia=(P-C->GetActorLocation()).GetSafeNormal2D();
			// Solo se ven las manos en la faena si el brazo llega. Los pasos y las teclas no cambian.
			if(FVector::Dist(P,Hombro)<84 && (Hacia|C->GetActorForwardVector())>.1)
			{
				Meta=1;
				// Entrar desde el sitio exacto evita que la mano cruce el cuerpo desde el uso anterior.
				M.Punto[I]=M.Peso[I]<.02f || M.bLocal[I] ? P : FMath::VInterpTo(M.Punto[I],P,Dt,26);
				M.Dedos[I]=Nave.TransformVectorNoScale(*Dedos[I]).GetSafeNormal();
				M.bLocal[I]=false;
			}
		}
		if(I==0 && bEnMano) continue;
		M.Peso[I]=FMath::FInterpConstantTo(M.Peso[I],Meta,Dt,Meta>0 ? 7.f : 4.5f);
	}
	if(!M.bPlato) M.bActivo=M.Peso[0]>.05f || M.Peso[1]>.05f;
}

void ACocinaViva::Acomodar(float Dt)
{
	// Quien cocina se arrima medio paso a la izquierda del utensilio y la cámara se asoma por el otro hombro
	// para ver las manos. Caminar o mirar hacia otro lado la devuelve a su sitio.
	auto* C=Quien.Get();
	float Meta=0;
	if(C && C->IsLocallyControlled() && FaseActual && (FaseActual!=3 || T<.95f))
	{
		const FVector Util=FaseActual==1 && T<1.7f ? Tabla : PlatoActual<4 ? Jarra : Olla;
		const auto& Nave=GetActorTransform();
		const FVector Aqui=Nave.InverseTransformPosition(C->GetActorLocation());
		const FVector Falta=(FVector(1129,Util.Y-43,Aqui.Z)-Aqui)*FVector(1,1,0);
		const auto* K=C->FindComponentByClass<UKitFilo>();
		const bool bLibre=C->GetLastMovementInputVector().SizeSquared()<.01f || (Vista>.01f && C->GetVelocity().Size2D()<140);
		if(Falta.Size()<115 && Aqui.X>1000 && K && !K->EstaMuerto() && bLibre)
		{
			const FVector Centro=Nave.TransformPosition(Util+FVector(-18,-14,14));
			if((C->GetControlRotation().Vector()|(Centro-C->GetActorLocation()).GetSafeNormal2D())>.35f)
			{
				Meta=1;
				FVector Ver=Nave.TransformPosition(Util+FVector(-168,92,112));
				FHitResult Pared;
				FCollisionQueryParams Sin(SCENE_QUERY_STAT(VistaCocina),false,C);
				if(GetWorld()->SweepSingleByChannel(Pared,Centro+FVector(0,0,70),Ver,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(14),Sin)) Ver=Pared.Location;
				const FTransform Nueva((Centro-Ver).Rotation(),Ver);
				if(Vista<.02f) VistaCocina=Nueva; else VistaCocina.Blend(VistaCocina,Nueva,1-FMath::Exp(-6*Dt));
			}
			const bool bGesto=(FaseActual==1 && T<1.2f) || FaseActual==2 || FaseActual==5;
			const float Lejos=Falta.Size();
			if(bGesto && Lejos>7) C->AddMovementInput(Nave.TransformVectorNoScale(Falta/Lejos),FMath::Clamp(Lejos/70,.12f,.5f));
		}
	}
	Vista=FMath::FInterpTo(Vista,Meta,Dt,Meta>0 ? 3.f : 6.f);
	if(!Ojo.IsValid() && C && C->IsLocallyControlled()) Ojo=C->FindComponentByClass<UCameraComponent>();
	if(Ojo.IsValid() && Ojo->GetAttachParent() && (Vista>.002f || !Ojo->GetRelativeLocation().IsNearlyZero()))
	{
		FTransform Mezcla=FTransform::Identity;
		if(Vista>.002f)
		{
			const FTransform Brazo=Ojo->GetAttachParent()->GetSocketTransform(Ojo->GetAttachSocketName());
			FTransform Mundo;
			Mundo.Blend(Brazo,VistaCocina,FMath::SmoothStep(0.f,1.f,Vista));
			Mezcla=Mundo.GetRelativeTransform(Brazo);
		}
		Ojo->SetRelativeLocationAndRotation(Mezcla.GetLocation(),Mezcla.GetRotation());
	}
}

void ACocinaViva::Tick(float Dt)
{
	Super::Tick(Dt);
	for(int I=0;I<Cubas.Num();++I)
	{
		const auto& Cuba=Cubas[I];
		if(!Cuba.Aire->WasRecentlyRendered(.3f) && !Cuba.Muestra->WasRecentlyRendered(.3f)) continue;
		const float TiempoCuba=GetWorld()->GetTimeSeconds()+I*2.6f;
		const float Ciclo=FMath::Frac(TiempoCuba*.32f);
		Cuba.Aire->SetRelativeLocation(Cuba.Centro+FVector(0,0,-44+32*Ciclo));
		if(UStaticMesh* Modelo=Cuba.Muestra->GetStaticMesh())
		{
			const FVector Centro=Cuba.Centro+FVector(0,0,3.2*FMath::Sin(TiempoCuba*1.7f));
			Cuba.Muestra->SetRelativeLocation(Centro-Cuba.Muestra->GetRelativeTransform().TransformVector(Modelo->GetBounds().Origin));
		}
	}
	if(FaseActual<0) return;
	Antes=T;
	T+=Dt;
	Reloj+=Dt;
	const auto* Camara=UGameplayStatics::GetPlayerCameraManager(this,0);
	const bool bCerca=Camara && FVector::DistSquared(Camara->GetCameraLocation(),GetActorTransform().TransformPosition(Hornilla))<FMath::Square(4200.);

	const int32 F=FaseActual, P=PlatoActual, Ing=Ingrediente(P);
	const bool bCaliente=P>=4 && F, bOlla=P==4 && F, bBarra=P<4 && F;
	auto Ver=[&](const TCHAR* N)->UStaticMeshComponent* { return Cosas.FindChecked(N); };
	for(const TCHAR* N:{TEXT("Hongo"),TEXT("Huevo"),TEXT("Brasa"),TEXT("Caldo"),TEXT("Revuelto"),TEXT("Asado"),TEXT("Jugo0"),TEXT("Jugo1"),TEXT("Jugo3"),TEXT("Cuchara"),TEXT("Espatula"),TEXT("Olla"),TEXT("Sarten")}) Ver(N)->SetVisibility(false);
	for(auto& C:Trozos) C->SetVisibility(false);

	bool bDer=false,bIzq=false;
	FVector Der,Izq,DedosDer(.9,-.25,-.35),DedosIzq(.75,.55,-.35);

	// ---- 01 Preparar: cae el ingrediente, seis cortes y los trozos quedan sobre la tabla.
	Poner(Ver(TEXT("Tabla")),Tabla);
	const FVector Encima=Tabla+FVector(0,0,3.2);
	auto LugarTrozo=[&](int I) { return Encima+FVector(2.6*FMath::Sin(I*2.4),11.5-4.3*I,.4+.5*(I%2)); };
	FVector Hoja=Tabla+FVector(-19,22,4.6);
	FRotator GiroHoja(0,0,82);
	if(F==1)
	{
		constexpr float Ritmo=.17f, Primero=.34f;
		const int N=FMath::Clamp(FMath::FloorToInt((T-Primero)/Ritmo)+1,0,6);
		const float Cae=Rampa(T,0,.2f);
		const float Resta=1.f-N/6.f;
		if(Resta>.01f)
		{
			const float Golpe=T<.34f ? .22f*FMath::Sin(PI*FMath::Clamp((T-.18f)/.16f,0.f,1.f)) : 0;
			const FVector Lugar=Encima+FVector(0,-9.5*(1-Resta)-1,34*(1-Cae)*(1-Cae)+(Ing ? 0 : 5));
			Poner(Ver(NombreIng[Ing]),Lugar,Ing ? FRotator::ZeroRotator : FRotator(0,0,-80),FVector(1+Golpe,1,1-Golpe)*FVector(1,FMath::Max(.18f,Ing?Resta:1.f),1)*(Ing?1.f:.55f+.45f*Resta));
		}
		for(int I=0;I<N;++I)
		{
			const float K=FMath::Clamp((T-Primero-I*Ritmo)/.12f,0.f,1.f);
			Trozos[I]->SetStaticMesh(Malla(FString(TEXT("Trozo"))+NombreIng[Ing]));
			Poner(Trozos[I],LugarTrozo(I)+FVector(0,2.5*K,3.5*FMath::Sin(PI*K)),FRotator(-64*K,I*47,0));
		}
		for(int I=0;I<6;++I) if(Al(Primero+I*Ritmo))
		{
			Sonar(TEXT("Cortar"),Tabla,.5f);
			for(int J=0;J<2;++J) Nube(LugarTrozo(I)+FVector(0,0,3),FVector(FMath::FRandRange(-26.f,8.f),FMath::FRandRange(-40.f,40.f),FMath::FRandRange(45.f,80.f)),.34f,.8f,.3f,.9f,
				Ing==0?FLinearColor(.2f,.8f,1.f):Ing==1?FLinearColor(1.f,.72f,.2f):FLinearColor(1.8f,.5f,.1f),-330);
		}
		const float Usa=Rampa(T,.08f,.28f)*(1-Rampa(T,1.38f,1.62f));
		if(Usa>0)
		{
			const float Ciclo=FMath::Frac((T-Primero)/Ritmo+1);
			const float Alto=T<Primero-Ritmo || T>Primero+5*Ritmo ? .8f : FMath::Pow(FMath::Sin(PI*Ciclo),.8f);
			const FVector Corta=Encima+FVector(-18,11.5-4.3*FMath::Clamp((T-Primero)/Ritmo,0.f,5.f),4.4+7.5*Alto);
			Hoja=FMath::Lerp(Hoja,Corta,Usa);
			GiroHoja=FRotator(-11*Alto,0,82*(1-Usa));
			bDer=bIzq=T<1.5f;
			Der=Hoja+FVector(-9,1,3);
			Izq=Encima+FVector(-9,-13-4*(1-Resta),9);
		}
	}
	Poner(Ver(TEXT("Cuchillo")),Hoja,GiroHoja);

	// ---- 02 Licuar.
	const float Bate=bBarra && F==2 ? Rampa(T,.38f,.6f) : 0.f;
	const FVector Tiembla=Bate>0 ? FVector(FMath::Sin(Reloj*71),FMath::Cos(Reloj*63),0)*.55*Bate : FVector::ZeroVector;
	const float Abre=bBarra && F==2 ? 1-Rampa(T,.22f,.42f) : bBarra && F==3 ? Rampa(T,0,.15f)*(1-Rampa(T,.5f,.7f)) : 0.f;
	Poner(Ver(TEXT("Jarra")),Jarra+Tiembla);
	Poner(Ver(TEXT("Tapa")),Jarra+Tiembla+FVector(9*Abre,9*Abre,36.4+15*Abre+(Bate>0?.6*FMath::Abs(FMath::Sin(Reloj*38)):0)),FRotator(0,0,16*Abre));
	Poner(Ver(TEXT("Aspas")),Jarra+Tiembla+FVector(0,0,5.2),FRotator(0,FMath::Fmod(Reloj*2300*Bate,360.f),0));
	if(bBarra)
	{
		auto* Jugo=Ver(Vaso(P)==0?TEXT("Jugo0"):P==1?TEXT("Jugo1"):TEXT("Jugo3"));
		const float Nivel=F==2 ? .16f+.72f*Rampa(T,.45f,1.5f) : F==3 ? .88f*(1-Rampa(T,.02f,.42f)) : 0.f;
		if(Nivel>.02f)
		{
			// La jarra se abre hacia arriba: con poco nivel el líquido ocupa menos.
			const float Radio=FMath::Lerp(.70f,.99f,Nivel);
			Poner(Jugo,Jarra+Tiembla+FVector(0,0,5.1*(1-Nivel)+.2),FRotator(2.2*Bate*FMath::Sin(Reloj*17),FMath::Fmod(Reloj*760*Bate,360.f),2.2*Bate*FMath::Cos(Reloj*15)),
				FVector(Radio,Radio,Nivel*(1+.035f*Bate*FMath::Sin(Reloj*23))));
		}
		if(F==2 && T<1.15f)
		{
			const float Cae=FMath::Square(FMath::Clamp(T/.3f,0.f,1.f));
			const float Queda=1-Rampa(T,.55f,1.1f);
			Poner(Ver(NombreIng[Ing]),Jarra+FVector(3*Bate*FMath::Sin(Reloj*31),3*Bate*FMath::Cos(Reloj*31),FMath::Lerp(62.f,9.f+7*Bate,Cae)),FRotator(Reloj*700*Bate,Reloj*500*Bate,24),FVector(.92f*FMath::Max(.05f,Queda)));
		}
		if(Al(.0001f) && F==2) Sonar(TEXT("Remover"),Jarra,.35f);
		if(F==2 && Al(.42f)) Sonar(TEXT("Licuar"),Jarra,.62f);
		if(F==2 && T<2.9f)
		{
			bDer=bIzq=T>.4f;
			Der=Jarra+Tiembla+FVector(-15,14,18);
			Izq=Jarra+Tiembla+FVector(-15,-14,18);
			DedosDer=FVector(.92,-.36,.12);
			DedosIzq=FVector(.92,.36,.12);
		}
	}

	// ---- Estufa.
	Poner(Ver(TEXT("Parrilla")),Hornilla);
	const float Hervor=bCaliente ? (F==2 ? Rampa(T,.35f,1.1f) : F==4 ? 1.f : F==5 ? 1.25f : F==6 ? .5f : 0.f) : 0.f;
	const bool bSella=F==5 && P==6;
	const float MetaFuego=!bCaliente ? 0.f : F==2 ? 1.f : F==4 ? .8f : F==5 ? (bSella ? 2.1f : 1.25f) : F==6 ? .4f : 0.f;
	Fuego=FMath::FInterpTo(Fuego,MetaFuego,Dt,F==2 && T<.3f ? 14.f : 6.f);
	if(bCaliente && F==2 && Al(.0001f)) Sonar(TEXT("Encender"),Hornilla,.6f);
	FVector Vasija=Olla;
	FRotator GiroVasija=FRotator::ZeroRotator;
	auto* Contenido=Ver(P==4?TEXT("Caldo"):P==5?TEXT("Revuelto"):TEXT("Asado"));
	const float Sirve=F==3 ? Rampa(T,.0f,.26f) : 0.f;
	if(bCaliente && F!=1)
	{
		if(F==2) for(int I=0;I<6;++I)
		{
			// Los trozos saltan de la tabla al fuego.
			const float K=FMath::Clamp((T-.045f*I)/.46f,0.f,1.f);
			if(K>=1) continue;
			Trozos[I]->SetStaticMesh(Malla(FString(TEXT("Trozo"))+NombreIng[Ing]));
			Poner(Trozos[I],FMath::Lerp(LugarTrozo(I),Olla+FVector(0,0,9),FMath::Pow(K,1.15f))+FVector(-10,0,72)*FMath::Sin(PI*K),FRotator(420*K,I*47,260*K));
		}
		const float Entra=F==2 ? Rampa(T,.4f,1.0f) : 1.f;
		FVector Dentro(0,0,P==4 ? FMath::Lerp(4.f,11.5f,Entra) : 1.8f);
		FRotator GiroDentro=FRotator::ZeroRotator;
		FVector Escala(FMath::Lerp(.35f,P==6 ? .95f : 1.f,Entra));
		if(P==4) { Escala=FVector(FMath::Lerp(.9f,.99f,Entra),FMath::Lerp(.9f,.99f,Entra),1); GiroDentro.Yaw=F==5 ? FMath::Fmod(T*430,360.f) : FMath::Fmod(Reloj*26,360.f); }
		else if(P==5 && F==5 && T<1.f)
		{
			// Volteo: la sartén baja, empuja y la tortilla da vuelta y media en el aire.
			const float V=FMath::Clamp((T-.16f)/.66f,0.f,1.f);
			const float Empuje=FMath::Sin(PI*FMath::Clamp(T/.34f,0.f,1.f)), Recibe=FMath::Sin(PI*FMath::Clamp((T-.78f)/.2f,0.f,1.f));
			GiroVasija=FRotator(9*Empuje,0,0);
			Vasija+=FVector(-4*Empuje,0,(T<.14f?-1.5:7)*Empuje-2.4*Recibe);
			Dentro.Z+=62*4*V*(1-V);
			GiroDentro=FRotator(-540*V,0,0);
			Escala*=FVector(1+.12*Recibe,1+.12*Recibe,1-.3*Recibe);
			if(Al(.16f)) Sonar(TEXT("Voltear"),Olla,.6f);
			if(Al(.82f))
			{
				Sonar(TEXT("Freir"),Olla,.62f);
				for(int I=0;I<7;++I) { const float A=I*.9f; Nube(Olla+FVector(10*FMath::Cos(A),10*FMath::Sin(A),7),FVector(46*FMath::Cos(A),46*FMath::Sin(A),75),.4f,1.1f,.4f,.9f,FLinearColor(1.f,.78f,.28f),-330); }
			}
		}
		else if(P==5 && (F==6 || F==5)) GiroDentro.Pitch=180;
		if(P==6)
		{
			GiroDentro.Yaw=-28;
			const float Aprieta=bSella ? FMath::Abs(FMath::Sin(T*PI*.9f)) : 0;
			Escala*=FVector(1+.07*Aprieta,1+.07*Aprieta,1-.17*Aprieta);
		}
		if(P==5 && GiroDentro.Pitch!=0) Dentro.Z+=1.6*(1-FMath::Cos(FMath::DegreesToRadians(GiroDentro.Pitch)))*.5;
		if(Sirve<1 && F==3)
		{
			Dentro=FMath::Lerp(Dentro,PlatoFogon-Vasija+FVector(0,0,4),Sirve)+FVector(0,0,24*FMath::Sin(PI*Sirve));
			Escala*=1-.75f*Sirve;
		}
		Poner(Ver(P==4?TEXT("Olla"):TEXT("Sarten")),Vasija,GiroVasija);
		if(Sirve<1) Poner(Contenido,Vasija+GiroVasija.RotateVector(Dentro),GiroVasija+GiroDentro,Escala);

		// Utensilio: cuchara en la olla, espátula en la sartén. En el volteo manda la mano del mango.
		const bool bVolteo=P==5 && F==5 && T<1.05f;
		if(F!=3 && !bVolteo && (F!=2 || T>.7f))
		{
			const bool bCuchara=P==4;
			const bool bActivo=F==5 || (F==2 && T>.8f);
			const float Vel=F==5 && bCuchara ? 13.f : 4.4f, Radio=!bActivo ? 0.f : bCuchara ? (F==5 ? 7.5f : 5.f) : 5.f;
			FVector Punta=Olla+FVector(bCuchara?-2:-3,bCuchara?0:6,bCuchara?12:6);
			if(bSella) Punta+=FVector(3,-6,9-4.5*FMath::Abs(FMath::Sin(T*PI*.9f)));
			else Punta+=FVector(Radio*FMath::Cos(Reloj*Vel),Radio*FMath::Sin(Reloj*Vel),0);
			const FVector Agarre=Punta+(bCuchara ? FVector(-17.5,0,19.6) : FVector(-17,0,16.6));
			Poner(Ver(bCuchara?TEXT("Cuchara"):TEXT("Espatula")),Agarre);
			bDer=true; Der=Agarre+FVector(-6,2,1); DedosDer=FVector(.8,-.35,-.3);
			if(bCuchara) { bIzq=true; Izq=Olla+FVector(-15,-19,15); DedosIzq=FVector(.8,.5,-.1); }
			else { bIzq=true; Izq=Vasija+FVector(-34,-2,11); DedosIzq=FVector(.95,.2,.1); }
		}
		else if(bVolteo)
		{
			bDer=true; Der=Vasija+GiroVasija.RotateVector(FVector(-34,3,11)); DedosDer=FVector(.95,-.2,.1);
			bIzq=true; Izq=Vasija+GiroVasija.RotateVector(FVector(-27,-5,9)); DedosIzq=FVector(.95,.2,.1);
		}
		if(F==5 && P==4 && Al(.0001f)) Sonar(TEXT("Remover"),Olla,.6f);
		if(bSella && Al(.0001f)) Sonar(TEXT("Sellar"),Olla,.68f);
		if(bSella && FMath::Fmod(T,.09f)<Dt && T<3.6f)
		{
			const float A=FMath::FRandRange(0.f,2*PI);
			Nube(Olla+FVector(12*FMath::Cos(A),12*FMath::Sin(A),7),FVector(38*FMath::Cos(A),38*FMath::Sin(A),FMath::FRandRange(80.f,150.f)),.5f,.9f,.2f,1.f,FLinearColor(3.f,1.f,.2f),-260);
		}
		// Hervor y fritura se repiten mientras dure el fuego.
		if(Hervor>.2f && T>ProximoBucle && T<50)
		{
			Sonar(P==4?TEXT("Hervir"):TEXT("Freir"),Olla,F==6?.24f:.42f);
			ProximoBucle=T+2.3f;
		}
		if(F==6 && Al(.0001f)) Sonar(TEXT("Listo"),Olla,.6f);
	}
	else Poner(Ver(TEXT("Sarten")),Olla);

	// Llamas: corona azul y lenguas naranjas alrededor de la vasija.
	for(int I=0;I<Llamas.Num();++I)
	{
		auto* C=Llamas[I].Get();
		if(Fuego<.03f || !bCerca) { C->SetVisibility(false); continue; }
		const float A=I*2*PI/Llamas.Num()+.2f, Baile=.72f+.2f*FMath::Sin(Reloj*19+I*2.1f)+.14f*FMath::Sin(Reloj*31+I*4.7f);
		const bool bAzul=I%2==0;
		const float Radio=bAzul ? 11.5f : 14.5f, Alto=(bAzul ? 6.f : 9.f)*Baile*FMath::Min(1.8f,.45f+.75f*Fuego);
		C->SetRelativeTransform(FTransform(FRotator(0,0,0),Hornilla+FVector(Radio*FMath::Cos(A),Radio*FMath::Sin(A),1.5+Alto*.5),FVector(.042,.042,Alto/100)));
		const FLinearColor Color=bAzul ? FLinearColor(.12f,.5f,2.4f) : FLinearColor(3.f,.95f,.16f);
		C->SetCustomPrimitiveDataFloat(0,FMath::Min(1.f,Fuego*1.3f)*.9f);
		C->SetCustomPrimitiveDataVector3(1,FVector(Color.R,Color.G,Color.B));
		C->SetVisibility(true);
	}
	Resplandor->SetIntensity(Fuego<.03f ? 0.f : Fuego*(1.1f+.2f*FMath::Sin(Reloj*17)+.14f*FMath::Sin(Reloj*29)));

	// Burbujas del caldo y del batido.
	const bool bHierve=bCaliente && P==4 && Hervor>.25f && F!=3;
	for(int I=0;I<Burbujas.Num();++I)
	{
		auto* C=Burbujas[I].Get();
		if(!bCerca || (!bHierve && Bate<.5f)) { C->SetVisibility(false); continue; }
		const float Vel=(bHierve ? 1.35f : 2.3f)*(1+.23f*(I%3)), Fase=FMath::Frac(Reloj*Vel+I*.37f), Turno=FMath::FloorToFloat(Reloj*Vel+I*.37f);
		const float A=FMath::Frac(Turno*.618f+I*.29f)*2*PI, R=FMath::Frac(Turno*.377f+I*.51f);
		const float Tam=FMath::Sin(PI*FMath::Min(1.f,Fase*1.08f))*(bHierve ? 1.1f+1.7f*R : .6f+.6f*R);
		const FVector Sitio=bHierve ? Olla+FVector(10.5*R*FMath::Cos(A),10.5*R*FMath::Sin(A),12.1+.5*Fase) : Jarra+FVector((8+3*Fase)*FMath::Cos(A),(8+3*Fase)*FMath::Sin(A),9+22*Fase);
		C->SetRelativeTransform(FTransform(FRotator::ZeroRotator,Sitio,FVector(FMath::Max(.001f,Tam)/50)));
		C->SetCustomPrimitiveDataFloat(0,.8f);
		C->SetCustomPrimitiveDataVector3(1,bHierve ? FVector(1.0,.95,.78) : FVector(1,1,1));
		C->SetVisibility(true);
	}

	// ---- Plato: aparece junto a la estación, salta a la mano y viaja con quien cocina.
	auto* C=Quien.Get();
	auto* K=C ? C->FindComponentByClass<UKitFilo>() : nullptr;
	const bool bPlato=F==3;
	if(bPlato)
	{
		if(Servido->GetStaticMesh()!=Comida(P)) Servido->SetStaticMesh(Comida(P));
		const auto& Nave=GetActorTransform();
		const FVector Mesa=Nave.TransformPosition(P<4 ? PlatoBarra : PlatoFogon);
		if(Al(.0001f)) Sonar(TEXT("Emplatar"),P<4 ? PlatoBarra : PlatoFogon,.6f);
		if(Al(.3f)) Sonar(TEXT("Listo"),P<4 ? PlatoBarra : PlatoFogon,.5f);
		const bool bCarga=K && EnTienda(C) && !K->EstaMuerto();
		const float Vuelo=bCarga ? Rampa(T,.55f,.95f) : 0.f;
		bEnMano=Vuelo>0;
		FVector Lugar=Mesa;
		float Yaw=Nave.Rotator().Yaw+90;
		FRotator Inclina=FRotator::ZeroRotator;
		if(K)
		{
			auto& M=K->Trabajo;
			M.bPlato=bEnMano;
			M.bActivo=M.bActivo || bEnMano;
			if(bEnMano)
			{
				// Bandeja a la altura del pecho, con la palma hacia arriba.
				M.bLocal[0]=true;
				M.Punto[0]=FVector(27,32,K->ManosOcupadas()?134:117);
				M.Dedos[0]=FVector(-.22,.95,.12);
				M.Peso[0]=FMath::FInterpConstantTo(M.Peso[0],1,Dt,5);
				const FVector Palma=C->GetMesh()->GetSocketLocation(TEXT("middle_01_l"));
				const FVector Vel=C->GetActorRotation().UnrotateVector(C->GetVelocity());
				Inclina=FRotator(FMath::Clamp(Vel.X*.010,-7.,7.)+1.2*FMath::Sin(Reloj*7)*FMath::Min(1.,Vel.Size2D()/300),0,FMath::Clamp(Vel.Y*.012,-7.,7.));
				Lugar=FMath::Lerp(Mesa,Palma+FVector(0,0,3.2),Vuelo)+FVector(0,0,26*FMath::Sin(PI*Vuelo));
				Yaw=FMath::Lerp(Yaw,C->GetActorRotation().Yaw+90,Vuelo);
				Inclina=(FRotator(0,C->GetActorRotation().Yaw,0).Quaternion()*Inclina.Quaternion()*FRotator(0,90,0).Quaternion()).Rotator();
			}
		}
		Servido->SetWorldLocationAndRotation(Lugar,bEnMano && Vuelo>=1 ? Inclina : FRotator(0,Yaw,0));
		Servido->SetWorldScale3D(FVector(FMath::Max(.01f,Brote(FMath::Clamp((T-.12f)/.32f,0.f,1.f)))));
		Servido->SetVisibility(T>.12f);
		UltimoPlato=Lugar;
		// Los platos calientes humean también de camino a la caja.
		if(P>=4 && bCerca && FMath::Fmod(Reloj,.42f)<Dt) Nube(Nave.InverseTransformPosition(Lugar)+FVector(FMath::FRandRange(-5.f,5.f),FMath::FRandRange(-5.f,5.f),9),FVector(0,0,19),1.3f,3,9,.20f,FLinearColor(.8f,.84f,.88f));
	}
	else
	{
		Servido->SetVisibility(false);
		if(K && K->Trabajo.bPlato) { K->Trabajo.bPlato=false; }
	}
	Manos(Dt,bDer,Der,DedosDer,bIzq,Izq,DedosIzq);
	Acomodar(Dt);

	// ---- Vapor.
	if(Hervor>0 && bCerca)
	{
		RestoVapor+=Dt*(4.f+5.f*Hervor);
		while(RestoVapor>1)
		{
			RestoVapor-=1;
			const float A=FMath::FRandRange(0.f,2*PI), R=FMath::FRandRange(0.f,9.f);
			Nube(Olla+FVector(R*FMath::Cos(A),R*FMath::Sin(A),P==4?16:8),FVector(FMath::FRandRange(-4.f,9.f),FMath::FRandRange(-6.f,6.f),FMath::FRandRange(34.f,52.f)),FMath::FRandRange(1.f,1.6f),4.5f,FMath::FRandRange(12.f,19.f),.13f+.12f*Hervor,
				bSella ? FLinearColor(.42f,.38f,.36f) : FLinearColor(.80f,.85f,.90f));
		}
	}
	for(int I=0;I<Vivas.Num();++I)
	{
		auto& N=Vivas[I];
		auto* M=Nubes[I].Get();
		if(N.T>=N.Dura || !bCerca) { if(M->IsVisible()) M->SetVisibility(false); continue; }
		N.T+=Dt;
		N.V.Z+=N.Peso*Dt;
		N.P+=N.V*Dt;
		const float U=FMath::Min(1.f,N.T/N.Dura);
		M->SetRelativeTransform(FTransform(FRotator::ZeroRotator,N.P,FVector(FMath::Lerp(N.R0,N.R1,FMath::Sqrt(U))/50)));
		M->SetCustomPrimitiveDataFloat(0,N.Alfa*FMath::Min(1.f,U*6)*(1-U));
		M->SetCustomPrimitiveDataVector3(1,FVector(N.Color.R,N.Color.G,N.Color.B));
		M->SetVisibility(true);
	}
}
