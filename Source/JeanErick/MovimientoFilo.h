// Control de movimiento de Filo (estilo Risk of Rain 2): siempre mira hacia donde apunta la camara y se mueve
// hacia los lados o hacia atras sin girar; con sprint corre hacia adelante y mira hacia donde corre.
// Acelera y frena parejo (las animaciones de arrancar y frenar se hicieron con estos mismos valores, asi
// que los pies no patinan). Los controles son de Enhanced Input (Content/Input/Filo/IMC_Filo):
//   Shift o L3: sprint (se activa y se queda hasta que dejas de moverte)
//   Alt (mantener): caminar
// La palanca del mando camina o trota segun cuanto la empujes.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MovimientoFilo.generated.h"

class APawn;
class UInputAction;
class UInputMappingContext;

UCLASS(ClassGroup = (JeanErick), meta = (BlueprintSpawnableComponent))
class JEANERICK_API UMovimientoFilo : public UActorComponent
{
	GENERATED_BODY()

public:
	UMovimientoFilo();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Trote normal (cm/s). Es la velocidad de las animaciones de trote: no lo cambies sin rehacerlas. */
	UPROPERTY(EditAnywhere, Category = "Filo")
	float VelTrote = 600.f;
	UPROPERTY(EditAnywhere, Category = "Filo")
	float VelCaminar = 300.f;
	/** Sprint (manteniendo Shift): la velocidad de Filo_SprintNinja. No la cambies sin rehacer la animacion. */
	UPROPERTY(EditAnywhere, Category = "Filo")
	float VelSprint = 800.f;
	/** Cuanto sube por segundo el tope de velocidad al entrar en sprint (de trote a ninja run en ~0.45 s). */
	UPROPERTY(EditAnywhere, Category = "Filo")
	float SubidaSprint = 780.f;
	/** Cuanto baja por segundo al soltar Shift (de ninja run a trote en ~0.3 s). */
	UPROPERTY(EditAnywhere, Category = "Filo")
	float BajadaSprint = 650.f;
	UPROPERTY(EditAnywhere, Category = "Filo")
	float Aceleracion = 2400.f;
	UPROPERTY(EditAnywhere, Category = "Filo")
	float Frenado = 2400.f;
	UPROPERTY(EditAnywhere, Category = "Filo")
	float GiroPorSegundo = 720.f;

	bool EnSprint() const { return bSprint; }
	bool Caminando() const { return bCaminar; }

	/** El kit lo usa: 0 = quieto (guardia), 1 = normal. */
	float FactorVelocidad = 1.f;
	/** Mientras tanto no gira solo hacia la camara (esquivar, ataques que miran al objetivo). */
	void BloquearGiro(float Segundos) { GiroBloqueado = FMath::Max(GiroBloqueado, Segundos); }
	/** Gira el cuerpo hasta Yaw en Segundos (suave, sin salto) y deja el giro bloqueado mientras tanto. */
	void GirarHacia(float Yaw, float Segundos) { GiroObjetivo = Yaw; GiroRestante = FMath::Max(Segundos, 0.001f); BloquearGiro(Segundos); }
	/** Corta el sprint (al atacar o bloquear). */
	void CortarSprint() { bSprintPedido = false; bSprint = false; bSprintCortado = true; }
	/** Direccion del control de movimiento en el mundo (cero si no hay). */
	FVector DireccionPedida() const;

	/** Para la prueba automatica: como si se mantuviera el sprint o caminar. */
	bool bPruebaSprint = false;
	bool bPruebaOrientar = false;   // capturas (-PruebaVistas): mira hacia donde corre aunque la camara este de lado
	bool bPruebaCaminar = false;

	/** Si devuelve true no se leen los controles (por ejemplo, con la terminal abierta). */
	TFunction<bool()> Bloqueado;

	/** Lee una accion de Enhanced Input del jugador que controla a este pawn. */
	static bool Pulsada(const APawn* Pawn, const UInputAction* Accion);
	/** Carga una accion de Content/Input/Filo. */
	static UInputAction* CargarAccion(const TCHAR* Nombre);

private:
	UPROPERTY()
	TObjectPtr<UInputAction> AccionSprint;
	UPROPERTY()
	TObjectPtr<UInputAction> AccionCaminar;
	UPROPERTY()
	TObjectPtr<UInputMappingContext> Mapa;

	bool bSprint = false;
	bool bSprintPedido = false;
	bool bSprintTecla = false;
	/** Un ataque corto el sprint: no vuelve hasta soltar Shift y apretarlo de nuevo. */
	bool bSprintCortado = false;
	/** Tope de velocidad que se acerca de a poco al del modo actual (sprint progresivo). */
	float VelMaxActual = -1.f;
	bool bCaminar = false;
	bool bFrenando = false;
	bool bMapaPuesto = false;
	float VelAlSoltar = 0.f;
	float GiroBloqueado = 0.f;
	float GiroObjetivo = 0.f;
	float GiroRestante = 0.f;
	float Recorrido = 0.f;
	float Caida = 0.f;
	int32 PasoActual = 0;
	// Pasos por contacto real del pie (bola del pie que baja al piso), con histeresis para no repetir.
	bool bPieArriba[2] = { false, false };
	float PisoPie[2] = { 0.f, 0.f };
	bool bPisoPieListo = false;
	double UltimoPie[2] = { -1.0, -1.0 };
	double UltimoPaso = -1.0;
	/** El pie I toco el piso este cuadro (y se lleva la cuenta de su altura). false si no hay malla con pies. */
	bool PieToca(ACharacter* C, int32 I, float Dt);
	FVector Adelanto = FVector::ZeroVector;
	float ImpactoSuelo = 0.f;
	float TiempoApoyo = 1.f;
	UPROPERTY(Transient)
	TObjectPtr<class USpringArmComponent> BrazoCamara;
	UPROPERTY(Transient)
	TObjectPtr<class UAudioComponent> CanalPaso;
	UPROPERTY(Transient)
	TObjectPtr<class USoundWaveProcedural> OndaPaso;
	void Apoyo(ACharacter* C, float Fuerza);
};
