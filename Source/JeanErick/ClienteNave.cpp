#include "ClienteNave.h"

#include "NaveTiendaBlockout.h"
#include "MuestraVendible.h"
#include "FaunaAnimInstance.h"
#include "AudioJE.h"
#include "IdiomaJE.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	/** Los cuatro pueblos que visitan Puerto Madera. Zancada: cm por ciclo de paso, igual que en Arte/Clientes/animar.py. */
	struct FModeloCliente { const TCHAR* Nombre; float Alto, Zancada; FVector2f Carga; const TCHAR* Mira; const TCHAR* Luz; bool bVisita=false; float Ciclo=.8f; };
	const FModeloCliente Modelos[]={
		{TEXT("Lumbrea"),205,190,FVector2f(37,112),TEXT("Cabeza"),TEXT("M_Velo")},
		{TEXT("Bruk"),180,150,FVector2f(64,108),TEXT("Cabeza"),nullptr},
		{TEXT("Vexi"),212,140,FVector2f(36,113),TEXT("Cabeza"),nullptr},
		{TEXT("Glorp"),156,112,FVector2f(46,84),TEXT("Pez"),TEXT("M_Pecera")},
		// Humanos y mascotas de Arte/Visitantes (zancadas de animar_v.py).
		{TEXT("Rosa"),158,92,FVector2f(34,96),TEXT("Cabeza"),nullptr,true},
		{TEXT("Ramon"),186,138,FVector2f(44,112),TEXT("Cabeza"),nullptr,true},
		{TEXT("Pia"),184,136,FVector2f(34,112),TEXT("Cabeza"),nullptr,true},
		{TEXT("Noa"),186,140,FVector2f(34,112),TEXT("Cabeza"),nullptr,true},
		{TEXT("Perro"),62,44,FVector2f(0,0),TEXT("Cabeza"),nullptr,true,.6667f},
		{TEXT("Gato"),56,46,FVector2f(0,0),TEXT("Cabeza"),nullptr,true,.6667f},
		{TEXT("Pompon"),54,26,FVector2f(0,0),TEXT("Cabeza"),nullptr,true,.6667f},
		{TEXT("Globito"),112,60,FVector2f(0,0),TEXT("Cabeza"),nullptr,true,.6667f},
		{TEXT("Guijarro"),50,24,FVector2f(0,0),TEXT("Cabeza"),nullptr,true,.6667f}};
	struct FTraje { const TCHAR* Quien; int32 Modelo; bool bOtro; };
	const FTraje Trajes[]={
		{TEXT("Lía"),0,false},{TEXT("Sol"),0,true},{TEXT("Taro"),1,false},{TEXT("Uma"),1,true},{TEXT("Bruk"),1,false},
		{TEXT("Nela"),2,false},{TEXT("Vexi"),2,false},{TEXT("Empleado"),2,true},{TEXT("Kai"),3,false},{TEXT("Glorp"),3,true},
		{TEXT("Rosa"),4,false},{TEXT("Marta"),4,true},{TEXT("Ramón"),5,false},{TEXT("Beto"),5,true},{TEXT("Pía"),6,false},{TEXT("Ivy"),6,true},{TEXT("Noa"),7,false},{TEXT("Zoe"),7,true},
		{TEXT("Perro"),8,false},{TEXT("Gato"),9,false},{TEXT("Pompon"),10,false},{TEXT("Globito"),11,false},{TEXT("Guijarro"),12,false}};
	template<class T> T* DePuerto(const FString& N) { return LoadObject<T>(nullptr,*FString::Printf(TEXT("/Game/Personajes/Puerto/%s.%s"),*N,*N)); }
	template<class T> T* DeVisitantes(const FString& N) { return LoadObject<T>(nullptr,*FString::Printf(TEXT("/Game/Personajes/Visitantes/%s.%s"),*N,*N)); }
	UMaterialInterface* Tela(const TCHAR* N) { return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Personajes/Comun/%s.%s"),N,N)); }
}

