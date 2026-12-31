// El selector tiene su propio mundo de previsualización. No equipa al jugador al inspeccionar.
#pragma once

#include "Animation/AnimSequence.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "PreviewScene.h"
#include "RedVeta.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "KitFilo.h"
#include "Giro.h"
#include "Brasa.h"
#include "Vado.h"
#include "InterfazEstilo.h"
#include "Widgets/SOverlay.h"
#include "Distrito.h"
#include "Sistema/EquipoJE.h"
#include "ArcoVisualJE.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "IdiomaJE.h"
#include "ImageUtils.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SLeafWidget.h"

class SRostroJE final : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SRostroJE) {} SLATE_END_ARGS()
	void Construct(const FArguments&,int32 Quien)
	{
		const TCHAR* Archivo=Quien==3 ? TEXT("Slate/Patrulla_Brasa.png") : Quien==4 ? TEXT("Slate/Patrulla_Giro.png") : Quien==2 ? TEXT("Slate/Patrulla_Vado.png") : Quien==1 ? TEXT("Slate/Patrulla_Archer.png") : TEXT("Slate/Patrulla_Filo.png");
		Textura.Reset(FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/Archivo));
		if(!Textura.IsValid()) return;
		Imagen.SetResourceObject(Textura.Get());
		Imagen.DrawAs=ESlateBrushDrawType::Image;
		ChildSlot[SNew(SBox).WidthOverride(42).HeightOverride(42)[SNew(SImage).Image(&Imagen)]];
	}
private:
	TStrongObjectPtr<UTexture2D> Textura;
	FSlateBrush Imagen;
};

