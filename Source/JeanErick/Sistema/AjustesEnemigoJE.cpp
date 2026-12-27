#include "AjustesEnemigoJE.h"

#include "AracnidoVeta.h"
#include "EnemigoJE.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "MonstruoPrueba.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	using FTabla = TMap<FName, TMap<FString, float>>;

	/** Lo que se esta usando y lo que hay en el archivo. */
	FTabla Actual, Guardado;
	bool bLeido = false;

	void LeerArchivo()
	{
		if (bLeido) return;
		bLeido = true;
		TArray<FString> Lineas;
		const FString Propio = AjustesEnemigoJE::Propio();
		const FString Origen = FPaths::FileExists(Propio) ? Propio : AjustesEnemigoJE::Archivo();
		FFileHelper::LoadFileToStringArray(Lineas, *Origen);
		FName Seccion;
		int32 Leidos = 0;
		for (FString& L : Lineas)
		{
			L.TrimStartAndEndInline();
			if (L.IsEmpty() || L.StartsWith(TEXT(";"))) continue;
			if (L.StartsWith(TEXT("[")) && L.EndsWith(TEXT("]")))
			{
				Seccion = FName(*L.Mid(1, L.Len() - 2));
				continue;
			}
			FString Clave, Numero;
			if (Seccion.IsNone() || !L.Split(TEXT("="), &Clave, &Numero) || Clave.IsEmpty() || !Numero.IsNumeric()) continue;
			Actual.FindOrAdd(Seccion).Add(Clave.TrimEnd(), FCString::Atof(*Numero));
			++Leidos;
		}
		Guardado = Actual;
		UE_LOG(LogTemp, Display, TEXT("ENEMIGOS_AJUSTES leidos=%d archivo=%s"), Leidos, *Origen);
	}

	/** Datos de cada tipo tal como salen del codigo, sin ajustes. */
	const UDatosEnemigoJE* DeFabrica(FName Tipo)
	{
		static TMap<FName, TStrongObjectPtr<UDatosEnemigoJE>> Cache;
		if (const auto* Hay = Cache.Find(Tipo)) return Hay->Get();
		auto* D = NewObject<UDatosEnemigoJE>(GetTransientPackage());
		// El mismo codigo que llena a los de verdad. El rango y la casta se prestan un momento a la plantilla de la clase.
		if (Tipo == TEXT("Fundidor")) GetDefault<AFundidorVeta>()->DatosDeFabrica(D);
		else if (Tipo == TEXT("Polilla")) GetDefault<APolillaVeta>()->DatosDeFabrica(D);
		else if (Tipo == TEXT("Huso") || Tipo == TEXT("Viuda") || Tipo == TEXT("Nahra"))
		{
			auto* A = GetMutableDefault<AAracnidoVeta>();
			TGuardValue<AAracnidoVeta::ECasta> Presta(A->Casta, Tipo == TEXT("Huso") ? AAracnidoVeta::ECasta::Huso
				: Tipo == TEXT("Viuda") ? AAracnidoVeta::ECasta::Viuda : AAracnidoVeta::ECasta::Matriarca);
			A->DatosDeFabrica(D);
		}
		else
		{
			auto* M = GetMutableDefault<AMonstruoPrueba>();
			TGuardValue<ETipoEnemigoJE> Presta(M->RangoVeta, Tipo == TEXT("Centinela") ? ETipoEnemigoJE::MiniJefe
				: Tipo == TEXT("Iria") ? ETipoEnemigoJE::Jefe : ETipoEnemigoJE::Normal);
			M->DatosDeFabrica(D);
		}
		Cache.Add(Tipo, TStrongObjectPtr<UDatosEnemigoJE>(D));
		return D;
	}

	bool Tira(FName Tipo) { return Tipo == TEXT("Fundidor") || Tipo == TEXT("Polilla"); }

	TArray<FParametroEnemigoJE> Crear(FName Tipo)
	{
		using D = UDatosEnemigoJE;
		using A = FAtaqueEnemigoJE;
		using F = FFaseEnemigoJE;
		TArray<FParametroEnemigoJE> L;
		FString GES, GEN;
		auto Grupo = [&](const FString& ES, const FString& EN) { GES = ES; GEN = EN; };
		auto Base = [&](const FString& Clave, const TCHAR* ES, const TCHAR* EN, float Min, float Max, float Paso, const TCHAR* U) -> FParametroEnemigoJE&
		{
			FParametroEnemigoJE& P = L.AddDefaulted_GetRef();
			P.Clave = Clave; P.ES = ES; P.EN = EN; P.GrupoES = GES; P.GrupoEN = GEN;
			P.Min = Min; P.Max = Max; P.Paso = Paso; P.Unidad = U;
			return P;
		};
		auto Campo = [&](const TCHAR* Clave, const TCHAR* ES, const TCHAR* EN, float D::* M, float Min, float Max, float Paso, const TCHAR* U = TEXT(""))
		{
			auto& P = Base(Clave, ES, EN, Min, Max, Paso, U);
			P.Leer = [M](const D& X) { return X.*M; };
			P.Escribir = [M](D& X, float V) { X.*M = V; };
		};

		Grupo(TEXT("Percepción"), TEXT("Perception"));
		Campo(TEXT("RadioDeteccion"), TEXT("Radio de visión"), TEXT("Vision radius"), &D::RadioDeteccion, 100, 8000, 50, TEXT("cm"));
		Campo(TEXT("AnguloVision"), TEXT("Ángulo de visión"), TEXT("Vision angle"), &D::AnguloVision, 30, 360, 10, TEXT("°"));
		Campo(TEXT("AlturaVision"), TEXT("Diferencia de altura"), TEXT("Height reach"), &D::AlturaVision, 100, 1500, 10, TEXT("cm"));
		Campo(TEXT("RadioOido"), TEXT("Oye correr a"), TEXT("Hears sprinting at"), &D::RadioOido, 0, 6000, 50, TEXT("cm"));
		Campo(TEXT("RadioAlerta"), TEXT("Avisa a otros a"), TEXT("Alerts allies within"), &D::RadioAlerta, 0, 6000, 50, TEXT("cm"));

		Grupo(TEXT("Persecución"), TEXT("Chase"));
		Campo(TEXT("Velocidad"), TEXT("Velocidad"), TEXT("Speed"), &D::Velocidad, 0, 1500, 5, TEXT("cm/s"));
		Campo(TEXT("Giro"), TEXT("Rapidez de giro"), TEXT("Turn rate"), &D::Giro, .5f, 40, .5f);
		Campo(TEXT("RadioOlvido"), TEXT("Deja de verte a"), TEXT("Loses you beyond"), &D::RadioOlvido, 200, 12000, 50, TEXT("cm"));
		Campo(TEXT("Rastreo"), TEXT("Te sigue sin verte"), TEXT("Tracks without sight"), &D::Rastreo, 0, 15, .1f, TEXT("s"));
		Campo(TEXT("Memoria"), TEXT("Tiempo de búsqueda"), TEXT("Search time"), &D::Memoria, 0, 60, .5f, TEXT("s"));
		Campo(TEXT("RitmoBusqueda"), TEXT("Ritmo al buscar"), TEXT("Search pace"), &D::RitmoBusqueda, .1f, 1.5f, .05f, TEXT("×"));
		Campo(TEXT("Territorio"), TEXT("Territorio (0 = sin límite)"), TEXT("Territory (0 = no limit)"), &D::Territorio, 0, 20000, 100, TEXT("cm"));
		if (Tira(Tipo))
			Campo(TEXT("DistanciaTirador"), TEXT("Se acerca hasta (del alcance)"), TEXT("Closes in to (of range)"), &D::DistanciaTirador, .1f, 1, .05f, TEXT("×"));

		Grupo(TEXT("Vida y resistencia"), TEXT("Health and resistance"));
		Campo(TEXT("VidaMax"), TEXT("Vida"), TEXT("Health"), &D::VidaMax, 1, 20000, 5);
		Campo(TEXT("Defensa"), TEXT("Defensa"), TEXT("Defense"), &D::Defensa, 0, 500, 5);
		Campo(TEXT("Aguante"), TEXT("Aguante (0 = no se tambalea)"), TEXT("Poise (0 = never staggers)"), &D::Aguante, 0, 2000, 5);
		Campo(TEXT("DuracionStagger"), TEXT("Tiempo tambaleándose"), TEXT("Stagger time"), &D::DuracionStagger, 0, 10, .1f, TEXT("s"));
		Campo(TEXT("ResistenciaEmpuje"), TEXT("Resiste empujones"), TEXT("Knockback resistance"), &D::ResistenciaEmpuje, 0, 1, .05f);
		Campo(TEXT("ResistenciaAturdir"), TEXT("Resiste aturdimiento"), TEXT("Stun resistance"), &D::ResistenciaAturdir, 0, 1, .05f);

		Grupo(TEXT("Ritmo de ataque"), TEXT("Attack rhythm"));
		{
			auto& Min = Base(TEXT("PausaMin"), TEXT("Pausa mínima"), TEXT("Shortest pause"), 0, 10, .05f, TEXT("s"));
			Min.Leer = [](const D& X) { return float(X.PausaEntreAtaques.X); };
			Min.Escribir = [](D& X, float V) { X.PausaEntreAtaques.X = V; };
		}
		{
			auto& Max = Base(TEXT("PausaMax"), TEXT("Pausa máxima"), TEXT("Longest pause"), 0, 10, .05f, TEXT("s"));
			Max.Leer = [](const D& X) { return float(X.PausaEntreAtaques.Y); };
			Max.Escribir = [](D& X, float V) { X.PausaEntreAtaques.Y = V; };
		}

		const D* Original = DeFabrica(Tipo);
		for (int32 I = 0; I < Original->Ataques.Num(); ++I)
		{
			const A& Este = Original->Ataques[I];
			const bool Disparo = Tira(Tipo) || Este.bEsquirla;
			Grupo(TEXT("Ataque: ") + Este.Nombre.ToString(), TEXT("Attack: ") + Este.Nombre.ToString());
			auto Ataque = [&](const TCHAR* Clave, const TCHAR* ES, const TCHAR* EN, float A::* M, float Min, float Max, float Paso, const TCHAR* U = TEXT(""))
			{
				auto& P = Base(FString::Printf(TEXT("Ataque%d.%s"), I, Clave), ES, EN, Min, Max, Paso, U);
				P.Leer = [M, I](const D& X) { return X.Ataques.IsValidIndex(I) ? X.Ataques[I].*M : 0.f; };
				P.Escribir = [M, I](D& X, float V) { if (X.Ataques.IsValidIndex(I)) X.Ataques[I].*M = V; };
			};
			Ataque(TEXT("Dano"), TEXT("Daño"), TEXT("Damage"), &A::Dano, 0, 500, 1);
			Ataque(TEXT("DistanciaParaUsar"), TEXT("Ataca desde"), TEXT("Attacks from"), &A::DistanciaParaUsar, 50, 4000, 10, TEXT("cm"));
			Ataque(TEXT("DistanciaMinima"), TEXT("Distancia mínima"), TEXT("Minimum distance"), &A::DistanciaMinima, 0, 3000, 10, TEXT("cm"));
			if (Este.Forma == EFormaAtaqueEnemigoJE::Embestida)
				Ataque(TEXT("DistanciaEmbestida"), TEXT("Recorrido de la embestida"), TEXT("Charge length"), &A::DistanciaEmbestida, 50, 3000, 10, TEXT("cm"));
			else
				Ataque(TEXT("AlcanceGolpe"), TEXT("Alcance del golpe"), TEXT("Hit reach"), &A::AlcanceGolpe, 50, 4000, 10, TEXT("cm"));
			if (Disparo)
			{
				if (I == 0 && Tira(Tipo))
					Campo(TEXT("Punteria"), TEXT("Se adelanta a tu carrera"), TEXT("Leads your movement"), &D::Punteria, 0, 1, .05f, TEXT("×"));
				Ataque(TEXT("VelocidadProyectil"), TEXT("Velocidad del proyectil"), TEXT("Projectile speed"), &A::VelocidadProyectil, 200, 5000, 25, TEXT("cm/s"));
			}
			else if (Este.Forma == EFormaAtaqueEnemigoJE::Frontal)
				Ataque(TEXT("AnchoArco"), TEXT("Puntería (1 = solo al frente)"), TEXT("Arc (1 = straight ahead)"), &A::AnchoArco, -1, 1, .02f);
			Ataque(TEXT("Telegrafo"), TEXT("Aviso antes de pegar"), TEXT("Wind-up"), &A::Telegrafo, .1f, 5, .02f, TEXT("s"));
			Ataque(TEXT("Recuperacion"), TEXT("Descanso después"), TEXT("Recovery"), &A::Recuperacion, 0, 5, .05f, TEXT("s"));
			Ataque(TEXT("Enfriamiento"), TEXT("Tiempo para repetirlo"), TEXT("Cooldown"), &A::Enfriamiento, 0, 30, .1f, TEXT("s"));
			if (Original->Ataques.Num() > 1)
				Ataque(TEXT("Peso"), TEXT("Frecuencia (0 = nunca)"), TEXT("Frequency (0 = never)"), &A::Peso, 0, 10, .1f);
		}
		for (int32 I = 0; I < Original->Fases.Num(); ++I)
		{
			Grupo(FString::Printf(TEXT("Fase %d"), I + 2), FString::Printf(TEXT("Phase %d"), I + 2));
			auto Fase = [&](const TCHAR* Clave, const TCHAR* ES, const TCHAR* EN, float F::* M, float Min, float Max)
			{
				auto& P = Base(FString::Printf(TEXT("Fase%d.%s"), I, Clave), ES, EN, Min, Max, .01f, TEXT("×"));
				P.Leer = [M, I](const D& X) { return X.Fases.IsValidIndex(I) ? X.Fases[I].*M : 0.f; };
				P.Escribir = [M, I](D& X, float V) { if (X.Fases.IsValidIndex(I)) X.Fases[I].*M = V; };
			};
			Fase(TEXT("UmbralVida"), TEXT("Empieza con esta vida"), TEXT("Starts at this health"), &F::UmbralVida, 0, 1);
			Fase(TEXT("MultVelocidad"), TEXT("Velocidad"), TEXT("Speed"), &F::MultVelocidad, .1f, 4);
			Fase(TEXT("MultDano"), TEXT("Daño"), TEXT("Damage"), &F::MultDano, 0, 5);
			Fase(TEXT("MultTelegrafo"), TEXT("Aviso antes de pegar"), TEXT("Wind-up"), &F::MultTelegrafo, .2f, 3);
		}
		return L;
	}

	void Repartir(UWorld* Mundo, FName Tipo, const FParametroEnemigoJE& P, float V)
	{
		if (!Mundo) return;
		for (TActorIterator<AEnemigoJE> It(Mundo); It; ++It)
			if (It->ClaveAjustes() == Tipo) It->Reajustar(P, V);
	}

	const float* Buscar(const FTabla& T, FName Tipo, const FString& Clave)
	{
		const auto* S = T.Find(Tipo);
		return S ? S->Find(Clave) : nullptr;
	}
}

