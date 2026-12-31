#include "RedVeta.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MandoJE.h"
#include "JeanErickCharacter.h"
#include "Sistema/DificultadJE.h"
#include "InternetVeta.h"
#include "TimerManager.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Sistema/EquipoJE.h"
#include "Sistema/BotinNahra.h"
#include "NaveTiendaBlockout.h"
#include "NaveBase.h"
#include "RestauranteJE.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Crc.h"
#include "Giro.h"
#include "MuestraVendible.h"
#include "AracnidoVeta.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Sistema/DatosJE.h"
#include "Sistema/ComponenteCombateJE.h"
#include "AudioJE.h"
#include "KitFilo.h"
#include "DagasGiro.h"
#include "MonstruoPrueba.h"
#include "Sistema/PartidaJE.h"
#include "NaveExterior.h"
#include "PlanetaMinas.h"
#include "PlanetaSaldo.h"
#include "ClienteSaldo.h"
#include "SaldoBotin.h"
#include "CarretillaJE.h"
#include "InterfazJE.h"
#include "Components/CapsuleComponent.h"
#include "IdiomaJE.h"
#include "MovimientoFilo.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameSession.h"
#include "Net/UnrealNetwork.h"
#include "Sistema/EnemigoJE.h"
#include "UnrealClient.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "UObject/UObjectArray.h"
#include "Sistema/AtributosJE.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "Framework/Application/SlateApplication.h"

ACargaPatrulla::ACargaPatrulla()
{
	bReplicates=true;
	bAlwaysRelevant=true;
	PrimaryActorTick.bCanEverTick=true;
	SetNetUpdateFrequency(15);
}
void ACargaPatrulla::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACargaPatrulla,Nombre);
	DOREPLIFETIME(ACargaPatrulla,Valor);
	DOREPLIFETIME(ACargaPatrulla,Escala);
	DOREPLIFETIME(ACargaPatrulla,Viva);
	DOREPLIFETIME(ACargaPatrulla,Lugar);
	DOREPLIFETIME(ACargaPatrulla,Giro);
	DOREPLIFETIME(ACargaPatrulla,Mano);
	DOREPLIFETIME(ACargaPatrulla,EnVagon);
}
void ACargaPatrulla::Vincular(AMuestraVendible* M)
{
	Pieza=M;
	Nombre=M->Nombre;
	Valor=M->Valor;
	Escala=M->EscalaBase;
	Viva=M->bVivo;
	Lugar=M->GetActorLocation();
	Giro=M->GetActorRotation();
}
void ACargaPatrulla::EndPlay(const EEndPlayReason::Type Reason)
{
	if(Pieza.IsValid() && Reason==EEndPlayReason::Destroyed) Pieza->Destroy();
	Super::EndPlay(Reason);
}
bool ACargaPatrulla::Cerca(ACharacter* P) const
{
	auto* M=Pieza.Get();
	if(!M || !P || EnVagon || Mano || M->EstaCargada() || M->bEnJaula || M->GetDistanceTo(P)>195) return false;
	FCollisionQueryParams Q(NAME_None,false,P);
	Q.AddIgnoredActor(M);
	return !GetWorld()->LineTraceTestByChannel(P->GetActorLocation(),M->GetActorLocation(),ECC_Visibility,Q);
}
void ACargaPatrulla::Tick(float Dt)
{
	Super::Tick(Dt);
	auto* M=Pieza.Get();
	if(HasAuthority())
	{
		if(!M){Destroy();return;}
		if(M->EstaCargada())
		{
			auto* C=Cast<ACharacter>(M->GetAttachParentActor());
			auto* K=C?C->FindComponentByClass<UKitFilo>():nullptr;
			if(!K || K->EstaMuerto() || !C->GetController()) M->DejarEnSuelo(M->GetActorLocation());
		}
		Mano=M->EstaCargada()?Cast<ACharacter>(M->GetAttachParentActor()):nullptr;
		EnVagon=M->bEnJaula;
		if(!Mano){Lugar=M->GetActorLocation();Giro=M->GetActorRotation();}
		return;
	}
	if(Nombre.IsEmpty()) return;
	if(!M)
	{
		M=GetWorld()->SpawnActor<AMuestraVendible>(Lugar,Giro);
		if(!M) return;
		Pieza=M;
		M->Configurar(Nombre,Valor,nullptr,nullptr,Escala,Viva);
		M->Malla->SetSimulatePhysics(false);
		M->SetActorEnableCollision(false);
	}
	if(Mano)
	{
		if(Mano->FindComponentByClass<UKitFilo>() && M->GetAttachParentActor()!=Mano) M->Recoger(Mano);
		return;
	}
	if(M->EstaCargada()) M->Encerrar(nullptr,Lugar);
	M->bEnJaula=EnVagon;
	M->SetActorLocationAndRotation(FMath::VInterpTo(M->GetActorLocation(),Lugar,Dt,28),Giro);
}
namespace Patrulla
{
	enum : uint8 { Mecanismo, Tomar, Dejar, Guardar, Retirar, Extraer, VestirNahra, Vender, Diez, Cincuenta, Completar, VenderTodo };
}
#include "CocinaJE.inl"
#include "RendimientoQA.inl"
#include "PruebaPartidaRed.inl"
#include "PruebaSaldoRed.inl"
#include "PruebaVadoRed.inl"
#include "PruebaGiroRed.inl"
#include "PruebaBrasaRed.inl"
#if !UE_BUILD_SHIPPING
void AExploradorVeta::ProbarAspectos(float Hora)
{
	auto* J=Capitan();
	if(!ComprasQA && (HasAuthority() ? Hora>60 : J->Creditos==FIntPoint(1000,500)))
	{
		ComprasQA=1;
		HoraQA=Hora;
		if(HasAuthority())
		{
			if(!EsInvitado) J->Creditos=FIntPoint(1000,500);
			for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->Cuerpo)
			{
				It->ZonaRed=1;
				It->Cuerpo->TeleportTo(Puerto->Base->PosicionTerminal()+Puerto->Base->GetActorTransform().TransformVectorNoScale(FVector(-150,It->EsInvitado?-55:55,100)),Puerto->Base->GetActorRotation());
			}
		}
	}
	if(!ComprasQA) return;
	const float T=Hora-HoraQA;
	auto Paso=[&](int N,float En){ if(ComprasQA!=N || T<En) return false; ++ComprasQA; return true; };
	if(Paso(1,2)) { UE_LOG(LogTemp,Display,TEXT("ASPECTO_QA ayuda=%s"),*Ayuda); FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Compra.png"),true,false); }
	// Primero el invitado sin saldo suficiente (no debe cobrar), luego cada uno el suyo.
	if(Paso(2,2.5f) && EsInvitado) Mejorar(0);
	if(Paso(3,4)) { UE_LOG(LogTemp,Display,TEXT("ASPECTO_QA rechazo=%d saldos=%d,%d"),J->MejorasEquipo==0,J->Creditos.X,J->Creditos.Y); if(HasAuthority() && !EsInvitado) J->Creditos.Y=700; }
	// -CrucetaQA: la compra buena sale de los botones del mando, sin llamar a la función.
	static const bool ConCruceta=FParse::Param(FCommandLine::Get(),TEXT("CrucetaQA"));
	auto* Mando=Cast<APlayerController>(GetOwner());
	auto Boton=[&](EInputEvent Ev){ if(Mando && GEngine->GameViewport) Mando->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
		EsInvitado?EKeys::Gamepad_DPad_Right:EKeys::Gamepad_DPad_Left,Ev,Ev==IE_Pressed?1.f:0.f,true,FPlatformTime::Cycles64())); };
	if(ConCruceta) { GuiaCruceta=true; if(ComprasQA==5 && T>5.2f && T<5.5f) Boton(IE_Released); }
	if(Paso(4,5)) { if(ConCruceta) Boton(IE_Pressed); else Mejorar(EsInvitado?0:1); }
	if(Paso(5,7))
	{
		UE_LOG(LogTemp,Display,TEXT("ASPECTO_QA mejoras=%d local=%d nave=%d saldos=%d,%d"),J->MejorasEquipo,ARestauranteJE::NivelLocal(),ARestauranteJE::NivelNave(),J->Creditos.X,J->Creditos.Y);
		if(HasAuthority()) for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->Cuerpo)
		{
			It->ZonaRed=2;
			It->Cuerpo->TeleportTo(Puerto->GetActorTransform().TransformPosition(FVector(-5700,It->EsInvitado?600:900,100)),FRotator(0,-20,0));
			if(auto* C=Cast<APlayerController>(It->GetOwner())) C->ClientSetRotation(FRotator(-3,-20,0));
		}
	}
	if(Paso(6,9.5f)) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Aspectos.png"),true,false);
	if(Paso(7,EsInvitado?11:13)) GEngine->Exec(GetWorld(),TEXT("quit"));
}
#endif
// Dos generaciones independientes. Solo se sustituye la más antigua.
namespace
{
	struct FCuentasVeta
	{
		int32 Revision=0,Meta=0;
		FIntPoint Saldo,Aporte,Precio,Unidades;
		FIntPoint H=FIntPoint::ZeroValue,V=FIntPoint::ZeroValue,Reserva=FIntPoint::ZeroValue;
		int32 Plato=0,Fase=0,Total=0;
		FIntPoint Brasa=FIntPoint::ZeroValue;
		FIntVector Fila=FIntVector::ZeroValue;
		int32 Mejoras=0;
		int Formato=5;
		FString Texto() const
		{
			const FString Datos=FString::Printf(TEXT("VETA1 %d %d %d %d %d %d %d %d %d %d"),Revision,Meta,Saldo.X,Saldo.Y,
				Aporte.X,Aporte.Y,Precio.X,Precio.Y,Unidades.X,Unidades.Y);
			if(Formato==1) return Datos;
			return FString(Formato==2?TEXT("VETA2"):Formato==3?TEXT("VETA3"):Formato==4?TEXT("VETA4"):TEXT("VETA5"))+Datos.Mid(5)+FString::Printf(TEXT(" %d %d %d %d %d %d %d %d %d"),
				H.X,H.Y,V.X,V.Y,Reserva.X,Reserva.Y,Plato,Fase,Total)+(Formato>=3?FString::Printf(TEXT(" %d %d"),Brasa.X,Brasa.Y):FString())+
				(Formato>=4?FString::Printf(TEXT(" %d %d %d"),Fila.X,Fila.Y,Fila.Z):FString())+(Formato>=5?FString::Printf(TEXT(" %d"),Mejoras):FString());
		}
		bool Leer(const FString& Ruta)
		{
			FString Datos;
			if(IFileManager::Get().FileSize(*Ruta)>320 || !FFileHelper::LoadFileToString(Datos,*Ruta)) return false;
			TArray<FString> Valores;
			Formato=Datos.StartsWith(TEXT("VETA1 "))?1:Datos.StartsWith(TEXT("VETA2 "))?2:Datos.StartsWith(TEXT("VETA3 "))?3:Datos.StartsWith(TEXT("VETA4 "))?4:5;
			if(Datos.ParseIntoArrayWS(Valores)!=(Formato==1?12:Formato==2?21:Formato==3?23:Formato==4?26:27)) return false;
			int32* Campos[]={&Revision,&Meta,&Saldo.X,&Saldo.Y,&Aporte.X,&Aporte.Y,&Precio.X,&Precio.Y,&Unidades.X,&Unidades.Y,
				&H.X,&H.Y,&V.X,&V.Y,&Reserva.X,&Reserva.Y,&Plato,&Fase,&Total,&Brasa.X,&Brasa.Y,&Fila.X,&Fila.Y,&Fila.Z,&Mejoras};
			for(int32 I=0;I<(Valores.Num()-2);++I)
			{
				if(!LexTryParseString(*Campos[I],*Valores[I+1]) || *Campos[I]<0 || *Campos[I]>500000000) return false;
			}
			if(Mejoras>3 || Fila.X>1350 || Fila.Y>144 || Fila.Z>138 || Fila.Y>Fila.X || Fila.Z>Fila.Y) return false;
			if(Plato>=(Formato>=3?7:3) || Fase>6 || (Fase>3 && Plato<4)) return false;
			const auto& R=CocinaJE::Menu[Plato];
			if(Reserva.X+Reserva.Y!=(Fase ? R.Hongo*35+R.Huevo*95+R.Brasa*55 : 0)) return false;
			for(int I=0;I<2;++I)
			{
				const int64 Base=35LL*H[I]+95LL*V[I]+55LL*Brasa[I];
				if(H[I]+V[I]+Brasa[I]>Unidades[I] || Base>Precio[I] || ((H[I]+V[I]+Brasa[I]==Unidades[I])!=(Base==Precio[I]))) return false;
			}
			return Revision>0 && Meta>0 && Meta<=1000000 && Aporte.X+Aporte.Y<=Meta &&
				(Unidades.X==0)==(Precio.X==0) && (Unidades.Y==0)==(Precio.Y==0) && Datos==Serializar();
		}
		FString Serializar() const
		{
			const FString Base=Texto();
			return Base+FString::Printf(TEXT(" %08X"),FCrc::StrCrc32(*Base));
		}
	};
}
void AExploradorVeta::AbrirCuentas()
{
	int32 Slot=0;
	if(!HasAuthority() || EsInvitado || !FParse::Value(FCommandLine::Get(),TEXT("RanuraVeta="),Slot) || Slot<1 || Slot>3) return;
	const bool QA=FParse::Param(FCommandLine::Get(),TEXT("RedQA"));
	if(QA && (!FParse::Param(FCommandLine::Get(),TEXT("GuardarQA")) || !FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))) return;
	Ranura=Slot;
	BaseArchivo=FPaths::ProjectSavedDir() / (QA?TEXT("CuentasQA"):TEXT("Patrullas")) / FString::Printf(TEXT("Equipo%d"),Slot);
	int32 Danados=0;
	for(int32 I=0;I<2;++I)
	{
		const FString Ruta=BaseArchivo+FString::Printf(TEXT(".%d.sav"),I);
		if(!IFileManager::Get().FileExists(*Ruta)) continue;
		FCuentasVeta C;
		if(!C.Leer(Ruta) || C.Revision%2!=I){++Danados;continue;}
		if(C.Revision<=Revision) continue;
		Revision=C.Revision;
		MetaCuota=C.Meta;
		Creditos=C.Saldo;
		Aportes=C.Aporte;
		PorVender=C.Precio;
		Existencias=C.Unidades;
		Hongos=C.H; Huevos=C.V; Coste=C.Reserva;
		Brasas=C.Brasa; Receta=C.Plato==2 && !C.Fase?0:C.Plato; Servidos=C.Total;
		FilaPedidos=C.Fila;
		MejorasEquipo=uint8(C.Mejoras);
		if(C.Fase && !FilaPedidos.X) FilaPedidos.X=CocinaJE::EnCaja;
		// Tras interrumpir el motor se reanuda con la mezcla preparada.
		FaseCocina=C.Fase==2?1:C.Fase==5?4:C.Fase;
		Bodega=Existencias.X+Existencias.Y;
		ValorBodega=PorVender.X+PorVender.Y;
	}
	// Los equipos guardados con la cuota ya cubierta estrenan ciclo al volver.
	if(Revision && Aportes.X+Aportes.Y>=MetaCuota) CerrarCiclo();
	if(Danados)
	{
		EstadoArchivo=Revision?1:2;
		if(!Revision) BaseArchivo.Reset(); // Preservar ambos archivos para recuperación manual.
	}
	UE_LOG(LogTemp,Display,TEXT("CUENTAS_CARGA ranura=%d rev=%d estado=%d mejoras=%d"),Ranura,Revision,EstadoArchivo,MejorasEquipo);
}
void AExploradorVeta::GuardarCuentas()
{
	if(BaseArchivo.IsEmpty() || !HasAuthority() || EsInvitado) return;
	const FCuentasVeta C{Revision+1,MetaCuota,Creditos,Aportes,PorVender,Existencias,Hongos,Huevos,Coste,Receta,FaseCocina,Servidos,Brasas,FilaPedidos,MejorasEquipo};
	const FString Ruta=BaseArchivo+FString::Printf(TEXT(".%d.sav"),C.Revision%2);
	FCuentasVeta Verificar;
	if(!IFileManager::Get().MakeDirectory(*FPaths::GetPath(Ruta),true) ||
		!FFileHelper::SaveStringToFile(C.Serializar(),*Ruta,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
		!Verificar.Leer(Ruta) || Verificar.Texto()!=C.Texto())
	{
		EstadoArchivo=2;
		UE_LOG(LogTemp,Warning,TEXT("CUENTAS_ERROR ranura=%d"),Ranura);
		return;
	}
	EstadoArchivo=0;
	Revision=C.Revision;
	UE_LOG(LogTemp,Display,TEXT("CUENTAS_GUARDADAS ranura=%d rev=%d"),Ranura,Revision);
}

AExploradorVeta* AExploradorVeta::Capitan() const
{
	if(!EsInvitado) return const_cast<AExploradorVeta*>(this);
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(!It->EsInvitado) return *It;
	return nullptr;
}
bool AExploradorVeta::TodosDentro() const
{
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
	{
		if(!IsValid(It->Cuerpo)) return false;
		// Un caído no retiene la nave: reaparece a bordo.
		if(It->Salud>0 && It->ZonaRed!=1) return false;
	}
	return true;
}
APlanetaJE* AExploradorVeta::Suelo() const
{
	const auto* Jefe=Capitan();
	if(Jefe && Jefe->PlanetaRed==ANaveBase::MundoSaldo)
	{
		if(Puerto.IsValid() && Puerto->Saldo.IsValid()) return Puerto->Saldo.Get();
		for(TActorIterator<APlanetaSaldo> It(GetWorld());It;++It) return *It;
	}
	return Mina.Get();
}
bool AExploradorVeta::EnRampaVeta() const
{
	const auto* Aqui=Suelo();
	if(!Aqui || !IsValid(Cuerpo)) return false;
	const FVector P=Cuerpo->GetActorLocation();
	return FVector::Dist(P,Aqui->PosicionRampa())<390 || (Aqui->Nave() && Aqui->Nave()->EnRampa(P));
}
bool AExploradorVeta::EnCaja() const
{
	return ZonaRed==2 && Puerto.IsValid() && IsValid(Cuerpo) &&
		FVector::Dist(Cuerpo->GetActorLocation(),Puerto->PosicionVentas())<330;
}
void AExploradorVeta::AvisarMuestraOcupada_Implementation()
{
	Aviso=TEXT("Tu compañero ya recogió la muestra");
	Hasta=GetWorld()->GetTimeSeconds()+1.6f;
}
void AExploradorVeta::ConfirmarVenta_Implementation(int32 Importe,int32 Extra)
{
	if(Cuerpo) AudioJE::Local(Cuerpo,TEXT("Mercado_Venta"));
	Aviso=JE_FORMATO("Venta · +%d cr","Sale · +%d cr",Importe);
	if(Extra) Aviso+=FString::Printf(TEXT(" · %s +%d"),IdiomaJE::Ingles()?TEXT("Tip included"):TEXT("Propina incluida"),Extra);
	Hasta=GetWorld()->GetTimeSeconds()+2.4f;
}
void AExploradorVeta::Cruzar_Implementation(uint8 Desde,bool Consola,uint8 Destino)
{
	auto* Jefe=Capitan();
	auto* Base=Puerto.IsValid()?Puerto->Base.Get():nullptr;
	if(!Jefe || !Base || !Mina.IsValid() || !IsValid(Cuerpo) || Desde!=ZonaRed || Jefe->SegundosViaje) return;
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	const float Ahora=GetWorld()->GetTimeSeconds();
	if(!K || K->EstaMuerto() || K->bPasajero || K->bEmpujaCarga || K->ManosOcupadas() ||
		(!Consola && Ahora<ProximaPuerta)) return;
	const FVector P=Cuerpo->GetActorLocation();
	if(Consola)
	{
		if(Desde!=1 || !Base->EnMandosDeViaje(P) || !TodosDentro() || Ahora<Jefe->Llegada+.8f) return;
		const uint8 Actual=Jefe->EnPuerto?ANaveBase::MundoPuerto:Jefe->PlanetaRed;
		if(Destino==255) Destino=Jefe->EnPuerto?Jefe->PlanetaRed:ANaveBase::MundoPuerto;
		if(Destino==Actual || !Base->MundoJugable(Destino)) return;
		Jefe->DestinoRed=Destino;
		Jefe->Llegada=Ahora+3;
		Jefe->SegundosViaje=3;
		Jefe->ForceNetUpdate();
		return;
	}
	const auto* Aqui=Suelo();
	if(!Aqui) return;
	FVector Lugar;
	FRotator Giro;
	uint8 Nueva=1;
	if(Desde==1)
	{
		if(FVector::Dist(P,Base->PosicionEscotilla())>315) return;
		Nueva=Jefe->EnPuerto?2:0;
		Lugar=Nueva==2?Puerto->LlegadaDesdeNave().GetLocation():
			Aqui->PosicionRampa()+FVector(155,-125,115);
		Giro=Nueva==2?Puerto->LlegadaDesdeNave().Rotator():Aqui->GiroLlegada();
	}
	else
	{
		if(Desde==0 && (Jefe->EnPuerto || !EnRampaVeta())) return;
		if(Desde==2 && (!Jefe->EnPuerto || (FVector::Dist(P,Puerto->PosicionPuertaNave())>=345 && !Puerto->PuedeAbordarEnTienda(Cuerpo)))) return;
		Lugar=Base->PuntoLlegada();
		Giro=Base->GiroLlegada();
	}
	const FVector Lado=FRotator(0,Giro.Yaw,0).RotateVector(FVector(0,EsInvitado?-80:80,0));
	Desconfiar();
	if(!Cuerpo->TeleportTo(Lugar+Lado,FRotator(0,Giro.Yaw,0)) && !Cuerpo->TeleportTo(Lugar,FRotator(0,Giro.Yaw,0))) return;
	Cuerpo->GetCharacterMovement()->StopMovementImmediately();
	if(auto* PC=Cast<APlayerController>(GetOwner())) PC->ClientSetRotation(Giro);
	ZonaRed=Nueva;
	ProximaPuerta=Ahora+.65f;
	ForceNetUpdate();
	UE_LOG(LogTemp,Display,TEXT("PUERTO_PASO archer=%d desde=%d zona=%d"),Arquero,Desde,Nueva);
}
ACharacter* AExploradorVeta::CuerpoCocinero() const
{
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->EsInvitado==bCocinaInvitado && IsValid(It->Cuerpo)) return It->Cuerpo;
	return nullptr;
}