AClienteNave::AClienteNave()
{
	PrimaryActorTick.bCanEverTick = true;

	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);

	Malla = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Malla"));
	Malla->SetupAttachment(Raiz);
	Malla->SetRelativeRotation(FRotator(0.f,-90.f,0.f));
	Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Malla->SetCanEverAffectNavigation(false);
	Malla->SetAnimInstanceClass(UFaunaAnimInstance::StaticClass());

	Globo = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Globo"));
	Globo->SetupAttachment(Raiz);
	Globo->SetRelativeLocation(FVector(0.f, 0.f, 230.f));
	Globo->SetHorizontalAlignment(EHTA_Center);
	Globo->SetVerticalAlignment(EVRTA_TextCenter);
	Globo->SetWorldSize(20.f);
	Globo->SetTextRenderColor(FColor(255, 245, 225));
	Globo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Globo->SetVisibility(false);
}

void AClienteNave::Recursos(const FString& Quien,TArray<FSoftObjectPath>& Rutas)
{
	for(const auto& T:Trajes)
	{
		if(Quien!=T.Quien) continue;
		const auto& D=Modelos[T.Modelo];
		const FString Carpeta=D.bVisita?TEXT("/Game/Personajes/Visitantes/"):TEXT("/Game/Personajes/Puerto/"), Tipo=D.bVisita?TEXT("Vis_"):TEXT("Cli_");
		auto Pon=[&](const FString& N) { Rutas.AddUnique(FSoftObjectPath(Carpeta+N+TEXT(".")+N)); };
		Pon(TEXT("SKM_")+Tipo+D.Nombre);
		const bool bAnimal=D.Carga.IsZero();
		for(const TCHAR* C:{TEXT("Reposo"),TEXT("Caminar"),TEXT("Conducir"),TEXT("Comer"),TEXT("Beber"),TEXT("Llevar"),TEXT("Feliz"),TEXT("Impaciente"),TEXT("Enojo"),TEXT("Moto")})
		{
			if((bAnimal && FCString::Strcmp(C,TEXT("Caminar")) && FCString::Strcmp(C,TEXT("Reposo"))) || (!D.bVisita && !FCString::Strcmp(C,TEXT("Moto")))) continue;
			Pon(TEXT("AN_")+Tipo+D.Nombre+TEXT("_")+C);
		}
		return;
	}
}

void AClienteNave::Vestir(const FString& Nombre)
{
	bool bOtro=false;
	for(const auto& T:Trajes) if(Nombre==T.Quien) { Modelo=T.Modelo; bOtro=T.bOtro; }
	const auto& D=Modelos[Modelo];
	auto* Cuerpo=D.bVisita?DeVisitantes<USkeletalMesh>(FString(TEXT("SKM_Vis_"))+D.Nombre):DePuerto<USkeletalMesh>(FString(TEXT("SKM_Cli_"))+D.Nombre);
	if(!Cuerpo) return;
	Malla->SetSkeletalMeshAsset(Cuerpo);
	if(bOtro && D.bVisita) { for(int32 I=0;I<Malla->GetNumMaterials();++I) Malla->SetMaterial(I,Tela(TEXT("MI_Visita_B"))); }
	else if(bOtro)
	{
		if(const int32 I=Malla->GetMaterialIndex(TEXT("M_Puerto"));I>=0) Malla->SetMaterial(I,Tela(TEXT("MI_Puerto_B")));
		if(const int32 I=Malla->GetMaterialIndex(TEXT("M_Velo"));I>=0) Malla->SetMaterial(I,Tela(TEXT("MI_Puerto_VeloB")));
	}
	if(D.Luz)
		if(const int32 I=Malla->GetMaterialIndex(FName(D.Luz));I>=0) Brillo=Malla->CreateDynamicMaterialInstance(I);
	Globo->SetRelativeLocation(FVector(0,0,D.Alto+28));
	Anim=Cast<UFaunaAnimInstance>(Malla->GetAnimInstance());
	Previa=GetActorLocation();
	ClipActual=NAME_None;
	Tocar(TEXT("Reposo"));
	// Que dos del mismo pueblo no respiren a la vez.
	if(Anim.IsValid() && !Anim->Capas.IsEmpty()) Anim->Capas.Last().T=FMath::FRandRange(0.f,3.9f);
}

