#include "ConstructorEstelaDaga.h"

#include "EditorAssetLibrary.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraEmitter.h"
#include "NiagaraEmitterHandle.h"
#include "NiagaraExternalSystemEditorUtilities.h"
#include "NiagaraRibbonRendererProperties.h"
#include "NiagaraScript.h"
#include "NiagaraSystem.h"
#include "ViewModels/NiagaraSystemViewModel.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ConstructorEstelaDaga)

using UEdN=UNiagaraExternalEditUtilities;

namespace EstelaDaga
{
	const FName Emisor(TEXT("Estela"));
	const FString Carpeta(TEXT("/Game/Personajes/Giro/Daga"));

	FNiagaraExt_Variable Variable(const TCHAR* Nombre,const FNiagaraTypeDefinition& Tipo)
	{
		FNiagaraExt_Variable V;
		V.Name=Nombre;
		V.Type=Tipo;
		return V;
	}
	/** FInstancedStruct no conoce FVector3f por plantilla. */
	void Poner(FInstancedStruct& S,const FVector3f& V) { S.InitializeAs(TVariantStructure<FVector3f>::Get(),reinterpret_cast<const uint8*>(&V)); }
	template<class T> void Poner(FInstancedStruct& S,const T& V) { S.InitializeAs<T>(V); }
	template<class T> FNiagaraExt_SetParameterEntry Entrada(const TCHAR* Nombre,const FNiagaraTypeDefinition& Tipo,const T& Valor)
	{
		FNiagaraExt_SetParameterEntry E;
		E.Variable=Variable(Nombre,Tipo);
		Poner(E.DefaultValue,Valor);
		return E;
	}
}

