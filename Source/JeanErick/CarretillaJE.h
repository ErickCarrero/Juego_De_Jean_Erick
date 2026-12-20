#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CarretillaJE.generated.h"

class AEnemigoJE;
class AMuestraVendible;
class ANaveBase;
class UKitFilo;

UCLASS()
class ACarretillaJE : public AActor
{
	GENERATED_BODY()
public:
	ACarretillaJE();
	virtual void BeginPlay() override;
	void Aparcar(FVector Lugar, FRotator Giro);
	void Soltar();
	uint16 RodajeRed() const;
	void MostrarRodaje(uint16 Estado);
	bool Montar(ACharacter* C,bool Replica=false);
	bool TocarBocina(APawn* P);
	bool LibreParaViajar() const { return !Pasajero.IsValid(); }
	bool Bajar(bool Forzar=false);
	bool Lleva(const APawn* P) const;
	bool Agarrar(APawn* P);
	bool Guiar(APawn* P,float Lateral,float Avance);
	bool SobreVia() const { return bGuiado; }
	FString AyudaMarcha() const;
	void Actualizar(APawn* P,float Dt);
	bool Cerca(const APawn* P) const;
	bool Encima(const APawn* P) const;
	bool EnMango(const APawn* P) const;
	bool EnRampa() const;
	bool Empujando() const { return Conductor.IsValid(); }
	bool Guardar(AMuestraVendible* M);
	AMuestraVendible* Sacar();
	AMuestraVendible* UltimaCarga() const { return Carga.IsEmpty()?nullptr:Carga.Last().Get(); }
	int32 Descargar(ANaveBase* Nave);
	int32 Cantidad() const { return Carga.Num(); }
	FString EstadoCarga() const;
	bool Saquear(AEnemigoJE* M,float Dt,TFunctionRef<void(const FVector&)> Mover,float Rapidez);
	void Interrumpir(AEnemigoJE* M);
	static constexpr int32 Capacidad=6;
private:
	TArray<TWeakObjectPtr<AMuestraVendible>> Carga;
	TWeakObjectPtr<APawn> Conductor;
	TWeakObjectPtr<AEnemigoJE> Ladron;
	TWeakObjectPtr<AMuestraVendible> Robada;
	TWeakObjectPtr<UStaticMeshComponent> Chasis;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Ruedas;
	FVector Huida=FVector::ZeroVector;
	float GiroRuedas=0, Intento=0, TiempoHuida=0, Descanso=0;
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> PlataformaMovil;
	bool bGuiado=false;
	int32 Freno=0, LadoSalida=0;
	double InicioSalida=0., UltimoLateral=-1.;
	float OtraBocina=0;
	float Rodado=0.f,LibreHasta=0.f;
	TWeakObjectPtr<ACharacter> Pasajero;
	TWeakObjectPtr<class UAnimMontage> Viaje;
	FVector Asiento(const FVector& Centro,const FRotator& Giro) const;
	bool bFinDelante=false;
	bool Frenar(int32 Sentido,bool FinDelante=false);
	bool Situar(APawn* P,float Dt);
};
