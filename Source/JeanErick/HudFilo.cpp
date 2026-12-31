#include "HudFilo.h"
#include "MandoJE.h"
#include "Sistema/DificultadJE.h"
#include "RedVeta.h"
#include "ImageUtils.h"
#include "Fonts/FontMeasure.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/LocalPlayer.h"
#include "PlanetaMinas.h"
#include "PlanetaSaldo.h"
#include "NaveBase.h"
#include "InterfazJE.h"
#include "Sistema/EnemigoJE.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"

#include "AtributosJE.h"
#include "EstadisticasJE.h"
#include "ComponenteProgresionJE.h"
#include "DatosJE.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "EquipoJE.h"
#include "AtlasGuia.h"
#include "Widgets/Images/SImage.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InterfazEstilo.h"
#include "PartidaJE.h"
#include "EngineUtils.h"
#include "NaveTiendaBlockout.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"

// =====================================================================
// Teclas
// =====================================================================

FString NombreTeclaJE(const FKey& T)
{
	static const TMap<FName, FString> Nombres = {
		{ EKeys::LeftMouseButton.GetFName(), TEXT("Clic izq") }, { EKeys::RightMouseButton.GetFName(), TEXT("Clic der") },
		{ EKeys::MiddleMouseButton.GetFName(), TEXT("Clic medio") }, { EKeys::ThumbMouseButton.GetFName(), TEXT("Ratón 4") },
		{ EKeys::ThumbMouseButton2.GetFName(), TEXT("Ratón 5") }, { EKeys::SpaceBar.GetFName(), TEXT("Espacio") },
		{ EKeys::LeftShift.GetFName(), TEXT("Shift") }, { EKeys::LeftControl.GetFName(), TEXT("Ctrl") }, { EKeys::LeftAlt.GetFName(), TEXT("Alt") },
		{ EKeys::Gamepad_FaceButton_Bottom.GetFName(), TEXT("A") }, { EKeys::Gamepad_FaceButton_Right.GetFName(), TEXT("B") },
		{ EKeys::Gamepad_FaceButton_Left.GetFName(), TEXT("X") }, { EKeys::Gamepad_FaceButton_Top.GetFName(), TEXT("Y") },
		{ EKeys::Gamepad_LeftShoulder.GetFName(), TEXT("LB") }, { EKeys::Gamepad_RightShoulder.GetFName(), TEXT("RB") },
		{ EKeys::Gamepad_LeftTrigger.GetFName(), TEXT("LT") }, { EKeys::Gamepad_RightTrigger.GetFName(), TEXT("RT") },
		{ EKeys::Gamepad_LeftThumbstick.GetFName(), TEXT("L3") }, { EKeys::Gamepad_RightThumbstick.GetFName(), TEXT("R3") },
	};
	const FString* N = Nombres.Find(T.GetFName());
	return N ? IdiomaJE::Tr(*N) : T.GetDisplayName(false).ToString();
}

FString TeclasDeAccionJE(const APlayerController* PC, const UInputAction* Accion, bool bMando)
{
	const ULocalPlayer* LP = PC ? PC->GetLocalPlayer() : nullptr;
	const UEnhancedInputLocalPlayerSubsystem* S = LP ? LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	TArray<FString> Partes;
	if (S && Accion)
	{
		for (const FKey& K : S->QueryKeysMappedToAction(Accion))
		{
			if (K.IsValid() && K.IsGamepadKey() == bMando)
			{
				Partes.AddUnique(NombreTeclaJE(K));
			}
		}
	}
	return FString::Join(Partes, TEXT(" / "));
}

// =====================================================================
// Piezas dibujadas
// =====================================================================

namespace
{
#include "PatrullaHud.inl"
	// La mira y la tecla F comparten redondeo y nunca marcan cero antes del disparo.
	static FString CuentaCenit(float Segundos)
	{
		const int32 Decimas=FMath::CeilToInt(Segundos*10.f);
		return FString::Printf(TEXT("%d%c%d"),Decimas/10,IdiomaJE::Ingles()?'.':',',Decimas%10);
	}

	class SMarcaObjetivo : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SMarcaObjetivo) {}
        SLATE_END_ARGS()
        void Construct(const FArguments&) {}
        virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(15,15); }
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& E,
            int32 Capa,const FWidgetStyle&,bool) const override
        {
            TArray<FVector2f> Puntos={{1,7},{6,12},{14,2}};
            FSlateDrawElement::MakeLines(E,Capa,G.ToPaintGeometry(),Puntos,ESlateDrawEffect::None,EstiloUI::Cian,true,2.5f);
            return Capa;
        }
    };

	/** Rombo con la distancia sobre el siguiente paso. Fuera de la vista se queda en el borde con una flecha. */
	class SMarcaGuia : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SMarcaGuia) {}
			SLATE_ARGUMENT(TWeakObjectPtr<UKitFilo>, Fuente)
			SLATE_ATTRIBUTE(FVector, Sitio)
		SLATE_END_ARGS()
		void Construct(const FArguments& Args) { Fuente=Args._Fuente; Sitio=Args._Sitio; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
		virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& E,
			int32 Capa,const FWidgetStyle&,bool) const override
		{
			const FVector Meta=Sitio.Get();
			auto* Peon=Fuente.IsValid() ? Cast<APawn>(Fuente->GetOwner()) : nullptr;
			auto* PC=Peon ? Cast<APlayerController>(Peon->GetController()) : nullptr;
			if(!PC || Meta.IsZero()) return Capa;
			const float Metros=FVector::Dist(Meta,Peon->GetActorLocation())/100.f;
			// Al llegar manda el aviso de la tecla.
			// Muy lejos es otra zona: el paso cambia en cuanto se refrescan los objetivos.
			if(Metros<2.6f || Metros>140.f) return Capa;
			int32 X=0,Y=0;
			PC->GetViewportSize(X,Y);
			if(X<=0 || Y<=0) return Capa;
			const FVector2f Tam(G.GetLocalSize()),Medio=Tam*.5f;
			FVector Ojo; FRotator Mirada;
			PC->GetPlayerViewPoint(Ojo,Mirada);
			const FVector V=Mirada.UnrotateVector(Meta+FVector(0,0,70)-Ojo);
			// Zona libre de paneles: el centro de la pantalla.
			const FVector2f Limite(Medio.X-FMath::Min(330.f,Medio.X*.45f),Medio.Y*.56f);
			FVector2D Pixel=FVector2D::ZeroVector;
			FVector2f D;
			bool Fuera=V.X<=20 || !PC->ProjectWorldLocationToScreen(Meta+FVector(0,0,70),Pixel,true);
			if(!Fuera)
			{
				D=FVector2f(Pixel.X*Tam.X/X,Pixel.Y*Tam.Y/Y)-Medio;
				Fuera=FMath::Abs(D.X)>Limite.X || FMath::Abs(D.Y)>Limite.Y;
			}
			else
			{
				D=FVector2f(V.Y,-V.Z);
				// A la espalda la altura engaña: se señala el lado hacia el que hay que girar.
				if(FMath::Abs(D.X)<1) D.X=1;
				D.Y=FMath::Clamp(D.Y,-.35f*FMath::Abs(D.X),.35f*FMath::Abs(D.X));
				D*=10000.f/D.Size();
			}
			if(Fuera) D*=FMath::Min(Limite.X/FMath::Max(1.f,FMath::Abs(D.X)),Limite.Y/FMath::Max(1.f,FMath::Abs(D.Y)));
			const FVector2f C=Medio+D;
			auto Linea=[&](TArray<FVector2f> Puntos,FLinearColor Color,float Grosor,int32 N){
				for(auto& P:Puntos) P+=C;
				FSlateDrawElement::MakeLines(E,Capa+N,G.ToPaintGeometry(),MoveTemp(Puntos),ESlateDrawEffect::None,Color,true,Grosor);
			};
			const TArray<FVector2f> Rombo={{0,-14},{14,0},{0,14},{-14,0},{0,-14}};
			Linea(Rombo,EstiloUI::Oscuro,9.f,0);
			Linea(Rombo,EstiloUI::Ambar,4.5f,1);
			if(Fuera)
			{
				const FVector2f U=D.GetSafeNormal(),N(-U.Y,U.X);
				const TArray<FVector2f> Flecha={U*23.f+N*11.f,U*36.f,U*23.f-N*11.f};
				Linea(Flecha,EstiloUI::Oscuro,9.f,0);
				Linea(Flecha,EstiloUI::Ambar,4.5f,1);
			}
			auto Letra=EstiloUI::Titular(16,0);
			Letra.OutlineSettings.OutlineSize=2;
			Letra.OutlineSettings.OutlineColor=FLinearColor(.006f,.009f,.023f,1);
			const FString Cifra=FString::Printf(TEXT("%d m"),FMath::RoundToInt(Metros));
			const FVector2f Medida(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Cifra,Letra));
			FSlateDrawElement::MakeText(E,Capa+2,G.ToPaintGeometry(Medida,FSlateLayoutTransform(C+FVector2f(-Medida.X*.5f,19))),Cifra,Letra,ESlateDrawEffect::None,EstiloUI::Claro);
			return Capa+2;
		}
	private:
		TWeakObjectPtr<UKitFilo> Fuente;
		TAttribute<FVector> Sitio;
	};

