#include "AjustesEnemigoJE.h"

#include "AracnidoVeta.h"
#include "Async/Async.h"
#include "EnemigoJE.h"
#include "../IdiomaJE.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "Misc/ConfigCacheIni.h"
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
		else if (Tipo == TEXT("Cria")) GetDefault<ACriaIria>()->DatosDeFabrica(D);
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
		if (Original->AlturaVuelo > 0.f)
		{
			Grupo(TEXT("Vuelo y crías"), TEXT("Flight and young"));
			Campo(TEXT("AlturaVuelo"), TEXT("Altura de vuelo (0 = no vuela)"), TEXT("Flight height (0 = never flies)"), &D::AlturaVuelo, 0, 260, 5, TEXT("cm"));
			Campo(TEXT("VelocidadVuelo"), TEXT("Velocidad de vuelo (0 = flota sobre su sitio)"), TEXT("Flight speed (0 = just hovers)"), &D::VelocidadVuelo, 0, 1100, 10, TEXT("cm/s"));
			Campo(TEXT("CriasPorLlamada"), TEXT("Crías por llamada (+1 por fase)"), TEXT("Young per call (+1 per phase)"), &D::CriasPorLlamada, 0, 6, 1);
			Campo(TEXT("MaxCrias"), TEXT("Crías vivas a la vez"), TEXT("Most young alive at once"), &D::MaxCrias, 0, 10, 1);
		}
		for (int32 I = 0; I < Original->Ataques.Num(); ++I)
		{
			const A& Este = Original->Ataques[I];
			const bool Disparo = Tira(Tipo) || Este.bEsquirla;
			Grupo(TEXT("Ataque: ") + Este.Nombre.ToString(), TEXT("Attack: ") + IdiomaJE::Tr(Este.Nombre.ToString()));
			auto Ataque = [&](const TCHAR* Clave, const TCHAR* ES, const TCHAR* EN, float A::* M, float Min, float Max, float Paso, const TCHAR* U = TEXT(""))
			{
				auto& P = Base(FString::Printf(TEXT("Ataque%d.%s"), I, Clave), ES, EN, Min, Max, Paso, U);
				P.Leer = [M, I](const D& X) { return X.Ataques.IsValidIndex(I) ? X.Ataques[I].*M : 0.f; };
				P.Escribir = [M, I](D& X, float V) { if (X.Ataques.IsValidIndex(I)) X.Ataques[I].*M = V; };
			};
			if (!Este.bLlama)
			{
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
			}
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
		{ TEXT("Cria"), TEXT("Cría de Iria"), TEXT("Iria's young"), 12 },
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
	const float V = FMath::Clamp(float(FMath::RoundToDouble(double(Nuevo) * 1000.0) / 1000.0), P.Min, P.Max);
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

namespace
{
	/** Un numero guardado que aun no llego a la rama del equipo. Vacio = sin ajuste, vale el del codigo. */
	struct FPorEnviar { FName Tipo; FString Clave; TOptional<float> Antes, Ahora; };
	TArray<FPorEnviar> PorEnviar;
	bool bPorEnviarLeido = false, bEnviando = false;
	enum class EEnvio : uint8 { Nada, Enviando, Llego, SinRed, SinPermiso, SinCarpeta };
	EEnvio Envio = EEnvio::Nada;
	TArray<FString> Choques;

	FString CampoEnvio(const TOptional<float>& V) { return V.IsSet() ? FString::SanitizeFloat(V.GetValue(), 0) : FString(TEXT("-")); }
	bool MismoEnvio(const TOptional<float>& A, const TOptional<float>& B)
	{
		return A.IsSet() == B.IsSet() && (!A.IsSet() || FMath::IsNearlyEqual(A.GetValue(), B.GetValue(), .0006f));
	}
	TOptional<float> EnTabla(const FTabla& T, FName Tipo, const FString& Clave)
	{
		const auto* S = T.Find(Tipo);
		const float* V = S ? S->Find(Clave) : nullptr;
		return V ? TOptional<float>(*V) : TOptional<float>();
	}
	FString ArchivoEnvio() { return FPaths::ProjectSavedDir() / TEXT("AjustesPorEnviar.txt"); }
	/** La version de doble clic no trae Git: usa la carpeta del proyecto que el juego de desarrollo apunto en esta PC. */
	FString NotaCarpeta() { return FPlatformMisc::GetEnvironmentVariable(TEXT("USERPROFILE")) / TEXT(".jeanerick-proyecto"); }

	void LeerPorEnviar()
	{
		if (bPorEnviarLeido) return;
		bPorEnviarLeido = true;
		TArray<FString> Lineas, P;
		FFileHelper::LoadFileToStringArray(Lineas, *ArchivoEnvio());
		for (const FString& L : Lineas)
		{
			L.ParseIntoArray(P, TEXT("\t"));
			if (P.Num() != 4) continue;
			FPorEnviar& E = PorEnviar.AddDefaulted_GetRef();
			E.Tipo = FName(*P[0]); E.Clave = P[1];
			if (P[2].IsNumeric()) E.Antes = FCString::Atof(*P[2]);
			if (P[3].IsNumeric()) E.Ahora = FCString::Atof(*P[3]);
		}
	}

	bool EscribirPorEnviar()
	{
		FString T;
		for (const FPorEnviar& E : PorEnviar)
			T += FString::Printf(TEXT("%s\t%s\t%s\t%s\n"), *E.Tipo.ToString(), *E.Clave, *CampoEnvio(E.Antes), *CampoEnvio(E.Ahora));
		if (T.IsEmpty()) { IFileManager::Get().Delete(*ArchivoEnvio(), false, true, true); return true; }
		return FFileHelper::SaveStringToFile(T, *ArchivoEnvio(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	/** Anota la diferencia entre lo que habia guardado y lo que se guarda ahora. */
	void AnotarPorEnviar(const FTabla& Viejo, const FTabla& Nuevo)
	{
		LeerPorEnviar();
		auto Anotar = [&](FName Tipo, const FString& Clave)
		{
			const TOptional<float> A = EnTabla(Viejo, Tipo, Clave), B = EnTabla(Nuevo, Tipo, Clave);
			if (MismoEnvio(A, B)) return;
			if (FPorEnviar* Hay = PorEnviar.FindByPredicate([&](const FPorEnviar& E) { return E.Tipo == Tipo && E.Clave == Clave; }))
			{
				Hay->Ahora = B; // lo que cree la rama sigue siendo el primer Antes
				return;
			}
			PorEnviar.Add({ Tipo, Clave, A, B });
		};
		for (const auto& S : Viejo) for (const auto& V : S.Value) Anotar(S.Key, V.Key);
		for (const auto& S : Nuevo) for (const auto& V : S.Value) Anotar(S.Key, V.Key);
		EscribirPorEnviar();
	}

	void Enviar(bool bSigue = false)
	{
		LeerPorEnviar();
		if (bEnviando || PorEnviar.IsEmpty()) return;
		FString Repo;
#if WITH_EDITOR
		Repo = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
#else
		FFileHelper::LoadFileToString(Repo, *NotaCarpeta());
		Repo.TrimStartAndEndInline();
#endif
		const FString Guion = Repo / TEXT("Tools/EnviarAjustes.ps1");
#if !UE_BUILD_SHIPPING
		FParse::Value(FCommandLine::Get(), TEXT("RepoAjustes="), Repo); // remoto de practica
#endif
		Repo.RemoveFromEnd(TEXT("/"));
		if (Repo.IsEmpty() || !FPaths::FileExists(Guion)) { Envio = EEnvio::SinCarpeta; return; }
		FString Rama;
		if (!GConfig->GetString(TEXT("JeanErick.Equipo"), TEXT("RamaAjustes"), Rama, GGameIni) || Rama.IsEmpty()) Rama = TEXT("main");
		const FString Pedido = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AjustesEnviando.txt"));
		const FString Respuesta = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AjustesRespuesta.txt"));
		if (!EscribirPorEnviar() || IFileManager::Get().Copy(*Pedido, *ArchivoEnvio()) != COPY_OK) { Envio = EEnvio::SinPermiso; return; }
		IFileManager::Get().Delete(*Respuesta, false, true, true);
		const FString Args = FString::Printf(TEXT("-NoProfile -NonInteractive -WindowStyle Hidden -ExecutionPolicy Bypass -File \"%s\" -Repo \"%s\" -Cambios \"%s\" -Resultado \"%s\" -Rama \"%s\""),
			*Guion, *Repo, *Pedido, *Respuesta, *Rama);
		bEnviando = true;
		Envio = EEnvio::Enviando;
		if (!bSigue) Choques.Reset(); // el segundo viaje no borra el aviso del primero
		Async(EAsyncExecution::Thread, [Args, Respuesta, Mandado = PorEnviar]()
		{
			// Aparte del juego: con mala conexion puede tardar.
			FProcHandle H = FPlatformProcess::CreateProc(TEXT("powershell.exe"), *Args, false, true, true, nullptr, 0, nullptr, nullptr);
			const double Limite = FPlatformTime::Seconds() + 120;
			while (H.IsValid() && FPlatformProcess::IsProcRunning(H) && FPlatformTime::Seconds() < Limite) FPlatformProcess::Sleep(.1f);
			if (H.IsValid())
			{
				if (FPlatformProcess::IsProcRunning(H)) FPlatformProcess::TerminateProc(H, true);
				FPlatformProcess::CloseProc(H);
			}
			TArray<FString> Lineas;
			FFileHelper::LoadFileToStringArray(Lineas, *Respuesta);
			AsyncTask(ENamedThreads::GameThread, [Lineas, Mandado]()
			{
				bEnviando = false;
				const FString Dice = Lineas.Num() ? Lineas[0] : TEXT("ERROR red");
				UE_LOG(LogTemp, Display, TEXT("ENEMIGOS_ENVIO %s"), *FString::Join(Lineas, TEXT(" | ")));
				if (!Dice.StartsWith(TEXT("OK")))
				{
					Envio = Dice.Contains(TEXT("repo")) || Dice.Contains(TEXT("git")) ? EEnvio::SinCarpeta : Dice.Contains(TEXT("permiso")) ? EEnvio::SinPermiso : EEnvio::SinRed;
					return;
				}
				Envio = EEnvio::Llego;
				for (int32 i = 1; i < Lineas.Num(); ++i) if (Lineas[i].StartsWith(TEXT("CONFLICTO "))) Choques.Add(Lineas[i].Mid(10));
				for (const FPorEnviar& M : Mandado)
				{
					const int32 i = PorEnviar.IndexOfByPredicate([&](const FPorEnviar& E) { return E.Tipo == M.Tipo && E.Clave == M.Clave; });
					if (i == INDEX_NONE) continue;
					if (MismoEnvio(PorEnviar[i].Ahora, M.Ahora)) PorEnviar.RemoveAt(i);
					else PorEnviar[i].Antes = M.Ahora; // se volvio a guardar mientras viajaba
				}
				EscribirPorEnviar();
				Enviar(true); // lo guardado mientras tanto
			});
		});
	}
}

bool AjustesEnemigoJE::EnvioActivo()
{
#if !UE_BUILD_SHIPPING
	FString Practica;
	if (FParse::Value(FCommandLine::Get(), TEXT("RepoAjustes="), Practica)) return true;
#endif
	FString Otro;
	bool bSi = false;
	// Con un archivo de prueba nunca se manda nada.
	return !FParse::Value(FCommandLine::Get(), TEXT("AjustesEnemigos="), Otro)
		&& GConfig && GConfig->GetBool(TEXT("JeanErick.Equipo"), TEXT("EnviarAjustes"), bSi, GGameIni) && bSi;
}

void AjustesEnemigoJE::ReintentarEnvio()
{
	static double Ultimo = -100;
	if (!EnvioActivo()) return;
#if WITH_EDITOR
	static bool bApuntado = false;
	if (!bApuntado && !FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		bApuntado = true;
		FFileHelper::SaveStringToFile(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()), *NotaCarpeta(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}
#endif
	if (FPlatformTime::Seconds() - Ultimo < 30) return;
	Ultimo = FPlatformTime::Seconds();
	Enviar();
}

FString AjustesEnemigoJE::EstadoEnvio(bool EN)
{
	if (!EnvioActivo()) return FString();
	FString T;
	switch (Envio)
	{
	case EEnvio::Nada: return FString();
	case EEnvio::Enviando: return EN ? TEXT("Sending the numbers to the team...") : TEXT("Enviando los números al equipo...");
	case EEnvio::Llego: T = EN ? TEXT("The team already has your numbers.") : TEXT("El equipo ya tiene tus números."); break;
	case EEnvio::SinRed: return EN ? TEXT("Saved on this PC. Not sent: no connection. It retries when you open the panel.") : TEXT("Guardado en esta PC. No se envió: sin conexión. Se reintenta al abrir el panel.");
	case EEnvio::SinPermiso: return EN ? TEXT("Saved on this PC. Not sent: GitHub did not accept it. Check your GitHub sign-in.") : TEXT("Guardado en esta PC. No se envió: GitHub no lo aceptó. Revisa tu sesión de GitHub.");
	case EEnvio::SinCarpeta: return EN ? TEXT("Saved on this PC only: this PC has no project folder with Git.") : TEXT("Guardado solo en esta PC: no tiene la carpeta del proyecto con Git.");
	}
	if (Choques.Num())
	{
		T = EN ? TEXT("Someone else changed these, so the team keeps theirs: ") : TEXT("Otra persona cambió estos y el equipo conserva los suyos: ");
		for (int32 i = 0; i < Choques.Num(); ++i)
		{
			TArray<FString> P;
			Choques[i].ParseIntoArray(P, TEXT(" "));
			if (P.Num() != 3) continue;
			FString Nombre = P[1];
			for (const FParametroEnemigoJE& X : Parametros(FName(*P[0]))) if (X.Clave == P[1]) Nombre = EN ? X.EN : X.ES;
			T += FString::Printf(TEXT("%s%s · %s = %s"), i ? TEXT(", ") : TEXT(""), *P[0], *Nombre, P[2] == TEXT("-") ? (EN ? TEXT("original") : TEXT("original")) : *P[2]);
		}
	}
	return T;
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
	if (EnvioActivo()) AnotarPorEnviar(Guardado, Actual);
	Guardado = Actual;
	UE_LOG(LogTemp, Display, TEXT("ENEMIGOS_AJUSTES guardados en %s"), *Propio());
	if (EnvioActivo()) Enviar();
	return true;
}
