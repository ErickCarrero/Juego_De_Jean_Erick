#include "MejorasNaveJE.h"
#include "AtributosJE.h"
#include "Engine/AssetManager.h"
#include "HAL/IConsoleManager.h"

// Precios PROVISIONALES de los aspectos. Se cambian en Config/DefaultEngine.ini, [ConsoleVariables].
static TAutoConsoleVariable<int32> CVarPrecioRestaurante(TEXT("je.PrecioRestaurante"),600,TEXT("Créditos para renovar el restaurante (PROVISIONAL)"));
static TAutoConsoleVariable<int32> CVarPrecioNave(TEXT("je.PrecioNave"),900,TEXT("Créditos para cambiar la nave de reparto (PROVISIONAL)"));

namespace
{
	FMejoraNaveJE Fila(const TCHAR* Id, const TCHAR* Nombre, int32 Precio, const TCHAR* Descripcion, const TCHAR* Categoria,
		EFormaMejoraNaveJE Forma, const FLinearColor& Color, int32 Orden)
	{
		FMejoraNaveJE M;
		M.Id = FName(Id);
		M.Nombre = FText::FromString(Nombre);
		M.Precio = Precio;
		M.Descripcion = FText::FromString(Descripcion);
		M.Categoria = FText::FromString(Categoria);
		M.Forma = Forma;
		M.Color = Color;
		M.Orden = Orden;
		return M;
	}
}

TArray<FMejoraNaveJE> ULibreriaMejorasNaveJE::PorDefecto()
{
	// Solo utilidad: la nave no da poder permanente. Las botas y los resortes ahora son objetos de partida
	// (Sistema/PartidaJE: se ganan en la partida y se pierden al terminarla).
	TArray<FMejoraNaveJE> L;

	L.Add(Fila(TEXT("linterna"), TEXT("Linterna de casco"), 80, TEXT("Una luz que va contigo a todos lados."), TEXT("Equipo"),
		EFormaMejoraNaveJE::Linterna, FLinearColor(1.f, 0.82f, 0.45f), 30));
	L.Add(Fila(TEXT("escaner"), TEXT("Escaner biologico"), 150, TEXT("Detecta especimenes cercanos (comando: escanear)."), TEXT("Equipo"),
		EFormaMejoraNaveJE::Escaner, FLinearColor(0.75f, 0.5f, 1.f), 40));
	L.Add(Fila(TEXT("jaula"), TEXT("Jaula reforzada"), 200, TEXT("En la bodega lo vivo crece hasta el triple (sin ella, el doble)."), TEXT("Bodega"),
		EFormaMejoraNaveJE::Jaula, FLinearColor(1.f, 0.6f, 0.3f), 50));
	// Solo cambian el aspecto: no dan poder ni dinero extra.
	L.Add(Fila(TEXT("restaurante"), TEXT("Restaurante renovado"), FMath::Max(0, CVarPrecioRestaurante.GetValueOnAnyThread()),
		TEXT("Quita el oxido, repinta el local y arregla el letrero."), TEXT("Aspecto"),
		EFormaMejoraNaveJE::Generica, FLinearColor(1.f, 0.35f, 0.25f), 60));
	L.Add(Fila(TEXT("nave"), TEXT("Nave Alisio"), FMath::Max(0, CVarPrecioNave.GetValueOnAnyThread()),
		TEXT("Cambia la nave de reparto vieja por una Alisio como nueva, por dentro y por fuera."), TEXT("Aspecto"),
		EFormaMejoraNaveJE::Generica, FLinearColor(0.35f, 0.9f, 1.f), 70));
	return L;
}

TArray<FMejoraNaveJE> ULibreriaMejorasNaveJE::Catalogo()
{
	TArray<FMejoraNaveJE> L = PorDefecto();
	if (UAssetManager::IsInitialized())
	{
		UAssetManager& AM = UAssetManager::Get();
		TArray<FPrimaryAssetId> Ids;
		AM.GetPrimaryAssetIdList(FPrimaryAssetType(TEXT("MejoraNave")), Ids);
		for (const FPrimaryAssetId& Pid : Ids)
		{
			const UDatosMejoraNaveJE* D = Cast<UDatosMejoraNaveJE>(AM.GetPrimaryAssetPath(Pid).TryLoad());
			if (!D || D->Mejora.Id.IsNone())
			{
				continue;
			}
			FMejoraNaveJE M = D->Mejora;
			M.Id = FName(*M.Id.ToString().ToLower());
			const int32 Ya = L.IndexOfByPredicate([&M](const FMejoraNaveJE& X) { return X.Id == M.Id; });
			if (Ya != INDEX_NONE)
			{
				L[Ya] = M;
			}
			else
			{
				L.Add(M);
			}
		}
	}
	L.StableSort([](const FMejoraNaveJE& A, const FMejoraNaveJE& B) { return A.Orden < B.Orden; });
	return L;
}

bool ULibreriaMejorasNaveJE::Buscar(const FString& Id, FMejoraNaveJE& Out)
{
	for (const FMejoraNaveJE& M : Catalogo())
	{
		if (M.Id.ToString().Equals(Id, ESearchCase::IgnoreCase))
		{
			Out = M;
			return true;
		}
	}
	return false;
}
