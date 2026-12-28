#include "NaveTiendaBlockout.h"
#include "MandoJE.h"
#include "KitFilo.h"
#include "NaveBase.h"
#include "Components/PostProcessComponent.h"
#include "AudioJE.h"
#include "InterfazJE.h"
#include "PlanetaMinas.h"
#include "CarretillaJE.h"
#include "Sistema/EnemigoJE.h"
#include "Kismet/GameplayStatics.h"
#include "GameMapsSettings.h"
#include "GameFramework/Character.h"
#include "EngineUtils.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"
#include "Engine/GameInstance.h"

void ANaveTiendaBlockout::CerrarDuo()
{
	CerrarEnlace();
	IntentoWeb=false;
	MascaraWeb=0;
	RecibidoWeb=0;
	if(!bDuoLocal) return;
	if(Planeta.IsValid() && Planeta->Carretilla.IsValid() && Invitado.IsValid() && Planeta->Carretilla->Lleva(Invitado->GetPawn()))
		Planeta->Carretilla->Bajar(true);
	bDuoLocal=false;
	if(Postproceso && Postproceso->Settings.WeightedBlendables.Array.IsValidIndex(IndiceTinta))
		Postproceso->Settings.WeightedBlendables.Array[IndiceTinta].Weight=PesoTinta;
	IndiceTinta=INDEX_NONE;
	GetMutableDefault<UGameMapsSettings>()->bOffsetPlayerGamepadIds=bMandoOriginal;
	if(Invitado.IsValid()) UGameplayStatics::RemovePlayer(Invitado.Get(),true);
	Invitado.Reset();
}

