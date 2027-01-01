#include "ClienteSaldo.h"
#include "AudioJE.h"
#include "KitFilo.h"
#include "MuestraVendible.h"
#include "PlanetaSaldo.h"
#include "SaldoBotin.h"
#include "Sistema/EtiquetasJE.h"

#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

namespace
{
	constexpr float AltoCadera=84.f, AltoHombro=48.f, TramoBrazo=28.f, TramoMuslo=34.f;
	UStaticMesh* FormaSaldo(const FString& Id) { return LoadObject<UStaticMesh>(nullptr,*SaldoJE::RutaMalla(Id),nullptr,LOAD_NoWarn|LOAD_Quiet); }
}

AClienteSaldo::AClienteSaldo()
{
	Cuerpo=CreateDefaultSubobject<USceneComponent>(TEXT("Cuerpo"));
	Cuerpo->SetupAttachment(Raiz);
	Malla->SetupAttachment(Cuerpo);
}

void AClienteSaldo::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AClienteSaldo,VarianteRed);
	DOREPLIFETIME(AClienteSaldo,Semilla);
	DOREPLIFETIME(AClienteSaldo,bHelado);
	DOREPLIFETIME(AClienteSaldo,bSuelto);
	DOREPLIFETIME(AClienteSaldo,bDeJefe);
}

APlanetaSaldo* AClienteSaldo::Saldo() const { return Cast<APlanetaSaldo>(GetOwner()); }

const TCHAR* AClienteSaldo::NombreJaula() const
{
	switch(VarianteRed)
	{
	case Comprador: return TEXT("Jaula · Comprador");
	case Carrito: return TEXT("Jaula · Carrito");
	case Maniqui: return TEXT("Jaula · Maniquí");
	case Promotora: return TEXT("Jaula · Promotora");
	default: return nullptr;
	}
}
int32 AClienteSaldo::PrecioJaula() const { return VarianteRed==Comprador ? 210 : VarianteRed==Carrito ? 270 : VarianteRed==Maniqui ? 300 : 330; }

void AClienteSaldo::LlenarDatosPorDefecto(UDatosEnemigoJE* Dd) const
{
	// PROVISIONAL: todas las cifras.
	auto Golpe=[Dd](const TCHAR* Nombre,float Usar,float Alcance,float Dano,float Aviso,float Recupera) -> FAtaqueEnemigoJE&
	{
		auto& A=Dd->Ataques.AddDefaulted_GetRef();
		A.Nombre=Nombre; A.DistanciaParaUsar=Usar; A.AlcanceGolpe=Alcance; A.Dano=Dano; A.Telegrafo=Aviso; A.Recuperacion=Recupera;
		return A;
	};
	Dd->RadioCuerpo=36; Dd->AltoCuerpo=180; Dd->AlturaBarra=205;
	Dd->AlturaVision=560; Dd->RadioOido=1100; Dd->RadioAlerta=520; Dd->Territorio=0;
	Dd->Aguante=48; Dd->ResistenciaEmpuje=.2f; Dd->PausaEntreAtaques=FVector2D(.8,1.5);
	Dd->ColorSangre=FLinearColor(.28f,.5f,.09f);
	Dd->AnguloVision=200; Dd->Rastreo=2.f; Dd->Memoria=6.f;
	switch(VarianteRed)
	{
	default:
		Dd->Nombre=FText::FromString(TEXT("Comprador")); Dd->BancoAudio=TEXT("Zombi");
		Dd->VidaMax=95; Dd->Velocidad=300; Dd->RadioDeteccion=900; Dd->RadioOlvido=1900;
		Golpe(TEXT("Manotazo"),150,205,9,.62f,.75f);
		break;
	case Carrito:
		Dd->Nombre=FText::FromString(TEXT("Cliente con carrito")); Dd->BancoAudio=TEXT("Carrito");
		Dd->VidaMax=150; Dd->Velocidad=290; Dd->RadioCuerpo=44; Dd->RadioDeteccion=1500; Dd->RadioOlvido=2500; Dd->Aguante=80; Dd->ResistenciaEmpuje=.45f;
		{
			Golpe(TEXT("Empujón"),165,215,8,.6f,.8f);
			auto& A=Golpe(TEXT("Prisa"),900,190,17,.95f,1.35f);
			A.Forma=EFormaAtaqueEnemigoJE::Embestida; A.DistanciaMinima=300; A.DistanciaEmbestida=1050; A.Enfriamiento=5; A.Peso=3;
			A.ColorAviso=FLinearColor(1.f,.5f,.05f);
		}
		break;
	case Maniqui:
		Dd->Nombre=FText::FromString(TEXT("Maniquí falso")); Dd->BancoAudio=TEXT("Maniqui");
		Dd->VidaMax=135; Dd->Velocidad=560; Dd->RadioCuerpo=30; Dd->RadioDeteccion=2200; Dd->RadioOlvido=3200; Dd->AnguloVision=360; Dd->Aguante=60;
		Dd->bSangra=false; Dd->RadioAlerta=0; Dd->Memoria=12.f;
		Golpe(TEXT("Abrazo"),140,200,19,.5f,1.1f);
		break;
	case Promotora:
		Dd->Nombre=FText::FromString(TEXT("Promotora")); Dd->BancoAudio=TEXT("Promotora");
		Dd->VidaMax=120; Dd->Velocidad=250; Dd->RadioDeteccion=1500; Dd->RadioOlvido=2400;
		{
			Golpe(TEXT("Muestra gratis"),150,205,7,.6f,.9f);
			auto& A=Golpe(TEXT("Megáfono"),1300,0,0,1.5f,1.2f);
			A.bLlama=true; A.Enfriamiento=14; A.Peso=8; A.SonidoAviso=TEXT("Megafono"); A.ColorAviso=FLinearColor(1.f,.8f,.1f);
		}
		break;
	case Acaparador:
		Dd->Nombre=FText::FromString(TEXT("Acaparador")); Dd->BancoAudio=TEXT("Acaparador"); // sin barra grande: hay varios
		Dd->VidaMax=260; Dd->Velocidad=265; Dd->RadioCuerpo=52; Dd->AltoCuerpo=212; Dd->AlturaBarra=240; Dd->RadioDeteccion=800; Dd->RadioOlvido=1700;
		Dd->Aguante=140; Dd->ResistenciaEmpuje=.65f;
		Golpe(TEXT("Bolsazo"),190,265,16,.85f,1.1f).AnchoArco=.05f;
		break;
	case Guardia:
		Dd->Nombre=FText::FromString(TEXT("Guardia de turno eterno")); Dd->BancoAudio=TEXT("Guardia"); Dd->Tipo=ETipoEnemigoJE::Especial;
		Dd->VidaMax=430; Dd->Velocidad=330; Dd->RadioCuerpo=46; Dd->AltoCuerpo=205; Dd->AlturaBarra=235; Dd->RadioDeteccion=1500; Dd->RadioOlvido=2600;
		Dd->Aguante=190; Dd->ResistenciaEmpuje=.7f; Dd->AnguloVision=110;
		{
			Golpe(TEXT("Linternazo"),180,245,15,.7f,1.f);
			auto& A=Golpe(TEXT("Desalojo"),760,220,20,.9f,1.5f);
			A.Forma=EFormaAtaqueEnemigoJE::Embestida; A.DistanciaMinima=280; A.DistanciaEmbestida=820; A.Enfriamiento=6; A.Peso=2; A.ColorAviso=FLinearColor(.1f,.7f,1.f);
		}
		break;
	case Gerente:
		Dd->Nombre=FText::FromString(TEXT("EL GERENTE")); Dd->BancoAudio=TEXT("Gerente"); Dd->Tipo=ETipoEnemigoJE::Jefe;
		Dd->VidaMax=2700; Dd->Velocidad=350; Dd->Giro=4.2f; Dd->RadioCuerpo=105; Dd->AltoCuerpo=330; Dd->AlturaBarra=390;
		Dd->RadioDeteccion=2700; Dd->RadioOlvido=3900; Dd->AnguloVision=360; Dd->RadioOido=0; Dd->RadioAlerta=0; Dd->Territorio=3300; Dd->Memoria=10;
		Dd->Aguante=520; Dd->ResistenciaEmpuje=.95f; Dd->ResistenciaAturdir=.6f; Dd->PausaEntreAtaques=FVector2D(.7,1.25);
		{
			Golpe(TEXT("Despido"),330,430,18,.78f,.9f);
			auto& Recibo=Golpe(TEXT("Recibo interminable"),1000,1050,21,1.05f,1.15f);
			Recibo.DistanciaMinima=300; Recibo.AnchoArco=.95f; Recibo.Enfriamiento=5; Recibo.Peso=2; Recibo.SonidoAtaque=TEXT("Recibo"); Recibo.ColorAviso=FLinearColor(1.f,.9f,.55f);
			auto& Caja=Golpe(TEXT("Cambio exacto"),500,560,16,1.15f,1.3f);
			Caja.Forma=EFormaAtaqueEnemigoJE::Area; Caja.Enfriamiento=6; Caja.Peso=1.6f; Caja.SonidoAtaque=TEXT("Monedas"); Caja.ColorAviso=FLinearColor(1.f,.66f,.08f);
			auto& Llama=Golpe(TEXT("Liquidación total"),2400,0,0,1.5f,1.1f);
			Llama.bLlama=true; Llama.Enfriamiento=22; Llama.Peso=3; Llama.FaseMinima=1; Llama.SonidoAviso=TEXT("Megafono"); Llama.ColorAviso=FLinearColor(1.f,.1f,.15f);
			auto& Cintas=Dd->Fases.AddDefaulted_GetRef();
			Cintas.UmbralVida=.66f; Cintas.MultVelocidad=1.1f; Cintas.MultDano=1.05f; Cintas.MultTelegrafo=.92f; Cintas.Aviso=FText::FromString(TEXT("LAS CINTAS SE ENCIENDEN"));
			auto& Cierre=Dd->Fases.AddDefaulted_GetRef();
			Cierre.UmbralVida=.33f; Cierre.MultVelocidad=1.22f; Cierre.MultDano=1.12f; Cierre.MultTelegrafo=.85f; Cierre.Aviso=FText::FromString(TEXT("CERRAMOS EN UN MINUTO"));
		}
		break;
	}
}