#include "RumboVado.inl"

	/** Solo aparece al cargar, durante la defensa perfecta y al confirmar un impacto. */
	class SIndicadoresVeta : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SIndicadoresVeta) {}
			SLATE_ARGUMENT(TWeakObjectPtr<UKitFilo>, Fuente)
		SLATE_END_ARGS()
		void Construct(const FArguments& Args) { Fuente=Args._Fuente; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
		virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& E,
			int32 Capa,const FWidgetStyle&,bool) const override
		{
			auto* W=Fuente.IsValid() ? Fuente->GetWorld() : nullptr;
			auto* Peon=W ? Cast<APawn>(Fuente->GetOwner()) : nullptr;
			auto* PC=Peon ? Cast<APlayerController>(Peon->GetController()) : nullptr;
			if(!PC || !PC->GetPawn()) return Capa;
			int32 X=0,Y=0;
			PC->GetViewportSize(X,Y);
			if(auto* LP=PC->GetLocalPlayer()){ X=FMath::RoundToInt(X*LP->Size.X); Y=FMath::RoundToInt(Y*LP->Size.Y); }
			if(X<=0 || Y<=0) return Capa;
			const FVector2f Tam(G.GetLocalSize());
			const double Ahora=W->GetTimeSeconds();
			// Proyección en el HUD, sin traza de visibilidad ni cambios en los materiales del mundo.
			if(W->GetNetMode()!=NM_Standalone)
			{
				int32 Zona=-1;
				for(TActorIterator<AExploradorVeta> It(W);It;++It)
					if(It->Cuerpo==Peon){ Zona=It->Sector(); break; }
				for(TActorIterator<AExploradorVeta> It(W);It;++It)
				{
					ACharacter* Otro=It->Cuerpo;
					if(!IsValid(Otro) || Otro==Peon || It->Sector()!=Zona) continue;
					FVector2D Punto;
					if(!PC->ProjectWorldLocationToScreen(Otro->GetActorLocation()+FVector(0,0,132),Punto,true)) continue;
					const auto* Estado=Otro->GetPlayerState();
					FString Nombre=Estado?Estado->GetPlayerName().Left(24):FString();
					if(Nombre.IsEmpty()) Nombre=AExploradorVeta::NombreClase(It->Papel);
					auto FuenteNombre=EstiloUI::Titular(14,0);
					FuenteNombre.OutlineSettings.OutlineSize=2;
					FuenteNombre.OutlineSettings.OutlineColor=FLinearColor(.006f,.009f,.023f,1.f);
					const FVector2f Dim(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Nombre,FuenteNombre));
					const FVector2f Pos(Punto.X*Tam.X/X-Dim.X*.5,Punto.Y*Tam.Y/Y-Dim.Y);
					FSlateDrawElement::MakeText(E,Capa+2,G.ToPaintGeometry(Dim,FSlateLayoutTransform(Pos)),Nombre,FuenteNombre,ESlateDrawEffect::None,EstiloUI::Cian);
				}
			}
			TArray<FVector2f,TInlineAllocator<12>> Barras;
			for(TActorIterator<AEnemigoJE> It(W);It;++It)
			{
				const float Desde=Ahora-It->HoraImpacto;
				if((!It->EstaVivo() && Desde>.7f) || It->IsHidden() ||
					FVector::DistSquared(It->GetActorLocation(),PC->GetPawn()->GetActorLocation())>FMath::Square(6200.)) continue;
				FVector2D Pixel;
				const FVector Base=It->GetActorLocation();
				if(!PC->ProjectWorldLocationToScreen(Base+FVector(0,0,It->AlturaIndicador()*.5),Pixel,true)) continue;
				const FVector2f Centro(Pixel.X*Tam.X/X,Pixel.Y*Tam.Y/Y);
				if(Desde>2.5f && (Centro-Tam*.5f).Size()>58) continue;
				if(!PC->ProjectWorldLocationToScreen(Base+FVector(0,0,It->AlturaIndicador()),Pixel,true)) continue;
				// En pendientes, el origen a los pies puede quedar oculto aunque el torso sea visible.
				if(!PC->LineOfSightTo(*It))
				{
					if(Desde>2.5f) continue;
					FVector Ojo;
					FRotator Mirada;
					PC->GetPlayerViewPoint(Ojo,Mirada);
					FCollisionQueryParams Consulta(SCENE_QUERY_STAT(VisibilidadImpacto),false,Peon);
					Consulta.AddIgnoredActor(*It);
					if(W->LineTraceTestByChannel(Ojo,Base+FVector(0,0,It->AlturaIndicador()*.5),ECC_Visibility,Consulta)) continue;
				}
				FVector2f P(Pixel.X*Tam.X/X-43,Pixel.Y*Tam.Y/Y-10);
				if(P.X < -86 || P.X > Tam.X || P.Y < -8 || P.Y > Tam.Y) continue;
				// Reservar espacio para la cifra que sube. Limitar el desplazamiento en grupos densos.
				auto Ocupado=[&](float YBarra){
					return Barras.ContainsByPredicate([&](const FVector2f& Otra){
						return FMath::Abs(Otra.X-P.X)<90.f && FMath::Abs(Otra.Y-YBarra)<60.f;
					});
				};
				const bool Debajo=Barras.ContainsByPredicate([&](const FVector2f& Otra){
					return FMath::Abs(Otra.X-P.X)<90.f && Otra.Y<P.Y && P.Y-Otra.Y<60.f;
				});
				const float Paso=Debajo ? 61.f : -61.f;
				for(float Dy : {0.f,Paso,-Paso,2.f*Paso})
				{
					const float Fila=P.Y+Dy;
					if(Fila>=50 && Fila<Tam.Y-10 && !Ocupado(Fila))
					{
						P.Y=Fila;
						break;
					}
				}
				Barras.Add(P);
				if(It->EstaVivo())
				{
					const float Vida=FMath::Clamp(It->VidaActual()/FMath::Max(1.f,It->VidaMaxima()),0.f,1.f);
					FSlateDrawElement::MakeBox(E,Capa,G.ToPaintGeometry(FVector2f(86,8),FSlateLayoutTransform(P)),EstiloUI::RedondoChico(),ESlateDrawEffect::None,EstiloUI::Oscuro);
					if(Desde>=0 && Desde<.62f)
					{
						const float Perdida=FMath::Clamp(It->DanoRafaga/FMath::Max(1.f,It->VidaMaxima()),0.f,1.f-Vida);
						const float Resto=Perdida*(1.f-FMath::SmoothStep(.18f,.62f,Desde));
						if(Resto>0) FSlateDrawElement::MakeBox(E,Capa+1,G.ToPaintGeometry(FVector2f(82*Resto,4),FSlateLayoutTransform(P+FVector2f(2+82*Vida,2))),EstiloUI::Blanco(),ESlateDrawEffect::None,EstiloUI::Ambar);
					}
					FSlateDrawElement::MakeBox(E,Capa+1,G.ToPaintGeometry(FVector2f(82*Vida,4),FSlateLayoutTransform(P+FVector2f(2,2))),EstiloUI::Blanco(),ESlateDrawEffect::None,It->EstaAturdido()?EstiloUI::Cian:EstiloUI::Rojo);
				}
				if(Desde<.7f && FOpcionesJE::Get().MostrarDano)
				{
					const bool Crit=It->CriticoRafaga;
					const FString N=FString::Printf(TEXT("%d%s"),FMath::Max(1,FMath::RoundToInt(It->DanoRafaga)),Crit?TEXT("!"):TEXT(""));
					FLinearColor Tinta=Crit ? EstiloUI::Ambar : FLinearColor::White;
					Tinta.A=1.f-FMath::SmoothStep(.42f,.7f,Desde);
					const float Pulso=1.f-FMath::SmoothStep(.025f,.17f,Desde);
					auto Letra=EstiloUI::Titular((Crit?20:16)+FMath::RoundToInt(Pulso*(Crit?5.f:3.f)),0);
					Letra.OutlineSettings.OutlineSize=2;
					Letra.OutlineSettings.OutlineColor=FLinearColor(.006f,.009f,.023f,1);
					const FVector2f Medida(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(N,Letra));
					const FVector2f Origen=P+FVector2f(43-Medida.X*.5f,-Medida.Y-3-16*FMath::SmoothStep(0.f,.54f,Desde));
					FSlateDrawElement::MakeText(E,Capa+2,G.ToPaintGeometry(Medida,FSlateLayoutTransform(Origen)),N,Letra,ESlateDrawEffect::None,Tinta);
					if(It->GolpesRafaga>1)
					{
						const FString Cuenta=FString::Printf(TEXT("×%d"),It->GolpesRafaga);
						auto Mini=EstiloUI::Titular(12,0);
						Mini.OutlineSettings=Letra.OutlineSettings;
						FLinearColor Azul=EstiloUI::Cian;
						Azul.A=Tinta.A;
						FSlateDrawElement::MakeText(E,Capa+2,G.ToPaintGeometry(FVector2f(42,18),FSlateLayoutTransform(Origen+FVector2f(Medida.X+2,Medida.Y*.5f-7))),Cuenta,Mini,ESlateDrawEffect::None,Azul);
					}
				}
			}
			return Capa+2;
		}
	private:
		TWeakObjectPtr<UKitFilo> Fuente;
	};

	class SFocoCombateJE : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SFocoCombateJE) {}
			SLATE_ARGUMENT(TWeakObjectPtr<UKitFilo>, Fuente)
		SLATE_END_ARGS()
		void Construct(const FArguments& Args) { Fuente = Args._Fuente; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(62,62); }
		virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& E,
			int32 Capa,const FWidgetStyle&,bool) const override
		{
			const UKitFilo* K = Fuente.Get();
			if (!K) return Capa;
			const float F = K->ProgresoFoco();
			const float Pulso = K->PulsoContacto();
			FVector2D Blanco(-1,-1),Especial(-1,-1);
			bool Lluvia=false,Tapado=false;
			const bool Mira=K->EsArcher() && K->IndicadoresArcher(Blanco,Especial,Lluvia,Tapado);
			const float Herida=K->PulsoHerida();
			if (!Mira && F <= 0.f && Pulso <= 0.f && Herida<=0) return Capa;
			const FVector2f Centro = FVector2f(G.GetLocalSize())*.5f;
			const FLinearColor Oro(1.f,.65f,.13f);
			auto Trazo = [&](TArray<FVector2f> P,FLinearColor Color)
			{
				FSlateDrawElement::MakeLines(E,Capa,G.ToPaintGeometry(),P,ESlateDrawEffect::None,FLinearColor(0,0,0,(Mira ? .98f : .7f)*Color.A),true,Mira ? 6.f : 4.f);
				FSlateDrawElement::MakeLines(E,Capa+1,G.ToPaintGeometry(),MoveTemp(P),ESlateDrawEffect::None,Color,true,Mira ? 3.f : 2.f);
			};
			if(Herida>0)
			{
				auto* P=Cast<APawn>(K->GetOwner());
				if(auto* PC=P ? Cast<APlayerController>(P->GetController()) : nullptr)
				{
					FVector Ojo;
					FRotator Vista;
					PC->GetPlayerViewPoint(Ojo,Vista);
					const float A=FMath::DegreesToRadians(K->RumboHerida()-float(Vista.Yaw));
					const float Radio=103.f+12.f*Herida;
					TArray<FVector2f> Arco;
					for(int I=-8;I<=8;++I)
					{
						const float B=A+I*.037f;
						Arco.Add(Centro+FVector2f(FMath::Sin(B),-FMath::Cos(B))*Radio);
					}
					const FLinearColor Rojo(1,.095f,.045f,FMath::Min(1.f,Herida*1.8f));
					Trazo(MoveTemp(Arco),Rojo);
					const FVector2f D(FMath::Sin(A),-FMath::Cos(A)),L(-D.Y,D.X);
					const FVector2f Punta=Centro+D*Radio;
					Trazo({Punta-L*9.f,Punta+D*8.f,Punta+L*9.f},Rojo);
				}
			}
			if(Mira)
			{
				const float Restante=K->TiempoCenit();
				const bool Aire=Restante>0.f;
				const FLinearColor Tinta=Tapado ? FLinearColor(1.f,.19f,.055f) : Blanco.X>=0 ? Oro : (Aire ? EstiloUI::Cian : FLinearColor::White);
				const float Rayo=FMath::Lerp(16.f,10.f,K->TensionArco());
				if(Tapado)
				{
					Trazo({Centro-FVector2f(5,5),Centro+FVector2f(5,5)},Tinta);
					Trazo({Centro-FVector2f(-5,5),Centro+FVector2f(-5,5)},Tinta);
				}
				else
				{
					FSlateDrawElement::MakeBox(E,Capa,G.ToPaintGeometry(FVector2f(10,10),FSlateLayoutTransform(Centro-FVector2f(5,5))),EstiloUI::RedondoChico(),ESlateDrawEffect::None,FLinearColor::Black);
					FSlateDrawElement::MakeBox(E,Capa+1,G.ToPaintGeometry(FVector2f(6,6),FSlateLayoutTransform(Centro-FVector2f(3,3))),EstiloUI::RedondoChico(),ESlateDrawEffect::None,Tinta);
				}
				for(float Signo : {-1.f,1.f})
				{
					const FVector2f P=Centro+FVector2f(Signo*Rayo,0);
					Trazo({P+FVector2f(Signo*8,-8),P,P+FVector2f(Signo*8,8)},Tinta);
				}
				if(Aire)
				{
					TArray<FVector2f> Cuenta;
					for(int i=0;i<=48;++i)
					{
						const float A=2.f*PI*Restante/5.f*i/48.f;
						Cuenta.Add(Centro+FVector2f(FMath::Sin(A),-FMath::Cos(A))*26.f);
					}
					const bool Inminente=Restante<=1.5f;
					Trazo(MoveTemp(Cuenta),Inminente ? EstiloUI::Ambar : EstiloUI::Cian);
					if(Inminente)
					{
						const FString Tiempo=CuentaCenit(Restante)+TEXT(" s");
						const FVector2f Base=Centro+FVector2f(-33,34);
						FSlateDrawElement::MakeBox(E,Capa,G.ToPaintGeometry(FVector2f(66,25),FSlateLayoutTransform(Base)),
							EstiloUI::RedondoChico(),ESlateDrawEffect::None,FLinearColor(.008f,.012f,.025f,.92f));
						FSlateDrawElement::MakeText(E,Capa+1,G.ToPaintGeometry(FVector2f(48,24),FSlateLayoutTransform(Base+FVector2f(10,0))),
							Tiempo,EstiloUI::Letra(14),ESlateDrawEffect::None,EstiloUI::Ambar);
					}
				}
				// Dos rombos bajo la mira: los usos del Blink. Se apagan al gastarlos y brillan al volver.
				if(K->CargasBlink()<2 || K->AvisoBlink()>0 || K->PuedeBlink())
					for(int I=0;I<2;++I)
					{
						const FVector2f P=Centro+FVector2f(I ? 8.f : -8.f,36.f);
						const float R=5.f+4.f*K->AvisoBlink();
						Trazo({P+FVector2f(0,-R),P+FVector2f(R,0),P+FVector2f(0,R),P+FVector2f(-R,0),P+FVector2f(0,-R)},
							I<K->CargasBlink() ? FLinearColor(.72f,.42f,1.f) : FLinearColor(.4f,.4f,.5f,.4f));
					}
				auto Marca=[&](FVector2D P,float Radio,FLinearColor Color,int N)
				{
					if(P.X<0) return;
					const FVector2f B=FVector2f(P)*FVector2f(G.GetLocalSize());
					for(int I=0;I<N;++I)
					{
						const float A=2.f*PI*I/N;
						const FVector2f D(FMath::Sin(A),-FMath::Cos(A)),L(-D.Y,D.X);
						const FVector2f Punta=B+D*Radio;
						Trazo({Punta+D*4.f-L*4.f,Punta,Punta+D*4.f+L*4.f},Color);
					}
				};
				if(Blanco.X>=0 && (Blanco-FVector2D(.5,.5)).Size()>.014)
					Marca(Blanco,6.f,Oro,4);
				Marca(Especial,22.f,Lluvia ? FLinearColor(1,.36f,.8f) : EstiloUI::Cian,Lluvia ? 4 : 3);
			}
			if (Mira && K->TensionArco()>0.f)
			{
				const float T=K->TensionArco();
				const float Radio=FMath::Lerp(24.f,6.f,T);
				for (const FVector2f D : {FVector2f(0,1), FVector2f(0,-1)})
					Trazo({Centro+D*Radio,Centro+D*(Radio+6)},T>=1 ? Oro : FLinearColor(.72f,.55f,1,.68f));
			}
			if (F>0.f)
			{
				TArray<FVector2f> Arco;
				Arco.Reserve(41);
				for (int i=0;i<=40;++i)
				{
					const float A=2.f*PI*F*i/40.f;
					Arco.Add(Centro+FVector2f(FMath::Sin(A),-FMath::Cos(A))*16.f);
				}
				Trazo(MoveTemp(Arco),K->EnGuardia() || F>=.999f ? Oro : EstiloUI::Cian);
			}
			if (Pulso>0.f)
			{
				FLinearColor Color=K->ContactoFuerte() ? Oro : FLinearColor::White;
				Color.A=Pulso;
				for (int X : {-1,1}) for (int Y : {-1,1})
				{
					const FVector2f D(X,Y);
					const float R=8.f+6.f*Pulso;
					Trazo({Centro+D*R,Centro+D*(R+(K->ContactoFuerte()?7.f:4.f))},Color);
				}
			}
			return Capa+1;
		}
	private:
		TWeakObjectPtr<UKitFilo> Fuente;
	};

	class SIconoHabilidadJE : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SIconoHabilidadJE) : _Icono(EIconoHabilidadFilo::Combo), _Lado(64.f) {}
			SLATE_ARGUMENT(EIconoHabilidadFilo, Icono)
			SLATE_ARGUMENT(TWeakObjectPtr<UKitFilo>, Fuente)
			SLATE_ARGUMENT(float, Lado)
			SLATE_ATTRIBUTE(float, Falta)
			SLATE_ATTRIBUTE(float, Destello)
			SLATE_ATTRIBUTE(bool, Activa)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			Icono = InArgs._Icono;
			Fuente=InArgs._Fuente;
			static const TCHAR* Nombres[]={TEXT("Corte"),TEXT("Ruptura"),TEXT("Guardia"),TEXT("Rodar"),TEXT("Paso"),TEXT("Corona"),TEXT("Picada"),TEXT("Arco"),TEXT("Daga")};
			static const TCHAR* NombresVado[]={TEXT("V_Golpe"),TEXT("V_Cierre"),TEXT("V_Desvio"),TEXT("V_Niebla"),TEXT("V_Paso"),TEXT("V_Cruce"),TEXT("V_Caida")};
			static const TCHAR* NombresGiro[]={TEXT("G_Redoble"),TEXT("G_Lanza"),TEXT("G_Imagen"),TEXT("G_Quiebro"),TEXT("G_Fondo"),TEXT("G_Vortice"),TEXT("G_Taladro")};
			static const TCHAR* NombresBrasa[]={TEXT("B_Punos"),TEXT("B_Escoria"),TEXT("B_Puerta"),TEXT("B_Embestida"),TEXT("B_Plantar"),TEXT("B_Desafio"),TEXT("B_Martillo")};
			for(int32 J=0;J<5;++J)
			{
				const int32 Id=static_cast<int32>(Icono);
				const FString Ruta=J==3 ? FString(NombresBrasa[FMath::Min(Id,6)]) : J==4 ? FString(NombresGiro[FMath::Min(Id,6)]) : J==2 ? FString(NombresVado[FMath::Min(Id,6)]) : J && Icono==EIconoHabilidadFilo::Esquivar ? FString(TEXT("U_Carcaj"))
					: FString(J ? TEXT("U_") : TEXT(""))+Nombres[J && Id<2 ? Id+7 : Id];
				const TCHAR* N=*Ruta;
				Imagen[J].Reset(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Personajes/%s/T_Hab_%s.T_Hab_%s"),J==3 ? TEXT("Brasa") : J==4 ? TEXT("Giro") : J==2 ? TEXT("Vado") : TEXT("Siro"),N,N)));
				Pincel[J].SetResourceObject(Imagen[J].Get());
				Pincel[J].DrawAs=ESlateBrushDrawType::Image;
			}
			Lado = InArgs._Lado;
			Falta = InArgs._Falta;
			Destello = InArgs._Destello;
			Activa = InArgs._Activa;
		}

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Recorte, FSlateWindowElementList& E,
			int32 Capa, const FWidgetStyle& Estilo, bool bPadreHabilitado) const override
		{
			const FVector2f T(G.GetLocalSize());
			const float F = FMath::Clamp(Falta.Get(0.f), 0.f, 1.f);
			const float Luz = FMath::Clamp(Destello.Get(0.f), 0.f, 1.f);
			const bool bLista = F <= 0.f;
			auto Caja = [&](int32 C, const FVector2f& P, const FVector2f& S, const FSlateBrush* B, const FLinearColor& Col)
			{
				FSlateDrawElement::MakeBox(E, C, G.ToPaintGeometry(S, FSlateLayoutTransform(P)), B, ESlateDrawEffect::None, Col);
			};
			const FLinearColor Borde = Activa.Get(false) ? EstiloUI::Ambar : (bLista ? EstiloUI::Alfa(EstiloUI::Cian, 0.75f) : FLinearColor(0.2f, 0.25f, 0.3f, 0.7f));
			Caja(Capa, FVector2f::ZeroVector, T, EstiloUI::Redondo(), Borde);
			Caja(Capa + 1, FVector2f(2.f, 2.f), T - FVector2f(4.f, 4.f), EstiloUI::Redondo(), Activa.Get(false) ? FLinearColor(0.52f,0.16f,0.028f) : EstiloUI::Oscuro);

			const int32 J=Fuente.IsValid() && Fuente->EsArcher() ? 1 : 0;
			Caja(Capa+2,FVector2f(3,3),T-FVector2f(6,6),&Pincel[Fuente.IsValid() ? Fuente->IdPersonaje() : 0],bLista ? FLinearColor::White : FLinearColor(.36f,.39f,.48f));
			if(J && Icono==EIconoHabilidadFilo::Esquivar)
			{
				const bool Fuego=Fuente->UsaFuego();
				const FLinearColor Elemento=Fuego ? FLinearColor(1,.32f,.052f) : EstiloUI::Cian;
				Caja(Capa+3,FVector2f(3,T.Y-20),FVector2f(T.X-6,17),EstiloUI::Blanco(),FLinearColor(.006f,.01f,.026f,.96f));
				FSlateDrawElement::MakeText(E,Capa+4,G.ToPaintGeometry(T,FSlateLayoutTransform(FVector2f((T.X-(Fuego && !IdiomaJE::Ingles()?47:36))*.5f,T.Y-20))),
					IdiomaJE::Tr(Fuego ? TEXT("FUEGO") : TEXT("RAYO")),EstiloUI::Letra(11),ESlateDrawEffect::None,Elemento);
			}
			if(J && Icono==EIconoHabilidadFilo::Guardia && Fuente->EnHumo())
				Caja(Capa+6,FVector2f(3,T.Y-8),FVector2f((T.X-6)*Fuente->FraccionHumo(),5),EstiloUI::Blanco(),EstiloUI::Cian);
			if(J && Icono==EIconoHabilidadFilo::Combo && Fuente->TensionArco()>0)
				Caja(Capa+3,FVector2f(3,T.Y-8),FVector2f((T.X-6)*Fuente->TensionArco(),5),EstiloUI::Blanco(),EstiloUI::Ambar);
			if (F > 0.f)
			{
				const FVector2f S(T.X - 4.f, (T.Y - 4.f) * F);
				Caja(Capa + 3, FVector2f(2.f, 2.f), S, EstiloUI::Blanco(), FLinearColor(0.f, 0.f, 0.f, 0.55f));
				Caja(Capa + 4, FVector2f(2.f, 2.f + S.Y), FVector2f(S.X, 1.5f), EstiloUI::Blanco(), EstiloUI::Alfa(EstiloUI::Cian, 0.8f));
			}
			if (Luz > 0.f)
			{
				Caja(Capa + 4, FVector2f::ZeroVector, T, EstiloUI::Redondo(), EstiloUI::Alfa(EstiloUI::Cian, 0.55f * Luz));
			}
			return Capa + 4;
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Lado, Lado); }

	private:
		TWeakObjectPtr<UKitFilo> Fuente;
		TStrongObjectPtr<UTexture2D> Imagen[5];
		FSlateBrush Pincel[5];
		EIconoHabilidadFilo Icono = EIconoHabilidadFilo::Combo;
		float Lado = 64.f;
		TAttribute<float> Falta;
		TAttribute<float> Destello;
		TAttribute<bool> Activa;
	};

	FString NombreRarezaHud(ERarezaJE R)
	{
		switch (R)
		{
		case ERarezaJE::Comun:      return TEXT("Común");
		case ERarezaJE::PocoComun:  return TEXT("Poco común");
		case ERarezaJE::Rara:       return TEXT("Rara");
		case ERarezaJE::Epica:      return TEXT("Épica");
		case ERarezaJE::Legendaria: return TEXT("Legendaria");
		default:                    return TEXT("Biológica");
		}
	}

	FString NombreRanuraHud(ERanuraEquipoJE R)
	{
		switch (R)
		{
		case ERanuraEquipoJE::Arma:    return TEXT("Arma");
		case ERanuraEquipoJE::Casco:   return TEXT("Casco");
		case ERanuraEquipoJE::Pecho:   return TEXT("Pecho");
		case ERanuraEquipoJE::Hombros: return TEXT("Hombros");
		case ERanuraEquipoJE::Artefacto: return TEXT("Artefacto");
		case ERanuraEquipoJE::Guantes: return TEXT("Guantes");
		default:                       return TEXT("Botas");
		}
	}

	const ERanuraEquipoJE RanurasHud[] = { ERanuraEquipoJE::Arma, ERanuraEquipoJE::Casco, ERanuraEquipoJE::Pecho,
		ERanuraEquipoJE::Hombros, ERanuraEquipoJE::Guantes, ERanuraEquipoJE::Botas, ERanuraEquipoJE::Artefacto };

	APlayerController* ControlDelKit(const UKitFilo* K)
	{
		const APawn* P = K ? Cast<APawn>(K->GetOwner()) : nullptr;
		return P ? Cast<APlayerController>(P->GetController()) : nullptr;
	}
}

