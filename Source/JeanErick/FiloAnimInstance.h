// Animacion de Filo. Esta clase es la base (Parent Class) del Animation Blueprint ABP_Filo: aqui se leen el
// personaje y su movimiento. El ABP combina Motion Matching, capa de ataques, ajustes de huesos,
// Foot IK y fisica de la bufanda. Todas las reglas de las
// transiciones se calculan aqui (variables bR_*), asi que la maquina de estados se lee facil.
//
// Estados de la maquina "Locomocion":
//   Quieto, ArrancarCaminar, ArrancarCorrer, Mover y Sprint (Pose Search, Blend Spaces con -FiloClasico),
//   Frenar (va al ritmo de la velocidad: los pies no patinan), GirarIzq, GirarDer (giro en el sitio),
//   SaltoInicio, SaltoBucle, Caida, DobleSalto, Aterrizar.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "FiloAnimInstance.generated.h"

UCLASS(Transient, Blueprintable)
class JEANERICK_API UFiloAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	// ------------------------------------------------------------ movimiento
	/** Velocidad en el piso (cm/s). */
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Movimiento")
	float Velocidad = 0.f;
	/** Hacia donde se mueve respecto a donde mira (-180..180, 0 = adelante, 90 = derecha). */
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Movimiento")
	float Direccion = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Movimiento")
	float VelocidadVertical = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Movimiento")
	bool bEnSuelo = true;
	/** Hay control de movimiento (teclas o palanca). */
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Movimiento")
	bool bQuiereMoverse = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Movimiento")
	bool bSprint = false;
	/** Tiempo de la animacion de frenar, sacado de la velocidad (distance matching). */
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Movimiento")
	float TiempoFrenar = 0.f;
	/** Ritmo de la animacion de arrancar: avanza lo mismo que avanza el personaje (distance matching). */
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Movimiento")
	float RitmoArranque = 1.f;
	/** La animacion de frenar empieza con el pie derecho adelante; si al frenar va adelante el izquierdo, se espeja. */
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Movimiento")
	bool bFrenarEspejo = false;

	// ------------------------------------------------------------ reglas de la maquina de estados
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_ArrancarCorrer = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_ArrancarCaminar = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_QuietoMover = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_ArranqueMover = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_MoverQuieto = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_Frenar = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_FrenarQuieto = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_FrenarMover = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_Sprint = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Locomocion") bool bBusquedaActiva = true;
	/** Búsqueda de poses al correr con Shift. Solo Archer: Filo usa siempre la carrera ninja. */
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Locomocion") bool bBusquedaSprint = true;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_SalirSprint = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_GirarIzq = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_GirarDer = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_Girar180Izq = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_Girar180Der = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_GiroQuieto = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_GiroMover = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_Saltar = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_Caer = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_SaltoBucle = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_HaciaCaida = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_DobleSalto = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_DobleSaltoCaida = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_Aterrizar = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_AterrizarSuaveMover = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_AterrizarSuaveQuieto = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_AterrizajeMover = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Reglas") bool bR_AterrizajeQuieto = false;

	// ------------------------------------------------------------ capas y ajustes de huesos
	/** 1 = los ataques solo mueven el torso (las piernas siguen caminando o corriendo). */
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Capas")
	float PesoSoloTorso = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Capas")
	float PesoEnArmas = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Capas")
	float PesoBaseCombate = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Capas")
	float PesoVaina = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Capas")
	float ManosLibres = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Capas")
	float CarreraKatana = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Capas")
	float PesoNinja = 0.f;
	/** 1 = Filo (guardia media a dos manos), 0 = Archer. */
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Capas")
	float PesoDosManos = 0.f;
	/** Un montaje esta moviendo al personaje con su raiz. */
	bool bRaizMontaje = false;
	/** Rotacion del hueso root en espacio de la malla: giro en el sitio + inclinacion en curvas y arranques. */
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Capas")
	FRotator GiroRaiz = FRotator::ZeroRotator;
	/** El torso gira hacia donde mira la camara cuando las piernas todavia no giraron (se reparte en dos huesos). */
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Capas")
	FRotator GiroTorso = FRotator::ZeroRotator;

	// ------------------------------------------------------------ sprint ninja
	/** 0 = trote, 1 = sprint ninja a toda velocidad. Sale de la velocidad real, asi la zancada va con el avance. */
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Sprint")
	float IntensidadSprint = 0.f;
	/** Inclinacion extra del torso (grados) al acelerar o frenar en sprint: solo el torso, no la capsula ni las piernas. */
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Sprint")
	float InclinacionSprint = 0.f;
	/** Cuanto pesa la pose fija del brazo de la katana en el sprint: se suelta al acelerar para que bracee. */
	UPROPERTY(BlueprintReadOnly, Category = "Filo|Sprint")
	float PesoBrazoSprint = 0.9f;

	// ------------------------------------------------------------ Foot IK
	UPROPERTY(BlueprintReadOnly, Category = "Filo|IK")
	FVector PieIzqIK = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|IK")
	FVector PieDerIK = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|IK")
	FVector PelvisIK = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|IK")
	float AlfaPiesIK = 0.f;
	/** Clavar en el piso los pies apoyados, salvo en el aire y las volteretas. */
	UPROPERTY(BlueprintReadOnly, Category = "Filo|IK")
	bool bBloquearPies = false;
	UPROPERTY(BlueprintReadOnly, Category = "Filo|IK")
	bool bAjustarApoyos = false;
	/** Inclinacion del suelo bajo cada pie (mundo) y segundos que faltan para tocarlo al caer. Las usa FCuerpoJE. */
	FVector NormalPie[2] = { FVector::UpVector, FVector::UpVector };
	float TiempoSuelo = 1.f;
	/** Inclinacion del suelo bajo el cuerpo, suavizada. */
	FVector NormalCuerpo = FVector::UpVector;
	/** Donde se midio el suelo de cada pie este cuadro (mundo). */
	FVector PuntoPie[2] = { FVector::ZeroVector, FVector::ZeroVector };

	/** Para las pruebas: estado actual de la locomocion y cuanto lleva en el. */
	FName EstadoLocomocion() const { return Estado; }
	float TiempoEnEstado() const { return TiempoEstado; }
	float OffsetGiro() const { return OffsetRaiz; }