void AClienteNave::Tocar(const TCHAR* Clip,bool Bucle,float Entrada)
{
	if(ClipActual==FName(Clip) || !Anim.IsValid()) return;
	ClipActual=FName(Clip);
	const auto& D=Modelos[Modelo];
	Anim->Tocar(D.bVisita?DeVisitantes<UAnimSequence>(FString::Printf(TEXT("AN_Vis_%s_%s"),D.Nombre,Clip)):DePuerto<UAnimSequence>(FString::Printf(TEXT("AN_Cli_%s_%s"),D.Nombre,Clip)),Bucle,Entrada);
}

int32 AClienteNave::Humor() const
{
	// En la cocina, los tramos de la propina: 45 s de calma, 30 de impaciencia y 45 de enojo.
	if(EdadPedido>0) return EdadPedido<150+450?0:EdadPedido<150+750?1:2;
	return Estado==EEstado::Esperando ? (EnFila<25?0:EnFila<60?1:2) : 0;
}

void AClienteNave::Animar(float Dt)
{
	const auto& D=Modelos[Modelo];
	const FVector Aqui=GetActorLocation();
	const float V=Dt>0?FMath::Min(700.f,float(FVector::Dist2D(Aqui,Previa))/Dt):0;
	Previa=Aqui;
	Rapidez=FMath::FInterpTo(Rapidez,V,Dt,14.f);
	const int32 H=Humor();
	EnFila=Estado==EEstado::Esperando?EnFila+Dt:0;
	if(H>HumorSonado) AudioJE::Mundo(this,H==1?TEXT("Cliente_Impaciente"):TEXT("Cliente_Enojo"),Aqui+FVector(0,0,D.Alto*.8),.5f);
	HumorSonado=H;

	const bool bPaso=Rapidez>(ClipActual==TEXT("Caminar") || ClipActual==TEXT("Llevar")?22.f:42.f);
	const bool bCarga=Plato || Compra.IsValid();
	if(!Fijo.IsNone()) Tocar(*Fijo.ToString(),true,.3f);
	else if(Fiesta>0.f) Tocar(TEXT("Feliz"),false,.1f);
	else if(bPaso) Tocar(bCarga?TEXT("Llevar"):TEXT("Caminar"),true,.18f);
	else if(H==2) Tocar(TEXT("Enojo"),true,.25f);
	else if(H==1) Tocar(TEXT("Impaciente"),true,.35f);
	else Tocar(TEXT("Reposo"),true,.28f);
	if(!Anim.IsValid()) return;
	if(ClipActual==TEXT("Caminar") || ClipActual==TEXT("Llevar")) Anim->Velocidad(FMath::Clamp(Rapidez*D.Ciclo/D.Zancada,.35f,3.2f));

	// Sigue con la mirada a quien tenga cerca y delante.
	FVector2f Objetivo(0,0);
	const APawn* Cerca=nullptr;
	double Mejor=FMath::Square(620.);
	for(auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
		if(const APawn* P=It->IsValid()?(*It)->GetPawn():nullptr)
			if(const double L=FVector::DistSquared(P->GetActorLocation(),Aqui);L<Mejor) { Mejor=L; Cerca=P; }
	if(Cerca && Fiesta<=0.f)
	{
		const FVector Ojos=Aqui+FVector(0,0,D.Alto*.82);
		const FRotator R=(GetActorRotation().Quaternion().Inverse()*(Cerca->GetActorLocation()+FVector(0,0,60)-Ojos).ToOrientationQuat()).Rotator();
		if(FMath::Abs(R.Yaw)<105) Objetivo=FVector2f(FMath::Clamp(float(R.Yaw),-58.f,58.f),FMath::Clamp(float(R.Pitch),-22.f,20.f))*(bPaso?.5f:.9f);
	}
	Mirada+=(Objetivo-Mirada)*(1.f-FMath::Exp(-5.f*Dt));
	Anim->Giros.Reset();
	if(!Mirada.IsNearlyZero(.05f))
		Anim->Giros.Emplace(FName(D.Mira),FQuat(FVector::UpVector,FMath::DegreesToRadians(Mirada.X))*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Mirada.Y)));

	// La luz de la medusa y el agua del pez dicen de lejos cómo van de paciencia.
	Tinta=FMath::FInterpTo(Tinta,Fiesta>0.f?0.f:float(H),Dt,2.6f);
	if(Brillo)
	{
		const bool bVelo=Modelo==0;
		const FLinearColor C[]={bVelo?FLinearColor(1,1,1):FLinearColor(.16f,.55f,.62f),bVelo?FLinearColor(3.1f,.92f,.36f):FLinearColor(.62f,.46f,.12f),bVelo?FLinearColor(3.4f,.34f,.36f):FLinearColor(.80f,.12f,.07f)};
		const int32 I=FMath::Min(1,int32(Tinta));
		FLinearColor F=FMath::Lerp(C[I],C[I+1],Tinta-I);
		if(Tinta>1.4f) F*=1.f+.22f*FMath::Sin(GetWorld()->GetTimeSeconds()*7.f);
		F.A=1;
		Brillo->SetVectorParameterValue(bVelo?TEXT("Tinte"):TEXT("Color"),F);
	}

	if(Fiesta>0.f)
	{
		// El plato viaja de la mano de quien cocina a las suyas durante el salto.
		const float T=1.4f-(Fiesta-=Dt);
		if(Plato)
		{
			const FVector Mano=Malla->GetSocketLocation(TEXT("Carga"));
			const float K=FMath::SmoothStep(.12f,.86f,T);
			Plato->SetWorldLocation(FMath::Lerp(OrigenPlato,Mano,K)+FVector(0,0,46*FMath::Sin(PI*K)));
			Plato->SetWorldRotation(FRotator(0,GetActorRotation().Yaw+360*(1-K),0));
		}
		if(Fiesta<=0.f) { EdadPedido=0; if(!bGuiado) SalirDeCocina(); }
	}
	else if(Plato && ClipActual==TEXT("Beber") && !Anim->Capas.IsEmpty())
	{
		// La mano no suelta el vaso en toda la vuelta: al empezar cada una se mide el agarre y luego sube con ella.
		const FVector Mano=Malla->GetSocketLocation(TEXT("ManoD"));
		const float T=FMath::Fmod(Anim->Capas.Last().T,4.f)/4.f;
		if(T<.14f || Agarre.IsZero()) Agarre=Mano;
		const float Sube=FMath::SmoothStep(.16f,.29f,T)*(1.f-FMath::SmoothStep(.56f,.69f,T));
		const float Traga=FMath::SmoothStep(.32f,.37f,T)*(1.f-FMath::SmoothStep(.54f,.59f,T));
		Plato->SetWorldLocationAndRotation(Mesa+(Mano-Agarre)*FMath::Min(1.f,Sube*8.f),FRotator(9.f*Traga,GetActorRotation().Yaw,0));
	}
	else if(Plato && !bPlatoEnMesa)
	{
		Plato->SetWorldLocation(Malla->GetSocketLocation(TEXT("Carga")));
		Plato->SetWorldRotation(FRotator(0,GetActorRotation().Yaw,0));
	}
}

