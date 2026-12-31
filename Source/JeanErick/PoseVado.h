#pragma once

#include "Animation/AnimSequence.h"
#include "BoneContainer.h"
#include <atomic>
#include "UObject/StrongObjectPtr.h"

struct FComponentSpacePoseContext;
class UAnimInstance;
class UKitFilo;

// Capa de locomocion de Vado, de Giro y de Brasa: su espera y su carrera sustituyen a las de Filo dentro de FAnimNode_BloqueoPies, antes del
// bloqueo y del Foot IK. Asi no hace falta otro Animation Blueprint. Los montajes conservan el torso (o el cuerpo entero).
struct FPoseVado
{
	void Preparar(const UAnimInstance* Anim,const UKitFilo* Kit);
	void Avanzar(float Dt);
	void Mezclar(FComponentSpacePoseContext& Pose);
	bool Activa() const { return Quien!=0; }
	/** Veces que se mezclo la pose. Con Filo o Archer no debe subir. */
	static JEANERICK_API std::atomic<int32> Mezclas;

private:
	void Tramo(int32& Cual,float& Mezcla) const;
	/** Clips de marcha de menor a mayor velocidad. Vado tiene uno; Giro trota, corre y va a fondo. */
	static constexpr int32 MaxMarchas=3;
	TStrongObjectPtr<UAnimSequence> Quieto, Marcha[MaxMarchas];
	/** Velocidad del suelo con la que cada clip no patina a su ritmo. */
	float VelMarcha[MaxMarchas]={};
	int32 Marchas=0;
	/** Personaje activo y el de los clips cargados (UKitFilo::IdPersonaje). 0 es ninguno. */
	int32 Quien=0, Cargado=0;
	float MetaQuieto=0, MetaCarrera=0, MetaRapidez=0, Rapidez=0, Torso=1, Piernas=1;
	float PesoQuieto=0, PesoCarrera=0;
	/** Aire de Brasa: 0 sube empujando, 1 cae. Los demas siguen con el salto de Filo. */
	TStrongObjectPtr<UAnimSequence> Aire[2];
	float MetaAire=0, PesoAire=0, MetaCaida=0, MezclaCaida=0;
	double TiempoAire=0;
	/** Lo que el terreno movio cada pie respecto a la cadera. */
	FVector Terreno[2]={FVector::ZeroVector,FVector::ZeroVector};
	/** Los clips de marcha comparten fase: 0 a 1 es una zancada completa. */
	double TiempoQuieto=0, Fase=0;
	FVector Pelvis=FVector::ZeroVector;
	/** 0 raiz y objetivos del IK (no se tocan), 1 piernas, 2 torso. */
	TArray<uint8> Zona;
	uint16 Serie=MAX_uint16;

	// Solo Giro. Al pasar de correr a parar (y al reves) la pose nueva entra de golpe y lo que la separa de la anterior se apaga
	// en FundidoGiro segundos: es la inercializacion de Unreal, escrita aqui porque esta capa vive fuera del grafo.
	static constexpr float FundidoGiro=.18f;
	void Inerciar(TArray<FTransform>& Local);
	bool bCorre=false, bQuieta=false, bCambio=false;
	float EdadCambio=1.f;
	TArray<FTransform> Ultima, Resto;
	/** Lo que pesaba esta capa al empezar a fundir: si entra un ataque, el resto se va con ella. */
	float PesoResto=1.f;
	/** Lo que trae el grafo de Filo al frenar, arrancar, saltar y caer: si su pose salta de un cuadro a otro, tambien se funde. */
	TArray<FTransform> Cruda;
	int32 Vigilados[5]={INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE}, Seguidos=0;
	float DtPose=0;
	/** Grados hacia dentro de la curva. Sale de lo rapido que gira el rumbo. */
	float MetaCurva=0, Curva=0;
	float RumboPrevio=0;
	double HoraRumbo=-1;
};
