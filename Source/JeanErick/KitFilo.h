// Filo: espadachin veloz con katana. Kit:
//  - Pasiva "Instinto": un aviso en pantalla justo antes de que algo te ataque, aunque no lo veas.
//  - Clic izquierdo: combo de 3 cortes; el tercero aturde.
//  - Q "Paso fantasma": apareces detras del monstruo que apuntas, lo cortas y lo aturdes.
//  - Clic derecho (mantener) "Guardia de acero": bloqueas; si lo pulsas justo antes del golpe, parry y contraataque.
//  - R "Circulo de filos": te quedas en el centro en pose; todo lo que entre a la zona recibe tajos.
// Ademas: corre rapido y tiene doble salto.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "KitFilo.generated.h"

class AMonstruoPrueba;
class ACharacter;
class UAnimMontage;
class UStaticMeshComponent;
class SWidget;

/** Destello de un tajo: una hoja de luz que aparece, crece y se apaga. */
UCLASS(NotPlaceable)
class JEANERICK_API AEfectoTajo : public AActor
{
	GENERATED_BODY()

public:
	AEfectoTajo();
	virtual void Tick(float DeltaSeconds) override;

	static void Crear(UWorld* World, const FVector& Donde, const FRotator& Giro, float Largo, bool bDorado = false, float Vida = 0.18f);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Hoja;

	float Largo = 200.f;
	float Vida = 0.18f;
	float Edad = 0.f;
};

UCLASS(ClassGroup = (JeanErick), meta = (BlueprintSpawnableComponent))
class JEANERICK_API UKitFilo : public UActorComponent
{
	GENERATED_BODY()

public:
	UKitFilo();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Todos los Filo en juego (para que los monstruos les avisen y les peguen). */
	static TArray<UKitFilo*> Kits();

	/** Un monstruo empieza a preparar un golpe: aqui entra la pasiva Instinto. */
	void AvisoDeAtaque(AMonstruoPrueba* Monstruo, float Segundos);
	/** Un monstruo te pega (aqui se resuelve el bloqueo y el parry). */
	void RecibirGolpe(AMonstruoPrueba* Monstruo, float Dano);

	/** Si devuelve true, el kit no lee teclas (por ejemplo, con la terminal abierta). */
	TFunction<bool()> Bloqueado;
	/** Donde reaparece si se cae. */
	TFunction<FVector()> PuntoReaparecer;

	// Ajustes
	float VidaMax = 100.f;
	float EsperaPaso = 5.f;
	float EsperaCirculo = 12.f;
	float DuracionCirculo = 3.f;
	float RadioCirculo = 450.f;
	float VentanaParry = 0.3f;

private:
	ACharacter* Personaje() const;
	void Combo();
	void PasoFantasma();
	void EmpezarCirculo();
	void TerminarCirculo();
	void ActualizarCirculo(float Dt);
	void PegarEnArco(float Alcance, float Dano, float Aturde, float Ancho = 0.25f);
	void TocarSeccion(UAnimMontage* Montaje, FName Seccion, float Velocidad = 1.3f);
	void MirarHacia(const FVector& Punto);
	void MirarComoLaCamara();
	AMonstruoPrueba* ObjetivoApuntado() const;
	void Mensaje(const FString& Texto, const FLinearColor& Color, float Segundos = 1.2f);
	void CrearHud();
	FString TextoHabilidades() const;
	FString TextoAviso() const;

	UPROPERTY()
	TObjectPtr<UAnimMontage> MontajeCombo;
	UPROPERTY()
	TObjectPtr<UAnimMontage> MontajeCargado;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Escudo;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Anillo;

	TSharedPtr<SWidget> Hud;

	float Vida = 100.f;
	float SinDano = 0.f;
	int32 PasoCombo = 0;
	float VentanaCombo = 0.f;
	float Ocupado = 0.f;
	float GolpePendiente = -1.f;
	int32 GolpeCombo = 0;
	float CdPaso = 0.f;
	float CdCirculo = 0.f;
	float TiempoCirculo = 0.f;
	float TicCirculo = 0.f;
	bool bGuardia = false;
	float InicioGuardia = 0.f;
	float Reloj = 0.f;

	// Instinto
	float AvisoRestante = 0.f;
	TWeakObjectPtr<AMonstruoPrueba> AvisoDe;

	FString TextoMensaje;
	FLinearColor ColorMensaje = FLinearColor::White;
	float MensajeRestante = 0.f;

	bool bIzq = false, bDer = false, bQ = false, bR = false;
	float VelocidadNormal = 600.f;
};