class SModeloJE final : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SModeloJE) {} SLATE_END_ARGS()
	void Construct(const FArguments&,int32 Quien,int32 Plaza)
	{
		const bool Archer=Quien==1, EsVado=Quien==2, EsGiro=Quien==4, EsBrasa=Quien==3;
		SetCanTick(false);
		EsArcher=Archer;
		Retardo=Plaza*.073f;
		if (!FApp::CanEverRender()) return;
		auto* Malla=LoadObject<USkeletalMesh>(nullptr,EsBrasa ? TEXT("/Game/Personajes/Brasa/SKM_Brasa.SKM_Brasa") : EsGiro ? TEXT("/Game/Personajes/Giro/SKM_Giro.SKM_Giro") : EsVado ? TEXT("/Game/Personajes/Vado/SKM_Vado.SKM_Vado") : Archer ?
			TEXT("/Game/Personajes/Eclipse/SKM_EclipseViento.SKM_EclipseViento") :
			TEXT("/Game/Personajes/Filo/Equipo/SKM_Filo_Cuerpo.SKM_Filo_Cuerpo"));
		auto* Pose=LoadObject<UAnimSequence>(nullptr,EsBrasa ? TEXT("/Game/Personajes/Brasa/Brasa_Reposo.Brasa_Reposo") : EsGiro ? TEXT("/Game/Personajes/Giro/Giro_Reposo.Giro_Reposo") : EsVado ? TEXT("/Game/Personajes/Vado/Vado_Reposo.Vado_Reposo") : Archer ?
			TEXT("/Game/Personajes/Siro/Siro_Reposo.Siro_Reposo") :
			TEXT("/Game/Personajes/Filo/Anims/Filo_Idle.Filo_Idle"));
		if(!Malla || !Pose) return;
		// Solo existe mientras el panel de personajes está visible.
		Estudio=MakeUnique<FPreviewScene>(FPreviewScene::ConstructionValues()
			.SetEditor(false).SetTransactional(false).SetCreatePhysicsScene(false).ShouldSimulatePhysics(false)
			.AllowAudioPlayback(false).SetCreateDefaultLighting(false));
		Modelo=NewObject<USkeletalMeshComponent>();
		Modelo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Modelo->SetSkeletalMeshAsset(Malla);
		Modelo->SetCastShadow(false);
		Modelo->bDisableClothSimulation=true;
		Modelo->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		Estudio->AddComponent(Modelo,FTransform(FRotator(0,-90,0),FVector::ZeroVector,FVector(EsGiro ? GiroJE::Talla : 1.f)));
		Modelo->PlayAnimation(Pose,true);
		Modelo->SetPosition(.31f*Plaza,false);
		Modelo->SetPlayRate(.78f);
		if(!EsVado && !EsGiro && !EsBrasa) Entrada.Reset(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Personajes/Filo/Anims/Filo_Aterrizar.Filo_Aterrizar")));
		Espera.Reset(Pose);
		if(Entrada.IsValid()) Modelo->PlayAnimation(Entrada.Get(),false);
		if(Archer)
		{
			Arco=Accesorio(TEXT("F9UmbralArco"));
			Daga=Accesorio(TEXT("F9UmbralDaga"));
			auto* Brillo=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Personajes/Siro/M_FlechaUmbral.M_FlechaUmbral"));
			for(auto& Hilo:Cuerdas)
			{
				Hilo=Accesorio(TEXT("F9UmbralHilo"));
				if(Hilo && Brillo)
				{
					auto* M=UMaterialInstanceDynamic::Create(Brillo,Hilo);
					M->SetVectorParameterValue(TEXT("Color"),FLinearColor(1.38f,.035f,7.5f));
					Hilo->SetMaterial(0,M);
				}
			}
		}
		else if(EsVado)
		{
			// La pose de la lamina: el Aro apoyado en el suelo bajo la mano y la aguja en el visor.
			auto Pieza=[this](const TCHAR* Nombre)
			{
				auto* P=NewObject<UStaticMeshComponent>();
				P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				P->SetStaticMesh(VadoJE::Malla(Nombre));
				P->SetCastShadow(false);
				Estudio->AddComponent(P,FTransform::Identity);
				return P;
			};
			Pieza(TEXT("SM_VadoAro"))->SetWorldTransform(VadoJE::EnSuelo()*Modelo->GetComponentTransform());
			AgujaVado=Pieza(TEXT("SM_VadoAguja"));
			EnCabeza=FTransform(FRotator(0,25,0))*VadoJE::EnHueso(Malla,TEXT("head"),VadoJE::Visor());
		}
		else if(EsBrasa)
		{
			// Puerta en el brazo y el horno a medio encender.
			auto Templar=[](UPrimitiveComponent* P){ for(int32 I=0;I<P->GetNumMaterials();++I) if(auto* M=P->CreateDynamicMaterialInstance(I)) M->SetScalarParameterValue(TEXT("Calor"),.6f); };
			Templar(Modelo);
			if(auto* Hoja=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Personajes/Brasa/SKM_Brasa_Puerta.SKM_Brasa_Puerta")))
			{
				auto* P=NewObject<USkeletalMeshComponent>();
				P->SetSkeletalMeshAsset(Hoja);
				P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				P->SetCastShadow(false);
				P->SetupAttachment(Modelo);
				Estudio->AddComponent(P,FTransform::Identity);
				P->SetLeaderPoseComponent(Modelo);
				Templar(P);
			}
			Ancho=true;
		}
		else if(EsGiro)
		{
			// Una daga en cada puno, con su hoja y su aura.
			auto Encender=[this](UPrimitiveComponent* P){ for(int32 I=0;I<P->GetNumMaterials();++I) if(auto* M=P->CreateDynamicMaterialInstance(I)) { M->SetScalarParameterValue(TEXT("Carga"),2.f); M->SetScalarParameterValue(TEXT("Ficha"),1.75f); Energia.Add(M); } };
			Encender(Modelo);
			for(int32 I=0;I<2;++I)
			{
				auto* P=NewObject<UStaticMeshComponent>();
				P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				P->SetStaticMesh(GiroJE::Daga(TEXT("SM_Dagger_Hilt")));
				P->SetCastShadow(false);
				Estudio->AddComponent(P,FTransform::Identity);
				Encender(P);
				for(const TCHAR* Nombre:{TEXT("SM_Dagger_Energy"),TEXT("SM_Dagger_Aura")})
				{
					auto* L=NewObject<UStaticMeshComponent>();
					L->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					L->SetStaticMesh(GiroJE::Daga(Nombre));
					L->SetCastShadow(false);
					Estudio->AddComponent(L,FTransform::Identity);
					// Aqui no hay tono de la partida: el color sale tal cual y basta con menos brillo.
					for(int32 M=0;M<L->GetNumMaterials();++M) if(auto* D=L->CreateDynamicMaterialInstance(M)) { D->SetScalarParameterValue(TEXT("Ajuste"),.10f); Energia.Add(D); }
					L->AttachToComponent(P,FAttachmentTransformRules::KeepRelativeTransform);
				}
				Varas[I]=P;
				EnPuno[I]=VadoJE::EnHueso(Malla,I ? TEXT("hand_r") : TEXT("hand_l"),GiroJE::Vara(I==1));
			}
		}
		else if(auto* Hoja=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Personajes/Filo/Equipo/SKM_Arma_Katana.SKM_Arma_Katana")))
		{
			auto* Katana=NewObject<USkeletalMeshComponent>();
			Katana->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Katana->SetSkeletalMeshAsset(Hoja);
			Katana->SetCastShadow(false);
			Estudio->AddComponent(Katana,Modelo->GetComponentTransform());
			UComponenteEquipoJE::ColocarEnCintura(Modelo,Katana,GetDefault<UComponenteEquipoJE>()->Vaina);
		}
		Luz(FVector(160,-120,245),FLinearColor(1,.87f,.74f),14.f);
		Luz(FVector(130,110,122),FLinearColor(.48f,.64f,1),5.f);
		Luz(FVector(-85,100,177),EsBrasa?FLinearColor(1,.24f,.04f):EsGiro?FLinearColor(.16f,.45f,1):EsVado?FLinearColor(.10f,.95f,.82f):Archer?FLinearColor(.59f,.19f,1):FLinearColor(1,.36f,.07f),16.f);
		Luz(FVector(-65,-95,118),EsBrasa?FLinearColor(1,.62f,.24f):EsGiro?FLinearColor(1,.72f,.22f):EsVado?FLinearColor(1,.55f,.16f):Archer?FLinearColor(.27f,.40f,1):FLinearColor(.21f,.91f,1),7.f);

		Salida.Reset(NewObject<UTextureRenderTarget2D>());
		Salida->ClearColor=FLinearColor(0,0,0,1);
		Salida->bAutoGenerateMips=true;
		Salida->Filter=TF_Trilinear;
		Salida->InitCustomFormat(Plaza?512:896,Plaza?640:1120,PF_FloatRGBA,true);
		Salida->UpdateResourceImmediate(true);
		Imagen.SetResourceObject(Salida.Get());
		Imagen.DrawAs=ESlateBrushDrawType::Image;
		Camara=NewObject<USceneCaptureComponent2D>();
		Camara->TextureTarget=Salida.Get();
		Camara->CaptureSource=ESceneCaptureSource::SCS_SceneColorHDR;
		Camara->bCaptureEveryFrame=false;
		Camara->bCaptureOnMovement=false;
		Camara->ShowFlags.SetMotionBlur(false);
		Camara->ShowFlags.SetFog(false);
		Camara->ShowFlags.SetAtmosphere(false);
		Camara->ShowFlags.SetTemporalAA(false);
		Camara->ShowFlags.SetGrain(false);
		auto& PP=Camara->PostProcessSettings;
		PP.bOverride_AutoExposureMethod=true;
		PP.AutoExposureMethod=AEM_Manual;
		PP.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
		PP.AutoExposureApplyPhysicalCameraExposure=false;
		PP.bOverride_AutoExposureBias=true;
		PP.AutoExposureBias=.55f;
		Camara->FOVAngle=28.f;
		Estudio->AddComponent(Camara,FTransform::Identity);
		Angulo=Archer ? 38. : -27.;
		SetCanTick(true);
	}

	// El visor no usa el Animation Blueprint: aplicar aquí el mismo agarre que en la partida.
	void SujetarArco()
	{
		const TArray<FTransform> Antes=Modelo->GetComponentSpaceTransforms();
		const auto& Esqueleto=Modelo->GetSkeletalMeshAsset()->GetRefSkeleton();
		// Escribir en la pose que se lee y se dibuja. ApplyEditedComponentSpaceTransforms solo existe en el editor, y con un
		// solo búfer de huesos (SetComponentSpaceTransformsDoubleBuffering) la pose llega vacía y el arco cae al suelo.
		TArray<FTransform>& Pose=const_cast<TArray<FTransform>&>(Modelo->GetComponentSpaceTransforms());
		if(Antes.Num()!=Esqueleto.GetNum()) return;
		TBitArray<> Escrito(false,Antes.Num());
		auto Indice=[&](const TCHAR* H) { return Esqueleto.FindBoneIndex(H); };
		auto Leer=[&](const TCHAR* H) { const int32 I=Indice(H); return Antes.IsValidIndex(I) ? Antes[I] : FTransform::Identity; };
		ArcoVisualJE::Sujetar(Leer,Leer,
			[&](const TCHAR* H) { const int32 I=Indice(H); return Antes.IsValidIndex(I) ? Esqueleto.GetRefBonePose()[I] : FTransform::Identity; },
			[&](const TCHAR* H,const FTransform& T) { const int32 I=Indice(H); if(Antes.IsValidIndex(I)) { Pose[I]=T; Escrito[I]=true; } },.75,1.,1.);
		for(int32 I=1;I<Antes.Num();++I)
			if(const int32 Padre=Esqueleto.GetParentIndex(I);!Escrito[I] && Padre!=INDEX_NONE)
				Pose[I]=Antes[I].GetRelativeTransform(Antes[Padre])*Pose[Padre];
		Modelo->InvalidateCachedBounds();
		Modelo->UpdateBounds();
		Modelo->MarkRenderTransformDirty();
		Modelo->MarkRenderDynamicDataDirty();
	}

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(592,740); }
	virtual void Tick(const FGeometry&,const double Ahora,const float) override
	{
		if(!Camara || Ahora<Proxima) return;
		if(Ultima==0.) Inicio=Ahora+Retardo;
		const float Paso=Ultima>0. ? FMath::Clamp(float(Ahora-Ultima),0.f,.08f) : 0.f;
		const float Tiempo=FMath::Max(0.f,float(Ahora-Inicio));
		const float Caida=1.f-FMath::Square(FMath::Clamp(Tiempo/.30f,0.f,1.f));
		const float Giro=1.f-FMath::SmoothStep(0.f,.62f,Tiempo);
		Opacidad=FMath::SmoothStep(.0f,.24f,Tiempo);
		Altura=Caida;
		if(Entrada.IsValid())
		{
			if(Tiempo<.76f)
				Modelo->SetPosition(Entrada->GetPlayLength()*FMath::SmoothStep(.13f,.75f,Tiempo),false);
			else
			{
				Modelo->PlayAnimation(Espera.Get(),true);
				Modelo->SetPlayRate(.76f);
				Entrada.Reset();
			}
		}
		Ultima=Ahora;
		Proxima=Ahora+(HasMouseCapture() || Tiempo<1.f ? 0. : 1./24.);
		Modelo->TickAnimation(Entrada.IsValid()?0.f:Paso,false);
		Modelo->RefreshBoneTransforms();
		for(int32 I=0;I<2;++I) if(Varas[I]) Varas[I]->SetWorldTransform(EnPuno[I]*Modelo->GetSocketTransform(I ? TEXT("hand_r") : TEXT("hand_l")));
		// El reloj de este mundo de muestra no corre: la energia lleva el suyo.
		for(const auto& M:Energia) if(M.IsValid()) M->SetScalarParameterValue(TEXT("Fase"),FMath::Fmod(Ahora,600.));
		if(AgujaVado) AgujaVado->SetWorldTransform(EnCabeza*Modelo->GetSocketTransform(TEXT("head")));
		if(Arco)
		{
			SujetarArco();
			const FTransform Agarrado=ArcoVisualJE::EnMano(*Modelo);
			const FVector Mano=Agarrado.GetLocation();
			const FRotator Rot=Agarrado.Rotator();
			Arco->SetWorldLocationAndRotation(Mano,Rot);
			if(Daga) Daga->SetWorldLocationAndRotation(ArcoVisualJE::DagaEnCintura(*Modelo,FRotator::ZeroRotator),FRotator(-68,180,0));
			const FVector Nudo=ArcoVisualJE::Nudo(Mano,Rot);
			for(int32 I=0;I<2;++I)
			{
				if(!Cuerdas[I]) continue;
				const FVector Extremo=ArcoVisualJE::Punta(Mano,Rot,I==0);
				Cuerdas[I]->SetWorldLocationAndRotation(Extremo,(Extremo-Nudo).Rotation());
				Cuerdas[I]->SetWorldScale3D(FVector((Extremo-Nudo).Size()/100.,1.25,1.25));
			}
		}
		const FVector Centro(0,0,(Ancho ? 123 : 94)-Caida*16);
		const FVector Pos=Centro+FVector((Ancho ? 505 : AgujaVado || Varas[0] ? 440 : 385)+Caida*56,0,10).RotateAngleAxis(Angulo+(EsArcher?53:-53)*Giro,FVector::UpVector);
		Camara->SetWorldLocationAndRotation(Pos,(Centro-Pos).Rotation());
		Camara->CaptureScene();
		Invalidate(EInvalidateWidgetReason::Paint);
	}
	virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& E) override
	{
		if(E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
		return FReply::Handled().CaptureMouse(AsShared());
	}
	virtual FReply OnMouseMove(const FGeometry&,const FPointerEvent& E) override
	{
		if(!HasMouseCapture()) return FReply::Unhandled();
		Angulo=FMath::UnwindDegrees(Angulo-E.GetCursorDelta().X*.6);
		return FReply::Handled();
	}
	virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent& E) override
	{
		return E.GetEffectingButton()==EKeys::LeftMouseButton && HasMouseCapture() ?
			FReply::Handled().ReleaseMouseCapture() : FReply::Unhandled();
	}
	virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& E,
		int32 Capa,const FWidgetStyle&,bool) const override
	{
		if(!Camara || Opacidad<=0.f) return Capa;
		const FVector2f D=G.GetLocalSize();
		// SCS_SceneColorHDR entrega opacidad inversa. La sombra de contacto queda en el suelo.
		for(int I=0;I<7;++I)
		{
			const float R=D.X*(.23f-I*.023f);
			const float H=D.Y*(.057f-I*.005f);
			FSlateDrawElement::MakeBox(E,Capa,G.ToPaintGeometry(FVector2f(2*R,H),
				FSlateLayoutTransform(FVector2f(.5f*D.X-R,D.Y*.89f-H*.5f))),
				&Sombra,ESlateDrawEffect::None,FLinearColor(.004f,.002f,.011f,.25f*Opacidad*(1.f-.68f*Altura)));
		}
		FSlateDrawElement::MakeBox(E,Capa+1,G.ToPaintGeometry(),&Imagen,ESlateDrawEffect::InvertAlpha,
			FLinearColor(.70f,.70f,.70f,1.f));
		return Capa+1;
	}
