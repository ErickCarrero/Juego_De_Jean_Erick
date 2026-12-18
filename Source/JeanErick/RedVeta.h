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
private:
	TWeakObjectPtr<class APlanetaMinas> Mina;
	float Espera=0;
	float Ultimo=-1;
	float Uso=-1;
	uint8 Anterior=0;
	bool Iniciado=false;
};
