#include "CuerpoJE.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimNodeBase.h"
#include "FiloAnimInstance.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "KitFilo.h"

namespace
{
	TAutoConsoleVariable<int32> CvTodo(TEXT("je.Cuerpo"),1,TEXT("Mecanica del cuerpo de los personajes. 0 deja la animacion sin esta capa"));
	TAutoConsoleVariable<float> CvZancada(TEXT("je.Cuerpo.Zancada"),1.f,TEXT("Alarga o acorta el paso para que siga la velocidad real"));
	TAutoConsoleVariable<float> CvContragiro(TEXT("je.Cuerpo.Contragiro"),1.f,TEXT("Cadera y hombros girando al contrario al andar y correr"));
	TAutoConsoleVariable<float> CvPeso(TEXT("je.Cuerpo.Peso"),1.f,TEXT("Traslado del peso hacia el pie que apoya"));
	TAutoConsoleVariable<float> CvCola(TEXT("je.Cuerpo.Cola"),1.f,TEXT("Torso, cabeza y brazos llegan tarde al arrancar, frenar y girar"));
	TAutoConsoleVariable<float> CvInclinacion(TEXT("je.Cuerpo.Inclinacion"),1.f,TEXT("Inclinacion del torso hacia dentro de la curva"));
	TAutoConsoleVariable<float> CvPendiente(TEXT("je.Cuerpo.Pendiente"),1.f,TEXT("Pies y torso segun la inclinacion del suelo"));
	TAutoConsoleVariable<float> CvAire(TEXT("je.Cuerpo.Aire"),1.f,TEXT("Pose del salto segun la velocidad vertical y preparacion del aterrizaje"));
	TAutoConsoleVariable<float> CvAterrizaje(TEXT("je.Cuerpo.Aterrizaje"),1.f,TEXT("Hundimiento al caer segun la fuerza del impacto"));
	TAutoConsoleVariable<float> CvAtaque(TEXT("je.Cuerpo.Ataque"),1.f,TEXT("La cadera se adelanta al torso en los ataques"));
	TAutoConsoleVariable<float> CvGolpe(TEXT("je.Cuerpo.Golpe"),1.f,TEXT("Sacudida del cuerpo al recibir un golpe"));
	TAutoConsoleVariable<float> CvFundido(TEXT("je.Cuerpo.Fundido"),1.f,TEXT("Funde los saltos de pose por inercia (0 o 1)"));
	TAutoConsoleVariable<float> CvAgarre(TEXT("je.Cuerpo.Agarre"),1.f,TEXT("La mano izquierda no suelta el mango"));
	TAutoConsoleVariable<float> CvCaida(TEXT("je.Cuerpo.Caida"),1.f,TEXT("Caida fisica del cuerpo al morir (0 o 1)"));

	float Hacia(float A,float B,float Ritmo,float Dt) { return FMath::Lerp(A,B,1.f-FMath::Exp(-Ritmo*Dt)); }
	/** Giro que inclina lo que apunta hacia arriba en la direccion T (malla). |T| son grados. */
	FQuat Inclinar(const FVector& T)
	{
		const FVector Eje(-T.Y,T.X,0);
		const double G=Eje.Size();
		return G<1.e-3 ? FQuat::Identity : FQuat(Eje/G,FMath::DegreesToRadians(G));
	}
	FQuat Guinar(float Grados) { return FQuat(FVector::UpVector,FMath::DegreesToRadians(Grados)); }
	float GuinadaDe(const FQuat& Q) { return float(FMath::RadiansToDegrees(2.*FMath::Atan2(Q.Z,Q.W))); }
}

// Cadera, hombros, peso, aire, zancada, inclinacion, ataque. Giro ya trae su carrera, su ritmo y su inclinacion (PoseVado): solo recibe
// el aire, la caida, los pies y los golpes.
const FCuerpoJE::FPerfil FCuerpoJE::Perfiles[5]={
	{ .8f, .7f, .8f, 1.f, 1.f, .8f, 1.f },     // Filo
	{ 1.f, .9f, 1.f, 1.f, 1.f, .8f, .4f },     // Archer
	{ .8f, .7f, .8f, .9f, 1.f, 1.f, .6f },     // Vado
	{ .6f, .8f, 1.3f, .35f, 1.f, .7f, .7f },   // Brasa
	{ 0.f, 0.f, 0.f, .8f, 0.f, 0.f, 0.f },     // Giro
};

bool FCuerpoJE::Encendida() { return CvTodo.GetValueOnAnyThread()!=0; }
float FCuerpoJE::Caida() { return Encendida() ? FMath::Clamp(CvCaida.GetValueOnAnyThread(),0.f,1.f) : 0.f; }

