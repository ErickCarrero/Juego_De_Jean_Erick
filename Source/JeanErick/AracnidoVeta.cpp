#include "AracnidoVeta.h"
#include "KitFilo.h"
#include "PlanetaMinas.h"
#include "MuestraVendible.h"
#include "RedVeta.h"
#include "Sistema/BotinNahra.h"
#include "Engine/World.h"

void AAracnidoVeta::AlMorir()
{
	Super::AlMorir();
	auto* Planeta=Cast<APlanetaMinas>(GetOwner());
	if(!HasAuthority() || !Planeta || Casta!=ECasta::Matriarca) return;
	Planeta->RegistrarNahra(this);
	FActorSpawnParameters Params;
	Params.Owner=Planeta;
	Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BotinNahra),false,this);
	for(int I=0;I<2;++I)
	{
		const auto& P=BotinNahra::Tabla[I==0 ? FMath::RandRange(0,2) : FMath::RandRange(3,4)];
		FVector Punto=GetActorLocation();
		for(int J=0;J<9;++J)
		{
			const FVector Delta=FVector(0,I?86:-86,0).RotateAngleAxis(J*45,FVector::UpVector);
			const FVector Candidato=Punto+(J==8?FVector::ZeroVector:Delta);
			FHitResult H;
			if(GetWorld()->LineTraceSingleByChannel(H,Punto+FVector(0,0,70),Candidato+FVector(0,0,70),ECC_WorldStatic,Q)) continue;
			if(GetWorld()->LineTraceSingleByChannel(H,Candidato+FVector(0,0,68),Candidato-FVector(0,0,145),ECC_WorldStatic,Q) && H.ImpactNormal.Z>.72)
			{ Punto=H.ImpactPoint;break; }
		}
		if(auto* M=GetWorld()->SpawnActor<AMuestraVendible>(Punto+FVector(0,0,48),FRotator::ZeroRotator,Params))
		{
			M->Configurar(P.Nombre,P.Precio,LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")),nullptr,P.Tamano,P.Id==11);
			Planeta->RecursosVeta.Add(M);
			if(GetNetMode()==NM_ListenServer && FParse::Param(FCommandLine::Get(),TEXT("RedVeta")))
				if(auto* B=GetWorld()->SpawnActor<ACargaPatrulla>()) B->Vincular(M);
			UE_LOG(LogTemp,Display,TEXT("NAHRA_BOTIN id=%d valor=%d"),P.Id,P.Precio);
		}
	}
}
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"

void AAracnidoVeta::LlenarDatosPorDefecto(UDatosEnemigoJE* Perfil) const
{
	const bool Jefa=Casta==ECasta::Matriarca;
	const bool Toxica=Casta==ECasta::Viuda;
	Perfil->Nombre=FText::FromString(Jefa?TEXT("NAHRA · MATRIARCA DE LA SIMA"):Toxica?TEXT("Viuda de cobre"):TEXT("Huso"));
	Perfil->Tipo=Jefa?ETipoEnemigoJE::Jefe:ETipoEnemigoJE::Normal;
	Perfil->VidaMax=Jefa?3100.f:Toxica?138.f:176.f;
	Perfil->Velocidad=Jefa?395: Toxica?392:442;
	Perfil->RadioCuerpo=Jefa?145:42;
	Perfil->AltoCuerpo=Jefa?316:91;
	Perfil->AlturaBarra=Jefa?352:113;
	Perfil->RadioDeteccion=Jefa?2640:1320;
	Perfil->RadioOlvido=Jefa?3650:1980;
	Perfil->Aguante=Jefa?480:54;
	Perfil->ResistenciaEmpuje=Jefa?.94f:.32f;
	Perfil->PausaEntreAtaques=FVector2D(.37,.72);
	auto& Mordida=Perfil->Ataques.AddDefaulted_GetRef();
	Mordida.Nombre=TEXT("Quelíceros");
	Mordida.DistanciaParaUsar=Jefa?326:185;
	Mordida.AlcanceGolpe=Jefa?414:243;
	Mordida.Dano=Jefa?22:Toxica?9:14;
	Mordida.Telegrafo=Jefa?.62f:.34f;
	Mordida.Recuperacion=Jefa?.79f:.53f;
	if(!Jefa) return;
	auto& Salto=Perfil->Ataques.AddDefaulted_GetRef();
	Salto.Nombre=TEXT("Avalancha");
	Salto.Forma=EFormaAtaqueEnemigoJE::Embestida;
	Salto.DistanciaMinima=480;
	Salto.DistanciaParaUsar=1140;
	Salto.DistanciaEmbestida=914;
	Salto.AlcanceGolpe=265;
	Salto.Dano=18;
	Salto.Enfriamiento=6;
	Salto.Recuperacion=1.35f;
	auto& Barrido=Perfil->Ataques.AddDefaulted_GetRef();
	Barrido.Nombre=TEXT("Corona rota");
	Barrido.Forma=EFormaAtaqueEnemigoJE::Area;
	Barrido.Peso=2;
	Barrido.DistanciaParaUsar=466;
	Barrido.AlcanceGolpe=506;
	Barrido.Enfriamiento=5;
	Barrido.Dano=15;
	Barrido.Telegrafo=.95f;
	Barrido.Recuperacion=1.38f;
	Perfil->Fases.AddDefaulted_GetRef().UmbralVida=.48f;
}