// =====================================================================
// Cuadro de objeto
// =====================================================================

class SMarcaObjeto : public SLeafWidget
{
	int32 Tipo=0;
	float Lado=0;
public:
	SLATE_BEGIN_ARGS(SMarcaObjeto) {}
	SLATE_END_ARGS()
	void Construct(const FArguments&, int32 Id, float Medida) { Tipo=Id; Lado=Medida; }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Lado,Lado); }
	virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& E,int32 C,const FWidgetStyle&,bool) const override
	{
		const FVector2f T=G.GetLocalSize();
		const FColor Paleta[]={FColor(115,241,194),FColor(114,203,255),FColor(255,174,123),FColor(204,154,255),
			FColor(255,231,166),FColor(128,221,249),FColor(253,148,128),FColor(154,182,255),FColor(151,243,197),FColor(229,157,255),
			FColor(255,197,105),FColor(97,248,201)};
		const FLinearColor Tinta=Tipo>=0 && Tipo<UE_ARRAY_COUNT(Paleta) ? FLinearColor::FromSRGBColor(Paleta[Tipo]) : EstiloUI::Ambar;
		auto Linea=[&](TArray<FVector2f> P, bool Acento=false)
		{
			for(auto& V:P) V*=T/20.f;
			FSlateDrawElement::MakeLines(E,C+1,G.ToPaintGeometry(),MoveTemp(P),ESlateDrawEffect::None,
				Acento ? EstiloUI::Ambar : Tinta,true,T.X*.078f);
		};
		switch(Tipo)
		{
		case 0:
			Linea({{5,3},{11,3},{11,10},{17,13},{17,16},{4,16},{4,12},{6,9},{5,3}});
			Linea({{5,7},{11,7}},true); Linea({{4,18},{17,18}},true); break;
		case 1:
			Linea({{4,3},{16,3},{5,7},{15,7},{5,11},{15,11},{4,16},{16,16}});
			Linea({{4,19},{16,19}},true); break;
		case 2:
			Linea({{2,12},{12,4},{18,7},{18,11},{8,18},{2,16},{2,12},{8,14},{18,7}});
			Linea({{8,14},{8,18}},true); break;
		case 3:
			Linea({{4,3},{16,3},{16,6},{5,14},{5,17},{15,17},{15,14},{4,6},{4,3}});
			Linea({{7,15},{10,13},{13,15},{7,15}},true); Linea({{7,6},{13,6}},true); break;
		case 4: // katana
			Linea({{5,14},{13,3},{18,1},{16,6},{7,16},{3,19}});Linea({{2,11},{10,18}},true);break;
		case 5:
			Linea({{3,16},{3,8},{6,4},{10,3},{14,4},{17,8},{17,16},{13,17},{13,11},{7,11},{7,17},{3,16}});
			Linea({{10,3},{10,13}},true);break;
		case 6:
			Linea({{3,3},{7,2},{10,6},{13,2},{17,3},{15,10},{15,16},{10,19},{5,16},{5,10},{3,3}});
			Linea({{5,9},{10,12},{15,9}},true);break;
		case 7:
			Linea({{2,10},{6,4},{12,3},{17,7},{19,14},{13,12},{6,15},{2,10}});
			Linea({{5,16},{13,14},{18,16}},true);break;
		case 8:
			Linea({{5,17},{2,8},{5,10},{5,4},{15,3},{16,10},{13,17},{5,17}});Linea({{6,14},{13,14}},true);break;
		case 9:
			Linea({{2,18},{9,8},{7,5},{18,2},{14,12},{11,10},{2,18}});Linea({{8,12},{14,6}},true);break;
		case 10:
			Linea({{6,11},{2,8},{3,4},{7,2},{11,5},{10,9},{6,11},{16,18},{18,16},{16,14},{18,12},{15,10},{13,12},{10,9}},true);break;
		case 11: // Micelio reparador. Sombrero, tallo y cruz de curación.
			Linea({{2,10},{3,6},{6,3},{10,2},{14,3},{17,6},{18,10},{2,10}});
			Linea({{8,10},{7,16},{4,18}});
			Linea({{7,16},{10,18}});
			Linea({{14,12},{14,19}},true);
			Linea({{10.5f,15.5f},{17.5f,15.5f}},true); break;
		default: break;
		}
		return C+1;
	}
};