void FCuerpoJE::FMuelle::Ir(const FVector& Meta,float Hz,float Freno,float Dt)
{
	// Pasos fijos: el resorte se comporta igual a 30 que a 144 cuadros por segundo.
	const float W=2.f*PI*Hz;
	const int32 N=FMath::Clamp(FMath::CeilToInt(Dt*240.f),1,24);
	const float P=Dt/N;
	for(int32 I=0;I<N;++I)
	{
		V+=((Meta-X)*W*W-V*(2.f*Freno*W))*P;
		X+=V*P;
	}
}

void FCuerpoJE::Reiniciar()
{
	Torso.Parar(); Brazos.Parar(); Lado.Parar(); Choque.Parar(); ChoqueCabeza.Parar();
	Cruda.Reset(); Ultima.Reset(); Resto.Reset();
	EdadFundido=1.f; PesoFundido=1.f;
	EdadCaida=10.f; Hondo=0; Fuerza=0;
	Escala=1.f; VelClip=0; PieBajo=INDEX_NONE; Apoyo=0;
	bPecho=false; GiroPecho=0; Llega=0; Marcha=0; PesoAire=0; PesoAtaque=0;
	NormalSuave[0]=NormalSuave[1]=FVector::UpVector;
	AcelMalla=FVector::ZeroVector;
	bHayVel=false;
	Golpes=MAX_uint32;
	bImpulso=false;
}

void FCuerpoJE::Preparar(const UAnimInstance* Instancia,const UKitFilo* Kit)
{
	const auto* Anim=Cast<UFiloAnimInstance>(Instancia);
	const auto* Dueno=Instancia ? Cast<ACharacter>(Instancia->GetOwningActor()) : nullptr;
	const bool Antes=bActiva;
	bActiva=Encendida() && Anim && Kit && Dueno;
	if(!bActiva) { if(Antes) Reiniciar(); return; }
	if(Quien!=Kit->IdPersonaje()) { Quien=Kit->IdPersonaje(); Reiniciar(); }
	Aj.Zancada=CvZancada.GetValueOnGameThread();
	Aj.Contragiro=CvContragiro.GetValueOnGameThread();
	Aj.Peso=CvPeso.GetValueOnGameThread();
	Aj.Cola=CvCola.GetValueOnGameThread();
	Aj.Inclinacion=CvInclinacion.GetValueOnGameThread();
	Aj.Pendiente=CvPendiente.GetValueOnGameThread();
	Aj.Aire=CvAire.GetValueOnGameThread();
	Aj.Aterrizaje=CvAterrizaje.GetValueOnGameThread();
	Aj.Ataque=CvAtaque.GetValueOnGameThread();
	Aj.Golpe=CvGolpe.GetValueOnGameThread();
	Aj.Fundido=CvFundido.GetValueOnGameThread();
	Aj.Agarre=CvAgarre.GetValueOnGameThread();

	VelMundo=Dueno->GetVelocity();
	Actor=Dueno->GetActorQuat();
	Rapidez=Anim->Velocidad;
	Rumbo=Anim->Direccion;
	// Del movimiento y no de la animacion: esto corre antes que ella y al tocar el suelo su dato llega un cuadro tarde, con la caida ya en cero.
	bSuelo=!Dueno->GetCharacterMovement()->IsFalling();
	bMontaje=Anim->IsAnyMontagePlaying();
	AlfaPies=Anim->AlfaPiesIK;
	SoloTorso=Anim->PesoSoloTorso;
	LlegaSuelo=Anim->TiempoSuelo;
	bVuelta=Anim->EstadoLocomocion()==TEXT("DobleSalto");
	for(int32 I=0;I<2;++I)
	{
		const FVector N=Actor.UnrotateVector(Anim->NormalPie[I]);
		Normal[I]=FVector(-N.Y,N.X,N.Z);
	}
	Ataque=Anim->GetSlotMontageGlobalWeight(TEXT("DefaultSlot"));
	Cuerpo=Anim->GetSlotMontageGlobalWeight(TEXT("CuerpoCompleto"));
	const bool Caido=Kit->EstaMuerto();
	bLibre=!Kit->bPasajero && !Kit->bEmpujaCarga && !Caido && Kit->TiempoCenit()<=0.f;
	FVector Blanco;
	const bool Manos=Kit->ManosOcupadas()>0 || Kit->Trabajo.bActivo || Kit->Trabajo.Peso[0]>.01f || Kit->Trabajo.Peso[1]>.01f;
	bBrazosLibres=!Manos && !Kit->EnGuardia() && !(Kit->EsArcher() && (Kit->ArcoApuntado>.05f || Kit->BlancoVisual(Blanco)));
	bDosManos=Kit->EsFilo() && Kit->EnArmas() && !Manos;
	bGira=(!Kit->EsFilo() || Kit->EnArmas()) && !Manos && !Kit->Esquivando();
	// Todos los avisos de herida, del jugador local y del invitado, pasan por este contador y este rumbo.
	if(Golpes==MAX_uint32) Golpes=Kit->GolpesRecibidos;
	else if(Golpes!=Kit->GolpesRecibidos)
	{
		Golpes=Kit->GolpesRecibidos;
		const FVector D=Actor.UnrotateVector(-FRotator(0,Kit->RumboHerida(),0).Vector());
		DirImpulso=FVector(-D.Y,D.X,0);
		bImpulso=!Caido;
	}
}