void AExploradorVeta::Ruta(float Hora)
{
	if(!Puerto.IsValid()) for(TActorIterator<ANaveTiendaBlockout> It(GetWorld());It;++It)
		if(It->Base.IsValid()){Puerto=*It;break;}
	if(EsInvitado || !Puerto.IsValid() || !Puerto->Base.IsValid()) return;
	if(HasAuthority() && (FaseCocina==2 || FaseCocina==5))
	{
		SegundosCocina=FMath::Max(0,FMath::CeilToInt(FinCocina-Hora));
		if(!SegundosCocina)
		{
			FaseCocina=FaseCocina==5?6:Receta>=4?4:3;
			++TurnoCocina;
			GuardarCuentas();
			ForceNetUpdate();
		}
	}
	RutaRestaurante(Hora);
	if(EnPuerto && !PuertoDespejado) Puerto->DespejarCocina();
	PuertoDespejado=EnPuerto;
	const float DeltaFila=GetWorld()->GetDeltaSeconds();
	if(Puerto->bTiendaAbierta!=EnPuerto)
	{
		Puerto->bTiendaAbierta=EnPuerto;
		Puerto->PintarCartelTienda();
	}
	Puerto->ActualizarPuertaTienda(DeltaFila);
	if(EnPuerto)
	{
		if(HasAuthority())
		{
			bool Atendiendo=ZonaRed==2;
			if(!Atendiendo)
				for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->ZonaRed==2) Atendiendo=true;
			if(Atendiendo)
			{
				const int TramoPrevio=CocinaJE::Porcentaje(FilaPedidos.X);
				CocinaJE::Avanzar(FilaPedidos,RestoFila,DeltaFila,true,Puerto->HayQuienPida());
				if(!FaseCocina && FilaPedidos.X>=CocinaJE::Paciencia)
				{
					CocinaJE::Despachar(FilaPedidos);
					Receta=CocinaJE::Siguiente(Receta,CicloRed());
					++TurnoCocina;
					GuardarCuentas();
					ForceNetUpdate();
					UE_LOG(LogTemp,Display,TEXT("PEDIDO_PERDIDO siguiente=%d"),Receta);
				}
				else if(TramoPrevio!=CocinaJE::Porcentaje(FilaPedidos.X)) GuardarCuentas();
			}
		}
		Puerto->MostrarFila(FilaPedidos,Receta,CicloRed(),Servidos,DeltaFila);
	}
	Puerto->RotularCocina(FaseCocina,SegundosCocina,Receta,CuerpoCocinero());
	if(HasAuthority() && SegundosViaje)
	{
		SegundosViaje=FMath::Max(0,FMath::CeilToInt(Llegada-Hora));
		if(!SegundosViaje)
		{
			if(DestinoRed==255) DestinoRed=EnPuerto?PlanetaRed:ANaveBase::MundoPuerto;
			EnPuerto=DestinoRed==ANaveBase::MundoPuerto;
			if(!EnPuerto)
			{
				PlanetaRed=DestinoRed;
				// Nadir sigue como se dejo. Saldo Final abre de nuevo cada noche.
				if(PlanetaRed==ANaveBase::MundoSaldo && (Pisados&(1<<PlanetaRed)) && Puerto->Saldo.IsValid()) Puerto->Saldo->PrepararExpedicion();
				Pisados|=1<<PlanetaRed;
			}
			DestinoRed=255;
			ForceNetUpdate();
			UE_LOG(LogTemp,Display,TEXT("PUERTO_ATRAQUE puerto=%d planeta=%d"),EnPuerto,PlanetaRed);
		}
	}
	auto* Base=Puerto->Base.Get();
	const int32 Mundo=EnPuerto?ANaveBase::MundoPuerto:PlanetaRed;
	if(Base->MundoActual()!=Mundo)
	{
		Base->FijarMundoActual(Mundo);
		Base->FijarRumbo(EnPuerto?PlanetaRed:ANaveBase::MundoPuerto);
		AudioJE::Mundo(Base,TEXT("Cabina_Instalar"),Base->PosicionConsolaCentral());
	}
}

void AExploradorVeta::CelebrarCuota_Implementation(int32 NuevaMeta)
{
	if(Cuerpo) AudioJE::Local(Cuerpo,TEXT("Mercado_Cumplido"));
	Aviso=JE_FORMATO("¡Cumplida! Meta %d cr","Paid! Goal %d cr",NuevaMeta);
	Hasta=GetWorld()->GetTimeSeconds()+5;
}
void AExploradorVeta::CerrarCiclo()
{
	UE_LOG(LogTemp,Display,TEXT("CUOTA_CERRADA meta=%d aportes=%d,%d"),MetaCuota,Aportes.X,Aportes.Y);
	++RondaAporte;
	MetaCuota=CocinaJE::MetaDeCiclo(300,CicloRed()+1);
	Aportes=FIntPoint::ZeroValue;
	// Nueva ronda de clientes. El pedido que ya está en la cocina se respeta.
	FilaPedidos=FIntVector(FaseCocina?FilaPedidos.X:0,0,0);
	UE_LOG(LogTemp,Display,TEXT("CICLO_RED ciclo=%d meta=%d"),CicloRed(),MetaCuota);
}
void AExploradorVeta::Liquidar(AExploradorVeta& Equipo,uint8 Accion)
{
	using namespace Patrulla;
	// El RPC pertenece al jugador que lo envía. El servidor elige la cuenta y el importe.
	int32& Saldo=EsInvitado?Equipo.Creditos.Y:Equipo.Creditos.X;
	int32& Aporte=EsInvitado?Equipo.Aportes.Y:Equipo.Aportes.X;
	int32& Precio=EsInvitado?Equipo.PorVender.Y:Equipo.PorVender.X;
	int32& Unidades=EsInvitado?Equipo.Existencias.Y:Equipo.Existencias.X;
	if(Accion==Vender || Accion==VenderTodo)
	{
		// La venta normal aparta los ingredientes de la cocina. Solo VenderTodo los liquida crudos.
		const int I=EsInvitado?1:0;
		const bool Todo=Accion==VenderTodo;
		const int32 Pago=Precio-(Todo?0:Equipo.ValorIngredientes(EsInvitado));
		const int32 Piezas=Unidades-(Todo?0:Equipo.Hongos[I]+Equipo.Huevos[I]+Equipo.Brasas[I]);
		if(Pago<=0 || Piezas<=0) return;
		Saldo+=Pago;
		ConfirmarVenta(Pago,0);
		Equipo.Bodega-=Piezas;
		Equipo.ValorBodega-=Pago;
		Unidades-=Piezas;
		Precio-=Pago;
		if(Todo) Equipo.Hongos[I]=Equipo.Huevos[I]=Equipo.Brasas[I]=0;
	}
	else
	{
		const int32 Falta=Equipo.MetaCuota-Equipo.Aportes.X-Equipo.Aportes.Y;
		const int32 Solicitado=Accion==Diez?10:Accion==Cincuenta?50:Accion==Completar?Falta:0;
		const int32 Pago=FMath::Min3(Solicitado,Saldo,Falta);
		if(Pago<=0) return;
		Saldo-=Pago;
		Aporte+=Pago;
		if(Equipo.Aportes.X+Equipo.Aportes.Y>=Equipo.MetaCuota)
		{
			Equipo.CerrarCiclo();
			for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) It->CelebrarCuota(Equipo.MetaCuota);
		}
	}
	Equipo.GuardarCuentas();
	Equipo.ForceNetUpdate();
	UE_LOG(LogTemp,Display,TEXT("ECONOMIA_RED archer=%d saldo=%d aporte=%d cuota=%d/%d"),Arquero,Saldo,Aporte,Equipo.Aportes.X+Equipo.Aportes.Y,Equipo.MetaCuota);
}
void AExploradorVeta::SolicitarAporte(uint8 Accion)
{
	if(const auto* Equipo=Capitan()) Operar(Accion,nullptr,Equipo->RondaAporte);
}
void AExploradorVeta::Operar_Implementation(uint8 Accion,ACargaPatrulla* Objetivo,int32 RondaVista)
{
	using namespace Patrulla;
	const float Ahora=GetWorld()->GetTimeSeconds();
	if(!IsValid(Cuerpo) || !Mina.IsValid() || Ahora-UltimaOperacion<.21f) return;
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	if(!K || K->EstaMuerto() || K->bPasajero || (K->bEmpujaCarga && Accion!=Mecanismo && Accion!=Extraer)) return;
	UltimaOperacion=Ahora;
	auto* Aqui=Suelo();
	auto* V=Aqui->Carretilla.Get();
	auto* M=EnMano.IsValid()?EnMano->Pieza.Get():nullptr;
	if(M && M->GetAttachParentActor()!=Cuerpo) {EnMano.Reset();M=nullptr;}
	if(Accion>=Vender)
	{
		if(!EnCaja() && (Accion==Vender || Accion==VenderTodo || ZonaRed!=0 || !EnRampaVeta())) return;
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
			if(!It->EsInvitado)
			{
				if(Accion>=Diez && Accion<=Completar && RondaVista!=It->RondaAporte)
				{
					UE_LOG(LogTemp,Display,TEXT("APORTE_CADUCADO visto=%d actual=%d"),RondaVista,It->RondaAporte);
					return;
				}
				Liquidar(**It,Accion);
				break;
			}
		return;
	}
	if(ZonaRed!=0) return;
	if(Accion==VestirNahra)
	{
		const auto* F=M ? BotinNahra::Buscar(M->Nombre) : nullptr;
		if(!F || !F->Equipable() || (Arquero && F->Id==7) || !K->Equipo || K->Equipo->Posee(F->Id)) return;
		if(!K->Equipo->ObtenerVeta(F->Id)) return;
		if(!K->Equipo->Lleva(F->Id)) K->Equipo->AlternarPieza(F->Id);
		ArsenalNahra|=1<<(F->Id-7);
		EnMano.Reset();
		M->Destroy();
		ForceNetUpdate();
		return;
	}
	if(Accion==Mecanismo)
	{
		FString A;
		if(auto* Centro=Cast<APlanetaSaldo>(Aqui))
		{
			auto* Jefe=Capitan();
			if(!Jefe || K->bEmpujaCarga) return;
			int32 Dinero=EsInvitado?Jefe->Creditos.Y:Jefe->Creditos.X;
			const int32 Antes=Dinero;
			TWeakObjectPtr<AMuestraVendible> Mano=M;
			Centro->Usar(Cuerpo,true,A,Mano,EsInvitado?1:0,Dinero);
			if(Mano.Get()!=M || !IsValid(M))
			{
				EnMano.Reset();
				if(Mano.IsValid()) for(TActorIterator<ACargaPatrulla> It(GetWorld());It;++It) if(It->Pieza.Get()==Mano.Get()) { EnMano=*It; break; }
			}
			if(Dinero!=Antes)
			{
				(EsInvitado?Jefe->Creditos.Y:Jefe->Creditos.X)=Dinero;
				Jefe->GuardarCuentas();
				Jefe->ForceNetUpdate();
			}
			return;
		}
		if(Mina->ActivarArena(Cuerpo,true)) return;
		if(!Mina->UsarPalanca(Cuerpo,true,A) && !Mina->UsarElevador(Cuerpo,true,A)) Mina->UsarTaladro(Cuerpo,true,A);
	}
	else if(Accion==Tomar && !M && IsValid(Objetivo))
	{
		if(!Objetivo->Cerca(Cuerpo))
		{
			// La propiedad replicada Mano puede tardar un cuadro en reflejar la primera recogida.
			auto* Pieza=Objetivo->Pieza.Get();
			auto* Otro=Pieza && Pieza->EstaCargada() ? Pieza->GetAttachParentActor() : nullptr;
			if(IsValid(Otro) && Otro!=Cuerpo && Otro->GetDistanceTo(Cuerpo)<390)
				AvisarMuestraOcupada();
			return;
		}
		Objetivo->Pieza->Recoger(Cuerpo);
		EnMano=Objetivo;
	}
	else if(Accion==Dejar && M && M->Soltar(Cuerpo->GetActorLocation()+Cuerpo->GetActorForwardVector()*110)) EnMano.Reset();
	else if(Accion==Guardar && M && V && V->Cerca(Cuerpo) && V->Guardar(M)){ M->GuardadaPorArcher=EsInvitado; EnMano.Reset(); }
	else if(Accion==Retirar && !M && V && V->Cerca(Cuerpo) && V->Cantidad()>0)
	{
		auto* Ultima=V->UltimaCarga();
		for(TActorIterator<ACargaPatrulla> It(GetWorld());It;++It)
			if(Ultima && It->Pieza.Get()==Ultima){ V->Sacar(); Ultima->Recoger(Cuerpo); EnMano=*It; break; }
	}
	else if(Accion==Extraer && (EnRampaVeta() || (V && V->EnRampa() && V->Cerca(Cuerpo))))
	{
		for(TActorIterator<AExploradorVeta> Equipo(GetWorld());Equipo;++Equipo) if(!Equipo->EsInvitado)
		{
#if !UE_BUILD_SHIPPING
			// Dos descargas en el mismo fotograma, primero la del compañero.
			if(EsInvitado && V && V->Cantidad() && FParse::Param(FCommandLine::Get(),TEXT("DescargaDobleQA")) &&
				FParse::Param(FCommandLine::Get(),TEXT("RedLlenoQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) &&
				FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
			{
				Equipo->Operar(Extraer,nullptr);
				UE_LOG(LogTemp,Display,TEXT("DOBLE_QA primera=%d carro=%d"),Equipo->Bodega,V->Cantidad());
			}
#endif
			const int32 Antes=Equipo->Bodega;
			auto Asegurar=[&](AMuestraVendible* Objeto)
			{
				if(!IsValid(Objeto)) return;
				const bool DeArcher=Objeto==M?EsInvitado:Objeto->GuardadaPorArcher;
				(DeArcher?Equipo->PorVender.Y:Equipo->PorVender.X)+=Objeto->Valor;
				++(DeArcher?Equipo->Existencias.Y:Equipo->Existencias.X);
				Equipo->Bodega++;
				Equipo->ValorBodega+=Objeto->Valor;
				if(Objeto->Nombre==TEXT("Brasa de fundidor") && Objeto->Valor==55) ++Equipo->Brasas[DeArcher?1:0];
				if(Objeto->Nombre==TEXT("Hongo brillante") && Objeto->Valor==35) ++Equipo->Hongos[DeArcher?1:0];
				if(Objeto->Nombre==TEXT("Huevo de bicho") && Objeto->Valor==95) ++Equipo->Huevos[DeArcher?1:0];
				Objeto->Destroy();
			};
			if(M){ Asegurar(M); EnMano.Reset(); }
			if(V && V->EnRampa() && V->Cerca(Cuerpo)) while(V->Cantidad()) Asegurar(V->Sacar());
			if(Equipo->Bodega!=Antes) Equipo->GuardarCuentas();
			Equipo->ForceNetUpdate();
			UE_LOG(LogTemp,Display,TEXT("PATRULLA_BODEGA unidades=%d valor=%d"),Equipo->Bodega,Equipo->ValorBodega);
			break;
		}
	}
}
void AExploradorVeta::Interacciones(float Hora,UKitFilo* K,APlayerController* PC)
{
	using namespace Patrulla;
	EnRampa=EnMostrador=false;
	bPista=false;
	AccionE.Reset();
	MandoJE::Mirar(PC);
	if(AtenderTerminal() || K->EstaMuerto() || UInterfazJE::HayMenu(this)) return;
	auto* Aqui=Suelo();
	auto* V=Aqui->Carretilla.Get();
	bool E=PC->WasInputKeyJustPressed(EKeys::E);
	const bool Arriba=PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up);
	if(E || PC->WasInputKeyJustPressed(EKeys::W) || PC->WasInputKeyJustPressed(EKeys::H))
		GuiaCruceta=false;
	else if(Arriba || (!GuiaCruceta && FMath::Abs(PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY))>.4f))
	{
		// No disparar dos acciones si el jugador asignó la cruceta a una habilidad.
		const auto* Mov=Cuerpo->FindComponentByClass<UMovimientoFilo>();
		GuiaCruceta=!Mov || !Mov->UsaBoton(EKeys::Gamepad_DPad_Up);
		E=Arriba && GuiaCruceta;
	}
#if !UE_BUILD_SHIPPING
	if(Arquero && FParse::Param(FCommandLine::Get(),TEXT("RedGestoQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedBotinQA")) &&
		FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		if((PasoQA==0 && Hora>4.35f) || (PasoQA==1 && Hora>6.5f))
		{
			E=true;
			++PasoQA;
			UE_LOG(LogTemp,Display,TEXT("RUEDA_E intento=%d rueda=%d cerca=%d"),PasoQA,K->RuedaSocial.IsValid(),Cercano.IsValid());
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Interaccion%d.png"),PasoQA),true,false);
		}
	}
#endif
	if(K->EligiendoGesto()) return;
	if(!K->bPasajero) HastaBajadaBloqueada=0;
	if(K->bPasajero || (V && V->Encima(Cuerpo) && !K->ManosOcupadas()))
	{
		const bool Ocupado=!K->bPasajero && V && !V->LibreParaViajar();
		if(Ocupado){ Ayuda=TEXT("Asiento ocupado"); return; }
		Ayuda=K->bPasajero ? (GuiaCruceta ? TEXT("Cruceta arriba · Bajar   |   Derecha · Bocina") : TEXT("E · Bajar   |   H · Bocina")) : TEXT("[E] Sentarse");
		if(K->bPasajero && Hora<HastaBajadaBloqueada)
			Ayuda=(IdiomaJE::Ingles()?TEXT("No safe footing. Move the cart."):TEXT("Sin apoyo seguro. Mueve el vagón."))+FString(TEXT("\n"))+IdiomaJE::Tr(Ayuda);
		if(E) AlternarAsiento();
		else if(K->bPasajero && (PC->WasInputKeyJustPressed(EKeys::H) || PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Right)))
			PedirBocina();
		return;
	}
	if(V && K->bEmpujaCarga)
	{
		if(Mina->UsarPalanca(Cuerpo,false,Ayuda))
		{
			if(E) Operar(Mecanismo,nullptr);
		}
		else
		{
			const bool Descarga=V->EnRampa() && EnCarro>0;
			Ayuda=Descarga?TEXT("[E] Descargar y soltar"):V->AyudaMarcha();
			if(E)
			{
				if(Descarga) Operar(Extraer,nullptr);
				V->Soltar();
			}
		}
		return;
	}
	const bool Carro=V && V->Cerca(Cuerpo);
	const bool Lleva=K->ManosOcupadas()>0;
	if(Lleva && K->CargaManual.IsValid() && K->Equipo)
	{
		const auto* F=BotinNahra::Buscar(K->CargaManual->Nombre);
		if(F && F->Equipable() && !(Arquero && F->Id==7) && !K->Equipo->Posee(F->Id) && MandoJE::Pulso(PC,EKeys::Y,EKeys::Gamepad_DPad_Right))
		{
			Operar(VestirNahra,nullptr);
			return;
		}
	}
	const bool Rampa=EnRampaVeta();
	EnRampa=Rampa;
	// Igual que en solitario: quien llega al portón con las manos libres entra andando.
	if(!Lleva && ZonaRed!=1 && Hora>EntradaAndando)
	{
		const ANaveExterior* Nave=ZonaRed==0 ? Aqui->Nave() : Puerto.IsValid() && Puerto->Restaurante.IsValid() ? Puerto->Restaurante->NaveDelMuelle() : nullptr;
		if(Nave && Nave->EnPorton(Cuerpo->GetActorLocation()))
		{
			EntradaAndando=Hora+1.f;
			Cruzar(ZonaRed,false);
			return;
		}
	}
	if(Rampa || EnCaja())
	{
		if(PC->WasInputKeyJustPressed(EKeys::U)){SolicitarAporte(Diez);return;}
		if(PC->WasInputKeyJustPressed(EKeys::I)){SolicitarAporte(Cincuenta);return;}
		if(MandoJE::Pulso(PC,EKeys::O,EKeys::Gamepad_DPad_Left)){SolicitarAporte(Completar);return;}
	}
	EnMostrador=EnCaja();
	const auto* EquipoVentas=ZonaRed==2 ? Capitan() : nullptr;
	const bool ConVenta=EquipoVentas && (EsInvitado ? EquipoVentas->PorVender.Y : EquipoVentas->PorVender.X)>0;
	if(ZonaRed==2 && AtenderCocina(PC,E)) return;
	if(EnMostrador && ConVenta)
	{
		const bool Crudo=MandoJE::Pulso(PC,EKeys::Y,EKeys::Gamepad_DPad_Right);
		if(E || Crudo){Operar(Crudo?VenderTodo:Vender,nullptr);return;}
	}
	if(ZonaRed!=0)
	{
		auto* Jefe=Capitan();
		if(!Jefe || !Puerto.IsValid() || !Puerto->Base.IsValid()) return;
		auto* Base=Puerto->Base.Get();
		const FVector Lugar=Cuerpo->GetActorLocation();
		const bool Usar=E;
		if(ZonaRed==1)
		{
			if(Jefe->SegundosViaje) Ayuda=JE_FORMATO("En tránsito · %d s","In transit · %d s",Jefe->SegundosViaje);
			else if(Base->EnMandosDeViaje(Lugar))
			{
				// Igual que en solitario: el centro abre el rumbo y la pared, las mejoras.
				const bool Rumbo=FVector::Dist(Lugar,Base->PosicionTerminal())>=270;
				Ayuda=Rumbo ? JE_FORMATO("[E] Elegir rumbo (ahora: %s)","[E] Set course (now: %s)",*IdiomaJE::Tr(Base->NombreMundo(Base->Rumbo()))) : FString(TEXT("[E] Usar terminal"));
				if(Usar) UsarTerminal(PC,Rumbo);
				else AtenderMejoras(PC);
			}
			else if(FVector::Dist(Lugar,Base->PosicionEscotilla())<=315)
			{
				Ayuda=Jefe->EnPuerto?TEXT("[E] Entrar en la tienda"):Jefe->PlanetaRed==ANaveBase::MundoSaldo?TEXT("[E] Bajar a Saldo Final"):TEXT("[E] Salir a la mina");
				if(Usar) Cruzar(1,false);
			}
			else
			{
				bPista=true;
				Ayuda=Jefe->EnPuerto?TEXT("Tienda · Escotilla | Viajar · Puente"):TEXT("Viajar · Puente o mapa central");
			}
		}
		else if(FVector::Dist(Lugar,Puerto->PosicionPuertaNave())<345 || Puerto->PuedeAbordarEnTienda(Cuerpo))
		{
			Ayuda=TEXT("[E] Volver a la nave");
			if(Usar) Cruzar(2,false);
		}
		else if(Hora>=Hasta)
		{
			bPista=!EnMostrador || !ConVenta;
			if(!EnMostrador && Jefe->FaseCocina) Ayuda=Jefe->FaseCocina==3?TEXT("Sirve en VENTAS"):TEXT("Cocina · Junto al tablón");
			else if(ConVenta && EnMostrador)
			{
				const int32 Total=Jefe->PorVender[EsInvitado?1:0], Cocina=Jefe->ValorIngredientes(EsInvitado);
				Ayuda=Total>Cocina ? JE_FORMATO("[E] Vender tu carga · %d cr","[E] Sell cargo · %d cr",Total-Cocina)
					: JE_FORMATO("[Y] Vender también ingredientes · %d cr","[Y] Sell ingredients too · %d cr",Total);
			}
			else if(ConVenta) Ayuda=EquipoVentas->PorVender[EsInvitado?1:0]>EquipoVentas->ValorIngredientes(EsInvitado) ?
				TEXT("Lleva tu carga al mostrador VENTAS") : TEXT("Tienes ingredientes · Cocina junto al tablón");
			else Ayuda=TEXT("Sin carga propia para vender");
		}
		return;
	}
	ACargaPatrulla* Mejor=nullptr;
	if(!Lleva) for(TActorIterator<ACargaPatrulla> It(GetWorld());It;++It)
		if(It->Cerca(Cuerpo) && (!Mejor || It->Pieza->GetDistanceTo(Cuerpo)<Mejor->Pieza->GetDistanceTo(Cuerpo))) Mejor=*It;
	FString Texto;
	const bool Iris=Mina->ActivarArena(Cuerpo,false);
	if(Iris) Texto=IdiomaJE::Ingles()?TEXT("[E] Awaken Iria"):TEXT("[E] Despertar a Iria");
	bool Tienda=false;
	if(auto* Centro=Cast<APlanetaSaldo>(Aqui))
	{
		const auto* Jefe=Capitan();
		int32 Dinero=!Jefe?0:EsInvitado?Jefe->Creditos.Y:Jefe->Creditos.X;
		TWeakObjectPtr<AMuestraVendible> Mano=K->CargaManual;
		Tienda=Centro->Usar(Cuerpo,false,Texto,Mano,EsInvitado?1:0,Dinero);
	}
	const bool Maquina=Tienda || Iris || Mina->UsarPalanca(Cuerpo,false,Texto) || Mina->UsarElevador(Cuerpo,false,Texto) || Mina->UsarTaladro(Cuerpo,false,Texto);
	const bool Mango=Carro && !EsInvitado && !Lleva && V->EnMango(Cuerpo);
	// Un cofre cerrado sin llave no debe interceptar la recogida ni la rampa.
	const int32 GradoCofre=Cercano.IsValid()?Cercano->Tipo%3:INDEX_NONE;
	const bool PuedeAbrir=GradoCofre!=INDEX_NONE && Claves[GradoCofre]>0;
	const bool Lleno=Carro && EnCarro>=ACarretillaJE::Capacidad;
	const bool Descarga=Carro && (!Lleva || Lleno) && EnCarro>0 && V->EnRampa();
	if(!Maquina)
	{
		if(Lleno && Lleva)
			Texto=Descarga ? (IdiomaJE::Ingles()?TEXT("[E] Unload cart + cargo"):TEXT("[E] Descargar vagón + carga"))
				: (IdiomaJE::Ingles()?TEXT("Cart full · [G] Drop cargo"):TEXT("Vagón lleno · [G] Soltar carga"));
		else if(Carro && Lleva) Texto=TEXT("[E] Guardar en el vagón");
		else if(Mango) Texto=TEXT("[E] Agarrar el mango");
		else if(Descarga) Texto=TEXT("[E] Descargar en la nave");
		else if(Carro && EnCarro>0) Texto=TEXT("[E] Retirar muestra");
		else if(Lleva) Texto=Rampa?TEXT("[E] Extraer"):TEXT("[E] Soltar");
		else
		{
			if(!PuedeAbrir && Mejor)
				Texto=JE_FORMATO("[E] Recoger %s · %d cr","[E] Pick up %s · %d cr",*IdiomaJE::Tr(Mejor->Nombre),Mejor->Valor);
			else if(!PuedeAbrir && Rampa) Texto=TEXT("[E] Subir a la nave");
			else if(Carro && !Cercano.IsValid()) Texto=TEXT("Sube al vagón para sentarte");
			if(GradoCofre!=INDEX_NONE)
			{
				const int32 I=GradoCofre;
				const bool Ingles=IdiomaJE::Ingles();
				const TCHAR* Grado=Ingles ? (I==2?TEXT("Epic"):I==1?TEXT("Rare"):TEXT("Common"))
					: (I==2?TEXT("épica"):I==1?TEXT("rara"):TEXT("común"));
				if(PuedeAbrir)
					Texto=JE_FORMATO("[E] Abrir · Llave %s ×%d","[E] Open · %s key ×%d",Grado,Claves[I]);
				else
					Texto=JE_FORMATO("Falta llave %s","%s key required",Grado)+(Texto.IsEmpty()?FString():TEXT("\n")+Texto);
			}
		}
	}
	// Desde atrás la capa oculta la carga. Conservar su identidad hasta descargarla.
	if(Lleva && !Maquina)
	{
		if(const auto* Muestra=K->CargaManual.Get())
		{
			if(const auto* F=BotinNahra::Buscar(Muestra->Nombre); F && F->Equipable() && K->Equipo)
				Texto+=Arquero && F->Id==7 ? TEXT("\nColmillo · Solo Filo") : K->Equipo->Posee(F->Id) ?
					TEXT("\nYa en el arsenal") : TEXT("\n[Y] Conservar y equipar");
			Texto+=FString::Printf(TEXT("\n%s · %d cr"),*IdiomaJE::Tr(Muestra->Nombre),Muestra->Valor);
		}
	}
	if(Texto.IsEmpty()) Texto=Mina->EstadoElevador(Cuerpo);
	if(!Texto.IsEmpty())
	{
		// Un recibo reciente ocupa la lista, pero la tecla se sigue viendo abajo.
		if(Hora>=Hasta) Ayuda=Texto;
		else AccionE=Texto;
	}
#if !UE_BUILD_SHIPPING
	if(Arquero && Hora>1 && FParse::Param(FCommandLine::Get(),TEXT("RedLlenoQA")) &&
		FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		if(FParse::Param(FCommandLine::Get(),TEXT("BotinEN"))) FOpcionesJE::Get().bIngles=true;
		if(PasoQA==0 && Mejor && Lleno){ Operar(Tomar,Mejor); PasoQA=1; }
		else if(PasoQA==1 && Hora>3 && Lleva)
		{
			UE_LOG(LogTemp,Display,TEXT("LLENO_QA manos=%d carro=%d descarga=%d"),K->ManosOcupadas(),EnCarro,Descarga);
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Lleno.png"),true,false);
			PasoQA=2;
		}
		else if(PasoQA==2 && Hora>4){ E=true; PasoQA=3; }
		else if(PasoQA==3 && Hora>6)
		{
			if(auto* J=Capitan())
				UE_LOG(LogTemp,Display,TEXT("LLENO_QA manos=%d carro=%d bodega=%d valores=%d,%d"),K->ManosOcupadas(),EnCarro,J->Bodega,J->PorVender.X,J->PorVender.Y);
			PasoQA=4;
		}
	}
	if(Arquero && Hora>2 && (Cercano.IsValid() || PasoQA==6) && !FParse::Param(FCommandLine::Get(),TEXT("RedGestoQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedBotinQA")) &&
		FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		const bool SinLlave=FParse::Param(FCommandLine::Get(),TEXT("SinLlaveQA"));
		if(PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up))
			UE_LOG(LogTemp,Display,TEXT("CRUCETA_QA recibida=1 usar=%d"),E);
		if(PasoQA==0 && (SinLlave || PuedeAbrir || FParse::Param(FCommandLine::Get(),TEXT("DosCofresQA"))))
		{
			UE_LOG(LogTemp,Display,TEXT("COFRE_AVISO antes=%s"),*IdiomaJE::Tr(Ayuda));
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/(SinLlave?TEXT("SinLlave.png"):TEXT("Llave.png")),true,false);
			PasoQA=1;
		}
		else if(Hora>3 && PasoQA==1)
		{
			if(FParse::Param(FCommandLine::Get(),TEXT("CrucetaQA")))
			{
				PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
					EKeys::Gamepad_DPad_Up,IE_Pressed,1.f,true,FPlatformTime::Cycles64()));
				PasoQA=6;
			}
			else
			{
				E=true;
				if(!SinLlave) Abrir(Cercano.Get()); // Duplicar la petición normal de E.
				PasoQA=2;
			}
		}
		else if(PasoQA==6 && Hora>3.2f)
		{
			PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
				EKeys::Gamepad_DPad_Up,IE_Released,0.f,true,FPlatformTime::Cycles64()));
			PasoQA=2;
		}
		else if(PasoQA==2 && Hora>4.f && FParse::Param(FCommandLine::Get(),TEXT("MuestraCofreQA")))
		{
			UE_LOG(LogTemp,Display,TEXT("MUESTRA_COFRE manos=%d rampa=%d zona=%d"),K->ManosOcupadas(),Rampa,ZonaRed);
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Tomada.png"),true,false);
			PasoQA=3;
		}
		else if(PasoQA==3 && Hora>4.55f && !Lleva && FParse::Param(FCommandLine::Get(),TEXT("SegundaEQA")))
		{
			UE_LOG(LogTemp,Display,TEXT("SIGUIENTE_QA accion=%s muestra=%d"),*Ayuda,Mejor!=nullptr);
			E=true;
			PasoQA=5;
		}
		else if(((PasoQA==3 && Hora>5.f) || (PasoQA==5 && Hora>5.5f)) && Lleva && Rampa && FParse::Param(FCommandLine::Get(),TEXT("MuestraCofreQA")))
		{
			if(PasoQA==5)
			{
				UE_LOG(LogTemp,Display,TEXT("SIGUIENTE_QA manos=%d rampa=%d"),K->ManosOcupadas(),Rampa);
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("SegundaE.png"),true,false);
			}
			E=true;
			PasoQA=4;
		}
	}