private:
	UStaticMeshComponent* Accesorio(const TCHAR* Id)
	{
		auto* Malla=Distrito::Buscar(Id);
		if(!Malla) return nullptr;
		auto* M=NewObject<UStaticMeshComponent>();
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetStaticMesh(Malla);
		M->SetCastShadow(false);
		Estudio->AddComponent(M,FTransform::Identity);
		return M;
	}
	void Luz(const FVector& Pos,FLinearColor Color,float Fuerza)
	{
		auto* L=NewObject<UPointLightComponent>();
		L->SetMobility(EComponentMobility::Movable);
		L->SetCastShadows(false);
		L->SetLightColor(Color);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(Fuerza);
		L->SetAttenuationRadius(600);
		Estudio->AddComponent(L,FTransform(Pos));
	}
	// FPreviewScene mantiene las referencias de sus componentes hasta cerrar el selector.
	TStrongObjectPtr<UTextureRenderTarget2D> Salida;
	FSlateBrush Imagen;
	FSlateRoundedBoxBrush Sombra{FLinearColor::White};
	TStrongObjectPtr<UAnimSequence> Entrada,Espera;
	bool EsArcher=false;
	float Altura=0,Opacidad=0,Retardo=0;
	double Inicio=0;
	TUniquePtr<FPreviewScene> Estudio;
	USkeletalMeshComponent* Modelo=nullptr;
	USceneCaptureComponent2D* Camara=nullptr;
	UStaticMeshComponent* Arco=nullptr;
	UStaticMeshComponent* Cuerdas[2]={};
	UStaticMeshComponent* Daga=nullptr;
	bool Ancho=false;
	UStaticMeshComponent* AgujaVado=nullptr;
	FTransform EnCabeza;
	UStaticMeshComponent* Varas[2]={};
	TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Energia;
	FTransform EnPuno[2];
	double Angulo=0, Ultima=0, Proxima=0;
};

