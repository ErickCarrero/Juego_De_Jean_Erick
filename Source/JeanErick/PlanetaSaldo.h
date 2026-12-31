// Saldo Final, el centro comercial abandonado del planeta Ganga (segundo mundo). PRUEBA / PROVISIONAL.
// De noche: los pasillos tienen unas lamparas encendidas, otras apagadas y otras que parpadean; dentro de las tiendas
// no hay luz y hace falta una linterna (se encuentra tirada o se compra en la maquina). Hongos vestidos de clientes
// que corren a las ofertas, maniquies falsos que solo se mueven cuando nadie los mira y el Gerente en el almacen.
// El edificio, los muebles y los puntos salen de Arte/SaldoFinal (SaldoPlano.inl y SaldoCasco.inl): no se tocan a mano.
#pragma once

#include "CoreMinimal.h"
#include "PlanetaJE.h"
#include "PlanetaSaldo.generated.h"

class AClienteSaldo;
class AMuestraVendible;
class UInstancedStaticMeshComponent;
class UKitFilo;
class UPointLightComponent;
class USpotLightComponent;
class UStaticMeshComponent;

/** Lo que cambia durante la visita. Lo decide el anfitrion y llega a los dos. */
UCLASS()
class JEANERICK_API AEstadoSaldo : public AActor
{
	GENERATED_BODY()
public:
	AEstadoSaldo();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

	/** Tienda en oferta (INDEX_NONE = ninguna). Fase: 0 espera, 1 anuncio, 2 estampida. */
	UPROPERTY(Replicated) int8 Oferta = -1;
	UPROPERTY(Replicated) uint8 Fase = 0;
	UPROPERTY(Replicated) uint8 Resta = 0;
	UPROPERTY(Replicated) uint8 Falsas = 2;
	/** Linternas del suelo ya recogidas (un bit por punto) y quien tiene una (bit 0 anfitrion, bit 1 invitado). */
	UPROPERTY(Replicated) uint8 Recogidas = 0;
	UPROPERTY(Replicated) uint8 Linternas = 0;
	UPROPERTY(Replicated) uint8 Tarjetas = 0;
	UPROPERTY(Replicated) uint16 Cajas = 0;
	UPROPERTY(Replicated) bool bPuerta = false;
	/** Televisor de exposicion: 0 a 100 al quitarle la alarma. */
	UPROPERTY(Replicated) uint8 Etiqueta = 0;
	UPROPERTY(Replicated) bool bEstrella = true;
	UPROPERTY(Replicated) uint8 Alarma = 0;
	/** Olla: que hay dentro (esporas, latas) y segundos que faltan. */
	UPROPERTY(Replicated) uint8 Esporas = 0;
	UPROPERTY(Replicated) uint8 Latas = 0;
	UPROPERTY(Replicated) uint8 Coccion = 0;
	UPROPERTY(Replicated) bool bCintas = false;
	UPROPERTY(Replicated) uint8 Cierre = 0; // 0 abierto, 1 a 100 cuanto se cerro el circulo
	UPROPERTY(Replicated) bool bJefeVencido = false;

	void Reiniciar();
};

UCLASS()
class JEANERICK_API APlanetaSaldo : public APlanetaJE
{
	GENERATED_BODY()
public:
	APlanetaSaldo();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Motivo) override;
	virtual void Tick(float Dt) override;

	virtual FVector PuntoLlegada() const override;
	virtual FVector PosicionRampa() const override;
	virtual FVector Apartadero() const override;
	virtual double RadioLugar() const override { return 17000.; }
	virtual ANaveExterior* Nave() const override;
	virtual void MostrarNave(bool bSi) override;
	virtual FTransform LugarNave() const override;
	virtual FTransform VistaAterrizaje() const override;
	virtual FString NombreLugar() const override { return TEXT("Saldo Final"); }
	virtual FString Subtitulo() const override;
	virtual void PrepararExpedicion() override;
	virtual int32 CargaPendiente() const override;

	/** Todo lo que se hace con E en el planeta. Con bPulsa=false solo dice que haria. Quien: 0 anfitrion, 1 invitado.
	 *  Mano es lo que lleva el jugador: puede gastarlo (olla) o recibir algo (televisor). */
	bool Usar(APawn* P, bool bPulsa, FString& Ayuda, TWeakObjectPtr<AMuestraVendible>& Mano, int32 Quien, int32& Dinero);
	/** Objetivos y aviso del momento, ya en el idioma elegido. */
	void Misiones(TArray<TPair<FString,bool>>& Filas) const;
	FString AvisoHud() const;

	AEstadoSaldo* Estado() const;
	AMuestraVendible* SoltarBotin(int32 Cual, const FVector& Mundo, bool bEmpujar = true);
	void JefeVencido();
	void FijarCintas(bool bSi);
	void EmpezarCierre();
	/** Clientes que pide el Gerente. */
	void LlamarClientes(int32 Cuantos);
	/** A donde corre la horda ahora: nodo y punto. false si no hay oferta. */
	bool DestinoHorda(int32& Nodo, FVector& Punto) const;
	/** Grafo de pasillos en coordenadas del mundo. */
	FVector Nodo(int32 I) const;
	int32 NodoCercano(const FVector& Mundo) const;
	int32 SiguienteNodo(int32 De, int32 A) const;
	int32 VecinoAlAzar(int32 De) const;
	int32 NumNodos() const;
	/** Muestra suelta mas cercana, para el acaparador. */
	AMuestraVendible* BotinSuelto(const FVector& Mundo, float Radio) const;
	/** El Saldo Final donde esta ese actor, o nada. */
	static APlanetaSaldo* De(const AActor* Quien);
	/** 0 o 1: a que jugador pertenece ese personaje. */
	static int32 QuienEs(const APawn* P);
	/** Parpadeo comun a la lampara y a su luz. */
	static float Falla(const FVector& Sitio, float T);