private:
	/** Distancia que recorre la raiz de una animacion desde su inicio, cada 1/60 s (para distance matching). */
	struct FDistanciaRaiz
	{
		TArray<float> Dist;
		float Largo = 0.f;
		static constexpr float Paso = 1.f / 60.f;

		void Cargar(const TCHAR* Nombre);
		bool Valida() const { return Dist.Num() > 1 && Dist.Last() > 1.f; }
		float Total() const { return Dist.Num() ? Dist.Last() : 0.f; }
		/** Distancia recorrida al tiempo T. */
		float En(float T) const;
		/** Primer tiempo en que la raiz llega a recorrer D. */
		float TiempoPara(float D) const;
	};
	FDistanciaRaiz DistArrancarCorrer;
	FDistanciaRaiz DistArrancarCaminar;
	FDistanciaRaiz DistFrenar;
	float TiempoArranque = 0.f;
	bool bArranqueCaminando = false;
	FVector PosPrevia = FVector::ZeroVector;
	float TiempoVivo = 0.f;

	FName Estado;
	float TiempoEstado = 0.f;
	float YawPrevio = 0.f;
	bool bYawListo = false;
	float OffsetRaiz = 0.f;
	float InclinaLado = 0.f;
	float InclinaFrente = 0.f;
	FVector VelPrevia = FVector::ZeroVector;
	FVector AcelSuave = FVector::ZeroVector;
	int32 SaltosPrevios = 0;
	float TiempoAire = 0.f;
	float SaltoRestante = 0.f;
	float DobleSaltoRestante = 0.f;
	float VelZAire = 0.f;
	float IzqZ = 0.f;
	float RestoPie[2] = { 0.f, 0.f };
	float DerZ = 0.f;
	float PelvisZ = 0.f;
	float Amortiguacion = 0.f;
	/** 0-1: peso del cuerpo en un corte, sacado de la velocidad de la mano del arma. */
	float PesoGolpe = 0.f;
	FVector ManoPrevia = FVector::ZeroVector;
	float VelPreviaZ = 0.f;
	float PasoLateral = 1.f;
	FName UltimoClip = NAME_None;
	bool bPasoDerecho = false;
};