void FCuerpoJE::Avanzar(float DeltaTime)
{
	if(!bActiva) return;
	Dt=FMath::Clamp(DeltaTime,0.f,.1f);
	if(Dt<=0.f) return;
	const FPerfil& P=Perfiles[FMath::Clamp(Quien,0,4)];

	const FVector A=bHayVel ? Actor.UnrotateVector((VelMundo-VelPrevia)/Dt) : FVector::ZeroVector;
	VelPrevia=VelMundo;
	bHayVel=true;
	const FVector Pedida=FVector(-A.Y,A.X,0).GetClampedToMaxSize(4200.);
	AcelMalla=FMath::Lerp(AcelMalla,bSuelo ? Pedida : Pedida*.35f,1.f-FMath::Exp(-14.f*Dt));

	PesoLibre=Hacia(PesoLibre,bLibre ? 1.f-Cuerpo : 0.f,18.f,Dt);
	PesoSuelo=Hacia(PesoSuelo,bSuelo ? 1.f : 0.f,bSuelo ? 30.f : 20.f,Dt);
	PesoAire=Hacia(PesoAire,!bSuelo && !bVuelta && bLibre ? 1.f-Cuerpo : 0.f,bSuelo ? 26.f : 13.f,Dt);
	// Se mira si hay un montaje y no su peso, que llega un cuadro tarde: al atacar el brazo suelta la cola antes del golpe.
	PesoBrazos=Hacia(PesoBrazos,bBrazosLibres && !bMontaje ? 1.f : 0.f,bBrazosLibres && !bMontaje ? 9.f : 70.f,Dt);
	PesoAtaque=bGira && bLibre ? FMath::Max(Ataque,Quien==0 ? Cuerpo*.6f : 0.f)*P.Ataque : 0.f;
	Marcha=Hacia(Marcha,bSuelo ? FMath::SmoothStep(60.f,300.f,Rapidez) : 0.f,10.f,Dt);
	for(int32 I=0;I<2;++I) NormalSuave[I]=FMath::Lerp(NormalSuave[I],bSuelo ? Normal[I] : FVector::UpVector,1.f-FMath::Exp(-15.f*Dt)).GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector);

	// El torso y los brazos se retrasan respecto a la cadera: empujan en contra de la aceleracion y despues alcanzan.
	Torso.Ir(AcelMalla*(-3.2/2400.),2.9f,.5f,Dt);
	Brazos.Ir(AcelMalla*(-8.5/2400.),2.1f,.42f,Dt);
	// Hacia dentro de la curva.
	Lado.Ir(FVector(FMath::Clamp(AcelMalla.X/2400.*7.,-8.,8.)*FMath::Clamp(Rapidez/600.f,0.f,1.2f)*P.Inclina,0,0),2.6f,.85f,Dt);

	// Caida: la fuerza del impacto decide cuanto se hunde y cuanto tarda en levantarse.
	if(bSuelo && !bSueloAntes)
	{
		const float Impacto=FMath::SmoothStep(260.f,1500.f,-VelZPrevia);
		if(Impacto>0.f)
		{
			const float Corre=FMath::SmoothStep(200.f,600.f,Rapidez);
			Fuerza=Impacto;
			Hondo=FMath::Lerp(2.f,13.f,Impacto)*(1.f-.4f*Corre);
			TauCaida=FMath::Lerp(.055f,.105f,Impacto)*(1.f-.2f*Corre);
			EdadCaida=0.f;
		}
	}
	else EdadCaida+=Dt;
	bSueloAntes=bSuelo;
	VelZ=float(VelMundo.Z);
	// Al tocar el suelo la velocidad ya es cero: se guarda la ultima del aire.
	if(!bSuelo) VelZPrevia=VelZ;
	Subida=Hacia(Subida,VelZ,22.f,Dt);
	Llega=Hacia(Llega,!bSuelo && VelZ<-120.f ? 1.f-FMath::SmoothStep(.03f,.24f,LlegaSuelo) : 0.f,bSuelo ? 24.f : 18.f,Dt);

	// Golpe recibido: un empujon con masa. La cabeza sigue al torso con retraso.
	if(bImpulso)
	{
		bImpulso=false;
		Choque.V+=DirImpulso*430.;
	}
	Choque.V=Choque.V.GetClampedToMaxSize(620.);
	Choque.Ir(FVector::ZeroVector,3.8f,.36f,Dt);
	ChoqueCabeza.Ir(Choque.X,4.6f,.4f,Dt);
	EdadFundido+=Dt;
	// Un ataque manda desde su primer cuadro: lo que quede del fundido se quita enseguida.
	PesoFundido=bMontaje ? PesoFundido*FMath::Exp(-55.f*Dt) : 1.f;
}