void AClienteNave::Festejar(UStaticMesh* Comida,const FVector& Desde)
{
	Fiesta=1.4f;
	Estado=EEstado::Quieto;
	Globo->SetVisibility(false);
	SoltarPlato();
	OrigenPlato=Desde;
	if(Comida)
	{
		Plato=NewObject<UStaticMeshComponent>(this);
		Plato->SetupAttachment(Raiz);
		Plato->SetUsingAbsoluteLocation(true);
		Plato->SetUsingAbsoluteRotation(true);
		Plato->SetStaticMesh(Comida);
		Plato->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Plato->SetWorldLocation(Desde);
		Plato->RegisterComponent();
	}
	AudioJE::Mundo(this,TEXT("Cliente_Contento"),GetActorLocation()+FVector(0,0,150),.6f);
}

void AClienteNave::Iniciar(ANaveTiendaBlockout* InNave, const FString& Especie, const FString& InPrefiere, bool bInEncargo)
{
	Nave = InNave;
	bEncargo = bInEncargo;
	NombreEspecie = Especie;
	Prefiere = InPrefiere;
	Velocidad = FMath::FRandRange(170.f, 220.f);
	Vestir(Especie);
	Ruta = InNave->RutaEntrada();
	Paso = 0;
	Meta = EMeta::Entrar;
	Estado = EEstado::Caminando;
}

