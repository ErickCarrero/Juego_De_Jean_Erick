#include "IdiomaJE.h"
#include "InterfazJE.h"
#if !UE_BUILD_SHIPPING
#include "Components/TextRenderComponent.h"
#include "Containers/Ticker.h"
#include "Framework/Application/SlateApplication.h"
#include "UObject/UObjectIterator.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"
#endif

#if !UE_BUILD_SHIPPING
namespace
{
	/** -RevisarIdioma: apunta una vez cada texto que llega a verse (interfaz y letreros). Tools/RevisarIngles.py lee ese registro. */
	void Mirar(const TSharedRef<SWidget>& W, const TFunctionRef<void(const FString&)>& Apuntar)
	{
		if (!W->GetVisibility().IsVisible()) return;
		if (W->GetType() == TEXT("STextBlock")) Apuntar(StaticCastSharedRef<STextBlock>(W)->GetText().ToString());
		FChildren* Hijos = W->GetChildren();
		for (int32 I = 0; Hijos && I < Hijos->Num(); ++I) Mirar(Hijos->GetChildAt(I), Apuntar);
	}

	void Revision()
	{
		static const bool bActiva = FParse::Param(FCommandLine::Get(), TEXT("RevisarIdioma"));
		static bool bLista = false;
		if (!bActiva || bLista) return;
		bLista = true;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
		{
			static TSet<FString> Vistos;
			auto Apuntar = [](const FString& S)
			{
				if (S.IsEmpty() || Vistos.Contains(S)) return;
				Vistos.Add(S);
				UE_LOG(LogTemp, Display, TEXT("IDIOMA_VISTO en=%d %s"), FOpcionesJE::Get().bIngles, *S.ReplaceCharWithEscapedChar());
			};
			if (FSlateApplication::IsInitialized())
				for (const TSharedRef<SWindow>& V : FSlateApplication::Get().GetTopLevelWindows()) Mirar(V, Apuntar);
			for (TObjectIterator<UTextRenderComponent> It; It; ++It)
				if (It->IsRegistered() && It->IsVisible() && It->GetWorld() && It->GetWorld()->IsGameWorld()) Apuntar(It->Text.ToString());
			return true;
		}), .25f);
	}
}
#endif

bool IdiomaJE::Ingles()
{
#if !UE_BUILD_SHIPPING
	Revision();
#endif
	return FOpcionesJE::Get().bIngles;
}

namespace
{
	/** FString compara sin mirar mayúsculas: "Personajes" y "PERSONAJES" compartían traducción. */
	struct FClaveExacta : TDefaultMapHashableKeyFuncs<FString, FString, false>
	{
		static bool Matches(const FString& A, const FString& B) { return A.Equals(B, ESearchCase::CaseSensitive); }
		static uint32 GetKeyHash(const FString& K) { return FCrc::StrCrc32(*K); }
	};
	using FCatalogoJE = TMap<FString, FString, FDefaultSetAllocator, FClaveExacta>;

	const FCatalogoJE& DiccionarioJE()
	{
		static const FCatalogoJE Catalogo = []()
		{
			static const TCHAR* const Filas[][2] = {
				#include "TextosEN.inl"
			};
			FCatalogoJE M;
			M.Reserve(UE_ARRAY_COUNT(Filas));
			for (const auto& Par : Filas) M.Add(Par[0],Par[1]);
			return M;
		}();
		return Catalogo;
	}

	/** Un nombre que la interfaz pasó a mayúsculas: se busca la fila original y se devuelve también en mayúsculas. */
	const FString* EnMayusculas(const FString& S)
	{
		static const FCatalogoJE Catalogo = []()
		{
			FCatalogoJE M;
			for (const auto& Par : DiccionarioJE()) M.Add(Par.Key.ToUpper(), Par.Value.ToUpper());
			return M;
		}();
		return Catalogo.Find(S);
	}

	FString LineaJE(const FString& S)
	{
		const auto& Catalogo=DiccionarioJE();
		if (const auto* T=Catalogo.Find(S)) return *T;
		if (const auto* T=EnMayusculas(S)) return *T;

		// Resumen de la partida: "Perdiste: Resortes x1, Reloj de arena x2".
		for (const TCHAR* Inicio : {TEXT("Conservas: "),TEXT("Perdiste: ")})
			if (S.StartsWith(Inicio))
			{
				TArray<FString> Objetos;
				S.Mid(FCString::Strlen(Inicio)).ParseIntoArray(Objetos,TEXT(", "));
				for (FString& O : Objetos)
				{
					FString Nombre,Cuantos;
					if (O.Split(TEXT(" x"),&Nombre,&Cuantos,ESearchCase::CaseSensitive,ESearchDir::FromEnd))
						if (const auto* T=Catalogo.Find(Nombre)) O=*T+TEXT(" x")+Cuantos;
				}
				const FString* Prefijo=Catalogo.Find(Inicio);
				return (Prefijo ? *Prefijo : FString(Inicio))+FString::Join(Objetos,TEXT(", "));
			}

		// La recompensa añade la reliquia en una línea independiente.
		if(S.StartsWith(TEXT("+ ")))
			if(const auto* Nombre=Catalogo.Find(S.Mid(2))) return TEXT("+ ")+*Nombre;

		// Los mensajes de red se reciben en el idioma base, incluso en clientes ingleses.
		if (S.StartsWith(TEXT("En tránsito · "))) return TEXT("In transit · ")+S.Mid(14);
		if (S.StartsWith(TEXT("Venta · +"))) return TEXT("Sale · +")+S.Mid(9);
		for (const TCHAR* Inicio : {TEXT("[E] Abrir · llave "), TEXT("Falta llave "), TEXT("[E] Abrir · "),
			TEXT("Falta · "), TEXT("[E] Recoger "), TEXT("Conseguiste "), TEXT("Equipado · "),
			TEXT("Arsenal · "), TEXT("[E] Equipar "), TEXT("Botín exclusivo · ")})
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
