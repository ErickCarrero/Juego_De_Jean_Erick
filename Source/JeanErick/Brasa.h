#pragma once

#include "Engine/StaticMesh.h"

// Brasa, el horno que camina (PROVISIONAL). Cifras y piezas compartidas entre el combate, el HUD y la ficha.
namespace BrasaJE
{
	constexpr float Vida=180.f;
	/** 35 quita un 26 % a cada golpe. */
	constexpr float Defensa=35.f;
	constexpr float Paso=.85f;
	constexpr float Puno[3]={40.f,40.f,90.f};
	constexpr float AlcancePuno=230.f;
	constexpr float AturdePuno=.8f;
	constexpr float DanoEscoria=60.f;
	constexpr float RadioEscoria=190.f;
	constexpr float SalpicaEscoria=30.f;
	constexpr float AlcanceEscoria=2000.f;
	constexpr float VelEscoria=2600.f;
	constexpr float RecargaEscoria=4.f;
	constexpr float LargoEmbestida=900.f;
	constexpr float DuraEmbestida=.6f;
	constexpr float DanoEmbestida=45.f;
	constexpr float DanoPared=35.f;
	constexpr float RecargaEmbestida=6.f;
	constexpr float DanoMartillo=90.f;
	constexpr float RadioMartillo=340.f;
	constexpr float AturdeMartillo=.9f;
	constexpr float RecargaMartillo=6.f;
	constexpr float VidaPuerta=8.f;
	constexpr float RecargaPuerta=12.f;
	/** Tamano de la puerta plantada: suelta mide 108 cm de ancho. */
	constexpr float TamPuerta=1.9f;
	constexpr float AltoPuerta=92.f;
	/** Media anchura que cubre la puerta plantada, y la que lleva en el brazo. */
	constexpr float AnchoPuerta=125.f;
	constexpr float AnchoGuardia=110.f;
	constexpr float AlcanceDesafio=1000.f;
	constexpr float Desafio=4.f;
	constexpr float RecargaDesafio=14.f;
	constexpr float EscudoAliado=30.f;
	constexpr float DuraEscudo=6.f;
	/** Calor, la pasiva: de 0 a 100. Sube al recibir, bloquear y pegar, y sube el dano de Brasa. */
	constexpr float Calor=100.f;
	constexpr float PorDano=.8f;
	constexpr float MinBloqueo=6.f;
	constexpr float PorPuno=5.f;
	constexpr float EsperaEnfria=5.f;
	constexpr float Enfria=6.f;
	constexpr float Blanco=8.f;
	constexpr float DanoBlanco=35.f;
	constexpr float RadioBlanco=260.f;
	constexpr float Frio=3.f;
	/** Salto que flota: el impulso crece mientras se mantiene la tecla. */
	constexpr float SaltoBase=300.f;
	constexpr float SaltoCrece=180.f;
	constexpr float SaltoDura=1.15f;
	constexpr float SaltoMinimo=.18f;

	inline float Potencia(float CalorActual) { return CalorActual>=80.f ? 1.6f : CalorActual>=40.f ? 1.3f : 1.f; }
	inline UStaticMesh* Malla(const TCHAR* Nombre)
	{
		return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Personajes/Brasa/%s.%s"),Nombre,Nombre));
	}
}