FString AjustesEnemigoJE::Archivo()
{
	FString Otro;
	if (FParse::Value(FCommandLine::Get(), TEXT("AjustesEnemigos="), Otro)) return Otro;
	return FPaths::ProjectConfigDir() / TEXT("DefaultEnemigos.ini");
}

FString AjustesEnemigoJE::Propio()
{
#if WITH_EDITOR
	return Archivo();
#else
	// Empaquetado, Config va dentro del .pak y no se puede escribir: lo guardado queda con la partida, en esta PC.
	FString Otro;
	return FParse::Value(FCommandLine::Get(), TEXT("AjustesEnemigos="), Otro) ? Otro : FPaths::ProjectSavedDir() / TEXT("Enemigos.ini");
#endif
}

const TArray<AjustesEnemigoJE::FTipo>& AjustesEnemigoJE::Tipos()
{
	static const TArray<FTipo> T = {
		{ TEXT("Acechador"), TEXT("Acechador"), TEXT("Stalker"), 0 },
		{ TEXT("Fundidor"), TEXT("Fundidor"), TEXT("Smelter"), 1 },
		{ TEXT("Polilla"), TEXT("Polilla"), TEXT("Moth"), 2 },
		{ TEXT("Huso"), TEXT("Huso"), TEXT("Huso"), 3 },
		{ TEXT("Viuda"), TEXT("Viuda"), TEXT("Widow"), 4 },
		{ TEXT("Centinela"), TEXT("Centinela"), TEXT("Sentinel"), 9 },
		{ TEXT("Iria"), TEXT("Iria"), TEXT("Iria"), 10 },
		{ TEXT("Nahra"), TEXT("Nahra"), TEXT("Nahra"), 5 } };
	return T;
}

