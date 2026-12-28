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
	virtual void EndPlay(const EEndPlayReason::Type Motivo) override;
	virtual FName ClaveAjustes() const override;
	virtual float Elevacion() const override;
	/** Crías vivas que llamó esta jefa. */
	int32 CriasVivas() const;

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
	float CaidaPolilla=-1.f;
	bool bCaidaSonora=false;
	virtual bool PisaConClip() const override { return bBestia && !EsVoladorVeta(); }
	/** Salpicadura y sonido de un proyectil al dar en algo. */
	void Reventar(const FVector& Donde);
	virtual bool EnAire() const override { return EsVoladorVeta() || Altura>30.f; }
	virtual bool EnVuelo() const override { for(float V:Vuelo) if(V>0.f) return true; return VidaProyectil>0.f; }
	virtual bool PuedeUsar(const FAtaqueEnemigoJE& A) const override;
	virtual bool Firme() const override { return Despegando() || Tiempo<HastaFirme; }
	virtual void CancelarProyectil() override;
	virtual int32 TragarDisparos(const FVector& Centro,const FVector& Frente,float Radio,float& Dano) override;
	FVector BlancoVeta=FVector::ZeroVector, VelVeta=FVector::ZeroVector;
	UFUNCTION(NetMulticast, Unreliable)
	void MostrarDisparo(FVector_NetQuantize10 Boca,FVector_NetQuantize10 Blanco,float Alcance);
	void IniciarDisparo(FVector Boca,FVector Blanco,float Alcance);
	float VidaProyectil=0.f;
	TWeakObjectPtr<UStaticMeshComponent> Corona;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Dardos;
	static constexpr int32 NumDardos=5;
	float Vuelo[NumDardos]={};
	FVector Trayectoria[NumDardos]={};
	/** El anfitrión decide el daño; los invitados solo ven volar los cristales. */
	UFUNCTION(NetMulticast, Unreliable)
	void MostrarSalva(FVector_NetQuantize10 Boca,FVector_NetQuantize10 Blanco,float Rapidez,float Alcance,uint8 Cuantos);
	void IniciarSalva(FVector Boca,FVector Blanco,float Rapidez,float Alcance,int32 Cuantos);
	FAtaqueEnemigoJE Salva;
	bool SalvaAcerto=false;
	virtual void AlCambiarFase(int32 NuevaFase) override;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> ProyectilVeta;

private:
	void VestirFauna();
	/** Modelos de Arte/Bestias: clips propios por ataque, sin patas procedurales. */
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
	// ---------- Iria: vuelo desde la segunda fase y crías ----------
	static constexpr float TiempoDespegue=1.9f;
	bool EsReina() const { return RangoVeta==ETipoEnemigoJE::Jefe; }
	/** Abre los élitros y despliega las alas. Vale igual en el invitado: sale de lo replicado. */
	bool Despegando() const { return EsReina() && FaseJefe>0 && DatosVivos() && DatosVivos()->AlturaVuelo>0.f && Estado==EEstadoEnemigoJE::Recuperando && AtaqueElegido()==INDEX_NONE; }
	/** Altura del cuerpo sobre el actor: suben la malla y la cápsula. */
	void Volar(float Dt);
	void EfectoFase();
	// Vuelo libre (solo decide el anfitrión): el actor marca el nivel sobre el que vuela, que puede quedar por encima del suelo.
	virtual bool VueloLibre() const override;
	virtual void MoverEnVuelo(float Dt, APawn* Presa) override;
	virtual void DesplazarVuelo(const FVector& Delta) override;
	/** Suelo bajo un punto a la altura de vuelo; falso si no hay a menos de nueve metros. */
	bool SueloBajo(const FVector& P,float& Z) const;
	FVector VelAire=FVector::ZeroVector;
	float SueloAire=0.f, CambioPasada=0.f, RadioPasada=480.f, LadoPasada=1.f, Trabada=0.f, HastaRodeo=0.f;
	bool bEnAlto=false;
	/** Tras una caída remonta y no la vuelven a derribar por un rato: si no, se queda clavada en el sitio. */
	float HastaFirme=0.f;
	bool bDerribada=false;
	/** Pasada lejana: vuela más alto. Replicada para que el invitado la vea y le apunte donde está. */
	UPROPERTY(Replicated) bool bPasadaAlta=false;
	FVector LadeoVuelo=FVector::ZeroVector, LugarRed=FVector::ZeroVector;
	float GiroRed=0.f;
	void LlamarCrias();
	float Altura=0.f, Techo=0.f, ProximoTecho=0.f;
	int32 FaseVista=0;
	TArray<TWeakObjectPtr<AMonstruoPrueba>> Crias;
	float CaidaCria=-1.f;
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

/** Cría de Iria (PROVISIONAL): pequeña, voladora y sin botín. Se lanza en picado con el aguijón. */
UCLASS()
class JEANERICK_API ACriaIria : public AMonstruoPrueba
{
	GENERATED_BODY()
public:
	virtual FName ClaveAjustes() const override { return FName(TEXT("Cria")); }
	virtual bool EsCria() const override { return true; }
protected:
	virtual bool EsVoladorVeta() const override { return true; }
	// Más baja que la polilla: tiene que llegar con el aguijón y Filo tiene que llegar a ella.
	virtual float AlturaSobrePresa() const override { return -25.f; }
	virtual void LlenarDatosPorDefecto(UDatosEnemigoJE* Dd) const override;
};
