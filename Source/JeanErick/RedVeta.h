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