void SObjetoJE::Construct(const FArguments& InArgs)
{
	UDatosObjetoJE* O = InArgs._Objeto;
	const FLinearColor Color = O ? UDatosObjetoJE::ColorDeRareza(O->Rareza) : FLinearColor::Gray;
	TSharedPtr<SWidget> Dentro;
	const int32 Celda=GuiaJE::Celda(O);
	if (UTexture2D* Atlas=Celda!=INDEX_NONE ? GuiaJE::Textura() : nullptr)
	{
		Textura.Reset(Atlas);
		GuiaJE::Preparar(Icono,Atlas,Celda);
		Dentro=SNew(SBox).WidthOverride(InArgs._Lado-8.f).HeightOverride(InArgs._Lado-8.f)
			[SNew(SImage).Image(&Icono)];
	}
	else if (UTexture2D* Tex = O ? O->Icono.LoadSynchronous() : nullptr)
	{
		Textura = TStrongObjectPtr<UObject>(Tex);
		Icono.SetResourceObject(Tex);
		Icono.ImageSize = FVector2D(InArgs._Lado, InArgs._Lado);
		Dentro = SNew(SBox).WidthOverride(InArgs._Lado - 8.f).HeightOverride(InArgs._Lado - 8.f)[ SNew(SBorder).BorderImage(&Icono) ];
	}
	else
	{
		// Sin icono todavia: las iniciales de las dos primeras palabras largas ("Botas de impulso" = BI).
		TArray<FString> Palabras;
		FString Iniciales;
		if (O)
		{
			IdiomaJE::Tr(O->Nombre.ToString()).ParseIntoArrayWS(Palabras);
		}
		for (const FString& P : Palabras)
		{
			if (P.Len() > 2 && FChar::IsAlpha(P[0]) && Iniciales.Len() < 2)
			{
				Iniciales += P.Left(1).ToUpper();
			}
		}
		const FString Nombre=O ? O->Nombre.ToString() : FString();
		const FName Id=O ? O->GetFName() : NAME_None;
		const auto* Pieza=Cast<UDatosEquipoJE>(O);
		const int32 Tipo=Pieza ? (O->GetName()==TEXT("Veta_Aguijon") ? 9 : Pieza->Ranura==ERanuraEquipoJE::Botas ? 0 : 4+int32(Pieza->Ranura)) :
			Id==TEXT("Veta_Micelio") ? 11 :
			Id==TEXT("PRUEBA_Botas") || Nombre.StartsWith(TEXT("Botas")) ? 0 :
			Id==TEXT("PRUEBA_Resortes") || Nombre.StartsWith(TEXT("Resorte")) ? 1 :
			Id==TEXT("PRUEBA_Afilador") || Nombre.StartsWith(TEXT("Piedra")) ? 2 :
			Id==TEXT("PRUEBA_Reloj") || Nombre.StartsWith(TEXT("Reloj")) ? 3 : -1;
		if (Tipo>=0) Dentro=SNew(SMarcaObjeto,Tipo,InArgs._Lado-10.f);
		else Dentro = EstiloUI::Texto(Iniciales.IsEmpty() ? TEXT("?") : Iniciales, FMath::RoundToInt(InArgs._Lado * 0.32f), Color);
	}

	ChildSlot
	[
		SNew(SBox)
		.WidthOverride(InArgs._Lado)
		.HeightOverride(InArgs._Lado)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SBorder)
				.BorderImage(EstiloUI::Redondo())
				.BorderBackgroundColor(EstiloUI::Alfa(Color, 0.8f))
				.Padding(2.f)
				[
					SNew(SBorder)
					.BorderImage(EstiloUI::Redondo())
					.BorderBackgroundColor(FLinearColor(Color.R * 0.05f, Color.G * 0.05f, Color.B * 0.05f, 1.f))
					.Padding(2.f)
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					[
						Dentro.ToSharedRef()
					]
				]
			]
			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Bottom)
			.Padding(FMargin(0.f, 0.f, 4.f, 2.f))
			[
				EstiloUI::Texto(InArgs._Copias > 1 ? FString::Printf(TEXT("x%d"), InArgs._Copias) : FString(), 10, FLinearColor::White)
			]
		]
	];
}

// =====================================================================
// Panel de items, equipo y estadisticas
// =====================================================================

namespace
{
	/** Cuadro que se puede elegir con raton, flechas o mando. */
	class SCasillaObjetoJE : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SCasillaObjetoJE) {}
		SLATE_END_ARGS()

		TFunction<void()> AlElegir;

		void Construct(const FArguments& InArgs, UDatosObjetoJE* Objeto, int32 Copias, bool bInElegible)
		{
			bElegible = bInElegible;
			ChildSlot
			[
				SNew(SBorder)
				.BorderImage(EstiloUI::Redondo())
				.BorderBackgroundColor_Lambda([this]() { return EstiloUI::Alfa(EstiloUI::Ambar, HasKeyboardFocus() ? 1.f : 0.f); })
				.Padding(3.f)
				[
					SNew(SObjetoJE).Objeto(Objeto).Copias(Copias).Lado(66.f)
				]
			];
		}
		virtual bool SupportsKeyboardFocus() const override { return bElegible; }
		virtual FReply OnFocusReceived(const FGeometry& G, const FFocusEvent& E) override
		{
			if (AlElegir)
			{
				AlElegir();
			}
			return FReply::Handled();
		}
		virtual void OnMouseEnter(const FGeometry& G, const FPointerEvent& E) override
		{
			SCompoundWidget::OnMouseEnter(G, E);
			if (bElegible)
			{
				FSlateApplication::Get().SetKeyboardFocus(AsShared(), EFocusCause::Mouse);
			}
		}

	private:
		bool bElegible = false;
	};
}

void SPanelObjetosJE::Elegir(UDatosObjetoJE* O, int32 Copias)
{
	if (!O || !LugarDetalle.IsValid())
	{
		return;
	}
	const FLinearColor Color = UDatosObjetoJE::ColorDeRareza(O->Rareza);
	LugarDetalle->SetContent(
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)[ SNew(SObjetoJE).Objeto(O).Copias(Copias).Lado(92.f) ]
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(FMargin(18.f, 0.f, 0.f, 0.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ EstiloUI::Texto(O->Nombre.ToString().Replace(TEXT(" (PRUEBA)"),TEXT("")), 20, Color) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 2.f, 0.f, 6.f))
			[
				EstiloUI::Texto(JE_FORMATO("%s   ·   Llevas %d", "%s   ·   Held %d", *IdiomaJE::Tr(NombreRarezaHud(O->Rareza)), Copias), 12, EstiloUI::Suave, false)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Text(IdiomaJE::Texto(O->Descripcion.ToString())).AutoWrapText(true).Font(EstiloUI::Letra(15, false)).ColorAndOpacity(EstiloUI::Claro)
			]
		]);
}

void SPanelObjetosJE::Construct(const FArguments& InArgs, UKitFilo* Kit)
{
	const bool bInteractivo = InArgs._Interactivo;
	TSharedRef<SWrapBox> Cuadros = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5.f, 5.f));
	TSharedRef<SWrapBox> Textos = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(20.f, 12.f));
	TSharedRef<SVerticalBox> Derecha = SNew(SVerticalBox);
	auto Titulo = [](const TCHAR* T) { return EstiloUI::Texto(T, 16, EstiloUI::Ambar); };

	const UComponentePartidaJE* Partida = Kit ? Kit->DatosPartida() : nullptr;
	const UComponenteEquipoJE* Equipo = Kit ? Kit->DatosEquipo() : nullptr;

	int32 Total = 0;
	UDatosObjetoJE* PrimerObjeto = nullptr;
	int32 PrimerasCopias = 0;
	auto Agregar = [&](UDatosObjetoJE* O, int32 Copias)
	{
		if (!O)
		{
			return;
		}
		Total += Copias;
		TSharedRef<SCasillaObjetoJE> Casilla = SNew(SCasillaObjetoJE, O, Copias, bInteractivo);
		TWeakObjectPtr<UDatosObjetoJE> OW(O);
		Casilla->AlElegir = [this, OW, Copias]() { Elegir(OW.Get(), Copias); };
		Cuadros->AddSlot()[ Casilla ];
		if (!PrimerObjeto)
		{
			PrimerObjeto = O;
			PrimerasCopias = Copias;
			if (bInteractivo)
			{
				Primera = Casilla;
			}
		}
		if (!bInteractivo)
		{
			Textos->AddSlot()
			[
				SNew(SBox).WidthOverride(333.f)
				[
					SNew(SBorder).BorderImage(EstiloUI::Redondo()).Padding(FMargin(4,0,0,0))
					.BorderBackgroundColor(UDatosObjetoJE::ColorDeRareza(O->Rareza))
					[
						SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).Padding(FMargin(15,13))
						.BorderBackgroundColor(FLinearColor(.022f,.062f,.083f))
						[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						EstiloUI::Texto(IdiomaJE::Tr(O->Nombre.ToString().Replace(TEXT(" (PRUEBA)"),TEXT(""))) + (Copias > 1 ? FString::Printf(TEXT("  x%d"), Copias) : FString()), 16, UDatosObjetoJE::ColorDeRareza(O->Rareza))
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(IdiomaJE::Texto(O->Descripcion.ToString())).WrapTextAt(297.f).Font(EstiloUI::Letra(14, false)).ColorAndOpacity(EstiloUI::Suave).Margin(FMargin(0,6,0,0))
						]
					]
					]
				]
			];
		}
	};
	if (Partida)
	{
		for (const TObjectPtr<UDatosObjetoJE>& O : Partida->Objetos())
		{
			Agregar(O.Get(), Partida->Copias(O.Get()));
		}
	}
	if (Equipo)
	{
		for (const ERanuraEquipoJE R : RanurasHud)
		{
			Agregar(Equipo->EnRanura(R), 1);
		}
	}

	auto Fila = [&Derecha](const FString& Nombre, const FString& Valor, const FLinearColor& Color)
	{
		Derecha->AddSlot().AutoHeight().Padding(FMargin(0.f, 2.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)[ EstiloUI::Texto(Nombre, 13, EstiloUI::Suave, false) ]
			+ SHorizontalBox::Slot().AutoWidth()[ EstiloUI::Texto(Valor, 13, Color) ]
		];
	};
	Derecha->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 8.f))[ Titulo(TEXT("EQUIPO")) ];
	for (const ERanuraEquipoJE R : RanurasHud)
	{
		const UDatosEquipoJE* P = Equipo ? Equipo->EnRanura(R) : nullptr;
		const FString Base = R == ERanuraEquipoJE::Arma ? (Kit && Kit->EsArcher() ? TEXT("Arco y daga") : Kit && Kit->EsBrasa() ? TEXT("Puerta del horno") : Kit && Kit->EsGiro() ? TEXT("Dagas de energía") : Kit && Kit->EsVado() ? TEXT("El Aro") : TEXT("Katana")) : TEXT("-");
		Fila(NombreRanuraHud(R), P ? P->Nombre.ToString() : Base, P ? UDatosObjetoJE::ColorDeRareza(P->Rareza) : EstiloUI::Claro);
	}
	if (Kit)
	{
		Derecha->AddSlot().AutoHeight().Padding(FMargin(0.f,14.f,0.f,5.f))[ Titulo(TEXT("ESTADÍSTICAS")) ];
		EstadisticasJE::Enumerar(*Kit,[&](const TCHAR* Nombre, int32, int32 Delta, const FString& TotalTexto)
		{
			Fila(Nombre,TotalTexto,Delta>0 ? EstiloUI::Cian : Delta<0 ? EstiloUI::Rojo : EstiloUI::Claro);
		});
	}

	TSharedRef<SVerticalBox> Izquierda = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 12.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ EstiloUI::Texto(JE_FORMATO("ÍTEMS (%d)", "ITEMS (%d)", Total), 18, EstiloUI::Cian) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				EstiloUI::Texto(JE_FORMATO("%s   ·   Shift %d   ·   Bajas %d", "%s   ·   Shift %d   ·   Kills %d", Kit && Kit->EsArcher() ? TEXT("Archer") : Kit && Kit->EsBrasa() ? TEXT("Brasa") : Kit && Kit->EsGiro() ? TEXT("Giro") : Kit && Kit->EsVado() ? TEXT("Vado") : TEXT("Filo"), Partida ? Partida->Numero() : 0, Partida ? Partida->Bajas() : 0), 13, EstiloUI::Suave, false)
			]
		];
	if (Total == 0)
	{
		Izquierda->AddSlot().AutoHeight()
		[
			EstiloUI::Texto(TEXT("Todavía no tienes ítems.\nEncuentra llaves y abre cofres."), 15, EstiloUI::Suave, false)
		];
	}
	else if (bInteractivo)
	{
		Izquierda->AddSlot().FillHeight(1.f)[ SNew(SScrollBox) + SScrollBox::Slot()[ Cuadros ] ];
		Izquierda->AddSlot().AutoHeight().Padding(FMargin(0.f, 14.f, 0.f, 0.f))
		[
			SNew(SBorder)
			.BorderImage(EstiloUI::Redondo())
			.BorderBackgroundColor(FLinearColor(0.02f, 0.071f, 0.084f, 0.95f))
			.Padding(FMargin(16.f))
			[
				SAssignNew(LugarDetalle, SBox).HeightOverride(110.f)
			]
		];
		Elegir(PrimerObjeto, PrimerasCopias);
	}
	else
	{
		Izquierda->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 16.f))[ Cuadros ];
		Izquierda->AddSlot().FillHeight(1.f)[ SNew(SScrollBox) + SScrollBox::Slot()[ Textos ] ];
	}

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(EstiloUI::Redondo())
		.BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Oscuro, 0.965f))
		.Padding(FMargin(28.f, 24.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)[ Izquierda ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(32.f, 0.f, 0.f, 0.f))
			[
				SNew(SBox).WidthOverride(302.f)
				[
					SNew(SBorder).BorderImage(EstiloUI::Redondo()).Padding(FMargin(17,13))
					.BorderBackgroundColor(FLinearColor(.018f,.042f,.066f))
					[ SNew(SScrollBox) + SScrollBox::Slot()[ Derecha ] ]
				]
			]
		]
	];
}

// =====================================================================
// HUD
// =====================================================================

