#include "KitFilo.h"
#include "AudioJE.h"
#include "IdiomaJE.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "InterfazEstilo.h"
#include "InterfazJE.h"
#include "Sistema/ComponenteCombateJE.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SLeafWidget.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"

namespace
{
const TCHAR* Archivos[] = {TEXT("Saludo"),TEXT("Sentarse"),TEXT("Baile"),TEXT("Duda"),TEXT("Avion")};
const TCHAR* Rotulos[] = {TEXT("Saludar"),TEXT("Sentarse"),TEXT("Bailar"),TEXT("¿Y yo qué?"),TEXT("Avioncito")};
class SRuedaSocial : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SRuedaSocial) {}
	SLATE_END_ARGS()
	void Construct(const FArguments&) { SetVisibility(EVisibility::HitTestInvisible); }
	int32 Indice=-1;
	FVector2f Cursor=FVector2f::ZeroVector;
	virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(450,450);}
	virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& E,
		int32 L,const FWidgetStyle&,bool) const override
	{
		const FVector2f C=FVector2f(G.GetLocalSize())*.5f;
		const float S=FMath::Min(1.24f,FMath::Min(C.X,C.Y)/242.f);
		const float Escala=G.GetAccumulatedLayoutTransform().GetScale();
		static const FSlateRoundedBoxBrush Disco(FLinearColor::White);
		auto Fondo=[&](int32 Z,float Radio,FLinearColor Color)
		{
			const FVector2f R(Radio*S,Radio*S);
			FSlateDrawElement::MakeBox(E,L+Z,G.ToPaintGeometry(R*2.f,FSlateLayoutTransform(C-R)),&Disco,ESlateDrawEffect::None,Color);
		};
		Fondo(0,199.f,FLinearColor(.003f,.007f,.018f,.9f));
		auto Linea=[&](int32 Z,TArray<FVector2f> P,FLinearColor Color,float Ancho){
			for(auto& V:P) V=C+V*S;
			FSlateDrawElement::MakeLines(E,L+Z,G.ToPaintGeometry(),MoveTemp(P),ESlateDrawEffect::None,Color,true,Ancho*S*Escala);
		};
		auto Texto=[&](FVector2f P,const FString& T,int32 Tam,FLinearColor Col){
			auto Font=EstiloUI::Titular(FMath::Max(9,FMath::RoundToInt(Tam*S)));
			FVector2f D(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T,Font));
			FSlateDrawElement::MakeText(E,L+6,G.ToPaintGeometry(D,FSlateLayoutTransform(C+P*S-D*.5f)),T,Font,ESlateDrawEffect::None,Col);
		};
		auto V=[](float A){return FVector2f(FMath::Sin(A),-FMath::Cos(A));};
		for(int32 I=0;I<5;++I)
		{
			const float A=I*2*PI/5;
			const bool Elegido=I==Indice;
			const auto Tinta=Elegido?EstiloUI::Ambar:EstiloUI::Cian;
			TArray<FVector2f> Arco,Borde;
			for(int32 J=0;J<=48;++J)
			{
				auto U=V(A+.605f*(J/24.f-1));
				Arco.Add(U*134.f); Borde.Add(U*193.f);
			}
			Linea(1,Arco,Elegido?FLinearColor(.085f,.055f,.028f,.99f):FLinearColor(.012f,.026f,.054f,.93f),113);
			Linea(2,Borde,Tinta,Elegido?6:2);
			const FVector2f P=V(A)*(I==2 || I==3?123.f:139.f);
			const FVector2f H=P+FVector2f(0,-27);
			TArray<FVector2f> Cabeza;
			for(int32 J=0;J<=16;++J) Cabeza.Add(H+V(J*PI/8)*5.f);
			Linea(3,Cabeza,Tinta,3);
			const FVector2f Cuello=H+FVector2f(0,10), Cadera=H+FVector2f(I==2?6:0,28);
			Linea(3,{Cuello,Cadera},Tinta,4);
			const FVector2f Manos[][2]={{{-15,14},{17,-18}},{{-12,16},{16,15}},{{-21,-14},{20,9}},{{-21,-6},{21,-6}},{{-26,0},{26,-6}}};
			Linea(3,{Cuello+Manos[I][0],Cuello+FVector2f(-10,I==3?5:0),Cuello,Cuello+FVector2f(10,I==3?5:0),Cuello+Manos[I][1]},Tinta,3);
			Linea(3,{Cadera+FVector2f(I==1?-19:-11,I==1?4:14),Cadera,Cadera+FVector2f(14,I==1?4:I==2?-3:14)},Tinta,3);
			Texto(P+FVector2f(0,33),FString::Printf(TEXT("%d  %s"),I+1,*IdiomaJE::Tr(Rotulos[I])),14,Elegido?EstiloUI::Ambar:EstiloUI::Claro);
		}
		Fondo(4,75.f,FLinearColor(.045f,.10f,.15f));
		Fondo(5,73.f,FLinearColor(.006f,.013f,.032f));
		Texto({0,-15},IdiomaJE::Tr(Indice<0?TEXT("GESTOS"):Rotulos[Indice]),16,EstiloUI::Ambar);
		Texto({0,10},IdiomaJE::Tr(Indice<0?TEXT("Ratón o 1–5"):TEXT("Suelta B")),12,EstiloUI::Claro);
		if(Indice>=0)
		{
			Texto({0,30},IdiomaJE::Tr(TEXT("0  ·  Cancelar")),10,EstiloUI::Cian);
			const FVector2f D=V(Indice*2.f*PI/5.f), N(-D.Y,D.X);
			Linea(7,{D*72.f-N*7.f,D*79.f,D*72.f+N*7.f},EstiloUI::Ambar,4);
		}
		return L+7;
	}
};
}