FString UConstructorEstelaDaga::ConstruirEstelaDaga()
{
	using namespace EstelaDaga;
	FString Informe;
	auto Linea=[&](const FString& S){ Informe+=S+LINE_TERMINATOR; };

	const FString Ruta=Carpeta/TEXT("FX_Dagger_Trail");
	if(FindPackage(nullptr,*Ruta)) { Linea(TEXT("ERROR la estela vieja ya esta cargada")); return Informe; }
	auto* Plantilla=LoadObject<UNiagaraEmitter>(nullptr,TEXT("/Niagara/DefaultAssets/Templates/Emitters/Minimal.Minimal"));
	auto* Cinta=LoadObject<UMaterialInterface>(nullptr,*(Carpeta/TEXT("M_DaggerTrail_Ribbon.M_DaggerTrail_Ribbon")));
	auto Modulo=[](const TCHAR* R){ return LoadObject<UNiagaraScript>(nullptr,R); };
	auto* Ritmo=Modulo(TEXT("/Niagara/Modules/Emitter/SpawnRate.SpawnRate"));
	auto* Escala=Modulo(TEXT("/Niagara/Modules/Update/Color/ScaleColor.ScaleColor"));
	auto* Nace=Modulo(TEXT("/Niagara/Modules/Spawn/Initialization/V2/InitializeParticle.InitializeParticle"));
	auto* Vive=Modulo(TEXT("/Niagara/Modules/Update/Lifetime/ParticleState.ParticleState"));
	if(!Plantilla || !Cinta || !Ritmo || !Escala || !Nace || !Vive) { Linea(TEXT("ERROR faltan recursos de Niagara o el material")); return Informe; }

	FNiagaraExternalEditContext Vacio;
	auto* S=UEdN::CreateNiagaraSystem(TEXT("FX_Dagger_Trail"),Carpeta,nullptr,Vacio);
	for(const FText& E:Vacio.Errors) Linea(TEXT("ERROR ")+E.ToString());
	if(!S) { Linea(TEXT("ERROR no se creo el sistema")); return Informe; }

	{
		FNiagaraExternalEditContext Cx(S);
		int32 Vistos=0;
		auto Revisar=[&](const TCHAR* Paso)
		{
			for(;Vistos<Cx.Errors.Num();++Vistos) Linea(FString::Printf(TEXT("ERROR %s: %s"),Paso,*Cx.Errors[Vistos].ToString()));
		};

		FNiagaraExt_UserVariable Color;
		Color.Name=TEXT("User.TrailColor");
		Color.Type=FNiagaraTypeDefinition::GetColorDef();
		Color.DefaultValue.InitializeAs<FLinearColor>(0.f,.65f,1.f,1.f);
		Color.Description=FText::FromString(TEXT("Color de la estela; UDagasGiro lo lleva de azul a dorado"));
		UEdN::AddUserVariable(S,Color,Cx);
		// El componente va en Socket_TrailBase; esto es lo que falta hasta Socket_TrailTip, en su espacio.
		FNiagaraExt_UserVariable Tramo;
		Tramo.Name=TEXT("User.TrailSpan");
		Tramo.Type=FNiagaraTypeDefinition::GetVec3Def();
		Poner(Tramo.DefaultValue,FVector3f(0.f,0.f,33.9f));
		Tramo.Description=FText::FromString(TEXT("De Socket_TrailBase a Socket_TrailTip"));
		UEdN::AddUserVariable(S,Tramo,Cx);
		Revisar(TEXT("variables"));

		FNiagaraExt_EmitterTopology Topo;
		UEdN::AddEmitter(Plantilla,Emisor,Topo,Cx);
		Revisar(TEXT("emisor"));

		const FNiagaraExt_StackItemReference Actualiza(S,Emisor,TEXT("EmitterUpdateScript")), Nacen(S,Emisor,TEXT("ParticleSpawnScript")), Viven(S,Emisor,TEXT("ParticleUpdateScript"));
		auto Pon=[&](const FNiagaraExt_StackItemReference& Pila,const UNiagaraScript* M)
		{
			FNiagaraExt_ScriptStackTopology Hay;
			UEdN::GetScriptStackTopology(Pila,Hay,Cx);
			for(const auto& X:Hay.Modules) if(X.ModuleScript==M) return X.ModuleName;
			FNiagaraExt_ModuleTopology T;
			UEdN::AddModule(Pila,M,T,Cx);
			return T.ModuleName;
		};
		auto Dar=[&](FNiagaraExt_StackItemReference Pila,FName M,const TCHAR* Que,const FNiagaraExt_StackInputValue& V)
		{
			Pila.ModuleName=M;
			Pila.InputNameStack={FName(Que)};
			UEdN::SetStackInputData(Pila,V,Cx);
			Revisar(Que);
		};
		auto Numero=[](float V){ FNiagaraExt_StackInputValue R; R.InitializeAs<FNiagaraFloat>(V); return R; };
		auto Formula=[](const TCHAR* H){ FNiagaraExt_StackInputValue R; R.InitializeAs<FNiagaraExt_StackInputData_HlslExpression>().HlslExpression=H; return R; };

		Dar(Actualiza,Pon(Actualiza,Ritmo),TEXT("SpawnRate"),Numero(150.f));

		const FName Inicio=Pon(Nacen,Nace);
		Revisar(TEXT("inicio"));
		Dar(Nacen,Inicio,TEXT("Lifetime"),Numero(.2f));
		FNiagaraExt_StackInputValue Enlace;
		Enlace.InitializeAs<FNiagaraExt_StackInputData_Linked>().LinkedVariable=Variable(TEXT("User.TrailColor"),FNiagaraTypeDefinition::GetColorDef());
		// Cada particula nace en medio de los dos sockets y lleva el ancho y la direccion de la hoja en ese instante.
		FNiagaraExt_ModuleTopology Sitio;
		UEdN::AddSetParametersModule(Nacen,{
			Entrada<FLinearColor>(TEXT("Particles.Color"),FNiagaraTypeDefinition::GetColorDef(),FLinearColor(0.f,.65f,1.f)),
			Entrada<FVector3f>(TEXT("Particles.RibbonFacing"),FNiagaraTypeDefinition::GetVec3Def(),FVector3f::UpVector),
			Entrada<FNiagaraFloat>(TEXT("Particles.RibbonWidth"),FNiagaraTypeDefinition::GetFloatDef(),FNiagaraFloat(34.f)),
			Entrada<FNiagaraPosition>(TEXT("Particles.Position"),FNiagaraTypeDefinition::GetPositionDef(),FNiagaraPosition(FVector3f::ZeroVector))},Sitio,Cx);
		Revisar(TEXT("sitio"));
		Dar(Nacen,Sitio.ModuleName,TEXT("Particles.Color"),Enlace);
		const TCHAR* Hoja=TEXT("mul(float4(User.TrailSpan,0),Engine.Owner.SystemLocalToWorld).xyz");
		Dar(Nacen,Sitio.ModuleName,TEXT("Particles.RibbonFacing"),Formula(*FString::Printf(TEXT("normalize(%s)"),Hoja)));
		Dar(Nacen,Sitio.ModuleName,TEXT("Particles.RibbonWidth"),Formula(*FString::Printf(TEXT("length(%s)"),Hoja)));
		Dar(Nacen,Sitio.ModuleName,TEXT("Particles.Position"),Formula(*FString::Printf(TEXT("Engine.Owner.Position+0.5*%s"),Hoja)));

		Pon(Viven,Vive);
		const FName Tono=Pon(Viven,Escala);
		Revisar(TEXT("vida"));
		FNiagaraExt_StackInputValue Diez;
		Poner(Diez,FVector3f(10.f));
		Dar(Viven,Tono,TEXT("Scale RGB"),Diez);
		// Alfa de 1 a 0, cayendo rapido al principio.
		Dar(Viven,Tono,TEXT("Scale Alpha"),Formula(TEXT("pow(saturate(1.0-Particles.NormalizedAge),2.0)")));

		while(true)
		{
			FNiagaraExt_EmitterSummary R;
			UEdN::GetEmitterSummary(FNiagaraExt_StackItemReference(S,Emisor),R,Cx);
			if(R.RendererClasses.IsEmpty() || Cx.HasErrors()) break;
			FNiagaraExt_StackItemReference Quita(S,Emisor);
			Quita.RendererIndex=0;
			UEdN::RemoveRenderer(Quita,Cx);
		}
		FNiagaraExt_RendererRef Nuevo;
		UEdN::AddRenderer(FNiagaraExt_StackItemReference(S,Emisor),UNiagaraRibbonRendererProperties::StaticClass(),Nuevo,Cx);
		Revisar(TEXT("cinta"));

		int32 Cintas=0;
		for(const FNiagaraEmitterHandle& H:S->GetEmitterHandles()) if(auto* D=H.GetEmitterData())
			for(UNiagaraRendererProperties* P:D->GetRenderers()) if(auto* R=Cast<UNiagaraRibbonRendererProperties>(P))
			{
				R->Modify();
				R->Material=Cinta;
				R->FacingMode=ENiagaraRibbonFacingMode::CustomSideVector;
				R->bCastShadows=false;
				// U de 0 a 1 en toda la cinta: el patron no salta al nacer y morir particulas.
				R->UV0Settings.DistributionMode=ENiagaraRibbonUVDistributionMode::ScaledUsingRibbonSegmentLength;
				R->PostEditChange();
				++Cintas;
			}
		if(Cintas!=1) Linea(FString::Printf(TEXT("ERROR cintas=%d"),Cintas));

		UEdN::GetEmitterTopology(FNiagaraExt_StackItemReference(S,Emisor),Topo,Cx);
		for(const auto& Pila:{Actualiza,Nacen,Viven})
		{
			FNiagaraExt_ScriptStackTopology T;
			UEdN::GetScriptStackTopology(Pila,T,Cx);
			for(const auto& M:T.Modules)
			{
				FString Entradas;
				for(const auto& I:M.Inputs) if(I.bIsVisible) Entradas+=I.Name.ToString()+TEXT("; ");
				Linea(FString::Printf(TEXT("%s | %s | %s"),*Pila.ScriptName.ToString(),*M.ModuleName.ToString(),*Entradas));
			}
		}
		Revisar(TEXT("lectura"));
	}

	S->RequestCompile(true);
	S->WaitForCompilationComplete(true,false);
	FNiagaraExternalEditContext Fin(S);
	FNiagaraExt_SystemCompileState Estado;
	UEdN::GetSystemCompileState(S,Estado,Fin);
	for(const auto& G:Estado.Scripts)
	{
		if(!G.ErrorSummary.IsEmpty()) Linea(FString::Printf(TEXT("%s: %s"),*G.ScriptName.ToString(),*G.ErrorSummary));
		for(const auto& E:G.CompileEvents) if(E.Severity>=ENiagaraExt_CompileEventSeverity::Warning) Linea(FString::Printf(TEXT("%s: %s"),*G.ScriptName.ToString(),*E.Message));
	}
	if(Estado.bHasErrors || Estado.bIsCompiling || Estado.bIsStale) Linea(FString::Printf(TEXT("ERROR compilacion errores=%d compilando=%d vieja=%d"),Estado.bHasErrors,Estado.bIsCompiling,Estado.bIsStale));
	if(!UEditorAssetLibrary::SaveLoadedAsset(S,false)) Linea(TEXT("ERROR no se guardo"));
	return Informe;
}
