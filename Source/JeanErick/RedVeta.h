#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RedVeta.generated.h"

UCLASS()
class APartidaVeta : public AGameModeBase
{
	GENERATED_BODY()
public:
	APartidaVeta();
	virtual void PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
};

UCLASS()
class ABotinRedVeta : public AActor
{
	GENERATED_BODY()
public:
	ABotinRedVeta();
	static void Crear(AActor* Mina,FVector Local,int32 Grado,bool Cofre);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(ReplicatedUsing=Mostrar) int32 Tipo=-1; // 0..2 llave, 3..5 cofre, 6..8 abierto
	UFUNCTION() void Mostrar();
	bool Alcance(ACharacter* P) const;
private:
	TWeakObjectPtr<class UStaticMeshComponent> Tapa;
	bool Creado=false;
};

UCLASS()
class ACargaPatrulla : public AActor
{
	GENERATED_BODY()
public:
	ACargaPatrulla();
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(Replicated) FString Nombre;
	UPROPERTY(Replicated) int32 Valor=0;
	UPROPERTY(Replicated) FVector Escala=FVector(.32,.32,.41);
	UPROPERTY(Replicated) bool Viva=false;
	UPROPERTY(Replicated) FVector_NetQuantize10 Lugar;
	UPROPERTY(Replicated) FRotator Giro=FRotator::ZeroRotator;
	UPROPERTY(Replicated) TObjectPtr<ACharacter> Mano;
	UPROPERTY(Replicated) bool EnVagon=false;
	TWeakObjectPtr<class AMuestraVendible> Pieza;
	void Vincular(AMuestraVendible* M);
	bool Cerca(ACharacter* P) const;
};

UCLASS()
class AExploradorVeta : public AActor
{
	GENERATED_BODY()
public:
	AExploradorVeta();
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(Replicated) TObjectPtr<ACharacter> Cuerpo;
	UPROPERTY(Replicated) bool Arquero=false;
	UPROPERTY(Replicated) float Salud=100;
	UPROPERTY(Replicated) uint8 Acciones=0;
	UPROPERTY(Replicated) bool Montado=false;
	UPROPERTY(Replicated) bool Conduce=false;
	UPROPERTY(Replicated) FVector_NetQuantize10 UbicacionFilo;
	UPROPERTY(Replicated) float RelojEquipo=0;
	UPROPERTY(Replicated) int32 NivelEquipo=1;
	UPROPERTY(Replicated) FIntVector Claves=FIntVector::ZeroValue;
	UFUNCTION(Server,Reliable) void Abrir(ABotinRedVeta* B);
	UFUNCTION(Client,Reliable) void Premiar(const FString& Id);
	void Botin(float Hora,bool Local,class UKitFilo* K,APlayerController* PC);
	TWeakObjectPtr<ABotinRedVeta> Cercano;
	FString Ayuda,Aviso;
	float Hasta=0,ProximaBusqueda=0;
	bool PruebaSubio=false, PruebaBajo=false;
	UPROPERTY(Replicated) int32 Bajas=0;
	UPROPERTY(Replicated) FVector_NetQuantize10 CarroPos;
	UPROPERTY(Replicated) float CarroYaw=0;
	UFUNCTION(Server,Unreliable) void Enviar(uint8 Pulsos);
	UFUNCTION(Server,Reliable) void AlternarAsiento();

	// ---- Nave compartida (-RedNave) ----
	// El estado vive en el explorador de Filo: 0 en órbita, 1 posada en Veta-9.
	// Regla: la nave solo despega si cada jugador vivo está dentro. Un jugador muerto no la bloquea.
	static bool ModoNave();
	bool EnNave() const;
	UPROPERTY(ReplicatedUsing=CambioNave) uint8 Nave=0;
	UPROPERTY(Replicated) bool bEnVuelo=false;
	UFUNCTION() void CambioNave();
	/** 0 despegar desde la consola, 1 bajar por la escotilla, 2 subir por la rampa de Veta-9. */
	UFUNCTION(Server,Reliable) void Bordo(uint8 Accion);
	/** Fase 0 empieza el vuelo (fundido a negro), 1 termina; Texto es el aviso para el HUD. */
	UFUNCTION(Client,Reliable) void Cabeceo(uint8 Fase,const FString& Texto);
private:
	friend class SHudFilo;
	friend class APartidaVeta;
	// El anfitrión conserva las cuentas de la sesión. X = Filo, Y = Archer.
	UPROPERTY(Replicated) FIntPoint Creditos=FIntPoint::ZeroValue;
	UPROPERTY(Replicated) FIntPoint Aportes=FIntPoint::ZeroValue;
	UPROPERTY(Replicated) FIntPoint PorVender=FIntPoint::ZeroValue;
	FIntPoint Existencias=FIntPoint::ZeroValue;
	UPROPERTY(Replicated) int32 MetaCuota=300;
	bool EnRampa=false;
	void Liquidar(AExploradorVeta& Equipo,uint8 Accion);
	TWeakObjectPtr<class APlanetaMinas> Mina;
	TWeakObjectPtr<class ANaveBase> Base;
	AExploradorVeta* EquipoNave() const;
	FTransform PuestoNave() const;
	void Cabina(float Hora,UKitFilo* K,APlayerController* PC);
	void TerminarVuelo();
	float FinVuelo=0;
	int32 PasoNaveQA=0;
	float InicioNaveQA=0;
	void PruebaNave(float Hora);
	UPROPERTY(Replicated) int32 Bodega=0;
	UPROPERTY(Replicated) int32 ValorBodega=0;
	UPROPERTY(Replicated) int32 EnCarro=0;
	UPROPERTY(Replicated) FIntVector Maquinas=FIntVector(0,0,-1);
	FIntVector Visto=FIntVector(0,0,-1);
	UFUNCTION(Server,Reliable) void Operar(uint8 Accion,ACargaPatrulla* Objetivo);
	void Interacciones(float Hora,UKitFilo* K,APlayerController* PC);
	TWeakObjectPtr<ACargaPatrulla> EnMano;
	float UltimaOperacion=-2;
	int32 PasoQA=0;
	float InicioQA=0;
	int32 CorteRed=0;
	float Espera=0;
	float Ultimo=-1;
	float Uso=-1;
	uint8 Anterior=0;
	bool Iniciado=false;
};
