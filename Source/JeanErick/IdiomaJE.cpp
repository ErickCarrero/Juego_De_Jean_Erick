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
			TEXT("Arsenal · "), TEXT("[E] Equipar "), TEXT("Botín exclusivo · "), TEXT("Conservas: "),TEXT("Perdiste: ")})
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