void SHudFilo::Construct(const FArguments& InArgs, UKitFilo* InKit)
{
	TSharedRef<SHorizontalBox> Llaves=SNew(SHorizontalBox);
	const TCHAR* Grados[]={TEXT("Común"),TEXT("Rara"),TEXT("Épica")};
	const FLinearColor Tintes[]={FLinearColor::FromSRGBColor(FColor(94,246,163)),EstiloUI::Ambar,FLinearColor::FromSRGBColor(FColor(224,139,255))};
	for(int32 I=0;I<3;++I)
	{
		auto Fuente=EstiloUI::Letra(14);
		Fuente.OutlineSettings.OutlineSize=2;
		Fuente.OutlineSettings.OutlineColor=EstiloUI::Oscuro;
		Llaves->AddSlot().AutoWidth().Padding(0,0,15,0)
		[
			SNew(SHorizontalBox)
			+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SMarcaObjeto,10,23.f)]
			+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(5,0)
			[SNew(STextBlock).Font(Fuente).ColorAndOpacity(Tintes[I])
				.Text_Lambda([this,I,Grado=Grados[I]](){return IdiomaJE::Texto(FString::Printf(TEXT("%s %d"),*IdiomaJE::Tr(Grado),LlavesHud[I]));})]
		];
	}
	Kit = InKit;
	for(int32 I=0;I<5;++I)
	{
		const TCHAR* Archivo=I==3?TEXT("Slate/Patrulla_Brasa.png"):I==4?TEXT("Slate/Patrulla_Giro.png"):I==2?TEXT("Slate/Patrulla_Vado.png"):I?TEXT("Slate/Patrulla_Archer.png"):TEXT("Slate/Patrulla_Filo.png");
		Retratos[I].Reset(FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/Archivo));
		Caras[I].SetResourceObject(Retratos[I].Get());
		Caras[I].DrawAs=ESlateBrushDrawType::Image;
	}
	if (Kit.IsValid())
	{
		Kit->HabilidadesHud(Habilidades);
		if (UComponentePartidaJE* P = Kit->DatosPartida())
		{
			ManejadorGanar = P->AlGanarObjeto.AddSP(this, &SHudFilo::AlGanar);
			TWeakPtr<SHudFilo> Yo = StaticCastSharedRef<SHudFilo>(AsShared());
			ManejadorPartida = P->AlEmpezarPartida.AddLambda([Yo](int32)
			{
				if (const TSharedPtr<SHudFilo> H = Yo.Pin())
				{
					H->bObjetosSucios = true;
				}
			});
		}
	}
	Teclas.SetNum(Habilidades.Num());
	Destellos.Init(0.f, Habilidades.Num());
	auto Pareja = [this]() -> UKitFilo*
	{
		if(!Kit.IsValid()) return nullptr;
		auto* W=Kit->GetWorld();
		if(!W || UGameplayStatics::GetNumLocalPlayerControllers(W)!=2) return nullptr;
		auto* Otro=UGameplayStatics::GetPlayerPawn(W,ControlDelKit(Kit.Get())==W->GetFirstPlayerController()?1:0);
		return Otro ? Otro->FindComponentByClass<UKitFilo>() : nullptr;
	};
	auto SiJugando = [this]() { return Jugando() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; };
	auto SinPanel = [this]() { return Jugando() && !bPanelAbierto ? EVisibility::HitTestInvisible : EVisibility::Collapsed; };

	ChildSlot
	[
		SNew(SOverlay)

		+ SOverlay::Slot()[ CrearBordes() ]
		+ SOverlay::Slot()[ SNew(SIndicadoresVeta).Fuente(Kit).Visibility_Lambda(SinPanel) ]
		+ SOverlay::Slot()[ SNew(SRumboVado).Fuente(Kit).Visibility_Lambda(SinPanel) ]
		+ SOverlay::Slot()[ SNew(SMarcaGuia).Fuente(Kit).Sitio_Lambda([this](){ return MarcaGuia; }).Visibility_Lambda(SinPanel) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(FMargin(36,22,0,0))
		[
			SNew(SVerticalBox).Visibility_Lambda(SiJugando)
			+SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
			[
				SNew(SFichaPilotoJE).Secundaria(false).Caras(Caras)
				.Fuente_Lambda([this](){return Kit.Get();})
				.EnRed_Lambda([this](){return YoEnRed.Get();})
				.Rastro_Lambda([this](){return Rastro;})
			]
			+SVerticalBox::Slot().AutoHeight().Padding(0,7,0,0)[Llaves]
			+SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0,10,0,0)
			[
				SNew(SFichaPilotoJE).Secundaria(true).Caras(Caras)
				.Fuente_Lambda(Pareja)
				.EnRed_Lambda([this](){return SocioEnRed.Get();})
				.Visibility_Lambda([this,Pareja,SinPanel](){
					return (SocioEnRed.IsValid() || Pareja()) ? SinPanel() : EVisibility::Collapsed;
				})
			]
		]
		// Las instrucciones de contexto quedan fuera de las fichas.
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(FMargin(36,0,0,25))
		[
			SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).BorderBackgroundColor(EstiloUI::Oscuro).Padding(12,8)
			.Visibility_Lambda([this,Pareja,SinPanel](){
				if(!Kit.IsValid()) return EVisibility::Collapsed;
				const bool Vagon=Pareja() && ((!Kit->bPasajero && Kit->bPuedeMontar) ||
					(Kit->bPasajero && ControlDelKit(Kit.Get())!=Kit->GetWorld()->GetFirstPlayerController()));
				return Kit->EsperandoSalida() || Vagon ? SinPanel() : EVisibility::Collapsed;
			})
			[
				SNew(STextBlock).Font(EstiloUI::Letra(14)).ColorAndOpacity(EstiloUI::Cian)
				.Text_Lambda([this](){
					if(!Kit.IsValid()) return FText::GetEmpty();
					if(Kit->EsperandoSalida()) return IdiomaJE::Texto(TEXT("Protección de llegada · Avanza o usa una habilidad"));
					if(!Kit->bPasajero) return IdiomaJE::Texto(Kit->bEnlaceWeb?TEXT("E · Sentarse"):TEXT("Cruceta arriba · Sentarse"));
					return IdiomaJE::Texto(Kit->bEnlaceWeb?TEXT("E · Bajar   |   H · Bocina"):TEXT("Cruceta arriba · Bajar   |   Derecha · Bocina"));
				})
			]
		]

		// Items recogidos, arriba al centro.
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(FMargin(0.f, 18.f, 0.f, 0.f))
		[
			SNew(SBox).Visibility_Lambda(SinPanel)[ CrearItems() ]
		]

		// Movimientos y ataques, abajo a la derecha (estilo RoR2).
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(FMargin(0.f, 0.f, 32.f, 26.f))
		[
			SNew(SVerticalBox).Visibility_Lambda(SinPanel)
			+SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0,0,0,7)
			[ SAssignNew(FilaEfectos,SWrapBox).PreferredSize(480.f).InnerSlotPadding(FVector2D(5,4)).HAlign(HAlign_Right) ]
			+SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[ CrearHabilidades() ]
		]

		// Shift, tiempo, nivel de los enemigos, bajas y objetivos, arriba a la derecha (estilo RoR2).
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(FMargin(0.f, 22.f, 32.f, 0.f))
		[
			SNew(SBox).Visibility_Lambda(SiJugando)[ CrearShift() ]
		]

		// Registro de lo conseguido, a la izquierda.
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(FMargin(36.f, 0.f, 0.f, 170.f))
		[
			SAssignNew(Registro, SVerticalBox).Visibility_Lambda(SinPanel)
		]

		// Aviso grande del item recien ganado, encima de las habilidades y del aviso de [E].
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(0.f, 0.f, 0.f, 222.f))
		[
			SAssignNew(LugarNotificacion, SBox).Visibility_Lambda(SinPanel)
		]

		// El centro corresponde al rayo de cámara; las marcas usan todo el visor.
		+ SOverlay::Slot()
		[
			SNew(SFocoCombateJE).Fuente(Kit).Visibility_Lambda(SinPanel)
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(EstiloUI::RedondoChico())
			.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.5f))
			.Padding(1.5f)
			.Visibility_Lambda([this,SinPanel]() { return Kit.IsValid() && Kit->EnGuardia() ? SinPanel() : EVisibility::Collapsed; })
			[
				SNew(SBox).WidthOverride(5.f).HeightOverride(5.f)
				[
					SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).BorderBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.95f))
				]
			]
		]

		// Mensajes cortos (Parry, Bloqueado...), al centro un poco abajo.
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(FMargin(0.f, 160.f, 0.f, 0.f))
		[
			SNew(STextBlock)
			.Font(EstiloUI::Letra(24))
			.ShadowOffset(FVector2D(1.f, 1.f))
			.ColorAndOpacity_Lambda([this]() { return FSlateColor(Kit.IsValid() ? Kit->MensajeColor() : FLinearColor::White); })
			.Text_Lambda([this]() { return Kit.IsValid() ? IdiomaJE::Texto(Kit->MensajeVisible()) : FText::GetEmpty(); })
		]

		// Panel de objetos mientras se mantiene Tab.
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SAssignNew(LugarPanel, SBox).WidthOverride(1120.f).HeightOverride(600.f).Visibility(EVisibility::Collapsed)
		]

		+ SOverlay::Slot()[ CrearMuerte() ]
	];
}

SHudFilo::~SHudFilo()
{
	if (UComponentePartidaJE* P = Kit.IsValid() ? Kit->DatosPartida() : nullptr)
	{
		P->AlGanarObjeto.Remove(ManejadorGanar);
		P->AlEmpezarPartida.Remove(ManejadorPartida);
	}
}

bool SHudFilo::Jugando() const
{
	return Kit.IsValid() && !Kit->ControlBloqueado() && !Kit->EstaMuerto();
}

float SHudFilo::FraccionVida() const
{
	return Kit.IsValid() ? FMath::Clamp(Kit->VidaActual() / FMath::Max(Kit->VidaMaxima(), 1.f), 0.f, 1.f) : 0.f;
}

TSharedRef<SWidget> SHudFilo::CrearShift()
{
	auto Personal = [this]() { return Kit.IsValid() ? Kit->DatosPartida() : nullptr; };
	auto Partida = [this,Personal]() {
		if(Kit.IsValid() && UGameplayStatics::GetNumLocalPlayerControllers(Kit.Get())==2)
			if(auto* P=UGameplayStatics::GetPlayerPawn(Kit.Get(),0))
				if(auto* K=P->FindComponentByClass<UKitFilo>()) return K->DatosPartida();
		return Personal();
	};
	auto Dato = [](const FString& Nombre, TFunction<FString()> Valor, const FLinearColor& Color)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)[ EstiloUI::Texto(Nombre, 11, EstiloUI::Suave) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(FMargin(6.f, 0.f, 0.f, 0.f))
			[
				SNew(STextBlock).Font(EstiloUI::Letra(15)).ColorAndOpacity(Color).Text_Lambda([Valor]() { return IdiomaJE::Texto(Valor()); })
			];
	};
	return SNew(SBox).WidthOverride(300.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBorder).BorderImage(EstiloUI::Redondo()).BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Oscuro, 0.89f)).Padding(FMargin(14.f, 8.f, 14.f, 10.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Font(EstiloUI::Titular(17, 160)).ColorAndOpacity(EstiloUI::Ambar)
							.Text_Lambda([Partida]() { const UComponentePartidaJE* P = Partida(); return IdiomaJE::Texto(FString::Printf(TEXT("SHIFT %d"), P ? P->Numero() : 1)); })
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							// Tiempo de la partida, grande como en RoR2 (se detiene en la pausa).
							SNew(STextBlock).Font(EstiloUI::Letra(26)).ColorAndOpacity(EstiloUI::Claro)
							.Text_Lambda([Partida]()
							{
								const UComponentePartidaJE* P = Partida();
								int32 S = P ? FMath::FloorToInt(P->Tiempo()) : 0;
								return IdiomaJE::Texto(FString::Printf(TEXT("%02d:%02d"), S / 60, S % 60));
							})
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 2.f, 0.f, 0.f))
					[
						SNew(STextBlock).Font(EstiloUI::Titular(12, 120))
						.ColorAndOpacity_Lambda([]() { return FSlateColor(DificultadJE::Actual().Color); })
						.Text_Lambda([]() { return FText::FromString(DificultadJE::Nombre(DificultadJE::Indice()).ToUpper()); })
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 4.f, 0.f, 0.f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f)
						[
							Dato(TEXT("ENEMIGOS NV"), [Partida]() { const UComponentePartidaJE* P = Partida();
							return FString::FromInt(P ? P->NivelEnemigos() : 1); }, EstiloUI::Rojo)
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							Dato(TEXT("BAJAS"), [Personal]() { const UComponentePartidaJE* P = Personal(); return FString::FromInt(P ? P->Bajas() : 0); }, EstiloUI::Claro)
						]
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 6.f, 0.f, 0.f))
			[
				SNew(SBorder).BorderImage(EstiloUI::Redondo()).BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Oscuro, 0.6f)).Padding(FMargin(14.f, 8.f, 14.f, 10.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ SAssignNew(ListaObjetivos, SVerticalBox) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(FMargin(0.f, 8.f, 0.f, 0.f))[ SAssignNew(PieObjetivos,STextBlock).Font(EstiloUI::Letra(12,false)).ColorAndOpacity(EstiloUI::Suave).Text(IdiomaJE::Texto(TEXT("TAB  Inventario"))) ]
				]
			]
		];
}

