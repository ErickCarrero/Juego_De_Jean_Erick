#include "MonstruoPrueba.h"
#include "DificultadJE.h"
#include "CuerpoJE.h"
#include "FaunaAnimInstance.h"
#include "Net/UnrealNetwork.h"
#include "PlanetaMinas.h"
#include "MuestraVendible.h"
#include "RedVeta.h"
#include "AudioJE.h"
#include "GolpeJE.h"
#include "KitFilo.h"
#include "Distrito.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AMonstruoPrueba::AMonstruoPrueba()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Esf(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Con(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Piel(TEXT("/Game/Nave/Materiales/MI_Nave_FrascoMorado.MI_Nave_FrascoMorado"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Hueso(TEXT("/Game/Nave/Materiales/MI_Nave_Papel.MI_Nave_Papel"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Brillo(TEXT("/Game/Nave/Materiales/MI_Nave_Lampara.MI_Nave_Lampara"));

	auto Pieza = [this](const TCHAR* Nombre, UStaticMesh* M, UMaterialInterface* Mat, const FVector& Pos, const FVector& Escala, const FRotator& Giro = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Nombre);
		C->SetupAttachment(Raiz);
		C->SetStaticMesh(M);
		C->SetMaterial(0, Mat);
		C->SetRelativeLocation(Pos);
		C->SetRelativeRotation(Giro);
		C->SetRelativeScale3D(Escala);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return C;
	};
	// Bicho redondo y gordo, con cuernos de hueso y ojos que brillan.
	Cuerpo = Pieza(TEXT("Cuerpo"), Esf.Object, Piel.Object, FVector(0.f, 0.f, 75.f), FVector(1.6f, 1.4f, 1.3f));
	Cabeza = Pieza(TEXT("Cabeza"), Esf.Object, Piel.Object, FVector(55.f, 0.f, 120.f), FVector(0.85f));
	CuernoIzq = Pieza(TEXT("CuernoIzq"), Con.Object, Hueso.Object, FVector(55.f, -28.f, 165.f), FVector(0.2f, 0.2f, 0.5f), FRotator(20.f, 0.f, -25.f));
	CuernoDer = Pieza(TEXT("CuernoDer"), Con.Object, Hueso.Object, FVector(55.f, 28.f, 165.f), FVector(0.2f, 0.2f, 0.5f), FRotator(20.f, 0.f, 25.f));
	OjoIzq = Pieza(TEXT("OjoIzq"), Esf.Object, Brillo.Object, FVector(92.f, -16.f, 130.f), FVector(0.13f));
	OjoDer = Pieza(TEXT("OjoDer"), Esf.Object, Brillo.Object, FVector(92.f, 16.f, 130.f), FVector(0.13f));
	for (int32 i = 0; i < 3; ++i)
	{
		UStaticMeshComponent* E = Pieza(*FString::Printf(TEXT("Estrella%d"), i), Esf.Object, Brillo.Object, FVector(0.f, 0.f, 200.f), FVector(0.1f));
		E->SetVisibility(false);
		Estrellas.Add(E);
	}
}

namespace Bestia
{
	// Orden de ClipsFauna para los modelos de Arte/Bestias. Carga y Ataque tienen un clip por ataque del enemigo.
	enum { Reposo, Paso, Marcha, Golpe, Aturdido, Muerte, Carga, Ataque=Carga+5, Total=Ataque+5,
		// Solo Iria, desde su segunda fase.
		VReposo=Total, VMarcha, VGolpe, Despegue, VCarga, VAtaque=VCarga+5, TotalReina=VAtaque+5 };
}

bool AMonstruoPrueba::VestirBestia(const FString& Tipo)
{
	auto* Modelo=Distrito::Bestia<USkeletalMesh>(TEXT("SKM_")+Tipo);
	if(!Modelo) return false;
	const bool Reina=Tipo==TEXT("Iria");
	const int32 Ataques=Reina ? 5 : Tipo==TEXT("Centinela") ? 4 : Tipo==TEXT("Acechador") ? 2 : 1;
	TArray<TObjectPtr<UAnimSequence>> Clips;
	Clips.SetNum(Reina ? int32(Bestia::TotalReina) : int32(Bestia::Total));
	auto Cargar=[&Clips,&Tipo](int32 I,const FString& Nombre)
	{
		Clips[I]=Distrito::Bestia<UAnimSequence>(TEXT("AN_")+Tipo+TEXT("_")+Nombre);
		return Clips[I]!=nullptr;
	};
	if(!Cargar(Bestia::Reposo,TEXT("Reposo")) || !Cargar(Bestia::Marcha,TEXT("Marcha")) || !Cargar(Bestia::Golpe,TEXT("Golpe"))
		|| !Cargar(Bestia::Aturdido,TEXT("Aturdido")) || !Cargar(Bestia::Muerte,TEXT("Muerte"))) return false;
	if(EsVoladorVeta() || !Cargar(Bestia::Paso,TEXT("Paso"))) Clips[Bestia::Paso]=Clips[Bestia::Marcha];
	for(int32 I=0;I<5;++I)
	{
		const int32 N=I<Ataques ? I : 0;
		if(!Cargar(Bestia::Carga+I,FString::Printf(TEXT("Carga%d"),N)) || !Cargar(Bestia::Ataque+I,FString::Printf(TEXT("Ataque%d"),N))) return false;
	}
	if(Reina)
	{
		if(!Cargar(Bestia::VReposo,TEXT("VReposo")) || !Cargar(Bestia::VMarcha,TEXT("VMarcha")) || !Cargar(Bestia::VGolpe,TEXT("VGolpe")) || !Cargar(Bestia::Despegue,TEXT("Despegue"))) return false;
		for(int32 I=0;I<5;++I)
			if(!Cargar(Bestia::VCarga+I,FString::Printf(TEXT("VCarga%d"),I)) || !Cargar(Bestia::VAtaque+I,FString::Printf(TEXT("VAtaque%d"),I))) return false;
	}
	ClipsFauna=Clips;
	bBestia=true;
	PielFauna=NewObject<USkeletalMeshComponent>(this);
	PielFauna->SetupAttachment(Raiz);
	PielFauna->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PielFauna->SetGenerateOverlapEvents(false);
	PielFauna->SetCanEverAffectNavigation(false);
	PielFauna->SetSkeletalMeshAsset(Modelo);
	PielFauna->SetRelativeRotation(FRotator(0,-90,0));
	PielFauna->SetAnimInstanceClass(UFaunaAnimInstance::StaticClass());
	// El salto y la guadaña salen de la caja de la pose de reposo.
	PielFauna->SetBoundsScale(1.6f);
	PielFauna->RegisterComponent();
	MenteFauna=Cast<UFaunaAnimInstance>(PielFauna->GetAnimInstance());
	TintaBestia=PielFauna->CreateDynamicMaterialInstance(0);
	return true;
}