UStaticMeshComponent* AClienteSaldo::Pon(const FString& Id,USceneComponent* Padre,const FVector& Lugar,bool bEspejo)
{
	auto* C=NewObject<UStaticMeshComponent>(this);
	C->SetupAttachment(Padre);
	C->SetStaticMesh(FormaSaldo(Id));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->SetGenerateOverlapEvents(false);
	C->SetRelativeLocation(Lugar);
	if(bEspejo) C->SetRelativeScale3D(FVector(1,-1,1));
	C->RegisterComponent();
	return C;
}

void AClienteSaldo::Tinta(FName Ranura,const FLinearColor& Color)
{
	TInlineComponentArray<UStaticMeshComponent*> Piezas(this);
	UMaterialInstanceDynamic* Comun=nullptr;
	for(auto* C:Piezas)
	{
		const int32 I=C->GetStaticMesh() ? C->GetMaterialIndex(Ranura) : INDEX_NONE;
		if(I==INDEX_NONE) continue;
		if(!Comun)
		{
			Comun=UMaterialInstanceDynamic::Create(C->GetMaterial(I),this);
			if(!Comun) return;
			Comun->SetVectorParameterValue(TEXT("Tinte"),Color);
		}
		C->SetMaterial(I,Comun);
	}
}

void AClienteSaldo::BeginPlay()
{
	Super::BeginPlay();
	const int32 T=VarianteRed;
	FRandomStream Azar(Semilla*7919+T*131+17);
	const bool Grande=T==Acaparador || T==Guardia;
	Cuerpo->SetRelativeScale3D(FVector(T==Acaparador ? 1.18f : T==Guardia ? 1.15f : T==Gerente || T==Maniqui ? 1.f : Azar.FRandRange(.94f,1.05f)));
	if(T==Gerente)
	{
		Malla->SetStaticMesh(FormaSaldo(TEXT("JefeCuerpo")));
		Malla->SetRelativeLocation(FVector(0,0,44));
		Pon(TEXT("JefeBase"),Cuerpo,FVector::ZeroVector);
		Cabeza=Pon(TEXT("JefeCabeza"),Malla,FVector(6,0,204));
		for(int32 I=0;I<2;++I)
		{
			Brazos[I]=Pon(TEXT("JefeBrazo"),Malla,FVector(0,I ? 78 : -78,166),I==0);
			Antes[I]=Pon(TEXT("JefeAnte"),Brazos[I],FVector(0,0,-86));
		}
		Tinta(TEXT("Ropa"),FLinearColor(.05f,.08f,.15f));
		Papel=Pon(TEXT("Recibo"),Raiz,FVector(60,0,120));
		Papel->SetVisibility(false);
		Monedas=NewObject<UInstancedStaticMeshComponent>(this);
		Monedas->SetupAttachment(Raiz);
		Monedas->SetStaticMesh(FormaSaldo(TEXT("Moneda")));
		Monedas->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Monedas->RegisterComponent();
		TArray<FTransform> M; M.Init(FTransform(FRotator::ZeroRotator,FVector(0,0,-500)),28);
		Monedas->AddInstances(M,false,false);
		Monedas->SetVisibility(false);
	}
	else
	{
		const FString G=Grande ? TEXT("G") : TEXT("");
		const bool Mq=T==Maniqui;
		const int32 P=Semilla%4;
		const FString N=FString::FromInt(P);
		Malla->SetStaticMesh(FormaSaldo(Mq ? TEXT("MqTorso")+N : FString::Printf(TEXT("Torso%d"),T==Guardia ? 4 : T==Acaparador ? 3 : T==Promotora ? 2 : Azar.RandRange(0,4))));
		if(!Malla->GetStaticMesh()) Malla->SetStaticMesh(FormaSaldo(TEXT("Torso0")));
		Malla->SetRelativeLocation(FVector(0,0,Mq ? 85 : AltoCadera));
		Cabeza=Pon(Mq ? FString(TEXT("MqCabeza")) : T==Promotora ? FString(TEXT("CabezaR")) : FString::Printf(TEXT("Cabeza%d"),Azar.RandRange(0,2)),Malla,FVector(0,0,60));
		const float Y=(Mq ? 20.f : 22.f)*(Grande ? 1.25f : 1.f);
		for(int32 I=0;I<2;++I)
		{
			const float L=I ? 1.f : -1.f;
			Brazos[I]=Pon(Mq ? TEXT("MqBrazo")+N : TEXT("Brazo")+G,Malla,FVector(0,L*Y,AltoHombro),I==0);
			Antes[I]=Pon(Mq ? TEXT("MqAnte")+N : TEXT("Ante")+G,Brazos[I],FVector(0,0,-TramoBrazo));
			Muslos[I]=Pon(Mq ? TEXT("MqMuslo")+N : TEXT("Muslo")+G,Cuerpo,FVector(0,L*11,(Mq ? 85 : AltoCadera)-6),I==0);
			Piernas[I]=Pon(Mq ? TEXT("MqPierna")+N : TEXT("Pierna")+G,Muslos[I],FVector(0,0,-TramoMuslo));
		}
		if(!Mq && T!=Promotora) Pon(T==Guardia ? FString(TEXT("GorraGuardia")) : FString::Printf(TEXT("Gorro%d"),Azar.RandRange(0,3)),Cabeza,FVector(0,0,30));
		if(Mq)
		{
			Figura=Pon(TEXT("Maniqui")+N,Raiz,FVector::ZeroVector);
			Cuerpo->SetVisibility(false,true);
		}
		if(T==Carrito) Carro=Pon(TEXT("CarroVivo"),Cuerpo,FVector(75,0,0));
		if(T==Comprador && Azar.FRand()<.4f) Pon(TEXT("Bolsa0"),Antes[1],FVector(0,0,-36));
		if(T==Promotora) Pon(TEXT("Megafono"),Antes[1],FVector(0,0,-38))->SetRelativeRotation(FRotator(-90,0,0));
		if(T==Acaparador) { Pon(TEXT("Bolsas"),Antes[0],FVector(0,0,-38)); Pon(TEXT("Bolsas"),Antes[1],FVector(0,0,-38)); }
		if(T==Guardia)
		{
			auto* E=Pon(TEXT("Escudo"),Antes[0],FVector(10,0,-30),true);
			E->SetRelativeRotation(FRotator(-90,0,0));
			auto* F=Pon(TEXT("LinternaGuardia"),Antes[1],FVector(0,0,-38));
			F->SetRelativeRotation(FRotator(-90,0,0));
			Luz=NewObject<USpotLightComponent>(this);
			Luz->SetupAttachment(Raiz);
			Luz->SetRelativeLocation(FVector(62,34,128));
			Luz->SetRelativeRotation(FRotator(-9,0,0));
			Luz->SetIntensityUnits(ELightUnits::Candelas);
			Luz->SetIntensity(900.f);
			Luz->SetLightColor(FLinearColor(1.f,.86f,.62f));
			Luz->SetAttenuationRadius(1700.f);
			Luz->SetOuterConeAngle(24.f);
			Luz->SetInnerConeAngle(8.f);
			Luz->RegisterComponent();
		}
		if(T==Comprador || T==Carrito)
		{
			const FLinearColor Telas[]={{.32f,.07f,.05f},{.06f,.16f,.3f},{.34f,.25f,.08f},{.09f,.22f,.12f},{.24f,.1f,.26f},{.3f,.29f,.26f}};
			Tinta(TEXT("Ropa"),Telas[Azar.RandRange(0,5)]);
			Tinta(TEXT("RopaB"),Telas[Azar.RandRange(0,5)]*.6f);
			Tinta(TEXT("Pantalon"),Azar.FRand()<.5f ? FLinearColor(.05f,.07f,.13f) : FLinearColor(.12f,.09f,.06f));
			Tinta(TEXT("Sombrero"),Azar.FRand()<.5f ? FLinearColor(.45f,.08f,.05f) : FLinearColor(.36f,.2f,.09f));
		}
		if(T==Promotora) { Tinta(TEXT("Ropa"),FLinearColor(.5f,.14f,.18f)); Tinta(TEXT("RopaB"),FLinearColor(.45f,.04f,.05f)); }
		if(T==Acaparador) { Tinta(TEXT("Ropa"),FLinearColor(.1f,.4f,.12f)); Tinta(TEXT("RopaB"),FLinearColor(.6f,.52f,.36f)); Tinta(TEXT("Pantalon"),FLinearColor(.1f,.05f,.03f)); }
		if(T==Guardia) { Tinta(TEXT("Ropa"),FLinearColor(.03f,.05f,.1f)); Tinta(TEXT("RopaB"),FLinearColor(.015f,.017f,.025f)); Tinta(TEXT("Sombrero"),FLinearColor(.02f,.2f,.2f)); Tinta(TEXT("Pantalon"),FLinearColor(.02f,.025f,.04f)); }
	}
	if(HasAuthority() && T==Maniqui) bHelado=true;
	Anterior=Control=GetActorLocation();
	Zancada=Azar.FRandRange(0.f,6.f);
	Espera=Azar.FRandRange(0.f,3.f);
	ActualizarCuerpo(0.f);
}