void UKitFilo::CerrarRueda(APlayerController* PC)
{
	if(!RuedaSocial) return;
	if(GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(RuedaSocial.ToSharedRef());
	RuedaSocial.Reset();
	if(PC) PC->SetIgnoreLookInput(false);
}

void UKitFilo::CerrarRetrato(APlayerController* PC)
{
	if(!Retrato.IsValid()) return;
	if(PC && PC->GetViewTarget()==Retrato.Get() && Personaje()) PC->SetViewTarget(Personaje());
	Retrato->Destroy();
	Retrato.Reset();
}

void UKitFilo::ActualizarGestos(ACharacter* C,APlayerController* PC,bool Disponible)
{
	if(!C->IsLocallyControlled()) return;
	const bool Libre=Disponible && !ControlBloqueado() && !UInterfazJE::HayMenu(this) && !EstaMuerto();
	const bool Accion=PC->IsInputKeyDown(EKeys::LeftMouseButton) || PC->IsInputKeyDown(EKeys::RightMouseButton)
		|| PC->IsInputKeyDown(EKeys::F) || PC->IsInputKeyDown(EKeys::Q) || PC->IsInputKeyDown(EKeys::R)
		|| PC->IsInputKeyDown(EKeys::C) || PC->IsInputKeyDown(EKeys::LeftShift) || Tensando || bGuardia || (Combate && Combate->Ocupado());
	const bool Herido=GolpesRecibidos!=UltimosGolpesSocial;
	UltimosGolpesSocial=GolpesRecibidos;
	const bool Quieto=Libre && !Accion && !Herido && !ManosOcupadas() && Ocupado<=0 &&
		C->GetVelocity().Size2D()<15 && C->GetCharacterMovement()->IsMovingOnGround();
	auto* Anim=C->GetMesh()->GetAnimInstance();
	bool B=PC->IsInputKeyDown(EKeys::B);
#if !UE_BUILD_SHIPPING
	const bool Prueba=(bArcher || FParse::Param(FCommandLine::Get(),TEXT("GestoFiloQA"))) && FParse::Param(FCommandLine::Get(),TEXT("RedGestoQA")) &&
		FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
	const float HoraQA=GetWorld()->GetTimeSeconds();
	if(Prueba) B=bArcher ? (HoraQA>4 && HoraQA<5) || (HoraQA>9 && HoraQA<10)
		: (HoraQA>8 && HoraQA<9) || (HoraQA>12 && HoraQA<13) || (HoraQA>15 && HoraQA<16);
#endif
	const bool Abrir=B && !BAnterior;
	BAnterior=B;
	if(GestoActual.IsValid() && (!Anim || !Anim->Montage_IsPlaying(GestoActual.Get()))) GestoActual.Reset();
	if(!Quieto || Abrir)
	{
		if(Anim && GestoActual.IsValid()) Anim->Montage_Stop(.16f,GestoActual.Get());
		GestoActual.Reset();
	}
	if(!Libre || Accion || Herido) CerrarRetrato(PC);
	else if(PC->WasInputKeyJustPressed(EKeys::V))
	{
		if(Retrato.IsValid()) CerrarRetrato(PC);
		else
		{
			Retrato=GetWorld()->SpawnActor<ACameraActor>();
			if(Retrato.IsValid())
			{
				Retrato->GetCameraComponent()->bConstrainAspectRatio=false;
				Retrato->GetCameraComponent()->SetFieldOfView(65);
				PC->SetViewTarget(Retrato.Get());
			}
		}
	}
	if(Retrato.IsValid())
	{
		const FVector O=C->GetActorLocation()+FVector(0,0,4);
		const FVector Meta=O+C->GetActorForwardVector()*392+FVector(0,0,33);
		FHitResult H;
		const bool Choca=GetWorld()->SweepSingleByChannel(H,O,Meta,FQuat::Identity,ECC_Camera,
			FCollisionShape::MakeSphere(12),FCollisionQueryParams(NAME_None,false,C));
		const FVector Desde=Choca?H.Location:Meta;
		if(FVector::Dist(Desde,O)<96) CerrarRetrato(PC);
		else Retrato->SetActorLocationAndRotation(Desde,(O-Desde).Rotation());
	}
	if(!Quieto){ CerrarRueda(PC); return; }
	if(Abrir && GEngine && GEngine->GameViewport && !RuedaSocial)
	{
		RuedaSocial=SNew(SRuedaSocial);
		GEngine->GameViewport->AddViewportWidgetContent(RuedaSocial.ToSharedRef(),60);
		PC->SetIgnoreLookInput(true);
		DesplazamientoGesto=FVector2f::ZeroVector;
		AudioJE::Interfaz(this,TEXT("Confirmar"));
	}
	if(!RuedaSocial) return;
	if(PC->IsInputKeyDown(EKeys::Zero) || PC->WasInputKeyJustPressed(EKeys::Zero))
	{
		CerrarRueda(PC);
		return;
	}
	auto& R=*StaticCastSharedPtr<SRuedaSocial>(RuedaSocial);
	if(B)
	{
		float X,Y;
		PC->GetInputMouseDelta(X,Y);
		DesplazamientoGesto+=FVector2f(X,-Y);
		if(DesplazamientoGesto.Size()>65) DesplazamientoGesto=DesplazamientoGesto.GetSafeNormal()*65.f;
		const FKey Teclas[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
		for(int32 I=0;I<5;++I) if(PC->IsInputKeyDown(Teclas[I]))
			DesplazamientoGesto=FVector2f(FMath::Sin(I*2.f*PI/5),-FMath::Cos(I*2.f*PI/5))*60.f;
#if !UE_BUILD_SHIPPING
		if(Prueba)
		{
			const int32 Opcion=bArcher ? (HoraQA<9 ? 1 : 0) : (HoraQA<12 ? 2 : HoraQA<15 ? 3 : 4);
			DesplazamientoGesto=FVector2f(FMath::Sin(Opcion*2.f*PI/5),-FMath::Cos(Opcion*2.f*PI/5))*60.f;
		}
#endif
		const int32 Anterior=R.Indice;
		R.Cursor=DesplazamientoGesto.GetSafeNormal();
		R.Indice=DesplazamientoGesto.Size()<10 ? -1 : (5+FMath::RoundToInt(FMath::Atan2(R.Cursor.X,-R.Cursor.Y)*5/(2*PI)))%5;
		if(R.Indice!=Anterior) AudioJE::Interfaz(this,TEXT("Mover"));
		R.Invalidate(EInvalidateWidgetReason::Paint);
		return;
	}
	const int32 I=R.Indice;
	CerrarRueda(PC);
	if(!Anim || I<0) return;
	MostrarGesto(Anim,uint8(I+1));
}

void UKitFilo::MostrarGesto(UAnimInstance* Anim,uint8 Id)
{
	if(Anim && GestoActual.IsValid()) Anim->Montage_Stop(.16f,GestoActual.Get());
	GestoActual.Reset();
	IdGesto=0;
	if(!Anim || !Id || Id>UE_ARRAY_COUNT(Archivos)) return;
	const int32 I=Id-1;
	const FString Ruta=FString::Printf(TEXT("/Game/Personajes/Siro/Gesto_%s.Gesto_%s"),Archivos[I],Archivos[I]);
	if(auto* Sec=LoadObject<UAnimSequence>(nullptr,*Ruta))
	{
		GestoActual=Anim->PlaySlotAnimationAsDynamicMontage(Sec,TEXT("DefaultSlot"),I==1?.46f:.17f,.22f,1.f,I==0 || I==3?1:9999);
		if(GestoActual.IsValid()) IdGesto=Id;
		UE_LOG(LogTemp,Display,TEXT("GESTO %s activo=%d frontal=%d"),Archivos[I],GestoActual.IsValid(),Retrato.IsValid());
	}
}
