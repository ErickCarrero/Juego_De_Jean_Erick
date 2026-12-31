#pragma once

#include "Engine/StaticMesh.h"
#include "Vado.h"

// Giro, la tormenta que aprendio a correr (PROVISIONAL). Cifras y piezas compartidas entre el combate, el HUD y la ficha.
namespace GiroJE
{
	/** Talla de la malla entera, dagas incluidas (Fred, 31 dic): la cabeza y los hombros quedan a la altura de Filo. La capsula no cambia. */
	constexpr float Talla=.87f;
	/** Cargas que gana al correr. Cada una sube el dano de Giro y la Punta de lanza las gasta todas. */
	constexpr float Cargas=6.f;
	constexpr float PorCarga=.05f;
	/** Con la C o cargando algo: tres golpes solo de brazos, porque las piernas estan ocupadas. */
	constexpr float Redoble[3]={24.f,24.f,46.f};
	/** El combo de cuerpo entero: estocada baja, giro, tirabuzon y voltereta. Mismo dano por segundo que los tres de arriba. */
	struct FToque { float Cuando, Dano; int32 Mano; };
	struct FGolpeCombo { float Dura, Avance; int32 Toques; FToque Toque[2]; };
	/** Dura son los tramos de CORTES en Arte/Giro/combo.py: si cambia uno, cambia el otro. Avance es lo que se acerca sin mover la palanca. */
	constexpr FGolpeCombo Combo[4]={
		{.24f,190.f,1,{{.13f,26.f,1},{0,0,0}}},
		{.28f,130.f,2,{{.05f,16.f,1},{.14f,16.f,0}}},
		{.36f,240.f,2,{{.14f,18.f,1},{.24f,18.f,0}}},
		{.50f,170.f,1,{{.30f,68.f,1},{0,0,0}}}};
	constexpr float AlcanceRedoble=480.f;
	constexpr float SaltoRedoble=380.f;
	constexpr float AturdeRedoble=.7f;
	constexpr float DanoLanza=70.f;
	constexpr float LanzaPorCarga=9.f;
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
	constexpr float DuraFondo=4.f;
	constexpr float RecargaFondo=12.f;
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
	inline UStaticMesh* Daga(const TCHAR* Nombre)
	{
		return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Personajes/Giro/Daga/%s.%s"),Nombre,Nombre));
	}
	/** Una daga en cada puno, medida por Arte/Giro/giro.py sobre la pose de referencia y con la Y cambiada de signo. */
	inline FTransform Vara(bool Derecha)
	{
		return Derecha ? FTransform(FMatrix(FVector(-.6836,.1360,.7171),FVector(.5907,-.4740,.6530),FVector(.4287,.8700,.2437),FVector(-50.78,21.03,119.23)))
			: FTransform(FMatrix(FVector(.6836,.1360,.7171),FVector(.5907,.4740,-.6530),FVector(-.4287,.8700,.2437),FVector(50.78,21.03,119.23)));
	}
}
