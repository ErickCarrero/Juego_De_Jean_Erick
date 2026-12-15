// Atributos de un personaje (o enemigo) con Gameplay Ability System.
// Todo lo que las reliquias, cartas y pasivas pueden cambiar vive aqui, en un solo lugar.
//
// Los multiplicadores empiezan en 1 y las mejoras les SUMAN (estilo Risk of Rain 2: dos objetos de +15% dan +30%).
#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "AtributosJE.generated.h"

#define JE_ATRIBUTO(Clase, Prop) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(Clase, Prop) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(Prop) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(Prop) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(Prop)

UCLASS()
class JEANERICK_API UAtributosJE : public UAttributeSet
{
	GENERATED_BODY()

public:
	UAtributosJE();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	/** Los atributos que una mejora puede modificar (todos menos la vida actual y el dano entrante). */
	static const TArray<FGameplayAttribute>& Modificables();

	// Topes (ver PreAttributeChange). Valores totales: 1.6 = +60% sobre la base.
	static constexpr float TopeVelocidadMov = 1.6f;
	static constexpr float TopeMultSalto = 1.8f;
	static constexpr float TopeVelocidadAtaque = 1.8f;
	static constexpr float TopeReduccionEnfriamiento = 0.5f;

	/** Cuanto queda del dano despues de la defensa: 100 de defensa = la mitad del dano. */
	static float ReducirPorDefensa(float Dano, float Defensa);

	/** Vida actual. */
	UPROPERTY(BlueprintReadOnly, Category = "Atributos", ReplicatedUsing = OnRep_Vida)
	FGameplayAttributeData Vida;
	JE_ATRIBUTO(UAtributosJE, Vida)

	UPROPERTY(BlueprintReadOnly, Category = "Atributos", ReplicatedUsing = OnRep_VidaMax)
	FGameplayAttributeData VidaMax;
	JE_ATRIBUTO(UAtributosJE, VidaMax)

	/** Vida por segundo que se recupera (cuando el personaje lleva un rato sin recibir dano). */
	UPROPERTY(BlueprintReadOnly, Category = "Atributos", ReplicatedUsing = OnRep_Regeneracion)
	FGameplayAttributeData Regeneracion;
	JE_ATRIBUTO(UAtributosJE, Regeneracion)

	/** Armadura: 100 = recibes la mitad del dano, 300 = un cuarto. */
	UPROPERTY(BlueprintReadOnly, Category = "Atributos", ReplicatedUsing = OnRep_Defensa)
	FGameplayAttributeData Defensa;
	JE_ATRIBUTO(UAtributosJE, Defensa)

	/** Multiplicador de todo el dano que haces (1 = normal). */
	UPROPERTY(BlueprintReadOnly, Category = "Atributos", ReplicatedUsing = OnRep_MultDano)
	FGameplayAttributeData MultDano;
	JE_ATRIBUTO(UAtributosJE, MultDano)

	/** Probabilidad de critico (0 a 1). */
	UPROPERTY(BlueprintReadOnly, Category = "Atributos", ReplicatedUsing = OnRep_ProbCritico)
	FGameplayAttributeData ProbCritico;
	JE_ATRIBUTO(UAtributosJE, ProbCritico)

	/** Cuanto multiplica un critico (2 = doble). */
	UPROPERTY(BlueprintReadOnly, Category = "Atributos", ReplicatedUsing = OnRep_MultCritico)
	FGameplayAttributeData MultCritico;
	JE_ATRIBUTO(UAtributosJE, MultCritico)

	/** Velocidad de los ataques (1 = normal, 1.2 = 20% mas rapido). */
	UPROPERTY(BlueprintReadOnly, Category = "Atributos", ReplicatedUsing = OnRep_VelocidadAtaque)
	FGameplayAttributeData VelocidadAtaque;
	JE_ATRIBUTO(UAtributosJE, VelocidadAtaque)

	/** Velocidad de movimiento (1 = normal). */
	UPROPERTY(BlueprintReadOnly, Category = "Atributos", ReplicatedUsing = OnRep_VelocidadMov)
	FGameplayAttributeData VelocidadMov;
	JE_ATRIBUTO(UAtributosJE, VelocidadMov)

	/** Altura del salto (1 = normal). */
	UPROPERTY(BlueprintReadOnly, Category = "Atributos", ReplicatedUsing = OnRep_MultSalto)
	FGameplayAttributeData MultSalto;
	JE_ATRIBUTO(UAtributosJE, MultSalto)

	/** Reduccion de enfriamientos (0 a 0.9; 0.2 = las habilidades vuelven 20% antes). */
	UPROPERTY(BlueprintReadOnly, Category = "Atributos", ReplicatedUsing = OnRep_ReduccionEnfriamiento)
	FGameplayAttributeData ReduccionEnfriamiento;
	JE_ATRIBUTO(UAtributosJE, ReduccionEnfriamiento)

	/** Meta-atributo: un Gameplay Effect de dano escribe aqui y se descuenta de la vida (con la defensa). */
	UPROPERTY(BlueprintReadOnly, Category = "Atributos")
	FGameplayAttributeData DanoEntrante;
	JE_ATRIBUTO(UAtributosJE, DanoEntrante)

protected:
	UFUNCTION() void OnRep_Vida(const FGameplayAttributeData& Old);
	UFUNCTION() void OnRep_VidaMax(const FGameplayAttributeData& Old);
	UFUNCTION() void OnRep_Regeneracion(const FGameplayAttributeData& Old);
	UFUNCTION() void OnRep_Defensa(const FGameplayAttributeData& Old);
	UFUNCTION() void OnRep_MultDano(const FGameplayAttributeData& Old);
	UFUNCTION() void OnRep_ProbCritico(const FGameplayAttributeData& Old);
	UFUNCTION() void OnRep_MultCritico(const FGameplayAttributeData& Old);
	UFUNCTION() void OnRep_VelocidadAtaque(const FGameplayAttributeData& Old);
	UFUNCTION() void OnRep_VelocidadMov(const FGameplayAttributeData& Old);
	UFUNCTION() void OnRep_MultSalto(const FGameplayAttributeData& Old);
	UFUNCTION() void OnRep_ReduccionEnfriamiento(const FGameplayAttributeData& Old);
};