void FCuerpoJE::Fundir(TArray<FTransform>& Local,const FBoneContainer& Huesos)
{
	// La cadera se compara en espacio de la malla: en el giro en el sitio el hueso root y la cadera saltan 90 grados en sentidos
	// contrarios y el cuerpo no se mueve.
	const int32 N=Local.Num(), IP=H[Pelvis].GetInt();
	auto Padre=[&](const TArray<FTransform>& L)
	{
		FTransform T=FTransform::Identity;
		for(FCompactPoseBoneIndex I=Huesos.GetParentBoneIndex(H[Pelvis]);I.IsValid();I=Huesos.GetParentBoneIndex(I)) T*=L[I.GetInt()];
		return T;
	};
	const FTransform Base=Padre(Local);
	TArray<FTransform> Pose=Local;
	Pose[IP]=Local[IP]*Base;
	const bool Quieta=!bMontaje && Ataque+Cuerpo<.01f;
	bool Cambio=false;
	if(Quieta && Cruda.Num()==N && Ultima.Num()==N)
	{
		float Salto=0;
		for(const EHueso V:{Pelvis,Col1,BrazoI,BrazoD,MusloI,MusloD}) Salto=FMath::Max(Salto,FMath::RadiansToDegrees(float(Cruda[H[V].GetInt()].GetRotation().AngularDistance(Pose[H[V].GetInt()].GetRotation()))));
		// Con un fundido en marcha solo otro corte claro lo reinicia. Reiniciarlo con cada cuadro rapido congelaba el aterrizaje.
		const float Corte=FMath::Max(EdadFundido<DuraFundido ? 34.f : 13.f,850.f*Dt);
		Cambio=Salto>Corte;
	}
	Cruda=Pose;
	if(Cambio)
	{
		EdadFundido=0.f;
		Resto.SetNumUninitialized(N);
		for(int32 I=0;I<N;++I)
		{
			FQuat Q=Ultima[I].GetRotation()*Pose[I].GetRotation().Inverse();
			Q.EnforceShortestArcWith(FQuat::Identity);
			Resto[I]=FTransform(Q.GetNormalized(),Ultima[I].GetTranslation()-Pose[I].GetTranslation());
		}
	}
	if(Resto.Num()==N && EdadFundido<DuraFundido)
	{
		const float U=EdadFundido/DuraFundido, Queda=FMath::Cube(1.f-U)*PesoFundido;
		// El hueso 0 es la raiz: lleva el giro en el sitio y no se toca.
		for(int32 I=1;I<N;++I)
		{
			Pose[I].SetRotation((FQuat::Slerp(FQuat::Identity,Resto[I].GetRotation(),Queda)*Pose[I].GetRotation()).GetNormalized());
			Pose[I].AddToTranslation(Resto[I].GetTranslation()*Queda);
		}
	}
	else Resto.Reset();
	Ultima=Pose;
	Local=Pose;
	Local[IP]=Pose[IP].GetRelativeTransform(Base);
}

