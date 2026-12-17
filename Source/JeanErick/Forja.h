#pragma once
#include "Distrito.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"

namespace Forja
{
// Un volumen continuo evita que la cápsula se enganche entre módulos.
inline void Limite(AActor* Actor,FVector Centro,FVector Dimensiones)
{
	auto* Volumen=NewObject<UBoxComponent>(Actor);
	Volumen->SetupAttachment(Actor->GetRootComponent());
	Volumen->InitBoxExtent(Dimensiones*.5);
	Volumen->SetRelativeLocation(Centro);
	Volumen->SetCollisionProfileName(TEXT("BlockAll"));
	Volumen->SetGenerateOverlapEvents(false);
	Volumen->SetCanEverAffectNavigation(false);
	Volumen->SetHiddenInGame(true);
	Volumen->RegisterComponent();
}
inline UStaticMeshComponent* Movil(AActor* Actor,const TCHAR* Id,FVector Pos,float Escala=1.f)
{
	auto* Modelo=Distrito::Buscar(Id);
	if(!Modelo) return nullptr;
	auto* C=NewObject<UStaticMeshComponent>(Actor);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(Actor->GetRootComponent());
	C->SetStaticMesh(Modelo);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->SetGenerateOverlapEvents(false);
	C->SetRelativeLocation(Pos);
	C->SetRelativeScale3D(FVector(Escala));
	C->SetCastShadow(false);
	C->RegisterComponent();
	return C;
}
inline void Luz(AActor* Actor,FVector Pos,FLinearColor Color,float Potencia,float Radio)
{
	auto* L=NewObject<UPointLightComponent>(Actor);
	L->SetupAttachment(Actor->GetRootComponent());
	L->SetRelativeLocation(Pos);
	L->SetIntensityUnits(ELightUnits::Candelas);
	L->SetIntensity(Potencia);
	L->SetLightColor(Color);
	L->SetAttenuationRadius(Radio);
	L->SetSourceRadius(42);
	L->SetCastShadows(false);
	L->RegisterComponent();
}
inline void Orbita(Distrito::FKit& Kit,AActor* Actor,bool Cabina)
{
	const float Esc=Cabina?.56f:1.f;
	const float Borde=Cabina?920.f:2410.f;
	const FVector Base(Borde,0,Cabina?290:230);
	Kit.Poner(TEXT("F9Firmamento"),Base,0,FVector(Esc));
	if(!Cabina) Kit.Poner(TEXT("F9Acople"),Base+FVector(106,-1100,0),12,FVector(.93));
	Kit.Poner(TEXT("F9Viaducto"),Base,0,FVector(Esc));
	Kit.Poner(TEXT("F9Deriva"),Base,0,FVector(Esc));
	Luz(Actor,Base+FVector(1620,1250,1140)*Esc,FLinearColor(.25f,.54f,1.f),3100*Esc*Esc,1750*Esc);
	Luz(Actor,Base+FVector(2060,-1720,530)*Esc,FLinearColor(1.f,.39f,.15f),3350*Esc*Esc,1690*Esc);
	Luz(Actor,Base+FVector(1390,162,860)*Esc,FLinearColor(1,.59f,.29f),1280*Esc*Esc,1340*Esc);
	Luz(Actor,Base+FVector(830,-486,461)*Esc,FLinearColor(.32f,.65f,1),1690*Esc*Esc,1740*Esc);
}
// Proyección a distancia astronómica: la esfera sigue un rayo fijo sin paralaje cercano.
// La escala cambia con la profundidad para conservar el diámetro angular en cada ventana.
inline void Horizonte(AActor* Sala,UStaticMeshComponent* Planeta,bool Cabina)
{
	if(!Planeta) return;
	auto* Cam=UGameplayStatics::GetPlayerCameraManager(Sala,0);
	if(!Cam) return;
	const double E=Cabina?.56:1.;
	const FVector B(Cabina?920:2410,0,Cabina?290:230);
	const FVector O=(Sala->GetActorTransform().InverseTransformPosition(Cam->GetCameraLocation())-B)/E;
	if(O.SizeSquared()>FMath::Square(5360.)) return;
	const double Prof=4050.-O.X;
	const FVector Centro(4050,O.Y+Prof*(Cabina?.215:.327),O.Z+Prof*.107);
	Planeta->SetRelativeLocation(B+E*Centro);
	Planeta->SetRelativeScale3D(FVector(E*Prof*(Cabina?.363:.315)/810.));
}
// Dos órbitas sin saltos al cerrar el ciclo. Los motores del carguero apuntan hacia -Y local.
inline void Trafico(UStaticMeshComponent* C,UStaticMeshComponent* Sonda,double Segundos,bool Cabina)
{
	const double T=Segundos+(Cabina?3.5:0.);
	const float E=Cabina?.56f:1.f;
	const FVector Base(Cabina?920:2410,0,Cabina?290:230);
	if(C)
	{
		const double A=(T-17.0)*.064;
		const double U=FMath::Sin(A), V=FMath::Cos(A);
		const FVector P(1570-740*V,2370*U,74+198*U+34*FMath::Sin(3*A));
		const FVector Tangente(740*U,2370*V,198*V+102*FMath::Cos(3*A));
		C->SetRelativeLocationAndRotation(Base+P*E,FRotationMatrix::MakeFromYZ(Tangente,FVector::UpVector).ToQuat());
	}
	if(Sonda)
	{
		const double A=T*.025+.22;
		const FVector P(1830+600*FMath::Sin(A),1980*FMath::Cos(A),448+205*FMath::Sin(A*2));
		Sonda->SetRelativeLocationAndRotation(Base+E*P,FRotator(-14,17+15*FMath::Sin(A),Segundos*3.6));
	}
}
}