void AClienteSaldo::EndPlay(const EEndPlayReason::Type Motivo)
{
	if(HasAuthority() && Motivo==EEndPlayReason::Destroyed) SoltarCarga();
	Super::EndPlay(Motivo);
}

// ---------------------------------------------------------------- Pensar

bool AClienteSaldo::Observado() const
{
	const FVector Pecho=GetActorLocation()+FVector(0,0,135);
	for(const UKitFilo* K:UKitFilo::Kits())
	{
		const auto* P=K ? Cast<APawn>(K->GetOwner()) : nullptr;
		if(!P || K->EstaMuerto()) continue;
		const FVector Ojo=P->GetActorLocation()+FVector(0,0,62);
		const FVector Mira=P->GetBaseAimRotation().Vector();
		// La camara va detras del jugador: se mide desde ahi para que coincida con lo que sale en pantalla.
		const FVector Hacia=Pecho-(Ojo-Mira.GetSafeNormal2D()*330.f);
		if(Hacia.SizeSquared()>FMath::Square(3300.) || FVector::DotProduct(Hacia.GetSafeNormal2D(),Mira.GetSafeNormal2D())<.64) continue;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(MiradaSaldo),false,this);
		Q.AddIgnoredActor(P);
		FHitResult H;
		if(!GetWorld()->LineTraceSingleByObjectType(H,Ojo,Pecho,FCollisionObjectQueryParams(ECC_WorldStatic),Q)) return true;
	}
	return false;
}