void SHudFilo::RefrescarObjetivos()
{
	// Prioridad 0: una acción disponible aquí y ahora. Después, lo que guía el viaje. Lo demás se lee con TAB.
	struct FObjetivo { FString Texto; bool bHecho; int32 Prioridad=2; };
	TArray<FObjetivo> Lista;
	FString Texto;
	int32 Hechas = 0, Pedidas = 0;
	bool bContrato = false;
	FString ObjetivoVeta, Guia, Cuenta, EstadoCuota, Recibo, Pedido;
	bool EnComedor=false;
	float FraccionCuota=0.f;
	const auto Zona=Kit.IsValid() && Kit->Zona ? Kit->Zona() : UKitFilo::EZona::Tienda;
	const APlanetaSaldo* EnSaldo=Zona==UKitFilo::EZona::Veta ? APlanetaSaldo::De(Kit->GetOwner()) : nullptr;
	const FString Mapa=EnSaldo ? TEXT("GANGA  /  SALDO FINAL") : Zona==UKitFilo::EZona::Veta ? TEXT("NADIR  /  MINA TRAGAHOMBRES") :
		Zona==UKitFilo::EZona::Sala ? TEXT("ENTRENAMIENTO") :
		Zona==UKitFilo::EZona::Nave ? TEXT("NAVE") : TEXT("PUERTO DUDOSO");
	bool bGuiado=false;
	MarcaGuia=FVector::ZeroVector;
	if (Kit.IsValid() && Kit->GetWorld())
	{
		for (TActorIterator<ANaveTiendaBlockout> It(Kit->GetWorld()); It && !bContrato; ++It)
		{
			FString Paso;
			// El socio de pantalla dividida sigue al primer jugador.
			if(Zona!=UKitFilo::EZona::Sala && Kit->GetOwner()==UGameplayStatics::GetPlayerPawn(Kit->GetWorld(),0) && It->GuiaInicio(Paso,MarcaGuia))
			{
				bGuiado=true;
				Lista.Add({Paso,false,-1});
				if(Zona!=UKitFilo::EZona::Veta) Lista.Add({It->GuiaCuota(),false,1});
#if !UE_BUILD_SHIPPING
				static FString Antes;
				if(Antes!=Paso){ Antes=Paso; UE_LOG(LogTemp,Display,TEXT("GUIA_JE %s marca=%s"),*Paso,*MarcaGuia.ToCompactString()); }
#endif
			}
			Cuenta=It->EconomiaHud();
			EnComedor=It->EnRestaurante(Kit->GetOwner());
			if(EnComedor || Zona==UKitFilo::EZona::Tienda || bPanelAbierto) Pedido=It->PedidoHud();
			// Cocinando manda el pedido: la marca no compite con él.
			if(EnComedor && !Pedido.IsEmpty()) MarcaGuia=FVector::ZeroVector;
			TArray<TPair<FString,bool>> Misiones;
            ObjetivoVeta=It->ObjetivoExpedicion(Misiones);
            if(!Misiones.IsEmpty() && !FParse::Param(FCommandLine::Get(),TEXT("RedVeta")))
            {
                // La historia va primero y la compra para los próximos pedidos, segunda.
                for(int32 I=0;I<Misiones.Num();++I)
                    Lista.Add({Misiones[I].Key,Misiones[I].Value,I==0 || I==Misiones.Num()-1 ? 1 : 2});

            }
			bContrato = It->ObjetivoContrato(Texto, Hechas, Pedidas);
			if (!bContrato && !bGuiado && ObjetivoVeta.IsEmpty()) Guia = It->GuiaTablero();
		}
	}
	if(Kit.IsValid() && FParse::Param(FCommandLine::Get(),TEXT("RedVeta")))
	{
		int32 Total=0,Stock=0,Precio=0,Vagon=0;
		AExploradorVeta *Equipo=nullptr,*Yo=nullptr;
		Cuenta.Reset();
		Pedido.Reset();
		SocioEnRed.Reset();
		for(TActorIterator<AExploradorVeta> It(Kit->GetWorld());It;++It)
		{
			Total+=It->Bajas;
			if(!It->EsInvitado){Equipo=*It; Stock=It->Bodega; Precio=It->ValorBodega; Vagon=It->EnCarro;}
			if(It->Cuerpo==Kit->GetOwner()){Yo=*It; Guia=It->Ayuda==It->AccionE ? FString() : It->Ayuda;}
			else if(IsValid(It->Cuerpo)) SocioEnRed=*It;
		}
		YoEnRed=Yo;
		bContrato=false;
		if(Equipo && Yo)
		{
			if(Equipo->EstadoArchivo==2) Lista.Add({TEXT("Error al guardar · progreso en memoria"),false});
			else if(Equipo->EstadoArchivo==1) Lista.Add({TEXT("Copia anterior recuperada"),false});
			const int32 Saldo=Yo->EsInvitado?Equipo->Creditos.Y:Equipo->Creditos.X;
			const int32 Venta=Yo->EsInvitado?Equipo->PorVender.Y:Equipo->PorVender.X;
			const int32 Aportado=Yo->EsInvitado?Equipo->Aportes.Y:Equipo->Aportes.X;
			const int32 Pagado=Equipo->Aportes.X+Equipo->Aportes.Y;
			const bool Cumplida=Pagado>=Equipo->MetaCuota;
			Cuenta=JE_FORMATO("Tus créditos %d  ·  Aportaste %d", "Credits %d  ·  Contributed %d",Saldo,Aportado);
			if(Yo==Equipo)
			{
				const double Ahora=FPlatformTime::Seconds();
				if(bSocioPresente!=SocioEnRed.IsValid())
				{
					bSocioPresente=SocioEnRed.IsValid();
					FinAvisoSocio=Ahora+3.;
				}
				if(Ahora<FinAvisoSocio)
				{
					Cuenta+=TEXT("\n");
					Cuenta+=bSocioPresente
						? (IdiomaJE::Ingles()?TEXT("Teammate connected"):TEXT("Compañero conectado"))
						: (IdiomaJE::Ingles()?TEXT("Teammate disconnected"):TEXT("Compañero desconectado"));
				}
			}
			// El valor de bodega es de la patrulla. La venta solo acredita la parte propia.
			if(Stock>0 && !(Yo->EnMostrador && Venta>0))
			{
				Cuenta+=TEXT("\n");
				Cuenta+=JE_FORMATO("Tu carga por vender · %d cr","Your unsold cargo · %d cr",Venta);
			}
			if(Equipo->PacificoPatrulla && !Yo->ZonaRed)
			{
				Cuenta+=TEXT("\n");
				Cuenta+=IdiomaJE::Tr(Yo->EsInvitado?TEXT("Modo pacífico activado"):TEXT("Pacífico · F6"));
			}
			EstadoCuota=JE_FORMATO("Cuota · Ciclo %d    %d/%d cr","Quota · Cycle %d    %d/%d cr",Equipo->CicloRed(),Pagado,Equipo->MetaCuota);
			FraccionCuota=FMath::Clamp(float(Pagado)/FMath::Max(1,Equipo->MetaCuota),0.f,1.f);
			if(!Guia.IsEmpty() && Guia==Yo->Aviso)
			{
				Recibo=Guia;
				Guia.Reset();
			}
			if(!Yo->ZonaRed && !EnSaldo)
			{
				FString Compra;
				const bool Listo=Equipo->ComprasRed(Compra);
				Lista.Add({Compra,Listo,1});
			}
			if(EnSaldo && !Yo->ZonaRed)
			{
				TArray<TPair<FString,bool>> Suyas;
				EnSaldo->Misiones(Suyas);
				for(int32 I=0;I<Suyas.Num();++I) Lista.Add({Suyas[I].Key,Suyas[I].Value,I==0 ? 1 : 2});
			}
			if(!Yo->ZonaRed && !EnSaldo && Yo->CofresTotales>0)
				Lista.Add({JE_FORMATO("Rescate · Cofres %d/%d · %d cr","Recovery · Chests %d/%d · %d cr",
					FMath::Min(Yo->CofresAbiertos,FMath::Min(3,Yo->CofresTotales)),FMath::Min(3,Yo->CofresTotales),APlanetaMinas::PagoRescate/2),
					Yo->CofresTotales>0 && Yo->CofresAbiertos>=FMath::Min(3,Yo->CofresTotales)});
			if(Yo->EnRampa && !Equipo->EstadoArchivo) Lista.Add({Equipo->Ranura?JE_FORMATO("Autoguardado · Equipo %d", "Autosave · Crew %d",Equipo->Ranura):FString(TEXT("Patrulla temporal")),false});
			if(Yo->ZonaRed==2)
			{
				Pedido=Equipo->Carta();
				if(!Equipo->FaseCocina && !Yo->PuestoCocina())
					Lista.Add({IdiomaJE::Ingles()?TEXT("Kitchen · Beside the board"):TEXT("Cocina · Junto al tablón"),false});
				if(Equipo->FaseCocina==3 && Yo->EnMostrador && Venta>0)
					Lista.Add({IdiomaJE::Ingles()?TEXT("[Y] Sell raw cargo"):TEXT("[Y] Vender carga sin cocinar"),false});
			}
			if(Yo->EnMostrador && Venta>0 && Equipo->FaseCocina!=3)
			{
				const int32 Cocina=Equipo->ValorIngredientes(Yo->EsInvitado);
				if(Cocina && Venta>Cocina) Lista.Add({JE_FORMATO("[Y] Vender también ingredientes · %d cr", "[Y] Sell ingredients too · %d cr",Venta),false});
			}
			if((Yo->EnRampa || Yo->EnMostrador) && Saldo>0 && !Cumplida)
			{
				const int32 Maximo=FMath::Min(Saldo,Equipo->MetaCuota-Pagado);
				FString Opciones=IdiomaJE::Ingles()?TEXT("Pay"):TEXT("Aportar");
				if(Maximo>10 && !Yo->GuiaCruceta) Opciones+=TEXT("  [U] 10");
				if(Maximo>50 && !Yo->GuiaCruceta) Opciones+=TEXT("  [I] 50");
				Opciones+=FString::Printf(TEXT("  [O] %d cr"),Maximo);
				Lista.Add({Opciones,false,0});
			}
		}
		if(Yo && Yo->ZonaRed==1 && Equipo)
			Lista.Add({Equipo->EnPuerto?JE_FORMATO("Destino · %s","Destination · %s",*IdiomaJE::Tr(Equipo->Puerto.IsValid() && Equipo->Puerto->Base.IsValid() ? Equipo->Puerto->Base->NombreMundo(Equipo->Puerto->Base->Rumbo()) : FString(TEXT("Nadir")))):FString(TEXT("Destino · Puerto Dudoso")),false});
		if(Yo && Yo->GuiaCruceta)
		{
			for(auto& Objetivo : Lista) Objetivo.Texto=MandoJE::Ayuda(Objetivo.Texto);
			Guia=MandoJE::Ayuda(Guia);
		}
		if(Guia.IsEmpty() && Recibo.IsEmpty()) Recibo=JE_FORMATO("Bajas en equipo · %d", "Team kills · %d",Total);
		ObjetivoVeta=JE_FORMATO("Vagón %d/6 · Bodega %d · %d cr", "Cart %d/6 · Hold %d · %d cr",Vagon,Stock,Precio);
	}
	// El recuento de guardianes repite dos objetivos de la lista: solo con TAB.
	const bool Recuento=!bPanelAbierto && (ObjetivoVeta.Contains(TEXT("Guardianes ")) || ObjetivoVeta.Contains(TEXT("Guardians ")));
	if(!ObjetivoVeta.IsEmpty() && !Recuento) Cuenta+=TEXT("\n")+ObjetivoVeta;
	if (bContrato)
	{
		Lista.Add({ FString::Printf(TEXT("%s  (%d/%d)"), *Texto, Hechas, Pedidas), Hechas >= Pedidas });
	}
	else if(!Guia.IsEmpty())
	{
		Lista.Add({ Guia, false });
	}
	const UComponentePartidaJE* P = Kit.IsValid() ? Kit->DatosPartida() : nullptr;
	if(!FParse::Param(FCommandLine::Get(),TEXT("RedVeta")) && ObjetivoVeta.IsEmpty() && !bGuiado)
        {
            const int32 Nivel=P ? P->Nivel() : 1;
            if(Nivel>1) Lista.Add({JE_FORMATO("Nivel %d alcanzado", "Level %d reached",Nivel),true});
            Lista.Add({JE_FORMATO("Llega al nivel %d", "Reach level %d",Nivel+1),false});
        }

	for(auto& O:Lista) if(O.Texto.Contains(TEXT("[E]")) || O.Texto.Contains(TEXT("[Y]")) || O.Texto.Contains(TEXT("[U]")) || O.Texto.Contains(TEXT("[D-pad")) || O.Texto.Contains(TEXT("[Cruceta"))) O.Prioridad=0;
	// Tres a la vista: primero lo pendiente que más importa. Un objetivo recién cumplido se queda cinco segundos.
	int32 Ocultos=0;
	const double Hora=FPlatformTime::Seconds();
	const bool Estreno=ClaveObjetivos.IsEmpty();
	for(const auto& O:Lista) if(O.bHecho && !CumplidosHud.Contains(O.Texto)) CumplidosHud.Add(O.Texto,Estreno ? -100. : Hora);
	if(!bPanelAbierto)
	{
		const int32 Todos=Lista.Num();
		Lista.RemoveAll([&](const FObjetivo& O){ return O.bHecho && Hora-CumplidosHud[O.Texto]>5.; });
		Lista.StableSort([](const FObjetivo& A,const FObjetivo& B){ return A.Prioridad<B.Prioridad; });
		if(Lista.Num()>3) Lista.SetNum(3);
		Ocultos=Todos-Lista.Num();
	}
	const FString Pie=Ocultos ? MandoJE::AyudaMenu(JE_FORMATO("TAB  Inventario y %d más", "TAB  Inventory and %d more",Ocultos)) : MandoJE::AyudaMenu(TEXT("TAB  Inventario"));

	FString Clave=Mapa+Pedido+(EnComedor?TEXT("|1|"):TEXT("|0|"))+Cuenta+EstadoCuota+Recibo+Pie+(IdiomaJE::Ingles()?TEXT("EN"):TEXT("ES"));
	for (const FObjetivo& O : Lista)
	{
		Clave += O.Texto + (O.bHecho ? TEXT("1|") : TEXT("0|"));
	}
	if (Clave == ClaveObjetivos || !ListaObjetivos.IsValid())
	{
		return;
	}
	ClaveObjetivos = Clave;
	ListaObjetivos->ClearChildren();
	if(PieObjetivos.IsValid()) PieObjetivos->SetText(FText::FromString(Pie));
	auto Titulo=[this]()
	{
		ListaObjetivos->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,6)
			[EstiloUI::Texto(TEXT("OBJETIVOS"),14,EstiloUI::Claro)];
	};
	if(Pedido.IsEmpty()) Titulo();
	ListaObjetivos->AddSlot().AutoHeight()[EstiloUI::Texto(Mapa,12,EstiloUI::Cian,true)];
	// Reservar altura por línea incluso al cambiar entre dos y tres filas en red.
	TArray<FString> LineasCuenta;
	Cuenta.ParseIntoArrayLines(LineasCuenta,true);
	for(int32 I=0;I<LineasCuenta.Num();++I)
	{
		const bool Ultima=I==LineasCuenta.Num()-1;
		const auto Color=EstiloUI::Ambar;
		ListaObjetivos->AddSlot().AutoHeight().Padding(0,I==0?3.f:1.f,0,Ultima?6.f:0.f)
			[EstiloUI::Texto(LineasCuenta[I],12,Color,true)];
	}
	if(!EstadoCuota.IsEmpty())
	{
		ListaObjetivos->AddSlot().AutoHeight()[EstiloUI::Texto(EstadoCuota,12,EstiloUI::Cian,true)];
		ListaObjetivos->AddSlot().AutoHeight().Padding(0,3,0,6)
		[
			SNew(SBox).HeightOverride(5.f)
			[
				SNew(SHorizontalBox)
				+SHorizontalBox::Slot().FillWidth(FraccionCuota)
				[SNew(SBorder).Padding(0).BorderImage(EstiloUI::Blanco()).BorderBackgroundColor(EstiloUI::Cian)]
				+SHorizontalBox::Slot().FillWidth(1.f-FraccionCuota)
				[SNew(SBorder).Padding(0).BorderImage(EstiloUI::Blanco()).BorderBackgroundColor(FLinearColor(.11f,.18f,.24f))]
			]
		];
	}
	if(!Pedido.IsEmpty())
	{
		TArray<FString> Filas;
		Pedido.ParseIntoArrayLines(Filas,true);
		const auto Acento=EnComedor ? EstiloUI::Ambar : EstiloUI::Suave;
		auto Orden=SNew(SVerticalBox);
		for(int32 I=0;I<Filas.Num();++I)
		{
			Orden->AddSlot().AutoHeight().Padding(0,I?2.f:0.f,0,0)
				[SNew(STextBlock).Font(EstiloUI::Letra(I?12:13,true)).Text(IdiomaJE::Texto(Filas[I])).ColorAndOpacity(I?EstiloUI::Claro:Acento).WrapTextAt(248.f)];
		}
		ListaObjetivos->AddSlot().AutoHeight().Padding(0,1,0,8)
		[
			SNew(SBorder).BorderImage(EstiloUI::Blanco()).BorderBackgroundColor(Acento).Padding(3,0,0,0)
			[
				SNew(SBorder).BorderImage(EstiloUI::Blanco()).Padding(9,6)
				.BorderBackgroundColor(EnComedor?FLinearColor(.115f,.062f,.022f):EstiloUI::Oscuro)
				[Orden]
			]
		];
		Titulo();
	}
	if(!Recibo.IsEmpty())
	{
		ListaObjetivos->AddSlot().AutoHeight().Padding(0,1,0,4)
		[SNew(STextBlock).Font(EstiloUI::Letra(12)).ColorAndOpacity(EstiloUI::Cian).Text(IdiomaJE::Texto(Recibo)).WrapTextAt(244.f)];
	}
	for (const FObjetivo& O : Lista)
	{
		ListaObjetivos->AddSlot().AutoHeight().Padding(FMargin(0.f, 2.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.f, 0.f, 9.f, 0.f))
			[
				O.bHecho ? StaticCastSharedRef<SWidget>(SNew(SMarcaObjetivo)) : StaticCastSharedRef<SWidget>(
				SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).BorderBackgroundColor(EstiloUI::Claro).Padding(1.5f)
				[
					SNew(SBox).WidthOverride(11.f).HeightOverride(11.f)
					[
						SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).BorderBackgroundColor(EstiloUI::Oscuro)
					]
				])
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(IdiomaJE::Texto(O.Texto)).Font(EstiloUI::Letra(bPanelAbierto ? 12 : 14, false)).WrapTextAt(244.f)
				.ColorAndOpacity(O.bHecho ? EstiloUI::Suave : EstiloUI::Claro)
			]
		];
	}
	// El inventario se actualiza durante Tick, después de medir los widgets.
	ListaObjetivos->SlatePrepass(FSlateApplication::Get().GetApplicationScale());
}