const TArray<FParametroEnemigoJE>& AjustesEnemigoJE::Parametros(FName Tipo)
{
	// Cada lista vive en su propio bloque: el panel guarda referencias mientras se crean las demas.
	static TMap<FName, TUniquePtr<TArray<FParametroEnemigoJE>>> Listas;
	auto& L = Listas.FindOrAdd(Tipo);
	if (!L) L = MakeUnique<TArray<FParametroEnemigoJE>>(Crear(Tipo));
	return *L;
}

float AjustesEnemigoJE::Fabrica(FName Tipo, const FParametroEnemigoJE& P)
{
	return P.Leer(*DeFabrica(Tipo));
}

float AjustesEnemigoJE::Valor(FName Tipo, const FParametroEnemigoJE& P)
{
	LeerArchivo();
	const float* V = Buscar(Actual, Tipo, P.Clave);
	return V ? FMath::Clamp(*V, P.Min, P.Max) : Fabrica(Tipo, P);
}

void AjustesEnemigoJE::Fijar(UWorld* Mundo, FName Tipo, const FParametroEnemigoJE& P, float Nuevo)
{
	if (!FMath::IsFinite(Nuevo)) return;
	LeerArchivo();
	const float Original = Fabrica(Tipo, P);
	// Quitar los restos de coma flotante de sumar pasos con la rueda.
	const float V = FMath::Clamp(FMath::RoundToFloat(Nuevo * 1000.f) / 1000.f, P.Min, P.Max);
	if (FMath::IsNearlyEqual(V, Original, .0006f))
	{
		if (auto* S = Actual.Find(Tipo)) S->Remove(P.Clave);
		Repartir(Mundo, Tipo, P, Original);
		return;
	}
	Actual.FindOrAdd(Tipo).Add(P.Clave, V);
	Repartir(Mundo, Tipo, P, V);
}