void AClienteSaldo::Tick(float Dt)
{
	if(HasAuthority() && VarianteRed==Maniqui && EstaVivo())
	{
		const double Hora=GetWorld()->GetTimeSeconds();
		if(Hora<Furia) bHelado=false;
		else
		{
			bool Cerca=bSuelto;
			for(const UKitFilo* K:UKitFilo::Kits()) if(K && !K->EstaMuerto() && FVector::DistSquared(K->GetOwner()->GetActorLocation(),GetActorLocation())<1100.*1100.) Cerca=true;
			bHelado=!Cerca || Observado();
		}
		if(!bHelado && !bSuelto && FVector::DistSquared2D(GetActorLocation(),Casa)>25.) bSuelto=true;
	}
	if(HasAuthority() && D())
	{
		// Durante una oferta solo ven lo que se les cruza.
		int32 N; FVector P;
		const auto* S=Saldo();
		const bool Prisa=S && !bDeJefe && VarianteRed!=Maniqui && VarianteRed!=Guardia && VarianteRed!=Gerente && S->DestinoHorda(N,P);
		if(Prisa!=bPrisa)
		{
			bPrisa=Prisa;
			auto* Dd=const_cast<UDatosEnemigoJE*>(D());
			Dd->RadioDeteccion*=Prisa ? .34f : 1.f/.34f;
			Dd->RadioOido*=Prisa ? .2f : 5.f;
			Nodo=INDEX_NONE;
			Atascos=0;
		}
	}
	Super::Tick(Dt);
	if(Carga.IsValid() && !Carga->bEnJaula) Carga.Reset();
}

bool AClienteSaldo::Viajar(int32 Destino,const FVector& Punto,float Rapidez,float Dt,TFunctionRef<void(const FVector&)> Mover)
{
	const auto* S=Saldo();
	if(!S) return true;
	const FVector Aqui=GetActorLocation();
	if(Nodo==INDEX_NONE) { Nodo=S->NodoCercano(Aqui); Control=Aqui; Revision=Tiempo+1.4f; }
	bool Final=false;
	if(FVector::DistSquared2D(Aqui,S->Nodo(Nodo))<FMath::Square(130.))
	{
		if(Nodo==Destino) Final=true;
		else if(const int32 Otro=S->SiguienteNodo(Nodo,Destino); Otro!=INDEX_NONE) Nodo=Otro;
		else return true;
	}
	// Ya salio del ultimo nodo hacia el punto: no volver atras.
	if(Nodo==Destino && FVector::DistSquared2D(Aqui,Punto)<FVector::DistSquared2D(S->Nodo(Nodo),Punto)) Final=true;
	const FVector Meta=Final ? Punto : S->Nodo(Nodo);
	if(Final && FVector::DistSquared2D(Aqui,Punto)<FMath::Square(170.)) return true;
	Andar(Meta,Rapidez,Dt,Mover);
	if(Tiempo>=Revision)
	{
		if(FVector::DistSquared2D(Aqui,Control)<FMath::Square(45.))
		{
			Nodo=INDEX_NONE;
			if(++Atascos>3)
			{
				// Sin nadie cerca que lo vea, pasa al siguiente cruce en vez de empujar la pared.
				Atascos=0;
				bool Visto=false;
				for(const UKitFilo* K:UKitFilo::Kits()) if(K && FVector::DistSquared(K->GetOwner()->GetActorLocation(),Aqui)<2600.*2600.) Visto=true;
				const int32 N=S->NodoCercano(Aqui), Otro=S->SiguienteNodo(N,Destino);
				if(!Visto && Otro!=INDEX_NONE) SetActorLocation(S->Nodo(Otro)+FVector(FMath::FRandRange(-60.f,60.f),FMath::FRandRange(-60.f,60.f),4));
				return Visto;
			}
		}
		else Atascos=0;
		Control=GetActorLocation();
		Revision=Tiempo+1.4f;
	}
	return false;
}

bool AClienteSaldo::SubirTras(const FVector& Destino,float Dt,TFunctionRef<void(const FVector&)> Mover)
{
	// Entre la planta baja y el segundo piso no hay camino recto: se va por los nodos de la escalera.
	// Una vez en camino sigue hasta estar casi a la misma altura, o atajaria contra la baranda a media subida.
	const auto* S=Saldo();
	const double Alto=FMath::Abs(Destino.Z-GetActorLocation().Z);
	if(!S || VarianteRed==Gerente || bDeJefe || Alto<(bSubiendo ? 45. : 220.)) { if(bSubiendo) Nodo=INDEX_NONE; bSubiendo=false; return false; }
	const int32 Fin=S->NodoCercano(Destino);
	if(FMath::Abs(S->Nodo(Fin).Z-Destino.Z)>300.) { bSubiendo=false; return false; } // el almacen no tiene nodos
	if(!bSubiendo) Nodo=INDEX_NONE;
	bSubiendo=true;
	if(Viajar(Fin,Destino,D()->Velocidad,Dt,Mover)) { Nodo=INDEX_NONE; bSubiendo=false; return false; }
	return true;
}