void AMonstruoPrueba::MostrarBestia(float Dt)
{
	using E=EEstadoEnemigoJE;
	const bool Aire=EsVoladorVeta(), Tira=UsaProyectilVeta(), Guardian=RangoVeta!=ETipoEnemigoJE::Normal, Reina=EsReina();
	Pasos.Medir(GetActorLocation(),Dt);
	// La zancada de Iria crece con su tamaño.
	const float V=float(Pasos.Ritmo.Size())/(Reina ? FMath::Max(.1f,float(GetActorScale3D().X)) : 1.f);
	const int32 A=FMath::Clamp(AtaqueElegido(),0,4);
	// El pulso termina clavado en el suelo y ahí se recupera.
	const bool Volando=Reina && FaseJefe>0 && D() && D()->AlturaVuelo>0.f && EstaVivo() && !EstaAturdido() && !(Estado==E::Recuperando && A==3);
	// Por encima de esta velocidad el paso se vuelve galope. Los límites se cruzan con holgura para no parpadear.
	const float Corte=(Aire ? 120.f : Tira ? 125.f : Reina ? 150.f : 205.f)*(PoseFauna==Bestia::Marcha ? .8f : 1.f);
	// Iria y su cría llevan sus propios tiempos.
	const bool Propia=Reina || EsCria();
	// La mordida y la tijera se cierran unas centésimas después de lanzarse: el clip arranca antes para que el daño caiga al cerrar.
	const float Cierre=Tira || Propia || A!=0 ? 0.f : Guardian ? .08f : .07f;
	const bool Cierra=Estado==E::Telegrafiando && Cierre>0.f && Reloj<=Cierre;
	const int32 I=Despegando() ? int32(Bestia::Despegue) : Volando ? (Estado==E::Telegrafiando ? Bestia::VCarga+A :
		(Estado==E::Atacando || Estado==E::Recuperando) ? Bestia::VAtaque+A :
		FuerzaGolpeado()>.2f ? int32(Bestia::VGolpe) : V>(PoseFauna==Bestia::VMarcha ? 70.f : 100.f) ? int32(Bestia::VMarcha) : int32(Bestia::VReposo)) :
		!EstaVivo() ? int32(Bestia::Muerte) : EstaAturdido() || Estado==E::Stagger ? int32(Bestia::Aturdido) :
		Estado==E::Telegrafiando && !Cierra ? Bestia::Carga+A :
		(Cierra || Estado==E::Atacando || Estado==E::Recuperando) ? Bestia::Ataque+A :
		FuerzaGolpeado()>.14f ? int32(Bestia::Golpe) : V>Corte ? int32(Bestia::Marcha) : V>22.f && !Aire ? int32(Bestia::Paso) : int32(Bestia::Reposo);
	{
		const FVector G=EstaVivo() && FCuerpoJE::Encendida() ? DesplazamientoGolpe() : FVector::ZeroVector;
		MenteFauna->Empujon=FVector(-G.Y,G.X,0);
		MenteFauna->PesoCadena=I==Bestia::Golpe || I==Bestia::VGolpe ? .45f : 1.f;
	}
	if(I!=PoseFauna)
	{
		const float Entrada=I==Bestia::Despegue ? .14f : I==Bestia::VReposo || I==Bestia::VMarcha ? .22f : I==Bestia::VGolpe ? .05f : I>=Bestia::VAtaque ? .05f : I>=Bestia::VCarga ? .12f :
			I>=Bestia::Ataque ? .04f : I>=Bestia::Carga ? .1f : I==Bestia::Golpe ? .04f : I==Bestia::Muerte ? .07f : I==Bestia::Aturdido ? .12f : .18f;
		PoseFauna=I;
		MenteFauna->Tocar(ClipsFauna[I],I<=Bestia::Marcha || I==Bestia::Aturdido || I==Bestia::VReposo || I==Bestia::VMarcha,Entrada);
	}
	if(I==Bestia::Despegue) MenteFauna->Situar(FMath::Clamp(1.f-Reloj/TiempoDespegue,0.f,1.f));
	if((I>=Bestia::Carga && I<Bestia::Ataque) || (I>=Bestia::VCarga && I<Bestia::VAtaque)) MenteFauna->Situar((AvisoTotal()-Reloj)/FMath::Max(.05f,AvisoTotal()-Cierre));
	// Si la embestida choca antes de tiempo, el cuerpo aterriza ahí mismo en vez de seguir volando.
	if(bEnSalto && !Propia && Estado==E::Recuperando && I>=Bestia::Ataque) MenteFauna->Adelantar(Guardian ? .3f : .32f,.07f);
	bEnSalto=Estado==E::Atacando;
	// Velocidad del suelo a la que cada ciclo apoya sin patinar (Arte/Bestias/animar.py).
	if(I==Bestia::Paso) MenteFauna->Velocidad(FMath::Clamp(V/(Tira ? 51.f : Reina ? 91.f : Guardian ? 94.f : 84.f),.5f,2.4f));
	else if(I==Bestia::Marcha) MenteFauna->Velocidad(Aire ? FMath::Clamp(V/330.f,.8f,1.3f) : FMath::Clamp(V/(Tira ? 211.f : Reina ? 229.f : Guardian ? 415.f : 467.f),.55f,1.7f));

	// Pisadas en el momento en que el clip apoya cada pata.
	if(I==Bestia::Paso || I==Bestia::Marcha)
	{
		const float F=MenteFauna->FraccionClip();
		auto Cruza=[this,F](float C) { return FasePisada<=F ? FasePisada<C && C<=F : C>FasePisada || C<=F; };
		if(!Aire && (Reina && I==Bestia::Marcha ? Cruza(.02f) || Cruza(.2f) || Cruza(.5f) || Cruza(.7f) : I==Bestia::Marcha ? Cruza(.45f) || Cruza(.95f) : Cruza(.02f) || Cruza(.25f) || Cruza(.5f) || Cruza(.75f)))
			EmitirVoz(D()->SonidoPaso,Guardian ? .55f : .3f);
		FasePisada=F;
	}

	// La boca llega al jugador sin atravesarlo: el cuerpo se adelanta al golpear y se aparta si ya está encima.
	float Avance=0.f;
	const bool Golpeando=I==Bestia::Ataque && MenteFauna->Momento()<.24f;
	if(!Tira && !Propia && EstaVivo() && !EstaAturdido())
		if(const APawn* P=PresaVisual())
		{
			const FVector L=GetActorTransform().InverseTransformPositionNoScale(P->GetActorLocation());
			if(L.X>0. && FMath::Abs(L.Y)<L.X)
			{
				const float Hueco=float(L.Size2D())-40.f-(Guardian ? 118.f : 126.f);
				Avance=FMath::Clamp(Hueco,-58.f,Golpeando ? 62.f : 0.f);
			}
		}
	AvanceBestia=FMath::Lerp(AvanceBestia,Avance,1.f-FMath::Exp(-(Golpeando ? 42.f : Estado==E::Atacando ? 30.f : 11.f)*Dt));

	// En rampas el cuerpo sigue la pendiente.
	float Meta=0.f;
	if(!Aire && !Volando && EstaVivo() && PielFauna->WasRecentlyRendered(.4f))
	{
		const FVector F=GetActorForwardVector(), O=GetActorLocation();
		auto Piso=[this,O](const FVector& P)
		{
			FHitResult H;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(PisoBestia),false,this);
			return GetWorld()->LineTraceSingleByChannel(H,P+FVector(0,0,62),P-FVector(0,0,62),ECC_Visibility,Q) && !H.bStartPenetrating
				&& H.ImpactNormal.Z>.6f ? float(H.ImpactPoint.Z) : float(O.Z);
		};
		Meta=FMath::RadiansToDegrees(FMath::Atan2(Piso(O+F*52)-Piso(O-F*52),104.f));
	}
	InclinaBestia=FMath::Lerp(InclinaBestia,FMath::Clamp(Meta,-30.f,30.f),1.f-FMath::Exp(-9.f*Dt));

	// La cría nace creciendo.
	const float Escala=EsCria() ? .92f*FMath::SmoothStep(-.12f,.5f,Tiempo) : Aire ? .78f : Tira ? .92f : 1.f;
	FVector Lugar=EsCria() ? DesplazamientoGolpe()*1.4f+FVector(0,0,-6+5*FMath::Sin(Tiempo*3.7f)) : Aire ? Cuerpo->GetRelativeLocation()-FVector(0,0,62) : DesplazamientoGolpe();
	Lugar.X+=AvanceBestia;
	FRotator Giro(InclinaBestia,0,0);
	// El clip de ataque conserva sus tiempos. Sumar el retroceso alrededor
	// del tórax cuando la animación de herida no puede tomar el relevo.
	if(!Propia && EstaVivo() && FuerzaGolpeado()>0.f)
	{
		const float Peso=Guardian ? .32f : Aire ? .95f : Tira ? .5f : .8f;
		const FRotator Reaccion=LadeoGolpe()*(Peso*(I==Bestia::Golpe ? .42f : 1.f));
		const FVector Torax(0,0,Aire ? 46.f : 62.f);
		Lugar+=Torax-Reaccion.RotateVector(Torax);
		Giro+=Reaccion;
	}
	if(EstaVivo()) CaidaCria=-1.f;
	if(!EstaVivo())
	{
		const float R=(1.f-RestanteMuerte())*5.f;
		if(EsCria())
		{
			if(CaidaCria<0.f)
			{
				// Medida aquí y no en AlMorir para que también caiga en el equipo invitado.
				FHitResult Piso;
				const FVector O=GetActorLocation()+FVector(0,0,40);
				CaidaCria=GetWorld()->LineTraceSingleByChannel(Piso,O,O-FVector(0,0,900),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)) ? float(GetActorLocation().Z-Piso.ImpactPoint.Z) : 600.f;
			}
			Lugar.Z=FMath::Max(-CaidaCria-6.f,Lugar.Z-490.f*R*R);
		}
		if(Aire) Giro.Roll+=74.f*FMath::SmoothStep(.1f,.55f,R);
		Lugar.Z-=(Guardian ? 150.f : 110.f)*FMath::Square(FMath::Clamp((R-2.f)/1.1f,0.f,1.f));
	}
	else if(Aire)
	{
		// Se ladea hacia donde se desplaza.
		const FVector L=GetActorRotation().UnrotateVector(Pasos.Ritmo);
		Giro.Roll+=FMath::Clamp(float(L.Y)*.05f,-18.f,18.f);
	}
	if(Reina)
	{
		const float Talla=FMath::Max(.1f,float(GetActorScale3D().Z));
		// Se inclina hacia donde vuela, girando sobre su centro.
		const FVector L=Volando ? GetActorRotation().UnrotateVector(Pasos.Ritmo) : FVector::ZeroVector;
		LadeoVuelo=FMath::Lerp(LadeoVuelo,FVector(FMath::Clamp(float(L.X)*-.022f,-18.f,12.f),0,FMath::Clamp(float(L.Y)*.03f,-22.f,22.f)),1.f-FMath::Exp(-6.f*Dt));
		Giro.Pitch+=LadeoVuelo.X; Giro.Roll+=LadeoVuelo.Z;
		const FVector Centro(0,0,105);
		Lugar+=Centro-FRotator(LadeoVuelo.X,0,LadeoVuelo.Z).RotateVector(Centro);
		Lugar.Z+=Altura/Talla;
		if(!HasAuthority())
		{
			// La posición llega a saltos por red: a la velocidad del vuelo se notaría.
			const FVector Aqui=GetActorLocation();
			const float Yaw=GetActorRotation().Yaw, K=1.f-FMath::Exp(-15.f*Dt);
			if(LugarRed.IsZero() || FVector::DistSquared(LugarRed,Aqui)>FMath::Square(450.)) { LugarRed=Aqui; GiroRed=Yaw; }
			LugarRed=FMath::Lerp(LugarRed,Aqui,K);
			GiroRed+=FMath::FindDeltaAngleDegrees(GiroRed,Yaw)*K;
			const FRotator Resto(0,FMath::FindDeltaAngleDegrees(Yaw,GiroRed),0);
			Lugar=Resto.RotateVector(Lugar)+GetActorRotation().UnrotateVector(LugarRed-Aqui)/Talla;
			Giro=(Resto.Quaternion()*Giro.Quaternion()).Rotator();
		}
	}
	PielFauna->SetRelativeTransform(FTransform(FRotator(0,-90,0),FVector::ZeroVector,FVector(Escala))*FTransform(Giro,Lugar));

	// La luz propia sube con el aviso del ataque y se apaga al morir.
	const float Brillo=!EstaVivo() ? .12f : Estado==E::Telegrafiando ? 1.f+2.2f*ProgresoTelegrafo() : 1.f+.14f*FaseJefe;
	BrilloBestia=FMath::Lerp(BrilloBestia,Brillo,1.f-FMath::Exp(-(EstaVivo() ? 16.f : 2.2f)*Dt));
	if(TintaBestia) TintaBestia->SetScalarParameterValue(TEXT("Brillo"),BrilloBestia);
#if !UE_BUILD_SHIPPING
	static const bool Ensayo=FParse::Param(FCommandLine::Get(),TEXT("PruebaPoses"));
	if(Ensayo && !Propia) MedirContacto();
#endif
}

#if !UE_BUILD_SHIPPING
// Dónde está de verdad la parte que golpea (boca, hojas, aguijón) frente al jugador. Sale como SINCRO en el log.
void AMonstruoPrueba::MedirContacto() const
{
	using E=EEstadoEnemigoJE;
	if(Estado!=E::Telegrafiando && Estado!=E::Atacando && Estado!=E::Recuperando) return;
	struct FParte { const TCHAR* Hueso; FVector Punta; };
	// Puntas de Arte/Bestias/*.py (HUESOS), en los ejes de Unreal.
	static const TArray<FParte> Partes[]={{{TEXT("Testa"),{0,122,90}},{TEXT("Mandibula"),{0,118,75}}},{{TEXT("Testa"),{0,88,54}},{TEXT("Mandibula"),{0,88,36}}},
		{{TEXT("Aguijon"),{0,40,28}}},{{TEXT("HojaD"),{54,62,2}},{TEXT("HojaI"),{-54,62,2}},{TEXT("Testa"),{0,78,132}},{TEXT("Pecho"),{0,40,145}}}};
	const int32 Tipo=RangoVeta==ETipoEnemigoJE::MiniJefe ? 3 : EsVoladorVeta() ? 2 : UsaProyectilVeta() ? 1 : 0;
	const APawn* P=PresaVeta();
	if(!P) return;
	const FTransform Local=GetActorTransform();
	const auto& Ref=PielFauna->GetSkeletalMeshAsset()->GetRefSkeleton();
	FString Linea;
	for(const auto& Parte:Partes[Tipo])
	{
		int32 H=Ref.FindBoneIndex(Parte.Hueso);
		if(H==INDEX_NONE) continue;
		FTransform Reposo=FTransform::Identity;
		for(int32 I=H;I!=INDEX_NONE;I=Ref.GetParentIndex(I)) Reposo*=Ref.GetRefBonePose()[I];
		const FVector Punta=PielFauna->GetSocketTransform(Parte.Hueso).TransformPosition(Reposo.InverseTransformPosition(Parte.Punta));
		const FVector L=Local.InverseTransformPositionNoScale(Punta);
		Linea+=FString::Printf(TEXT(" %s=%.0f,%.0f,%.0f/%.0f"),Parte.Hueso,L.X,L.Y,L.Z,FVector::Dist2D(Punta,P->GetActorLocation()));
	}
	UE_LOG(LogTemp,Display,TEXT("SINCRO t=%.3f especie=%d estado=%d ataque=%d T=%.2f reloj=%.3f dist=%.0f tiro=%d%s"),Tiempo,Tipo,int32(Estado),AtaqueElegido(),
		ProgresoTelegrafo(),Reloj,FVector::Dist2D(GetActorLocation(),P->GetActorLocation()),int32(EnVuelo()),*Linea);
}
#endif

void AMonstruoPrueba::VestirFauna()
{
	const FString Tipo=EsVoladorVeta()?TEXT("Polilla"):UsaProyectilVeta()?TEXT("Fundidor"):TEXT("Acechador");
	const bool Nueva=!FParse::Param(FCommandLine::Get(),TEXT("FaunaOriginal"))
		&& VestirBestia(EsCria() ? FString(TEXT("Cria")) : EsReina() ? FString(TEXT("Iria")) : RangoVeta==ETipoEnemigoJE::MiniJefe ? FString(TEXT("Centinela")) : Tipo);
	if(!Nueva)
	{
	auto* Modelo=Distrito::Fauna<USkeletalMesh>(TEXT("SKM_")+Tipo);
	if(!Modelo) return;
	for(const TCHAR* Nombre : {TEXT("Reposo"),TEXT("Marcha"),TEXT("Carga"),TEXT("Ataque"),TEXT("Golpe"),TEXT("Aturdido"),TEXT("Muerte")})
	{
		auto* Clip=Distrito::Fauna<UAnimSequence>(TEXT("AN_")+Tipo+TEXT("_")+Nombre);
		if(!Clip) return;
		ClipsFauna.Add(Clip);
	}
	PielFauna=NewObject<USkeletalMeshComponent>(this);
	PielFauna->SetupAttachment(Raiz);
	PielFauna->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PielFauna->SetGenerateOverlapEvents(false);
	PielFauna->SetCanEverAffectNavigation(false);
	PielFauna->SetSkeletalMeshAsset(Modelo);
	PielFauna->SetRelativeRotation(FRotator(0,-90,0));
	PielFauna->SetAnimInstanceClass(UFaunaAnimInstance::StaticClass());
	PielFauna->RegisterComponent();
	MenteFauna=Cast<UFaunaAnimInstance>(PielFauna->GetAnimInstance());
	if(MenteFauna && !EsVoladorVeta())
	{
		// Puntas de las patas en la pose de referencia de Fauna.blend, ya en los ejes de Unreal.
		auto Pata=[this](const FString& Muslo,const FString& Tibia,FVector Punta)
		{
			UFaunaAnimInstance::FPata P;
			P.Muslo=*Muslo;
			P.Tibia=Tibia.IsEmpty() ? NAME_None : FName(*Tibia);
			P.Punta=Punta;
			MenteFauna->Patas.Add(P);
			PuntasFauna.Add(Punta);
		};
		for(int32 S:{-1,1})
			if(UsaProyectilVeta())
				for(int32 J:{-1,1})
					Pata(FString::Printf(TEXT("Piston%d_%d"),S,J),FString(),FVector(S*(J<0?41:34),J<0?68.9:-68.9,1));
			else
				for(int32 J:{-1,0,1})
					Pata(FString::Printf(TEXT("Muslo%d_%d"),S,J),FString::Printf(TEXT("Tibia%d_%d"),S,J),
						FVector(S*(J==0?98.6:78.5),J<0?-87.6:J==0?-9.:69.6,1));
	}
	}
	else if(RangoVeta!=ETipoEnemigoJE::Normal)
	{
		// El Centinela y la Iria nuevos traen su corona en la malla. La pieza antigua sigue viva porque guarda la salva.
		TArray<USceneComponent*> Piezas=Cabeza->GetAttachChildren();
		Piezas.Append(Cuerpo->GetAttachChildren());
		for(auto* C:Piezas) C->SetVisibility(false);
	}
	// Conservar los anclajes del equipo de élite y las trayectorias originales.
	for(auto* C : {Cuerpo.Get(),Cabeza.Get(),CuernoIzq.Get(),CuernoDer.Get(),OjoIzq.Get(),OjoDer.Get()})
		C->SetVisibility(false);
	for(auto& C:Patas) C->SetVisibility(false);
	if(UsaProyectilVeta())
	{
		if(auto* M=Distrito::Fauna<UStaticMesh>(EsVoladorVeta()?TEXT("SM_Aguja"):TEXT("SM_Escoria")))
		{
			OjoIzq->SetStaticMesh(M);
			OjoIzq->SetMaterial(0,M->GetMaterial(0));
		}
	}
	if(auto* M=Distrito::Fauna<UStaticMesh>(TEXT("SM_Aturdimiento")))
		for(auto& E:Estrellas){E->SetStaticMesh(M);E->SetMaterial(0,M->GetMaterial(0));}
}