#endif
	if(E)
	{
		if(Maquina) Operar(Mecanismo,nullptr);
		else if(Carro && Lleva)
		{
			if(Descarga) Operar(Extraer,nullptr);
			else if(!Lleno) Operar(Guardar,nullptr);
		}
		else if(Mango) V->Agarrar(Cuerpo);
		else if(Descarga) Operar(Extraer,nullptr);
		else if(Carro && EnCarro>0) Operar(Retirar,nullptr);
		else if(Lleva) Operar(Rampa?Extraer:Dejar,nullptr);
		else if(PuedeAbrir) Abrir(Cercano.Get());
		else if(Mejor) Operar(Tomar,Mejor);
		else if(Rampa) Cruzar(0,false);
	}
	else if(MandoJE::Pulso(PC,EKeys::G,EKeys::Gamepad_DPad_Down)) Operar(Lleva?Dejar:Retirar,nullptr);
	else if(PC->WasInputKeyJustPressed(EKeys::X)) Operar(Extraer,nullptr);
}

APartidaVeta::APartidaVeta()
{
	static ConstructorHelpers::FClassFinder<AGameModeBase> Plantilla(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonGameMode"));
	if(Plantilla.Succeeded())
	{
		auto* M=Plantilla.Class->GetDefaultObject<AGameModeBase>();
		DefaultPawnClass=M->DefaultPawnClass;
		PlayerControllerClass=M->PlayerControllerClass;
	}
}
void APartidaVeta::InitGame(const FString& Mapa,const FString& Opciones,FString& Error)
{
	Super::InitGame(Mapa,Opciones,Error);
	// Antes de que aparezcan los enemigos. Sin opcion vale la ultima elegida en este equipo.
	const FString D=UGameplayStatics::ParseOption(Opciones,TEXT("Dificultad"));
	DificultadJE::FijarSala(D.IsNumeric()?FMath::Clamp(FCString::Atoi(*D),0,DificultadJE::Total()-1):DificultadJE::Elegida());
}
void AExploradorVeta::AlSaberDificultad()
{
	if(DificultadRed<DificultadJE::Total()) DificultadJE::FijarSala(DificultadRed);
}
void APartidaVeta::PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage)
{
	Super::PreLogin(Options,Address,UniqueId,ErrorMessage);
	FString Clave;
	if(!FParse::Value(FCommandLine::Get(),TEXT("ClaveVeta="),Clave) || Clave.Len()<8 ||
		UGameplayStatics::ParseOption(Options,TEXT("Clave"))!=Clave) ErrorMessage=TEXT("Clave incorrecta");
	else if(GetNumPlayers()>=2) ErrorMessage=TEXT("Partida llena");
}
FString APartidaVeta::InitNewPlayer(APlayerController* PC,const FUniqueNetIdRepl& Id,const FString& Options,const FString& Portal)
{
	const FString Error=Super::InitNewPlayer(PC,Id,Options,Portal);
	if(!Error.IsEmpty() || !PC) return Error;
	FString Alias;
	for(const TCHAR C:UGameplayStatics::ParseOption(Options,TEXT("Piloto")))
	{
		if(FChar::IsAlnum(C) || C=='_' || C=='-') Alias.AppendChar(C);
		if(Alias.Len()>=16) break;
	}
	const FString Clase=UGameplayStatics::ParseOption(Options,TEXT("ClaseVeta"));
	const uint8 Cual=Clase.IsEmpty() ? (PC->IsLocalController() ? 0 : 1) : Clase==TEXT("Archer") ? 1 : Clase==TEXT("Vado") ? 2 : Clase==TEXT("Brasa") ? 3 : Clase==TEXT("Giro") ? 4 : 0;
	Selecciones.Add(PC,Cual);
	if(Alias.IsEmpty()) Alias=AExploradorVeta::NombreClase(Cual);
	ChangeName(PC,Alias,false);
	return Error;
}
void APartidaVeta::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	if(NewPlayer->IsLocalController() && FParse::Param(FCommandLine::Get(),TEXT("VetaEOS")))
		GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this,[this](){InternetVeta::Copiar(GetWorld());}));
	if(GetNumPlayers()>2){GameSession->KickPlayer(NewPlayer,FText::FromString(TEXT("Partida llena"))); return;}
	FActorSpawnParameters Datos;
	Datos.Owner=NewPlayer;
	auto* E=GetWorld()->SpawnActor<AExploradorVeta>(Datos);
	E->EsInvitado=!NewPlayer->IsLocalController();
	E->Papel=E->EsInvitado ? 1 : 0;
	Selecciones.RemoveAndCopyValue(NewPlayer,E->Papel);
	E->Arquero=E->Papel==1;
	if(auto* Meta=IConsoleManager::Get().FindConsoleVariable(TEXT("je.CuotaInicial")))
		E->MetaCuota=FMath::Clamp(Meta->GetInt(),1,1000000);
	E->DificultadRed=uint8(DificultadJE::Indice());
	E->AbrirCuentas();
	UE_LOG(LogTemp,Display,TEXT("RED_VETA entrada=%d remoto=%d"),GetNumPlayers(),E->EsInvitado);
}
void APartidaVeta::Logout(AController* Exiting)
{
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
		if(It->GetOwner()==Exiting) It->Destroy();
	Super::Logout(Exiting);
}
AExploradorVeta::AExploradorVeta()
{
	bReplicates=true;
	bAlwaysRelevant=true;
	PrimaryActorTick.bCanEverTick=true;
	SetNetUpdateFrequency(30);
}
void AExploradorVeta::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AExploradorVeta,Cuerpo);
	DOREPLIFETIME(AExploradorVeta,Claves);
	DOREPLIFETIME(AExploradorVeta,EsInvitado);
	DOREPLIFETIME(AExploradorVeta,Arquero);
	DOREPLIFETIME(AExploradorVeta,Papel);
	DOREPLIFETIME(AExploradorVeta,PuertasVado);
	DOREPLIFETIME(AExploradorVeta,VorticeGiro);
	DOREPLIFETIME(AExploradorVeta,FondoGiro);
	DOREPLIFETIME(AExploradorVeta,Brasa);
	DOREPLIFETIME(AExploradorVeta,Latido);
	DOREPLIFETIME_CONDITION(AExploradorVeta,EsperasVado,COND_OwnerOnly);
	DOREPLIFETIME(AExploradorVeta,Salud);
	DOREPLIFETIME(AExploradorVeta,SaludMaxima);
	DOREPLIFETIME(AExploradorVeta,EnRampaInicial);
	DOREPLIFETIME(AExploradorVeta,ZonaRed);
	DOREPLIFETIME(AExploradorVeta,EnPuerto);
	DOREPLIFETIME(AExploradorVeta,PlanetaRed);
	DOREPLIFETIME(AExploradorVeta,PacificoPatrulla);
	DOREPLIFETIME(AExploradorVeta,DificultadRed);
	DOREPLIFETIME(AExploradorVeta,PeligrosVeta);
	DOREPLIFETIME(AExploradorVeta,SegundosViaje);
	DOREPLIFETIME(AExploradorVeta,Ranura);
	DOREPLIFETIME(AExploradorVeta,EstadoArchivo);
	DOREPLIFETIME(AExploradorVeta,Creditos);
	DOREPLIFETIME(AExploradorVeta,Aportes);
	DOREPLIFETIME(AExploradorVeta,PorVender);
	DOREPLIFETIME(AExploradorVeta,Hongos);
	DOREPLIFETIME(AExploradorVeta,Huevos);
	DOREPLIFETIME(AExploradorVeta,Brasas);
	DOREPLIFETIME(AExploradorVeta,TurnoCocina);
	DOREPLIFETIME(AExploradorVeta,Servidos);
	DOREPLIFETIME(AExploradorVeta,bCocinaInvitado);
	DOREPLIFETIME(AExploradorVeta,FilaPedidos);
	DOREPLIFETIME(AExploradorVeta,Receta);
	DOREPLIFETIME(AExploradorVeta,FaseCocina);
	DOREPLIFETIME(AExploradorVeta,SegundosCocina);
	DOREPLIFETIME(AExploradorVeta,AutosRed);
	DOREPLIFETIME(AExploradorVeta,VisitasRed);
	DOREPLIFETIME(AExploradorVeta,MejorasEquipo);
	DOREPLIFETIME(AExploradorVeta,MetaCuota);
	DOREPLIFETIME(AExploradorVeta,RondaAporte);
	DOREPLIFETIME(AExploradorVeta,Bodega);
	DOREPLIFETIME(AExploradorVeta,ValorBodega);
	DOREPLIFETIME(AExploradorVeta,EnCarro);
	DOREPLIFETIME(AExploradorVeta,Maquinas);
	DOREPLIFETIME(AExploradorVeta,CentroIris);
	DOREPLIFETIME(AExploradorVeta,IrisListo);
	DOREPLIFETIME(AExploradorVeta,VentajasLab);
	DOREPLIFETIME(AExploradorVeta,RitmoLab);
	DOREPLIFETIME(AExploradorVeta,QuietosLab);
	DOREPLIFETIME(AExploradorVeta,SinNuevosLab);
	DOREPLIFETIME(AExploradorVeta,Bajas);
	DOREPLIFETIME(AExploradorVeta,Acciones);
	DOREPLIFETIME(AExploradorVeta,GestoRed);
	DOREPLIFETIME(AExploradorVeta,CirculoRed);
	DOREPLIFETIME(AExploradorVeta,PosturaRed);
	DOREPLIFETIME(AExploradorVeta,ComboRed);
	DOREPLIFETIME(AExploradorVeta,ArsenalNahra);
	DOREPLIFETIME(AExploradorVeta,AccionArco);
	DOREPLIFETIME(AExploradorVeta,FuerteRed);
	DOREPLIFETIME(AExploradorVeta,Montado);
	DOREPLIFETIME(AExploradorVeta,Conduce);
	DOREPLIFETIME(AExploradorVeta,UbicacionFilo);
	DOREPLIFETIME(AExploradorVeta,RelojEquipo);
	DOREPLIFETIME_CONDITION(AExploradorVeta,Impactos,COND_OwnerOnly);
	DOREPLIFETIME(AExploradorVeta,ViasActivas);
	DOREPLIFETIME(AExploradorVeta,CarroPos);
	DOREPLIFETIME(AExploradorVeta,CarroYaw);
	DOREPLIFETIME(AExploradorVeta,CarroRodaje);
}
void AExploradorVeta::SolicitarGesto_Implementation(uint8 Id)
{
	if(Id>5 || !IsValid(Cuerpo)) return;
	GestoRed=Id;
	ForceNetUpdate();
}

void AExploradorVeta::Enviar_Implementation(uint8 Pulsos,bool Interfaz)
{
	// Brasa invitado: su PC ya arranco. Fiarse desde que llega la tecla evita devolverlo atras en los primeros pasos.
	if(const uint8 Nuevas=Pulsos&~Acciones; Papel==3 && !Interfaz && (Nuevas&36) && IsValid(Cuerpo))
		if(const auto* K=Cuerpo->FindComponentByClass<UKitFilo>(); K && !K->EstaMuerto() && !K->ControlBloqueado())
		{
			const bool Aire=Cuerpo->GetCharacterMovement()->IsFalling();
			if(((Nuevas&32) && !Aire && K->CdEsquivar<.2f) || ((Nuevas&4) && Aire && K->CdPicada<.2f)) Holgar(.4f,true);
		}
	InterfazRemota=Interfaz;
	// Giro adelanta el tramo al pulsar. Sus primeros pasos pueden llegar antes de que aqui se atienda la tecla: sin esto lo devolvian atras.
	if(Papel==4 && !Interfaz && (Pulsos&~Acciones&(1|4|8|16|32))) Confiar();
	Acciones=Interfaz ? (Arquero ? Pulsos&32 : 0) : Pulsos;
	// Si pulsa y suelta dentro de un mismo cuadro del anfitrion, la pulsacion no se pierde. El 32 de Archer y el 128 son estados.
	Pulsadas=Interfaz ? 0 : Pulsadas|(Pulsos&(Arquero ? 0x1f : 0x3f));
	Ultimo=GetWorld()->GetTimeSeconds();
}
// Una entrada rechazada por enfriamiento nunca debe animar al compañero.
// El movimiento, la invulnerabilidad y el daño quedan en el servidor.
void AExploradorVeta::VerBlink_Implementation(FVector_NetQuantize Inicio,FVector_NetQuantize Fin)
{
	// El anfitrión y el dueño ya lo han visto al hacerlo.
	if(HasAuthority() || !IsValid(Cuerpo) || Cuerpo->IsLocallyControlled() || Salud<=0) return;
	if(auto* K=Cuerpo->FindComponentByClass<UKitFilo>()) K->EfectosBlink(Inicio,Fin);
}

void AExploradorVeta::VerDesplazamiento_Implementation(bool Esquiva,bool ConBlanco,FVector_NetQuantize Inicio,FVector_NetQuantize Fin)
{
	if(!IsValid(Cuerpo) || !EsFilo()) return;
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	if(!K) return;
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("RedPasoQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		UE_LOG(LogTemp,Display,TEXT("PASO_RED servidor=%d esquiva=%d blanco=%d cd=%.2f"),HasAuthority(),Esquiva,ConBlanco,K->CdPaso);
		if(!HasAuthority())
		{
			const FString Ruta=FPaths::ProjectSavedDir()/(Esquiva?TEXT("Rodar.png"):ConBlanco?TEXT("Salto.png"):TEXT("Paso.png"));
			FTimerHandle Foto;
			GetWorld()->GetTimerManager().SetTimer(Foto,[Ruta](){FScreenshotRequest::RequestScreenshot(Ruta,true,false);},.125f,false);
		}
	}
#endif
	if(HasAuthority() || Salud<=0) return;
	if(Esquiva)
	{
		// El invitado ya empezó su propio dash al pulsar. Repetirlo al llegar el aviso lo reiniciaba a mitad de camino.
		if(!Cuerpo->IsLocallyControlled())
			K->TocarMontaje(K->AMDash,1.f,UKitFilo::SeccionRumbo(Cuerpo->GetActorRotation().Yaw,(Fin-Inicio).Rotation().Yaw));
		AudioJE::Mundo(Cuerpo,TEXT("Jugador_Esquiva"),Inicio,.58f);
		AEfectoNiebla::Crear(GetWorld(),Inicio-FVector(0,0,75),.5f,.5f,6);
		return;
	}
	AudioJE::Mundo(Cuerpo,TEXT("Filo_Salida"),Inicio,ConBlanco?.65f:.6f);
	if(!ConBlanco)
	{
		K->TocarAnim(K->AnimPaso,1.38f,.055f,.14f);
		AEfectoNiebla::Crear(GetWorld(),Inicio,.78f,.38f,6);
		for(int I=1;I<=3;++I)
			K->Despues(I*.055f,[Kit=TWeakObjectPtr<UKitFilo>(K)](){
				if(Kit.IsValid() && !Kit->EstaMuerto())
					if(auto* Ch=Kit->Personaje()) AEfectoNiebla::Crear(Ch->GetWorld(),Ch->GetActorLocation()-FVector(0,0,26),.42f,.25f,3);
			});
		return;
	}
	AEfectoNiebla::Crear(GetWorld(),Inicio,1.15f,1.f,12);
	AEfectoNiebla::EstelaPaso(GetWorld(),Inicio,Fin);
	AudioJE::Mundo(Cuerpo,TEXT("Filo_Llegada"),Fin,.65f);
	AEfectoNiebla::Crear(GetWorld(),Fin,1.f,.85f,10);
	K->CortePasoVisual(1.32f);
}

float AExploradorVeta::HoraServidor() const
{
	return GetWorld()->GetTimeSeconds()+(HasAuthority() ? 0.f : DesfaseHora);
}

void AExploradorVeta::VerLatido()
{
	// El pulso que menos tardo es el mas fiel: sube al instante y baja despacio.
	const float D=Latido-GetWorld()->GetTimeSeconds();
	DesfaseHora=!Latidos || D>DesfaseHora ? D : FMath::Lerp(DesfaseHora,D,.03f);
	++Latidos;
}

void AExploradorVeta::VerVado_Implementation(const TArray<FTrazoVado>& Trazos)
{
	if(HasAuthority() || !Iniciado || !IsValid(Cuerpo)) return;
	if(auto* K=Cuerpo->FindComponentByClass<UKitFilo>()) K->VerTrazosVado(Trazos);
}

void AExploradorVeta::LlevarVado_Implementation(FVector_NetQuantize10 Destino,FVector_NetQuantize10 Suelo,bool Caida,uint8 Salto,float Giro)
{
	if(HasAuthority()) return;
	if(auto* K=IsValid(Cuerpo) ? Cuerpo->FindComponentByClass<UKitFilo>() : nullptr) K->LlevadoVado(Destino,Suelo,Caida,Giro);
	LlegoVado(Salto);
}

void AExploradorVeta::LlegoVado_Implementation(uint8 Salto)
{
	if(!EsperaSalto || Salto!=SaltoVado) return;
	EsperaSalto=false;
	Holgar(.4f,true);
	FinCruce=GetWorld()->GetTimeSeconds()+.4f;
}

void AExploradorVeta::Trasladar(const FVector& Destino,const FVector& Suelo,bool Caida,float Giro)
{
	++SaltoVado;
	EsperaSalto=true;
	// Hasta que avise que llego, sus pasos son de antes del salto: ni se corrigen ni se creen.
	Holgar(1.5f,false);
	LlevarVado(Destino,Suelo,Caida,SaltoVado,Giro);
}

void AExploradorVeta::Holgar(float Segundos,bool Creer)
{
	auto* M=IsValid(Cuerpo) ? Cuerpo->GetCharacterMovement() : nullptr;
	if(!M || !HasAuthority()) return;
	FinHolgura=FMath::Max(FinHolgura*(Creer && !EsperaSalto ? 0.f : 1.f),GetWorld()->GetTimeSeconds()+Segundos);
	M->bIgnoreClientMovementErrorChecksAndCorrection=true;
	M->bServerAcceptClientAuthoritativePosition=Creer && !EsperaSalto;
}

