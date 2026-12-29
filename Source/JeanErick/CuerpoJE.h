#pragma once

#include "BoneContainer.h"
#include "CoreMinimal.h"

struct FComponentSpacePoseContext;
class UAnimInstance;
class UKitFilo;

/**
 * Mecanica del cuerpo, comun a todos los personajes. Corre dentro de FAnimNode_BloqueoPies: despues de la locomocion y los montajes
 * (y de FPoseVado) y antes del bloqueo de pies y del Leg IK. Todo es aditivo sobre la pose: no cambia velocidades, colisiones, danos
 * ni entradas. Las piernas las cierra el Leg IK, por eso aqui se mueve la cadera y se conservan los objetivos de los pies.
 *
 * Ejes de la malla: +X izquierda, +Y adelante, +Z arriba.
 * Cada parte se regula en vivo con je.Cuerpo.* (0 la apaga, 1 es lo normal). je.Cuerpo 0 deja la animacion como estaba.
 */
struct FCuerpoJE
{
	void Preparar(const UAnimInstance* Anim,const UKitFilo* Kit);
	void Avanzar(float Dt);
	void Mezclar(FComponentSpacePoseContext& Pose);
	/** je.Cuerpo: la capa esta encendida. Solo en el hilo del juego. */
	static JEANERICK_API bool Encendida();
	/** je.Cuerpo.Caida: fisica del cuerpo al morir. */
	static JEANERICK_API float Caida();

private:
	enum EHueso { Pelvis, Col1, Col3, Col5, Cuello, Cabeza, BrazoI, BrazoD, AnteI, AnteD, ManoI, ManoD, MusloI, MusloD, TibiaI, TibiaD,
		PieI, PieD, BolaI, BolaD, MetaI, MetaD, NumHuesos };

	/** Resorte amortiguado. Da la cola natural de un movimiento: llega tarde, se pasa un poco y se asienta. */
	struct FMuelle
	{
		FVector X=FVector::ZeroVector, V=FVector::ZeroVector;
		void Ir(const FVector& Meta,float Hz,float Freno,float Dt);
		void Parar() { X=V=FVector::ZeroVector; }
	};

	struct FAjustes
	{
		float Zancada=1, Contragiro=1, Peso=1, Cola=1, Inclinacion=1, Pendiente=1, Aire=1, Aterrizaje=1, Ataque=1, Golpe=1, Fundido=1, Agarre=1;
	} Aj;

	/** Cuanto de cada cosa necesita el personaje: lo que sus clips ya traen no se repite. */
	struct FPerfil { float Cadera, Hombros, Peso, Aire, Zancada, Inclina, Ataque; };
	static const FPerfil Perfiles[5];

	void Reiniciar();
	void Fundir(TArray<FTransform>& Local,const FBoneContainer& Huesos);

	bool bActiva=false, bSuelo=true, bSueloAntes=true, bDosManos=false, bLibre=true, bBrazosLibres=true;
	int32 Quien=0;
	uint16 Serie=MAX_uint16;
	FCompactPoseBoneIndex H[NumHuesos]={
		FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),
		FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),
		FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),
		FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),
		FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),
		FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE)};
	bool bCompleta=false;

	// Lo que deja el hilo del juego.
	FVector VelMundo=FVector::ZeroVector, VelPrevia=FVector::ZeroVector;
	FQuat Actor=FQuat::Identity;
	FVector Normal[2]={FVector::UpVector,FVector::UpVector};
	float Rapidez=0, Rumbo=0, VelZ=0, VelZPrevia=0, Ataque=0, Cuerpo=0, SoloTorso=0, AlfaPies=0, LlegaSuelo=1.f;
	bool bGira=false, bMontaje=false, bVuelta=false, bHayVel=false;
	uint32 Golpes=MAX_uint32;
	FVector DirImpulso=FVector::ZeroVector;
	bool bImpulso=false;

	// Estado propio.
	float Dt=0, PesoLibre=1, PesoAire=0, PesoSuelo=1, PesoBrazos=1, PesoAtaque=0, Marcha=0;
	FMuelle Torso, Brazos, Lado, Choque, ChoqueCabeza;
	FVector AcelMalla=FVector::ZeroVector;
	float Fuerza=0, EdadCaida=10.f, Hondo=0, TauCaida=.07f;
	float Escala=1.f, VelClip=0, AlcancePaso=40.f, Apoyo=0;
	int32 PieBajo=INDEX_NONE;
	FVector PiePrevio=FVector::ZeroVector;
	FVector NormalSuave[2]={FVector::UpVector,FVector::UpVector};
	FQuat PechoPrevio=FQuat::Identity;
	bool bPecho=false;
	float GiroPecho=0, Llega=0, Subida=0;

	// Fundido por inercia de los saltos de pose.
	static constexpr float DuraFundido=.16f;
	TArray<FTransform> Cruda, Ultima, Resto;
	float EdadFundido=1.f, PesoFundido=1.f;
};