bool AClienteSaldo::Pasear(float Dt,TFunctionRef<void(const FVector&)> Mover)
{
	auto* S=Saldo();
	if(S && Ocupado() && SubirTras(UltimoRastro(),Dt,Mover)) return true; // le sigue la pista a otro piso
	if(!S || VarianteRed==Gerente || Ocupado()) { Nodo=INDEX_NONE; return false; }
	if(VarianteRed==Maniqui) return !bSuelto; // el que nunca se movio espera en su tarima
	if(bDeJefe) return false;
	int32 N; FVector P;
	if(bPrisa && S->DestinoHorda(N,P))
	{
		if(Viajar(N,P+FVector(int32(GetUniqueID()%5)*70-140,int32(GetUniqueID()%7)*50-150,0),D()->Velocidad*1.55f,Dt,Mover)) Nodo=INDEX_NONE;
		return true;
	}
	// El acaparador va a por lo que haya tirado en el suelo.
	if(VarianteRed==Acaparador && !Carga.IsValid() && Tiempo>=ProximaCarga)
	{
		if(auto* B=S->BotinSuelto(GetActorLocation(),1100))
		{
			if(FVector::DistSquared2D(B->GetActorLocation(),GetActorLocation())<FMath::Square(120.))
			{
				B->Encerrar(Cuerpo,GetActorLocation()+GetActorForwardVector()*-42+FVector(0,0,165));
				Carga=B;
				EmitirVoz(TEXT("Descubre"),.4f);
			}
			else if(!Andar(B->GetActorLocation(),D()->Velocidad*.8f,Dt,Mover)) ProximaCarga=Tiempo+4.f;
			else if(Tiempo>=Revision)
			{
				if(FVector::DistSquared2D(GetActorLocation(),Control)<30.*30.) ProximaCarga=Tiempo+9.f;
				Control=GetActorLocation(); Revision=Tiempo+1.6f;
			}
			return true;
		}
		ProximaCarga=Tiempo+1.5f;
	}
	// De compras: pasillo arriba y pasillo abajo, sin prisa. Lejos de todos no hace falta moverse.
	bool Cerca=false;
	for(const UKitFilo* K:UKitFilo::Kits()) if(K && FVector::DistSquared(K->GetOwner()->GetActorLocation(),GetActorLocation())<5200.*5200.) Cerca=true;
	if(!Cerca) return true;
	if(Tiempo<Espera) return true;
	if(Nodo==INDEX_NONE)
	{
		Nodo=S->NodoCercano(GetActorLocation());
		Control=GetActorLocation(); Revision=Tiempo+1.6f;
	}
	const FVector Meta=S->Nodo(Nodo);
	if(FVector::DistSquared2D(Meta,GetActorLocation())<FMath::Square(150.))
	{
		Nodo=S->VecinoAlAzar(Nodo);
		Espera=Tiempo+FMath::FRandRange(.6f,4.5f);
		Control=GetActorLocation(); Revision=Espera+1.6f;
		return true;
	}
	Andar(Meta,D()->Velocidad*(VarianteRed==Guardia ? .45f : .33f),Dt,Mover);
	if(Tiempo>=Revision)
	{
		if(FVector::DistSquared2D(GetActorLocation(),Control)<35.*35.) { Nodo=S->VecinoAlAzar(S->NodoCercano(GetActorLocation())); Espera=Tiempo+FMath::FRandRange(.5f,2.f); }
		Control=GetActorLocation(); Revision=FMath::Max(Tiempo,Espera)+1.6f;
	}
	return true;
}

void AClienteSaldo::AlChocar()
{
	if(VarianteRed==Carrito) { Aturdir(3.2f); EmitirVoz(TEXT("Caida"),.8f); }
	if(VarianteRed==Guardia) Aturdir(2.f);
}

bool AClienteSaldo::PuedeUsar(const FAtaqueEnemigoJE& A) const
{
	// Una carrera larga sale recta: si aun no esta de frente, pasaria de largo de alguien quieto.
	if(A.Forma==EFormaAtaqueEnemigoJE::Embestida) if(const APawn* P=PresaVeta())
		if(FMath::Abs(FVector::DotProduct(P->GetActorLocation()-GetActorLocation(),GetActorRightVector()))>35.) return false;
	if(VarianteRed!=Promotora || !A.bLlama) return true;
	// Solo grita si hay a quien llamar.
	int32 N=0;
	for(TActorIterator<AClienteSaldo> It(GetWorld());It;++It) if(*It!=this && It->EstaVivo() && !It->Ocupado() && It->VarianteRed!=Maniqui && It->GetDistanceTo(this)<2300) ++N;
	return N>0;
}

void AClienteSaldo::AlGolpear(const FAtaqueEnemigoJE& A)
{
	if(!HasAuthority() || !A.bLlama) return;
	if(VarianteRed==Gerente)
	{
		if(auto* S=Saldo()) S->LlamarClientes(3+FaseJefe);
		return;
	}
	const APawn* P=PresaVeta();
	const FVector Donde=P ? P->GetActorLocation() : GetActorLocation();
	for(TActorIterator<AClienteSaldo> It(GetWorld());It;++It)
		if(*It!=this && It->EstaVivo() && It->VarianteRed!=Maniqui && It->VarianteRed!=Gerente && It->GetDistanceTo(this)<2300) It->Atraer(Donde,9.f);
}

void AClienteSaldo::AlRecibirGolpe(const FInfoDanoJE& Info)
{
	// Con un golpe se le acaba el disimulo un rato, lo mire quien lo mire.
	if(VarianteRed==Maniqui) { Furia=GetWorld()->GetTimeSeconds()+5.; bSuelto=true; bHelado=false; }
}

float AClienteSaldo::RecibirDanoJE(const FInfoDanoJE& Info)
{
	if(VarianteRed==Guardia && !EstaAturdido() && Estado!=EEstadoEnemigoJE::Recuperando && !Info.Origen.IsNearlyZero())
	{
		const FVector De=(Info.Origen-GetActorLocation()).GetSafeNormal2D();
		if(FVector::DotProduct(De,GetActorForwardVector())>.35f)
		{
			FInfoDanoJE Menos=Info;
			Menos.Cantidad*=.35f;
			Menos.Empuje*=.3f;
			Menos.Aturdir*=.4f;
			return Super::RecibirDanoJE(Menos);
		}
	}
	return Super::RecibirDanoJE(Info);
}