FTransform AMonstruoPrueba::ImpulsoFauna(float Dt)
{
	using E=EEstadoEnemigoJE;
	const bool Aire=EsVoladorVeta(), Tira=UsaProyectilVeta();
	FVector L=FVector::ZeroVector, G=FVector::ZeroVector; // lugar; cabeceo, guiñada y alabeo
	float Rapidez=16.f;
	const FAtaqueEnemigoJE* A=AtaqueActual();
	const bool Embiste=A && A->Forma==EFormaAtaqueEnemigoJE::Embestida;
	const float T=ProgresoTelegrafo();
	if(!Aire) switch(Estado)
	{
	case E::Telegrafiando:
	{
		const float S=FMath::SmoothStep(0.f,.6f,T), Tiembla=FMath::SmoothStep(.6f,1.f,T)*FMath::Sin(Tiempo*58.f);
		if(Embiste) { L=FVector(-17,0,-17+.9f*Tiembla)*S; G=FVector(-6,0,1.1f*Tiembla)*S; }
		else if(Tira) { L=FVector(-11,0,-5+.6f*Tiembla)*S; G=FVector(9,0,0)*S; }
		else if(A && A->Forma==EFormaAtaqueEnemigoJE::Area) { L=FVector(-8,0,16+1.2f*Tiembla)*S; G=FVector(17,0,1.4f*Tiembla)*S; }
		else { L=FVector(-14,0,4)*S; G=FVector(10,0,.8f*Tiembla)*S; }
		break;
	}
	case E::Atacando:
	{
		const float V=FMath::Clamp(1.f-Reloj/.35f,0.f,1.f);
		L=FVector(10,0,46*4*V*(1-V)); G=FVector(15-32*V,0,0); Rapidez=38.f;
		break;
	}
	case E::Recuperando:
	{
		if(!A) break;
		const float R=FMath::Max(0.f,A->Recuperacion-Reloj);
		const float C=1.f-FMath::SmoothStep(.1f,FMath::Max(.2f,FMath::Min(.45f,A->Recuperacion*.9f)),R);
		if(Tira) { L=FVector(-20,0,4)*C; G=FVector(11,0,0)*C; }
		else if(Embiste) { L=FVector(5,0,-22)*C; G=FVector(-8,0,0)*C; }
		else if(A->Forma==EFormaAtaqueEnemigoJE::Area) { L=FVector(0,0,-24)*C; G=FVector(-5,0,0)*C; }
		else { L=FVector(27,0,-6)*C; G=FVector(-12,0,0)*C; }
		Rapidez=R<.16f ? 44.f : 14.f;
		break;
	}
	case E::Stagger:
	case E::Aturdido:
		L=FVector(3*FMath::Sin(Tiempo*2.6f),4*FMath::Sin(Tiempo*3.4f),Tira?-7:-15);
		G=FVector(4*FMath::Sin(Tiempo*2.6f),4*FMath::Sin(Tiempo*1.8f),7*FMath::Sin(Tiempo*3.4f));
		break;
	default: break;
	}
	const float K=Dt>0.f ? 1.f-FMath::Exp(-Rapidez*Dt) : 1.f;
	LugarFauna=FMath::Lerp(LugarFauna,L,K);
	GiroFauna=FMath::Lerp(GiroFauna,G,K);
	FVector Lugar=LugarFauna;
	FRotator Giro(GiroFauna.X,GiroFauna.Y,GiroFauna.Z);
	float Centro=62.f;
	if(EstaVivo())
	{
		// Girar alrededor del tórax, incluso al atacar, sin modificar la cápsula.
		Giro+=LadeoGolpe()*(Aire ? 1.2f : Tira ? .54f : .86f);
	}
	if(!EstaVivo())
	{
		const float R=(1.f-RestanteMuerte())*5.f;
		const float Hunde=FMath::Square(FMath::Clamp((R-1.15f)/.75f,0.f,1.f));
		if(!Tira)
		{
			// Vuelca de lado hasta quedar panza arriba, con un rebote corto.
			const float V=FMath::SmoothStep(.05f,.5f,R);
			const float Bote=FMath::Exp(-FMath::Max(0.f,R-.5f)*7)*FMath::Sin(FMath::Max(0.f,R-.5f)*21);
			const float S=GetUniqueID()%2 ? 1.f : -1.f;
			Giro.Roll+=S*(164*V+7*Bote);
			Lugar+=FVector(0,-S*22*V,30*FMath::Sin(PI*V)*(1-V)-6*V+5*FMath::Abs(Bote));
			Centro=58.f;
		}
		Lugar.Z-=120*Hunde;
	}
	const FQuat Q=Giro.Quaternion();
	const FVector P(0,0,Centro);
	return FTransform(Q,P+Lugar-Q.RotateVector(P));
}

void AMonstruoPrueba::ApoyarFauna(float Dt,const FTransform& Quieta)
{
	if(!MenteFauna || PuntasFauna.IsEmpty()) return;
	const FTransform Mundo=GetActorTransform();
	const bool Tira=UsaProyectilVeta();
	TArray<FVector,TInlineAllocator<6>> Casillas;
	TArray<uint8,TInlineAllocator<6>> Grupos;
	const int32 PorLado=PuntasFauna.Num()/2;
	for(int32 I=0;I<PuntasFauna.Num();++I)
	{
		FVector P=Quieta.TransformPosition(PuntasFauna[I]);
		if(EstaAturdido()) { P.X*=1.08f; P.Y*=1.12f; }
		Casillas.Add(Mundo.TransformPositionNoScale(P));
		Grupos.Add(uint8((I%PorLado+I/PorLado)%2));
	}
	const float Z=GetActorLocation().Z;
	Pasos.Mover(Dt,Casillas,Grupos,Tira?24.f:36.f,Tira?14.f:22.f,[this,Z](const FVector& P)
	{
		FHitResult H;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(PieFauna),false,this);
		if(GetWorld()->LineTraceSingleByChannel(H,FVector(P.X,P.Y,Z+42),FVector(P.X,P.Y,Z-34),ECC_Visibility,Q)
			&& !H.bStartPenetrating && H.ImpactNormal.Z>.55f) return float(H.ImpactPoint.Z);
		return Z;
	});
	const FTransform Piel=PielFauna->GetRelativeTransform()*Mundo;
	const bool Salta=Estado==EEstadoEnemigoJE::Atacando;
	for(int32 I=0;I<PuntasFauna.Num();++I)
	{
		auto& P=MenteFauna->Patas[I];
		FVector Meta=Piel.InverseTransformPosition(Pasos.Pies[I].Punta);
		float Peso=1.f;
		if(!EstaVivo())
		{
			// Las patas se cierran sobre el vientre. El Fundidor se desploma con su clip.
			Peso=Tira ? 0.f : 1.f;
			Meta=FVector(PuntasFauna[I].X*.44f,PuntasFauna[I].Y*.52f,16.f+7*FMath::Sin(I*2.1f));
		}
		else if(Salta)
		{
			const bool Delante=PuntasFauna[I].Y>30.f;
			Meta=PuntasFauna[I]+(Delante ? FVector(-PuntasFauna[I].X*.25f,38,44) : FVector(0,-30,16));
		}
		const float K=Dt>0.f ? 1.f-FMath::Exp(-(EstaVivo() ? Salta ? 26.f : 60.f : 9.f)*Dt) : 1.f;
		// En marcha el apoyo manda sin retraso: un pie clavado no puede ir detrás del cuerpo.
		P.Meta=EstaVivo() && !Salta ? Meta : FMath::Lerp(P.Meta,Meta,K);
		P.Peso=FMath::Lerp(P.Peso,Peso,K);
	}
	if(Salta) Pasos.bReplantar=true;
}

void AMonstruoPrueba::MostrarFauna(float Dt)
{
	if(!PielFauna || !MenteFauna) return;
	if(bBestia) { MostrarBestia(Dt); return; }
	using E=EEstadoEnemigoJE;
	Pasos.Medir(GetActorLocation(),Dt);
	const float V=float(Pasos.Ritmo.Size());
	const bool Aire=EsVoladorVeta();
	// La ronda de vigilancia también camina: antes se deslizaba con el clip de reposo.
	const int32 I=!EstaVivo()?6:EstaAturdido()?5:Estado==E::Telegrafiando?2:
		(Estado==E::Atacando || Estado==E::Recuperando)?3:
		FuerzaGolpeado()>.14f?4:(V>38.f || (Aire && Estado==E::Persiguiendo))?1:0;
	{
		const FVector G=EstaVivo() && FCuerpoJE::Encendida() ? DesplazamientoGolpe() : FVector::ZeroVector;
		MenteFauna->Empujon=FVector(-G.Y,G.X,0);
		MenteFauna->PesoCadena=I==4 ? .45f : 1.f;
	}
	if(I!=PoseFauna)
	{
		static const float Entrada[]={.2f,.16f,.09f,.05f,.045f,.12f,.08f};
		PoseFauna=I;
		MenteFauna->Tocar(ClipsFauna[I],I==0 || I==1 || I==5,Entrada[I]);
	}
	if(I==2) MenteFauna->Situar(ProgresoTelegrafo());
	if(I==1) MenteFauna->Velocidad(Aire ? 1.f : FMath::Clamp(V/(UsaProyectilVeta()?150.f:190.f),.6f,2.f));
	const float Escala=Aire?.73f:UsaProyectilVeta()?.89f:1.f;
	const FTransform Quieta(FRotator(0,-90,0),FVector::ZeroVector,FVector(Escala));
	const FTransform Impulso=ImpulsoFauna(Dt);
	FTransform Base=Quieta;
	Base.SetLocation(Aire?Cuerpo->GetRelativeLocation()-FVector(0,0,74):DesplazamientoGolpe());
	PielFauna->SetRelativeTransform(Base*Impulso);
	// El equipo de los guardianes cuelga de estas piezas y debe seguir el mismo impulso.
	if(Corona.IsValid())
	{
		Cuerpo->SetRelativeTransform(Cuerpo->GetRelativeTransform()*Impulso);
		Cabeza->SetRelativeTransform(Cabeza->GetRelativeTransform()*Impulso);
	}
	SinVerFauna=PielFauna->WasRecentlyRendered(.4f) ? 0.f : SinVerFauna+Dt;
	if(SinVerFauna>1.f) { Pasos.bReplantar=true; return; }
	ApoyarFauna(Dt,Quieta);
}