void FCuerpoJE::Mezclar(FComponentSpacePoseContext& Salida)
{
	if(!bActiva || Dt<=0.f) return;
	const FBoneContainer& Huesos=Salida.Pose.GetPose().GetBoneContainer();
	if(Serie!=Huesos.GetSerialNumber())
	{
		Serie=Huesos.GetSerialNumber();
		static const TCHAR* Nombres[NumHuesos]={TEXT("pelvis"),TEXT("spine_01"),TEXT("spine_03"),TEXT("spine_05"),TEXT("neck_01"),TEXT("head"),
			TEXT("upperarm_l"),TEXT("upperarm_r"),TEXT("lowerarm_l"),TEXT("lowerarm_r"),TEXT("hand_l"),TEXT("hand_r"),TEXT("thigh_l"),TEXT("thigh_r"),
			TEXT("calf_l"),TEXT("calf_r"),TEXT("foot_l"),TEXT("foot_r"),TEXT("ball_l"),TEXT("ball_r"),TEXT("ik_foot_l"),TEXT("ik_foot_r")};
		bCompleta=true;
		for(int32 I=0;I<NumHuesos;++I)
		{
			const int32 M=Huesos.GetPoseBoneIndexForBoneName(Nombres[I]);
			H[I]=M==INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Huesos.MakeCompactPoseIndex(FMeshPoseBoneIndex(M));
			bCompleta&=H[I].IsValid();
		}
		Cruda.Reset(); Ultima.Reset(); Resto.Reset();
		bPecho=false;
	}
	if(!bCompleta) return;

	FCompactPose Pose=Salida.Pose.GetPose();
	FCSPose<FCompactPose>::ConvertComponentPosesToLocalPosesSafe(Salida.Pose,Pose);
	const int32 N=Huesos.GetCompactPoseNumBones();
	TArray<FTransform> Local;
	Local.SetNumUninitialized(N);
	for(int32 I=0;I<N;++I) Local[I]=Pose[FCompactPoseBoneIndex(I)];

	auto Base=[&](FCompactPoseBoneIndex I)
	{
		FTransform T=FTransform::Identity;
		for(I=Huesos.GetParentBoneIndex(I);I.IsValid();I=Huesos.GetParentBoneIndex(I)) T*=Local[I.GetInt()];
		return T;
	};
	auto Malla=[&](EHueso B) { return Local[H[B].GetInt()]*Base(H[B]); };
	auto Fijar=[&](EHueso B,const FTransform& T) { Local[H[B].GetInt()]=T.GetRelativeTransform(Base(H[B])); };
	// Gira un hueso sobre si mismo con un giro dado en espacio de la malla. Sus hijos lo acompanan.
	auto Girar=[&](EHueso B,const FQuat& Q)
	{
		const FQuat R=Base(H[B]).GetRotation();
		FTransform& T=Local[H[B].GetInt()];
		T.SetRotation((R.Inverse()*Q*R*T.GetRotation()).GetNormalized());
	};
	auto Mover=[&](EHueso B,const FVector& D) { Local[H[B].GetInt()].AddToTranslation(Base(H[B]).InverseTransformVector(D)); };

	// 13. Los cambios bruscos de pose se funden por inercia. Giro ya lo hace en PoseVado.
	if(Aj.Fundido>0.f && Quien!=4) Fundir(Local,Huesos);

	const FPerfil& P=Perfiles[FMath::Clamp(Quien,0,4)];
	const FVector Frente(-FMath::Sin(FMath::DegreesToRadians(Rumbo)),FMath::Cos(FMath::DegreesToRadians(Rumbo)),0);
	const FVector Bola[2]={Malla(BolaI).GetLocation(),Malla(BolaD).GetLocation()};
	const FVector Pies[2]={Malla(PieI).GetLocation(),Malla(PieD).GetLocation()};
	const FTransform ManoDer0=Malla(ManoD), ManoIzq0=Malla(ManoI);
	const FTransform Agarre=ManoIzq0.GetRelativeTransform(ManoDer0);
	const FQuat Pecho=Malla(Col5).GetRotation();
	const FQuat Planta[2]={Malla(PieI).GetRotation(),Malla(PieD).GetRotation()};

	// ---- 6. Zancada: se mide a que velocidad retrocede el pie apoyado en el clip y el paso se estira hasta la velocidad real.
	const int32 Abajo=Bola[0].Z<=Bola[1].Z ? 0 : 1;
	if(bSuelo && Rapidez>120.f && Cuerpo<.05f && Bola[Abajo].Z<6.)
	{
		if(PieBajo==Abajo)
		{
			const float V=float(-(Bola[Abajo]-PiePrevio)|Frente)/Dt;
			if(V>60.f && V<2400.f) VelClip=VelClip<=0.f ? V : Hacia(VelClip,V,9.f,Dt);
		}
		PieBajo=Abajo;
		PiePrevio=Bola[Abajo];
	}
	else PieBajo=INDEX_NONE;
	if(Rapidez<60.f || !bSuelo) VelClip=0.f;
	float Paso=VelClip>60.f ? FMath::Clamp(Rapidez/VelClip,.74f,1.3f) : 1.f;
	if(FMath::Abs(Paso-1.f)<.04f) Paso=1.f;
	Escala=Hacia(Escala,1.f+(Paso-1.f)*Aj.Zancada*P.Zancada,7.f,Dt);
	const FVector Cadera0=Malla(Pelvis).GetLocation();
	FTransform Meta[2]={Malla(MetaI),Malla(MetaD)};
	if(FMath::Abs(Escala-1.f)>.005f)
	{
		const float W=PesoSuelo*PesoLibre;
		for(int32 I=0;I<2;++I) Meta[I].AddToTranslation(Frente*(((Pies[I]-Cadera0)|Frente)*(Escala-1.)*W));
		if(Escala>1.f) Mover(Pelvis,FVector(0,0,-2.6*(Escala-1.)/.3*W));
	}

	// ---- 1 y 3. Fase del paso: que pie va delante (contragiro) y cual aguanta el peso (traslado).
	const float Abre=float(Pies[0].Y-Pies[1].Y);
	AlcancePaso=FMath::Max3(26.f,AlcancePaso*FMath::Exp(-1.3f*Dt),FMath::Abs(Abre));
	const float Fase=FMath::Clamp(Abre/AlcancePaso,-1.f,1.f);
	Apoyo=Hacia(Apoyo,FMath::Clamp(float(Bola[1].Z-Bola[0].Z)/12.f,-1.f,1.f),18.f,Dt);
	{
		const float W=Marcha*PesoLibre*PesoSuelo;
		const float Corre=FMath::SmoothStep(300.f,620.f,Rapidez);
		// Con el arco apuntado o las manos ocupadas los hombros quedan quietos. La cadera sigue.
		const float Arriba=bDosManos ? FMath::Lerp(.4f,1.f,PesoBrazos)*.6f : PesoBrazos;
		const float GC=FMath::Lerp(4.f,6.f,Corre)*P.Cadera*Aj.Contragiro*W*Fase;
		const float GH=FMath::Lerp(5.f,9.f,Corre)*P.Hombros*Aj.Contragiro*W*Fase*Arriba;
		const float Ladea=FMath::Lerp(3.2f,2.f,Corre)*P.Peso*Aj.Peso*W*Apoyo;
		if(FMath::Abs(GC)+FMath::Abs(GH)+FMath::Abs(Ladea)>.02f)
		{
			// La cadera cae del lado del pie en el aire y el cuerpo se pasa al que apoya.
			const FQuat Roll(FVector(0,1,0),FMath::DegreesToRadians(-Ladea));
			Girar(Pelvis,Guinar(GC)*Roll);
			Mover(Pelvis,FVector(FMath::Lerp(1.8,.9,Corre)*P.Peso*Aj.Peso*W*Apoyo,0,0));
			const float Quita=-(GC+GH);
			Girar(Col1,Guinar(Quita*.35f)*FQuat::Slerp(FQuat::Identity,Roll.Inverse(),.7f));
			Girar(Col3,Guinar(Quita*.4f));
			Girar(Col5,Guinar(Quita*.25f));
			Girar(Cuello,Guinar(GH*.9f));
		}
	}

	// ---- 4, 5 y 11. Torso: cola del movimiento, inclinacion en curva y pendiente. La cabeza compensa y mira al frente.
	{
		const float WT=PesoLibre*(1.f-.7f*Ataque);
		FVector T=Torso.X*Aj.Cola*(Quien==4 ? .3f : 1.f)+Lado.X*Aj.Inclinacion*PesoSuelo;
		const FVector NM=NormalSuave[0]+NormalSuave[1];
		const float Cuesta=float(FMath::RadiansToDegrees(FMath::Atan2(-NM.Y,NM.Z)));
		T.Y+=FMath::Clamp(Cuesta*.3f,-5.f,7.f)*Aj.Pendiente*PesoSuelo*(.4f+.6f*Marcha);
		T*=WT;
		if(!T.IsNearlyZero(.02))
		{
			Girar(Pelvis,Inclinar(T*.2));
			Girar(Col1,Inclinar(T*.4));
			Girar(Col3,Inclinar(T*.4));
			Girar(Cuello,Inclinar(T*-.45));
			Girar(Cabeza,Inclinar(Torso.X*(.8*Aj.Cola*WT)-T*.25));
		}
	}

	// ---- 8. En el aire la pose sale de la velocidad vertical: estirado al subir, recogido arriba, abierto al caer y
	// piernas al suelo justo antes de tocarlo.
	const float WA=PesoAire*P.Aire*Aj.Aire;
	if(WA>.01f)
	{
		const float Cima=FMath::Exp(-FMath::Square(Subida/330.f))*(1.f-Llega);
		const float Cae=FMath::SmoothStep(250.f,950.f,-Subida)*(1.f-.6f*Llega);
		for(int32 I=0;I<2;++I)
		{
			const float Lado1=I ? .5f : 1.f;
			Girar(I ? MusloD : MusloI,FQuat(FVector(1,0,0),FMath::DegreesToRadians(WA*(15.f*Cima*Lado1+9.f*Llega-4.f*Cae))));
			// La rodilla gira sobre su propio eje: se dobla en la cima y se estira, sin pasarse, para recibir el suelo.
			const FVector M=Malla(I ? MusloD : MusloI).GetLocation(), R=Malla(I ? TibiaD : TibiaI).GetLocation(), F=Malla(I ? PieD : PieI).GetLocation();
			const FVector U=(R-M).GetSafeNormal(), V=(F-R).GetSafeNormal();
			FVector Eje=U^V;
			const float Dobla=float(FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(U|V,-1.,1.))));
			Eje=Eje.SizeSquared()<.002 ? FVector(-1,0,0) : Eje.GetSafeNormal();
			const float Quiere=FMath::Lerp(Dobla+24.f*Cima*Lado1,16.f,.65f*Llega);
			Girar(I ? TibiaD : TibiaI,FQuat(Eje,FMath::DegreesToRadians((Quiere-Dobla)*WA)));
		}
		const float WT=WA*(1.f-Ataque);
		Girar(Col1,Inclinar(FVector(0,(5.f*Cima-4.f*Cae+7.f*Llega)*WT,0)));
		Girar(Cuello,Inclinar(FVector(0,(-2.f*Cima+3.f*Cae-3.f*Llega)*WT,0)));
		const float Abren=(bDosManos ? 0.f : 1.f)*WA*PesoBrazos*(13.f*Cae+7.f*Llega);
		if(Abren>.02f)
		{
			Girar(BrazoI,FQuat(FVector(0,1,0),FMath::DegreesToRadians(-Abren)));
			Girar(BrazoD,FQuat(FVector(0,1,0),FMath::DegreesToRadians(Abren)));
		}
	}

	// ---- 9. Aterrizaje. Sube y baja sin bloquear nada: al saltar o esquivar se apaga con el peso del suelo.
	if(EdadCaida<1.2f && Hondo>0.f)
	{
		// El Leg IK vuelve en unas centesimas. Hundir antes la cadera meteria los pies en el suelo.
		const float W=Aj.Aterrizaje*PesoSuelo*PesoLibre*FMath::Square(AlfaPies);
		const float T1=EdadCaida/TauCaida, T2=EdadCaida/(TauCaida*1.35f);
		const float Baja=Hondo*T1*FMath::Exp(1.f-T1)*W;
		const float Dobla=Hondo*.75f*T2*FMath::Exp(1.f-T2)*W*(1.f-.6f*Ataque);
		Mover(Pelvis,FVector(0,-.18*Baja,-Baja));
		Girar(Col1,Inclinar(FVector(0,.55f*Dobla,0)));
		Girar(Col3,Inclinar(FVector(0,.45f*Dobla,0)));
		Girar(Cuello,Inclinar(FVector(0,-.55f*Dobla,0)));
	}

	// ---- 15. Golpe recibido: primero el torso, despues la cabeza; la cadera cede y los pies aguantan.
	if(Aj.Golpe>0.f && !Choque.X.IsNearlyZero(.02))
	{
		const float W=Aj.Golpe*(bLibre ? 1.f : 0.f);
		Mover(Pelvis,Choque.X*(.16*W));
		Girar(Col1,Inclinar(Choque.X*(.45*W)));
		Girar(Col3,Inclinar(Choque.X*(.55*W)));
		Girar(Col5,Guinar(float(Choque.X.X)*.5f*W));
		Girar(Cuello,Inclinar(ChoqueCabeza.X*(.9*W)-Choque.X*(.5*W)));
	}

	// ---- 14. Ataques: la fuerza sale del suelo. La cadera se adelanta al giro del pecho y el pecho queda donde lo puso el clip,
	// asi la mano y la hoja llegan al contacto en el mismo cuadro y en el mismo sitio.
	{
		const float Giro=bPecho ? GuinadaDe(Pecho*PechoPrevio.Inverse()) : 0.f;
		const float V=FMath::Clamp(FMath::UnwindDegrees(Giro)/Dt,-900.f,900.f)*PesoAtaque;
		PechoPrevio=Pecho;
		bPecho=true;
		GiroPecho=Hacia(GiroPecho,V,FMath::Abs(V)>FMath::Abs(GiroPecho) ? 26.f : 12.f,Dt);
		const float Adelanta=FMath::Clamp(GiroPecho*.05f,-15.f,15.f)*Aj.Ataque*FMath::Lerp(1.f,.55f,SoloTorso)*FMath::Lerp(.4f,1.f,PesoSuelo);
		if(FMath::Abs(Adelanta)>.05f)
		{
			const FTransform Tronco=Malla(Col1);
			Girar(Pelvis,Guinar(Adelanta));
			Fijar(Col1,Tronco);
		}
	}

	// ---- 4. Brazos con cola. 12. Con las dos manos en el mango la derecha lleva el arma y la izquierda se resuelve hasta ella.
	{
		const float W=Aj.Cola*PesoBrazos*PesoLibre*(Quien==4 ? 0.f : bDosManos ? .4f : 1.f);
		const FVector T=Brazos.X*W;
		if(!T.IsNearlyZero(.02))
		{
			// El brazo cuelga: para llevar la mano hacia T hay que girar al contrario que el torso.
			const FQuat Q=Inclinar(-T);
			Girar(BrazoD,Q);
			Girar(BrazoI,Q);
			Girar(AnteD,FQuat::Slerp(FQuat::Identity,Q,.5f));
			Girar(AnteI,FQuat::Slerp(FQuat::Identity,Q,.5f));
		}
		const float Junta=bDosManos ? Aj.Agarre*(1.f-FMath::SmoothStep(24.f,34.f,float(Agarre.GetTranslation().Size()))) : 0.f;
		if(Junta>.01f)
		{
			const FTransform Quiere=Agarre*Malla(ManoD);
			FTransform S=Malla(BrazoI), C=Malla(AnteI), M=Malla(ManoI);
			const FVector Meta1=FMath::Lerp(M.GetLocation(),Quiere.GetLocation(),double(Junta));
			if(FVector::DistSquared(Meta1,M.GetLocation())>.01)
			{
				const FVector O=S.GetLocation(), U=C.GetLocation()-O, V=M.GetLocation()-C.GetLocation();
				const double A=U.Size(), B=V.Size();
				const FVector Dir=(Meta1-O).GetSafeNormal();
				const double D=FMath::Clamp((Meta1-O).Size(),FMath::Abs(A-B)+.1,A+B-.1);
				const FVector Polo=FVector::VectorPlaneProject(U,Dir).GetSafeNormal(UE_SMALL_NUMBER,FVector(0,0,-1));
				const double X=(A*A-B*B+D*D)/(2.*D);
				const FVector Codo=O+Dir*X+Polo*FMath::Sqrt(FMath::Max(0.,A*A-X*X));
				S.SetRotation(FQuat::FindBetweenVectors(U,Codo-O)*S.GetRotation());
				C.SetRotation(FQuat::FindBetweenVectors(V,O+Dir*D-Codo)*C.GetRotation());
				C.SetLocation(Codo);
				M.SetLocation(O+Dir*D);
				M.SetRotation(FQuat::Slerp(M.GetRotation(),Quiere.GetRotation(),Junta).GetNormalized());
				Fijar(BrazoI,S);
				Fijar(AnteI,C);
				Fijar(ManoI,M);
			}
		}
	}

	// ---- 2 y 11. La planta sigue la inclinacion del suelo mientras el pie esta cerca de el.
	// El hueso del pie queda con el giro que tendra tras el Leg IK: el bloqueo de pies mide la bola desde el, y si la cadera lo
	// hubiera girado sujetaria un punto que se mueve y el pie resbalaria.
	for(int32 I=0;I<2;++I)
	{
		FQuat Gira=FQuat::Identity;
		const float Cerca=1.f-FMath::SmoothStep(4.f,14.f,float(Bola[I].Z));
		const float W=Aj.Pendiente*Cerca*PesoSuelo*PesoLibre*AlfaPies;
		if(W>.01f && NormalSuave[I].Z<.9995)
		{
			FQuat Q=FQuat::FindBetweenNormals(FVector::UpVector,NormalSuave[I]);
			const double G=Q.GetAngle(), Tope=FMath::DegreesToRadians(30.);
			Gira=FQuat::Slerp(FQuat::Identity,Q,W*(G>Tope ? Tope/G : 1.));
			Meta[I].SetRotation((Gira*Meta[I].GetRotation()).GetNormalized());
		}
		const EHueso Hueso=I ? PieD : PieI;
		FTransform T=Malla(Hueso);
		// En el aire no hay Leg IK que devuelva el pie a su sitio: sigue a la pierna.
		T.SetRotation(FQuat::Slerp(T.GetRotation(),(Gira*Planta[I]).GetNormalized(),AlfaPies).GetNormalized());
		Fijar(Hueso,T);
	}
	Fijar(MetaI,Meta[0]);
	Fijar(MetaD,Meta[1]);

	for(int32 I=0;I<N;++I)
	{
		Local[I].NormalizeRotation();
		Pose[FCompactPoseBoneIndex(I)]=Local[I];
	}
	Salida.Pose.InitPose(Pose);
}