void AjustesEnemigoJE::Aplicar(FName Tipo, UDatosEnemigoJE& Datos)
{
	LeerArchivo();
	const auto* S = Actual.Find(Tipo);
	if (!S || S->IsEmpty()) return;
	for (const FParametroEnemigoJE& P : Parametros(Tipo))
		if (const float* V = S->Find(P.Clave)) P.Escribir(Datos, FMath::Clamp(*V, P.Min, P.Max));
}

int32 AjustesEnemigoJE::Cambiados(FName Tipo)
{
	LeerArchivo();
	const auto* S = Actual.Find(Tipo);
	return S ? S->Num() : 0;
}

int32 AjustesEnemigoJE::SinGuardar()
{
	LeerArchivo();
	int32 N = 0;
	for (const auto& S : Actual)
		for (const auto& V : S.Value)
		{
			const float* G = Buscar(Guardado, S.Key, V.Key);
			if (!G || !FMath::IsNearlyEqual(*G, V.Value, .0006f)) ++N;
		}
	for (const auto& S : Guardado)
		for (const auto& V : S.Value)
			if (!Buscar(Actual, S.Key, V.Key)) ++N;
	return N;
}

void AjustesEnemigoJE::Restaurar(UWorld* Mundo, FName Tipo)
{
	LeerArchivo();
	Actual.Remove(Tipo);
	for (const FParametroEnemigoJE& P : Parametros(Tipo)) Repartir(Mundo, Tipo, P, Fabrica(Tipo, P));
}