void AMonstruoPrueba::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMonstruoPrueba,RangoVeta);
	DOREPLIFETIME(AMonstruoPrueba,bPasadaAlta);
}
void AMonstruoPrueba::BeginPlay()
{
	Super::BeginPlay();
	if(EsCria())
	{
		VestirFauna();
		for(int32 I=0;I<3;++I) AEfectoTajo::Crear(GetWorld(),GetActorLocation()+FVector(0,0,60),FRotator(0,I*120,28),70,FLinearColor(1.6f,.12f,.42f),.3f,I==1,3.f);
		ActualizarCuerpo(0);
		return;
	}
	if(UsaProyectilVeta()) VestirFauna();
	if(UsaProyectilVeta())
	{
		auto* Modelo=Distrito::Buscar(EsVoladorVeta() ? TEXT("F9SiroPolilla") : TEXT("F9SiroFundidor"));
		if(Modelo){ Cuerpo->SetStaticMesh(Modelo); Cuerpo->SetMaterial(0,Modelo->GetMaterial(0)); }
		Cabeza->SetVisibility(false); CuernoIzq->SetVisibility(false); CuernoDer->SetVisibility(false);
		OjoIzq->SetVisibility(false); OjoDer->SetVisibility(false);
		ProyectilVeta=OjoIzq;
		ProyectilVeta->SetAbsolute(true,true,true);
		ProyectilVeta->SetWorldScale3D(FVector(PielFauna?1.1:.29));
		ActualizarCuerpo(0);
		return;
	}
	auto* Tronco=Distrito::Buscar(TEXT("F9Quitina"));
	auto* Rostro=Distrito::Buscar(TEXT("F9Testa"));
	auto* Colmillo=Distrito::Buscar(TEXT("F9Colmillo"));
	auto* Femur=Distrito::Buscar(TEXT("F9Femur"));
	auto* Garra=Distrito::Buscar(TEXT("F9Garra"));
	if(!Tronco || !Rostro || !Colmillo || !Femur || !Garra) return;
	auto Vestir=[](UStaticMeshComponent* C,UStaticMesh* Forma)
	{
		C->SetStaticMesh(Forma);
		C->SetMaterial(0,Forma->GetMaterial(0));
	};
	Vestir(Cuerpo,Tronco); Vestir(Cabeza,Rostro);
	Vestir(CuernoIzq,Colmillo); Vestir(CuernoDer,Colmillo);
	for(int32 I=0;I<12;++I)
	{
		auto* C=NewObject<UStaticMeshComponent>(this);
		C->SetupAttachment(Raiz);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetGenerateOverlapEvents(false);
		Vestir(C,I%2 ? Garra : Femur);
		C->RegisterComponent();
		Patas.Add(C);
	}
	if(RangoVeta!=ETipoEnemigoJE::Normal)
	{
		const bool Reina=RangoVeta==ETipoEnemigoJE::Jefe;
		auto Crear=[this,Reina](const TCHAR* Nombre,USceneComponent* Padre)
		{
			auto* Pieza=NewObject<UStaticMeshComponent>(this);
			Pieza->SetupAttachment(Padre);
			Pieza->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Minas/Botin/SM_Bio_%s.SM_Bio_%s"),Nombre,Nombre)));
			if(!Reina) Pieza->SetMaterialByName(TEXT("Banda"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Nave/Materiales/MI_Nave_FrascoAmbar.MI_Nave_FrascoAmbar")));
			Pieza->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Pieza->SetCanEverAffectNavigation(false);
			Pieza->RegisterComponent();
			return Pieza;
		};
		Corona=Crear(TEXT("Corona"),Cuerpo);
		Crear(TEXT("Yelmo"),Cabeza);
		for(int32 I=0;I<(Reina ? NumDardos : 3);++I)
		{
			auto* Dardo=Crear(TEXT("Esquirla"),Raiz);
			Dardo->SetAbsolute(true,true,true);
			Dardo->SetVisibility(false);
			Dardos.Add(Dardo);
		}
	}
	PosAnterior=GetActorLocation();
	bQuitina=true;
	VestirFauna();
	ActualizarCuerpo(0.f);
}

FName AMonstruoPrueba::ClaveAjustes() const
{
	if(UsaProyectilVeta()) return EsVoladorVeta() ? FName(TEXT("Polilla")) : FName(TEXT("Fundidor"));
	return RangoVeta==ETipoEnemigoJE::Jefe ? FName(TEXT("Iria")) : RangoVeta==ETipoEnemigoJE::MiniJefe ? FName(TEXT("Centinela")) : FName(TEXT("Acechador"));
}

namespace
{
	constexpr float AnticipacionVeta(bool Aire) { return Aire ? .95f : .91f; }
}

void AMonstruoPrueba::LlenarDatosPorDefecto(UDatosEnemigoJE* Dd) const
{
	Dd->Nombre = FText::FromString(TEXT("Acechador de veta"));
	Dd->Tipo = ETipoEnemigoJE::Normal;
	Dd->VidaMax = VidaMax;
	Dd->Aguante = Aguante;
	Dd->ColorSangre=FLinearColor(.08f,.65f,.16f);
	Dd->DuracionStagger = 1.4f;
	Dd->Velocidad = 345.f;
	Dd->Giro = 14.f;
	Dd->RadioCuerpo = 51.f;
	Dd->AltoCuerpo = 155.f;
	Dd->PausaEntreAtaques = FVector2D(.6f,1.1f);
	Dd->RadioDeteccion = 2200.f;
	Dd->RadioOlvido = 3300.f;
	// PROVISIONAL: percepcion y persecucion. Se ajustan en vivo con F7 > Enemigos.
	Dd->AnguloVision = 300.f;
	Dd->AlturaVision = 420.f;
	Dd->RadioOido = 1700.f;
	Dd->RadioAlerta = 1400.f;
	Dd->Rastreo = 2.5f;
	Dd->Memoria = 8.f;
	Dd->RitmoBusqueda = .95f;
	Dd->Territorio = 6500.f;
	Dd->bReaparece = !Cast<APlanetaMinas>(GetOwner());
	Dd->TiempoMuerte = 5.f;
	if(UsaProyectilVeta())
	{
		const bool Aire=EsVoladorVeta();
		Dd->BancoAudio=Aire ? TEXT("Polilla") : TEXT("Fundidor");
		Dd->Nombre=FText::FromString(Aire ? TEXT("Polilla de geoda") : TEXT("Fundidor de veta"));
		Dd->VidaMax=Aire ? 80 : 150;
		Dd->ColorSangre=Aire ? FLinearColor(.3f,.72f,1.f) : FLinearColor(.95f,.12f,.012f);
		Dd->Velocidad=Aire ? 362.f : 265.f;
		Dd->RadioCuerpo=Aire ? 37.f : 53.f;
		Dd->AltoCuerpo=Aire ? 92.f : 117.f;
		Dd->AlturaBarra=153.f;
		Dd->RadioDeteccion=Aire ? 2700.f : 1950.f;
		Dd->RadioOlvido=Aire ? 3700.f : 2800.f;
		Dd->AnguloVision=Aire ? 360.f : 270.f;
		Dd->AlturaVision=Aire ? 650.f : 420.f;
		Dd->RadioOido=Aire ? 1200.f : 1400.f;
		Dd->RadioAlerta=Aire ? 2000.f : 1100.f;
		Dd->Rastreo=Aire ? 2.f : 1.6f;
		Dd->Memoria=Aire ? 7.f : 6.f;
		Dd->Territorio=Aire ? 6000.f : 4200.f;
		Dd->DistanciaTirador=Aire ? .58f : .62f;
		// La aguja sigue mejor una carrera constante. La escoria deja más margen al cruzar.
		Dd->Punteria=AnticipacionVeta(Aire);
		FAtaqueEnemigoJE Tiro;
		Tiro.Nombre=Aire ? TEXT("Aguja de cuarzo") : TEXT("Escoria");
		Tiro.Forma=EFormaAtaqueEnemigoJE::Frontal;
		Tiro.AlcanceGolpe=Tiro.DistanciaParaUsar=Aire ? 1320.f : 1090.f;
		Tiro.VelocidadProyectil=Aire ? 950.f : 850.f;
		Tiro.Dano=Aire ? 9.f : 14.f;
		Tiro.Telegrafo=Aire ? .7f : .85f;
		Tiro.Enfriamiento=Aire ? 3.f : 3.2f;
		Tiro.Recuperacion=.48f;
		Tiro.ColorAviso=Aire ? FLinearColor(.02f,.8f,1.f) : FLinearColor(1.f,.25f,.025f);
		Dd->Ataques.Add(Tiro);
		return;
	}
	FAtaqueEnemigoJE Golpe;
	Golpe.Nombre = TEXT("Mordida");
	Golpe.Forma = EFormaAtaqueEnemigoJE::Frontal;
	Golpe.DistanciaParaUsar = 183.f;
	Golpe.AlcanceGolpe = 225.f;
	Golpe.AnchoArco = 0.72f;
	Golpe.Telegrafo = TiempoPreparar*.72f;
	Golpe.Dano = Dano*1.2f;
	Golpe.ColorAviso=FLinearColor(.08f,1.f,.42f);
	Golpe.Recuperacion = .49f;
	Dd->Ataques.Add(Golpe);
	FAtaqueEnemigoJE Salto;
	Salto.Nombre=TEXT("Arremetida");
	Salto.SonidoAtaque=TEXT("Arremetida");
	Salto.DistanciaMinima=220.f;
	Salto.Forma=EFormaAtaqueEnemigoJE::Embestida;
	Salto.DistanciaParaUsar=538.f;
	Salto.DistanciaEmbestida=465.f;
	Salto.Telegrafo=.75f;
	Salto.Dano=Dano*1.36f;
	Salto.Recuperacion=.81f;
	Salto.Enfriamiento=5.f;
	Salto.ColorAviso=Golpe.ColorAviso;
	Dd->Ataques.Add(Salto);
	if(RangoVeta==ETipoEnemigoJE::Normal) return;
	const bool Reina=RangoVeta==ETipoEnemigoJE::Jefe;
	Dd->Tipo=RangoVeta;
	Dd->Nombre=FText::FromString(Reina ? TEXT("Iria · Matriarca de la veta") : TEXT("Centinela del taladro"));
	Dd->VidaMax=Reina ? 2600 : 1200;
	Dd->ResistenciaAturdir=Reina ? .65f : .38f;
	Dd->Aguante=Reina ? 380 : 240;
	Dd->RadioDeteccion=Reina ? 2600 : 1800;
	Dd->RadioOlvido=Reina ? 4700 : 3000;
	Dd->AnguloVision=360.f;
	Dd->Territorio=Reina ? 0.f : 3600.f;
	Dd->RadioOido=0.f;
	Dd->Velocidad=Reina ? 395 : 340;
	Dd->Giro=14;
	// El coloso mide más de dos metros: la zona que recibe golpes llega hasta los hombros.
	if(Reina)
	{
		Dd->AltoCuerpo=168.f;
		Dd->ColorSangre=FLinearColor(.62f,.02f,.17f);
		// PROVISIONAL: vuelo desde la segunda fase y crías.
		Dd->AlturaVuelo=125.f;
		Dd->VelocidadVuelo=680.f;
		Dd->CriasPorLlamada=2.f;
		Dd->MaxCrias=4.f;
	}
	if(!Reina) { Dd->RadioCuerpo=58.f; Dd->AltoCuerpo=196.f; Dd->AlturaBarra=236.f; }
	Dd->PausaEntreAtaques=FVector2D(.5f,.9f);
	Dd->Ataques[0].Nombre=TEXT("Tijera de obsidiana");
	Dd->Ataques[0].Telegrafo=.65f;
	Dd->Ataques[0].Recuperacion=.43f;
	Dd->Ataques[1].Nombre=TEXT("Carga perforante");
	Dd->Ataques[1].Dano=Reina ? 21 : 17;
	Dd->Ataques[1].Recuperacion=.65f;
	Dd->Ataques[1].Enfriamiento=3.25f;
	Dd->Ataques[1].Telegrafo=.88f;
	Dd->Ataques[1].ColorAviso=FLinearColor(1,.25f,.03f);
	Dd->Ataques[0].AlcanceGolpe=Reina ? 290 : 238;
	Dd->Ataques[0].DistanciaParaUsar=Reina ? 233 : 196;
	Dd->Ataques[0].Dano=Reina ? 18 : 15;
	Dd->Ataques[1].DistanciaEmbestida=Reina ? 575 : 425;
	Dd->Ataques[1].DistanciaParaUsar=Reina ? 660 : 505;
	FFaseEnemigoJE Ira;
	Ira.Aviso=FText::FromString(Reina ? TEXT("Iria alza el vuelo") : TEXT("Sobrecarga"));
	Ira.UmbralVida=.66f;
	Ira.MultTelegrafo=.92f;
	Ira.MultVelocidad=1.1f;
	Ira.MultDano=1.08f;
	Dd->Fases.Add(Ira);
	Ira.UmbralVida=.30f;
	Ira.Aviso=FText::FromString(TEXT("Ruptura del núcleo"));
	Ira.MultVelocidad=1.21f;
	Ira.MultTelegrafo=.83f;
	Ira.MultDano=1.16f;
	Dd->Fases.Add(Ira);
	FAtaqueEnemigoJE Tiro;
	Tiro.Nombre=TEXT("Salva de cristal");
	Tiro.bEsquirla=true;
	Tiro.DistanciaMinima=480;
	Tiro.DistanciaParaUsar=Reina ? 1520:1360;
	Tiro.AlcanceGolpe=Tiro.DistanciaParaUsar+100;
	Tiro.VelocidadProyectil=850.f;
	Tiro.Telegrafo=.92f;
	Tiro.Dano=Reina ? 15:12;
	Tiro.Recuperacion=.52f;
	Tiro.Enfriamiento=3.6f;
	Tiro.ColorAviso=FLinearColor(.82f,.16f,1);
	Dd->Ataques.Add(Tiro);
	FAtaqueEnemigoJE Onda;
	Onda.Nombre=TEXT("Pulso de fractura");
	Onda.Forma=EFormaAtaqueEnemigoJE::Area;
	Onda.FaseMinima=Reina ? 0 : 1;
	Onda.DistanciaParaUsar=330;
	Onda.AlcanceGolpe=Reina ? 425 : 365;
	Onda.Telegrafo=1.23f;
	Onda.Dano=Reina ? 24 : 19;
	Onda.Peso=2;
	Onda.Enfriamiento=5;
	Onda.bBloqueable=false;
	Onda.ColorAviso=FLinearColor(.75f,.045f,1);
	Dd->Ataques.Add(Onda);
	if(!Reina)
	{
		Dd->BancoAudio=TEXT("Centinela");
		const TCHAR* Voces[]={TEXT("Tijera"),TEXT("Carga"),TEXT("Salva"),TEXT("Pulso")};
		for(int32 I=0;I<4;++I) Dd->Ataques[I].SonidoAtaque=Voces[I];
		return;
	}
	// Siempre el último: los ajustes guardados van por el orden de los ataques.
	FAtaqueEnemigoJE Llama;
	Llama.Nombre=TEXT("Llamada de la colmena");
	Llama.bLlama=true;
	Llama.Forma=EFormaAtaqueEnemigoJE::Area;
	Llama.DistanciaParaUsar=2200;
	Llama.AlcanceGolpe=100;
	Llama.Telegrafo=1.4f;
	Llama.Recuperacion=.9f;
	Llama.Enfriamiento=17.f;
	Llama.Peso=1.6f;
	Llama.Dano=0;
	Llama.bBloqueable=false;
	Llama.ColorAviso=FLinearColor(1.f,.08f,.32f);
	Dd->Ataques.Add(Llama);
}

void ACriaIria::LlenarDatosPorDefecto(UDatosEnemigoJE* Dd) const
{
	Super::LlenarDatosPorDefecto(Dd);
	Dd->Nombre=FText::FromString(TEXT("Cría de Iria"));
	Dd->BancoAudio=TEXT("Polilla");
	Dd->ColorSangre=FLinearColor(.62f,.02f,.17f);
	Dd->VidaMax=55;
	Dd->Aguante=30;
	Dd->DuracionStagger=1.f;
	Dd->Velocidad=430;
	Dd->RadioCuerpo=36;
	Dd->AltoCuerpo=122;
	Dd->AlturaBarra=150;
	Dd->AnguloVision=360;
	Dd->AlturaVision=700;
	Dd->RadioDeteccion=3200;
	Dd->RadioOlvido=4700;
	Dd->RadioAlerta=0;
	Dd->Territorio=0;
	Dd->PausaEntreAtaques=FVector2D(.7f,1.5f);
	Dd->Ataques.SetNum(1);
	auto& A=Dd->Ataques[0];
	A.Nombre=TEXT("Picado");
	A.Forma=EFormaAtaqueEnemigoJE::Embestida;
	A.DistanciaMinima=0;
	A.DistanciaParaUsar=390;
	A.DistanciaEmbestida=470;
	A.Telegrafo=.8f;
	A.Dano=7;
	A.Recuperacion=.8f;
	A.Enfriamiento=3.2f;
	A.ColorAviso=FLinearColor(1.f,.08f,.32f);
}

bool AMonstruoPrueba::PuedeUsar(const FAtaqueEnemigoJE& A) const
{
	// El pulso se clava en el suelo: no sirve sobre un hueco.
	if(bEnAlto && A.Forma==EFormaAtaqueEnemigoJE::Area && !A.bLlama) return false;
	return !A.bLlama || CriasVivas()<FMath::RoundToInt(D()->MaxCrias);
}

int32 AMonstruoPrueba::CriasVivas() const
{
	int32 N=0;
	for(const auto& C:Crias) N+=C.IsValid() && C->EstaVivo();
	return N;
}

float AMonstruoPrueba::Elevacion() const
{
	// Su torso queda muy por encima de la altura común de las barras y las heridas.
	return EsReina() && bBestia ? Altura+70.f : 0.f;
}

void AMonstruoPrueba::EndPlay(const EEndPlayReason::Type Motivo)
{
	if(HasAuthority()) for(auto& C:Crias) if(C.IsValid()) C->Destroy();
	Super::EndPlay(Motivo);
}

void AMonstruoPrueba::LlamarCrias()
{
	if(!HasAuthority()) return;
	Crias.RemoveAll([](const auto& C){return !C.IsValid() || !C->EstaVivo();});
	const int32 Quiere=D()->CriasPorLlamada<1.f ? 0 : FMath::Min(FMath::RoundToInt(D()->CriasPorLlamada)+FaseJefe,FMath::RoundToInt(D()->MaxCrias)-Crias.Num());
	const FVector Centro=GetActorLocation()+FVector(0,0,205);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(NidoIria),false,this);
	const float Desde=FMath::FRandRange(0.f,360.f);
	int32 Hechas=0;
	for(int32 I=0;I<14 && Hechas<Quiere;++I)
	{
		const FVector P=Centro+FRotator(0,Desde+I*137.5f,0).Vector()*(I<8 ? 320.f : 215.f);
		FHitResult H, Piso;
		if(GetWorld()->SweepSingleByChannel(H,Centro,P,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(48),Q)
			|| !GetWorld()->LineTraceSingleByChannel(Piso,P,P-FVector(0,0,700),ECC_Visibility,Q) || Piso.ImpactNormal.Z<.6f
			|| FMath::Abs(Piso.ImpactPoint.Z-(VueloLibre() ? SueloAire : float(GetActorLocation().Z)))>180.) continue;
		const FTransform T(FRotator(0,GetActorRotation().Yaw,0),Piso.ImpactPoint+FVector(0,0,30));
		auto* C=GetWorld()->SpawnActorDeferred<ACriaIria>(ACriaIria::StaticClass(),T,GetOwner(),nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if(!C) continue;
		C->bUnaVida=true;
		C->bNavegaSiempre=bNavegaSiempre;
		C->FinishSpawning(T);
		if(!IsValid(C)) continue;
		C->EscalarNivel(NivelActual());
		Crias.Add(C);
		++Hechas;
	}
	UE_LOG(LogTemp,Display,TEXT("IRIA_CRIAS nuevas=%d de %d vivas=%d fase=%d"),Hechas,Quiere,CriasVivas(),FaseJefe+1);
}

bool AMonstruoPrueba::VueloLibre() const
{
	return HasAuthority() && EsReina() && bBestia && FaseJefe>0 && D() && ((D()->AlturaVuelo>0.f && D()->VelocidadVuelo>0.f) || bEnAlto) && !Despegando();
}

bool AMonstruoPrueba::SueloBajo(const FVector& P,float& Z) const
{
	FHitResult H;
	if(!GetWorld()->LineTraceSingleByChannel(H,P+FVector(0,0,Altura+90.f),P-FVector(0,0,900),ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(SueloIria),false,this)) || H.bStartPenetrating) return false;
	Z=H.ImpactPoint.Z;
	return true;
}

void AMonstruoPrueba::DesplazarVuelo(const FVector& Delta)
{
	const float R=CapsulaCuerpo->GetScaledCapsuleRadius(), Mitad=CapsulaCuerpo->GetScaledCapsuleHalfHeight();
	const FCollisionShape Volumen=FCollisionShape::MakeCapsule(R,FMath::Max(R,Mitad-6.f));
	const FVector Eje(0,0,Altura+Mitad+6.f), Origen=GetActorLocation();
	FCollisionQueryParams Q(SCENE_QUERY_STAT(VueloIria),false,this);
	FVector P=Origen, Restante=Delta;
	for(int32 I=0;I<3;++I)
	{
		FHitResult H;
		if(!GetWorld()->SweepSingleByChannel(H,P+Eje,P+Eje+Restante,FQuat::Identity,ECC_Visibility,Volumen,Q)) { P+=Restante; break; }
		if(H.bStartPenetrating)
		{
			// Subir junto a una cornisa puede rozarla: salir poco a poco.
			P+=H.Normal.GetSafeNormal2D()*FMath::Min(H.PenetrationDepth+.5f,8.f);
			continue;
		}
		P+=Restante*H.Time+H.Normal*.5f;
		Restante=FVector::VectorPlaneProject(Restante*(1.f-H.Time),H.Normal);
		if(Delta.Z==0.) Restante.Z=0;
	}
	if(Delta.Z==0.) P.Z=Origen.Z;
	float Z=0.f;
	// Nunca al otro lado de una chapa ni sobre un vacío del que no podría volver.
	if(!SueloBajo(P,Z) || GetWorld()->LineTraceTestByChannel(Origen+Eje,P+Eje,ECC_Visibility,Q)) return;
	SueloAire=Z;
	SetActorLocation(P);
}

void AMonstruoPrueba::MoverEnVuelo(float Dt,APawn* Presa)
{
	using E=EEstadoEnemigoJE;
	if(Dt<=0.f) return;
	const int32 A=AtaqueElegido();
	const float T=ProgresoTelegrafo();
	const bool Avisa=Estado==E::Telegrafiando, Sale=Estado==E::Recuperando;
	// Aturdida, muerta, sin presa o clavada por el pulso: baja al suelo.
	const bool Abajo=!EstaVivo() || EstaAturdido() || Estado==E::Stagger || !Presa || D()->AlturaVuelo<=0.f || (A==3 && (Sale || (Avisa && T>=.86f)));
	if(EstaAturdido()) bDerribada=true;
	else if(bDerribada) { bDerribada=false; HastaFirme=Tiempo+3.2f; CambioPasada=0.f; }
	if(Avisa || Sale) CambioPasada=0.f; // al terminar el ataque empieza una pasada nueva
	const FVector Aqui=GetActorLocation();
	FVector Meta=FVector::ZeroVector;
	float Respuesta=Abajo ? 12.f : 2.8f, GiroVel=9.f;
	if(!Abajo)
	{
		FVector Hacia=Presa->GetActorLocation()-Aqui; Hacia.Z=0;
		const float Dist=float(Hacia.Size());
		const FVector Frente=Dist>1.f ? Hacia/Dist : GetActorForwardVector(), Lado=FVector(-Frente.Y,Frente.X,0)*LadoPasada;
		const float Crucero=D()->VelocidadVuelo*MultFase(0);
		const FVector VelPresa=Presa->GetVelocity().GetClampedToMaxSize2D(800.)*FVector(1,1,0);
		if(Estado==E::Persiguiendo)
		{
			if(Tiempo>=CambioPasada)
			{
				// Cada pasada cambia de lado y de distancia; la distancia decide qué ataque sale.
				CambioPasada=Tiempo+FMath::FRandRange(1.5f,2.9f);
				if(FMath::FRand()<.6f) LadoPasada*=-1.f;
				const float S=FMath::FRand();
				// Después de una pasada cercana siempre se abre.
				RadioPasada=RadioPasada<300.f ? (S<.7f ? 430.f : 760.f) : S<.75f ? 185.f : S<.9f ? 430.f : 760.f;
				bPasadaAlta=RadioPasada>400.f;
			}
			if(Tiempo<HastaRodeo) Meta=RumboVeta(Presa->GetActorLocation(),Frente)*Crucero*.8f;
			else if(Dist>950.f) Meta=(Hacia+VelPresa*.45f).GetSafeNormal2D()*Crucero*1.3f;
			else
			{
				const float Error=FMath::Clamp((Dist-RadioPasada)/240.f,-1.f,1.f);
				const float Vuelta=FMath::Sqrt(1.f-.8f*Error*Error)*(RadioPasada<300.f ? .42f : .85f);
				Meta=(Frente*Error+Lado*Vuelta)*Crucero+VelPresa*.5f;
				Meta=Meta.GetClampedToMaxSize(Crucero*1.3f);
			}
		}
		else if(Avisa)
		{
			Respuesta=5.f;
			if(A==0) Meta=T<.7f ? Frente*FMath::Clamp((Dist-165.f)*3.f,-220.f,Crucero*.7f) : FVector::ZeroVector;
			else if(A==1) { Meta=T<.55f ? Frente*-300.f+Lado*140.f : FVector::ZeroVector; GiroVel=T<.58f ? 9.f : 0.f; }
			else if(A==2) Meta=Lado*Crucero*.6f;
			else if(A==3) Meta=T<.35f ? Frente*FMath::Clamp((Dist-150.f)*2.f,0.f,300.f) : FVector::ZeroVector;
			else Meta=Lado*Crucero*.4f;
		}
		else if(Estado==E::Atacando) GiroVel=0.f;
		else if(Sale)
		{
			// Tras la pasada sigue de largo y luego da la vuelta.
			if(A==1) { Meta=GetActorForwardVector()*Crucero*.75f; GiroVel=0.f; Respuesta=2.2f; }
			else Meta=Lado*Crucero*(A==0 ? .3f : .6f)-Frente*Crucero*(A==0 ? .1f : .3f);
		}
		if(GiroVel>0.f && Dist>1.f) SetActorRotation(FMath::RInterpTo(GetActorRotation(),Frente.Rotation(),1.f,1.f-FMath::Exp(-GiroVel*Dt)));
	}
	if(Estado==E::Atacando) VelAire=GetActorForwardVector()*D()->VelocidadVuelo*1.5f; // la embestida la mueve la base
	else
	{
		VelAire=FMath::Lerp(VelAire,Meta,1.f-FMath::Exp(-Respuesta*Dt));
		const FVector Paso=VelAire*Dt;
		if(!Paso.IsNearlyZero(.01))
		{
			DesplazarVuelo(Paso);
			const float Hecho=float(FVector::Dist2D(Aqui,GetActorLocation()));
			if(Hecho<Paso.Size2D()*.4 && VelAire.SizeSquared2D()>1.e4)
			{
				Trabada+=Dt;
				VelAire*=FMath::Exp(-6.f*Dt);
				if(Trabada>.25f && Tiempo>=HastaRodeo)
				{
					LadoPasada*=-1.f;
					CambioPasada=Tiempo+1.2f;
					// Si el paso directo no cabe, seguir el camino del suelo un momento.
					if(Presa && FVector::Dist2D(Aqui,Presa->GetActorLocation())>420.) HastaRodeo=Tiempo+1.6f;
					Trabada=0.f;
				}
			}
			else Trabada=FMath::Max(0.f,Trabada-Dt);
		}
	}
	// Nivel de vuelo: el suelo que pisa la presa, o el que tiene debajo si está más alto.
	const FVector Ya=GetActorLocation();
	if(!SueloBajo(Ya,SueloAire)) SueloAire=Ya.Z;
	float Nivel=SueloAire;
	if(!Abajo && Tiempo>=HastaRodeo)
	{
		float ZPresa=0.f;
		FHitResult H;
		const FVector C=Presa->GetActorLocation();
		if(GetWorld()->LineTraceSingleByChannel(H,C,C-FVector(0,0,450),ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(SueloPresa),false,Presa))) ZPresa=H.ImpactPoint.Z;
		else ZPresa=C.Z-90.f;
		Nivel=FMath::Clamp(ZPresa,SueloAire,SueloAire+900.f);
	}
	const float Falta=Nivel-Ya.Z;
	if(FMath::Abs(Falta)>.5f)
	{
		const float Sube=FMath::Clamp(Falta,-(Abajo ? 1900.f : 650.f)*Dt,(Ya.Z<SueloAire ? 900.f : 480.f)*Dt);
		const float Mitad=CapsulaCuerpo->GetScaledCapsuleHalfHeight();
		const FVector Alto=Ya+FVector(0,0,Altura+2.f*Mitad);
		if(Sube<0.f || !GetWorld()->LineTraceTestByChannel(Alto-FVector(0,0,Mitad),Alto+FVector(0,0,Sube+20.f),ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(SubeIria),false,this)))
			SetActorLocation(Ya+FVector(0,0,Sube));
	}
	bEnAlto=GetActorLocation().Z-SueloAire>45.f;
}