#if !UE_BUILD_SHIPPING
	/** Pone linterna, tarjetas u oferta sin esperar (pruebas y fotos). */
	void ForzarQA(int32 Que);
	void AuditarQA() const;
	int32 Vivos() const;
	static FString ClaridadQA(const APawn* P,float& Min,float& Max);
	FVector ParpadeoQA() const;
	const TArray<TWeakObjectPtr<AClienteSaldo>>& ListaQA() const { return Clientes; }
#endif

private:
	UPROPERTY() TObjectPtr<USceneComponent> Raiz;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Choques;
	UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> Visibles;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Afiches;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Rotulos;
	TArray<FString> NombresRotulo;
	UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> Lamparas;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Neones;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Rellenos;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Linternas;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Tarjeta[2];
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Puerta;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Televisor;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Etiqueta;
	UPROPERTY() TObjectPtr<UPointLightComponent> LuzOferta;
	UPROPERTY() TObjectPtr<UPointLightComponent> LuzAlarma;
	UPROPERTY() TObjectPtr<UPointLightComponent> LuzVecina;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Cortinas;
	UPROPERTY() TObjectPtr<class UPostProcessComponent> Ambiente;

	TWeakObjectPtr<ANaveExterior> NaveAterrizada;
	mutable TWeakObjectPtr<AEstadoSaldo> EstadoVisto;
	TArray<TWeakObjectPtr<AClienteSaldo>> Clientes;
	TWeakObjectPtr<AClienteSaldo> Gerente;
	TArray<TWeakObjectPtr<USceneComponent>> Cielo;
	TArray<TArray<uint8>> Rutas;
	TArray<TArray<uint8>> Vecinos;

	bool bRepartido = false;
	bool bDentro = false;
	bool bPuertaVista = false;
	bool bIdiomaVisto = false;
	float Tiempo = 0.f, FinFase = 60.f, FinAlarma = 0.f, FinCoccion = 0.f, Refuerzo = 40.f, AvanceEtiqueta = 0.f, Revisar = 0.f;
	float InicioCierre = 0.f, ProximoGolpe = 0.f, AperturaPuerta = 0.f, ProximaAlarma = 0.f, Llamada = 0.f;
	int32 PlatoEnOlla = 0, UltimaOferta = -1, NivelVisto = 0;
	uint8 FaseVista = 0, AlarmaVista = 0, LinternasVistas = 0;
	bool bQuitandoEtiqueta = false;

	void Armar();
	void ArmarLuces();
	void ArmarRutas();
	UStaticMeshComponent* Pieza(const FString& Malla, const FVector& Lugar, float Giro, float Escala = 1.f);
	UInstancedStaticMeshComponent* Lote(const FString& Malla, const TCHAR* Material);
	USpotLightComponent* Foco(const FVector& Lugar, const FLinearColor& Color, float Candelas, float Radio, float Cono);
	UPointLightComponent* Punto(const FVector& Lugar, const FLinearColor& Color, float Candelas, float Radio);
	void PonerIdioma();
	void Repartir();
	void Limpiar();
	AClienteSaldo* Crear(int32 Tipo, const FVector& Local, float Giro, int32 Pose = 0);
	void Dirigir(float Dt);
	void AnunciarOferta(int32 Local);
	void Mostrar(float Dt);
	void Ambientar(bool bSi);
	void QuitarCielo(bool bSi);
	void TaparLoAjeno(bool bSi);
	TArray<TWeakObjectPtr<AActor>> Ajenos;
	void LlevarLinternas();
	/** Los personajes traen la luz pintada: aqui se oscurecen segun la que haya donde estan. */
	void SombrearPersonajes(float Dt);
	float LuzEn(const APawn* P) const;
	TMap<TWeakObjectPtr<UKitFilo>,float> Claridades;
	void Arrastrar();
	bool HayJugadores(float* Cerca = nullptr, const FVector* Lugar = nullptr) const;
	FVector M(const FVector& Local) const { return GetActorTransform().TransformPosition(Local); }
	FVector L(const FVector& Mundo) const { return GetActorTransform().InverseTransformPosition(Mundo); }
	static bool EnRed();
};