void SHudFilo::RefrescarEfectos()
{
	struct FEfecto { FString Sigla; FString Valor; FLinearColor Color; bool bMalo; UDatosObjetoJE* Objeto=nullptr; bool Impacto=false; };
	TArray<FEfecto> Lista;
	const UComponenteProgresionJE* Prog = Kit.IsValid() ? Kit->DatosProgresion() : nullptr;
	if(Kit.IsValid() && !MinaHud.IsValid() && Kit->GetWorld())
		for(TActorIterator<APlanetaMinas> It(Kit->GetWorld());It;++It){MinaHud=*It;break;}
	for(int32 I=0;I<3;++I) LlavesHud[I]=MinaHud.IsValid()?MinaHud->NumeroLlaves(I):0;
	if(Kit.IsValid() && FParse::Param(FCommandLine::Get(),TEXT("RedVeta")))
		for(TActorIterator<AExploradorVeta> It(Kit->GetWorld());It;++It)
			if(It->Cuerpo==Kit->GetOwner()) for(int32 I=0;I<3;++I) LlavesHud[I]=It->Claves[I];
	if(Prog) for(const auto& Entrada:Prog->ObjetosHud())
	{
		auto* O=Entrada.Datos.Get();
		if(!O) continue;
		if(Prog->TieneSinergia(O)) Lista.Add({O->GetName(),TEXT("Sinergia"),EstiloUI::Cian,false,O});
		for(int32 I=0;I<O->Activaciones.Num();++I)
		{
			const float Desde=Prog->TiempoDesdeProc(O,I);
			if(Desde<0) continue;
			const float Falta=O->Activaciones[I].Enfriamiento-Desde;
			if(Desde<.55f || Falta>0)
				Lista.Add({O->GetName(),Falta>0 ? FString::Printf(TEXT("%.1fs"),FMath::Max(.1f,Falta)) : FString(TEXT("Activo")),EstiloUI::Ambar,false,O});
		}
	}
	if (Kit.IsValid())
	{
		if(const float Dosis=Kit->DosisReciente(); Dosis>0.f)
		{
			const FString Valor=FMath::IsNearlyEqual(Dosis,FMath::RoundToFloat(Dosis),.001f)
				? FString::Printf(TEXT("  -%.0f"),Dosis) : FString::Printf(TEXT("  -%.2f"),Dosis);
			Lista.Add({TEXT("Veneno"),Valor,FLinearColor(.59f,1,.17f),true,nullptr,true});
		}
		if(const auto* E=Kit->DatosEquipo())
		{
			const float Segundos=E->RecargaCamada();
			const int Dosis=E->DosisActivas();
			if(Segundos>0) Lista.Add({TEXT("Camada"),FString::Printf(TEXT("%.1fs"),Segundos),EstiloUI::Ambar,false,E->PiezaVeta(9)});
			if(Dosis>0) Lista.Add({TEXT("Dosis"),FString::Printf(TEXT("×%d"),Dosis),EstiloUI::Cian,false,E->PiezaVeta(7)});
		}
		if(Kit->EsArcher())
		{
			const auto A=Kit->ImpactosArcher();
			const auto Confirmar=[&Lista](const TCHAR* Que,uint8 Cantidad,FLinearColor Tinta)
			{
				if(Cantidad) Lista.Add({Que,Cantidad>1 ? FString::Printf(TEXT(" ×%d"),Cantidad) : FString(),Tinta,false,nullptr,true});
			};
			Confirmar(TEXT("Espalda ×2"),A.Espalda,EstiloUI::Ambar);
			Confirmar(TEXT("Aturdido"),A.Aturdido,EstiloUI::Cian);
			Confirmar(TEXT("Rebote"),A.Saltos,FLinearColor(.33f,.76f,1.f));
			Confirmar(TEXT("Quemadura"),A.Fuego,FLinearColor(1.f,.44f,.15f));
			Confirmar(TEXT("Sangrado"),A.Sangrado,FLinearColor(1.f,.28f,.43f));
		}
		// Estados del momento.
		if (Kit->EnGuardia()) { Lista.Add({ TEXT("GUAR"), TEXT("Guardia"), EstiloUI::Cian, false }); }
		if (Kit->Esquivando()) { Lista.Add({ TEXT("INV"), TEXT("Esquiva"), EstiloUI::Claro, false }); }
		if (Kit->EnCirculo()) { Lista.Add({ TEXT("CÍRC"), TEXT("Círculo"), EstiloUI::Ambar, false }); }
		if (FraccionVida() <= 0.3f) { Lista.Add({ TEXT("VIDA"), TEXT("Baja"), EstiloUI::Rojo, true }); }
	}

	FString Clave=IdiomaJE::Ingles()?TEXT("EN"):TEXT("ES");
	for (const FEfecto& E : Lista)
	{
		Clave += E.Sigla + E.Valor + TEXT("|");
	}
	if (Clave == ClaveEfectos || !FilaEfectos.IsValid())
	{
		return;
	}
	ClaveEfectos = Clave;
	FilaEfectos->ClearChildren();
	for (const FEfecto& E : Lista)
	{
		if(E.Impacto)
		{
			FilaEfectos->AddSlot()[
				SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).BorderBackgroundColor(E.Color).Padding(3,0,0,0)
				[
					SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).BorderBackgroundColor(EstiloUI::Oscuro).Padding(9,4)
					[EstiloUI::Texto(IdiomaJE::Tr(E.Sigla)+E.Valor,13,E.Color)]
				]
			];
			continue;
		}
		if(E.Objeto)
		{
			FilaEfectos->AddSlot()[SNew(SVerticalBox)
				+SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SObjetoJE).Objeto(E.Objeto).Lado(38.f)]
				+SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[EstiloUI::Texto(E.Valor,11,E.Color)]];
			continue;
		}
		FilaEfectos->AddSlot()
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).BorderBackgroundColor(E.Color).Padding(1.5f)
				[
					SNew(SBox).WidthOverride(48.f).HeightOverride(30.f)
					[
						SNew(SBorder).BorderImage(EstiloUI::RedondoChico())
						.BorderBackgroundColor(EstiloUI::Alfa(E.bMalo ? FLinearColor(0.18f, 0.01f, 0.01f) : EstiloUI::Oscuro, 0.9f))
						.HAlign(HAlign_Center).VAlign(VAlign_Center)
						[ EstiloUI::Texto(E.Sigla, 10, E.Color) ]
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 1.f, 0.f, 0.f))
			[
				SNew(STextBlock).Text(IdiomaJE::Texto(E.Valor)).Font(EstiloUI::Letra(10)).ColorAndOpacity(EstiloUI::Claro)
				.ShadowOffset(FVector2D(1.f, 1.f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f))
			]
		];
	}
}

TSharedRef<SWidget> SHudFilo::CrearItems()
{
	return SNew(SBorder)
		.BorderImage(EstiloUI::Redondo())
		.BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Suave, 0.35f))
		.Padding(1.f)
		.Visibility_Lambda([this]() { return FilaObjetos.IsValid() && FilaObjetos->GetChildren()->Num() > 0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		[
			SNew(SBorder)
			.BorderImage(EstiloUI::Redondo())
			.BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Oscuro, 0.7f))
			.Padding(FMargin(6.f))
			[
				SAssignNew(FilaObjetos, SWrapBox).PreferredSize(535.f).InnerSlotPadding(FVector2D(4.f, 4.f))
			]
		];
}

TSharedRef<SWidget> SHudFilo::CrearHabilidad(int32 i)
{
	const bool bGrande = Habilidades[i].Espera > 2.f;
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SIconoHabilidadJE)
				.Icono(Habilidades[i].Icono).Fuente(Kit)
				.Lado(bGrande ? 73.f : 63.f)
				.Falta_Lambda([this, i]() { return Habilidades[i].bSinManos ? 1.f : Habilidades[i].Espera > 0.f ? Habilidades[i].Restante / Habilidades[i].Espera : 0.f; })
				.Destello_Lambda([this, i]() { return Destellos[i]; })
				.Activa_Lambda([this, i]() { return Habilidades[i].bActiva; })
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Font(EstiloUI::Letra(24))
				.ColorAndOpacity(FLinearColor::White)
				.ShadowOffset(FVector2D(1.f, 1.f))
				.Text_Lambda([this, i]()
				{
					// Los enfriamientos muy cortos (esquivar) no muestran numero: solo la sombra.
					const FHabilidadHudFilo& H = Habilidades[i];
					if (H.bSinManos) return IdiomaJE::Texto(TEXT("×"));
					if (H.bActiva && H.Icono==EIconoHabilidadFilo::Picada && H.Restante>0.f)
						return IdiomaJE::Texto(CuentaCenit(H.Restante));
					if (H.Restante <= 0.f || H.Espera <= 2.f)
					{
						return FText::GetEmpty();
					}
					return IdiomaJE::Texto(H.Restante < 1.f ? FString::Printf(TEXT("%.1f"), H.Restante) : FString::FromInt(FMath::CeilToInt(H.Restante)));
				})
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 6.f, 0.f, 0.f))
		[
			SNew(SBorder)
			.BorderImage(EstiloUI::RedondoChico())
			.BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Oscuro, 0.8f))
			.Padding(FMargin(7.f, 2.f))
			[
				SNew(STextBlock)
				.Font(EstiloUI::Letra(13))
				.ColorAndOpacity(EstiloUI::Claro)
				.Text_Lambda([this, i]() { return IdiomaJE::Texto(Teclas[i]); })
			]
		];
}