void AClienteSaldo::AlCambiarFase(int32 Nueva)
{
	auto* S=Saldo();
	if(!HasAuthority() || !S || VarianteRed!=Gerente) return;
	if(Nueva==1) S->FijarCintas(true);
	if(Nueva==2) S->EmpezarCierre();
}

void AClienteSaldo::SoltarCarga()
{
	if(auto* M=Carga.Get(); M && M->bEnJaula) M->DejarEnSuelo(GetActorLocation()+FVector(0,0,60));
	Carga.Reset();
}

void AClienteSaldo::AlMorir()
{
	SoltarCarga();
	auto* S=Saldo();
	if(!HasAuthority() || !S) return;
	const FVector P=GetActorLocation()+FVector(0,0,30);
	if(VarianteRed==Gerente)
	{
		S->SoltarBotin(SaldoJE::Etiquetadora,P);
		S->SoltarBotin(SaldoJE::Perfume,P+GetActorRightVector()*70);
		S->SoltarBotin(SaldoJE::Tostadora,P-GetActorRightVector()*70);
		S->JefeVencido();
		return;
	}
	if(bDeJefe) return;
	const float A=FMath::FRand();
	switch(VarianteRed)
	{
	case Comprador: if(A<.45f) S->SoltarBotin(SaldoJE::Espora,P); break;
	case Carrito: S->SoltarBotin(SaldoJE::Lata,P); break;
	case Maniqui: if(A<.3f) S->SoltarBotin(SaldoJE::Perfume,P); break;
	case Promotora: S->SoltarBotin(SaldoJE::Perfume,P); break;
	case Acaparador: S->SoltarBotin(SaldoJE::Tostadora,P); break;
	case Guardia: S->SoltarBotin(SaldoJE::Perfume,P); S->SoltarBotin(SaldoJE::Lata,P+GetActorRightVector()*60); break;
	default: break;
	}
}

// ---------------------------------------------------------------- Cuerpo

AClienteSaldo::FPose AClienteSaldo::Buscar(float Dt)
{
	using E=EEstadoEnemigoJE;
	FPose P;
	const int32 T=VarianteRed;
	const float S=float(Semilla)*.37f+GetUniqueID()%9;
	const float T0=Tiempo+S;
	const float Anda=FMath::Clamp(Ritmo/150.f,0.f,1.f), Corre=FMath::SmoothStep(260.f,520.f,Ritmo);
	const float Onda=FMath::Sin(Zancada);
	// Piernas: una cojea.
	for(int32 I=0;I<2;++I)
	{
		const float L=I ? 1.f : -1.f, O=Onda*L;
		const float Cojera=I==(Semilla&1) && T!=Maniqui ? .62f : 1.f;
		P.Muslo[I]=O*FMath::Lerp(26.f,44.f,Corre)*Anda*Cojera+4.f*Anda;
		P.Rodilla[I]=-(6.f+FMath::Max(0.f,FMath::Cos(Zancada)*-L)*FMath::Lerp(34.f,72.f,Corre)*Cojera)*Anda;
	}
	P.Alto=-FMath::Abs(Onda)*4.f*Anda;
	P.Torso=FRotator(-8.f-10.f*Corre+2.f*FMath::Sin(T0*1.3f),4.f*Onda*Anda,5.f*FMath::Sin(Zancada+.6f)*Anda+2.5f*FMath::Sin(T0*.7f));
	P.Cabeza=FRotator(6.f*FMath::Sin(T0*.9f),14.f*FMath::Sin(T0*.43f),9.f*FMath::Sin(T0*.61f));
	switch(T)
	{
	case Comprador:
		if(Semilla%3==0) { P.Brazo[0]=FVector2D(62,4); P.Brazo[1]=FVector2D(48,6); P.Codo[0]=30; P.Codo[1]=44; }
		else if(Semilla%3==1) { P.Brazo[0]=FVector2D(16,10); P.Brazo[1]=FVector2D(70,2); P.Codo[0]=14; P.Codo[1]=38; }
		else { P.Brazo[0]=FVector2D(-Onda*24*Anda+8,9); P.Brazo[1]=FVector2D(Onda*24*Anda+14,9); }
		if(Corre>.1f) { P.Brazo[0]=FVector2D(FMath::Lerp(P.Brazo[0].X,92.f,double(Corre)),5); P.Brazo[1]=FVector2D(FMath::Lerp(P.Brazo[1].X,80.f,double(Corre)),5); }
		break;
	case Carrito: P.Brazo[0]=P.Brazo[1]=FVector2D(50,3); P.Codo[0]=P.Codo[1]=40; P.Torso.Pitch-=7; break;
	case Maniqui: P.Torso=FRotator(-16,0,3*Onda); P.Cabeza=FRotator(8,0,-14); P.Brazo[0]=FVector2D(95,2); P.Brazo[1]=FVector2D(110,2); P.Codo[0]=20; P.Codo[1]=40; break;
	case Promotora: P.Brazo[0]=FVector2D(-20+10*Onda*Anda,12); P.Brazo[1]=FVector2D(56+8*FMath::Sin(T0*2),6); P.Codo[0]=20; P.Codo[1]=84; break;
	case Acaparador: P.Brazo[0]=P.Brazo[1]=FVector2D(6+7*Onda*Anda,20); P.Codo[0]=P.Codo[1]=12; P.Torso.Pitch-=4; break;
	case Guardia: P.Brazo[0]=FVector2D(60,4); P.Codo[0]=60; P.Brazo[1]=FVector2D(68+5*FMath::Sin(T0),4); P.Codo[1]=20; break;
	case Gerente:
		P.Torso=FRotator(-4+1.6f*FMath::Sin(T0*1.1f)-5*Anda,3*FMath::Sin(T0*.6f),2*FMath::Sin(T0*.8f));
		P.Brazo[0]=FVector2D(20+6*FMath::Sin(T0),14); P.Brazo[1]=FVector2D(38+7*FMath::Sin(T0*1.2f),12); P.Codo[0]=46; P.Codo[1]=66;
		P.Alto=2.f*FMath::Sin(T0*9)*Anda;
		break;
	}
	// Gesto del ataque: subir en el aviso y soltarlo al salir el golpe.
	const auto* A=AtaqueActual();
	if(Estado==E::Telegrafiando && A)
	{
		const float K=FMath::SmoothStep(0.f,.75f,ProgresoTelegrafo());
		const float Tiembla=2.2f*FMath::Sin(Tiempo*42)*ProgresoTelegrafo();
		if(A->bLlama) { P.Brazo[1]=FVector2D(96,2); P.Codo[1]=62; P.Brazo[0]=FVector2D(130*K,24); P.Codo[0]=10; P.Torso.Pitch=9*K; P.Cabeza.Pitch=12*K+Tiembla; }
		else if(A->Forma==EFormaAtaqueEnemigoJE::Embestida) { P.Torso.Pitch=FMath::Lerp(P.Torso.Pitch,-26.0,double(K)); P.Alto-=13*K; P.Torso.Yaw+=Tiembla; P.Rodilla[0]=P.Rodilla[1]=-34*K; P.Muslo[0]=P.Muslo[1]=17*K; }
		else if(A->Forma==EFormaAtaqueEnemigoJE::Area) { P.Brazo[0]=P.Brazo[1]=FVector2D(40+130*K,30*K); P.Codo[0]=P.Codo[1]=20; P.Torso.Pitch=12*K+Tiembla; }
		else if(T==Gerente && Elegido1()) { P.Brazo[1]=FVector2D(38-80*K,16); P.Codo[1]=95; P.Torso.Yaw=26*K; P.Torso.Pitch=4; }
		else { P.Brazo[1]=FVector2D(FMath::Lerp(P.Brazo[1].X,152.,double(K)),6); P.Codo[1]=30+Tiembla; if(T!=Guardia) P.Brazo[0]=FVector2D(FMath::Lerp(P.Brazo[0].X,130.,double(K)),6); P.Torso.Pitch=11*K; P.Torso.Yaw+=9*K; }
	}
	else if(Estado==E::Atacando) { P.Torso.Pitch=-30; P.Alto-=10; }
	else if(Estado==E::Recuperando && A)
	{
		const float K=FMath::Clamp(Reloj/FMath::Max(.1f,A->Recuperacion),0.f,1.f);
		P.Torso.Pitch=FMath::Lerp(P.Torso.Pitch,-34.,double(K));
		if(A->bLlama) P.Torso.Pitch=4;
		else for(int32 I=0;I<2;++I) if(!(T==Guardia && I==0)) { P.Brazo[I].X=FMath::Lerp(P.Brazo[I].X,A->Forma==EFormaAtaqueEnemigoJE::Area ? 34. : 58.,double(K)); P.Codo[I]=FMath::Lerp(P.Codo[I],6.f,K); }
	}
	else if(EstaAturdido())
	{
		P.Torso=FRotator(15+4*FMath::Sin(Tiempo*5),0,11*FMath::Sin(Tiempo*4.1f));
		P.Cabeza=FRotator(12*FMath::Sin(Tiempo*6),0,18*FMath::Cos(Tiempo*6));
		P.Brazo[0]=P.Brazo[1]=FVector2D(14,34);
		P.Rodilla[0]=-18; P.Muslo[0]=10; P.Alto-=4;
	}
	else if(Estado==E::Muerto)
	{
		P.Torso=FRotator(8,0,0); P.Cabeza=FRotator(16,0,22);
		P.Brazo[0]=FVector2D(-22,62); P.Brazo[1]=FVector2D(28,74); P.Muslo[0]=20; P.Rodilla[0]=-38; P.Muslo[1]=0; P.Rodilla[1]=0; P.Alto=0;
	}
	// La cabeza busca a la presa aunque el cuerpo vaya a otro lado.
	if(Estado==E::Persiguiendo || Estado==E::Telegrafiando)
		if(const APawn* Presa=PresaVisual())
		{
			const FVector V=GetActorTransform().InverseTransformPosition(Presa->GetActorLocation());
			P.Cabeza.Yaw=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(V.Y,V.X))-P.Torso.Yaw,-62.,62.);
			P.Cabeza.Pitch-=P.Torso.Pitch*.7f;
		}
	return P;
}