void AMonstruoPrueba::Volar(float Dt)
{
	using E=EEstadoEnemigoJE;
	if(!EsReina() || !bBestia || !D()) return;
	if(!HasAuthority() && FaseVista<FaseJefe) EfectoFase();
	FaseVista=FaseJefe;
	float Meta=0.f, Rapidez=9.f;
	if(EstaVivo() && FaseJefe>0 && D()->AlturaVuelo>0.f && !EstaAturdido())
	{
		if(Tiempo>=ProximoTecho)
		{
			// No meter la corona en la roca.
			ProximoTecho=Tiempo+.25f;
			const float Talla=380.f;
			FHitResult H;
			const FVector P=GetActorLocation();
			Techo=GetWorld()->LineTraceSingleByChannel(H,P+FVector(0,0,120),P+FVector(0,0,Talla+400),ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(TechoIria),false,this))
				? FMath::Max(0.f,float(H.ImpactPoint.Z-P.Z)-Talla) : 400.f;
		}
		const float H=D()->AlturaVuelo, T=ProgresoTelegrafo();
		const int32 A=AtaqueElegido();
		Meta=Estado==E::Quieto ? H*.45f : bPasadaAlta ? H*1.55f : H; Rapidez=3.2f;
		if(Despegando()) { Meta=Reloj<.55f ? H : 0.f; Rapidez=6.f; }
		else if(Estado==E::Telegrafiando)
		{
			if(A<=1) Meta=H*FMath::Lerp(1.f,.42f,FMath::SmoothStep(.35f,1.f,T)), Rapidez=8.f;
			else if(A==2) Meta=H*1.2f;
			else if(A==3) Meta=T<.86f ? H*1.5f : 0.f, Rapidez=T<.86f ? 4.f : 18.f;
			else Meta=H*1.15f;
		}
		else if(Estado==E::Atacando) Meta=H*.42f, Rapidez=12.f;
		else if(Estado==E::Recuperando) Meta=A==3 ? 0.f : A<=1 ? H*.42f : H, Rapidez=A==3 ? 18.f : 4.f;
		if(Meta>0.f) Meta=FMath::Min(Meta+8.f*FMath::Sin(Tiempo*2.1f),Techo);
	}
	Altura=FMath::FInterpTo(Altura,Meta,Dt,Rapidez);
	if(Meta<=0.f && Altura<.5f) Altura=0.f;
	// En vuelo pasa por encima sin arrastrar al jugador. Los golpes no usan esta colisión.
	const ECollisionResponse Choca=Altura>30.f ? ECR_Ignore : ECR_Block;
	if(CapsulaCuerpo->GetCollisionResponseToChannel(ECC_Pawn)!=Choca) CapsulaCuerpo->SetCollisionResponseToChannel(ECC_Pawn,Choca);
	CapsulaCuerpo->SetRelativeLocation(FVector(0,0,CapsulaCuerpo->GetUnscaledCapsuleHalfHeight()+Altura/FMath::Max(.1f,float(GetActorScale3D().Z))));
}

