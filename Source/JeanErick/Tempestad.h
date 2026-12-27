#pragma once

// Valores base compartidos entre el combate, el HUD y las fichas del selector.
namespace Tempestad
{
	constexpr float Paso = 500.f;
	constexpr float Aturdimiento = 1.5f;
	constexpr float DanoPaso = 48.f;
	constexpr float Daga = 38.f;
	constexpr float RecargaLluvia = 5.f;
	// Blink: cifras de Bungie para Destiny 2 (6.2.0), en centímetros y segundos.
	constexpr float BlinkLargo = 525.f;
	constexpr float BlinkBaja = 250.f;
	// Subida PROVISIONAL, más alta que en Destiny (2,5 m), para llegar al techo de la nave desde un salto.
	constexpr float BlinkAlto = 525.f;
	constexpr float BlinkRecarga = 2.2f;
	constexpr float DanoLluvia = 26.f;
	constexpr int Hojas = 12;
	constexpr int Saltos = 3;
	constexpr float Cadena = 650.f;
	constexpr float Fraccion = .45f;
	constexpr int Pulsos = 6;
	constexpr float Intervalo = .5f;
	constexpr float Quemadura = 5.f;
	constexpr float Sangrado = 6.f;
}
