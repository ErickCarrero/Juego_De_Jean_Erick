#include "EspejoJE.h"
#include "InterfazJE.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PlanarReflectionComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/UObjectIterator.h"

namespace
{
	// Lado del plano con escala 1: FPlanarReflectionSceneProxy usa 2000 cm a cada lado.
	constexpr double LadoBase=4000.;
	// El motor recorta la segunda pasada justo en el plano. A ras de la superficie, el redondeo dejaba pasar el propio
	// piso en unas poses de cámara y no en otras: tapaba todo el reflejo.
	constexpr double Despegue=.5;
	// Lo que no sobresale de aquí (piso, rayas pintadas) no se refleja.
	constexpr double GrosorEspejo=6.;
}

AEspejoJE::AEspejoJE()
{
	PrimaryActorTick.bCanEverTick=true;
	PrimaryActorTick.TickInterval=.15f;
	Reflejo=CreateDefaultSubobject<UPlanarReflectionComponent>(TEXT("Reflejo"));
	SetRootComponent(Reflejo);
	Reflejo->SetMobility(EComponentMobility::Movable);
	Reflejo->SetVisibility(false);
	Reflejo->bCaptureEveryFrame=false;
	Reflejo->bCaptureOnMovement=false;
}

AEspejoJE* AEspejoJE::Crear(AActor* Dueno,FVector Centro,FVector2D Medida,float Alto,float Alcance,float Ondas)
{
	UWorld* Mundo=Dueno?Dueno->GetWorld():nullptr;
	if(!Mundo || Mundo->GetNetMode()==NM_DedicatedServer || FParse::Param(FCommandLine::Get(),TEXT("SinEspejos"))) return nullptr;
	const FTransform Marco(FQuat::Identity,Centro+FVector(0,0,Despegue),FVector(Medida.X/LadoBase,Medida.Y/LadoBase,1.));
	FActorSpawnParameters Params;
	Params.Owner=Dueno;
	Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto* E=Mundo->SpawnActor<AEspejoJE>(StaticClass(),Marco*Dueno->GetActorTransform(),Params);
	if(!E) return nullptr;
	E->Media=Medida*.5;
	E->AltoZona=Alto;
	auto* R=E->Reflejo.Get();
	R->NormalDistortionStrength=Ondas;
	R->PrefilterRoughness=.035f;
	R->PrefilterRoughnessDistance=6000.f;
	R->ScreenPercentage=40;
	R->DistanceFromPlaneFadeoutStart=12.f;
	R->DistanceFromPlaneFadeoutEnd=40.f;
	R->AngleFromPlaneFadeStart=18.f;
	R->AngleFromPlaneFadeEnd=32.f;
	R->MaxViewDistanceOverride=Alcance;
	// La segunda pasada solo necesita formas, color y luces.
	R->ShowFlags.SetAmbientOcclusion(false);
	R->ShowFlags.SetContactShadows(false);
	R->ShowFlags.SetVolumetricFog(false);
	R->ShowFlags.SetScreenSpaceReflections(false);
	R->ShowFlags.SetParticles(false);
	// Medio milisegundo que no se ve: el cielo de la tienda es una malla y la gruta no lo tiene.
	R->ShowFlags.SetAtmosphere(false);
	R->MarkRenderStateDirty();
	UE_LOG(LogTemp,Display,TEXT("ESPEJO_LISTO %s centro=%s"),*Dueno->GetName(),*E->GetActorLocation().ToString());
	return E;
}

void AEspejoJE::QuitarPlanos()
{
	Reflejo->HiddenComponents.Reset();
	const double Techo=GetActorLocation().Z+GrosorEspejo;
	for(TObjectIterator<UStaticMeshComponent> It;It;++It)
		if(It->GetWorld()==GetWorld() && It->IsRegistered() && It->Bounds.GetBox().Max.Z<Techo)
			Reflejo->HiddenComponents.Add(*It);
}

void AEspejoJE::Activar(bool Si)
{
	if(bActivo==Si) return;
	bActivo=Si;
	if(Si) QuitarPlanos();
	Reflejo->bCaptureEveryFrame=Si;
	Reflejo->SetVisibility(Si);
	UE_LOG(LogTemp,Display,TEXT("ESPEJO activo=%d %s"),Si,*GetNameSafe(GetOwner()));
}

void AEspejoJE::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const auto* Camara=UGameplayStatics::GetPlayerCameraManager(this,0);
	const auto* Juego=GetGameInstance();
	bool Si=Camara && Juego && Juego->GetNumLocalPlayers()==1 && FOpcionesJE::Get().PerfilLuz>0;
	if(Si)
	{
		const FVector P=GetActorTransform().InverseTransformPositionNoScale(Camara->GetCameraLocation());
		// Margen para que no parpadee al cruzar el borde.
		const double Extra=bActivo?300.:0.;
		Si=P.Z>1. && P.Z<AltoZona+Extra && FMath::Abs(P.X)<Media.X+Extra && FMath::Abs(P.Y)<Media.Y+Extra;
	}
	// Las sombras de la segunda pasada, solo en Cinemático: cuestan de 0,4 a 1 ms.
	Reflejo->ShowFlags.SetDynamicShadows(FOpcionesJE::Get().PerfilLuz>1);
	Activar(Si);
}