void AClienteSaldo::ActualizarCuerpo(float Dt)
{
	if(!Cabeza || !D()) return;
	using E=EEstadoEnemigoJE;
	const FVector Aqui=GetActorLocation();
	if(Dt>KINDA_SMALL_NUMBER)
	{
		const float V=FMath::Min(float(FVector::Dist2D(Aqui,Anterior))/Dt,900.f);
		Ritmo=FMath::FInterpTo(Ritmo,V,Dt,9.f);
		Zancada+=Ritmo*Dt*(VarianteRed==Gerente ? .02f : FMath::Lerp(.052f,.034f,FMath::SmoothStep(120.f,520.f,Ritmo)));
	}
	Anterior=Aqui;
	if(Figura)
	{
		// La figura de escaparate se cambia por la articulada justo cuando nadie la mira.
		const bool Quieta=!bSuelto && Estado!=E::Muerto;
		if(Figura->GetVisibleFlag()!=Quieta) { Figura->SetVisibility(Quieta); Cuerpo->SetVisibility(!Quieta,true); }
		if(Quieta) return;
		if(bHelado && Estado!=E::Muerto) return; // clavado en el gesto que tenia
	}
	const bool Cerca=Malla->WasRecentlyRendered(.5f) || Dt<=0.f || Estado==E::Muerto;
	DibujarAviso();
	if(!Cerca) return;
	const FPose P=Buscar(Dt);
	const float K=Dt<=0.f ? 1.f : 1.f-FMath::Exp(-Dt*(Estado==E::Recuperando ? 24.f : Estado==E::Telegrafiando ? 15.f : 11.f));
	auto Suave=[K](auto& A,const auto& B){ A=FMath::Lerp(A,B,K); };
	Pose.Torso=FMath::Lerp(Pose.Torso,P.Torso,K);
	Pose.Cabeza=FMath::Lerp(Pose.Cabeza,P.Cabeza,K);
	for(int32 I=0;I<2;++I)
	{
		Pose.Brazo[I]=FMath::Lerp(Pose.Brazo[I],P.Brazo[I],double(K));
		Suave(Pose.Codo[I],P.Codo[I]); Suave(Pose.Muslo[I],P.Muslo[I]); Suave(Pose.Rodilla[I],P.Rodilla[I]);
	}
	Suave(Pose.Alto,P.Alto);
	const float Tiembla=1.f+.05f*FuerzaGolpeado();
	Malla->SetRelativeRotation(Pose.Torso+LadeoGolpe());
	Cabeza->SetRelativeRotation(Pose.Cabeza);
	for(int32 I=0;I<2;++I)
	{
		Brazos[I]->SetRelativeRotation(FRotator(Pose.Brazo[I].X,0,(I ? -1 : 1)*Pose.Brazo[I].Y));
		Antes[I]->SetRelativeRotation(FRotator(Pose.Codo[I],0,0));
		if(!Muslos[I]) continue;
		Muslos[I]->SetRelativeRotation(FRotator(Pose.Muslo[I],0,(I ? -1 : 1)*2.5f));
		Piernas[I]->SetRelativeRotation(FRotator(Pose.Rodilla[I],0,0));
	}
	if(Carro) Carro->SetRelativeRotation(FRotator(Ritmo>40 ? 1.2f*FMath::Sin(Tiempo*37) : 0,0,Ritmo>40 ? 1.f*FMath::Sin(Tiempo*29) : 0));
	// Muerte: se va de espaldas, y al final se hunde.
	const bool Muerto=Estado==E::Muerto;
	Caida=Muerto ? FMath::Min(1.f,Caida+Dt/(VarianteRed==Gerente ? 1.25f : .6f)) : 0.f;
	const float C=Caida*Caida;
	const float Hundir=Muerto ? FMath::SmoothStep(.22f,0.f,RestanteMuerte()) : 0.f;
	Cuerpo->SetRelativeLocation(DesplazamientoGolpe()*Tiembla+FVector(-20*C,0,Pose.Alto+C*(VarianteRed==Gerente ? 62 : 15)-Hundir*(VarianteRed==Gerente ? 190 : 52)));
	Cuerpo->SetRelativeRotation(FRotator(C*(VarianteRed==Gerente ? 76 : 88),0,C*((Semilla&1) ? 7 : -7)));
	if(Luz && Muerto && Luz->GetVisibleFlag()) Luz->SetVisibility(false);

	if(VarianteRed==Gerente)
	{
		const auto* A=AtaqueActual();
		const float Sale=Estado==E::Recuperando && A ? 1.f-FMath::Clamp(Reloj/FMath::Max(.1f,A->Recuperacion),0.f,1.f) : -1.f;
		const bool Tira=Sale>=0.f && Elegido1();
		if(Papel->GetVisibleFlag()!=Tira) Papel->SetVisibility(Tira);
		if(Tira)
		{
			const float L=FMath::SmoothStep(0.f,.16f,Sale)*(1.f-FMath::SmoothStep(.55f,1.f,Sale));
			Papel->SetRelativeScale3D(FVector(FMath::Max(.05f,L*10.f),1.5f,1.5f));
		}
		const bool Lluvia=Sale>=0.f && Sale<.7f && A->Forma==EFormaAtaqueEnemigoJE::Area;
		if(Monedas->GetVisibleFlag()!=Lluvia) Monedas->SetVisibility(Lluvia);
		if(Lluvia)
		{
			TArray<FTransform> M;
			const int32 N=Monedas->GetInstanceCount();
			for(int32 I=0;I<N;++I)
			{
				const float Q=FMath::Clamp(Sale/.6f,0.f,1.f), G=I*137.5f, R=(.35f+.65f*FMath::Frac(I*.618f))*A->AlcanceGolpe*Q;
				M.Emplace(FRotator(G+Sale*900,G,Sale*500),FRotator(0,G,0).RotateVector(FVector(R,0,0))+FVector(0,0,170*(1-Q)+230*Q*(1-Q)+8),FVector(1.6));
			}
			Monedas->BatchUpdateInstancesTransforms(0,M,false,true,true);
		}
	}
}