void AExploradorVeta::Desconfiar()
{
	if(FinHolgura<=0) return;
	FinHolgura=0;
	EsperaSalto=false;
	if(auto* M=IsValid(Cuerpo) ? Cuerpo->GetCharacterMovement() : nullptr)
		M->bIgnoreClientMovementErrorChecksAndCorrection=M->bServerAcceptClientAuthoritativePosition=false;
}

void AExploradorVeta::Confiar()
{
	const float Ahora=GetWorld()->GetTimeSeconds();
	if(!EsperaSalto && Ahora>SinConfiar && FinHolgura<Ahora+.2f) Holgar(.4f,true);
}

void AExploradorVeta::Trasladado()
{
	Desconfiar();
	SinConfiar=GetWorld()->GetTimeSeconds()+1.f;
}

void AExploradorVeta::VerBloqueo_Implementation(bool Perfecta,FVector_NetQuantize Enemigo)
{
	if(HasAuthority() || !IsValid(Cuerpo) || !EsFilo() || Salud<=0) return;
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	if(!K) return;
	const FVector Choque=K->PuntoDeGuardia();
	K->ChispasGuardia(Choque);
	if(Perfecta)
	{
		// La notificación puede llegar antes que la actualización de la postura.
		FinRespuestaVisual=GetWorld()->GetTimeSeconds()+.30;
		K->CorteRespuesta(Enemigo+FVector(0,0,100),(Enemigo-Cuerpo->GetActorLocation()).Rotation().Yaw);
	}
	if(K->Combate && K->Combate->Arma)
	{
		const auto& Sonidos=K->Combate->Arma->Sonidos;
		K->Combate->Sonar(Perfecta ? Sonidos.Parry : Sonidos.Bloqueo,Choque);
	}
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("RedParryQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		UE_LOG(LogTemp,Display,TEXT("PARRY_RED cliente perfecta=%d defensa=%d combate=%d"),Perfecta,K->EnGuardia(),K->Combate && K->Combate->Atacando());
		FTimerHandle Foto;
		GetWorld()->GetTimerManager().SetTimer(Foto,[Perfecta](){
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/(Perfecta?TEXT("Parry.png"):TEXT("Bloqueo.png")),true,false);
		},.11f,false);
	}
#endif
}

void AExploradorVeta::PedirBocina_Implementation()
{
	if(!IsValid(Cuerpo) || !Mina.IsValid() || ZonaRed!=0) return;
	auto* V=Suelo()->Carretilla.Get();
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	// TocarBocina comprueba ocupante y espera, y ya reproduce el sonido en el anfitrión.
	if(V && K && !K->EstaMuerto() && V->TocarBocina(Cuerpo))
		OirBocina(Cuerpo->GetActorLocation());
}

void AExploradorVeta::OirBocina_Implementation(FVector_NetQuantize Punto)
{
	if(!HasAuthority()) AudioJE::Mundo(this,TEXT("Via_Bocina"),Punto,.23f);
}

void AExploradorVeta::AvisarBajadaBloqueada_Implementation()
{
	if(!IsValid(Cuerpo)) return;
	const float Ahora=GetWorld()->GetTimeSeconds();
	// Bajar ya reproduce el freno en el anfitrión.
	if(!HasAuthority() && Ahora>=HastaBajadaBloqueada)
		AudioJE::Local(Cuerpo,TEXT("Via_Freno"),.28f);
	HastaBajadaBloqueada=Ahora+1.8f;
}

void AExploradorVeta::AlternarAsiento_Implementation()
{
	const float T=GetWorld()->GetTimeSeconds();
	if(T-Uso<.35f || !Cuerpo || !Mina.IsValid()) return;
	Uso=T;
	if(auto* V=Suelo()->Carretilla.Get())
	{
		if(V->Lleva(Cuerpo))
		{
#if !UE_BUILD_SHIPPING
			// PRUEBA: bloquear solo el barrido de la primera bajada, sin persistir geometría.
			UBoxComponent* Tope=nullptr;
			if(!PruebaBajo && FParse::Param(FCommandLine::Get(),TEXT("SalidaCarroQA")) &&
				FParse::Param(FCommandLine::Get(),TEXT("RedCarroQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) &&
				FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
			{
				PruebaBajo=true;
				Tope=NewObject<UBoxComponent>(this);
				Tope->InitBoxExtent(FVector(290,290,55));
				Tope->SetWorldLocation(V->GetActorLocation()+FVector(0,0,120));
				Tope->SetGenerateOverlapEvents(false);
				Tope->SetCollisionProfileName(TEXT("BlockAllDynamic"));
				Tope->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
				Tope->RegisterComponent();
			}
#endif
			const bool Bajo=V->Bajar();
			if(!Bajo) AvisarBajadaBloqueada();
#if !UE_BUILD_SHIPPING
			if(Tope) Tope->DestroyComponent();
			if(FParse::Param(FCommandLine::Get(),TEXT("SalidaCarroQA")))
				UE_LOG(LogTemp,Display,TEXT("BAJADA_QA tope=%d bajo=%d"),Tope!=nullptr,Bajo);
#endif
		}
		else if(auto* K=Cuerpo->FindComponentByClass<UKitFilo>(); K && !K->EstaMuerto() && !K->ManosOcupadas()) V->Montar(Cuerpo);
	}
}


void AExploradorVeta::Premiar_Implementation(const FString& Id)
{
	if(!Cuerpo) return;
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	auto* R=ULibreriaPartidaJE::Buscar(Id);
#if JE_PANEL_PRUEBAS
	for(int J=0;!R && J<UComponenteEquipoJE::TotalVeta;++J)
		if(auto* Pieza=UComponenteEquipoJE::PiezaVeta(J); Pieza && Pieza->GetName()==Id) R=Pieza;
#endif
	if(!K || !K->DatosPartida() || !R) return;
	if(!HasAuthority() && !K->DatosPartida()->Ganar(R)) return;
	// AlGanar ya presenta el premio. La guía debe seguir mostrando la acción real de E.
	ProximaBusqueda=0;
#if !UE_BUILD_SHIPPING
	UltimoPremioQA=R->Nombre.ToString();
#endif
}
void AExploradorVeta::RecibirEquipo_Implementation(int32 Id)
{
	if(!HasAuthority() && Cuerpo)
		if(auto* E=Cuerpo->FindComponentByClass<UComponenteEquipoJE>())
		{
			E->ObtenerVeta(Id);
#if !UE_BUILD_SHIPPING
			if(FParse::Param(FCommandLine::Get(),TEXT("RedBotinQA")))
				UE_LOG(LogTemp,Display,TEXT("RED_EQUIPO id=%d posee=%d"),Id,E->Posee(Id));
#endif
		}
}

void AExploradorVeta::Abrir_Implementation(ABotinRedVeta* B)
{
	if(!IsValid(B) || B->Tipo<3 || B->Tipo>=6 || !B->Alcance(Cuerpo)) return;
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	const int32 I=B->Tipo%3;
	if(!K || K->EstaMuerto() || K->bPasajero || K->bEmpujaCarga || Claves[I]<=0 || !K->DatosPartida()) return;
	auto* R=K->DatosPartida()->ElegirAlAzar();
#if !UE_BUILD_SHIPPING
	const TCHAR* Args=FCommandLine::Get();
	if(FParse::Param(Args,TEXT("RedQA")) && FParse::Param(Args,TEXT("RedBotinQA")) &&
		FParse::Param(Args,TEXT("MicelioQA")) && FString(Args).Contains(TEXT("-UserDir=")))
	{
		R=ULibreriaPartidaJE::Buscar(TEXT("Veta_Micelio"));
	}
#endif
	if(!R || !K->DatosPartida()->Ganar(R)) return;
	IniciarMarcha();
	--Claves[I];
	B->Tipo+=3;
	B->Mostrar();
	B->ForceNetUpdate();
	Premiar(R->GetName());
	if(B->IdEquipo!=INDEX_NONE && K->Equipo && K->Equipo->ObtenerVeta(B->IdEquipo))
		RecibirEquipo(B->IdEquipo);
	int32 Premios=1;
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
	{
		if(*It==this || !It->Cuerpo) continue;
		auto* Otro=It->Cuerpo->FindComponentByClass<UKitFilo>();
		if(!Otro || Otro->EstaMuerto() || !Otro->DatosPartida()) continue;
		auto* Extra=Otro->DatosPartida()->ElegirAlAzar();
		if(Extra && Otro->DatosPartida()->Ganar(Extra)){ It->Premiar(Extra->GetName()); ++Premios; }
	}
	UE_LOG(LogTemp,Display,TEXT("RED_COFRE archer=%d grado=%d quedan=%d premios=%d"),Arquero,I,Claves[I],Premios);
}
void AExploradorVeta::Botin(float Hora,bool Local,UKitFilo* K,APlayerController* PC)
{
	if(!Local && !HasAuthority()) return;
	if(K->EstaMuerto())
	{
		if(HasAuthority()) Claves=FIntVector::ZeroValue;
		Ayuda.Reset();
		return;
	}
	// El servidor puede abrir el cofre entre dos búsquedas locales.
	if(Hora<ProximaBusqueda && !(Local && Cercano.IsValid() && Cercano->Tipo>=6)) return;
	ProximaBusqueda=Hora+.09f;
	Cercano=nullptr;
	if(Local) Ayuda=Hora<Hasta ? Aviso : FString();
	const bool PuedeInteractuar=!K->bPasajero && !K->bEmpujaCarga;
	if(!PuedeInteractuar && !Local) return;
	ABotinRedVeta* PorGrado[3]={};
	int32 Abiertos=0,Total=0;
	for(TActorIterator<ABotinRedVeta> It(GetWorld());It;++It)
	{
#if !UE_BUILD_SHIPPING
		// Ensayo del encargo de rescate: el anfitrión da por abiertos los cofres a los 20 s.
		if(HasAuthority() && Local && Hora>20 && It->Tipo>=3 && It->Tipo<6 && FParse::Param(FCommandLine::Get(),TEXT("RescateQA"))
			&& FParse::Param(FCommandLine::Get(),TEXT("RedQA"))) It->Tipo+=3;
#endif
		if(It->Tipo>=3) ++Total;
		if(It->Tipo>=6){++Abiertos;continue;}
		if(!PuedeInteractuar || !It->Alcance(Cuerpo)) continue;
		if(It->Tipo<3)
		{
			if(!HasAuthority()) continue;
			++Claves[It->Tipo];
			UE_LOG(LogTemp,Display,TEXT("RED_LLAVE archer=%d grado=%d"),Arquero,It->Tipo);
			It->Destroy();
		}
		else if(Local)
		{
			auto*& Mejor=PorGrado[It->Tipo%3];
			if(!Mejor || It->GetDistanceTo(Cuerpo)<Mejor->GetDistanceTo(Cuerpo)) Mejor=*It;
		}
	}
	if(!Local) return;
	CofresAbiertos=Abiertos;
	CofresTotales=Total;
	// El encargo de rescate se reparte a partes iguales. Solo lo abona el anfitrión, una vez por viaje.
	if(HasAuthority() && !EsInvitado)
	{
		if(Abiertos==0) bRescatePagado=false;
		else if(!bRescatePagado && Total>0 && Abiertos>=FMath::Min(3,Total))
		{
			bRescatePagado=true;
			Creditos+=FIntPoint(APlanetaMinas::PagoRescate/2,APlanetaMinas::PagoRescate/2);
			UE_LOG(LogTemp,Display,TEXT("RESCATE_RED saldos=%d,%d"),Creditos.X,Creditos.Y);
		}
	}
	// Elegir después de recoger llaves para que el orden de actores no importe.
	// A igualdad de compatibilidad se conserva el más cercano.
	bool ConLlave=false;
	for(auto* B:PorGrado)
	{
		if(!B) continue;
		const bool Compatible=Claves[B->Tipo%3]>0;
		if(!Cercano.IsValid() || (Compatible && !ConLlave) ||
			(Compatible==ConLlave && B->GetDistanceTo(Cuerpo)<Cercano->GetDistanceTo(Cuerpo)))
		{
			Cercano=B;
			ConLlave=Compatible;
		}
	}
	if(!PuedeInteractuar) return;
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("RedBotinQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		if(Arquero && FParse::Param(FCommandLine::Get(),TEXT("BotinEN"))) FOpcionesJE::Get().bIngles=true;
		if(Hora>5 && !PruebaBajo)
		{
			UE_LOG(LogTemp,Display,TEXT("COFRE_AVISO despues=%s"),*Ayuda);
			UE_LOG(LogTemp,Display,TEXT("RED_BOTIN archer=%d abiertos=%d total=%d saldo=%d premio=%s"),Arquero,Abiertos,Total,Claves.X,*UltimoPremioQA);
			PruebaBajo=true;
		}
	}
#endif
}

#if !UE_BUILD_SHIPPING
void AExploradorVeta::ProbarRuta(float Hora)
{
	using namespace Patrulla;
	auto* J=Capitan();
	if(!J || !Puerto.IsValid() || !Puerto->Base.IsValid() || Hora<Siguiente) return;
	auto* Base=Puerto->Base.Get();
	if(!Arquero && !PasoQA)
	{
		Creditos.X=260;
		if(Ranura && !Revision){Existencias.X=Bodega=1;PorVender.X=ValorBodega=35;}
		PasoQA=1;
	}
	if(!Etapa && J->PorVender.Y!=70) return;
	auto Situar=[&](FVector Pos,float Yaw)
	{
		if(Arquero) return;
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->Cuerpo)
		{
			const FVector Lugar=Pos+FVector(0,It->Arquero?-85:85,104);
			It->Cuerpo->TeleportTo(Lugar,FRotator(0,Yaw,0));
			if(auto* PC=Cast<APlayerController>(It->GetOwner())) PC->ClientSetRotation(FRotator(-10,Yaw,0));
		}
	};
	float EsperaQA=.85f;
	switch(Etapa)
	{
	case 0: if(Arquero) Operar(Vender,nullptr); else Cruzar(0,false); break;
	case 1:
		if(!Arquero)
		{
			Cuerpo->TeleportTo(Base->PosicionConsolaCentral()+FVector(-210,85,100),FRotator::ZeroRotator);
			if(FParse::Param(FCommandLine::Get(),TEXT("CaidoQA")))
			{
				// El compañero cae en la mina: la nave despega igual y él reaparece a bordo.
				for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
				{
					auto* C=It->EsInvitado && It->Cuerpo ? It->Cuerpo->FindComponentByClass<UKitFilo>() : nullptr;
					if(!C) continue;
					const bool Antes=TodosDentro();
					C->Morir();
					It->Salud=0;
					UE_LOG(LogTemp,Display,TEXT("CAIDO_QA vivo_bloquea=%d caido_libera=%d"),!Antes,TodosDentro());
				}
				Cruzar(1,true);
				FTimerHandle Fin;
				GetWorldTimerManager().SetTimer(Fin,FTimerDelegate::CreateWeakLambda(this,[this](){
					for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->EsInvitado && It->Cuerpo)
						UE_LOG(LogTemp,Display,TEXT("CAIDO_QA puerto=%d zona=%d salud=%.0f distancia=%.0f"),EnPuerto,It->ZonaRed,It->Salud,
							FVector::Dist(It->Cuerpo->GetActorLocation(),Puerto->Base->PuntoLlegada()));
				}),12.f,false);
				Siguiente=Hora+1000;
				return;
			}
			Cruzar(1,true);
			UE_LOG(LogTemp,Display,TEXT("PUERTO_ESPERA bloqueo=%d"),!SegundosViaje && !TodosDentro());
			// La prueba de carga empieza junto al vagón. Acercar al invitado antes de probar la puerta.
			if(HasAuthority() && Mina.IsValid())
			{
				for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
				{
					if(!It->Arquero || !It->Cuerpo) continue;
					const bool InvitadoEnRampa=It->Cuerpo->TeleportTo(Mina->PosicionRampa()+FVector(155,-125,115),Mina->GiroLlegada());
					UE_LOG(LogTemp,Display,TEXT("PUERTO_RAMPA_QA acceso=%d"),InvitadoEnRampa);
				}
			}
		}
		break;
	case 2: if(Arquero) Cruzar(0,false);break;
	case 3: if(!Arquero) Cruzar(1,true); EsperaQA=3.6f;break;
	case 4: Situar(Base->PosicionEscotilla()+FVector(175,0,0),180);break;
	case 5: Cruzar(1,false);break;
	case 6: Situar(Puerto->PosicionVentas()-Puerto->GetActorForwardVector()*208,0);break;
	case 7: if(Arquero) Operar(VenderTodo,nullptr);break;
	case 8:
		if(Arquero)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("VentaInvitado.png"),true,false);
			Operar(VenderTodo,nullptr);
		}
		break;
	case 9: if(Arquero) SolicitarAporte(Cincuenta);break;
	case 10: if(Arquero) SolicitarAporte(Diez);break;
	case 11: if(!Arquero) SolicitarAporte(Completar);break;
	case 12:
		// Simula en el invitado un pago enviado antes de cerrar la primera cuota.
		if(Arquero && FParse::Param(FCommandLine::Get(),TEXT("AporteTardioQA"))) Operar(Completar,nullptr,0);
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Ventas.png"),true,false); EsperaQA=1.6f;break;
	case 13:
		if(FParse::Param(FCommandLine::Get(),TEXT("ReingresoPuertoQA")))
		{
			if(Arquero) GEngine->Exec(GetWorld(),TEXT("quit"));
			Etapa=20; // El anfitrión permanece en la tienda hasta que vuelva el invitado.
			return;
		}
		Situar(Puerto->LlegadaDesdeNave().GetLocation()-FVector(0,0,100),0);
		break;
	case 14: Cruzar(2,false);break;
	case 15: Situar(Base->PosicionConsolaCentral()+FVector(-210,0,0),0);break;
	case 16: if(Arquero) Cruzar(1,true); EsperaQA=3.6f;break;
	case 17: Situar(Base->PosicionEscotilla()+FVector(175,0,0),180);break;
	case 18: Cruzar(1,false);break;
	default: return;
	}
	UE_LOG(LogTemp,Display,TEXT("PUERTO_QA fase=%d zona=%d puerto=%d caja=%d pos=%s"),Etapa,ZonaRed,J->EnPuerto,EnCaja(),*Cuerpo->GetActorLocation().ToString());
	++Etapa;
	Siguiente=Hora+EsperaQA;
}
#endif

void AExploradorVeta::AvisarVeneno_Implementation(float Perdida)
{
	if(!IsValid(Cuerpo) || !Cuerpo->IsLocallyControlled()) return;
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	if(!K || K->EstaMuerto()) return;
	K->MostrarVeneno(Perdida);
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("RedVenenoQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		UE_LOG(LogTemp,Display,TEXT("TOXINA_QA dosis=%.2f"),K->DosisReciente());
		// Dejar que se refresquen tanto la lista de efectos como la salud replicada.
		FTimerHandle Toma;
		GetWorld()->GetTimerManager().SetTimer(Toma,[](){
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("DosisRed.png"),true,false);
		},.35f,false);
	}
#endif
}

// Comparar las dos muestras del servidor. Los atributos locales pueden
// haberse actualizado antes de recibir Salud y el aviso visual puede perderse.
void AExploradorVeta::AlCambiarSalud(float AnteriorSalud)
{
	if(Salud>=AnteriorSalud || !IsValid(Cuerpo) || !Cuerpo->IsLocallyControlled()) return;
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	if(!K) return;
	if(K->GestoActual.IsValid()) K->MostrarGesto(Cuerpo->GetMesh()->GetAnimInstance(),0);
	auto* PC=Cast<APlayerController>(Cuerpo->GetController());
	K->CerrarRueda(PC);
	K->CerrarRetrato(PC);
}

void AExploradorVeta::AvisarHerida_Implementation(float Rumbo,bool Umbral,bool ConRumbo)
{
	if(!IsValid(Cuerpo) || !Cuerpo->IsLocallyControlled()) return;
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	if(!K || K->EstaMuerto()) return;
#if !UE_BUILD_SHIPPING
	// Simular pérdida del aviso cosmético sin perder la replicación de salud.
	if(FParse::Param(FCommandLine::Get(),TEXT("GestoHeridaQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedGestoQA")) &&
		FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		UE_LOG(LogTemp,Display,TEXT("GESTO_QA aviso omitido"));
		return;
	}
#endif
	if(ConRumbo) K->MarcarHerida(Rumbo);
	if(ConRumbo && !Arquero && !K->EnCirculo() && !K->bPasajero)
	{
		if(K->Combate) K->Combate->Interrumpir();
		if(EsFilo()) K->Herirse(FRotator(0,Rumbo,0).Vector(),false);
		else if(!K->DolerBrasa()) K->TocarMontaje(K->AMGolpe,1.f);
	}
	K->Destello=1.f;
	K->SinDano=0.f;
	++K->GolpesRecibidos;
	K->Vibrar(Umbral ? .95f : .65f,.5f,Umbral ? .28f : .19f);
	AudioJE::Local(Cuerpo,TEXT("Jugador_Herida"));
	if(Umbral) AudioJE::Local(Cuerpo,TEXT("Jugador_Pulso"));
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("RedLlegadaQA")) || FParse::Param(FCommandLine::Get(),TEXT("RedMinaQA")))
		UE_LOG(LogTemp,Display,TEXT("HERIDA_QA rumbo=%.1f pulso=%.2f"),Rumbo,K->PulsoHerida());
#endif
}

#include "LabRed.inl"

void AExploradorVeta::IniciarMarcha()
{
	if(!EnRampaInicial || !HasAuthority()) return;
	EnRampaInicial=false;
	ForceNetUpdate();
}

namespace VisualFilo
{
	constexpr uint8 Pesado=1, Picada=2, Tipo=3, Pausa=4, Tajo=8, Impacto=16;
}