void AClienteNave::IniciarEmpleado(ANaveTiendaBlockout* InNave)
{
	Nave = InNave;
	NombreEspecie = TEXT("Empleado");
	Vestir(NombreEspecie);
	Ruta.Reset();
	Estado = EEstado::Quieto;
}

void AClienteNave::IniciarVisita(ANaveTiendaBlockout* InNave,const TCHAR* Quien)
{
	Nave=InNave;
	NombreEspecie=Quien;
	Vestir(NombreEspecie);
	Estado=EEstado::Quieto;
	bGuiado=bVisita=true;
	Globo->SetCullDistance(1700);
	// Con el estacionamiento lleno, quien no se ve no gasta animación.
	Malla->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
}

void AClienteNave::Posar(const TCHAR* Clip) { Fijo=Clip?FName(Clip):NAME_None; }

float AClienteNave::Andar() const
{
	const auto& D=Modelos[Modelo];
	return 1.15f*D.Zancada/D.Ciclo;
}

void AClienteNave::FinPedido()
{
	EdadPedido=0;
	if(TiempoGlobo<=0.f) Globo->SetVisibility(false);
}

void AClienteNave::Llevar(UStaticMesh* Cosa)
{
	SoltarPlato();
	if(!Cosa) return;
	Plato=NewObject<UStaticMeshComponent>(this);
	Plato->SetupAttachment(Raiz);
	Plato->SetUsingAbsoluteLocation(true);
	Plato->SetUsingAbsoluteRotation(true);
	Plato->SetUsingAbsoluteScale(true);
	Plato->SetStaticMesh(Cosa);
	Plato->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Plato->SetWorldLocation(Malla->GetSocketLocation(TEXT("Carga")));
	Plato->RegisterComponent();
}

void AClienteNave::PonerEnMesa(UStaticMesh* Comida,const FVector& Donde)
{
	if(!Plato && Comida)
	{
		Plato=NewObject<UStaticMeshComponent>(this);
		Plato->SetupAttachment(Raiz);
		Plato->SetUsingAbsoluteLocation(true);
		Plato->SetUsingAbsoluteRotation(true);
		Plato->SetStaticMesh(Comida);
		Plato->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Plato->RegisterComponent();
	}
	bPlatoEnMesa=true;
	Mesa=Donde;
	Agarre=FVector::ZeroVector;
	if(Plato) Plato->SetWorldLocationAndRotation(Donde,FRotator(0,GetActorRotation().Yaw,0));
}

void AClienteNave::SoltarPlato()
{
	bPlatoEnMesa=false;
	if(Plato) Plato->DestroyComponent();
	Plato=nullptr;
}

void AClienteNave::Soltar(const FString& InPrefiere,bool bInEncargo,const TArray<FVector>& Ida,const TArray<FVector>& Vuelta)
{
	auto* N=Nave.Get();
	if(!N) return;
	Prefiere=InPrefiere;
	bEncargo=bInEncargo;
	bGuiado=false;
	Fijo=NAME_None;
	Regreso=Vuelta;
	Velocidad=Andar();
	Ruta=Ida;
	const TArray<FVector> Dentro=N->RutaEntrada();
	Ruta.Append(Dentro.GetData()+FMath::Max(0,Dentro.Num()-3),FMath::Min(3,Dentro.Num()));
	Paso=0;
	Meta=EMeta::Entrar;
	Estado=EEstado::Caminando;
}

void AClienteNave::Decir(const FString& Texto, float Segundos)
{
	Globo->SetText(IdiomaJE::Texto(Texto));
	Globo->SetVisibility(true);
	TiempoGlobo = Segundos;
}