void AMonstruoPrueba::ActualizarCuerpo(float Dt)
{
	if(EsCria())
	{
		MostrarAturdimiento(150.f);
		MostrarFauna(Dt);
		return;
	}
	Volar(Dt);
	const float TrasMuerte=EstaVivo() ? 0.f : (1.f-RestanteMuerte())*5.f;
	const float Colapso=FMath::SmoothStep(0.f,.38f,TrasMuerte);
	if(Estado!=EEstadoEnemigoJE::Muerto) bCaidaSonora=false;
	else if(RangoVeta==ETipoEnemigoJE::Normal)
	{
		const bool Aire=EsVoladorVeta(), Tira=UsaProyectilVeta();
		const float R=TrasMuerte;
		// Contacto secundario, separado del golpe letal. También en clientes.
		const float Contacto=Aire ? FMath::Max(.15f,FMath::Sqrt(FMath::Max(0.f,CaidaPolilla)/490.f)) : Tira ? .34f : .50f;
		if((!Aire || (CaidaPolilla>=0.f && CaidaPolilla<650.f)) && !bCaidaSonora && R>=Contacto && R<Contacto+.35f && GetNetMode()!=NM_DedicatedServer)
		{
			bCaidaSonora=true;
			if(FParse::Param(FCommandLine::Get(),TEXT("PruebaRafaga")))
				UE_LOG(LogTemp,Display,TEXT("RAFAGA_QA suelo=%.3f previsto=%.3f"),R,Contacto);
			const FVector Pie=GetActorLocation()+FVector(0,0,14-(Aire ? CaidaPolilla : 0.f));
			AudioJE::Mundo(this,Aire ? TEXT("Polilla_Impacto") : Tira ? TEXT("Fundidor_Impacto") : TEXT("Acechador_Caida"),Pie,Aire?.27f:.42f);
			const FLinearColor Tono=Aire ? FLinearColor(.55f,2.8f,4.f) : Tira ? FLinearColor(4.f,1.15f,.16f) : FLinearColor(1.6f,.42f,2.5f);
			AChispasJE::Crear(GetWorld(),Pie,FVector::UpVector,Tono,Tira?14:8,.78f);
		}
	}
	// La fauna modelada ya no encoge al morir: cae y se hunde (ImpulsoFauna).
	const float Tamano=PielFauna ? 1.f : 1.f-FMath::SmoothStep(.75f,1.38f,TrasMuerte);
	if(Corona.IsValid())
	{

		Corona->SetRelativeScale3D(FVector(1,1+.12*FaseJefe, (RangoVeta==ETipoEnemigoJE::Jefe?.92:.68)+.16*FaseJefe));
		for(int32 I=0;I<Dardos.Num();++I)
		{
			if(!Dardos[I].IsValid()) continue;
			auto* Dardo=Dardos[I].Get();
			if(Vuelo[I]>0)
			{
				const FVector A=Dardo->GetComponentLocation(), B=A+Trayectoria[I]*FMath::Min(Dt,Vuelo[I]);
				FHitResult H;
				if(GetWorld()->SweepSingleByChannel(H,A,B,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(13),FCollisionQueryParams(NAME_None,false,this)))
				{
					Vuelo[I]=0;
					Reventar(H.Location);
					if(auto* P=Cast<APawn>(H.GetActor()); P && !SalvaAcerto && HasAuthority())
					{
						SalvaAcerto=true;
						ImpactarCristal(P,Salva);
					}
				}
				else {Vuelo[I]-=Dt; Dardo->SetWorldLocation(B);}
			}
			Dardo->SetVisibility(Vuelo[I]>0);
		}
	}
	MostrarAturdimiento(UsaProyectilVeta() ? 134.f:bBestia && EsReina() ? 205.f:bBestia && RangoVeta==ETipoEnemigoJE::MiniJefe ? 236.f:190.f);
	if(UsaProyectilVeta())
	{
		const float T=ProgresoTelegrafo();
		const bool Aire=EsVoladorVeta();
		const float Reaccion=FuerzaGolpeado();
		const float Recoil=Estado==EEstadoEnemigoJE::Recuperando && AtaqueActual() ?
			1.f-FMath::SmoothStep(.0f,.26f,AtaqueActual()->Recuperacion-Reloj):0.f;
		// La muerte llega por replicación sin llamar a AlMorir en el cliente.
		// Resolver el piso una vez por caída en ambos extremos.
		if(Estado!=EEstadoEnemigoJE::Muerto) CaidaPolilla=-1.f;
		else if(Aire && CaidaPolilla<0.f)
		{
			const FVector Desde=GetActorLocation();
			FHitResult Piso;
			CaidaPolilla=GetWorld()->LineTraceSingleByChannel(Piso,Desde,Desde-FVector(0,0,650),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))
				? FMath::Max(0.f,float(Desde.Z-Piso.ImpactPoint.Z)) : 650.f;
		}
		const float Descenso=FMath::Max(0.f,CaidaPolilla);
		const float ImpactoSuelo=FMath::Sqrt(Descenso/490.f);
		const float Rebote=Aire && TrasMuerte>ImpactoSuelo ?
			9.f*FMath::Sin(PI*FMath::Clamp((TrasMuerte-ImpactoSuelo)/.19f,0.f,1.f)):0.f;
		const float Caida=Aire ? FMath::Min(Descenso,490.f*TrasMuerte*TrasMuerte)-Rebote : 0.f;
		const float Z=Aire ? 51+7*FMath::Sin(Tiempo*5)*(1-Colapso)-Caida :
			55+1.2*FMath::Sin(Tiempo*6)-18*Colapso;
		const float Hundido=EstaAturdido() ? (Aire ? 24.f : 12.f) : 0.f;
		const FVector Sacudida=DesplazamientoGolpe()*(Aire ? 1.4f : .8f);
		const FRotator Actitud=FRotator((EstaAturdido() ? -25 : T*7)-Recoil*12-12*Colapso,0,
			Aire ? 10*FMath::Sin(Tiempo*4)+148*Colapso : 26*Colapso);
		Cuerpo->SetRelativeScale3D(FVector(Tamano,Tamano,Tamano*(1+.1f*T-.11f*Reaccion)));
		Cuerpo->SetRelativeLocationAndRotation(Sacudida+FVector(-T*8-Recoil*17,0,Z-Hundido-(Aire?14:7)*Reaccion),
			Actitud+LadeoGolpe());
		MostrarFauna(Dt);
		MostrarAturdimiento(134.f);
		if(!ProyectilVeta) return;
		if(VidaProyectil>0)
		{
			const FVector Desde=ProyectilVeta->GetComponentLocation();
			const FVector Hasta=Desde+VelVeta*FMath::Min(Dt,VidaProyectil);
			FHitResult H;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(DisparoVeta),false,this);
			if(GetWorld()->SweepSingleByChannel(H,Desde,Hasta,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(13),Q))
			{
				VidaProyectil=0;
				Reventar(H.Location);
				if(auto* P=Cast<APawn>(H.GetActor()); P && HasAuthority()) ImpactarVeta(P);
			}
			else { VidaProyectil-=Dt; ProyectilVeta->SetWorldLocation(Hasta); }
		}
		ProyectilVeta->SetVisibility(VidaProyectil>0);
		return;
	}
	// Pose continua en el mismo reloj que resuelve el impacto.
	const float T = ProgresoTelegrafo();
	const float Carga = FMath::SmoothStep(0.f,.82f,T);
	const float Ataque = FMath::SmoothStep(.82f,1.f,T);
	const float Salida = Estado==EEstadoEnemigoJE::Recuperando && AtaqueActual()
		? 1.f-FMath::SmoothStep(.025f,.36f,AtaqueActual()->Recuperacion-Reloj) : 0.f;
	const float Golpe = Ataque+Salida;
	const float Recoge = Carga*(1.f-Ataque);
	const bool bTambalea = Estado == EEstadoEnemigoJE::Stagger;
	const float Vivo = Tamano;
	const float Susto = FuerzaGolpeado();
	const float Paso = Estado==EEstadoEnemigoJE::Persiguiendo ? FMath::Sin(Tiempo*10.f) : 0.f;
	const float Aire = FMath::Sin(Tiempo*3.f);
	const float Vertical = 1.f+.034f*Aire+.052f*Paso-.14f*Recoge+.09f*Golpe-.11f*Susto;
	const float Ancho = 1.f+.2f*Recoge+.06f*Susto-.025f*Paso;
	const FVector Centro = DesplazamientoGolpe()+FVector(8*Golpe,0,(65*Vertical+6)*Vivo);
	const FRotator Giro = LadeoGolpe()+FRotator(9*Recoge-13*Golpe-(bTambalea ? 14.f : 0.f),0,
		(bTambalea ? 10.f*FMath::Sin(Tiempo*12.f) : Paso*4.f)+18*Colapso);
	if(bQuitina)
	{
		const float Viaje=FVector::Dist2D(PosAnterior,GetActorLocation());
		PosAnterior=GetActorLocation();
		Marcha=FMath::FInterpTo(Marcha,Dt>0.f ? FMath::Clamp(Viaje/(Dt*190.f),0.f,1.f) : 0.f,Dt,16.f);
		FasePaso=FMath::Fmod(FasePaso+FMath::Min(Viaje,36.f)*2.f*PI/142.f,2.f*PI);
		const bool bCarga=Estado==EEstadoEnemigoJE::Atacando;
		const float Estira=bCarga ? 1.f : Golpe;
		const FVector Pecho=DesplazamientoGolpe()+FVector(12*Estira-11*Recoge,0,84+3*Aire-22*Recoge-12*Susto+Marcha*4*FMath::Cos(2*FasePaso)-43*Colapso-(EstaAturdido()?17:0))*Vivo;
		Cuerpo->SetRelativeLocationAndRotation(Pecho,Giro);
		Cuerpo->SetRelativeScale3D(FVector(Vivo));
		const FVector Foco=Pecho+Giro.RotateVector(FVector(52+25*Estira-10*Recoge,0,19+5*Aire-25*Colapso-15*Susto)*Vivo);
		Cabeza->SetRelativeLocationAndRotation(Foco,Giro);
		Cabeza->SetRelativeScale3D(FVector(Vivo));
		for(int32 S : {-1,1})
		{
			auto* Pinza=S<0 ? CuernoIzq.Get() : CuernoDer.Get();
			auto* Ojo=S<0 ? OjoIzq.Get() : OjoDer.Get();
			Pinza->SetRelativeLocationAndRotation(Foco+Giro.RotateVector(FVector(19,S*24,-10)*Vivo),Giro.Quaternion()*FRotator(-9+11*Estira,S*(28*Recoge-17*Estira-7),0).Quaternion());
			Pinza->SetRelativeScale3D(FVector(Vivo));
			Ojo->SetRelativeLocation(Foco+Giro.RotateVector(FVector(34,S*15,5)*Vivo));
			Ojo->SetRelativeScale3D(FVector(.114,.102,.069)*Vivo*(1+Recoge*.66));
		}
		auto Tramo=[this,Vivo](int32 Id,FVector A,FVector B)
		{
			Patas[Id]->SetRelativeLocationAndRotation(A,(B-A).Rotation());
			Patas[Id]->SetRelativeScale3D(FVector((B-A).Size()/100.,Vivo,Vivo));
		};
		for(int32 I=0;I<6;++I)
		{
			const int32 S=I<3 ? -1:1;
			const int32 J=I%3-1;
			const float F=FasePaso+(I%2)*PI;
			const FVector A=Pecho+Giro.RotateVector(FVector(33*J-9,32*S,-6)*Vivo);
			const FVector Pie=FVector(79*J-9+Marcha*34*FMath::Cos(F),S*(J==0 ? 99:79)*(1-.34f*Colapso),2+Marcha*28*FMath::Max(0.f,FMath::Sin(F)))*Vivo;
			const FVector Rodilla=(Pie+A)*.5+FVector(18*J,42*S,64-14*Recoge-49*Colapso-18*Susto+7*Marcha*FMath::Sin(F))*Vivo;
			Tramo(I*2,A,Rodilla); Tramo(I*2+1,Rodilla,Pie);
		}
		MostrarFauna(Dt);
	}
	else
	{
		Cuerpo->SetRelativeScale3D(FVector(1.6f*Ancho,1.4f*Ancho,1.3f*Vertical)*Vivo);
		Cuerpo->SetRelativeLocationAndRotation(Centro,Giro);
		const FVector Frente=Centro+Giro.RotateVector(FVector(55-21*Recoge+36*Golpe,0,48+4*Aire-9*Recoge)*Vivo);
		const FRotator Mira=Giro+FRotator(8*Recoge-9*Golpe,0,0);
		Cabeza->SetRelativeLocationAndRotation(Frente,Mira);
		Cabeza->SetRelativeScale3D(FVector(.85f*Vivo));
		for(int32 S : {-1,1})
		{
			auto* Ojo=S<0 ? OjoIzq.Get() : OjoDer.Get();
			auto* Cuerno=S<0 ? CuernoIzq.Get() : CuernoDer.Get();
			Ojo->SetRelativeLocationAndRotation(Frente+Mira.RotateVector(FVector(38,16*S,10)*Vivo),Mira+FRotator(0,0,S*19));
			Ojo->SetRelativeScale3D(FVector(.13f,.174f,.117f+.086f*Recoge-.061f*Susto)*Vivo);
			Cuerno->SetRelativeLocationAndRotation(Frente+Mira.RotateVector(FVector(0,28*S,45)*Vivo),Mira.Quaternion()*FRotator(20,0,S*25).Quaternion());
			Cuerno->SetRelativeScale3D(FVector(.2,.2,.5)*Vivo);
		}
	}
}