#include "Net/UnrealNetwork.h"
void AAracnidoVeta::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAracnidoVeta,VarianteRed);
}
void AAracnidoVeta::BeginPlay()
{
	if(HasAuthority()) VarianteRed=uint8(Casta); else Casta=ECasta(VarianteRed);
	Super::BeginPlay();
	const bool Jefa=Casta==ECasta::Matriarca;
	const FString Nombre=Jefa?TEXT("Nahra"):Casta==ECasta::Viuda?TEXT("Viuda"):TEXT("Huso");
	Malla->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Minas/SM_M_%s.SM_M_%s"),*Nombre,*Nombre)));
	auto* Pie=LoadObject<UStaticMesh>(nullptr,Jefa?TEXT("/Game/Minas/SM_M_NahraPata.SM_M_NahraPata"):TEXT("/Game/Minas/SM_M_Pata.SM_M_Pata"));
	for(int I=0;I<8;++I)
	{
		auto* C=NewObject<UStaticMeshComponent>(this);
		C->SetupAttachment(Malla);
		C->SetStaticMesh(Pie);
		C->SetRelativeLocation(FVector(18-11*(I%4),I<4?13:-13,27));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->RegisterComponent();
		Patas.Add(C);
	}
	Anterior=GetActorLocation();
	ActualizarCuerpo(0);
}

void AAracnidoVeta::AlImpactarJugador(APawn* P)
{
	if(!HasAuthority() || !IsValid(P) || Casta==ECasta::Huso || !EstaVivo()) return;
	// Otro impacto refresca solo a su víctima, incluso en un barrido de Nahra.
	Venenos.Add(P,FVeneno{Tiempo+1.2f,3});
}

void AAracnidoVeta::ActualizarCuerpo(float Dt)
{
	if(!Venenos.IsEmpty())
	{
		if(!EstaVivo()) Venenos.Reset();
		TArray<TWeakObjectPtr<UKitFilo>,TInlineAllocator<4>> Afectados;
		for(auto It=Venenos.CreateIterator();It;++It)
		{
			auto& V=It.Value();
			if(Tiempo<V.Proximo) continue;
			auto* P=It.Key().Get();
			auto* K=P?P->FindComponentByClass<UKitFilo>():nullptr;
			if(!K || K->EstaMuerto() || FVector::DistSquared(P->GetActorLocation(),GetActorLocation())>3600.f*3600.f)
			{
				It.RemoveCurrent();
				continue;
			}
			V.Proximo=Tiempo+1.2f;
			if(--V.Dosis==0) It.RemoveCurrent();
			Afectados.Add(K);
		}
		// Una muerte puede pausar la zona y vaciar la tabla.
		for(auto K:Afectados)
			if(K.IsValid()) K->RecibirVeneno(Casta==ECasta::Matriarca?3.f:2.f);
	}
	if(Patas.Num()!=8) return;
	const bool Jefa=Casta==ECasta::Matriarca;
	const float Escala=Jefa?4.45f:1.32f;
	const float Avance=FMath::Min(float(FVector::Dist2D(Anterior,GetActorLocation())),Dt*1250);
	Anterior=GetActorLocation();
	Paso+=Avance*.101f/Escala;
	const float Marcha=FMath::Clamp(Avance/FMath::Max(.01f,Dt*192),0.f,1.f);
	const float Muerta=1-RestanteMuerte();
	const float Carga=ProgresoTelegrafo();
	Malla->SetRelativeScale3D(FVector(Escala*(1-.95f*Muerta)));
	Malla->SetRelativeLocation(DesplazamientoGolpe()+FVector(0,0,Escala*(1.5+1.3*FMath::Sin(3*Tiempo)+Carga*4)));
	Malla->SetRelativeRotation(FRotator(Carga*14-9*FuerzaGolpeado(),0,Muerta*120)+LadeoGolpe());
	for(int I=0;I<8;++I)
	{
		const float F=Paso+UE_PI*((I+I/4)%2);
		Patas[I]->SetRelativeRotation(FRotator(22*Marcha*FMath::Max(0.f,FMath::Sin(F))+Muerta*75,(I<4?1:-1)*(39+(I%4)*34+15*Marcha*FMath::Cos(F)),0));
	}

}