void AClienteNave::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ANaveTiendaBlockout* N = Nave.Get();
	if (!N)
	{
		Destroy();
		return;
	}

	// Cuando la tienda cierra, dejar pasar a quienes ya estaban dentro.
	if(!N->bTiendaAbierta && (bGuiado || ((Meta==EMeta::Salir || Meta==EMeta::Entrar) && Estado!=EEstado::Quieto)))
	{
		const FVector Local=N->GetActorTransform().InverseTransformPosition(GetActorLocation());
		if(Local.X<-1900 && Local.X>-2720 && FMath::Abs(Local.Y)<240 && Local.Z>-50) N->PasoClientes=.6f;
	}
	// Globo de texto: mira a la camara y se apaga solo (menos al esperar en caja).
	if (APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		FVector Dir = Cam->GetCameraLocation() - Globo->GetComponentLocation();
		Dir.Z = 0.f;
		Globo->SetWorldRotation(Dir.Rotation());
	}
	if (TiempoGlobo > 0.f && Estado != EEstado::Esperando)
	{
		TiempoGlobo -= DeltaSeconds;
		if (TiempoGlobo <= 0.f)
		{
			Globo->SetVisibility(false);
		}
	}

	FVector Destino = GetActorLocation();
	bool bMoverse = false;
	if (Estado == EEstado::Caminando && Ruta.IsValidIndex(Paso))
	{
		Destino = Ruta[Paso];
		bMoverse = true;
	}
	else if (Estado == EEstado::Esperando)
	{
		// En la fila del mostrador: se acomoda en su puesto.
		Destino = N->PuestoEnFila(this);
		bMoverse = FVector::Dist2D(Destino, GetActorLocation()) > 10.f;
	}
	else if (Estado == EEstado::Mirando)
	{
		Espera -= DeltaSeconds;
		if (Espera <= 0.f)
		{
			Llegar();
		}
	}

	// Caminar: en linea recta al siguiente punto, girando hacia donde va.
	if (bMoverse)
	{
		// Los pies siguen la altura del camino: nadie se queda andando a la altura de donde empezó.
		FVector Suelo = GetActorLocation();
		Suelo.Z = FMath::FInterpConstantTo(Suelo.Z, Destino.Z, DeltaSeconds, 400.f);
		SetActorLocation(Suelo);
		FVector Hacia = Destino - GetActorLocation();
		Hacia.Z = 0.f;
		const float Dist = Hacia.Size();
		// Afuera aprietan el paso: el estacionamiento no debe frenar el ritmo de la tienda.
		const bool Afuera = Nave.IsValid() && Nave->GetActorTransform().InverseTransformPosition(GetActorLocation()).X < -2450.f;
		const float Avance = FMath::Min(Dist, Velocidad * (!Afuera ? 1.f : bVisita ? 1.25f : 1.75f) * DeltaSeconds);
		if (Dist > 1.f)
		{
			const FVector Dir = Hacia / Dist;
			SetActorLocation(GetActorLocation() + Dir * Avance);
			const FRotator Giro = FMath::RInterpTo(GetActorRotation(), Dir.Rotation(), DeltaSeconds, 8.f);
			SetActorRotation(FRotator(0.f, Giro.Yaw, 0.f));
		}
		if (Estado == EEstado::Caminando && Dist - Avance < 5.f)
		{
			++Paso;
			if (!Ruta.IsValidIndex(Paso))
			{
				Llegar();
			}
		}
	}
	Animar(DeltaSeconds);
	// Lo que va a pagar viaja en sus manos, no flotando delante.
	if(AMuestraVendible* M=Compra.Get()) M->SetActorLocation(Malla->GetSocketLocation(TEXT("Carga")));
}

