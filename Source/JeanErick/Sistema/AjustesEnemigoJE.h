// Ajustes de cada enemigo: vision, persecucion, vida, ataques y fases.
//
// Los valores de fabrica estan en LlenarDatosPorDefecto de cada enemigo. Config/DefaultEnemigos.ini guarda solo
// lo que el equipo cambio, y todas las copias del juego lo leen al arrancar. El panel de pruebas (F7) cambia los
// valores en vivo y escribe ese archivo. Con [JeanErick.Equipo] EnviarAjustes=True en DefaultGame.ini, Guardar tambien manda
// esos numeros (y solo esos) a la rama del equipo con Tools/EnviarAjustes.ps1; si no, hay que subirlo con Git.
//   -AjustesEnemigos=C:/ruta/archivo.ini   usa otro archivo (pruebas automaticas)
#pragma once

#include "CoreMinimal.h"

class UDatosEnemigoJE;
class UWorld;

/** Un valor ajustable: como se llama, entre que limites va y donde vive dentro de los datos. */
struct JEANERICK_API FParametroEnemigoJE
{
	/** Nombre en el archivo. No cambiarlo: los valores guardados dejarian de aplicarse. */
	FString Clave;
	const TCHAR* ES = TEXT("");
	const TCHAR* EN = TEXT("");
	FString GrupoES;
	FString GrupoEN;
	float Min = 0.f;
	float Max = 1.f;
	float Paso = 1.f;
	const TCHAR* Unidad = TEXT("");
	TFunction<float(const UDatosEnemigoJE&)> Leer;
	TFunction<void(UDatosEnemigoJE&, float)> Escribir;
};

namespace AjustesEnemigoJE
{
	struct FTipo
	{
		FName Clave;
		const TCHAR* ES;
		const TCHAR* EN;
		/** Numero que usa el panel para hacerlo aparecer (-1 = no se invoca). */
		int32 Invocar;
	};

	JEANERICK_API const TArray<FTipo>& Tipos();
	JEANERICK_API const TArray<FParametroEnemigoJE>& Parametros(FName Tipo);

	JEANERICK_API float Fabrica(FName Tipo, const FParametroEnemigoJE& P);
	JEANERICK_API float Valor(FName Tipo, const FParametroEnemigoJE& P);
	/** Cambia el valor y lo aplica a los enemigos vivos de ese tipo. */
	JEANERICK_API void Fijar(UWorld* Mundo, FName Tipo, const FParametroEnemigoJE& P, float Nuevo);
	/** Pone en unos datos recien creados todo lo ajustado de ese tipo. */
	JEANERICK_API void Aplicar(FName Tipo, UDatosEnemigoJE& Datos);

	/** Valores que difieren de la fabrica, y valores que aun no estan en el archivo. */
	JEANERICK_API int32 Cambiados(FName Tipo);
	JEANERICK_API int32 SinGuardar();
	JEANERICK_API void Restaurar(UWorld* Mundo, FName Tipo);
	/** Vuelve a lo ultimo guardado. */
	JEANERICK_API void Descartar(UWorld* Mundo);
	JEANERICK_API bool Guardar();
	/** Si Guardar los manda tambien a la rama del equipo. */
	JEANERICK_API bool EnvioActivo();
	/** Reintenta lo que no llego (sin red, por ejemplo). Se llama al abrir el panel. */
	JEANERICK_API void ReintentarEnvio();
	/** Frase para el panel: enviando, llego, falta o lo cambio otra persona. Vacia si no hay nada que decir. */
	JEANERICK_API FString EstadoEnvio(bool bIngles);
	JEANERICK_API FString Archivo();
	/** Donde escribe Guardar: Config del proyecto con el editor, la carpeta de guardado en la version de doble clic. */
	JEANERICK_API FString Propio();
}