void ANaveTiendaBlockout::ActualizarDuo(float Dt,APlayerController* PC,APawn* P)
{
	if(!Base.IsValid() || !Planeta.IsValid() || GetNetMode()!=NM_Standalone) return;
	bool Alternar=PC->WasInputKeyJustPressed(EKeys::F8) && !UInterfazJE::HayMenu(this);
	if(!Viajando() && Base->MundoActual()==ANaveBase::MundoMinas)
	{
		// Una sola respuesta desde el túnel al detenerse tras el portón.
		const FVector Local=Planeta->GetActorTransform().InverseTransformPosition(P->GetActorLocation());
		if(!EcoHecho && Local.X>2750 && Local.X<4100 && FMath::Abs(Local.Y)<420 && FMath::Abs(Local.Z)<240)
		{
			if(P->GetVelocity().Size2D()>160) EcoArmado=true;
			bool Quietos=P->GetVelocity().Size2D()<12;
			if(Invitado.IsValid() && Invitado->GetPawn()) Quietos &= Invitado->GetPawn()->GetVelocity().Size2D()<12;
			if(EcoArmado && Quietos && FOpcionesJE::Get().bPasos && !UInterfazJE::HayMenu(this))
			{
				const float Antes=EcoTiempo;
				EcoTiempo+=Dt;
				for(float T : {.65f,1.09f,1.87f})
					if(Antes<T && EcoTiempo>=T)
						AudioJE::Mundo(this,TEXT("Pies_AndarMetal"),P->GetActorLocation()-FVector(510-120*T,90,78),.19f);
				EcoHecho=EcoTiempo>=1.87f;
			}
			else if(!Quietos && EcoTiempo>0) { EcoHecho=EcoTiempo>=.65f; EcoTiempo=0; }
		}
	}
	else { EcoArmado=EcoHecho=false; EcoTiempo=0; }
#if !UE_BUILD_SHIPPING
	static const bool QA=FParse::Param(FCommandLine::Get(),TEXT("DuoQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
	const bool WebQA=FParse::Param(FCommandLine::Get(),TEXT("EnlaceQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
	if((QA || WebQA) && TurnoDuo==0 && GetWorld()->GetTimeSeconds()>1)
	{
		Base->FijarMundoActual(ANaveBase::MundoMinas);
		Planeta->MostrarNave(true);
		Planeta->FijarPacifico(FParse::Param(FCommandLine::Get(),TEXT("DuoPacifico")));
		P->TeleportTo(Planeta->GetActorTransform().TransformPosition(FVector(-4345,205,106)),FRotator::ZeroRotator);
		PC->SetControlRotation(FRotator(-12,0,0));
		P->FindComponentByClass<UKitFilo>()->ElegirArcher(FParse::Param(FCommandLine::Get(),TEXT("DuoInvertido")));
		if(FParse::Param(FCommandLine::Get(),TEXT("VadoQA"))) P->FindComponentByClass<UKitFilo>()->ElegirPersonaje(2);
		Alternar=true;
		TurnoDuo=1;
	}
#endif
	if(bDuoLocal && Invitado.IsValid()) EntradaWeb(Invitado.Get());
	const bool Disponible=Base->MundoActual()==ANaveBase::MundoMinas && !Viajando();
	if(auto* V=Planeta->Carretilla.Get())
	{
		if(!Disponible) V->Bajar(true);
		else if(!UInterfazJE::HayMenu(this))
		{
			auto Sentar=[V](APlayerController* Control,FKey Tecla){
				if(Control && Control->WasInputKeyJustPressed(Tecla))
				{
					ACharacter* C=Control->GetCharacter();
					if(V->Lleva(C)) V->Bajar();
					else V->Montar(C);
				}
			};
			if(Invitado.IsValid() && Invitado->GetPawn())
			{
				APawn* Otro=Invitado->GetPawn();
				if(auto* Kit=Otro->FindComponentByClass<UKitFilo>())
					Kit->bPuedeMontar=V->LibreParaViajar() && V->Encima(Otro) && !Kit->ManosOcupadas();
				if(Invitado->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Right)) V->TocarBocina(Otro);
			}
			if(MandoJE::Pulso(PC,EKeys::H,EKeys::Gamepad_DPad_Right)) V->TocarBocina(P);
			Sentar(Invitado.Get(),EKeys::Gamepad_DPad_Up);
		}
	}
	if(bDuoLocal && (Alternar || !Disponible || !Invitado.IsValid() || !Invitado->GetPawn()))
	{
		CerrarDuo();
		return;
	}
	if(!bDuoLocal && Disponible && Alternar && GetGameInstance()->GetNumLocalPlayers()==1)
	{
		auto* Uno=P->FindComponentByClass<UKitFilo>();
		if(!Uno || Uno->EstaMuerto()) return;
		auto* Dos=UGameplayStatics::CreatePlayer(this,1,true);
		if(!Dos) return;
		APawn* Otro=Dos->GetPawn();
		const auto Giro=P->GetActorRotation();
		if(!Otro)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
			Otro=GetWorld()->SpawnActor<APawn>(P->GetClass(),P->GetActorLocation()-P->GetActorRightVector()*175,Giro,Params);
			if(Otro) Dos->Possess(Otro);
		}
		bool Listo=false;
		for(int I=0;Otro && I<8 && !Listo;++I)
		{
			const FVector Pos=P->GetActorLocation()+FRotator(0,Giro.Yaw-90+45*I,0).Vector()*175;
			FHitResult PisoLocal;
			FCollisionQueryParams Q;
			Q.AddIgnoredActor(P);
			Q.AddIgnoredActor(Otro);
			if(GetWorld()->LineTraceSingleByChannel(PisoLocal,Pos,Pos-FVector(0,0,155),ECC_Visibility,Q)
				&& PisoLocal.ImpactNormal.Z>.7 && !GetWorld()->LineTraceTestByChannel(P->GetActorLocation(),Pos,ECC_Visibility,Q))
				Listo=Otro->TeleportTo(PisoLocal.ImpactPoint+FVector(0,0,Otro->GetSimpleCollisionHalfHeight()+3),Giro);
		}
		if(!Listo){ UGameplayStatics::RemovePlayer(Dos,true); return; }
		Dos->SetControlRotation(PC->GetControlRotation());
		Invitado=Dos;
		bDuoLocal=true;
		// El material de tinta lee profundidad de toda la pantalla, mezclando vistas.
		if(Postproceso)
		{
			auto& Capas=Postproceso->Settings.WeightedBlendables.Array;
			IndiceTinta=Capas.IndexOfByPredicate([](const FWeightedBlendable& B){
				return B.Object && B.Object->GetName()==TEXT("MI_Nave_Contorno");
			});
			if(Capas.IsValidIndex(IndiceTinta))
			{
				PesoTinta=Capas[IndiceTinta].Weight;
				Capas[IndiceTinta].Weight=0;
			}
		}
		auto* Ajustes=GetMutableDefault<UGameMapsSettings>();
		bMandoOriginal=Ajustes->bOffsetPlayerGamepadIds;
		Ajustes->bOffsetPlayerGamepadIds=true;
		auto* K=NewObject<UKitFilo>(Otro,TEXT("KitFilo"));
		K->Bloqueado=Uno->Bloqueado;
		K->Zona=[](){return UKitFilo::EZona::Veta;};
		K->PuntoReaparicion=Uno->PuntoReaparicion;
		K->RegisterComponent();
		K->ElegirArcher(!Uno->EsArcher());
		UE_LOG(LogTemp,Display,TEXT("DUO local J2 Archer=%d"),K->EsArcher());
	}
#if !UE_BUILD_SHIPPING
	if(QA && bDuoLocal) ProbarDuo(Dt,PC);
#endif
}

#if !UE_BUILD_SHIPPING
void ANaveTiendaBlockout::ProbarDuo(float Dt,APlayerController* PC)
{
	const FString Dir=FPaths::ProjectSavedDir();
	if(TiempoDuo<=0)
	{
		double Ahora=FPlatformTime::Seconds();
		if(Ahora<LeerDuo) return;
		LeerDuo=Ahora+.15;
		FString Datos;
		if(!FFileHelper::LoadFileToString(Datos,*(Dir+FString::Printf(TEXT("Turno%d.txt"),TurnoDuo)))) return;
		TArray<FString> A;
		if(Datos.ParseIntoArrayWS(A)!=7) return;
		TiempoDuo=FCString::Atof(*A[0]);
		UGameplayStatics::SetGlobalTimeDilation(this,1);
		if(TiempoDuo<=0)
		{
			CerrarDuo();
			UE_LOG(LogTemp,Display,TEXT("DUO fin jugadores=%d"),GetGameInstance()->GetNumLocalPlayers());
			GEngine->Exec(GetWorld(),TEXT("quit"));
			return;
		}
		for(int i=0;i<2;++i) OrdenDuo[i]=FVector(FCString::Atof(*A[i*3+1]),FCString::Atof(*A[i*3+2]),FCString::Atoi(*A[i*3+3]));
		UE_LOG(LogTemp,Display,TEXT("DUO %d %s"),TurnoDuo,*Datos);
	}
	TiempoDuo-=Dt;
	const auto T=Planeta->GetActorTransform();
	auto* V=Planeta->Carretilla.Get();
	for(int i=0;i<2;++i)
	{
		auto* Control=i ? Invitado.Get() : PC;
		APawn* P=Control->GetPawn();
		auto* K=P->FindComponentByClass<UKitFilo>();
		const auto Loc=P->GetActorLocation();
		const auto L=T.InverseTransformPosition(Loc);
		const int M=int(OrdenDuo[i].Z);
		if(V && M==5 && !V->Lleva(P)) V->Montar(Cast<ACharacter>(P));
		if(V && M==6 && V->Lleva(P)) V->Bajar();
		if(V && M==5 && OrdenDuo[i].X==1 && V->TocarBocina(P))
			UE_LOG(LogTemp,Display,TEXT("VIAJERO bocina doble=%d"),V->TocarBocina(P));
		if(V && M==5 && OrdenDuo[i].X==2 && V->Lleva(P))
			K->RecibirGolpe(nullptr,10,true);
		if(!i && V)
		{
			if(M==1 && !V->Empujando()) V->Agarrar(P);
			if(M==1) V->Guiar(P,0,1);
			else if(V->Empujando()) V->Soltar();
		}
		AEnemigoJE* E=nullptr;
		double D=5000;
		for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
		{
			if(!It->EstaVivo() || It->IsHidden()) continue;
			double Dist=FVector::Dist(Loc,It->GetActorLocation());
			if(Dist<D && Control->LineOfSightTo(*It)){ E=*It;D=Dist; }
		}
		const bool Atacar=E && (M==2 || M==4) && D<(K->EsArcher()?2100:350);
		FVector DirPaso=T.TransformPosition(OrdenDuo[i])-Loc;
		FRotator R(-12,0,0);
		if(Atacar)
		{
			FVector Ojo;
			Control->GetPlayerViewPoint(Ojo,R);
			FVector A,B;
			float Radio;
			const FVector Blanco=E->CuerpoGolpeJE(A,B,Radio) ? (A+B)*.5 : E->GetActorLocation();
			R=(Blanco-Ojo).Rotation();
			if(M==4 && K->EsArcher() && TiempoDuo>2.8f) CastChecked<ACharacter>(P)->Jump();
			if(!K->EsArcher()) DirPaso=D>155 ? E->GetActorLocation()-Loc : FVector::ZeroVector;
		}
		if(M!=1 && M!=5 && M!=6 && DirPaso.Size2D()>55) P->AddMovementInput(DirPaso.GetSafeNormal2D());
		if(M==5 || M==6)
		{
			R=FRotator(-12,OrdenDuo[i].Y,0);
			if(TiempoDuo<=0) UE_LOG(LogTemp,Display,TEXT("VIAJERO sentado=%d local=%s"),K->bPasajero,*P->GetRootComponent()->GetRelativeLocation().ToString());
		}
		Control->SetControlRotation(R);
		K->bPruebaLigero=Atacar && M==2 && FMath::Fmod(TiempoDuo,K->EsArcher()?1.22f:.46f)>.12f;
		K->bPruebaMantenerF=Atacar && M==4 && TiempoDuo<2.7f && TiempoDuo>1.65f;
		if(TiempoDuo<=0) UE_LOG(LogTemp,Display,TEXT("DUO J%d %s HP=%.0f enemigo=%s dist=%.0f HP=%.0f vagon=%d"),i+1,*L.ToString(),K->VidaActual(),*GetNameSafe(E),D,E?E->VidaActual():0,V && V->Empujando());
	}
	if(TiempoDuo<=0)
	{
		IFileManager::Get().MakeDirectory(*(Dir+TEXT("FotosViaje")),true);
		FScreenshotRequest::RequestScreenshot(Dir+FString::Printf(TEXT("FotosViaje/Duo%d.png"),TurnoDuo++),true,false);
		UGameplayStatics::SetGlobalTimeDilation(this,.0001f);
	}
}
#endif