void AClienteNave::SeguirPedido(FVector Destino,int Puesto,int Edad,const TCHAR* Producto,float Dt)
{
	Estado=EEstado::Quieto;
	EdadPedido=Edad;
	if(Edad<27 && Nave.IsValid()) Nave->PasoClientes=.6f;
	const FVector Antes=GetActorLocation();
	// La edad avanza por décimas: frenar al acercarse quita el tironeo.
	const FVector P=FMath::VInterpConstantTo(Antes,Destino,Dt,FMath::Clamp(30.f+8.5f*float(FVector::Dist2D(Antes,Destino)),30.f,375.f));
	SetActorLocation(P);
	if((P-Antes).SizeSquared2D()>.001)
	{
		SetActorRotation(FMath::RInterpTo(GetActorRotation(),(P-Antes).Rotation(),Dt,10.f));
	}
	const int Orden=Edad<15?-1:Puesto;
	if(Orden!=UltimoPuesto)
	{
		UltimoPuesto=Orden;
		if(Orden<0) return;
		Globo->SetRelativeLocation(FVector(0,0,Modelos[Modelo].Alto+30+Puesto*24));
		Globo->SetTextRenderColor(Puesto?FColor(146,235,255):FColor(255,211,103));
		Decir(FString::Printf(TEXT("%d · %s\n%s"),Puesto+1,*NombreEspecie,Producto),0.f);
	}
}

void AClienteNave::SalirDeCocina()
{
	auto* N=Nave.Get();
	if(!N){ Destroy(); return; }
	// Sin plato se va porque se cansó de esperar.
	if(!Plato && EdadPedido>=150+1150) Decir(IdiomaJE::Ingles()?TEXT("I'm leaving!"):TEXT("¡Me voy!"),3.f);
	else Globo->SetVisibility(false);
	EdadPedido=0;
	const FVector Local=N->GetActorTransform().InverseTransformPosition(GetActorLocation());
	Ruta.Reset();
	if(Local.X>650)
	{
		Ruta.Add(N->PuntoLocal(FVector(Local.X,-680,3)));
		Ruta.Add(N->PuntoLocal(FVector(-1200,-680,3)));
	}
	else if(Local.X>-1200) Ruta.Add(N->PuntoLocal(FVector(-1200,-225,3)));
	Ruta.Add(N->PuntoLocal(FVector(-2120,65,3)));
	Ruta.Append(N->RutaHastaVehiculo());
	Velocidad=335;
	Paso=0;
	Meta=EMeta::Salir;
	Estado=EEstado::Caminando;
}

