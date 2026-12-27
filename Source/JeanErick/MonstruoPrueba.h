// Monstruo de prueba: persigue al jugador, avisa antes de atacar (se infla, le brillan los ojos y en el piso se
// marca la zona del golpe) y pega. Sirve para probar el kit de Filo: aturdir, parry, Instinto, stagger y el
// Circulo de filos. Cuando muere, vuelve a aparecer en su lugar despues de unos segundos.
// La logica es la de todos los enemigos (AEnemigoJE); aqui solo esta su cuerpo y sus valores.

#pragma once

#include "CoreMinimal.h"
#include "EnemigoJE.h"
#include "PasoPatas.h"
#include "MonstruoPrueba.generated.h"

class UStaticMeshComponent;

UCLASS()
class JEANERICK_API AMonstruoPrueba : public AEnemigoJE
{
	GENERATED_BODY()

public:
	AMonstruoPrueba();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(Replicated) ETipoEnemigoJE RangoVeta=ETipoEnemigoJE::Normal;
	virtual void BeginPlay() override;
	virtual FName ClaveAjustes() const override;

	UPROPERTY(EditAnywhere, Category = "Monstruo")
	float VidaMax = 200.f;

	UPROPERTY(EditAnywhere, Category = "Monstruo")
	float Dano = 10.f;

	/** Segundos que se infla antes de pegar (el aviso visible). */
	UPROPERTY(EditAnywhere, Category = "Monstruo")
	float TiempoPreparar = 0.76f;

	/** Dano que aguanta antes de tambalearse (0 = nunca). */
	UPROPERTY(EditAnywhere, Category = "Monstruo")
	float Aguante = 85.f;

protected:
	virtual void LlenarDatosPorDefecto(UDatosEnemigoJE* Dd) const override;
	virtual void ActualizarCuerpo(float Dt) override;
	virtual void AlEmpezarAtaque(const FAtaqueEnemigoJE& A) override;
	virtual void AlGolpear(const FAtaqueEnemigoJE& A) override;
	virtual void AlMorir() override;
	virtual void AlStagger() override;
	void MostrarAturdimiento(float Altura);
	float CaidaPolilla=0.f;
	virtual bool PisaConClip() const override { return bBestia && !EsVoladorVeta(); }
	/** Salpicadura y sonido de un proyectil al dar en algo. */
	void Reventar(const FVector& Donde);
	virtual bool EnVuelo() const override { return VidaProyectil > 0.f || Vuelo[0]>0 || Vuelo[1]>0 || Vuelo[2]>0; }
	virtual void CancelarProyectil() override;
	FVector BlancoVeta=FVector::ZeroVector, VelVeta=FVector::ZeroVector;
	UFUNCTION(NetMulticast, Unreliable)
	void MostrarDisparo(FVector_NetQuantize10 Boca,FVector_NetQuantize10 Blanco,float Alcance);
	void IniciarDisparo(FVector Boca,FVector Blanco,float Alcance);
	float VidaProyectil=0.f;
	TWeakObjectPtr<UStaticMeshComponent> Corona;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Dardos;
	float Vuelo[3]={};
	FVector Trayectoria[3]={};
	FAtaqueEnemigoJE Salva;
	bool SalvaAcerto=false;
	virtual void AlCambiarFase(int32 NuevaFase) override;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> ProyectilVeta;

private:
	void VestirFauna();
	/** Modelos de Arte/Bestias: clips propios por ataque, sin patas procedurales. Iria conserva el cuerpo anterior. */
	bool VestirBestia(const FString& Tipo);
	void MostrarBestia(float Dt);
#if !UE_BUILD_SHIPPING
	void MedirContacto() const;
#endif
	bool bBestia=false;
	float InclinaBestia=0.f, BrilloBestia=1.f, AvanceBestia=0.f, FasePisada=0.f;
	bool bEnSalto=false;
	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> TintaBestia;
	void MostrarFauna(float Dt);
	/** Movimiento de todo el cuerpo que los clips no tienen: salto, embestida, caída y hundimiento. */
	FTransform ImpulsoFauna(float Dt);
	void ApoyarFauna(float Dt,const FTransform& Quieta);
	FPasoPatas Pasos;
	TArray<FVector> PuntasFauna;
	FVector LugarFauna=FVector::ZeroVector;
	FVector GiroFauna=FVector::ZeroVector;
	float SinVerFauna=0.f;
	UPROPERTY(Transient)
	TObjectPtr<class USkeletalMeshComponent> PielFauna;
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UAnimSequence>> ClipsFauna;
	UPROPERTY(Transient)
	TObjectPtr<class UFaunaAnimInstance> MenteFauna;
	int32 PoseFauna=INDEX_NONE;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Patas;
	FVector PosAnterior=FVector::ZeroVector;
	float FasePaso=0.f;
	float Marcha=0.f;
	bool bQuitina=false;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Cuerpo;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Cabeza;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> CuernoIzq;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> CuernoDer;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> OjoIzq;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> OjoDer;
	UPROPERTY(VisibleAnywhere)
	TArray<TObjectPtr<UStaticMeshComponent>> Estrellas;
};

UCLASS()
class JEANERICK_API AFundidorVeta : public AMonstruoPrueba
{
	GENERATED_BODY()
protected:
	virtual bool UsaProyectilVeta() const override { return true; }
};

UCLASS()
class JEANERICK_API APolillaVeta : public AMonstruoPrueba
{
	GENERATED_BODY()
protected:
	virtual bool UsaProyectilVeta() const override { return true; }
	virtual bool EsVoladorVeta() const override { return true; }
};