void AMonstruoPrueba::MostrarAturdimiento(float Alto)
{
	for(int32 I=0; I<Estrellas.Num(); ++I)
	{
		auto* E=Estrellas[I].Get();
		E->SetVisibility(EstaAturdido());
		if(!EstaAturdido()) continue;
		const float A=Tiempo*5.f+I*2.0944f;
		E->SetRelativeLocationAndRotation(FVector(42*FMath::Cos(A),42*FMath::Sin(A),Alto+6*FMath::Sin(2*A)),
			FRotator(0,FMath::RadiansToDegrees(A),22));
		E->SetRelativeScale3D(PielFauna?FVector(.53):FVector(.055,.16,.06));
	}
}

void AMonstruoPrueba::AlStagger()
{
	const FVector Centro=GetActorLocation()+FVector(0,0,UsaProyectilVeta()?63:96);
	for(int S : {-1,1})
		AEfectoTajo::Crear(GetWorld(),Centro,FRotator(0,GetActorRotation().Yaw+90,S*18),
			120,FLinearColor(1.f,.72f,.2f),.22f,S<0,4.f);
}

void AMonstruoPrueba::AlEmpezarAtaque(const FAtaqueEnemigoJE& A)
{
	if(RangoVeta!=ETipoEnemigoJE::Normal) UE_LOG(LogTemp,Display,TEXT("VETA_PATRON %s fase=%d ataque=%s"),*NombreVisible().ToString(),FaseJefe+1,*A.Nombre.ToString());
	if((UsaProyectilVeta() || A.bEsquirla) && PresaVeta())
	{
		BlancoVeta=PresaVeta()->GetActorLocation();
		SetActorRotation(FRotator(0,(BlancoVeta-GetActorLocation()).Rotation().Yaw,0));
	}
}
namespace
{
	// Intersección a velocidad constante, limitada a la vida y alcance del proyectil.
	// Acotar la velocidad evita proyectar un impulso de esquiva o caída durante todo el vuelo.
	FVector AnticiparVeta(const FVector& Delta, FVector Velocidad, double Rapidez, double Alcance, double Precision)
	{
		Velocidad.Z=0.;
		const FVector V=Velocidad.GetClampedToMaxSize(FMath::Min(600.,.94*Rapidez));
		const double A=Rapidez*Rapidez-V.SizeSquared();
		const double B=FVector::DotProduct(Delta,V);
		const double T=(B+FMath::Sqrt(B*B+A*Delta.SizeSquared()))/A;
		return V*(FMath::Min(T,Alcance/Rapidez)*FMath::Clamp(Precision,0.,1.));
	}
}