void AClienteNave::Llegar()
{
	ANaveTiendaBlockout* N = Nave.Get();
	if (!N)
	{
		return;
	}
	switch (Meta)
	{
	case EMeta::Entrar:
		if (bEncargo)
		{
			Ruta = N->RutaAMisiones();
			Paso = 0;
			Meta = EMeta::Misiones;
			Estado = EEstado::Caminando;
			break;
		}
		Exhibidor = N->ReservarExhibidor(Prefiere);
		if (Exhibidor == INDEX_NONE)
		{
			Decir(TEXT("Hmm... no hay nada para mí"));
			Irse();
		}
		else
		{
			Ruta = N->RutaAExhibidor(Exhibidor);
			Paso = 0;
			Meta = EMeta::Exhibidor;
			Estado = EEstado::Caminando;
		}
		break;

	case EMeta::Exhibidor:
		if (Estado == EEstado::Caminando)
		{
			// Se queda mirando el producto un momento antes de decidirse.
			Estado = EEstado::Mirando;
			Espera = 1.6f;
			const FVector Mirar = N->PosicionExhibidor(Exhibidor) - GetActorLocation();
			SetActorRotation(FRotator(0.f, Mirar.Rotation().Yaw, 0.f));
			Decir(TEXT("Ooh..."), 1.6f);
			return;
		}
		if (AMuestraVendible* Muestra = N->TomarDeExhibidor(Exhibidor))
		{
			Compra = Muestra;
			const int32 OrigenCompra=Exhibidor;
			Exhibidor = INDEX_NONE; // ya no lo tiene reservado
			Precio = N->PrecioDe(Muestra);
			Muestra->Encerrar(Raiz, GetActorLocation() + GetActorForwardVector() * Modelos[Modelo].Carga.X + FVector(0.f, 0.f, Modelos[Modelo].Carga.Y));
			Decir(Muestra->Nombre == Prefiere ? TEXT("¡Justo lo que buscaba!") : TEXT("Me lo llevo"));
			Ruta = N->RutaAlMostrador(OrigenCompra);
			Paso = 0;
			Meta = EMeta::Mostrador;
			Estado = EEstado::Caminando;
		}
		else
		{
			Decir(TEXT("Ya no está..."));
			Irse();
		}
		break;

	case EMeta::Mostrador:
		Estado = EEstado::Esperando;
		N->EntrarFila(this);
		Decir(JE_FORMATO("Cóbrame: %d cr", "Ring me up: %d cr", Precio), 999.f);
		break;

	case EMeta::Misiones:
		if (Estado == EEstado::Caminando)
		{
			// Le cuenta al empleado lo que necesita.
			const FVector Mirar = N->PosicionEmpleado() - GetActorLocation();
			SetActorRotation(FRotator(0.f, Mirar.Rotation().Yaw, 0.f));
			MuestraEncargo = N->PedirEncargo(Prefiere, CantidadEncargo);
			Decir(JE_FORMATO("Necesito %d x %s", "I need %d x %s", CantidadEncargo, *IdiomaJE::Tr(MuestraEncargo)), 3.f);
			Estado = EEstado::Mirando;
			Espera = 3.f;
			return;
		}
		if (N->RegistrarEncargo(NombreEspecie, MuestraEncargo, CantidadEncargo))
		{
			if (N->Empleado.IsValid())
			{
				N->Empleado->Decir(TEXT("¡Anotado! Queda en el tablero"), 3.f);
			}
			Decir(TEXT("¡Gracias!"));
		}
		else if (N->Empleado.IsValid())
		{
			N->Empleado->Decir(TEXT("Lo siento, el tablero está lleno"), 3.f);
		}
		Irse();
		break;

	case EMeta::Salir:
		if (bVisita) { bVolvio = bGuiado = true; Estado = EEstado::Quieto; }
		else Destroy();
		break;
	}
}

AMuestraVendible* AClienteNave::CompraPendiente() const
{
	return Compra.Get();
}

void AClienteNave::Cobrado()
{
	if (ANaveTiendaBlockout* N = Nave.Get())
	{
		N->SalirFila(this);
	}
	if (AMuestraVendible* Muestra = Compra.Get())
	{
		// Ya es suya: se va con ella en las manos. La muestra de la tienda se borra para que no cuente dos veces.
		const auto* De=Muestra->Malla.Get();
		Llevar(De->GetStaticMesh());
		if(Plato)
		{
			Plato->SetWorldScale3D(De->GetComponentScale());
			for(int32 I=0;I<De->GetNumMaterials();++I) Plato->SetMaterial(I,De->GetMaterial(I));
		}
		Muestra->Destroy();
	}
	Compra = nullptr;
	Decir(TEXT("¡Gracias!"));
	Irse();
}

void AClienteNave::Irse()
{
	ANaveTiendaBlockout* N = Nave.Get();
	if (!N)
	{
		Destroy();
		return;
	}
	if (Exhibidor != INDEX_NONE && !Compra.IsValid())
	{
		N->LiberarExhibidor(Exhibidor);
	}
	N->SalirFila(this);
	Ruta = N->RutaSalida(GetActorLocation());
	if (Regreso.Num())
	{
		// Del paso de peatones en adelante, cada quien va a su propio auto.
		const FTransform Marco = N->GetActorTransform();
		Ruta.RemoveAll([&Marco](const FVector& P) { return Marco.InverseTransformPosition(P).X < -2750.f; });
		Ruta.Append(Regreso);
	}
	Paso = 0;
	Meta = EMeta::Salir;
	Estado = EEstado::Caminando;
}

void AClienteNave::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Si se va sin pagar (o se destruye), lo que llevaba vuelve a desaparecer con el.
	if (ANaveTiendaBlockout* N = Nave.Get())
	{
		N->SalirFila(this);
	}
	if (AMuestraVendible* Muestra = Compra.Get())
	{
		Muestra->Destroy();
	}
	Super::EndPlay(EndPlayReason);
}