class SEscenarioJE final : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SEscenarioJE) {} SLATE_END_ARGS()
	void Construct(const FArguments&,UKitFilo* Kit,int32 Cual)
	{
		Local=Kit;
		Quien=Cual;
		Fondo.Reset(FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Slate/Anden.png")));
		if(Fondo.IsValid())
		{
			Imagen.SetResourceObject(Fondo.Get());
			Imagen.DrawAs=ESlateBrushDrawType::Image;
		}
		ChildSlot[SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(&Imagen).ColorAndOpacity(FLinearColor(.68f,.71f,.84f))]
			+ SOverlay::Slot()[SAssignNew(Modelos,SOverlay)]];
		Actualizar();
		SetCanTick(true);
	}
	virtual void Tick(const FGeometry&,const double Ahora,const float) override
	{
		if(Ahora<Proxima) return;
		Proxima=Ahora+.35;
		Actualizar();
	}
private:
	void Actualizar()
	{
		TArray<int32> Grupo{Quien};
		if(Local.IsValid() && Local->GetWorld() && Local->GetWorld()->GetNetMode()!=NM_Standalone)
		{
			for(TActorIterator<AExploradorVeta> It(Local->GetWorld());It && Grupo.Num()<4;++It)
				if(IsValid(It->Cuerpo) && It->Cuerpo!=Local->GetOwner()) Grupo.Add(It->Papel);
		}
#if WITH_EDITOR
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaIdioma")) && FParse::Param(FCommandLine::Get(),TEXT("SelectorCuatro")))
			Grupo={Quien,Quien==1?0:1,Quien,Quien==1?0:1};
#endif
		if(Grupo==Anterior) return;
#if WITH_EDITOR
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaInterfaz")))
			UE_LOG(LogTemp,Display,TEXT("SELECTOR_QA figuras=%d enRed=%d"),Grupo.Num(),
				Local.IsValid() && Local->GetWorld()->GetNetMode()!=NM_Standalone);
#endif
		Anterior=Grupo;
		Modelos->ClearChildren();
		auto Poner=[this,&Grupo](int I,float X,float Y,float H)
		{
			const float W=H*.8f;
			Modelos->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(X-W*.5f,Y-H*.89f,0,0)
				[SNew(SBox).WidthOverride(W).HeightOverride(H)[SNew(SModeloJE,Grupo[I],I)]];
		};
		// Coordenadas del centro de las botas en el lienzo 1600 x 900. La plaza local queda al frente.
		switch(Grupo.Num())
		{
		case 1: Poner(0,834,692,740); break;
		case 2: Poner(1,983,681,580); Poner(0,692,698,624); break;
		case 3: Poner(1,643,675,465); Poner(2,1029,675,465); Poner(0,836,705,540); break;
		default: Poner(2,607,681,394); Poner(3,1051,681,394); Poner(1,911,706,425); Poner(0,755,706,445); break;
		}
	}
	TWeakObjectPtr<UKitFilo> Local;
	int32 Quien=0;
	TStrongObjectPtr<UTexture2D> Fondo;
	FSlateBrush Imagen;
	TSharedPtr<SOverlay> Modelos;
	TArray<int32> Anterior;
	double Proxima=0;
};