TSharedRef<SWidget> SHudFilo::CrearHabilidades()
{
	TSharedRef<SHorizontalBox> Fila = SNew(SHorizontalBox);
	for (int32 i = 0; i < Habilidades.Num(); ++i)
	{
		Fila->AddSlot().AutoWidth().VAlign(VAlign_Bottom).Padding(FMargin(i==4 ? 19.f : 7.f, 0.f,7.f,0.f))[ CrearHabilidad(i) ];
	}
	return SNew(SBorder).BorderImage(EstiloUI::Redondo()).BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Oscuro,0.68f))
		.Padding(FMargin(9.f,10.f,9.f,6.f))[Fila];

}

TSharedRef<SWidget> SHudFilo::CrearBordes()
{
	// Borde rojo: destello al recibir dano y un latido suave con poca vida.
	auto Fuerte = [this]()
	{
		const float Golpe = Kit.IsValid() ? Kit->DestelloDano() : 0.f;
		const float Poca = Jugando() && FraccionVida() <= 0.3f ? 0.13f + 0.06f * FMath::Sin(Reloj * 5.f) : 0.f;
		return FLinearColor(0.6f, 0.01f, 0.01f, FMath::Max(Golpe * 0.45f, Poca));
	};
	auto Nada = []() { return FLinearColor(0.6f, 0.01f, 0.01f, 0.f); };
	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left)[ SNew(SBox).WidthOverride(220.f)[ SNew(SDegradadoJE).Desde_Lambda(Fuerte).Hasta_Lambda(Nada) ] ]
		+ SOverlay::Slot().HAlign(HAlign_Right)[ SNew(SBox).WidthOverride(220.f)[ SNew(SDegradadoJE).Desde_Lambda(Nada).Hasta_Lambda(Fuerte) ] ]
		+ SOverlay::Slot().VAlign(VAlign_Top)[ SNew(SBox).HeightOverride(140.f)[ SNew(SDegradadoJE).Vertical(true).Desde_Lambda(Fuerte).Hasta_Lambda(Nada) ] ]
		+ SOverlay::Slot().VAlign(VAlign_Bottom)[ SNew(SBox).HeightOverride(140.f)[ SNew(SDegradadoJE).Vertical(true).Desde_Lambda(Nada).Hasta_Lambda(Fuerte) ] ];
}

TSharedRef<SWidget> SHudFilo::CrearMuerte()
{
	auto Aparece = [this]() { return Kit.IsValid() ? FMath::Clamp(Kit->TiempoCaido() / 0.6f, 0.f, 1.f) : 0.f; };
	return SNew(SBorder)
		.BorderImage(EstiloUI::Blanco())
		.BorderBackgroundColor_Lambda([Aparece]() { return FLinearColor(0.03f, 0.f, 0.f, 0.75f * Aparece()); })
		.ColorAndOpacity_Lambda([Aparece]() { return FLinearColor(1.f, 1.f, 1.f, Aparece()); })
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.Visibility_Lambda([this]() { return Kit.IsValid() && Kit->EstaMuerto() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ EstiloUI::Texto(TEXT("C A Í S T E"), 57, FLinearColor(1.f, 0.25f, 0.18f)) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 10.f, 0.f, 0.f))
			[
				SNew(STextBlock)
				.Font(EstiloUI::Letra(18, false))
				.ColorAndOpacity(EstiloUI::Claro)
				.Justification(ETextJustify::Center)
				.WrapTextAt(900.f)
				.Text_Lambda([this]() { return Kit.IsValid() ? IdiomaJE::Texto(Kit->ResumenMuerte()) : FText::GetEmpty(); })
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 26.f, 0.f, 0.f))
			[
				SNew(STextBlock).Font(EstiloUI::Letra(15, false)).ColorAndOpacity(EstiloUI::Suave)
				.Text_Lambda([this]() { return Kit.IsValid() ? Kit->DestinoMuerte() : FText::GetEmpty(); })
			]
		];
}

void SHudFilo::AlGanar(UDatosObjetoJE* Objeto, int32 Copias)
{
	bObjetosSucios = true;
	if (!Objeto || !Registro.IsValid())
	{
		return;
	}
	FGanadoPendiente& Nuevo = PorMostrar.AddDefaulted_GetRef();
	Nuevo.Objeto = TStrongObjectPtr<UDatosObjetoJE>(Objeto);
	Nuevo.Copias = Copias;

	if (AvisosVivos.Num() >= 6)
	{
		Registro->RemoveSlot(AvisosVivos[0].Widget.ToSharedRef());
		AvisosVivos.RemoveAt(0);
	}
	TSharedRef<SWidget> Linea = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[ EstiloUI::Texto(TEXT("Conseguiste "), 13, EstiloUI::Claro, false) ]
		+ SHorizontalBox::Slot().AutoWidth()[ EstiloUI::Texto(Objeto->Nombre.ToString(), 13, UDatosObjetoJE::ColorDeRareza(Objeto->Rareza)) ]
		+ SHorizontalBox::Slot().AutoWidth()[ EstiloUI::Texto(Copias > 1 ? FString::Printf(TEXT(" (%d)"), Copias) : FString(), 13, EstiloUI::Claro, false) ];
	Registro->AddSlot().AutoHeight().Padding(FMargin(0.f, 2.f))[ Linea ];
	AvisosVivos.AddDefaulted_GetRef().Widget = Linea;
}

TSharedRef<SWidget> SHudFilo::CrearNotificacion(UDatosObjetoJE* Objeto, int32 Copias)
{
	const FLinearColor Color = UDatosObjetoJE::ColorDeRareza(Objeto->Rareza);
	const FLinearColor Sombra(0.f, 0.008f, 0.015f, 0.78f);
	const FLinearColor Nada(0.f, 0.008f, 0.015f, 0.f);
	// Sin caja: un fondo oscuro que se desvanece hacia los lados.
	return SNew(SBox).WidthOverride(760.f)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)[ SNew(SDegradadoJE).Desde(Nada).Hasta(Sombra) ]
				+ SHorizontalBox::Slot().FillWidth(1.f)[ SNew(SDegradadoJE).Desde(Sombra).Hasta(Nada) ]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).Padding(FMargin(0.f, 10.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SNew(SObjetoJE).Objeto(Objeto).Copias(Copias).Lado(68.f) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(16.f, 0.f, 0.f, 0.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ EstiloUI::Texto(Objeto->Nombre.ToString(), 20, Color) ]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(IdiomaJE::Texto(Objeto->Descripcion.ToString())).WrapTextAt(430.f).Font(EstiloUI::Letra(13, false)).ColorAndOpacity(EstiloUI::Claro)
						.ShadowOffset(FVector2D(1.f, 1.f))
					]
				]
			]
		];
}

void SHudFilo::ActualizarAvisos(float Dt)
{
	for (int32 i = AvisosVivos.Num() - 1; i >= 0; --i)
	{
		FAvisoVivo& A = AvisosVivos[i];
		A.Edad += Dt;
		A.Widget->SetRenderOpacity(FMath::Min(FMath::Clamp(A.Edad / 0.2f, 0.f, 1.f), FMath::Clamp((7.f - A.Edad) / 0.8f, 0.f, 1.f)));
		if (A.Edad >= 7.f)
		{
			Registro->RemoveSlot(A.Widget.ToSharedRef());
			AvisosVivos.RemoveAt(i);
		}
	}
	if (bNotificando)
	{
		// Si hay mas esperando, cada uno se queda menos tiempo.
		const float Dura = PorMostrar.Num() > 0 ? 1.3f : 3.5f;
		EdadNotificacion += Dt;
		LugarNotificacion->SetRenderOpacity(FMath::Min(FMath::Clamp(EdadNotificacion / 0.15f, 0.f, 1.f), FMath::Clamp((Dura - EdadNotificacion) / 0.3f, 0.f, 1.f)));
		if (EdadNotificacion >= Dura)
		{
			bNotificando = false;
			LugarNotificacion->SetContent(SNullWidget::NullWidget);
		}
	}
	if (!bNotificando && PorMostrar.Num() > 0)
	{
		LugarNotificacion->SetContent(CrearNotificacion(PorMostrar[0].Objeto.Get(), PorMostrar[0].Copias));
		LugarNotificacion->SetRenderOpacity(0.f);
		PorMostrar.RemoveAt(0);
		EdadNotificacion = 0.f;
		bNotificando = true;
	}
}

void SHudFilo::RefrescarObjetos()
{
	TArray<TPair<UDatosObjetoJE*, int32>> Todos;
	FString Firma;
	if(auto* P=Kit.IsValid()?Kit->DatosProgresion():nullptr)
		for(const auto& X:P->ObjetosHud()) if(X.Datos && X.Copias>0)
		{
			Firma+=X.Datos->GetName()+FString::Printf(TEXT(":%d|"),X.Copias);
			Todos.Emplace(X.Datos.Get(),X.Copias);
		}
	if(!bObjetosSucios && Firma==ClaveObjetos) return;
	bObjetosSucios=false;
	ClaveObjetos=Firma;
	// Mismo orden que el inventario: reliquias en orden de adquisición y luego equipo por ranura.
	auto Orden=[](const UDatosObjetoJE* Objeto) -> int32
	{
		const auto* Pieza=Cast<UDatosEquipoJE>(Objeto);
		if(!Pieza) return INDEX_NONE;
		for(int32 I=0; I<UE_ARRAY_COUNT(RanurasHud); ++I)
			if(RanurasHud[I]==Pieza->Ranura) return I;
		return UE_ARRAY_COUNT(RanurasHud);
	};
	Todos.StableSort([Orden](const auto& A,const auto& B){ return Orden(A.Key)<Orden(B.Key); });
	FilaObjetos->ClearChildren();
	const float Lado=Todos.Num()>12 ? 30.f : 40.f;
	for (const TPair<UDatosObjetoJE*, int32>& T : Todos)
	{
		FilaObjetos->AddSlot()[ SNew(SObjetoJE).Objeto(T.Key).Copias(T.Value).Lado(Lado) ];
	}
}

void SHudFilo::Tick(const FGeometry& Geometria, const double TiempoActual, const float Dt)
{
	SCompoundWidget::Tick(Geometria, TiempoActual, Dt);
	if (!Kit.IsValid())
	{
		return;
	}
	Reloj += Dt;

	TArray<float,TInlineAllocator<8>> Antes;
	for(const auto& H : Habilidades) Antes.Add(H.Restante);
	Kit->HabilidadesHud(Habilidades);
	for (int32 i = 0; i < Habilidades.Num(); ++i)
	{
		Destellos[i] = FMath::Max(0.f, Destellos[i] - Dt * 2.5f);
		if (Antes.IsValidIndex(i) && Antes[i] > 0.f && Habilidades[i].Restante <= 0.f && Habilidades[i].Espera > 2.f)
		{
			Destellos[i] = 1.f;
		}
	}

	RefrescoTeclas -= Dt;
	if (RefrescoTeclas <= 0.f)
	{
		RefrescoTeclas = .3f;
		for (int32 i = 0; i < Habilidades.Num(); ++i)
		{
			TArray<FString> Partes;
			const auto* Titular=ControlDelKit(Kit.Get());
			const bool bWeb=Kit.IsValid() && Kit->bEnlaceWeb;
			TeclasDeAccionJE(Titular, Habilidades[i].Accion, MandoJE::EnUso(Titular) || (Titular && Titular!=Titular->GetWorld()->GetFirstPlayerController() && !bWeb)).ParseIntoArray(Partes, TEXT(" / "));
			Teclas[i] = IdiomaJE::Tr(Habilidades[i].Prefijo) + (Partes.Num() > 0 ? Partes[0] : FString(TEXT("-")));
		}
	}

	const float V = FraccionVida();
	Rastro = V >= Rastro ? V : FMath::Max(V, FMath::FInterpTo(Rastro, V, Dt, 3.f) - Dt * 0.05f);

	if (bObjetosSucios || RefrescoEfectos<=Dt)
	{
		RefrescarObjetos();
	}
	RefrescoEfectos -= Dt;
	if (RefrescoEfectos <= 0.f)
	{
		RefrescoEfectos = 0.2f;
		RefrescarEfectos();
		RefrescarObjetivos();
	}
	ActualizarAvisos(Dt);

	// Tab (o Select en el mando) muestra el detalle mientras se mantiene; el juego sigue.
	const APlayerController* PC = ControlDelKit(Kit.Get());
	const bool bPide = Jugando() && (bForzarPanel || (PC && (PC->IsInputKeyDown(EKeys::Tab) || PC->IsInputKeyDown(EKeys::Gamepad_Special_Left))));
	if (bPide != bPanelAbierto)
	{
		bPanelAbierto = bPide;
		RefrescoEfectos = 0.f;
		EntradaPanel=0.f;
		if (bPide)
		{
			LugarPanel->SetContent(SNew(SPanelObjetosJE, Kit.Get()));
		}
		else
		{
			LugarPanel->SetContent(SNullWidget::NullWidget);
		}
		LugarPanel->SetVisibility(bPide ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	}
	if(bPanelAbierto && EntradaPanel<1.f)
	{
		EntradaPanel=FMath::Min(1.f,EntradaPanel+Dt/.145f);
		const float Mezcla=FMath::SmoothStep(0.f,1.f,EntradaPanel);
		LugarPanel->SetRenderOpacity(.32f+.68f*Mezcla);
		LugarPanel->SetRenderTransform(FSlateRenderTransform(FVector2f(0,14.f*(1.f-Mezcla))));
	}
}
