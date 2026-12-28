#include "Modules/ModuleManager.h"

#include "Engine/StaticMesh.h"
#include "UObject/ObjectSaveContext.h"
#include "UObject/UObjectGlobals.h"

/**
 * El modo creativo separa las mallas del escenario en piezas y necesita sus triangulos en memoria. Al empaquetar se
 * marcan aqui, sin tocar los .uasset. Coste: memoria, no disco (los triangulos ya van en el paquete).
 */
class FHerramientasJE : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		Aviso = FCoreUObjectDelegates::OnObjectPreSave.AddLambda([](UObject* O, FObjectPreSaveContext Contexto)
		{
			auto* M = Contexto.IsCooking() ? Cast<UStaticMesh>(O) : nullptr;
			if (!M || M->bAllowCPUAccess) return;
			const FString Ruta = M->GetPathName();
			for (const TCHAR* C : { TEXT("/Game/Minas/"), TEXT("/Game/Distrito/"), TEXT("/Game/Restaurante/"), TEXT("/Game/Nave/"), TEXT("/Game/Cocina/") })
				if (Ruta.StartsWith(C)) M->bAllowCPUAccess = true;
		});
	}
	virtual void ShutdownModule() override { FCoreUObjectDelegates::OnObjectPreSave.Remove(Aviso); }
private:
	FDelegateHandle Aviso;
};

IMPLEMENT_MODULE(FHerramientasJE, JeanErickHerramientas);