void AClienteSaldo::DibujarAviso()
{
	// En la penumbra el gesto no basta: los golpes que ocupan suelo se dibujan en el.
	const auto* A=AtaqueActual();
	const bool Ver=Estado==EEstadoEnemigoJE::Telegrafiando && A && !A->bLlama &&
		(A->Forma!=EFormaAtaqueEnemigoJE::Frontal || VarianteRed==Gerente);
	if(!Ver)
	{
		if(Aviso && Aviso->GetVisibleFlag()) Aviso->SetVisibility(false);
		AvisoVisto=INDEX_NONE;
		return;
	}
	if(!Aviso)
	{
		Aviso=NewObject<UInstancedStaticMeshComponent>(this);
		Aviso->SetupAttachment(Raiz);
		Aviso->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
		Aviso->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Aviso->SetCastShadow(false);
		Aviso->SetCanEverAffectNavigation(false);
		if(auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SaldoFinal/Materiales/M_S_Luz.M_S_Luz")))
			Aviso->SetMaterial(0,UMaterialInstanceDynamic::Create(Base,this));
		Aviso->RegisterComponent();
	}
	if(auto* M=Cast<UMaterialInstanceDynamic>(Aviso->GetMaterial(0)))
	{
		M->SetVectorParameterValue(TEXT("Tinte"),A->ColorAviso);
		M->SetScalarParameterValue(TEXT("Fuerza"),12.f+70.f*FMath::Square(ProgresoTelegrafo()));
	}
	const int32 Clave=AtaqueElegido();
	if(AvisoVisto==Clave) { Aviso->SetVisibility(true); return; }
	AvisoVisto=Clave;
	TArray<FTransform> S;
	if(A->Forma==EFormaAtaqueEnemigoJE::Embestida || (VarianteRed==Gerente && Elegido1()))
	{
		const bool Carga1=A->Forma==EFormaAtaqueEnemigoJE::Embestida;
		const float Largo=Carga1 ? A->DistanciaEmbestida : A->AlcanceGolpe, Ancho=74.f;
		for(int32 L=-1;L<=1;L+=2)
			for(float X=70;X<Largo;X+=70) S.Emplace(FRotator::ZeroRotator,FVector(X+20,L*(Carga1 ? Ancho : FMath::Clamp(X*.33f,40.f,197.f)),4),FVector(.42,.05,.02));
	}
	else
	{
		const bool Entero=A->Forma==EFormaAtaqueEnemigoJE::Area;
		const float Medio=Entero ? 180.f : FMath::RadiansToDegrees(FMath::Acos(A->AnchoArco));
		const float Paso=FMath::RadiansToDegrees(62.f/A->AlcanceGolpe);
		for(float G=-Medio;G<Medio;G+=Paso)
		{
			const FRotator R(0,G,0);
			S.Emplace(R,R.RotateVector(FVector(A->AlcanceGolpe,0,4)),FVector(.05,.42,.02));
		}
	}
	Aviso->ClearInstances();
	Aviso->AddInstances(S,false,false);
	Aviso->SetVisibility(true);
}
