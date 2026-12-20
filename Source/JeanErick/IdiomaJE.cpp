#include "IdiomaJE.h"
#include "InterfazJE.h"

bool IdiomaJE::Ingles()
{
	return FOpcionesJE::Get().bIngles;
}

namespace
{
	const TMap<FString, FString>& DiccionarioJE()
	{
		static const TMap<FString,FString> Catalogo = []()
		{
			static const TCHAR* const Filas[][2] = {
				#include "TextosEN.inl"
			};
			TMap<FString,FString> M;
			M.Reserve(UE_ARRAY_COUNT(Filas));
			for (const auto& Par : Filas) M.Add(Par[0],Par[1]);
			return M;
		}();
		return Catalogo;
	}

	FString LineaJE(const FString& S)
	{
		const auto& Catalogo=DiccionarioJE();
		if (const auto* T=Catalogo.Find(S)) return *T;

		// La recompensa añade la reliquia en una línea independiente.
		if(S.StartsWith(TEXT("+ ")))
			if(const auto* Nombre=Catalogo.Find(S.Mid(2))) return TEXT("+ ")+*Nombre;

		// Los mensajes de red se reciben en el idioma base, incluso en clientes ingleses.
		if (S.StartsWith(TEXT("En tránsito · "))) return TEXT("In transit · ")+S.Mid(14);
		if (S.StartsWith(TEXT("Venta · +"))) return TEXT("Sale · +")+S.Mid(9);
		for (const TCHAR* Inicio : {TEXT("[E] Abrir · llave "), TEXT("Falta llave "), TEXT("[E] Abrir · "),
			TEXT("Falta · "), TEXT("[E] Recoger "), TEXT("Conseguiste "), TEXT("Equipado · "),
			TEXT("Arsenal · "), TEXT("Botín exclusivo · "), TEXT("Conservas: "),TEXT("Perdiste: ")})
		{
			if (S.StartsWith(Inicio))
			{
				const FString Resto=S.Mid(FCString::Strlen(Inicio));
				const FString* Prefijo=Catalogo.Find(Inicio);
				FString Equipo,Reliquia;
				if(Prefijo && Resto.Split(TEXT(" + "),&Equipo,&Reliquia))
					return *Prefijo+LineaJE(Equipo)+TEXT(" + ")+LineaJE(Reliquia);
				const FString* Nombre=Catalogo.Find(Resto);
				if (Prefijo) return *Prefijo + (Nombre ? *Nombre : Resto);
			}
		}
		return S;
	}
}

FString IdiomaJE::Tr(const FString& S)
{
	if (!Ingles() || S.IsEmpty()) return S;
	if (!S.Contains(TEXT("\n"))) return LineaJE(S);
	if (const auto* T=DiccionarioJE().Find(S)) return *T;
	TArray<FString> Lineas;
	S.ParseIntoArray(Lineas,TEXT("\n"),false);
	for (auto& L:Lineas) L=LineaJE(L);
	return FString::Join(Lineas,TEXT("\n"));
}