void AjustesEnemigoJE::Descartar(UWorld* Mundo)
{
	LeerArchivo();
	Actual = Guardado;
	for (const FTipo& T : Tipos())
		for (const FParametroEnemigoJE& P : Parametros(T.Clave)) Repartir(Mundo, T.Clave, P, Valor(T.Clave, P));
}

bool AjustesEnemigoJE::Guardar()
{
	LeerArchivo();
	FString Texto = TEXT("; Valores de los enemigos que cambian respecto al codigo. Los escribe el panel de pruebas (F7 > Enemigos > Guardar).\n")
		TEXT("; Todas las copias del juego los leen al arrancar. Para compartirlos hay que subir este archivo con Git.\n");
	// Siempre en el mismo orden, para que Git muestre solo lo que cambio.
	FTabla Orden = Actual;
	Orden.KeySort([](FName A, FName B) { return A.LexicalLess(B); });
	for (auto& S : Orden)
	{
		if (S.Value.IsEmpty()) continue;
		S.Value.KeySort([](const FString& A, const FString& B) { return A < B; });
		Texto += FString::Printf(TEXT("\n[%s]\n"), *S.Key.ToString());
		for (const auto& V : S.Value) Texto += V.Key + TEXT("=") + FString::SanitizeFloat(V.Value, 0) + TEXT("\n");
	}
	if (!FFileHelper::SaveStringToFile(Texto, *Propio(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) return false;
	Guardado = Actual;
	UE_LOG(LogTemp, Display, TEXT("ENEMIGOS_AJUSTES guardados en %s"), *Propio());
	return true;
}
