#pragma once

#include "Engine/StaticMesh.h"
#include "Vado.h"

// Giro, la tormenta que aprendio a correr (PROVISIONAL). Cifras y piezas compartidas entre el combate, el HUD y la ficha.
namespace GiroJE
{
	/** Tambores: se encienden al correr. Cada uno sube el dano de Giro y la Punta de lanza los gasta todos. */
	constexpr float Tambores=6.f;
	constexpr float PorTambor=.05f;
	constexpr float Redoble[3]={24.f,24.f,46.f};
	constexpr float AlcanceRedoble=480.f;
	constexpr float SaltoRedoble=380.f;
	constexpr float AturdeRedoble=.7f;
	constexpr float DanoLanza=70.f;
	constexpr float LanzaPorTambor=9.f;
	constexpr float LargoLanza=900.f;
	constexpr int32 BlancosLanza=5;
	constexpr float RecargaLanza=6.f;
	constexpr float DanoTaladro=80.f;
	constexpr float RadioTaladro=320.f;
	constexpr float AturdeTaladro=.9f;
	constexpr float RecargaTaladro=7.f;
	constexpr float VidaImagen=2.5f;
	constexpr float DanoImagen=65.f;
	constexpr float RadioImagen=330.f;
	constexpr float AtraeImagen=1300.f;
	constexpr float RecargaImagen=9.f;
	/** Dos quiebros seguidos; cada uno se repone solo. */
	constexpr float Quiebro=.17f;
	constexpr float LargoQuiebro=380.f;
	constexpr float RecargaQuiebro=1.5f;
	constexpr float VelFondo=1350.f;
	constexpr float DanoFondo=18.f;
	/** A fondo se enciende y se apaga con la misma tecla y no se acaba. Solo hay una pausa entre pulsaciones. */
	constexpr float PausaFondo=.4f;
	constexpr float Vortice=1.6f;
	constexpr float AlcanceVortice=900.f;
	constexpr float RadioVortice=700.f;
	constexpr float PulsoVortice=14.f;
	constexpr float DanoVortice=70.f;
	constexpr float RecargaVortice=14.f;

	inline UStaticMesh* Malla(const TCHAR* Nombre)
	{
		return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Personajes/Giro/%s.%s"),Nombre,Nombre));
	}
	/** Una vara en cada puno, medida por Arte/Giro/giro.py sobre la pose de referencia y con la Y cambiada de signo. */
	inline FTransform Vara(bool Derecha)
	{
		return Derecha ? FTransform(FMatrix(FVector(-.6836,.1360,.7171),FVector(.5907,-.4740,.6530),FVector(.4287,.8700,.2437),FVector(-50.78,21.03,95.34)))
			: FTransform(FMatrix(FVector(.6836,.1360,.7171),FVector(.5907,.4740,-.6530),FVector(-.4287,.8700,.2437),FVector(50.78,21.03,95.34)));
	}
	/** Sitio de un tambor flotando alrededor del cuerpo, desde los pies y con el frente en +Y como la malla. Baja por delante y sube por detras. */
	inline FTransform Flota(int32 I,float Vuelta,float Tiempo,float Radio)
	{
		const float A=Vuelta+I*PI/3.f, C=FMath::Cos(A), S=FMath::Sin(A);
		const FVector Frente(C,S,.16f*FMath::Sin(Tiempo*1.3f+I*1.7f));
		return FTransform(FRotationMatrix::MakeFromZX(Frente,FVector::UpVector).ToQuat(),FVector(Radio*C,Radio*S,116.f-26.f*S+5.f*FMath::Sin(Tiempo*1.9f+I*2.1f)));
	}
}