void AMonstruoPrueba::AlGolpear(const FAtaqueEnemigoJE& A)
{
#if !UE_BUILD_SHIPPING
	static const bool PruebaTiro=FParse::Param(FCommandLine::Get(),TEXT("PruebaTrayectoria"));
	static bool Medido=false;
	if(PruebaTiro && !Medido && UsaProyectilVeta())
	{
		Medido=true;
		const FVector Delta(600,0,-80);
		int32 Fallos=0;
		for(const FVector& V : {FVector::ZeroVector,FVector(0,400,0),FVector(0,-400,0),FVector(330,0,0),FVector(-420,180,0)})
		{
			const FVector Acierto=AnticiparVeta(Delta,V,950.,1320.,1.);
			const double T=(Delta+Acierto).Size()/950.;
			if(!Acierto.Equals(V*T,.01) || !AnticiparVeta(Delta,V,950.,1320.,0.).IsNearlyZero()) ++Fallos;
		}
		const FVector Salto=AnticiparVeta(Delta,FVector(0,3500,1300),850.,400.,1.);
		if(Salto.ContainsNaN() || Salto.Z!=0. || Salto.Size()>600.*400./850.+.01) ++Fallos;
		// En Normal, un trote lateral constante debe quedar dentro de la cápsula.
		// Un cambio de sentido tras el disparo debe permitir salir de la trayectoria.
		for(bool Aire : {false,true})
		{
			const double RapidezQA=Aire?950.:850.;
			const FVector Carrera(0,600,0);
			const FVector Inicio(Aire?900.:550.,0,-70.);
			const FVector PuntoQA=Inicio+AnticiparVeta(Inicio,Carrera,RapidezQA,Aire?1320.:1090.,AnticipacionVeta(Aire));
			const FVector Tiro=PuntoQA.GetSafeNormal()*RapidezQA;
			const double VueloQA=Inicio.X/Tiro.X;
			const double Error=(Inicio+Carrera*VueloQA-Tiro*VueloQA).Size();
			const double Giro=(Inicio+Carrera*(.5-VueloQA)-Tiro*VueloQA).Size();
			if(Error>50. || Giro<100.) ++Fallos;
			UE_LOG(LogTemp,Display,TEXT("TRAYECTORIA_QA aire=%d error_cm=%.1f giro_cm=%.1f"),Aire,Error,Giro);
		}
		UE_LOG(LogTemp,Display,TEXT("TRAYECTORIA_QA fallos=%d"),Fallos);
	}
#endif
	if(A.bLlama) { LlamarCrias(); return; }
	if(A.bEsquirla)
	{
		// Iria dispara desde el corazón, a la altura a la que esté volando; el Centinela, desde el núcleo del pecho.
		const float Alto=EsReina() && bBestia ? 215.f+Altura : bBestia ? 136.f : 126.f;
		const FVector Boca=GetActorLocation()+GetActorForwardVector()*(bBestia && !EsReina() ? 74 : 105)+FVector(0,0,Alto);
		if(GetWorld()->LineTraceTestByChannel(GetActorLocation()+FVector(0,0,EsReina() ? Alto : 90.f),Boca,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))) return;
		Salva=A;
		SalvaAcerto=false;
		const float Rapidez=A.VelocidadProyectil*DificultadJE::Actual().Proyectil+75*FaseJefe;
		const int32 Cuantos=FaseJefe==0 ? 1 : Dardos.Num();
		IniciarSalva(Boca,BlancoVeta,Rapidez,A.AlcanceGolpe,Cuantos);
		if(HasAuthority() && GetNetMode()!=NM_Standalone) MostrarSalva(Boca,BlancoVeta,Rapidez,A.AlcanceGolpe,uint8(Cuantos));
		if(!bBestia || EsReina()) AudioJE::Mundo(this,TEXT("Fundidor_Proyectil"),Boca);
		return;
	}
	if(!UsaProyectilVeta() || !ProyectilVeta) return;
	const FVector Boca=GetActorTransform().TransformPosition(bBestia ? (EsVoladorVeta() ? FVector(42,0,28) : FVector(82,0,50)) :
		EsVoladorVeta() ? FVector(42,0,52) : FVector(73,0,72));
	if(GetWorld()->LineTraceTestByChannel(GetActorLocation()+FVector(0,0,60),Boca,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))) return;
	const float Rapidez=FMath::Max(1.f,A.VelocidadProyectil*DificultadJE::Actual().Proyectil);
	// Corregir solo al salir de la boca. Desde aquí la trayectoria queda fija y se puede esquivar.
	if(APawn* Presa=PresaVeta())
	{
		FCollisionQueryParams Q(SCENE_QUERY_STAT(PunteriaVeta),false,this);
		Q.AddIgnoredActor(Presa);
		const FVector Ahora=Presa->GetActorLocation();
		if(!GetWorld()->LineTraceTestByChannel(Boca,Ahora,ECC_Visibility,Q))
		{
			const FVector Adelanto=AnticiparVeta(Ahora-Boca,Presa->GetVelocity(),Rapidez,A.AlcanceGolpe,
				D()->Punteria*DificultadJE::Actual().Punteria);
			BlancoVeta=Ahora;
			// No anticipar al otro lado de una pared ni dirigir el centro del tiro por una
			// rendija más estrecha que el proyectil. Si hace falta, acortar la anticipación.
			if(!Adelanto.IsNearlyZero())
			{
				const FCollisionShape Bola=FCollisionShape::MakeSphere(13.f);
				for(double Fraccion : {1.,.5,.25})
				{
					const FVector Punto=Ahora+Adelanto*Fraccion;
					if(GetWorld()->SweepTestByChannel(Ahora,Punto,FQuat::Identity,ECC_Visibility,Bola,Q) ||
						GetWorld()->SweepTestByChannel(Boca,Punto,FQuat::Identity,ECC_Pawn,Bola,Q)) continue;
					BlancoVeta=Punto;
					break;
				}
			}
		}
	}
	if(HasAuthority() && GetNetMode()!=NM_Standalone) MostrarDisparo(Boca,BlancoVeta,A.AlcanceGolpe);
	IniciarDisparo(Boca,BlancoVeta,A.AlcanceGolpe);
	EmitirVoz(A.SonidoProyectil,.4f);
}

void AMonstruoPrueba::MostrarDisparo_Implementation(FVector_NetQuantize10 Boca,FVector_NetQuantize10 Blanco,float Alcance)
{
	if(!HasAuthority() && ProyectilVeta) IniciarDisparo(Boca,Blanco,Alcance);
}

void AMonstruoPrueba::MostrarSalva_Implementation(FVector_NetQuantize10 Boca,FVector_NetQuantize10 Blanco,float Rapidez,float Alcance,uint8 Cuantos)
{
	if(HasAuthority()) return;
	IniciarSalva(Boca,Blanco,Rapidez,Alcance,Cuantos);
	if(!bBestia || EsReina()) AudioJE::Mundo(this,TEXT("Fundidor_Proyectil"),Boca);
}

void AMonstruoPrueba::IniciarSalva(FVector Boca,FVector Blanco,float Rapidez,float Alcance,int32 Cuantos)
{
	static const float Abanico[NumDardos]={0,14,-14,28,-28};
	for(int32 I=0;I<FMath::Min(Cuantos,Dardos.Num());++I)
	{
		if(!Dardos[I].IsValid()) continue;
		Trayectoria[I]=(Blanco-Boca).GetSafeNormal().RotateAngleAxis(Abanico[I],FVector::UpVector)*Rapidez;
		Vuelo[I]=(Alcance-105)/FMath::Max(1.f,Rapidez);
		Dardos[I]->SetWorldLocationAndRotation(Boca,Trayectoria[I].Rotation());
		Dardos[I]->SetWorldScale3D(FVector(1.3));
	}
}

void AMonstruoPrueba::IniciarDisparo(FVector Boca,FVector Blanco,float Alcance)
{
	const float Rapidez=D() && !D()->Ataques.IsEmpty() ? FMath::Max(1.f,D()->Ataques[0].VelocidadProyectil*DificultadJE::Actual().Proyectil) : 850.f;
	VelVeta=(Blanco-Boca).GetSafeNormal()*Rapidez;
	ProyectilVeta->SetWorldScale3D(FVector(PielFauna?1.1:.29));
	VidaProyectil=Alcance/Rapidez;
	ProyectilVeta->SetWorldLocation(Boca);
}
void AMonstruoPrueba::AlMorir()
{
	CaidaPolilla=-1.f;
	// Sin su madre caen todas a la vez.
	for(auto& C:Crias) if(C.IsValid()) C->Desplomar();
	if(EsCria())
	{
		// Ni botín ni llaves: se podrían criar sin fin.
		AEfectoTajo::Crear(GetWorld(),GetActorLocation()+FVector(0,0,70),FRotator(0,GetActorRotation().Yaw,32),95,FLinearColor(1.6f,.12f,.42f),.22f,false,3.f);
		return;
	}
	const FLinearColor Tinta=EsVoladorVeta() ? FLinearColor(.08f,.84f,1.5f) :
		UsaProyectilVeta() ? FLinearColor(1.8f,.35f,.025f) : FLinearColor(.14f,1.f,.46f);
	for(int32 I=0; I<3; ++I)
	{
		const FRotator Giro(0,GetActorRotation().Yaw+I*120,EsVoladorVeta() ? 65:UsaProyectilVeta() ? 8:32);
		AEfectoTajo::Crear(GetWorld(),GetActorLocation()+FVector(0,0,60)+Giro.Vector()*30,
			Giro,110+I*14,Tinta,.19f+.045f*I,I==1,3.f);
	}
	if(auto* Mina=Cast<APlanetaMinas>(GetOwner()); Mina && HasAuthority())
	{
		Mina->SortearLlave(GetActorLocation(),Tipo()==ETipoEnemigoJE::Jefe ? 2 : Tipo()==ETipoEnemigoJE::MiniJefe ? 1 : 0);
		AMuestraVendible::Soltar(this,ClaveAjustes());
	}
	CancelarProyectil();
}
void AMonstruoPrueba::AlCambiarFase(int32 NuevaFase)
{
	if(RangoVeta==ETipoEnemigoJE::Normal) return;
	// La segunda fase empieza con el despegue: deja lo que hacía y nadie la tumba hasta que esté arriba.
	if(NuevaFase==1 && EsReina() && bBestia && D()->AlturaVuelo>0.f) Interrumpir(TiempoDespegue);
	EfectoFase();
}

void AMonstruoPrueba::EfectoFase()
{
	const FVector Punto=GetActorLocation()+FVector(0,0,EsReina() ? 230 : 135);
	for(int I=0;I<4;++I) AEfectoTajo::Crear(GetWorld(),Punto,FRotator(0,I*90,24),175,FLinearColor(.76f,.12f,1),.45f);
	if(bBestia && !EsReina()) EmitirVoz(D()->SonidoDescubre,.9f);
	else AudioJE::Mundo(this,TEXT("Fundidor_Morir"),Punto,.78f);
}

void AMonstruoPrueba::Reventar(const FVector& Donde)
{
	const bool Cristal=!UsaProyectilVeta();
	const FLinearColor Tinta=Cristal ? FLinearColor(.7f,.05f,1.f) : EsVoladorVeta() ? FLinearColor(.08f,.84f,1.5f) : FLinearColor(1.8f,.35f,.025f);
	for(int32 I=0;I<3;++I)
		AEfectoTajo::Crear(GetWorld(),Donde,FRotator(FMath::FRandRange(-50.f,50.f),I*120.f+FMath::FRandRange(0.f,60.f),FMath::FRandRange(-70.f,70.f)),
			Cristal ? 48.f : 38.f,Tinta,.16f+.04f*I,I==1,4.f);
	if(D()) AudioJE::Mundo(this,(Cristal ? FString(TEXT("Centinela")) : D()->BancoAudio.ToString())+TEXT("_Impacto"),Donde,.5f);
}

void AMonstruoPrueba::CancelarProyectil()
{
	for(int32 I=0;I<Dardos.Num();++I){Vuelo[I]=0; if(Dardos[I].IsValid()) Dardos[I]->SetVisibility(false);}
	VidaProyectil=0;
	if(ProyectilVeta) ProyectilVeta->SetVisibility(false);
}

int32 AMonstruoPrueba::TragarDisparos(const FVector& Centro,const FVector& Frente,float Radio,float& Golpe)
{
	auto Entra=[&](const FVector& P,const FVector& V)
	{
		const FVector Delta=P-Centro;
		const double Fondo=FVector::DotProduct(Delta,Frente);
		return FMath::Abs(Fondo)<75. && (Delta-Frente*Fondo).Size()<Radio && FVector::DotProduct(V,Frente)<0.;
	};
	int32 N=0;
	if(VidaProyectil>0 && ProyectilVeta && D() && !D()->Ataques.IsEmpty() && Entra(ProyectilVeta->GetComponentLocation(),VelVeta))
	{
		VidaProyectil=0;
		ProyectilVeta->SetVisibility(false);
		Golpe=D()->Ataques[0].Dano;
		++N;
	}
	for(int32 I=0;I<Dardos.Num();++I)
		if(Vuelo[I]>0 && Dardos[I].IsValid() && Entra(Dardos[I]->GetComponentLocation(),Trayectoria[I]))
		{
			Vuelo[I]=0;
			Dardos[I]->SetVisibility(false);
			Golpe=Salva.Dano;
			++N;
		}
	return N;
}