void AExploradorVeta::Tick(float Dt)
{
	Super::Tick(Dt);
	if(!Mina.IsValid())
	{
		for(TActorIterator<APlanetaMinas> It(GetWorld());It;++It){Mina=*It;break;}
		if(!Mina.IsValid()) return;
	}
	auto* PC=Cast<APlayerController>(GetOwner());
	if(HasAuthority() && !Cuerpo && PC) Cuerpo=PC->GetCharacter();
	if(!IsValid(Cuerpo) || (PC && PC->GetPawn()!=Cuerpo)) return;
	Ruta(GetWorld()->GetTimeSeconds());
	const bool Local=Cuerpo->IsLocallyControlled();
#if !UE_BUILD_SHIPPING
	static const bool RecorreQA=FParse::Param(FCommandLine::Get(),TEXT("RendimientoQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA"));
	if(RecorreQA && HasAuthority() && Iniciado)
	{
		RendimientoVeta::Recorrer(Cuerpo,Mina.Get(),EsInvitado,GetWorld()->GetTimeSeconds());
		if(auto* KQ=Cuerpo->FindComponentByClass<UKitFilo>()) if(KQ->VidaActual()<KQ->VidaMaxima()*.5f) KQ->FijarVida(KQ->VidaMaxima());
	}
#endif
	if(!HasAuthority() && EsInvitado && !Local) return;
	const auto T=Mina->GetActorTransform();
	auto* K=Cuerpo->FindComponentByClass<UKitFilo>();
	if(!Iniciado)
	{
		if(HasAuthority())
		{
			const auto* Jefe=Capitan();
			if(EsInvitado && Jefe && (Jefe->EnPuerto || Jefe->SegundosViaje) && Puerto.IsValid() && Puerto->Base.IsValid()) ZonaRed=1;
			const FVector L=ZonaRed?Puerto->Base->PuntoLlegada()+FVector(0,-80,0):Suelo()->GetActorTransform().TransformPosition(FVector(-4345,EsInvitado?5:205,104));
			EnRampaInicial=Cuerpo->TeleportTo(L,FRotator::ZeroRotator) && ZonaRed==0;
			OrigenDesembarco=Cuerpo->GetActorLocation();
#if !UE_BUILD_SHIPPING
			if(FParse::Param(FCommandLine::Get(),TEXT("RedCarroQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
				Cuerpo->TeleportTo(T.TransformPosition(EsInvitado?FVector(-4205,1737,224):FVector(-4337,1783,104)),FRotator(0,-19.44,0));
			if(EsInvitado && ZonaRed==0 && (FParse::Param(FCommandLine::Get(),TEXT("RedCargaQA")) || FParse::Param(FCommandLine::Get(),TEXT("RedLlenoQA"))) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
				Cuerpo->TeleportTo(T.TransformPosition(FVector(-4255,1595,104)),FRotator::ZeroRotator);
			if(!EsInvitado && ZonaRed==0 && FParse::Param(FCommandLine::Get(),TEXT("DescargaDobleQA")) &&
				FParse::Param(FCommandLine::Get(),TEXT("RedLlenoQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) &&
				FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
				Cuerpo->TeleportTo(T.TransformPosition(FVector(-4205,1880,104)),FRotator::ZeroRotator);
#endif
			PC->ClientSetRotation(FRotator(-12,0,0));
			Cuerpo->bAlwaysRelevant=true;
			Cuerpo->SetReplicateMovement(true);
		}
		if(!K)
		{
			K=NewObject<UKitFilo>(Cuerpo,TEXT("KitFilo"));
			K->Zona=[Yo=TWeakObjectPtr<AExploradorVeta>(this)](){
				if(Yo.IsValid() && Yo->ZonaRed) return Yo->ZonaRed==1?UKitFilo::EZona::Nave:UKitFilo::EZona::Tienda;
				return UKitFilo::EZona::Veta;
			};
			K->PuntoReaparicion=[T,J2=EsInvitado,Yo=TWeakObjectPtr<AExploradorVeta>(this)](UKitFilo::EZona){
				const auto* Jefe=Yo.IsValid()?Yo->Capitan():nullptr;
				const bool NaveFuera=Jefe && (Jefe->EnPuerto || Jefe->SegundosViaje);
				if(Yo.IsValid() && (Yo->ZonaRed || NaveFuera) && Yo->Puerto.IsValid() && Yo->Puerto->Base.IsValid())
				{
					Yo->ZonaRed=1;
					return FTransform(Yo->Puerto->Base->GiroLlegada(),Yo->Puerto->Base->PuntoLlegada()+FVector(0,J2?-80:80,0));
				}
				const auto* Aqui=Yo.IsValid()?Yo->Suelo():nullptr;
				return FTransform(FRotator::ZeroRotator,(Aqui?Aqui->GetActorTransform():T).TransformPosition(FVector(-4345,J2?5:205,104)));
			};
			K->Bloqueado=[Yo=TWeakObjectPtr<AExploradorVeta>(this)](){
				const auto* C=Yo.IsValid()?Yo->Cuerpo.Get():nullptr;
				return C && C->IsLocallyControlled() && Yo->Puerto.IsValid() && Yo->Puerto->Terminal.IsValid();
			};
			K->RegisterComponent();
		}
		K->Explorador=this;
		if(!Local)
		{
			auto* Mesh=Cuerpo->GetMesh();
			Mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			Mesh->bEnableUpdateRateOptimizations=false;
			auto* Mov=Cuerpo->GetCharacterMovement();
			Mov->NetworkSmoothingMode=ENetworkSmoothingMode::Exponential;
			Mov->NetworkSimulatedSmoothLocationTime=.115f;
			Mov->NetworkSimulatedSmoothRotationTime=.075f;
			Mov->ListenServerNetworkSimulatedSmoothLocationTime=.09f;
			Mov->ListenServerNetworkSimulatedSmoothRotationTime=.06f;
		}
		if(!K->ElegirPersonaje(Papel)) return;
		if(!HasAuthority() && !Local && !EsInvitado)
			AddTickPrerequisiteComponent(Cuerpo->GetCharacterMovement());
		if(Local && PC && !UInterfazJE::HayMenu(this))
		{
			PC->SetInputMode(FInputModeGameOnly());
			PC->SetShowMouseCursor(false);
			PC->FlushPressedKeys();
		}
		Iniciado=true;
		UE_LOG(LogTemp,Display,TEXT("RED_VETA listo autoridad=%d local=%d archer=%d clase=%s"),HasAuthority(),Local,Arquero,NombreClase(Papel));
	}
	if(!K) return;
	if(!HasAuthority() && K->Equipo && ArsenalAplicado!=ArsenalNahra)
	{
		for(int I=0;I<3;++I)
		{
			const uint8 Bit=1<<I;
			if(!(ArsenalNahra&Bit) || (ArsenalAplicado&Bit)) continue;
			if(!K->Equipo->Posee(I+7) && !K->Equipo->ObtenerVeta(I+7)) continue;
			if(!K->Equipo->Lleva(I+7)) K->Equipo->AlternarPieza(I+7);
			ArsenalAplicado|=Bit;
		}
	}
	// Solo se transmite el gesto elegido. La rueda y la cámara frontal son locales.
	if(Local)
	{
		const uint8 Id=K->GestoActual.IsValid() ? K->IdGesto : 0;
		if(UltimoGesto!=Id)
		{
			UltimoGesto=Id;
			SolicitarGesto(Id);
		}
	}
	else
	{
		auto* Anim=Cuerpo->GetMesh()->GetAnimInstance();
		if(HasAuthority() && GestoRed && (K->VidaActual()<Salud || K->EstaMuerto() || Montado || Conduce || K->ManosOcupadas() ||
			Cuerpo->GetVelocity().Size2D()>15 || !Cuerpo->GetCharacterMovement()->IsMovingOnGround() ||
			(Acciones & (Arquero ? 31 : 63)))) GestoRed=0;
		if(Anim && UltimoGesto!=GestoRed)
		{
			UltimoGesto=GestoRed;
			K->MostrarGesto(Anim,GestoRed);
		}
		if(Anim && K->GestoActual.IsValid() && !Anim->Montage_IsPlaying(K->GestoActual.Get()))
			K->GestoActual.Reset();
	}
	const float Hora=GetWorld()->GetTimeSeconds();
	if(HasAuthority() && Hora-Latido>.2f) Latido=Hora;
	if(Hora>FinHolgura) Desconfiar();
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("PatrullaPoseQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA"))
		&& FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		if(!InicioQA && (!HasAuthority() || GetWorld()->GetNumPlayerControllers()==2)) InicioQA=Hora;
		const float Tiempo=Hora-InicioQA;
		if(InicioQA && !EsInvitado && Local)
		{
			if(Tiempo>3 && Tiempo<5.5f) Cuerpo->AddMovementInput(FVector::ForwardVector);
			if(Tiempo>4.f && !PasoQA){Cuerpo->Jump(); PasoQA=1;}
			if(Tiempo>4.3f) Cuerpo->StopJumping();
		}
		if(InicioQA && EsInvitado && HasAuthority() && Tiempo>3 && !PasoQA)
		{
			const auto& F=BotinNahra::Tabla[0];
			auto* M=GetWorld()->SpawnActor<AMuestraVendible>(Cuerpo->GetActorLocation()+FVector(95,0,0),FRotator::ZeroRotator);
			auto* B=GetWorld()->SpawnActor<ACargaPatrulla>();
			if(M && B)
			{
				M->Configurar(F.Nombre,F.Precio,LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")),nullptr,F.Tamano,false);
				B->Vincular(M);
				Operar(Patrulla::Tomar,B);
			}
			++PasoQA;
		}
		if(EsInvitado && Local && K->ManosOcupadas() && !PasoQA && Tiempo>3.8f)
		{
			Operar(Patrulla::VestirNahra,nullptr);
			++PasoQA;
		}
		if(InicioQA && Tiempo<8 && int(Tiempo*5)!=int((Tiempo-Dt)*5))
		{
			auto* Mesh=Cuerpo->GetMesh();
			const FVector Pie=Mesh->GetSocketTransform(TEXT("foot_l"),RTS_Component).GetLocation();
			UE_LOG(LogTemp,Display,TEXT("POSE_QA guest=%d t=%.1f vel=%.0f z=%.0f pie=%.1f carga=%d colmillo=%d"),EsInvitado,Tiempo,
				Cuerpo->GetVelocity().Size2D(),Cuerpo->GetVelocity().Z,Pie.Y,K->ManosOcupadas(),K->Equipo && K->Equipo->Lleva(7));
		}
	}
	if(Arquero && FParse::Param(FCommandLine::Get(),TEXT("RedGestoQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) &&
		FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		if(!InicioQA) InicioQA=Hora;
		const int32 Segundo=int32(Hora-InicioQA);
		if(HasAuthority() && FParse::Param(FCommandLine::Get(),TEXT("GestoHeridaQA")) && K->IdGesto==2 && K->GestoActual.IsValid())
		{
			if(!PasoQA){ PasoQA=1; InicioAsientoQA=Hora; }
			if(PasoQA==1 && Hora-InicioAsientoQA>=1.f)
			{
				PasoQA=2;
				IniciarMarcha();
				const float Antes=K->VidaActual();
				K->RecibirGolpe(nullptr,24,true,Cuerpo->GetActorLocation()+FVector(60,0,0));
				UE_LOG(LogTemp,Display,TEXT("GESTO_QA impacto=%.1f"),Antes-K->VidaActual());
			}
		}
		if(Local && PC && Segundo>=3 && FParse::Param(FCommandLine::Get(),TEXT("GestoFiloQA")))
			PC->SetControlRotation(FRotator(-9,176,0));
		if(Segundo!=int32(Hora-InicioQA-Dt) && (Segundo==5 || Segundo==8 || Segundo==12 || Segundo==14))
		{
			UE_LOG(LogTemp,Display,TEXT("GESTO_QA local=%d t=%d activo=%d"),Local,Segundo,K->GestoActual.IsValid());
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Social%d.png"),Segundo),true,false);
		}
	}
#endif
	auto* V=Suelo()->Carretilla.Get();
	if(HasAuthority() && EnRampaInicial)
	{
		const FVector Paso=Cuerpo->GetActorLocation()-OrigenDesembarco;
		if(ZonaRed || Paso.SizeSquared2D()>120.*120. || FMath::Abs(Paso.Z)>95. ||
			K->EstaMuerto() || K->bPasajero || K->bEmpujaCarga || K->ManosOcupadas())
			IniciarMarcha();
	}
	// Los lotes del iris son geometría local. El anfitrión decide el lugar y consume la activación.
	if(!EsInvitado && Mina->EncuentrosListos && Mina->PisoArena.M)
	{
		if(HasAuthority())
		{
			if(!CentroIris.Equals(Mina->ArenaIria,.1) || IrisListo!=Mina->bDormida)
			{
				CentroIris=Mina->ArenaIria;
				IrisListo=Mina->bDormida;
				ForceNetUpdate();
			}
		}
		else if(!CentroIris.IsZero() && (!Mina->ArenaIria.Equals(CentroIris,.1) || Mina->bDormida!=IrisListo))
		{
			const bool Cambio=!Mina->ArenaIria.Equals(CentroIris,.1);
			Mina->ArenaIria=CentroIris;
			Mina->bDormida=IrisListo;
			if(Cambio || IrisListo) Mina->MontarArena();
			if(!IrisListo && Mina->PulsoArena.Mat)
			{
				Mina->PulsoArena.Mat->SetVectorParameterValue(TEXT("EmissiveColor"),FLinearColor(1,.045f,.008f));
				Mina->PulsoArena.Mat->SetScalarParameterValue(TEXT("EmissiveStrength"),2);
				if(!Cambio) AudioJE::Mundo(this,TEXT("Mina_Estallido"),T.TransformPosition(CentroIris),.56f);
			}
		}
	}
#if JE_PANEL_PRUEBAS
	if(K && (Local || HasAuthority()))
	{
		K->InmortalLab=(VentajasLab&1)!=0;
		K->SinRecargaLab=(VentajasLab&2)!=0;
		K->RapidezLab=RitmoLab;
		if(HasAuthority() && (VentajasLab&4) && (ZonaRed!=ZonaVuelo || K->EstaMuerto() || K->bPasajero))
			VentajasLab&=~4;
		const bool Volar=(VentajasLab&4)!=0;
		if(K->VueloLab!=Volar)
		{
			K->VueloLab=Volar;
			auto* Mov=Cuerpo->GetCharacterMovement();
			if(Volar || Mov->IsFlying()) Mov->SetMovementMode(Volar?MOVE_Flying:MOVE_Falling);
		}
	}
	if(!EsInvitado)
	{
		AEnemigoJE::bTodosQuietos=QuietosLab;
		if(HasAuthority()) SinNuevosLab=Mina->bSinNuevos;
		else Mina->bSinNuevos=SinNuevosLab;
	}
#endif
	// F6 es del anfitrión. F7 permite a ambos probar el modo pacífico en la sesión.
	if(!EsInvitado)
	{
		if(HasAuthority())
		{
			bool Cambiar=Local && PC && !ZonaRed && !UInterfazJE::HayMenu(this) && PC->WasInputKeyJustPressed(EKeys::F6);
#if !UE_BUILD_SHIPPING
			if(FParse::Param(FCommandLine::Get(),TEXT("PazRedQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA"))
				&& FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
			{
				if(!InicioQA && GetWorld()->GetNumPlayerControllers()==2) InicioQA=Hora;
				const bool Pausa=!InicioQA || Hora-InicioQA<6.f || Hora-InicioQA>=11.f;
				Cambiar=Mina->Pacifico()!=Pausa;
			}
#endif
			if(Cambiar) Mina->FijarPacifico(!Mina->Pacifico());
			if(PacificoPatrulla!=Mina->Pacifico())
			{
				PacificoPatrulla=Mina->Pacifico();
				ForceNetUpdate();
			}
		}
		else if(Mina->Pacifico()!=PacificoPatrulla)
			Mina->FijarPacifico(PacificoPatrulla);
	}
	if(!EsInvitado)
	{
		if(HasAuthority())
		{
			bool Cambio=PeligrosVeta.Num()!=Mina->Trampas.Num();
			PeligrosVeta.SetNum(Mina->Trampas.Num());
			for(int I=0;I<PeligrosVeta.Num();++I)
			{
				const auto& Peligro=Mina->Trampas[I];
				// Corregir el pulso cada décima durante el encendido, sin retransmitir cada fotograma.
				const double Fase=Peligro.Reloj>0 ? .001+.1*FMath::FloorToInt(Peligro.Reloj*10) : Peligro.Reloj;
				const FVector4 Valor(Peligro.Pos,Fase);
				if(Cambio || PeligrosVeta[I]!=Valor)
				{
					PeligrosVeta[I]=Valor;
					Cambio=true;
				}
			}
			if(Cambio) ForceNetUpdate();
		}
		else Mina->ProcesarTrampas(Dt,&PeligrosVeta);
	}
	Botin(Hora,Local,K,PC);
	if(HasAuthority())
	{
		EnCarro=V?V->Cantidad():0;
		if(!EsInvitado) Maquinas=FIntVector(Mina->PisoOrigen*5+Mina->PisoDestino,FMath::RoundToInt(Mina->AvanceElevador*8000.),FMath::RoundToInt(Mina->SegundosSondeo*1000.f));
	}
	else if(!EsInvitado && Maquinas!=Visto)
	{
		Mina->SincronizarMaquinas(Maquinas);
		Visto=Maquinas;
	}
	if(Local && PC)
	{
		Interacciones(Hora,K,PC);
		if(AccionE.IsEmpty() && !bPista && Ayuda!=Aviso && !K->EstaMuerto()) AccionE=Ayuda;
		if(Puerto.IsValid()) Puerto->AvisarPatrulla(AccionE);
	}
#if !UE_BUILD_SHIPPING
	if(Local && PC && !ProbarSaldoRed(Hora)) ProbarAPie();
#if JE_PANEL_PRUEBAS
	if(Local && PC && FParse::Param(FCommandLine::Get(),TEXT("IrisDuoQA")) &&
		FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		if(!InicioQA && (EsInvitado || GetWorld()->GetNumPlayerControllers()==2)) InicioQA=Hora;
		if(InicioQA) TiempoIrisQA+=FMath::Min(Dt,.1f);
		const float RelojIris=TiempoIrisQA;
		if(RelojIris>1.5f && RelojIris-Dt<=1.5f && !IsRunningCommandlet())
			if(auto* UI=GetWorld()->GetSubsystem<UInterfazJE>()) UI->PedirLab();
		if(RelojIris>2.3f && RelojIris-Dt<=2.3f && !GUsingNullRHI)
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Lab.png"),true,false);
		if(RelojIris>3.f && RelojIris-Dt<=3.f)
			if(auto* UI=GetWorld()->GetSubsystem<UInterfazJE>()) UI->PedirCerrarLab();
		if(RelojIris>6.f && RelojIris-Dt<=6.f && !GUsingNullRHI)
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Portal.png"),true,false);
		if(!EsInvitado && RelojIris>1 && PasoQA==0)
		{
			UE_LOG(LogTemp,Display,TEXT("IRIS_DUO inicio listo=%d paz=%d"),Mina->bDormida,Mina->Pacifico());
			if(Mina->Pacifico()) Mina->FijarPacifico(false);
			GetWorld()->GetSubsystem<UInterfazJE>()->ProbarCatalogo(UInterfazJE::ELab::Llaves,1);
			++PasoQA;
		}
		if(EsInvitado && PasoQA==0 && RelojIris>1.f)
		{
			UE_LOG(LogTemp,Display,TEXT("IRIS_DUO previo claves=%d listo=%d centro=%s"),Claves.Z,Mina->bDormida,*Mina->ArenaIria.ToString());
			GetWorld()->GetSubsystem<UInterfazJE>()->ProbarCatalogo(UInterfazJE::ELab::Llaves,3);
			PasoQA=2;
		}
		if(EsInvitado && PasoQA==2 && Claves.Z>=5 && RelojIris>2){GetWorld()->GetSubsystem<UInterfazJE>()->ProbarCatalogo(UInterfazJE::ELab::Monitor,0); ++PasoQA;}
		if(EsInvitado && PasoQA==3 && K->InmortalLab && RelojIris>4){GetWorld()->GetSubsystem<UInterfazJE>()->ProbarCatalogo(UInterfazJE::ELab::Viaje,10); ++PasoQA;}
		if(EsInvitado && PasoQA==4 && RelojIris>6.6 && Mina->ActivarArena(Cuerpo,false))
		{
			UE_LOG(LogTemp,Display,TEXT("IRIS_DUO invitado E claves=%d inmortal=%d ayuda=%s"),Claves.Z,K->InmortalLab,*Ayuda);
			Operar(Patrulla::Mecanismo,nullptr); ++PasoQA;
		}
		if(!EsInvitado && RelojIris>9 && !Mina->bDormida && PasoQA==1)
		{
			UE_LOG(LogTemp,Display,TEXT("IRIS_DUO jefe confirmado claves=%d"),Claves.Y);
			++PasoQA;
		}
		if(RelojIris>7 && RelojIris<15 && int(RelojIris)!=int(RelojIris-Dt))
		{
			int32 Jefes=0;
			for(TActorIterator<AMonstruoPrueba> It(GetWorld());It;++It)
				if(It->Tipo()==ETipoEnemigoJE::Jefe && FVector::Dist2D(It->GetActorLocation(),T.TransformPosition(Mina->ArenaIria))<2500) ++Jefes;
			UE_LOG(LogTemp,Display,TEXT("IRIS_DUO invitado=%d paso=%d listo=%d jefes=%d centro=%s"),EsInvitado,PasoQA,Mina->bDormida,Jefes,*Mina->ArenaIria.ToString());
		}
		if(EsInvitado && PasoQA==5 && RelojIris>7.4f && !Mina->bDormida)
		{
			Operar(Patrulla::Mecanismo,nullptr); // reintento sobre un núcleo gastado
			GetWorld()->GetSubsystem<UInterfazJE>()->ProbarCatalogo(UInterfazJE::ELab::Monitor,1);
			++PasoQA;
		}
		if(EsInvitado && PasoQA==6 && RelojIris>8 && K->SinRecargaLab)
		{
			GetWorld()->GetSubsystem<UInterfazJE>()->AjustarLab(UInterfazJE::ELab::Viaje,0,2.f);
			++PasoQA;
		}
		if(EsInvitado && PasoQA==7 && RelojIris>8.6 && K->RapidezLab==2)
		{
			GetWorld()->GetSubsystem<UInterfazJE>()->ProbarCatalogo(UInterfazJE::ELab::Fauna,1);
			++PasoQA;
		}
		if(EsInvitado && PasoQA==8 && RelojIris>9.3)
		{
			GetWorld()->GetSubsystem<UInterfazJE>()->ProbarCatalogo(UInterfazJE::ELab::Fauna,8);
			++PasoQA;
		}
		if(EsInvitado && RelojIris>9.6 && RelojIris<12)
		{
			auto* Lider=Capitan();
			if(Lider && Lider->Cuerpo)
			{
				const FVector Meta=Lider->Cuerpo->GetActorLocation()+FVector(0,0,132);
				PC->SetControlRotation((Meta-Cuerpo->GetActorLocation()).Rotation()+FRotator(-6,11,0));
				if(RelojIris-Dt<=11.f && RelojIris>11.f)
				{
					FVector Ojo; FRotator Vista;
					PC->GetPlayerViewPoint(Ojo,Vista);
					FCollisionQueryParams Q(NAME_None,false,Cuerpo);
					Q.AddIgnoredActor(Lider->Cuerpo);
					UE_LOG(LogTemp,Display,TEXT("IRIS_DUO ocluido=%d"),GetWorld()->LineTraceTestByChannel(Ojo,Meta,ECC_Visibility,Q));
					if(!GUsingNullRHI) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Socio.png"),true,false);
				}
			}
		}
		if(RelojIris>(EsInvitado?13:30) || Hora>75) GEngine->Exec(GetWorld(),TEXT("quit"));
	}
#endif
	if(HasAuthority() && EsInvitado && V && K->ManosOcupadas()==2 && V->EnRampa() &&
		FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")) &&
		FParse::Param(FCommandLine::Get(),TEXT("RedLlenoQA")) && FParse::Param(FCommandLine::Get(),TEXT("FueraRampaQA")))
	{
		const FVector Lugar=Mina->Apartadero()+T.TransformVectorNoScale(FVector(465,-165,0));
		if(Cuerpo->TeleportTo(Lugar+T.TransformVectorNoScale(FVector(50,142,104)),Cuerpo->GetActorRotation()))
			V->Aparcar(Lugar,V->GetActorRotation());
	}
	const bool GolpePasajeroQA=Arquero && FParse::Param(FCommandLine::Get(),TEXT("GolpePasajeroQA"))
		&& FParse::Param(FCommandLine::Get(),TEXT("RedCarroQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA"))
		&& FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
	if(GolpePasajeroQA && InicioAsientoQA<0 && K->bPasajero) InicioAsientoQA=Hora;
	const float TiempoQA=InicioAsientoQA<0 ? 0.f : Hora-InicioAsientoQA;
	if(GolpePasajeroQA && HasAuthority() && V && !PruebaBajo)
	{
		if(TiempoQA>=.5f && PasoQA==0)
		{
			++PasoQA;
			// Simular un vano solo en este fotograma, sin alterar la via de la partida.
			const FVector Lugar=V->GetActorLocation();
			V->SetActorLocation(Lugar+FVector(0,0,550),false,nullptr,ETeleportType::TeleportPhysics);
			const float Inicial=K->VidaActual();
			K->RecibirGolpe(nullptr,12,true);
			V->SetActorLocation(Lugar,false,nullptr,ETeleportType::TeleportPhysics);
			UE_LOG(LogTemp,Display,TEXT("GOLPE_VANO dano=%.1f sujeto=%d"),Inicial-K->VidaActual(),V->Lleva(Cuerpo));
		}
		if(TiempoQA>2.f)
		{
			PruebaBajo=true;
			const bool Antes=V->Lleva(Cuerpo);
			const float VidaAntes=K->VidaActual();
			K->RecibirGolpe(nullptr,12,true);
			UE_LOG(LogTemp,Display,TEXT("GOLPE_ASIENTO antes=%d dano=%.1f despues=%d"),Antes,VidaAntes-K->VidaActual(),V->Lleva(Cuerpo));
		}
	}
	const bool Ensayo=FParse::Param(FCommandLine::Get(),TEXT("RedCargaQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
	const bool VenenoQA=FParse::Param(FCommandLine::Get(),TEXT("RedVenenoQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
	const bool MinaQA=FParse::Param(FCommandLine::Get(),TEXT("RedMinaQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
	// Iria en patrulla: -RedQA -RedIriaQA en los dos procesos. Comparar IRIA_RED del anfitrión y del invitado.
	if(FParse::Param(FCommandLine::Get(),TEXT("RedIriaQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")) && Local)
	{
		AMonstruoPrueba* Reina=nullptr;
		int32 Vivas=0,Nacidas=0;
		for(TActorIterator<AMonstruoPrueba> It(GetWorld());It;++It)
		{
			if(It->EsCria()) { ++Nacidas; Vivas+=It->EstaVivo(); }
			else if(It->Tipo()==ETipoEnemigoJE::Jefe && !It->IsHidden() && FVector::DistSquared2D(It->GetActorLocation(),Cuerpo->GetActorLocation())<FMath::Square(3000.)) Reina=*It;
		}
		if(HasAuthority() && GetWorld()->GetNumPlayerControllers()==2)
		{
			if(!InicioQA) InicioQA=Hora;
			const float Q=Hora-InicioQA;
			auto Pega=[&](float Parte){ FInfoDanoJE G; G.Origen=Cuerpo->GetActorLocation(); G.Causante=Cuerpo; G.Cantidad=Reina->VidaMaxima()*Parte*(1.f+Reina->DatosVivos()->Defensa/100.f); Reina->RecibirDanoJE(G); };
			if(Q>8 && PasoQA==0)
			{
				PasoQA=1;
				Mina->bSinNuevos=true;
				for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It) It->Destroy();
				for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
					if(IsValid(It->Cuerpo)) { It->IniciarMarcha(); It->Cuerpo->TeleportTo(T.TransformPosition(FVector(10250,It->Arquero?150:-150,-14780)),FRotator::ZeroRotator); }
				const FTransform Sitio(FRotator(0,180,0),T.TransformPosition(FVector(10900,0,-14870)),FVector(1.85f));
				auto* E=GetWorld()->SpawnActorDeferred<AMonstruoPrueba>(AMonstruoPrueba::StaticClass(),Sitio,Mina.Get(),nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
				E->RangoVeta=ETipoEnemigoJE::Jefe; E->bUnaVida=true; E->bNavegaSiempre=true;
				E->FinishSpawning(Sitio);
			}
			else if(Q>16 && PasoQA==1 && Reina) { PasoQA=2; Pega(.38f); }
			else if(Q>32 && PasoQA==2 && Reina) { PasoQA=3; Pega(2.f); }
		}
		if(Reina && int(Hora*4)!=int((Hora-Dt)*4))
		{
			UE_LOG(LogTemp,Display,TEXT("IRIA_RED servidor=%d t=%.2f %s alto=%.0f vida=%.0f crias=%d nacidas=%d"),HasAuthority(),Hora,*Reina->ResumenQA(),Reina->Elevacion(),Reina->VidaActual(),Vivas,Nacidas);
			if(int(Hora*4)%8==0) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Iria%02d.png"),int(Hora)),true,false);
		}
	}
	if(MinaQA && !Arquero && !Mina->Trampas.IsEmpty())
	{
		const bool Doble=FParse::Param(FCommandLine::Get(),TEXT("MinaDobleQA")) && Mina->Trampas.Num()>=2;
		const auto& Trampa=Mina->Trampas[Doble?1:0];
		if(Doble && HasAuthority() && !PasoQA && Hora>1)
		{
			Mina->FijarPacifico(true);
			IniciarMarcha();
			if(Cuerpo->TeleportTo(T.TransformPosition(Mina->Trampas[0].Pos+FVector(0,0,100)),FRotator::ZeroRotator)) PasoQA=1;
		}
		if(Doble && !HasAuthority() && !PasoQA)
		{
			const auto& Gastada=Mina->Trampas[0];
			UE_LOG(LogTemp,Display,TEXT("MINA_TARDE agotada=%d oculta=%d"),Gastada.Reloj<0,!Gastada.Modelo->IsVisible());
			PasoQA=1;
		}
		if(HasAuthority() && GetWorld()->GetNumPlayerControllers()==2)
		{
			if(!InicioQA) InicioQA=Hora;
			if(Hora-InicioQA>8 && PasoQA==int(Doble))
			{
				for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
					if((Doble || It->Arquero) && IsValid(It->Cuerpo))
					{
						It->IniciarMarcha();
						const double Y=Doble?(It->Arquero?-68.:68.):0.;
						It->Cuerpo->TeleportTo(T.TransformPosition(Trampa.Pos+FVector(0,Y,100)),FRotator::ZeroRotator);
					}
				++PasoQA;
			}
		}
		if(HasAuthority() && PasoQA==1 && Trampa.Reloj>.42f && FParse::Param(FCommandLine::Get(),TEXT("EvitarMinaQA")))
		{
			for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
				if(It->Arquero && IsValid(It->Cuerpo) && It->Cuerpo->TeleportTo(It->OrigenDesembarco,FRotator::ZeroRotator)) ++PasoQA;
		}
		if(int(Hora*4)!=int((Hora-Dt)*4))
			UE_LOG(LogTemp,Display,TEXT("MINA_RED n=%d pos=%s reloj=%.2f visible=%d"),Mina->Trampas.Num(),*Trampa.Pos.ToString(),Trampa.Reloj,Trampa.Modelo->IsVisible());
		if((Doble || !HasAuthority()) && Trampa.Reloj>.35f && !PruebaSubio)
		{
			PruebaSubio=true;
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Mecha.png"),true,false);
		}
		if((Doble || !HasAuthority()) && Trampa.Reloj<0 && !PruebaBajo)
		{
			PruebaBajo=true;
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Explosion.png"),true,false);
		}
	}
	if(VenenoQA && Local && Arquero && FParse::Param(FCommandLine::Get(),TEXT("VenenoEN"))) FOpcionesJE::Get().bIngles=true;
	if(VenenoQA && HasAuthority() && !Arquero && GetWorld()->GetNumPlayerControllers()==2)
	{
		if(!InicioQA) InicioQA=Hora;
		const float t=Hora-InicioQA;
		if(!PasoQA && t>2)
		{
			for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
			{
				if(!IsValid(It->Cuerpo)) continue;
				It->IniciarMarcha();
				It->Cuerpo->TeleportTo(T.TransformPosition(FVector(3620,It->Arquero?1235:1390,-14794)),FRotator::ZeroRotator);
			}
			++PasoQA;
		}
		if(PasoQA==1 && t>4)
		{
			const FTransform Sitio(FRotator(0,180,0),T.TransformPosition(FVector(4020,1315,-14898)));
			auto* J=GetWorld()->SpawnActorDeferred<AAracnidoVeta>(AAracnidoVeta::StaticClass(),Sitio,Mina.Get(),nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			if(J)
			{
				J->Casta=AAracnidoVeta::ECasta::Matriarca;
				J->FinishSpawning(Sitio);
			}
			++PasoQA;
		}
		if(PasoQA==2 && K->VidaActual()<K->VidaMaxima())
		{
			for(TActorIterator<AAracnidoVeta> It(GetWorld());It;++It)
				if(It->Casta==AAracnidoVeta::ECasta::Matriarca && !FParse::Param(FCommandLine::Get(),TEXT("VenenoLibreQA"))) It->Aturdir(30);
			++PasoQA;
		}
		if(PasoQA==3 && K->VidaActual()<=82 && FParse::Param(FCommandLine::Get(),TEXT("SalirVenenoQA")))
		{
			if(Cuerpo->TeleportTo(OrigenDesembarco,FRotator::ZeroRotator)) ++PasoQA;
		}
	}
	const bool EconomiaQA=Ensayo && FParse::Param(FCommandLine::Get(),TEXT("RedEconomiaQA"));
	if(Local && Arquero && FParse::Param(FCommandLine::Get(),TEXT("ReingresoPuertoQA")) &&
		FParse::Param(FCommandLine::Get(),TEXT("ReanudarQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) &&
		FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")) && !PruebaSubio && Hora>5.f)
	{
		PruebaSubio=true;
		const auto* J=Capitan();
		const bool Cabina=Puerto.IsValid() && Puerto->Base.IsValid() && ZonaRed==1 &&
			FVector::Dist(Cuerpo->GetActorLocation(),Puerto->Base->PuntoLlegada())<350;
		const bool Cuenta=J && J->EnPuerto && J->Creditos.X==20 && J->Creditos.Y==10 && J->Aportes==FIntPoint::ZeroValue &&
			J->CicloRed()==2 && J->MetaCuota==500 && J->Bodega==0 && J->ValorBodega==0;
		UE_LOG(LogTemp,Display,TEXT("REINGRESO_QA cabina=%d cuenta=%d zona=%d"),Cabina,Cuenta,ZonaRed);
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Reingreso.png"),true,false);
	}
	if(Local && FParse::Param(FCommandLine::Get(),TEXT("ReanudarQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && int(Hora)!=int(Hora-Dt))
	{
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(!It->EsInvitado)
			UE_LOG(LogTemp,Display,TEXT("REANUDAR_QA saldos=%d,%d aportes=%d,%d bodega=%d valor=%d estado=%d"),It->Creditos.X,It->Creditos.Y,It->Aportes.X,It->Aportes.Y,It->Bodega,It->ValorBodega,It->EstadoArchivo);
	}
	if(EconomiaQA && Local)
	{
		if(Arquero && FParse::Param(FCommandLine::Get(),TEXT("VentaEN"))) FOpcionesJE::Get().bIngles=true;
		using namespace Patrulla;
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(!It->EsInvitado)
		{
			ProbarRuta(Hora);
			if(int(Hora)!=int(Hora-Dt))
				UE_LOG(LogTemp,Display,TEXT("CUOTA_QA saldos=%d,%d aportes=%d,%d bodega=%d valor=%d"),It->Creditos.X,It->Creditos.Y,It->Aportes.X,It->Aportes.Y,It->Bodega,It->ValorBodega);
			if(Arquero && int(Hora)==10 && int(Hora-Dt)==9) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Cuota.png"),true,false);
		}
	}
	if(Ensayo && !EconomiaQA && HasAuthority() && !Arquero && GetWorld()->GetNumPlayerControllers()==2)
	{
		if(!InicioQA) InicioQA=Hora;
		const float t=Hora-InicioQA;
		if((PasoQA==0 && t>9) || (PasoQA==1 && t>22))
		{
			for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->Cuerpo)
			{
				const FVector Destino=PasoQA==0?FVector(6150,It->Arquero?1760:1940,100):FVector(It->Arquero?8300:8100,-1570,3720);
				It->Cuerpo->TeleportTo(T.TransformPosition(Destino),FRotator::ZeroRotator);
			}
			++PasoQA;
		}
	}
	if(Ensayo && HasAuthority() && !Arquero && PasoQA==2 && Mina->SegundosSondeo>11)
	{
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->Cuerpo)
			It->Cuerpo->TeleportTo(T.TransformPosition(FVector(6150,It->Arquero?1760:1940,3720)),FRotator::ZeroRotator);
		PasoQA=3;
	}
	if(Ensayo && HasAuthority() && !Arquero && PasoQA==3 && Mina->SegundosSondeo>13)
	{
		Operar(Patrulla::Mecanismo,nullptr);
		PasoQA=4;
	}
	if(Ensayo && HasAuthority() && !Arquero && PasoQA==4 && Mina->SegundosSondeo>=62)
	{
		for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->Cuerpo)
			It->Cuerpo->TeleportTo(T.TransformPosition(FVector(It->Arquero?8720:8450,-170,-4100)),FRotator::ZeroRotator,false,true);
		PasoQA=5;
	}
	if(Ensayo && Local && Arquero)
	{
		const FVector L=T.InverseTransformPosition(Cuerpo->GetActorLocation());
		if(PasoQA==0 && Hora>1)
		{
			for(TActorIterator<ACargaPatrulla> It(GetWorld());It;++It)
				if(It->Cerca(Cuerpo)){ Operar(Patrulla::Tomar,*It);++PasoQA;break; }
		}
		else if(PasoQA==1 && Hora>2 && K->ManosOcupadas()){Operar(Patrulla::Guardar,nullptr);++PasoQA;}
		else if(PasoQA==2 && Hora>3 && EnCarro){Operar(Patrulla::Retirar,nullptr);++PasoQA;}
		else if(PasoQA==3 && Hora>4 && K->ManosOcupadas()){Operar(Patrulla::Guardar,nullptr);++PasoQA;}
		else if(PasoQA==4 && Hora>5 && EnCarro){Operar(Patrulla::Extraer,nullptr);++PasoQA;}
		if(L.X>6000 && L.X<6300 && L.Z<115 && Hora>8 && PasoQA<6){Operar(Patrulla::Mecanismo,nullptr);PasoQA=6;}
		if(L.X>8000 && PasoQA<7){Operar(Patrulla::Mecanismo,nullptr);PasoQA=7;}
	}
	if(Ensayo && int(Hora)!=int(Hora-Dt))
	{
		if(Local && Mina->SegundosSondeo>=63)
		{
			int32 N=0,J=0;
			for(TActorIterator<AAracnidoVeta> It(GetWorld());It;++It){++N; if(It->Casta==AAracnidoVeta::ECasta::Matriarca) ++J;}
			int32 Objetos=0;
			for(TActorIterator<ACargaPatrulla> It(GetWorld());It;++It) if(T.InverseTransformPosition(It->Lugar).Z<-12000) ++Objetos;
			UE_LOG(LogTemp,Display,TEXT("SIMARED aranas=%d matriarcas=%d muestras=%d"),N,J,Objetos);
			if(HasAuthority() && PasoQA==5 && Hora-InicioQA>90 && J==1)
			{
				for(TActorIterator<AAracnidoVeta> It(GetWorld());It;++It)
					if(It->Casta==AAracnidoVeta::ECasta::Matriarca)
					{
						FInfoDanoJE Golpe;
						Golpe.Cantidad=It->VidaMaxima()*100;
						Golpe.Causante=Cuerpo;
						Golpe.Origen=Cuerpo->GetActorLocation();
						It->RecibirDanoJE(Golpe);
						PasoQA=6;
					}
			}
		}
		if(Local && (int(Hora)==14 || int(Hora)==30 || int(Hora)==88)) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Operacion%d.png"),int(Hora)),true,false);
		UE_LOG(LogTemp,Display,TEXT("CARGA_QA t=%d archer=%d z=%.1f mano=%d carro=%d bodega=%d altura=%.1f taladro=%.2f paso=%d"),int(Hora),Arquero,T.InverseTransformPosition(Cuerpo->GetActorLocation()).Z,K->ManosOcupadas(),EnCarro,Bodega,Mina->AlturaElevador,Mina->SegundosSondeo,PasoQA);
	}
#else
	const bool Ensayo=false,EconomiaQA=false;
#endif

	if(Local && PC)
	{
		uint8 M=0;
		const UInputAction* Atajos[]={K->IALigero,K->IAGuardia,K->IAFuerte,K->IAPaso,K->IACirculo,K->IAEsquivar};
		for(int i=0;i<6;i++) if(UMovimientoFilo::Pulsada(Cuerpo,Atajos[i])) M|=1<<i;
		if(K->Movimiento && K->Movimiento->EnSprint()) M|=64;
		if(Arquero && K->PideRetroceso()) M|=128;

		// En Archer se reenvía el elemento elegido en vez de un flanco que se puede perder.
		if(Arquero) M=(M&~32)|(K->UsaFuego()?32:0);
		if(!EsInvitado && V)
		{
			V->Actualizar(Cuerpo,Dt);
			Conduce=V->Empujando();
			ViasActivas=Mina->EstadoVias();
			CarroPos=V->GetActorLocation();
			CarroYaw=V->GetActorRotation().Yaw;
			CarroRodaje=V->RodajeRed();
		}
#if !UE_BUILD_SHIPPING
		if(FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && !FParse::Param(FCommandLine::Get(),TEXT("IrisDuoQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
		{
			if(FParse::Param(FCommandLine::Get(),TEXT("CocinaQA")) && Puerto.IsValid() && Capitan())
			{
				auto* Chef=Capitan();
				if(HasAuthority() && !EsInvitado && GetWorld()->GetNumPlayerControllers()==2 && !Chef->EnPuerto && Hora>5)
				{
					// Usar muestras de la mina y la descarga de producción, sin tocar cuentas normales.
					if(!Chef->Servidos)
					{
						for(TActorIterator<AExploradorVeta> Jug(GetWorld());Jug;++Jug)
						{
							if(!Jug->Cuerpo || Chef->Existencias[Jug->EsInvitado?1:0]>=3) continue;
							Jug->Cuerpo->TeleportTo(Mina->PosicionRampa()+FVector(0,Jug->EsInvitado?-95:95,102),FRotator::ZeroRotator);
							if(!Jug->EnMano.IsValid())
								for(TActorIterator<ACargaPatrulla> CargaQA(GetWorld());CargaQA;++CargaQA)
									if(CargaQA->Pieza.IsValid() && CargaQA->Pieza->Nombre==(Chef->Existencias[Jug->EsInvitado?1:0]==2?TEXT("Brasa de fundidor"):Jug->EsInvitado?TEXT("Huevo de bicho"):TEXT("Hongo brillante")))
									{
										CargaQA->Pieza->Recoger(Jug->Cuerpo);
										Jug->EnMano=*CargaQA;
										break;
									}
							Jug->Operar(Patrulla::Extraer,nullptr);
						}
					}
					Chef->EnPuerto=Chef->Servidos || Chef->Bodega==6;
				}
				if(Chef->EnPuerto && Etapa==0 && !Siguiente)
				{
					Siguiente=Hora+2;
					if(HasAuthority())
						for(TActorIterator<AExploradorVeta> Jug(GetWorld());Jug;++Jug) if(Jug->Cuerpo)
						{
							Jug->ZonaRed=2;
							Jug->Cuerpo->TeleportTo(Puerto->GetActorTransform().TransformPosition(FVector(Jug->EsInvitado?510:660,-850,100)),FRotator(0,-90,0));
							if(auto* VistaQA=Cast<APlayerController>(Jug->GetOwner())) VistaQA->ClientSetRotation(FRotator(-10,-90,0));
						}
				}
				if(Chef->EnPuerto && Etapa==0 && Hora>Siguiente-.55f && !PruebaSubio)
				{
					PruebaSubio=true;
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Cocina0.png"),true,false);
				}
				// -AutoservicioQA: el primer plato sale por la ventanilla y lo entrega el invitado. Al final compran los dos aspectos.
				const bool AutoQA=FParse::Param(FCommandLine::Get(),TEXT("AutoservicioQA")), PorAuto=AutoQA && !AutoEntregadoQA && Chef->FaseCocina==3;
				if(AutoQA && Puerto->Restaurante.IsValid()) ProbarAspectos(Hora);
				if(!ComprasQA && Chef->EnPuerto && (!PorAuto || (Puerto->Restaurante.IsValid() && Puerto->Restaurante->EsperaPedido())) && Etapa<=Chef->TurnoCocina && (Etapa>0 || Hora>Siguiente) && Chef->FilaPedidos.X>=(Chef->FaseCocina==3?CocinaJE::EnCaja:15))
				{
					Etapa=Chef->TurnoCocina+1;
					Siguiente=Hora+1.f;
					UE_LOG(LogTemp,Display,TEXT("COCINA_QA turno=%d fase=%d servidos=%d saldo=%d,%d stock=%d"),Etapa-1,Chef->FaseCocina,Chef->Servidos,Chef->Creditos.X,Chef->Creditos.Y,Chef->ValorBodega);
					if(HasAuthority() && Etapa==1)
					{
						const auto OrigenQA=Puerto->GetActorTransform();
						for(int XQA:{300,510,660,860,1070})
						{
							FHitResult BloqueQA;
							const bool Choca=GetWorld()->SweepSingleByChannel(BloqueQA,OrigenQA.TransformPosition(FVector(XQA,-966,104)),OrigenQA.TransformPosition(FVector(XQA,-2440,104)),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(43,90));
							UE_LOG(LogTemp,Display,TEXT("ACCESO_QA x=%d bloqueo=%d en=%s actor=%s componente=%s"),XQA,Choca,*OrigenQA.InverseTransformPosition(BloqueQA.Location).ToString(),*GetNameSafe(BloqueQA.GetActor()),*GetNameSafe(BloqueQA.GetComponent()));
						}
					}
					if(HasAuthority())
					{
						const FVector DestinoQA=PorAuto?Puerto->GetActorTransform().TransformPosition(FVector(743,-2560,100)):Chef->FaseCocina==3?Puerto->PosicionVentas()+FVector(0,0,100):Puerto->PuestoPuerto(Chef->Receta<4?2:Chef->FaseCocina?3:1);
						for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->Cuerpo)
						{
							It->ZonaRed=2;
							It->Cuerpo->TeleportTo(DestinoQA+FVector(-158,It->EsInvitado?-62:62,0),FRotator::ZeroRotator);
							if(auto* ControlQA=Cast<APlayerController>(It->GetOwner())) ControlQA->ClientSetRotation(FRotator(-12,PorAuto?-90:Chef->FaseCocina==3?-105:0,0));
						}
					}
				}
				if(!ComprasQA && Chef->EnPuerto && Etapa>0 && Siguiente>0 && Hora>Siguiente)
				{
					Siguiente=0;
					UE_LOG(LogTemp,Display,TEXT("COCINA_QA puesto=%d ayuda=%s"),PuestoCocina(),*Ayuda);
					if(Chef->Servidos<=1) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Cocina%d.png"),Etapa),true,false);
					if(PorAuto)
					{
						FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Ventanilla.png"),true,false);
						if(EsInvitado) { Cocinar(Chef->TurnoCocina,6); Cocinar(Chef->TurnoCocina,6); }
						AutoEntregadoQA=true;
					}
					else if(Chef->Servidos<6 && Chef->FaseCocina!=2 && Chef->FaseCocina!=5 && (EsInvitado==(Chef->FaseCocina==1 || Chef->FaseCocina==6) || Chef->FaseCocina==3))
					{
						const int VersionQA=Chef->TurnoCocina;
						const uint8 AccionQA=Chef->FaseCocina==3?3:Chef->FaseCocina==4?4:Chef->FaseCocina==6?5:Chef->FaseCocina+1;
						Cocinar(VersionQA,AccionQA);
						Cocinar(VersionQA,AccionQA);
					}
				}
				if(Hora>(EsInvitado?85:95)) GEngine->Exec(GetWorld(),TEXT("quit"));
			}
			else
			{
			const bool LlegadaQA=FParse::Param(FCommandLine::Get(),TEXT("RedLlegadaQA"));
			const bool Disputa=FParse::Param(FCommandLine::Get(),TEXT("DisputaQA"));
			const bool Reingreso=FParse::Param(FCommandLine::Get(),TEXT("ReingresoPuertoQA"));
			if(Reingreso && !Arquero && Etapa>19)
			{
				const bool Juntos=GetWorld()->GetNumPlayerControllers()==2;
				if(!Juntos && !PruebaSubio){ PruebaSubio=true; Siguiente=Hora+.9f; }
				if(PruebaSubio && Juntos && !PruebaBajo){ PruebaBajo=true; Siguiente=Hora+.9f; }
				if(PruebaSubio && Siguiente>0 && Hora>Siguiente)
				{
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/(Juntos?TEXT("Vuelve.png"):TEXT("Sale.png")),true,false);
					Siguiente=0;
				}
			}
			const bool ComboQA=FParse::Param(FCommandLine::Get(),TEXT("RedComboQA"));
			const bool FuerteQA=FParse::Param(FCommandLine::Get(),TEXT("RedFuerteQA"));
			const bool ParryQA=FParse::Param(FCommandLine::Get(),TEXT("RedParryQA"));
			const bool GuardiaQA=ParryQA || FParse::Param(FCommandLine::Get(),TEXT("RedGuardiaQA"));
			const bool PasoRedQA=FParse::Param(FCommandLine::Get(),TEXT("RedPasoQA"));
			const bool CirculoQA=PasoRedQA || GuardiaQA || FuerteQA || ComboQA || FParse::Param(FCommandLine::Get(),TEXT("RedCirculoQA"));
			// -RedInvitadoQA: recorrido de Filo tal como lo ve el invitado, sea su personaje o el del compañero.
			if(!HasAuthority() && FParse::Param(FCommandLine::Get(),TEXT("RedInvitadoQA")))
			{
				auto* Suyo=Arquero ? (Capitan() ? Capitan()->Cuerpo.Get() : nullptr) : Cuerpo.Get();
				static FVector Previa=FVector::ZeroVector;
				static float Suma=0,Vuelta=0;
				static int32 Lapso=0;
				if(Suyo)
				{
					const FVector Raiz=Suyo->GetMesh()->GetComponentLocation();
					const float Avance=Previa.IsZero() ? 0.f : float((Raiz-Previa)|Suyo->GetActorForwardVector());
					if(FMath::Abs(Avance)<600){ Suma+=Avance; if(Avance<0) Vuelta-=Avance; }
					Previa=Raiz;
				}
				if(const int32 Ahora=int32(Hora*2); Ahora!=Lapso)
				{
					if(FMath::Abs(Suma)+Vuelta>1) UE_LOG(LogTemp,Display,TEXT("INVITADO_RED t=%.1f avance=%.1f retroceso=%.1f"),Ahora*.5f,Suma,Vuelta);
					Suma=Vuelta=0;
					Lapso=Ahora;
				}
			}
			if(FParse::Param(FCommandLine::Get(),TEXT("VisorRedQA")))
			{
				if(!InicioQA && (Arquero || GetWorld()->GetNumPlayerControllers()==2)) InicioQA=Hora;
				const float Toma=Hora-InicioQA;
				if(InicioQA && Toma>2 && !PasoQA)
				{
					const FVector PArcher(6320.577,-7226.234,-1094);
					if(HasAuthority() && !Arquero)
						for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
							if(It->Arquero && IsValid(It->Cuerpo))
								It->Cuerpo->TeleportTo(T.TransformPosition(PArcher),FRotator::ZeroRotator,false,true);
					const FVector Pos=Arquero?PArcher:FVector(6680,-7120,-1094);
					Cuerpo->TeleportTo(T.TransformPosition(Pos),FRotator::ZeroRotator,false,true);
					PasoQA=1;
				}
				if(PasoQA)
				{
					M=0;
					PC->SetControlRotation(FRotator(-13,Arquero?(Toma<9?105:180):-154,0));
					for(int I : {7,11})
						if(Toma>=I && Toma-Dt<I)
						{
							FVector O; FRotator R;
							PC->GetPlayerViewPoint(O,R);
							UE_LOG(LogTemp,Display,TEXT("VISOR_RED t=%d pos=%s cam=%s"),I,*T.InverseTransformPosition(Cuerpo->GetActorLocation()).ToString(),*T.InverseTransformPosition(O).ToString());
							FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Visor%d.png"),I),true,false);
						}
				}
			}
			else if(CirculoQA)
			{
				if(!Arquero && (GetWorld()->GetNumPlayerControllers()==2 || (!HasAuthority() && FParse::Param(FCommandLine::Get(),TEXT("RedInvitadoQA")))))
				{
					if(!InicioQA) InicioQA=Hora;
					const float Toma=Hora-InicioQA;
					if(Toma>2 && PasoQA==0)
					{
						if(HasAuthority()) Cuerpo->TeleportTo(T.TransformPosition(FVector(-3660,120,104)),FRotator(0,155,0));
						PC->SetControlRotation(FRotator(-16,155,0));
						PasoQA=1;
					}
					if(PasoRedQA)
					{
						if((Toma>3 && Toma<3.08f) || (Toma>3.22f && Toma<3.3f)) M|=32;
						if((Toma>5 && Toma<5.12f) || (Toma>6 && Toma<6.12f)) M|=8;
						if(HasAuthority() && Toma>9 && PasoQA==1)
						{
							const bool Gruta=FParse::Param(FCommandLine::Get(),TEXT("PasoGrutaQA"));
							const FVector BasePaso=Mina->DesfaseGruta()+FVector(5250,0,-700);
							if(Gruta)
								for(TActorIterator<AExploradorVeta> Otro(GetWorld());Otro;++Otro)
									if(Otro->Arquero && Otro->Cuerpo)
										Otro->Cuerpo->TeleportTo(T.TransformPosition(BasePaso+FVector(0,0,110)),FRotator::ZeroRotator);
							Cuerpo->TeleportTo(T.TransformPosition(Gruta?BasePaso+FVector(625,-310,110):FVector(-3630,-140,104)),FRotator(0,90,0));
							PC->SetControlRotation(FRotator(0,90,0));
							FActorSpawnParameters Params;
							Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
							if(auto* Rival=GetWorld()->SpawnActor<AMonstruoPrueba>(Cuerpo->GetActorLocation()+FVector(0,380,0),FRotator(0,-90,0),Params))
							{
								Rival->PausarHostilidad(false);
								Rival->SetActorTickEnabled(false);
								Rival->SetLifeSpan(4.f);
							}
							PasoQA=2;
						}
						if(Toma>10.8f && Toma<10.93f) M|=8;
					}
					else if(GuardiaQA)
					{
						if(Toma>3 && Toma<6.5f) M|=2;
						if(ParryQA && K->EnGuardia() && (PasoQA==1 || (PasoQA==2 && Toma>5.8f)))
						{
							FActorSpawnParameters Params;
							Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
							const FVector Pos=Cuerpo->GetActorLocation()+Cuerpo->GetActorForwardVector()*180;
							if(auto* Rival=GetWorld()->SpawnActor<AMonstruoPrueba>(Pos,FRotator::ZeroRotator,Params))
							{
								Rival->SetActorTickEnabled(false);
								Rival->SetLifeSpan(.55f);
								K->RecibirGolpe(Rival,10,false);
								UE_LOG(LogTemp,Display,TEXT("PARRY_RED servidor paso=%d guardia=%d vida=%.0f"),PasoQA,K->EnGuardia(),K->VidaActual());
							}
							++PasoQA;
						}
					}
					else if(FuerteQA)
					{
						if(Toma>4 && Toma<5.5f) M|=4;
						if(Toma>7 && PasoQA==1)
						{
							Cuerpo->TeleportTo(T.TransformPosition(FVector(-3660,120,1000)),FRotator(0,155,0));
							Cuerpo->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
							PasoQA=2;
						}
						if(Toma>7.1f && Toma<7.3f) M|=4;
						if(FuerteVisto!=FuerteRed)
						{
							UE_LOG(LogTemp,Display,TEXT("FUERTE_RED servidor=%d altura=%.0f"),FuerteRed,T.InverseTransformPosition(Cuerpo->GetActorLocation()).Z);
							FuerteVisto=FuerteRed;
						}
					}
					else if(ComboQA)
					{
						if((Toma>5 && Toma<7.15f) || (Toma>9.5f && Toma<9.65f)) M|=1;
						if(ComboRed!=ComboVisto && (ComboRed&0x8000))
						{
							UE_LOG(LogTemp,Display,TEXT("COMBO_RED servidor=%d"),(ComboRed&255)-1);
							FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Combo%d.png"),(ComboRed&255)-1),true,false);
						}
						ComboVisto=ComboRed;
					}
					else if(Toma>5 && Toma<5.23f) M|=16;
					if(!PasoRedQA && !GuardiaQA && !FuerteQA && !ComboQA && Toma>6.2f && PasoQA==1)
					{
						UE_LOG(LogTemp,Display,TEXT("ARO_QA servidor=1 activa=%d estelas=%d"),K->EnCirculo(),K->EstelasCirculo.Num());
						FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Aro.png"),true,false);
						PasoQA=2;
					}
				}
				if(Arquero)
				{
					auto* J=Capitan();
					auto* F=J && J->Cuerpo ? J->Cuerpo->FindComponentByClass<UKitFilo>() : nullptr;
					if(!ParryQA && GuardiaQA && F && (J->PosturaRed&1) && !InicioQA) InicioQA=Hora;
					if(GuardiaQA && F && InicioQA && PasoQA<3)
					{
						const float Marcas[]={2.6f,4.2f,7.8f};
						if(Hora-InicioQA>Marcas[PasoQA])
						{
							auto* Anim=J->Cuerpo->GetMesh()->GetAnimInstance();
							const bool Bucle=Anim && J->GuardiaVisual.IsValid() && Anim->Montage_IsPlaying(J->GuardiaVisual.Get());
							UE_LOG(LogTemp,Display,TEXT("GUARDIA_RED toma=%d estado=%d bucle=%d defensa=%d envainada=%d"),PasoQA,J->PosturaRed,Bucle,F->EnGuardia(),F->Equipo && F->Equipo->EstaEnvainada());
							FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Guardia%d.png"),PasoQA),true,false);
							++PasoQA;
						}
					}
					if(F && (J->Acciones&16) && !InicioQA) InicioQA=Hora;
					if(!GuardiaQA && F && InicioQA && PasoQA<3)
					{
						const float Marcas[]={1.2f,3.13f,4.f};
						if(Hora-InicioQA>Marcas[PasoQA])
						{
							int32 Trazos=0;
							for(TActorIterator<AEfectoTajo> It(GetWorld()); It; ++It)
								if(It->GetDistanceTo(J->Cuerpo)<500.f) ++Trazos;
							UE_LOG(LogTemp,Display,TEXT("ARO_QA toma=%d trazos=%d tiempo=%.2f fin=%.2f combate=%d"),PasoQA,Trazos,F->TiempoBurbuja,F->FinBurbuja,F->EnCirculo());
							FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Aro%d.png"),PasoQA),true,false);
							++PasoQA;
						}
					}
				}
			}
			else if(Disputa)
			{
				if(!Arquero && HasAuthority())
				{
					AExploradorVeta* Invitado=nullptr;
					for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
						if(It->Arquero && It->Iniciado && IsValid(It->Cuerpo)) Invitado=*It;
					if(Invitado && !InicioQA) InicioQA=Hora;
					if(PasoQA<4 && Hora>44.f && !PruebaBajo)
					{
						PruebaBajo=true;
						UE_LOG(LogTemp,Display,TEXT("DISPUTA_QA incompleta paso=%d"),PasoQA);
					}
					if(Invitado && PasoQA==0 && Hora-InicioQA>2)
					{
						Cuerpo->TeleportTo(T.TransformPosition(FVector(-4220,1480,104)),FRotator(0,35,0));
						Invitado->Cuerpo->TeleportTo(T.TransformPosition(FVector(-4220,1660,104)),FRotator(0,-35,0));
						PasoQA=1;
					}
					if(Invitado && PasoQA==1 && Hora-InicioQA>3)
					{
						for(TActorIterator<ACargaPatrulla> It(GetWorld());It;++It)
						{
							if(It->Valor!=70 || !It->Cerca(Cuerpo) || !It->Cerca(Invitado->Cuerpo)) continue;
							// Las dos solicitudes se resuelven en el mismo cuadro del servidor.
							DisputadaQA=*It;
							Invitado->Operar(Patrulla::Tomar,*It);
							Operar(Patrulla::Tomar,*It);
							const bool Unico=Invitado->EnMano.Get()==*It && !EnMano.IsValid() && It->Pieza->GetAttachParentActor()==Invitado->Cuerpo;
							UE_LOG(LogTemp,Display,TEXT("DISPUTA_QA pieza=%s unico=%d"),*It->GetName(),Unico);
							PasoQA=2;
							break;
						}
					}
					if(Invitado && PasoQA==2 && !PruebaSubio && Hora-InicioQA>3.65f)
					{
						PruebaSubio=true;
						FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Disputa.png"),true,false);
					}
					if(!Invitado && PasoQA==2 && DisputadaQA.IsValid() && DisputadaQA->Cerca(Cuerpo))
					{
						Operar(Patrulla::Tomar,DisputadaQA.Get());
						UE_LOG(LogTemp,Display,TEXT("DISPUTA_QA pieza=%s recuperada=%d"),*DisputadaQA->GetName(),
							EnMano==DisputadaQA && K->ManosOcupadas()>0);
						PasoQA=3;
						Siguiente=Hora+1;
					}
					if(PasoQA==3 && Hora>Siguiente)
					{
						FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Recuperada.png"),true,false);
						PasoQA=4;
					}
				}
				if(Arquero && K->ManosOcupadas() && !PruebaSubio)
				{
					PruebaSubio=true;
					UE_LOG(LogTemp,Display,TEXT("DISPUTA_QA invitado=1"));
					Siguiente=Hora+1;
				}
				if(Arquero && PruebaSubio && !PruebaBajo && Hora>Siguiente)
				{
					PruebaBajo=true;
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Ganada.png"),true,false);
				}
			}
			else if(FParse::Param(FCommandLine::Get(),TEXT("RedCarroQA")) && V)
			{
				if(!Arquero && Hora>1 && !V->Empujando()) V->Agarrar(Cuerpo);
				if(!Arquero && Hora>1)
					for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
						if(It->Arquero && It->Montado) V->Guiar(Cuerpo,0,1);
				if(Arquero && Hora>(FParse::Param(FCommandLine::Get(),TEXT("RedGestoQA")) ? 6.5f : 2.5f) && !PruebaSubio){AlternarAsiento();PruebaSubio=true;}
				if(Arquero && FParse::Param(FCommandLine::Get(),TEXT("ArcoVagonQA")))
				{
					if(Hora>3 && Hora<9.8f)
						PC->SetControlRotation(FRotator(-12,V->GetActorRotation().Yaw+(Hora<6 ? 68 : -34),0));
					for(int Toma : {5,8,11})
						if(Hora>=Toma && Hora-Dt<Toma)
							FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Vagon%d.png"),Toma),true,false);
				}
				if(Arquero && FParse::Param(FCommandLine::Get(),TEXT("SalidaCarroQA")))
				{
					if(FParse::Param(FCommandLine::Get(),TEXT("BotinEN"))) FOpcionesJE::Get().bIngles=true;
					if((Hora>5 && PasoQA==0) || (Hora>8 && PasoQA==1)){AlternarAsiento(); ++PasoQA;}
					if(Hora>4 && Hora<10) M=1;
					for(int Toma : {6,9})
					{
						if(Hora>=Toma && Hora-Dt<Toma)
						{
							UE_LOG(LogTemp,Display,TEXT("BAJADA_QA t=%d asiento=%d tensando=%d ayuda=%s"),Toma,K->bPasajero,K->Tensando,*Ayuda);
							FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Salida%d.png"),Toma),true,false);
						}
					}
				}
				else if(Arquero && Hora>10 && !PruebaBajo && !FParse::Param(FCommandLine::Get(),TEXT("GolpePasajeroQA"))){AlternarAsiento();PruebaBajo=true;}
			}
			else if(!FParse::Param(FCommandLine::Get(),TEXT("RedAPieQA")) && !FParse::Param(FCommandLine::Get(),TEXT("VisorRedQA")) && !CirculoQA && !Reingreso && !Disputa && !MinaQA && !VenenoQA && !Ensayo && Arquero && (!LlegadaQA || Hora>2) && Hora<(FParse::Param(FCommandLine::Get(),TEXT("RedGestoQA")) ? 2.f : 4.f) && !FParse::Param(FCommandLine::Get(),TEXT("RedLlenoQA")) && !FParse::Param(FCommandLine::Get(),TEXT("RedBotinQA"))) Cuerpo->AddMovementInput(FVector::ForwardVector);
			if(!FParse::Param(FCommandLine::Get(),TEXT("RedAPieQA")) && !FParse::Param(FCommandLine::Get(),TEXT("VisorRedQA")) && !CirculoQA && !Reingreso && !Disputa && !MinaQA && !VenenoQA && !Ensayo && Arquero && !Montado && Hora>4)
			{
				FVector Ojo; FRotator R;
				PC->GetPlayerViewPoint(Ojo,R);
				double Mejor=3000;
				for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
				{
					FVector A,B; float Radio;
					const double D=It->GetDistanceTo(Cuerpo);
					if(D<Mejor && It->EstaVivo() && It->CuerpoGolpeJE(A,B,Radio))
					{ Mejor=D; PC->SetControlRotation(((A+B)*.5-Ojo).Rotation()); }
				}
			}
			if(!FParse::Param(FCommandLine::Get(),TEXT("RedAPieQA")) && !FParse::Param(FCommandLine::Get(),TEXT("VisorRedQA")) && !CirculoQA && !Reingreso && !Disputa && !MinaQA && !VenenoQA && !Ensayo && Arquero && (!FParse::Param(FCommandLine::Get(),TEXT("RedCarroQA")) || Hora>10.5) && FMath::Fmod(Hora,1.4f)<1 && !FParse::Param(FCommandLine::Get(),TEXT("RedGestoQA"))) M|=1;
			static const bool MideQA=FParse::Param(FCommandLine::Get(),TEXT("RendimientoQA"));
			if(MideQA)
			{
				RendimientoVeta::Medir(GetWorld(),HasAuthority()?TEXT("ANFITRION"):TEXT("INVITADO"),Hora);
				if(FMath::Fmod(Hora,.5f)<.14f) M|=1;
			}
			// -GolpesFotos en patrulla: un acechador entre los dos, Filo lo corta y Archer le dispara.
			if(!Arquero && HasAuthority() && Hora>7 && GetWorld()->GetNumPlayerControllers()==2 && FParse::Param(FCommandLine::Get(),TEXT("GolpesFotos")))
			{
				static TWeakObjectPtr<AMonstruoPrueba> Rival;
				static float Vuelta=0;
				ACharacter* Otro=nullptr;
				for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(It->Arquero && IsValid(It->Cuerpo)) Otro=It->Cuerpo;
				if(Otro && (!Rival.IsValid() || !Rival->EstaVivo() || Hora>Vuelta))
				{
					Vuelta=Hora+3;
					if(!Rival.IsValid() || !Rival->EstaVivo())
						for(TActorIterator<AMonstruoPrueba> It(GetWorld());It;++It) if(It->EstaVivo() && !It->IsHidden()){ Rival=*It; break; }
					if(Rival.IsValid())
					{
						const FVector P=Otro->GetActorLocation()+Otro->GetActorForwardVector().GetSafeNormal2D()*380;
						Rival->SetActorLocation(P-FVector(0,0,Otro->GetDefaultHalfHeight()));
						Cuerpo->TeleportTo(P+Otro->GetActorRightVector()*150,FRotator::ZeroRotator,false,true);
					}
				}
				if(Rival.IsValid())
				{
					PC->SetControlRotation(FRotator(-14,(Rival->GetActorLocation()-Cuerpo->GetActorLocation()).Rotation().Yaw,0));
					if(FMath::Fmod(Hora,.4f)<.12f) M|=1;
				}
			}
			if(Arquero && FParse::Param(FCommandLine::Get(),TEXT("RedTempestadQA")))
			{
				// Simular el estado elegido y las mismas máscaras enviadas por el cliente.
				K->bFuego=Hora>=5 && Hora<10;
				M=(M&~32)|(K->bFuego?32:0);
				if(Hora>6.1f && Hora<6.35f) M=32|16;
				if(Hora>10.1f && Hora<10.35f) M=128|8;
			}
			if(LlegadaQA)
			{
				if(Arquero && Hora<2) { M=32; K->bFuego=true; }
				if(!Arquero && RelojEquipo==4) M=1;
				if(!Arquero && int(Hora)==7 && int(Hora-Dt)!=7)
				{
					K->RecibirGolpe(nullptr,20,true);
					K->RecibirVeneno(20);
					UE_LOG(LogTemp,Display,TEXT("LLEGADA_QA bloqueo=%d"),EnRampaInicial && K->VidaActual()==K->VidaMaxima() && RelojEquipo==0);
				}
				if(!Arquero && RelojEquipo==6 && !PruebaSubio)
				{
					PruebaSubio=true;
					const float Antes=K->VidaActual();
					K->RecibirGolpe(nullptr,10,true);
					UE_LOG(LogTemp,Display,TEXT("LLEGADA_QA vulnerable=%d"),!EnRampaInicial && K->VidaActual()<Antes);
				}
				if(!Arquero && RelojEquipo==8 && !PruebaBajo)
				{
					PruebaBajo=true;
					Cuerpo->TeleportTo(OrigenDesembarco,FRotator::ZeroRotator);
				}
			}
			// El invitado cierra a los 96 s de su propio reloj. Contar desde su llegada.
			const float FinCarga=InicioQA>0 ? InicioQA+104.f : 106.f;
			if(FParse::Param(FCommandLine::Get(),TEXT("RedAPieQA"))) {}
			else if(MideQA) { if(Hora>(EsInvitado?980:990)) GEngine->Exec(GetWorld(),TEXT("quit")); }
			else if(!EsInvitado && Hora>(EconomiaQA?(Reingreso ? 90.f : 65.f):Ensayo?FinCarga:FParse::Param(FCommandLine::Get(),TEXT("RedIriaQA"))?48.f:45.f)) GEngine->Exec(GetWorld(),TEXT("quit"));
			static const bool APieQA=FParse::Param(FCommandLine::Get(),TEXT("RedAPieQA"));
			if(!MideQA && !APieQA && EsInvitado && Hora>(FParse::Param(FCommandLine::Get(),TEXT("RedIriaQA"))?32:EconomiaQA?39:Ensayo?96:FParse::Param(FCommandLine::Get(),TEXT("CenitMaxQA"))?18:15)) GEngine->Exec(GetWorld(),TEXT("quit"));
			}
		}
#endif
#if !UE_BUILD_SHIPPING
		if(Arquero && FParse::Param(FCommandLine::Get(),TEXT("RedPausaQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) &&
			FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
		{
			auto* UI=GetWorld()->GetSubsystem<UInterfazJE>();
			const bool Retener=FParse::Param(FCommandLine::Get(),TEXT("RetenerRQA"));
			if(Retener) M=((Hora>4.4f && Hora<6.7f) || (Hora>8 && Hora<8.4f)) ? 16 : 0;
			else M=(Hora>=2 && Hora<5) || (Hora>=7 && Hora<8.5f) ? 1 : 0;
			if(UI && Hora>3.5f && PasoQA==0){ UI->PedirPausa(); PasoQA=1; }
			if(UI && Hora>5.5f && PasoQA==1){ UI->PedirReanudar(); PasoQA=2; }
			if(int(Hora)!=int(Hora-Dt) && (Retener ? (int(Hora)==6 || int(Hora)==9) : (int(Hora)==3 || int(Hora)==4 || int(Hora)==8)))
			{
				UE_LOG(LogTemp,Display,TEXT("PAUSA_QA t=%d menu=%d tensando=%d"),int(Hora),UInterfazJE::HayMenu(this),K->Tensando);
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Pausa%d.png"),int(Hora)),true,false);
			}
		}
#endif
#if !UE_BUILD_SHIPPING
		// Archer invitado: salto y tres toques en el aire dos veces. El tercero no debe hacer nada en ninguno de los dos extremos.
		if(Arquero && FParse::Param(FCommandLine::Get(),TEXT("RedBlinkQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) &&
			FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
		{
			M=0;
			const float Ronda=Hora<8 ? Hora-4 : Hora-8;
			if(Ronda>-.4f && Ronda<1.4f) Cuerpo->AddMovementInput(Cuerpo->GetActorForwardVector()*(Hora<8 ? 1 : -1));
			const float Toques[]={0,.35f,.65f,.95f};
			for(const float Toque:Toques)
			{
				if(Ronda>=Toque && Ronda-Dt<Toque) if(auto* J=Cast<AJeanErickCharacter>(Cuerpo)) J->DoJumpStart();
				if(Ronda>=Toque+.1f && Ronda-Dt<Toque+.1f) Cuerpo->StopJumping();
			}
			const float Fotos[]={.3f,.42f,.5f,.6f,1.1f};
			for(int32 I=0;I<5;++I)
				if(Hora<8 && FParse::Param(FCommandLine::Get(),TEXT("BlinkFotos")) && Ronda>=Fotos[I] && Ronda-Dt<Fotos[I])
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Blink%d.png"),I),true,false);
			if(int(Hora*4)!=int((Hora-Dt)*4) && Hora>3.5f && Hora<12)
				UE_LOG(LogTemp,Display,TEXT("BLINK_QA t=%.2f pos=%s cargas=%d"),Hora,*Cuerpo->GetActorLocation().ToCompactString(),K->CargasBlink());
		}
		if(Arquero && FParse::Param(FCommandLine::Get(),TEXT("RedCenitQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) &&
			FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
		{
			auto* UI=GetWorld()->GetSubsystem<UInterfazJE>();
			if(Hora>2 && PasoQA==0){ Cuerpo->Jump(); PasoQA=1; }
			if(Hora>2.24f && PasoQA==1){ Cuerpo->StopJumping(); PasoQA=2; }
			if(UI && Hora>3.6f && PasoQA==2){ UI->PedirPausa(); PasoQA=3; }
			if(UI && Hora>5 && PasoQA==3){ UI->PedirReanudar(); PasoQA=4; }
			if(Hora>9 && PasoQA==4){ Cuerpo->Jump(); PasoQA=5; }
			if(Hora>9.24f && PasoQA==5){ Cuerpo->StopJumping(); PasoQA=6; }
			const bool Maximo=FParse::Param(FCommandLine::Get(),TEXT("CenitMaxQA"));
			M=(Hora>2.28f && Hora<4.5f) || (Hora>9.28f && Hora<(Maximo?15.6f:11.6f)) ? 4 : 0;
			if(int(Hora)!=int(Hora-Dt) && (int(Hora)==3 || int(Hora)==6 || int(Hora)==11 || int(Hora)==13 || (Maximo && int(Hora)==16)))
			{
				UE_LOG(LogTemp,Display,TEXT("CENIT_QA t=%d carga=%.2f modo=%d"),int(Hora),K->TiempoCenit(),int(Cuerpo->GetCharacterMovement()->MovementMode));
				if(int(Hora)!=3) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Cenit%d.png"),int(Hora)),true,false);
			}
		}
#endif
#if !UE_BUILD_SHIPPING
		if(Arquero && FParse::Param(FCommandLine::Get(),TEXT("ArcoCargaQA")) &&
			FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
		{
			M=((Hora>2.45f && Hora<7.2f) || (Hora>8.f && Hora<9.f)) ? 1 : 0;
			for(float Toma : {2.88f,4.2f,6.55f,8.84f})
				if(Hora>=Toma && Hora-Dt<Toma)
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Arco%d.png"),int(Toma)),true,false);
		}
		if(Arquero && FParse::Param(FCommandLine::Get(),TEXT("HumoCargaQA")) &&
			FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
		{
			M=((Hora>4.15f && Hora<7.2f) || (Hora>8.4f && Hora<8.8f)) ? 2 : 0;
			if((Hora>5.85f && Hora-Dt<=5.85f) || (Hora>9.1f && Hora-Dt<=9.1f))
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/(Hora<7?TEXT("Carga.png"):TEXT("Nueva.png")),true,false);
		}
#endif
#if !UE_BUILD_SHIPPING
		ProbarVadoRed(Hora,K,PC,M);
		ProbarGiroRed(Hora,K,PC,M);
		ProbarBrasaRed(Hora,K,PC,M);
#endif
		const bool Interfaz=UInterfazJE::HayMenu(this) || K->RuedaSocial.IsValid() || K->ControlBloqueado();
		// Al reanudar, una tecla sostenida desde el menú no es una pulsación nueva.
		// Conservar sprint, dirección y la selección elemental persistente de Archer.
		K->EsperandoSoltarRed&=M;
		if(Interfaz)
		{
			K->EsperandoSoltarRed=M & (Arquero ? 0x1f : 0x3f);
			M=Arquero ? M&32 : 0;
		}
		else M&=~K->EsperandoSoltarRed;
		Espera-=Dt;
		if(Anterior!=M || InterfazAnterior!=Interfaz || Espera<=0)
		{
			Enviar(M,Interfaz);
			InterfazAnterior=Interfaz;
			Anterior=M;
			Espera=.06f;
		}
		K->EntradaRed=M;
	}
	else if(HasAuthority())
	{
		// Una interrupción de la entrada no equivale a soltar una flecha cargada.
		K->SuspenderEntradaRed=InterfazRemota || Hora-Ultimo>.35f;
		if(Hora-Ultimo>.35f) Acciones=Pulsadas=0;
		if(Arquero && Hora-Ultimo<=.35f) K->bFuego=(Acciones&32)!=0;
		K->EntradaRed=Acciones|Pulsadas;
		Pulsadas=0;
	}
#if !UE_BUILD_SHIPPING
	if(Arquero && FParse::Param(FCommandLine::Get(),TEXT("HumoCargaQA")) &&
		FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")) &&
		int(Hora*2)!=int((Hora-Dt)*2) && Hora>=4 && Hora<(Local ? 10.f : 20.f) && (Local || HasAuthority()))
		UE_LOG(LogTemp,Display,TEXT("HUMOCARGA autoridad=%d t=%.2f manos=%d entrada=%d cd=%.2f"),HasAuthority(),Hora,K->ManosOcupadas(),K->EntradaRed,K->CdHumo);
	if(Arquero && FParse::Param(FCommandLine::Get(),TEXT("RetenerRQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA"))
		&& int(Hora)!=int(Hora-Dt) && (Local || HasAuthority()))
		UE_LOG(LogTemp,Display,TEXT("RETENER_R autoridad=%d t=%d entrada=%d cd=%.2f"),HasAuthority(),int(Hora),K->EntradaRed,K->CdCirculo);
#endif
	if(HasAuthority())
	{
		Salud=K->VidaActual();
		SaludMaxima=K->VidaMaxima();
		if(K->DatosPartida())
		{
			Bajas=K->DatosPartida()->Bajas();
			RelojEquipo=FMath::FloorToFloat(K->DatosPartida()->Tiempo());
			UbicacionFilo=Cuerpo->GetActorLocation();
			if(EsFilo())
			{
				PosturaRed=(K->EnGuardia()?1:0) | (K->Equipo && !K->Equipo->EstaEnvainada()?2:0);
				const auto* Ataque=K->Combate.Get();
				FuerteRed=0;
				if(Ataque && Ataque->Atacando())
				{
					if(Ataque->SerieActual()==ESerieAtaqueJE::Pesado) FuerteRed=VisualFilo::Pesado;
					if(Ataque->SerieActual()==ESerieAtaqueJE::Aereo) FuerteRed=VisualFilo::Picada;
					if(FuerteRed)
					{
						if(Ataque->Cargando() || Ataque->EsperandoPiso()) FuerteRed|=VisualFilo::Pausa;
						if(Ataque->EmitioTajo()) FuerteRed|=VisualFilo::Tajo;
						if(Ataque->AbrioGolpe()) FuerteRed|=VisualFilo::Impacto;
					}
				}
				ComboRed=0;
				if(Ataque && Ataque->Atacando() && Ataque->SerieActual()==ESerieAtaqueJE::Ligero &&
					Ataque->Arma && Ataque->Arma->ComboLigero.IsValidIndex(Ataque->PasoActual()))
				{
					const int32 Cadencia=FMath::Clamp(FMath::RoundToInt(Ataque->RitmoActual()*25.f),1,127);
					ComboRed=(Ataque->PasoActual()+1) | (Cadencia<<8) | (Ataque->EmitioTajo()?0x8000:0);
				}
				CirculoRed=K->EnCirculo() ? FMath::Clamp(FMath::RoundToInt(K->TiempoCirculo*10.f)+1,1,255) : 0;
			}
			else if(Arquero)
			{
				Impactos=K->ImpactosArcher();
				auto* Anim=Cuerpo->GetMesh()->GetAnimInstance();
				auto* Mont=Anim ? Anim->GetCurrentActiveMontage() : nullptr;
				auto* Clip=Mont ? Mont->GetFirstAnimReference() : nullptr;
				AccionArco=K->Tensando ? 1 : !Clip ? 0 : Clip==K->AnimSoltarArco ? 2 :
					Clip==K->AnimRepliegue ? 3 : Clip==K->AnimCielo ? 4 : Clip==K->AnimDaga ? 5 : 0;
			}
		}
		Montado=K->bPasajero;
	}
	else
	{
		if(K->DatosPartida()) K->DatosPartida()->SincronizarTiempoPatrulla(RelojEquipo);
		if(Local && Salud<=0 && !K->EstaMuerto()) K->Morir();
		if(Local && K->EstaMuerto()) K->Muerto=Salud>0 ? .001f : FMath::Max(.25f,K->Muerto);
		if(!FMath::IsNearlyEqual(Salud,K->VidaActual())) K->FijarVida(Salud);
		if(!Local)
		{
			// Al entrar con una base móvil ya asignada, puede llegar primero el movimiento
			// relativo al suelo. Corregir también si el proxy ya está cayendo.
			const double Desfase=FVector::Dist(Cuerpo->GetActorLocation(),UbicacionFilo);
			// No competir con la interpolación de CharacterMovement por paquetes desfasados.
			DesfasePersistente=Desfase>45 && !Mina->EnMarcha && Cuerpo->GetVelocity().IsNearlyZero() ?
				DesfasePersistente+Dt : 0.f;
			if(!UbicacionFilo.IsNearlyZero() && (Desfase>1800 || DesfasePersistente>.35f))
			{
				if(Desfase>600)
				{
					Cuerpo->SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
					Cuerpo->GetCharacterMovement()->StopMovementImmediately();
				}
				Cuerpo->SetActorLocation(UbicacionFilo,false,nullptr,ETeleportType::TeleportPhysics);
			}
			// El proxy suaviza al conductor con retraso respecto del vagón. Mientras empuja,
			// dibujar su malla con la misma muestra de red, sin mover la cápsula.
			if(Conduce && V && !CarroPos.IsNearlyZero() && !UbicacionFilo.IsNearlyZero())
			{
				const FQuat Giro=FRotator(0,CarroYaw,0).Quaternion();
				Cuerpo->GetMesh()->SetWorldLocationAndRotation(UbicacionFilo+Giro.RotateVector(Cuerpo->GetBaseTranslationOffset()),
					Giro*Cuerpo->GetBaseRotationOffset());
			}
			else if(K->bEmpujaCarga)
				Cuerpo->GetMesh()->SetRelativeLocationAndRotation(Cuerpo->GetBaseTranslationOffset(),Cuerpo->GetBaseRotationOffset());
			K->bEmpujaCarga=Conduce;
		}
		if(!Local && Arquero && ArcoVisto==1 && AccionArco==1 && K->PoseTiro.IsValid())
		{
			auto* Anim=Cuerpo->GetMesh()->GetAnimInstance();
			if(Anim && Anim->Montage_GetPosition(K->PoseTiro.Get())>.65f)
				Anim->Montage_Pause(K->PoseTiro.Get());
		}
		if(!Local && Arquero && ArcoVisto!=AccionArco)
		{
			ArcoVisto=AccionArco;
			if(auto* Anim=Cuerpo->GetMesh()->GetAnimInstance())
			{
				if(K->PoseTiro.IsValid()) Anim->Montage_Stop(.08f,K->PoseTiro.Get());
				if(ArcoVisto==1 && K->AnimTensar)
					K->PoseTiro=Anim->PlaySlotAnimationAsDynamicMontage(K->AnimTensar,TEXT("DefaultSlot"),.08f,.1f,1.f);
				if(ArcoVisto==2) K->TocarAnim(K->AnimSoltarArco,1.f,.025f,.1f);
				if(ArcoVisto==3) K->TocarAnim(K->AnimRepliegue,1.f,.035f,.095f);
				if(ArcoVisto==4) K->TocarAnim(K->AnimCielo,1.27f,.04f,.12f);
				if(ArcoVisto==5) K->TocarAnim(K->AnimDaga,1.65f,.035f,.115f);
			}
		}
		if(Papel==2 && Latidos>1 && PuertasVistas!=PuertasVado.Numero)
		{
			PuertasVistas=PuertasVado.Numero;
			K->VerPuertasVado(PuertasVado);
		}
		if(!Local && EsFilo())
		{
			// El proxy no tiene controlador. Reproducir solo la parte visual del ataque
			// confirmado por el servidor, sin iniciar daño, invulnerabilidad ni enfriamiento.
			const bool Activo=CirculoRed && Salud>0 && !Conduce;
			const bool Guardia=(PosturaRed&1) && Hora>=FinRespuestaVisual && Salud>0 && !Conduce && !Montado && !Activo;
			if(K->Equipo)
			{
				const bool Hoja=((PosturaRed&2) || Hora<FinRespuestaVisual) && Salud>0;
				K->SinUsarKatana=Hoja ? 0.f : 10.f;
				K->Equipo->Envainar(!Hoja);
			}
			// Solo el montaje de esta guardia puede interrumpirse al soltar. Nunca
			// activar la defensa del proxy ni detener otro ataque del mismo slot.
			if(auto* Anim=Cuerpo->GetMesh()->GetAnimInstance())
			{
				if(Guardia && K->AnimGuardia && !GuardiaVisual.IsValid())
					GuardiaVisual=Anim->PlaySlotAnimationAsDynamicMontage(K->AnimGuardia,TEXT("DefaultSlot"),.07f,.15f,1.f,1000);
				else if(!Guardia && GuardiaVisual.IsValid())
				{
					Anim->Montage_Stop(.15f,GuardiaVisual.Get());
					GuardiaVisual.Reset();
				}
			}
			if(Activo)
			{
				K->CentroCirculo=Cuerpo->GetActorLocation()-FVector(0,0,Cuerpo->GetDefaultHalfHeight()-3.f);
				if(!bViendoCirculo)
				{
					K->RumboCortes=FMath::DegreesToRadians(Cuerpo->GetActorRotation().Yaw);
					K->TiempoBurbuja=FMath::Max(0.f,K->DuracionCirculo-(CirculoRed-1)*.1f);
					K->FinBurbuja=0;
					K->MostrarBurbuja(true);
				}
				K->ActualizarBurbuja(bViendoCirculo ? Dt : 0.f,true);
			}
			else if(bViendoCirculo)
			{
				if(Salud>0 && !Conduce)
				{
					K->FinBurbuja=.35f;
					K->TocarAnim(K->AnimCirculoFinal,1.1f,.05f,.25f);
				}
				else K->MostrarBurbuja(false);
			}
			bViendoCirculo=Activo;
			if(!Activo && K->FinBurbuja>0) K->ActualizarBurbuja(Dt,true);
			if(!Activo && !Guardia && !Conduce && !K->EstaMuerto())
			{
				// Mantener ataque no produce más flancos de entrada. Seguir el paso que
				// realmente empezó en el servidor, incluso si fue un ataque en cola.
				const int32 Indice=(ComboRed&255)-1;
				if(ComboRed!=ComboVisto && K->Combate && K->Combate->Arma &&
					K->Combate->Arma->ComboLigero.IsValidIndex(Indice))
				{
					const auto& Paso=K->Combate->Arma->ComboLigero[Indice];
					const float Ritmo=((ComboRed>>8)&127)*.04f;
					const bool Nuevo=(ComboVisto&255)!=(ComboRed&255) || ((ComboVisto&0x8000) && !(ComboRed&0x8000));
					if(Nuevo)
					{
						K->TocarMontaje(Paso.Montaje,Ritmo,Paso.Seccion);
						// El avance del compañero llega por red: la raíz del clip no debe sumarlo otra vez.
						if(auto* Anim=Cuerpo->GetMesh()->GetAnimInstance(); Anim && Paso.bAvanceRaiz)
							Anim->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
					}
					if((ComboRed&0x8000) && (Nuevo || !(ComboVisto&0x8000)))
					{
						K->TajoDelCombo(FMath::Clamp(Paso.Visual,0,2));
#if !UE_BUILD_SHIPPING
						if(FParse::Param(FCommandLine::Get(),TEXT("RedComboQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
						{
							UE_LOG(LogTemp,Display,TEXT("COMBO_RED paso=%d ritmo=%.2f local=%d"),Indice,Ritmo,K->Combate->Atacando());
							FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Combo%d.png"),Indice),true,false);
						}
#endif
					}
				}
			}
			// Solo animación y efectos. La posición y el golpe llegan del servidor.
			// La malla del proxy interpola la caída por detrás de la cápsula.
			// Retener el impacto visual como máximo 150 ms sin modificar la simulación.
			uint8 VisualActual=FuerteRed;
			if((FuerteRed&VisualFilo::Tipo)==VisualFilo::Picada && (FuerteRed&VisualFilo::Impacto) &&
				!(FuerteVisto&VisualFilo::Impacto) && EsperaVisualPiso<.15f &&
				(Cuerpo->GetMesh()->GetComponentLocation().Z > UbicacionFilo.Z-Cuerpo->GetDefaultHalfHeight()+18.f ||
				 Cuerpo->GetCharacterMovement()->IsFalling()))
			{
				EsperaVisualPiso+=Dt;
				VisualActual=FuerteVisto;
			}
			else EsperaVisualPiso=0.f;
			if(FuerteVisto!=VisualActual && K->Combate && K->Combate->Arma)
			{
				using namespace VisualFilo;
				auto* Anim=Cuerpo->GetMesh()->GetAnimInstance();
				const uint8 Clase=VisualActual&Tipo;
				const uint8 Previa=FuerteVisto&Tipo;
				const auto* Arma=K->Combate->Arma.Get();
				const auto& Pasos=(Clase ? Clase : Previa)==Picada ? Arma->AtaqueAereo : Arma->ComboPesado;
				if(Anim && !Pasos.IsEmpty())
				{
					const auto& Paso=Pasos[0];
					const uint8 Antes=Clase==Previa ? FuerteVisto : 0;
					if(!Clase || Activo || Conduce || K->EstaMuerto())
					{
						if((FuerteVisto&Pausa) && Paso.Montaje) Anim->Montage_Stop(.1f,Paso.Montaje);
					}
					else
					{
						if(!Antes) K->TocarMontaje(Paso.Montaje,Paso.Velocidad,Paso.Seccion);
						if(Paso.Montaje && ((VisualActual^Antes)&Pausa))
						{
							if(VisualActual&Pausa) Anim->Montage_Pause(Paso.Montaje);
							else Anim->Montage_Resume(Paso.Montaje);
						}
						if((VisualActual&Tajo) && !(Antes&Tajo)) K->TajoDelCombo(FMath::Clamp(Paso.Visual,0,2));
						if((VisualActual&Impacto) && !(Antes&Impacto) && K->Combate->AlAbrirGolpe)
							K->Combate->AlAbrirGolpe(Paso,Clase==Picada ? ESerieAtaqueJE::Aereo : ESerieAtaqueJE::Pesado);
					}
#if !UE_BUILD_SHIPPING
					if(FParse::Param(FCommandLine::Get(),TEXT("RedFuerteQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
					{
						UE_LOG(LogTemp,Display,TEXT("FUERTE_RED estado=%d combate=%d"),VisualActual,K->Combate->Atacando());
						if(VisualActual&(Pausa|Impacto))
							{
								const FString Ruta=FPaths::ProjectSavedDir()/FString::Printf(TEXT("Fuerte%d.png"),VisualActual);
								FTimerHandle Foto;
								GetWorld()->GetTimerManager().SetTimer(Foto,[Ruta](){ FScreenshotRequest::RequestScreenshot(Ruta,true,false); },.075f,false);
							}
					}
#endif
				}
			}
			FuerteVisto=VisualActual;
			ComboVisto=ComboRed;
			Anterior=Acciones;
		}
		if(!EsInvitado) Mina->RecibirVias(ViasActivas);
		if(!EsInvitado && V && !CarroPos.IsNearlyZero())
		{
			V->SetActorLocationAndRotation(CarroPos,FRotator(0,CarroYaw,0));
			V->MostrarRodaje(CarroRodaje);
		}
		if(V && Montado!=K->bPasajero)
		{
			if(Montado) V->Montar(Cuerpo,true);
			else V->Bajar(true);
		}
	}
#if !UE_BUILD_SHIPPING
	if(Arquero && V && K->ArmasArcher.Num()==5 && FParse::Param(FCommandLine::Get(),TEXT("ArcoVagonQA")) &&
		FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")) &&
		int(Hora)!=int(Hora-Dt) && (K->bPasajero || int(Hora)==11))
	{
		const auto* Arco=K->ArmasArcher[0].Get();
		const auto Limites=Arco->Bounds.GetBox();
		UE_LOG(LogTemp,Display,TEXT("ARCO_VAGON autoridad=%d t=%d sentado=%d altura=%.1f mano=%.1f"),HasAuthority(),int(Hora),K->bPasajero,
			Limites.Min.Z-V->GetActorLocation().Z,FVector::Dist(Arco->GetComponentLocation(),Cuerpo->GetMesh()->GetSocketLocation(TEXT("hand_l"))));
	}
	if(GolpePasajeroQA && int(TiempoQA)!=int(TiempoQA-Dt) && (int(TiempoQA)==1 || int(TiempoQA)==3))
	{
		UE_LOG(LogTemp,Display,TEXT("PASAJERO_QA t=%d autoridad=%d pos=%s vida=%.1f asiento=%d unido=%d"),int(TiempoQA),HasAuthority(),*T.InverseTransformPosition(Cuerpo->GetActorLocation()).ToString(),Salud,K->bPasajero,Cuerpo->GetAttachParentActor()!=nullptr);
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Pasajero%d.png"),int(TiempoQA)),true,false);
	}
	if(FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && int(Hora)!=int(Hora-Dt))
	{
		if(Local && Arquero && FParse::Param(FCommandLine::Get(),TEXT("PruebaBocinaRed")) &&
			FParse::Param(FCommandLine::Get(),TEXT("RedCarroQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")) &&
			(int(Hora)==1 || int(Hora)==4 || int(Hora)==5 || int(Hora)==7 || int(Hora)==12))
		{
			UE_LOG(LogTemp,Display,TEXT("BOCINA_QA t=%d asiento=%d"),int(Hora),K->bPasajero);
			PedirBocina();
		}
		if(!Arquero && V && FParse::Param(FCommandLine::Get(),TEXT("RedCarroQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
		{
			if(Conduce && FParse::Param(FCommandLine::Get(),TEXT("ArcoVagonQA")))
			{
				const auto Punto=[&](const TCHAR* H){return V->GetActorTransform().InverseTransformPosition(Cuerpo->GetMesh()->GetSocketLocation(H));};
				UE_LOG(LogTemp,Display,TEXT("MANGO_QA t=%d servidor=%d dedo=%s muneca=%s der=%s base=%s"),int(Hora),HasAuthority(),
					*Punto(TEXT("middle_01_l")).ToString(),*Punto(TEXT("hand_l")).ToString(),*Punto(TEXT("middle_01_r")).ToString(),
					*V->GetActorTransform().InverseTransformPosition(Cuerpo->GetMesh()->GetComponentLocation()).ToString());
			}
			UE_LOG(LogTemp,Display,TEXT("RODAJE_QA t=%d servidor=%d recibido=%d aplicado=%d pos=%s"),int(Hora),HasAuthority(),CarroRodaje,V->RodajeRed(),*T.InverseTransformPosition(V->GetActorLocation()).ToString());
		}
		if(Local && FParse::Param(FCommandLine::Get(),TEXT("PazRedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
		{
			int Total=0,Detenidos=0,Cajas=0;
			for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
			{
				++Total;
				if(It->IsHidden() && !It->EstaVivo() && !It->IsActorTickEnabled() && !It->GetActorEnableCollision()) ++Detenidos;
			}
			for(TActorIterator<ABotinRedVeta> It(GetWorld());It;++It) if(It->Tipo>=3 && It->Tipo<6) ++Cajas;
			UE_LOG(LogTemp,Display,TEXT("PAZ_RED t=%d activo=%d detenidos=%d total=%d cofres=%d"),int(Hora),Mina->Pacifico(),Detenidos,Total,Cajas);
			if(Arquero && (int(Hora)==3 || int(Hora)==8 || int(Hora)==13))
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Paz%d.png"),int(Hora)),true,false);
		}
		int Enemigos=0;
		for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It) if(It->EstaVivo()) ++Enemigos;
		UE_LOG(LogTemp,Display,TEXT("RED_QA t=%.1f archer=%d pos=%s vida=%.1f entrada=%d enemigos=%d asiento=%d"),Hora,Arquero,
			*T.InverseTransformPosition(Cuerpo->GetActorLocation()).ToString(),Salud,Acciones,Enemigos,K->bPasajero);
		if(FParse::Param(FCommandLine::Get(),TEXT("RedLlegadaQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
		{
			const auto* J=Capitan();
			if(Arquero) UE_LOG(LogTemp,Display,TEXT("EFECTOS_QA fuego=%d sangre=%d saltos=%d"),Impactos.Fuego,Impactos.Sangrado,Impactos.Saltos);
			UE_LOG(LogTemp,Display,TEXT("LLEGADA_QA t=%d archer=%d rampa=%d vida=%.1f equipo=%.0f propio=%.2f"),
				int(Hora),Arquero,EnRampaInicial,Salud,J?J->RelojEquipo:-1.f,K->DatosPartida()?K->DatosPartida()->Tiempo():-1.f);
			if(Local && ((Arquero && (int(Hora)==1 || int(Hora)==8 || int(Hora)==9)) || (!Arquero && J && (J->RelojEquipo==2 || J->RelojEquipo==9))))
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Llegada%d.png"),int(Hora)),true,false);
		}
		if(Local && !FParse::Param(FCommandLine::Get(),TEXT("RedCenitQA")) && ((Arquero && int(Hora)==7) || (!Arquero && int(Hora)==16))) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Red.png"),true,false);
	}
#endif
}
