#include "CreativoJE.h"

#include "Async/Async.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CreativoPanel.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "IdiomaJE.h"
#include "InterfazJE.h"
#include "IslasJE.h"
#include "KitFilo.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "PhysicsEngine/BodySetup.h"
#include "PlanetaMinas.h"
#include "Sistema/EnemigoJE.h"
#include "UnrealClient.h"
#include "Widgets/Input/SEditableText.h"

namespace
{
	const FName MarcaCreativo(TEXT("JECreativo"));
	constexpr double AlcanceCreativo = 30000.;

	FString NumCreativo(const FVector& V, int32 Dec = 2) { return FString::Printf(TEXT("%.*f,%.*f,%.*f"), Dec, V.X, Dec, V.Y, Dec, V.Z); }
	FString NumCreativo(const FTransform& T)
	{
		// Un cuaternion y su opuesto son el mismo giro: se escribe siempre igual.
		FQuat Q = T.GetRotation();
		if (Q.W < 0) Q = -Q;
		return FString::Printf(TEXT("%s,%.6f,%.6f,%.6f,%.6f,%s"), *NumCreativo(T.GetLocation(), 3), Q.X, Q.Y, Q.Z, Q.W, *NumCreativo(T.GetScale3D(), 4));
	}
	bool LeidosCreativo(const FString& S, TArray<double>& N, int32 Cuantos)
	{
		TArray<FString> P;
		S.ParseIntoArray(P, TEXT(","));
		N.Reset();
		for (const FString& X : P)
		{
			const double V = FCString::Atod(*X);
			if (!FMath::IsFinite(V)) return false;
			N.Add(V);
		}
		return N.Num() == Cuantos;
	}
	bool LeerCreativo(const FString& S, FTransform& T)
	{
		TArray<double> N;
		if (!LeidosCreativo(S, N, 10)) return false;
		// Los decimales leidos se dejan tal cual: la clave de la pieza sale del mismo texto.
		FQuat Q(N[3], N[4], N[5], N[6]);
		if (FMath::Abs(Q.SizeSquared() - 1.) > 1e-4) Q = Q.GetNormalized();
		T = FTransform(Q, FVector(N[0], N[1], N[2]), FVector(N[7], N[8], N[9]));
		return true;
	}
	bool LeerCreativo(const FString& S, FVector& V)
	{
		TArray<double> N;
		if (!LeidosCreativo(S, N, 3)) return false;
		V = FVector(N[0], N[1], N[2]);
		return true;
	}
	bool IgualCreativo(const FTransform& A, const FTransform& B, double Cm = .5)
	{
		return A.GetLocation().Equals(B.GetLocation(), Cm) && A.GetScale3D().Equals(B.GetScale3D(), .002)
			&& A.GetRotation().AngularDistance(B.GetRotation()) < .002;
	}
	FTransform EnDueno(const FTransform& Mundo, const AActor* A) { return A ? Mundo.GetRelativeTransform(A->GetActorTransform()) : Mundo; }
	FTransform EnMundo(const FTransform& Rel, const AActor* A) { return A ? Rel * A->GetActorTransform() : Rel; }
	bool Bloquea(const UPrimitiveComponent* C) { return C->IsQueryCollisionEnabled() && C->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block; }
	FString TxtCreativo(const TCHAR* ES, const TCHAR* EN) { return IdiomaJE::Ingles() ? EN : ES; }

	/** Forma de la caja parecida: la pared invisible que corresponde a una pieza visible. */
	bool Gemelas(const FBox& A, const FBox& B)
	{
		const FVector Ta = A.GetSize(), Tb = B.GetSize();
		if (FVector::Dist(A.GetCenter(), B.GetCenter()) > 15. + Ta.GetMax() * .12) return false;
		for (int32 K = 0; K < 3; ++K) if (FMath::Abs(Ta[K] - Tb[K]) > 15. + FMath::Max(Ta[K], Tb[K]) * .25) return false;
		return true;
	}
}

// =====================================================================
// El texto del diseno
// =====================================================================

bool FCambioJE::Nulo() const
{
	return !bCopia && !bBorrado && !bColor && Solido < 0 && IgualCreativo(Pose, Base, .01);
}

FString FCambioJE::Fuente() const
{
	return FString::Printf(TEXT("%s|%s|%s|%s"), *Clase, *NumCreativo(PosDueno, 0), *Malla, *NumCreativo(Base));
}

FString FCambioJE::Linea() const
{
	return FString::Join(TArray<FString>{ Id, Clase, NumCreativo(PosDueno, 0), Malla, NumCreativo(Base), NumCreativo(IslaCentro), NumCreativo(IslaTamano), FString::FromInt(Tris),
		bCopia ? TEXT("copia") : TEXT("-"), bBorrado ? TEXT("quitada") : TEXT("-"), NumCreativo(Pose),
		bColor ? NumCreativo(FVector(Color.R, Color.G, Color.B), 4) : FString(TEXT("-")), FString::FromInt(Solido) }, TEXT("\t"));
}

bool FCambioJE::Leer(const FString& Linea, FCambioJE& C)
{
	TArray<FString> P;
	Linea.ParseIntoArray(P, TEXT("\t"), false);
	if (P.Num() != 13 || P[0].IsEmpty()) return false;
	C = FCambioJE();
	C.Id = P[0]; C.Clase = P[1]; C.Malla = P[3];
	C.Tris = FCString::Atoi(*P[7]);
	C.bCopia = P[8] == TEXT("copia");
	C.bBorrado = P[9] == TEXT("quitada");
	C.Solido = FMath::Clamp(FCString::Atoi(*P[12]), -1, 1);
	if (C.bColor = P[11] != TEXT("-"); C.bColor)
	{
		FVector V;
		if (!LeerCreativo(P[11], V)) return false;
		C.Color = FLinearColor(V.X, V.Y, V.Z);
	}
	return LeerCreativo(P[2], C.PosDueno) && LeerCreativo(P[4], C.Base) && LeerCreativo(P[5], C.IslaCentro) && LeerCreativo(P[6], C.IslaTamano) && LeerCreativo(P[10], C.Pose);
}

FString DisenoJE::RutaJuego() { return FPaths::ProjectContentDir() / TEXT("Diseno/Mapa.txt"); }
FString DisenoJE::RutaLocal() { return FPaths::ProjectSavedDir() / TEXT("Diseno/Mapa.txt"); }

bool DisenoJE::Cargar(const FString& Ruta, FMapa& M)
{
	M.Reset();
	TArray<FString> Lineas;
	if (!FFileHelper::LoadFileToStringArray(Lineas, *Ruta)) return false;
	for (const FString& L : Lineas)
	{
		if (L.TrimStartAndEnd().IsEmpty() || L.StartsWith(TEXT("#"))) continue;
		FCambioJE C;
		if (FCambioJE::Leer(L, C)) M.Add(C.Id, C);
		else UE_LOG(LogTemp, Warning, TEXT("CREATIVO linea ilegible en %s: %s"), *Ruta, *L.Left(120));
	}
	return true;
}

bool DisenoJE::Guardar(const FString& Ruta, const FMapa& M)
{
	TArray<FString> Lineas;
	for (const auto& Par : M) Lineas.Add(Par.Value.Linea());
	Lineas.Sort();
	Lineas.Insert(TEXT("# Diseno del modo creativo. Una linea por cambio; lo escribe el juego (Docs/Creativo.md)."), 0);
	// Primero aparte y luego en su lugar: un corte a mitad no deja el diseno a medias.
	const FString Nuevo = Ruta + TEXT(".nuevo");
	return FFileHelper::SaveStringToFile(FString::Join(Lineas, TEXT("\n")) + TEXT("\n"), *Nuevo, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
		&& IFileManager::Get().Move(*Ruta, *Nuevo, true, true);
}

DisenoJE::FMapa DisenoJE::Juntar(const FMapa& Antes, const FMapa& Juego, const FMapa& Local)
{
	FMapa R = Juego;
	TSet<FString> Ids;
	for (const auto& P : Antes) Ids.Add(P.Key);
	for (const auto& P : Local) Ids.Add(P.Key);
	for (const FString& Id : Ids)
	{
		const FCambioJE* A = Antes.Find(Id);
		const FCambioJE* L = Local.Find(Id);
		if ((!A && !L) || (A && L && *A == *L)) continue;
		if (L) R.Add(Id, *L);
		else R.Remove(Id);
	}
	return R;
}

// =====================================================================
// Aplicar el diseno sobre el escenario
// =====================================================================

bool UCreativoJE::DoesSupportWorldType(const EWorldType::Type Tipo) const { return Tipo == EWorldType::Game || Tipo == EWorldType::PIE; }
TStatId UCreativoJE::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UCreativoJE, STATGROUP_Tickables); }

bool UCreativoJE::Activo(const UObject* Contexto)
{
	const UWorld* W = Contexto ? Contexto->GetWorld() : nullptr;
	const UCreativoJE* C = W ? W->GetSubsystem<UCreativoJE>() : nullptr;
	return C && C->bActivo;
}

void UCreativoJE::OnWorldBeginPlay(UWorld& Mundo)
{
	Super::OnWorldBeginPlay(Mundo);
	if (!FParse::Param(FCommandLine::Get(), TEXT("SinDiseno"))) Cargar();
	if (FParse::Param(FCommandLine::Get(), TEXT("PruebaCreativo"))) PasoPrueba = 0;
}

void UCreativoJE::Cargar()
{
	DisenoJE::Cargar(DisenoJE::RutaJuego(), Juego);
	Diseno = Juego;
	// En patrulla los dos tienen que ver lo mismo: solo cuenta el diseno del juego.
	bSoloJuego = GetWorld()->GetNetMode() != NM_Standalone || FParse::Param(FCommandLine::Get(), TEXT("RedVeta"));
	DisenoJE::FMapa Local, Antes;
	if (!bSoloJuego && DisenoJE::Cargar(DisenoJE::RutaLocal(), Local))
	{
		DisenoJE::Cargar(FPaths::GetPath(DisenoJE::RutaLocal()) / TEXT("Base.txt"), Antes);
		Diseno = DisenoJE::Juntar(Antes, Juego, Local);
	}
	// Lo ultimo publicado desde aqui, al dia con lo que trajo el juego nuevo.
	if (!bSoloJuego && DisenoJE::Cargar(FPaths::GetPath(DisenoJE::RutaLocal()) / TEXT("Publicado.txt"), Publicado))
	{
		if (!Antes.Num()) DisenoJE::Cargar(FPaths::GetPath(DisenoJE::RutaLocal()) / TEXT("Base.txt"), Antes);
		Publicado = DisenoJE::Juntar(Antes, Juego, Publicado);
	}
	else Publicado = Juego;
	bBuscar = Diseno.Num() > 0;
	if (bBuscar) UE_LOG(LogTemp, Display, TEXT("CREATIVO diseno cambios=%d del_juego=%d"), Diseno.Num(), Juego.Num());
}

void UCreativoJE::Deinitialize()
{
	if (bActivo) Salir();
	if (bSucio) Guardar(false);
	// Las mallas siguen cargadas en la partida siguiente: se devuelven enteras.
	for (auto& Par : Fuentes)
		if (Par.Value.Ocultas.Num() && Par.Value.Malla.IsValid() && Par.Value.Islas) IslasJE::Ocultar(Par.Value.Malla.Get(), *Par.Value.Islas, {});
	for (auto& Par : Cuerpos)
		if (Par.Key) Par.Key->SetBodySetup(Par.Value);
	Fuentes.Reset();
	IslasJE::Vaciar();
	Super::Deinitialize();
}

AActor* UCreativoJE::Taller()
{
	if (!Mesa)
	{
		FActorSpawnParameters P;
		P.ObjectFlags |= RF_Transient;
		Mesa = GetWorld()->SpawnActor<AActor>(P);
		auto* R = NewObject<USceneComponent>(Mesa);
		Mesa->SetRootComponent(R);
		R->RegisterComponent();
	}
	return Mesa;
}

void UCreativoJE::Contar()
{
	Usos.Reset();
	Actores.Reset();
	for (TActorIterator<AActor> A(GetWorld()); A; ++A)
	{
		++Actores.FindOrAdd(A->GetClass()->GetFName());
		A->ForEachComponent<UStaticMeshComponent>(false, [this](UStaticMeshComponent* C)
		{
			if (C->GetStaticMesh() && !C->ComponentHasTag(MarcaCreativo)) Usos.FindOrAdd(C->GetStaticMesh()) += C->IsA<UInstancedStaticMeshComponent>() ? 2 : 1;
		});
	}
}

bool UCreativoJE::Repetida(const AActor* A) { return Actores.FindRef(A->GetClass()->GetFName()) > 1; }

bool UCreativoJE::Separable(const UStaticMeshComponent* C)
{
	UStaticMesh* M = C->GetStaticMesh();
	return !C->IsA<UInstancedStaticMeshComponent>() && Usos.FindRef(M) == 1 && IslasJE::Legible(M);
}

bool UCreativoJE::Fundida(const UStaticMeshComponent* C)
{
	if (!Separable(C)) return false;
	const auto I = IslasJE::De(C->GetStaticMesh(), false);
	return I && I->Num() > 40 && C->Bounds.BoxExtent.GetMax() > 700.;
}

/** Engancha cada cambio con su pieza. El codigo arma y rehace el escenario por partes, asi que se repite. */
void UCreativoJE::Buscar()
{
	TMap<FString, const FCambioJE*> Faltan;
	for (const auto& Par : Diseno)
	{
		const FString Clave = Par.Value.Fuente();
		const FFuente* F = Fuentes.Find(Clave);
		if (F && (Par.Value.Clase.IsEmpty() || (F->Comp.IsValid() && F->Dueno.IsValid()))) continue;
		Faltan.Add(Clave, &Par.Value);
	}
	Perdidos = 0;
	if (!Faltan.Num()) return;
	Contar();

	// Lo que el juego rehizo se lleva sus piezas; las que quedaran sueltas se quitan.
	for (const auto& Par : Faltan)
		if (FFuente* F = Fuentes.Find(Par.Key))
		{
			for (FTrozo& X : F->Trozos) if (X.Comp.IsValid()) X.Comp->DestroyComponent();
			if (F->Suplente.IsValid()) F->Suplente->DestroyComponent();
			Fuentes.Remove(Par.Key);
		}
	TSet<FString> Listas;
	TMultiMap<UStaticMesh*, TPair<FString, const FCambioJE*>> PorMalla;
	for (const auto& Par : Faltan)
	{
		const FCambioJE& C = *Par.Value;
		if (C.Clase.IsEmpty())
		{
			if (auto* M = LoadObject<UStaticMesh>(nullptr, *C.Malla, nullptr, LOAD_NoWarn | LOAD_Quiet))
			{
				FFuente& F = Fuentes.Add(Par.Key);
				F.Malla = M;
				F.Dueno = Taller();
				Listas.Add(Par.Key);
			}
		}
		else if (auto* M = FindObject<UStaticMesh>(nullptr, *C.Malla)) PorMalla.Add(M, { Par.Key, Par.Value });
	}
	if (PorMalla.Num())
		for (TActorIterator<AActor> A(GetWorld()); A; ++A)
			A->ForEachComponent<UStaticMeshComponent>(false, [&](UStaticMeshComponent* C)
			{
				if (!C->IsRegistered() || C->ComponentHasTag(MarcaCreativo) || !PorMalla.Contains(C->GetStaticMesh())) return;
				TArray<TPair<FString, const FCambioJE*>> Candidatos;
				PorMalla.MultiFind(C->GetStaticMesh(), Candidatos);
				for (const auto& Par : Candidatos)
				{
					const FCambioJE& X = *Par.Value;
					if (Listas.Contains(Par.Key) || X.Clase != A->GetClass()->GetName()) continue;
					if (!X.PosDueno.IsZero() && FVector::Dist(X.PosDueno, A->GetActorLocation()) > 60.) continue;
					int32 Inst = INDEX_NONE;
					if (auto* Varias = Cast<UInstancedStaticMeshComponent>(C))
					{
						for (int32 I = 0; I < Varias->GetInstanceCount() && Inst == INDEX_NONE; ++I)
						{
							FTransform W;
							Varias->GetInstanceTransform(I, W, true);
							if (IgualCreativo(EnDueno(W, *A), X.Base, 1.)) Inst = I;
						}
						if (Inst == INDEX_NONE) continue;
					}
					else if (!IgualCreativo(EnDueno(C->GetComponentTransform(), *A), X.Base, 1.)) continue;
					FFuente& F = Fuentes.Add(Par.Key);
					F.Comp = C;
					F.Instancia = Inst;
					F.Dueno = *A;
					F.Malla = C->GetStaticMesh();
					F.Base = X.Base;
					Listas.Add(Par.Key);
				}
			});
	if (Listas.Num()) Aplicar(Listas);
	for (const auto& Par : Diseno) if (!Fuentes.Contains(Par.Value.Fuente())) ++Perdidos;
}

int32 UCreativoJE::IslaDe(const FIslasMalla& I, const FCambioJE& C, const TSet<int32>* Usadas) const
{
	int32 Mejor = INDEX_NONE;
	// Tiene que ser la misma: ante la duda no se toca ninguna.
	double Nota = 1.5;
	for (int32 K = 0; K < I.Num(); ++K)
	{
		const FVector Centro(I.Cajas[K].GetCenter());
		if (FMath::Abs(Centro.X - C.IslaCentro.X) > 2. || (Usadas && Usadas->Contains(K))) continue;
		const double N = FVector::Dist(Centro, C.IslaCentro) + FVector::Dist(FVector(I.Cajas[K].GetSize()), C.IslaTamano)
			+ (I.Tris(K) == C.Tris ? 0. : 1.);
		if (N < Nota) { Nota = N; Mejor = K; }
	}
	return Mejor;
}

UStaticMeshComponent* UCreativoJE::Nuevo(AActor* Dueno, UStaticMesh* Malla)
{
	auto* C = NewObject<UStaticMeshComponent>(Dueno, NAME_None, RF_Transient);
	C->ComponentTags.Add(MarcaCreativo);
	C->SetMobility(EComponentMobility::Movable);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetStaticMesh(Malla);
	if (Dueno->GetRootComponent()) C->SetupAttachment(Dueno->GetRootComponent());
	C->RegisterComponent();
	return C;
}

UStaticMesh* UCreativoJE::MallaDe(UStaticMesh* Malla, const FIslasMalla* Islas, TArray<int32> Cuales)
{
	if (!Islas || !Cuales.Num()) return Malla;
	Cuales.Sort();
	uint32 H = 0;
	for (int32 I : Cuales) H = HashCombine(H, GetTypeHash(I));
	const FString Clave = FString::Printf(TEXT("%s|%d|%u"), *Malla->GetPathName(), Cuales.Num(), H);
	if (const auto* Ya = Extraidas.Find(Clave)) return *Ya;
	auto* M = IslasJE::Extraer(this, Malla, *Islas, Cuales);
	if (M) Extraidas.Add(Clave, M);
	return M;
}

UMaterialInterface* UCreativoJE::Tinte(UMaterialInterface* De, const FLinearColor& Color)
{
	static const TCHAR* Ruta = TEXT("/Game/Creativo/M_CreativoTinte.M_CreativoTinte");
	auto* Molde = LoadObject<UMaterialInterface>(nullptr, Ruta, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Molde) return De;
	const FString Clave = GetPathNameSafe(De) + Color.ToString();
	if (const auto* Ya = Tintes.Find(Clave)) return *Ya;
	auto* M = UMaterialInstanceDynamic::Create(Molde, this);
	M->SetVectorParameterValue(TEXT("Tinte"), Color);
	TArray<UTexture*> Texturas;
	if (De) De->GetUsedTextures(Texturas);
	UTexture* Base = nullptr;
	for (UTexture* X : Texturas)
	{
		if (!X || !X->IsA<UTexture2D>()) continue;
		const FString N = X->GetName();
		if (!N.StartsWith(TEXT("T_"))) continue;
		if (N.Contains(TEXT("Normal"))) { M->SetTextureParameterValue(TEXT("Normal"), X); M->SetScalarParameterValue(TEXT("ConNormal"), 1.f); }
		else if (N.Contains(TEXT("ORM"))) { M->SetTextureParameterValue(TEXT("ORM"), X); M->SetScalarParameterValue(TEXT("ConORM"), 1.f); }
		else if (N.Contains(TEXT("Luz")) || N.Contains(TEXT("Faros"))) { M->SetTextureParameterValue(TEXT("Luz"), X); M->SetScalarParameterValue(TEXT("ConLuz"), 1.f); }
		else if (!Base || N.Contains(TEXT("Color"))) Base = X;
	}
	if (Base) { M->SetTextureParameterValue(TEXT("Base"), Base); M->SetScalarParameterValue(TEXT("ConBase"), 1.f); }
	Tintes.Add(Clave, M);
	return M;
}

void UCreativoJE::Vestir(UStaticMeshComponent* C, const TArray<TWeakObjectPtr<UMaterialInterface>>& De, const FCambioJE& Cambio)
{
	for (int32 I = 0; I < De.Num(); ++I)
		C->SetMaterial(I, Cambio.bColor ? Tinte(De[I].Get(), Cambio.Color) : De[I].Get());
}

void UCreativoJE::Aplicar(const TSet<FString>& Claves)
{
	TMap<FString, TArray<const FCambioJE*>> Listas;
	for (const auto& Par : Diseno)
	{
		const FString K = Par.Value.Fuente();
		if (Claves.Contains(K)) Listas.FindOrAdd(K).Add(&Par.Value);
	}
	for (const FString& Clave : Claves)
	{
		FFuente* F = Fuentes.Find(Clave);
		if (!F || !F->Malla.IsValid() || !F->Dueno.IsValid()) continue;
		const FCambioJE* Entera = nullptr;
		TArray<const FCambioJE*> Piezas;
		if (const auto* L = Listas.Find(Clave))
			for (const FCambioJE* C : *L)
			{
				SinPieza.Remove(C->Id);
				// El modelo entero se rehizo con otra forma: el cambio era para el anterior.
				if (!C->Tris && !C->Clase.IsEmpty() && !C->IslaTamano.Equals(F->Malla->GetBoundingBox().GetSize(), 1.)) SinPieza.Add(C->Id);
				else if (!C->bCopia && C->Tris == 0) Entera = C;
				else Piezas.Add(C);
			}
		if (F->Comp.IsValid())
		{
			if (!F->Materiales.Num()) for (UMaterialInterface* M : F->Comp->GetMaterials()) F->Materiales.Add(M);
			AplicarEntera(*F, Entera);
		}
		else if (!F->Materiales.Num())
			for (const FStaticMaterial& M : F->Malla->GetStaticMaterials()) F->Materiales.Add(M.MaterialInterface);
		AplicarTrozos(*F, Piezas);
	}
}

void UCreativoJE::AplicarEntera(FFuente& F, const FCambioJE* C)
{
	if (!C && !F.bEntera) return;
	auto* Comp = F.Comp.Get();
	auto* Varias = Cast<UInstancedStaticMeshComponent>(Comp);
	if (!F.bEntera)
	{
		F.bEntera = true;
		F.Choque = Comp->GetCollisionEnabled();
		F.Perfil = Comp->GetCollisionProfileName();
		F.Movil = Comp->Mobility;
	}
	const FTransform Mundo = EnMundo(C ? C->Pose : F.Base, F.Dueno.Get());

	// Una de varias copias iguales: la instancia se encoge y la sustituye un componente propio.
	if (Varias)
	{
		FTransform Escondida = EnMundo(F.Base, F.Dueno.Get());
		if (C) Escondida.SetScale3D(FVector(.001));
		Varias->UpdateInstanceTransform(F.Instancia, Escondida, true, true, true);
		if (!C || C->bBorrado)
		{
			if (F.Suplente.IsValid()) F.Suplente->DestroyComponent();
			F.Suplente.Reset();
			F.bEntera = C != nullptr;
			return;
		}
		if (!F.Suplente.IsValid())
		{
			F.Suplente = Nuevo(F.Dueno.Get(), F.Malla.Get());
			F.Suplente->SetCastShadow(Comp->CastShadow);
		}
		F.Suplente->SetWorldTransform(Mundo);
		Vestir(F.Suplente.Get(), F.Materiales, *C);
		if (C->Solido == 1) F.Suplente->SetCollisionProfileName(TEXT("BlockAll"));
		else F.Suplente->BodyInstance.CopyBodyInstancePropertiesFrom(&Comp->BodyInstance);
		F.Suplente->SetCollisionEnabled(C->Solido == 0 ? ECollisionEnabled::NoCollision : C->Solido == 1 ? ECollisionEnabled::QueryAndPhysics : F.Choque.GetValue());
		return;
	}

	if (C && !F.bAnimada)
	{
		if (Comp->Mobility != EComponentMobility::Movable) Comp->SetMobility(EComponentMobility::Movable);
		Comp->SetWorldTransform(Mundo, false, nullptr, ETeleportType::TeleportPhysics);
	}
	else if (!C && !F.bAnimada) Comp->SetWorldTransform(Mundo, false, nullptr, ETeleportType::TeleportPhysics);
	F.Puesto = C ? C->Pose : F.Base;
	const bool bFuera = C && C->bBorrado;
	if (bFuera != F.bBorrada)
	{
		F.bBorrada = bFuera;
		Comp->SetVisibility(!bFuera);
		for (USceneComponent* Hijo : Comp->GetAttachChildren()) if (Hijo && Hijo->IsA<ULightComponent>()) Hijo->SetVisibility(!bFuera);
	}
	FCambioJE Limpio;
	Vestir(Comp, F.Materiales, C ? *C : Limpio);
	if (C && C->Solido == 1) Comp->SetCollisionProfileName(TEXT("BlockAll"));
	else if (Comp->GetCollisionProfileName() != F.Perfil) Comp->SetCollisionProfileName(F.Perfil);
	Comp->SetCollisionEnabled(bFuera || (C && C->Solido == 0) ? ECollisionEnabled::NoCollision
		: C && C->Solido == 1 ? ECollisionEnabled::QueryAndPhysics : F.Choque.GetValue());
	if (!C) F.bEntera = false;
}

void UCreativoJE::AplicarTrozos(FFuente& F, const TArray<const FCambioJE*>& Lista)
{
	const bool bIslas = Lista.ContainsByPredicate([](const FCambioJE* C) { return C->Tris > 0; });
	if (bIslas && !F.Islas) F.Islas = IslasJE::De(F.Malla.Get());
	TSet<int32> Ocultas;
	TArray<FTrozo> Quiero;
	TArray<const FCambioJE*> Ejemplo;
	TMap<FString, int32> Donde;
	for (const FCambioJE* C : Lista)
	{
		int32 Isla = INDEX_NONE;
		if (C->Tris > 0)
		{
			Isla = F.Islas ? IslaDe(*F.Islas, *C, C->bCopia ? nullptr : &Ocultas) : INDEX_NONE;
			if (Isla == INDEX_NONE) { SinPieza.Add(C->Id); continue; }
			if (!C->bCopia) Ocultas.Add(Isla);
		}
		if (C->bBorrado) continue;
		// Las copias enteras van solas; las islas con el mismo cambio, juntas.
		const FString Clave = Isla == INDEX_NONE ? C->Id : FString::Printf(TEXT("%d %s %s %d"), C->bCopia, *NumCreativo(C->Pose), C->bColor ? *C->Color.ToString() : TEXT("-"), C->Solido);
		int32& N = Donde.FindOrAdd(Clave, INDEX_NONE);
		if (N == INDEX_NONE)
		{
			N = Quiero.AddDefaulted();
			Quiero[N].Pose = C->Pose;
			Quiero[N].Solido = C->Solido;
			Ejemplo.Add(C);
		}
		if (Isla != INDEX_NONE) Quiero[N].Islas.Add(Isla);
		Quiero[N].Ids.Add(C->Id);
	}
	for (int32 I = 0; I < Quiero.Num(); ++I)
	{
		FTrozo& Q = Quiero[I];
		const FCambioJE& C = *Ejemplo[I];
		// Un modelo sin forma de choque propia se copia entero para poder darsela.
		const UBodySetup* Cuerpo = F.Malla->GetBodySetup();
		if (!Q.Islas.Num() && C.Solido != 0 && IslasJE::Legible(F.Malla.Get()) && (!Cuerpo || (!Cuerpo->AggGeom.GetElementCount() && Cuerpo->CollisionTraceFlag != CTF_UseComplexAsSimple)))
		{
			if (!F.Islas) F.Islas = IslasJE::De(F.Malla.Get());
			if (F.Islas) for (int32 K = 0; K < F.Islas->Num(); ++K) Q.Islas.Add(K);
		}
		Q.Firma = FString::JoinBy(Q.Islas, TEXT(","), [](int32 X) { return FString::FromInt(X); });
		// Mover no rehace la malla: se reutiliza el componente que ya tiene esas islas.
		const int32 Ya = F.Trozos.IndexOfByPredicate([&](const FTrozo& X) { return X.Comp.IsValid() && X.Firma == Q.Firma && (Q.Islas.Num() || X.Ids == Q.Ids); });
		if (Ya != INDEX_NONE)
		{
			Q.Comp = F.Trozos[Ya].Comp;
			F.Trozos.RemoveAtSwap(Ya);
		}
		else if (UStaticMesh* M = MallaDe(F.Malla.Get(), F.Islas.Get(), Q.Islas))
		{
			Q.Comp = Nuevo(F.Dueno.Get(), M);
			if (F.Comp.IsValid()) Q.Comp->SetCastShadow(F.Comp->CastShadow);
		}
		if (!Q.Comp.IsValid()) continue;
		Q.Comp->SetWorldTransform(EnMundo(Q.Pose, F.Dueno.Get()), false, nullptr, ETeleportType::TeleportPhysics);
		Vestir(Q.Comp.Get(), F.Materiales, C);
	}
	for (FTrozo& X : F.Trozos) if (X.Comp.IsValid()) X.Comp->DestroyComponent();
	F.Trozos = MoveTemp(Quiero);

	const bool bCambia = Ocultas.Num() != F.Ocultas.Num() || !Ocultas.Includes(F.Ocultas);
	if (bCambia && F.Comp.IsValid() && F.Islas)
	{
		IslasJE::Ocultar(F.Malla.Get(), *F.Islas, Ocultas);
		// Solo el detalle completo lleva las piezas quitadas.
		F.Comp->SetForcedLodModel(Ocultas.Num() ? 1 : 0);
		F.Comp->MarkRenderStateDirty();
	}
	F.Ocultas = MoveTemp(Ocultas);
	EsperaChoque = .35f;
}

/** Lo que se quita o se mueve deja de chocar donde estaba, tambien en las paredes invisibles que lleva debajo. */
void UCreativoJE::Choques()
{
	struct FHueco { FBox Caja; FString Fuente; bool bChocaba; };
	TArray<FHueco> Huecos;
	for (auto& Par : Fuentes)
	{
		FFuente& F = Par.Value;
		if (!F.Comp.IsValid() || !F.Dueno.IsValid()) continue;
		const FTransform W = EnMundo(F.Base, F.Dueno.Get());
		const bool bChoca = Bloquea(F.Comp.Get());
		if (F.Islas) for (int32 I : F.Ocultas) Huecos.Add({ FBox(F.Islas->Cajas[I]).TransformBy(W), Par.Key, bChoca });
		if (F.bEntera && !F.Suplente.IsValid() && F.Choque != ECollisionEnabled::QueryAndPhysics)
			Huecos.Add({ F.Malla->GetBoundingBox().TransformBy(W), Par.Key, false });
	}
	ConGemela.Reset();
	Contar();
	bool bFalta = false;
	TMap<UStaticMesh*, TPair<UStaticMeshComponent*, TSet<int32>>> Quitar;
	for (TActorIterator<AActor> A(GetWorld()); A; ++A)
		A->ForEachComponent<UStaticMeshComponent>(false, [&](UStaticMeshComponent* C)
		{
			UStaticMesh* M = C->GetStaticMesh();
			if (!M || C->ComponentHasTag(MarcaCreativo) || C->GetCollisionEnabled() == ECollisionEnabled::NoCollision || !Separable(C)) return;
			const FFuente* Propia = nullptr;
			for (const auto& Par : Fuentes) if (Par.Value.Comp == C) Propia = &Par.Value;
			TSet<int32> Fuera;
			if (Propia) Fuera = Propia->Ocultas;
			if (!C->IsVisible() && Bloquea(C))
				for (const FHueco& H : Huecos)
				{
					if (H.bChocaba || !C->Bounds.GetBox().Intersect(H.Caja)) continue;
					const auto I = IslasJE::De(M, false);
					if (!I) { bFalta = true; break; }
					for (int32 K = 0; K < I->Num(); ++K)
						if (Gemelas(FBox(I->Cajas[K]).TransformBy(C->GetComponentTransform()), H.Caja))
						{
							Fuera.Add(K);
							ConGemela.Add(H.Fuente);
						}
				}
			if (Fuera.Num() || SinChoque.Contains(M)) Quitar.Add(M, { C, MoveTemp(Fuera) });
		});
	for (auto& Par : Quitar)
	{
		UStaticMesh* M = Par.Key;
		const TSet<int32>& Fuera = Par.Value.Value;
		const TSet<int32>* Antes = SinChoque.Find(M);
		if (Antes && Antes->Num() == Fuera.Num() && Antes->Includes(Fuera)) continue;
		const auto I = IslasJE::De(M, false);
		if (!I) { bFalta = true; continue; }
		SinChoque.Add(M, Fuera);
		if (!Cuerpos.Contains(M)) Cuerpos.Add(M, M->GetBodySetup());
		TWeakObjectPtr<UStaticMeshComponent> Comp = Par.Value.Key;
		if (!Fuera.Num())
		{
			M->SetBodySetup(Cuerpos[M]);
			Comp->RecreatePhysicsState();
			continue;
		}
		TWeakObjectPtr<UCreativoJE> Yo(this);
		IslasJE::Cuerpo(M, *I, Fuera, true, [Yo, Comp, M, Fuera](UBodySetup* B)
		{
			// Si cambio mientras se calculaba, vale el ultimo.
			const TSet<int32>* Ahora = Yo.IsValid() && Comp.IsValid() ? Yo->SinChoque.Find(M) : nullptr;
			if (!Ahora || Ahora->Num() != Fuera.Num() || !Ahora->Includes(Fuera)) return;
			if (const UBodySetup* De = Yo->Cuerpos.FindRef(M))
			{
				B->DefaultInstance.CopyBodyInstancePropertiesFrom(&De->DefaultInstance);
				B->PhysMaterial = De->PhysMaterial;
			}
			M->SetBodySetup(B);
			Comp->RecreatePhysicsState();
		});
	}
	for (auto& Par : Fuentes)
	{
		FFuente& F = Par.Value;
		const bool bAuto = (F.Comp.IsValid() && (F.bEntera ? F.Choque == ECollisionEnabled::QueryAndPhysics : Bloquea(F.Comp.Get())))
			|| !F.Comp.IsValid() || ConGemela.Contains(Par.Key);
		for (FTrozo& X : F.Trozos)
		{
			if (!X.Comp.IsValid()) continue;
			const bool bChoca = X.Solido == 1 || (X.Solido < 0 && bAuto);
			UStaticMesh* M = X.Comp->GetStaticMesh();
			if (bChoca && X.Islas.Num() && F.Islas && !ConCuerpo.Contains(M))
			{
				ConCuerpo.Add(M);
				TWeakObjectPtr<UStaticMeshComponent> Comp = X.Comp;
				IslasJE::Cuerpo(F.Malla.Get(), *F.Islas, TSet<int32>(X.Islas), false, [Comp, M = TWeakObjectPtr<UStaticMesh>(M)](UBodySetup* B)
				{
					if (!M.IsValid()) return;
					M->SetBodySetup(B);
					if (Comp.IsValid()) Comp->RecreatePhysicsState();
				});
			}
			if (bChoca) X.Comp->SetCollisionProfileName(TEXT("BlockAll"));
			X.Comp->SetCollisionEnabled(bChoca ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		}
	}
	EsperaChoque = bFalta ? .5f : -1.f;
}

/** El juego tambien toca sus piezas: las que mueve el mismo no se pueden rediseñar. */
void UCreativoJE::Vigilar()
{
	for (auto& Par : Fuentes)
	{
		FFuente& F = Par.Value;
		if (!F.Comp.IsValid() || !F.Dueno.IsValid()) continue;
		for (FTrozo& X : F.Trozos)
			if (X.Comp.IsValid() && !F.bBorrada && X.Comp->IsVisible() != F.Comp->IsVisible()) X.Comp->SetVisibility(F.Comp->IsVisible());
		if (!F.bEntera || F.Instancia != INDEX_NONE || F.bAnimada) continue;
		if (F.bBorrada && F.Comp->IsVisible()) F.Comp->SetVisibility(false);
		if (IgualCreativo(EnDueno(F.Comp->GetComponentTransform(), F.Dueno.Get()), F.Puesto, 1.)) { F.Pisadas = 0; continue; }
		if (++F.Pisadas > 3)
		{
			F.bAnimada = true;
			Mensaje = TxtCreativo(TEXT("Esa pieza la mueve el juego: se puede pintar o quitar, pero no mover."), TEXT("The game itself moves that part: you can paint or remove it, but not move it."));
		}
		else F.Comp->SetWorldTransform(EnMundo(F.Puesto, F.Dueno.Get()), false, nullptr, ETeleportType::TeleportPhysics);
	}
}

// =====================================================================
// Elegir
// =====================================================================

bool UCreativoJE::Entra(const UStaticMeshComponent* C) const
{
	const AActor* A = C->GetOwner();
	if (!C->IsRegistered() || !C->GetStaticMesh() || !A || A->IsHidden() || A->IsA<APawn>() || A == Mesa) return false;
	if (A->GetAttachParentActor() && A->GetAttachParentActor()->IsA<APawn>()) return false;
	if (!C->IsVisible() && !(bInvisibles && Bloquea(C))) return false;
	for (const FMarca& X : MarcasElegidas) if (X.Comp == C) return false;
	for (const FMarca& X : MarcasMira) if (X.Comp == C) return false;
	// Lo que se recoge, se vende o va y viene no es escenario.
	static const TSet<FString> Fuera = { TEXT("MuestraVendible"), TEXT("BotinRedVeta"), TEXT("ClienteNave") };
	return !Fuera.Contains(A->GetClass()->GetName());
}

UCreativoJE::FVista UCreativoJE::Mira() const
{
	FVista V{ Lugar, GiroVisto.Vector() };
	const auto* PC = GetWorld()->GetFirstPlayerController();
	FVector2D R;
	if (bCursor && PC && GEngine->GameViewport && GEngine->GameViewport->GetMousePosition(R))
	{
		FVector P, D;
		if (PC->DeprojectScreenPositionToWorld(R.X, R.Y, P, D)) V.Dir = D;
	}
	return V;
}

bool UCreativoJE::Apuntar(FGolpe& G)
{
	const FVista V = Mira();
	const FVector A = V.Desde, B = A + V.Dir * AlcanceCreativo;
	auto Tocar = [&](UStaticMeshComponent* C, UStaticMesh* M, const FTransform& W, int32 Inst, const TSet<int32>* Sin, const FTrozo* Solo)
	{
		const FVector La = W.InverseTransformPosition(A), Lb = W.InverseTransformPosition(B);
		if (!FMath::LineBoxIntersection(M->GetBoundingBox().ExpandBy(1.), La, Lb, Lb - La)) return;
		auto Anotar = [&](double Dist, const FVector& N, int32 Isla)
		{
			G.T = Dist;
			G.Normal = W.TransformVectorNoScale(N).GetSafeNormal();
			G.Comp = C;
			G.Instancia = Inst;
			G.Isla = Isla;
		};
		if (!IslasJE::Legible(M))
		{
			FVector P, N;
			float H;
			if (FMath::LineExtentBoxIntersection(M->GetBoundingBox(), La, Lb, FVector::ZeroVector, P, N, H) && H > 0.f && H < G.T) Anotar(H, N, INDEX_NONE);
			return;
		}
		const auto I = IslasJE::De(M, false);
		if (!I) return;
		auto Una = [&](int32 K)
		{
			if (!FMath::LineBoxIntersection(FBox(I->Cajas[K]).ExpandBy(.5), La, Lb, Lb - La)) return;
			double Dist = G.T;
			FVector N;
			if (IslasJE::Rayo(M, *I, K, La, Lb, Dist, N)) Anotar(Dist, N, K);
		};
		if (Solo && Solo->Islas.Num()) { for (int32 K : Solo->Islas) Una(K); }
		else for (int32 K = 0; K < I->Num(); ++K) if (!Sin || !Sin->Contains(K)) Una(K);
	};

	TMap<const UStaticMeshComponent*, const FFuente*> Tocadas;
	for (const auto& Par : Fuentes)
	{
		if (Par.Value.Comp.IsValid()) Tocadas.Add(Par.Value.Comp.Get(), &Par.Value);
		for (const FTrozo& X : Par.Value.Trozos)
		{
			if (!X.Comp.IsValid() || !Par.Value.Malla.IsValid() || !X.Comp->IsVisible()) continue;
			const double Antes = G.T;
			Tocar(X.Comp.Get(), Par.Value.Malla.Get(), X.Comp->GetComponentTransform(), INDEX_NONE, nullptr, &X);
			if (G.T < Antes) G.Id = X.Ids[FMath::Clamp(X.Islas.IndexOfByKey(G.Isla), 0, X.Ids.Num() - 1)];
		}
		if (Par.Value.Suplente.IsValid())
		{
			const double Antes = G.T;
			Tocar(Par.Value.Suplente.Get(), Par.Value.Malla.Get(), Par.Value.Suplente->GetComponentTransform(), INDEX_NONE, nullptr, nullptr);
			if (G.T < Antes)
				for (const auto& D : Diseno) if (!D.Value.bCopia && !D.Value.Tris && D.Value.Fuente() == Par.Key) G.Id = D.Key;
		}
	}
	const FBox Tramo = FBox(TArray<FVector>{ A, B });
	for (TActorIterator<AActor> Actor(GetWorld()); Actor; ++Actor)
		Actor->ForEachComponent<UStaticMeshComponent>(false, [&](UStaticMeshComponent* C)
		{
			if (C->ComponentHasTag(MarcaCreativo) || !Entra(C)) return;
			const FBox Zona = C->Bounds.GetBox();
			if (!Zona.Intersect(Tramo) || !FMath::LineBoxIntersection(Zona.ExpandBy(1.), A, B, B - A)) return;
			const double Antes = G.T;
			if (auto* Varias = Cast<UInstancedStaticMeshComponent>(C))
			{
				for (int32 K = 0; K < Varias->GetInstanceCount(); ++K)
				{
					FTransform W;
					Varias->GetInstanceTransform(K, W, true);
					if (W.GetScale3D().GetAbsMax() > .002) Tocar(C, C->GetStaticMesh(), W, K, nullptr, nullptr);
				}
			}
			else
			{
				const FFuente* const* F = Tocadas.Find(C);
				Tocar(C, C->GetStaticMesh(), C->GetComponentTransform(), INDEX_NONE, F ? &(*F)->Ocultas : nullptr, nullptr);
			}
			if (G.T < Antes) G.Id.Reset();
		});
	G.Punto = FMath::Lerp(A, B, G.T);
	return G.Comp.IsValid();
}

FCambioJE UCreativoJE::Describir(UStaticMeshComponent* C, int32 Instancia, int32 Isla)
{
	const AActor* A = C->GetOwner();
	FTransform W = C->GetComponentTransform();
	if (auto* Varias = Cast<UInstancedStaticMeshComponent>(C)) Varias->GetInstanceTransform(Instancia, W, true);
	FCambioJE D;
	D.Clase = A->GetClass()->GetName();
	if (Repetida(A)) D.PosDueno = A->GetActorLocation();
	D.Malla = C->GetStaticMesh()->GetPathName();
	D.Base = EnDueno(W, A);
	// Si ya se movio entera, la base es donde la puso el juego.
	for (const auto& Par : Fuentes) if (Par.Value.Comp == C && Par.Value.Instancia == Instancia) D.Base = Par.Value.Base;
	// Se guarda redondeada: la clave tiene que salir igual al leerla del archivo.
	LeerCreativo(NumCreativo(D.Base), D.Base);
	LeerCreativo(NumCreativo(D.PosDueno, 0), D.PosDueno);
	if (const auto I = Isla != INDEX_NONE ? IslasJE::De(C->GetStaticMesh()) : nullptr)
	{
		// Redondeado como en el archivo, para que se compare igual.
		LeerCreativo(NumCreativo(FVector(I->Cajas[Isla].GetCenter())), D.IslaCentro);
		LeerCreativo(NumCreativo(FVector(I->Cajas[Isla].GetSize())), D.IslaTamano);
		D.Tris = I->Tris(Isla);
	}
	else LeerCreativo(NumCreativo(C->GetStaticMesh()->GetBoundingBox().GetSize()), D.IslaTamano);
	D.Pose = D.Base;
	D.Id = FMD5::HashAnsiString(*FString::Printf(TEXT("%s|%s|%s|%d"), *D.Fuente(), *NumCreativo(D.IslaCentro), *NumCreativo(D.IslaTamano), D.Tris)).Left(16);
	return D;
}

const FCambioJE* UCreativoJE::Ver(const FString& Id) const
{
	const FCambioJE* C = Diseno.Find(Id);
	return C ? C : Conocidos.Find(Id);
}

AActor* UCreativoJE::DuenoDe(const FCambioJE& C) const
{
	if (C.Clase.IsEmpty()) return nullptr;
	if (const FFuente* F = Fuentes.Find(C.Fuente()); F && F->Dueno.IsValid()) return F->Dueno.Get();
	for (TActorIterator<AActor> A(GetWorld()); A; ++A)
		if (A->GetClass()->GetName() == C.Clase && (C.PosDueno.IsZero() || FVector::Dist(A->GetActorLocation(), C.PosDueno) < 60.)) return *A;
	return nullptr;
}

FTransform UCreativoJE::Sitio(const FCambioJE& C) const { return EnMundo(C.Pose, DuenoDe(C)); }

FBox UCreativoJE::Caja(const FCambioJE& C)
{
	FBox B = FBox::BuildAABB(C.IslaCentro, C.IslaTamano * .5);
	if (!C.Tris)
	{
		const auto* M = FindObject<UStaticMesh>(nullptr, *C.Malla);
		if (!M) return FBox(ForceInit);
		B = M->GetBoundingBox();
	}
	return B.TransformBy(Sitio(C));
}

void UCreativoJE::Vecinas(const FBox& Zona, double Maximo, TArray<FString>& Fuera)
{
	for (const auto& Par : Fuentes)
		for (const FTrozo& X : Par.Value.Trozos)
			for (const FString& Id : X.Ids)
				if (const FCambioJE* C = Ver(Id))
					if (const FBox B = Caja(*C); B.IsValid && B.Intersect(Zona) && B.GetSize().GetMax() <= Maximo) Fuera.AddUnique(Id);
	for (TActorIterator<AActor> A(GetWorld()); A; ++A)
		A->ForEachComponent<UStaticMeshComponent>(false, [&](UStaticMeshComponent* C)
		{
			if (C->ComponentHasTag(MarcaCreativo) || !Entra(C) || !C->Bounds.GetBox().Intersect(Zona) || !Fundida(C)) return;
			const auto I = IslasJE::De(C->GetStaticMesh(), false);
			const FFuente* F = nullptr;
			for (const auto& Par : Fuentes) if (Par.Value.Comp == C) F = &Par.Value;
			if (F && F->bEntera) return;
			const FTransform W = C->GetComponentTransform();
			const FBox3f Local(Zona.InverseTransformBy(W));
			for (int32 K = 0; K < I->Num(); ++K)
			{
				if (!I->Cajas[K].Intersect(Local) || (F && F->Ocultas.Contains(K))) continue;
				const FBox B = FBox(I->Cajas[K]).TransformBy(W);
				if (!B.Intersect(Zona) || B.GetSize().GetMax() > Maximo) continue;
				FCambioJE D = Describir(C, INDEX_NONE, K);
				Fuera.AddUnique(D.Id);
				Conocidos.Add(D.Id, MoveTemp(D));
			}
		});
}

/** Lo que se elige con un clic: una pieza, o el objeto entero juntando las que se tocan. */
TArray<FString> UCreativoJE::Objeto(const FGolpe& G)
{
	TArray<FString> R;
	if (!G.Id.IsEmpty())
	{
		R.Add(G.Id);
		if (bPieza) return R;
		// Lo ya movido junto sigue junto.
		for (const auto& Par : Fuentes) for (const FTrozo& X : Par.Value.Trozos) if (X.Ids.Contains(G.Id)) R = X.Ids;
		const FCambioJE* C = Ver(G.Id);
		if (!C || !C->Tris) return R;
		const FTransform Junto = C->Pose.GetRelativeTransform(C->Base);
		const FString Clase = C->Clase;
		if (!IgualCreativo(C->Pose, C->Base, .01) || C->bCopia)
			for (const auto& Par : Diseno)
				if (Par.Value.Tris && Par.Value.bCopia == C->bCopia && Par.Value.Clase == Clase && !Par.Value.bBorrado
					&& IgualCreativo(Par.Value.Pose.GetRelativeTransform(Par.Value.Base), Junto, .05)) R.AddUnique(Par.Key);
		return R;
	}
	UStaticMeshComponent* C = G.Comp.Get();
	const FFuente* F = nullptr;
	for (const auto& Par : Fuentes) if (Par.Value.Comp == C && Par.Value.Instancia == G.Instancia) F = &Par.Value;
	const bool bIslas = G.Isla != INDEX_NONE && Separable(C) && !(F && F->bEntera) && IslasJE::De(C->GetStaticMesh())->Num() > 1;
	const bool bJuntar = Fundida(C);
	FCambioJE D = Describir(C, G.Instancia, bIslas && (bPieza || bJuntar || (F && F->Ocultas.Num())) ? G.Isla : INDEX_NONE);
	R.Add(D.Id);
	const FBox Semilla = [&]() { Conocidos.Add(D.Id, D); return Caja(D); }();
	if (bPieza || !D.Tris) return R;

	// Crecer por contacto sin tragarse suelos, muros ni tuberias largas.
	const double Grande = Semilla.GetSize().GetMax();
	if (Grande > 900.) return R;
	const double Tope = FMath::Clamp(Grande * 1.6, 250., 900.);
	const FBox Limite = Semilla.ExpandBy(FMath::Clamp(Grande, 150., 450.));
	for (int32 K = 0; K < R.Num() && R.Num() < 400; ++K)
	{
		TArray<FString> Cerca;
		Vecinas(Caja(*Ver(R[K])).ExpandBy(1.5), Tope, Cerca);
		for (const FString& Id : Cerca)
			if (!R.Contains(Id))
				if (const FBox B = Caja(*Ver(Id)); Limite.IsInside(B)) R.Add(Id);
	}
	return R;
}

void UCreativoJE::Elegir(bool bSumar)
{
	FGolpe G;
	const bool bHay = Apuntar(G);
	if (!bSumar) Seleccion.Reset();
	if (!bHay) return;
	const TArray<FString> Ids = Objeto(G);
	// Con Mayus, volver a tocar lo elegido lo suelta.
	if (bSumar && Seleccion.Contains(Ids[0])) Seleccion.RemoveAll([&](const FString& X) { return Ids.Contains(X); });
	else for (const FString& Id : Ids) Seleccion.AddUnique(Id);
	Mensaje.Reset();
}

void UCreativoJE::Crecer()
{
	const TArray<FString> Antes = Seleccion;
	for (const FString& Id : Antes)
	{
		if (Seleccion.Num() > 600) break;
		if (const FCambioJE* C = Ver(Id)) Vecinas(Caja(*C).ExpandBy(2.), 1500., Seleccion);
	}
}

void UCreativoJE::Soltar() { Seleccion.Reset(); }
const FCambioJE* UCreativoJE::Elegida() const { return Seleccion.Num() ? Ver(Seleccion[0]) : nullptr; }

FBox UCreativoJE::CajaElegida()
{
	FBox B(ForceInit);
	for (const FString& Id : Seleccion) if (const FCambioJE* C = Ver(Id)) B += Caja(*C);
	return B;
}

FString UCreativoJE::Resumen() const
{
	const FCambioJE* C = Elegida();
	if (!C) return TxtCreativo(TEXT("Nada elegido"), TEXT("Nothing selected"));
	FString N = FPaths::GetBaseFilename(C->Malla);
	N.RemoveFromStart(TEXT("SM_"));
	N.ReplaceInline(TEXT("_"), TEXT(" "));
	return Seleccion.Num() == 1 ? N : JE_FORMATO("%d piezas · %s", "%d pieces · %s", Seleccion.Num(), *N);
}

/** Brillo sobre lo elegido y lo señalado. */
void UCreativoJE::Marcar(TArray<FMarca>& Marcas, const TArray<FString>& Ids, const FLinearColor& Color)
{
	struct FGrupo { UStaticMesh* Malla; TSharedPtr<const FIslasMalla> Islas; TArray<int32> Cuales; FTransform W; };
	TMap<FString, FGrupo> Grupos;
	for (const FString& Id : Ids)
	{
		const FCambioJE* C = Ver(Id);
		UStaticMesh* M = C && !C->bBorrado ? FindObject<UStaticMesh>(nullptr, *C->Malla) : nullptr;
		if (!M) continue;
		FGrupo& G = Grupos.FindOrAdd(C->Fuente() + (C->Tris ? NumCreativo(C->Pose) : C->Id));
		G.Malla = M;
		G.W = Sitio(*C);
		if (C->Tris)
		{
			if (!G.Islas) G.Islas = IslasJE::De(M);
			if (G.Islas) if (const int32 I = IslaDe(*G.Islas, *C); I != INDEX_NONE) G.Cuales.AddUnique(I);
		}
	}
	TArray<FMarca> Nuevas;
	for (auto& Par : Grupos)
	{
		FGrupo& G = Par.Value;
		if (G.Islas && !G.Cuales.Num()) continue;
		const FString Firma = G.Malla->GetName() + TEXT("|") + FString::JoinBy(G.Cuales, TEXT(","), [](int32 I) { return FString::FromInt(I); });
		FMarca X;
		const int32 Ya = Marcas.IndexOfByPredicate([&](const FMarca& K) { return K.Comp.IsValid() && K.Firma == Firma; });
		if (Ya != INDEX_NONE) { X = Marcas[Ya]; Marcas.RemoveAtSwap(Ya); }
		else if (UStaticMesh* M = MallaDe(G.Malla, G.Islas.Get(), G.Cuales))
		{
			auto* Molde = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Creativo/M_CreativoMarca.M_CreativoMarca"), nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (!Molde) continue;
			X.Firma = Firma;
			X.Comp = Nuevo(Taller(), M);
			X.Comp->SetCastShadow(false);
			X.Comp->bAffectDistanceFieldLighting = false;
			X.Comp->bAffectDynamicIndirectLighting = false;
			auto* Mat = UMaterialInstanceDynamic::Create(Molde, X.Comp.Get());
			Mat->SetVectorParameterValue(TEXT("Color"), Color);
			for (int32 I = 0; I < FMath::Max(1, X.Comp->GetNumMaterials()); ++I) X.Comp->SetMaterial(I, Mat);
		}
		if (!X.Comp.IsValid()) continue;
		X.Comp->SetWorldTransform(G.W);
		Nuevas.Add(X);
	}
	for (FMarca& X : Marcas) if (X.Comp.IsValid()) X.Comp->DestroyComponent();
	Marcas = MoveTemp(Nuevas);
}

// =====================================================================
// Cambiar
// =====================================================================

void UCreativoJE::Poner(const FString& Id, const TOptional<FCambioJE>& C, TSet<FString>& Claves)
{
	if (const FCambioJE* Antes = Diseno.Find(Id))
	{
		Claves.Add(Antes->Fuente());
		Conocidos.Add(Id, *Antes);
	}
	if (C && !C->Nulo()) Diseno.Add(Id, *C);
	else
	{
		Diseno.Remove(Id);
		SinPieza.Remove(Id);
	}
	if (C)
	{
		Claves.Add(C->Fuente());
		Conocidos.Add(Id, *C);
	}
	else Seleccion.Remove(Id);
	bSucio = true;
	EsperaGuardar = 1.5f;
}

void UCreativoJE::Cambiar(const TArray<FCambioJE>& Lista, bool bApuntar)
{
	if (!Lista.Num()) return;
	TSet<FString> Claves;
	FPaso Paso;
	for (const FCambioJE& C : Lista)
	{
		const FCambioJE* Antes = Ver(C.Id);
		if (Antes && *Antes == C) continue;
		TOptional<FCambioJE> Era;
		if (Antes) Era = *Antes;
		Paso.Add(C.Id, { Era, C });
		Poner(C.Id, C, Claves);
	}
	if (!Paso.Num()) return;
	if (bApuntar)
	{
		Pasos.Add(MoveTemp(Paso));
		if (Pasos.Num() > 300) Pasos.RemoveAt(0);
		Rehechos.Reset();
	}
	for (const FString& K : Claves) if (!Fuentes.Contains(K)) bBuscar = true;
	if (bBuscar) { Buscar(); bBuscar = false; }
	Aplicar(Claves);
}

void UCreativoJE::Volver(TArray<FPaso>& De, TArray<FPaso>& A)
{
	if (bAgarre) FinAgarre(false);
	if (!De.Num()) return;
	const FPaso P = De.Pop();
	const bool bAtras = &De == &Pasos;
	TSet<FString> Claves;
	Seleccion.Reset();
	for (const auto& Par : P)
	{
		const TOptional<FCambioJE>& C = bAtras ? Par.Value.Key : Par.Value.Value;
		Poner(Par.Key, C, Claves);
		if (C && !C->bBorrado) Seleccion.AddUnique(Par.Key);
	}
	A.Add(P);
	Buscar();
	Aplicar(Claves);
}

void UCreativoJE::Deshacer() { Volver(Pasos, Rehechos); }
void UCreativoJE::Rehacer() { Volver(Rehechos, Pasos); }

void UCreativoJE::Transformar(const FTransform& M)
{
	TArray<FCambioJE> L;
	for (const FString& Id : Seleccion)
		if (const FCambioJE* C = Ver(Id))
		{
			const AActor* A = DuenoDe(*C);
			FCambioJE N = *C;
			N.Pose = EnDueno(EnMundo(C->Pose, A) * M, A);
			L.Add(MoveTemp(N));
		}
	Cambiar(L);
}

void UCreativoJE::Girar(int32 Eje, float Grados)
{
	FVector V = FVector::ZeroVector;
	V[Eje] = 1.;
	const FQuat Q(V, FMath::DegreesToRadians(Grados));
	if (bAgarre) { GiroAgarre = Q * GiroAgarre; return; }
	const FVector P = CajaElegida().GetCenter();
	Transformar(FTransform(-P) * FTransform(Q) * FTransform(P));
}

void UCreativoJE::Escalar(float Por)
{
	if (bAgarre) { EscalaAgarre = FMath::Clamp(EscalaAgarre * Por, .05f, 20.f); return; }
	const FVector P = CajaElegida().GetCenter();
	Transformar(FTransform(-P) * FTransform(FQuat::Identity, FVector::ZeroVector, FVector(Por)) * FTransform(P));
}

void UCreativoJE::Empujar(const FVector& Paso) { Transformar(FTransform(Paso)); }

void UCreativoJE::Enderezar()
{
	const FCambioJE* C = Elegida();
	if (!C) return;
	const FQuat Q = Sitio(*C).GetRotation();
	FRotator R = Q.Rotator();
	R = FRotator(FMath::GridSnap(R.Pitch, 90.), FMath::GridSnap(R.Yaw, 90.), FMath::GridSnap(R.Roll, 90.));
	const FVector P = CajaElegida().GetCenter();
	Transformar(FTransform(-P) * FTransform(R.Quaternion() * Q.Inverse()) * FTransform(P));
}

void UCreativoJE::Borrar()
{
	if (bAgarre) FinAgarre(false);
	TArray<FCambioJE> L;
	for (const FString& Id : Seleccion) if (const FCambioJE* C = Ver(Id)) { L.Add(*C); L.Last().bBorrado = true; }
	Cambiar(L);
	Seleccion.Reset();
	Senalada.Reset();
}

void UCreativoJE::Duplicar()
{
	if (bAgarre) FinAgarre(true);
	TArray<FCambioJE> L;
	for (const FString& Id : Seleccion)
		if (const FCambioJE* C = Ver(Id))
		{
			FCambioJE N = *C;
			N.bCopia = true;
			N.Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(16).ToLower();
			L.Add(MoveTemp(N));
		}
	if (!L.Num()) return;
	Cambiar(L);
	Seleccion.Reset();
	for (const FCambioJE& C : L) Seleccion.Add(C.Id);
	Agarrar();
}

bool UCreativoJE::Colocar(const FString& Ruta)
{
	if (bAgarre) FinAgarre(true);
	auto* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/%s.%s"), *Ruta, *FPaths::GetBaseFilename(Ruta)), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!M) return false;
	// Apoyado donde se mira; si no hay nada cerca, delante.
	const FBox B = M->GetBoundingBox();
	const double Lado = B.GetSize().GetMax();
	Cursor(false);
	const FVista V = Mira();
	FGolpe G;
	const bool bHay = Apuntar(G) && G.T * AlcanceCreativo < 2500. + Lado * 2.;
	FVector P = bHay ? G.Punto : V.Desde + V.Dir * (300. + Lado * 1.3);
	P -= FVector(B.GetCenter().X, B.GetCenter().Y, B.Min.Z);
	FCambioJE C;
	C.bCopia = true;
	C.Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(16).ToLower();
	C.Malla = M->GetPathName();
	C.Pose = FTransform(FRotator(0, FMath::GridSnap(Giro.Yaw + 180., 90.), 0), P);
	Cambiar({ C });
	Seleccion = { C.Id };
	Agarrar();
	return true;
}

void UCreativoJE::Pintar(const FLinearColor* Color)
{
	TArray<FCambioJE> L;
	for (const FString& Id : Seleccion)
		if (const FCambioJE* C = Ver(Id))
		{
			L.Add(*C);
			L.Last().bColor = Color != nullptr;
			if (Color) L.Last().Color = *Color;
		}
	Cambiar(L);
	VerColor = 2.5f;
}

void UCreativoJE::PonerSolido(int32 Valor)
{
	TArray<FCambioJE> L;
	for (const FString& Id : Seleccion) if (const FCambioJE* C = Ver(Id)) { L.Add(*C); L.Last().Solido = Valor; }
	Cambiar(L);
}

void UCreativoJE::Original()
{
	if (bAgarre) FinAgarre(false);
	TArray<FCambioJE> L;
	for (const FString& Id : Seleccion)
		if (const FCambioJE* C = Ver(Id))
		{
			FCambioJE N = *C;
			N.Pose = N.Base;
			N.bColor = N.bBorrado = false;
			N.Solido = -1;
			L.Add(MoveTemp(N));
		}
	Cambiar(L);
}

void UCreativoJE::Agarrar()
{
	if (bAgarre || !Seleccion.Num()) return;
	AntesAgarre.Reset();
	SitiosAgarre.Reset();
	for (const FString& Id : Seleccion)
		if (const FCambioJE* C = Ver(Id))
		{
			AntesAgarre.Add(Id, *C);
			SitiosAgarre.Add(Id, Sitio(*C));
		}
	Pivote = CajaElegida().GetCenter();
	const FVista V = Mira();
	Lejos = FMath::Max(50., FVector::Dist(V.Desde, Pivote));
	Desfase = Pivote - (V.Desde + V.Dir * Lejos);
	GiroAgarre = FQuat::Identity;
	EscalaAgarre = 1.f;
	bAgarre = true;
}

void UCreativoJE::MoverAgarre()
{
	const FVista V = Mira();
	FVector D = V.Desde + V.Dir * Lejos + Desfase - Pivote;
	if (Rejilla > 0.f) D = D.GridSnap(Rejilla);
	const FTransform M = FTransform(-Pivote) * FTransform(GiroAgarre, FVector::ZeroVector, FVector(EscalaAgarre)) * FTransform(Pivote + D);
	TArray<FCambioJE> L;
	for (const auto& Par : AntesAgarre)
	{
		FCambioJE N = Par.Value;
		N.Pose = EnDueno(SitiosAgarre[Par.Key] * M, DuenoDe(N));
		L.Add(MoveTemp(N));
	}
	Cambiar(L, false);
}

void UCreativoJE::FinAgarre(bool bAceptar)
{
	if (!bAgarre) return;
	if (bAceptar) MoverAgarre();
	bAgarre = false;
	TArray<FCambioJE> Ahora, Antes;
	for (const auto& Par : AntesAgarre)
	{
		if (const FCambioJE* C = Ver(Par.Key)) Ahora.Add(*C);
		Antes.Add(Par.Value);
	}
	// Vuelve sin apuntarlo y, si se acepta, un solo paso para deshacer.
	Cambiar(Antes, false);
	if (bAceptar) Cambiar(Ahora);
}

bool UCreativoJE::Guardar(bool bPunto)
{
	if (bSoloJuego) return false;
	const FString Ruta = DisenoJE::RutaLocal(), Carpeta = FPaths::GetPath(Ruta);
	const bool Bien = DisenoJE::Guardar(Ruta, Diseno) && DisenoJE::Guardar(Carpeta / TEXT("Base.txt"), Juego)
		&& DisenoJE::Guardar(Carpeta / TEXT("Publicado.txt"), Publicado);
	if (Bien)
	{
		bSucio = false;
		bPuntoPendiente = !bPunto;
		if (bPunto)
		{
			const FString Historia = Carpeta / TEXT("Historia");
			DisenoJE::Guardar(Historia / FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S")) + TEXT(".txt"), Diseno);
			TArray<FString> Viejos;
			IFileManager::Get().FindFiles(Viejos, *(Historia / TEXT("*.txt")), true, false);
			Viejos.Sort();
			for (int32 I = 0; I < Viejos.Num() - 30; ++I) IFileManager::Get().Delete(*(Historia / Viejos[I]));
			Mensaje = TxtCreativo(TEXT("Guardado en esta PC."), TEXT("Saved on this PC."));
		}
	}
	else Mensaje = TxtCreativo(TEXT("No se pudo guardar el diseño."), TEXT("Could not save the design."));
	return Bien;
}

// =====================================================================
// Publicar y volver atras
// =====================================================================

int32 UCreativoJE::SinPublicar(bool bYa) const
{
	// El panel pregunta en cada cuadro.
	if (!bYa && FPlatformTime::Seconds() - HoraPendientes < .3) return Pendientes;
	int32 N = 0;
	for (const auto& P : Diseno) { const auto* C = Publicado.Find(P.Key); N += !C || !(*C == P.Value); }
	for (const auto& P : Publicado) N += !Diseno.Contains(P.Key);
	Pendientes = N;
	HoraPendientes = FPlatformTime::Seconds();
	return N;
}

void UCreativoJE::Publicar()
{
	if (bAgarre) FinAgarre(true);
	if (Enviando() || !Guardar(true) || !SinPublicar()) return;
	FString Repo;
#if WITH_EDITOR
	Repo = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
#else
	// La misma nota que usan los ajustes de enemigos (AjustesEnemigoJE).
	FFileHelper::LoadFileToString(Repo, *(FPlatformMisc::GetEnvironmentVariable(TEXT("USERPROFILE")) / TEXT(".jeanerick-proyecto")));
	Repo.TrimStartAndEndInline();
#endif
	const bool bPrueba = FParse::Param(FCommandLine::Get(), TEXT("PruebaCreativo"));
	FString Practica;
	// Una prueba automatica nunca publica de verdad: necesita un repositorio de practica.
	if (FParse::Value(FCommandLine::Get(), TEXT("RepoDiseno="), Practica)) Repo = Practica;
	else if (bPrueba) return;
	Repo.RemoveFromEnd(TEXT("/"));
	const FString Carpeta = FPaths::ConvertRelativePathToFull(FPaths::GetPath(DisenoJE::RutaLocal()));
	const FString Guion = Carpeta / TEXT("Enviar.ps1"), Antes = Carpeta / TEXT("EnvioAntes.txt"), Ahora = Carpeta / TEXT("EnvioAhora.txt"), Respuesta = Carpeta / TEXT("EnvioRespuesta.txt");
	// El guion viaja dentro del juego; asi no depende de la rama que tenga la carpeta del proyecto.
	FString Texto;
	if (Repo.IsEmpty() || !FFileHelper::LoadFileToString(Texto, *(FPaths::ProjectContentDir() / TEXT("Diseno/Enviar.ps1")))
		|| !FFileHelper::SaveStringToFile(Texto, *Guion, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
		|| !DisenoJE::Guardar(Antes, Publicado) || !DisenoJE::Guardar(Ahora, Diseno)) { Envio = EEnvio::SinCarpeta; return; }
	IFileManager::Get().Delete(*Respuesta, false, true, true);
	FString Rama;
	if (!GConfig->GetString(TEXT("JeanErick.Equipo"), TEXT("RamaAjustes"), Rama, GGameIni) || Rama.IsEmpty()) Rama = TEXT("main");
	const FString Args = FString::Printf(TEXT("-NoProfile -NonInteractive -WindowStyle Hidden -ExecutionPolicy Bypass -File \"%s\" -Repo \"%s\" -Antes \"%s\" -Ahora \"%s\" -Resultado \"%s\" -Rama \"%s\""),
		*Guion, *Repo, *Antes, *Ahora, *Respuesta, *Rama);
	Envio = EEnvio::Enviando;
	ChoquesEnvio = 0;
	Mensaje.Reset();
	Async(EAsyncExecution::Thread, [Yo = TWeakObjectPtr<UCreativoJE>(this), Args, Respuesta, Mandado = Diseno]()
	{
		FProcHandle H = FPlatformProcess::CreateProc(TEXT("powershell.exe"), *Args, false, true, true, nullptr, 0, nullptr, nullptr);
		const double Limite = FPlatformTime::Seconds() + 120;
		while (H.IsValid() && FPlatformProcess::IsProcRunning(H) && FPlatformTime::Seconds() < Limite) FPlatformProcess::Sleep(.1f);
		if (H.IsValid())
		{
			if (FPlatformProcess::IsProcRunning(H)) FPlatformProcess::TerminateProc(H, true);
			FPlatformProcess::CloseProc(H);
		}
		TArray<FString> Lineas;
		FFileHelper::LoadFileToStringArray(Lineas, *Respuesta);
		AsyncTask(ENamedThreads::GameThread, [Yo, Lineas, Mandado]()
		{
			UE_LOG(LogTemp, Display, TEXT("CREATIVO_ENVIO %s"), *FString::Join(Lineas, TEXT(" | ")));
			if (!Yo.IsValid()) return;
			const FString Dice = Lineas.Num() ? Lineas[0] : TEXT("ERROR red");
			if (!Dice.StartsWith(TEXT("OK")))
			{
				Yo->Envio = Dice.Contains(TEXT("repo")) || Dice.Contains(TEXT("git")) ? EEnvio::SinCarpeta : Dice.Contains(TEXT("permiso")) ? EEnvio::SinPermiso : EEnvio::SinRed;
				return;
			}
			// Lo que choco con el cambio de otra persona sigue pendiente.
			DisenoJE::FMapa Quedo = Mandado;
			for (const FString& L : Lineas)
			{
				if (!L.StartsWith(TEXT("CONFLICTO "))) continue;
				const FString Id = L.Mid(10).TrimEnd();
				++Yo->ChoquesEnvio;
				if (const auto* C = Yo->Publicado.Find(Id)) Quedo.Add(Id, *C);
				else Quedo.Remove(Id);
			}
			Yo->Publicado = MoveTemp(Quedo);
			Yo->Envio = EEnvio::Llego;
			Yo->Guardar(false);
		});
	});
}

FString UCreativoJE::EstadoEnvio() const
{
	switch (Envio)
	{
	case EEnvio::Enviando: return TxtCreativo(TEXT("Publicando el diseño..."), TEXT("Publishing the design..."));
	case EEnvio::Llego:
		return ChoquesEnvio ? JE_FORMATO("Publicado, menos %d piezas que otra persona cambió antes.", "Published, except %d parts that someone else changed first.", ChoquesEnvio)
			: TxtCreativo(TEXT("Publicado. Entra en el juego de todos con la próxima actualización."), TEXT("Published. Everyone gets it with the next game update."));
	case EEnvio::SinRed: return TxtCreativo(TEXT("No se publicó: sin conexión. Tu diseño sigue guardado aquí."), TEXT("Not published: no connection. Your design is still saved here."));
	case EEnvio::SinPermiso: return TxtCreativo(TEXT("No se publicó: GitHub no lo aceptó. Revisa tu sesión de GitHub."), TEXT("Not published: GitHub did not accept it. Check your GitHub sign-in."));
	case EEnvio::SinCarpeta: return TxtCreativo(TEXT("No se publicó: no encuentro la carpeta del proyecto en esta PC."), TEXT("Not published: the project folder was not found on this PC."));
	default: return FString();
	}
}

TArray<UCreativoJE::FVersion> UCreativoJE::Versiones() const
{
	const FString Historia = FPaths::GetPath(DisenoJE::RutaLocal()) / TEXT("Historia");
	TArray<FString> Archivos;
	IFileManager::Get().FindFiles(Archivos, *(Historia / TEXT("*.txt")), true, false);
	Archivos.Sort([](const FString& A, const FString& B) { return A > B; });
	TArray<FVersion> R;
	for (const FString& A : Archivos)
	{
		// AAAAMMDD-HHMMSS.txt
		const FString N = FPaths::GetBaseFilename(A);
		if (N.Len() != 15) continue;
		auto Parte = [&N](int32 De, int32 Largo) { return FCString::Atoi(*N.Mid(De, Largo)); };
		const int32 A4 = Parte(0, 4), Mes = Parte(4, 2), Dia = Parte(6, 2), H = Parte(9, 2), Min = Parte(11, 2), Seg = Parte(13, 2);
		if (!FDateTime::Validate(A4, Mes, Dia, H, Min, Seg, 0)) continue;
		const FDateTime Hora(A4, Mes, Dia, H, Min, Seg);
		DisenoJE::FMapa M;
		if (DisenoJE::Cargar(Historia / A, M)) R.Add({ Historia / A, Hora, M.Num() });
	}
	return R;
}

void UCreativoJE::Restaurar(const FString& Archivo)
{
	DisenoJE::FMapa M;
	if (!DisenoJE::Cargar(Archivo, M)) return;
	if (bAgarre) FinAgarre(false);
	TSet<FString> Claves, Ids;
	FPaso Paso;
	for (const auto& P : Diseno) Ids.Add(P.Key);
	for (const auto& P : M) Ids.Add(P.Key);
	for (const FString& Id : Ids)
	{
		TOptional<FCambioJE> A, B;
		if (const auto* C = Diseno.Find(Id)) A = *C;
		if (const auto* C = M.Find(Id)) B = *C;
		if (A && B && *A == *B) continue;
		Paso.Add(Id, { A, B });
	}
	for (const auto& P : Paso) Poner(P.Key, P.Value.Value, Claves);
	if (Paso.Num()) { Pasos.Add(MoveTemp(Paso)); Rehechos.Reset(); }
	Seleccion.Reset();
	Buscar();
	Aplicar(Claves);
	Mensaje = TxtCreativo(TEXT("Diseño anterior recuperado. Publica si también lo quieres en el juego."), TEXT("Earlier design restored. Publish if you also want it in the game."));
}

// =====================================================================
// El modo: camara libre, teclado y raton
// =====================================================================

class FEntradaCreativo : public IInputProcessor
{
public:
	explicit FEntradaCreativo(UCreativoJE* M) : Modo(M) {}
	virtual void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {}
	static bool Escribiendo(FSlateApplication& S)
	{
		const auto W = S.GetKeyboardFocusedWidget();
		return W.IsValid() && W->GetTypeAsString().Contains(TEXT("EditableText"));
	}
	virtual bool HandleKeyDownEvent(FSlateApplication& S, const FKeyEvent& E) override
	{
		if (!Modo.IsValid() || Escribiendo(S) || E.IsAltDown()) return false;
		return Modo->TeclaAbajo(E.GetKey(), E.IsRepeat(), E.IsControlDown(), E.IsShiftDown());
	}
	virtual bool HandleKeyUpEvent(FSlateApplication& S, const FKeyEvent& E) override
	{
		if (Modo.IsValid()) Modo->TeclaArriba(E.GetKey());
		return Modo.IsValid() && !Escribiendo(S);
	}
	virtual bool HandleAnalogInputEvent(FSlateApplication&, const FAnalogInputEvent&) override { return Modo.IsValid(); }
	virtual bool HandleMouseMoveEvent(FSlateApplication&, const FPointerEvent& E) override
	{
		if (!Modo.IsValid() || Modo->ConCursor()) return false;
		Modo->RatonMueve(E.GetCursorDelta());
		return true;
	}
	virtual bool HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent& E) override
	{
		return Modo.IsValid() && Modo->RatonAbajo(E.GetEffectingButton(), E.GetScreenSpacePosition());
	}
	virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& S, const FPointerEvent& E) override { return HandleMouseButtonDownEvent(S, E); }
	virtual bool HandleMouseButtonUpEvent(FSlateApplication&, const FPointerEvent& E) override
	{
		if (Modo.IsValid()) Modo->RatonArriba(E.GetEffectingButton());
		return Modo.IsValid() && !Modo->ConCursor();
	}
	virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication&, const FPointerEvent& E, const FPointerEvent*) override
	{
		if (!Modo.IsValid() || Modo->SobrePanel(E.GetScreenSpacePosition())) return false;
		Modo->Rueda(E.GetWheelDelta());
		return true;
	}
	virtual const TCHAR* GetDebugName() const override { return TEXT("CreativoJE"); }
private:
	TWeakObjectPtr<UCreativoJE> Modo;
};

bool UCreativoJE::SobrePanel(const FVector2D& Pantalla) const { return bCursor && Panel.IsValid() && Panel->Encima(Pantalla); }

bool UCreativoJE::Entrar()
{
	auto* PC = GetWorld()->GetFirstPlayerController();
	auto* P = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
	auto* K = P ? P->FindComponentByClass<UKitFilo>() : nullptr;
	if (bActivo || bSoloJuego || !K || K->EstaMuerto() || K->ControlBloqueado() || !GEngine->GameViewport) return false;
	bActivo = true;
	bPideSalir = false;
	Contar();
	Lugar = PC->PlayerCameraManager->GetCameraLocation();
	Giro = GiroVisto = PC->PlayerCameraManager->GetCameraRotation();
	Giro.Roll = GiroVisto.Roll = 0.;
	Velocidad = FVector::ZeroVector;
	FActorSpawnParameters S;
	S.ObjectFlags |= RF_Transient;
	Camara = GetWorld()->SpawnActor<ACameraActor>(Lugar, Giro, S);
	auto* Lente = Camara->GetCameraComponent();
	Lente->bConstrainAspectRatio = false;
	Lente->SetFieldOfView(PC->PlayerCameraManager->GetFOVAngle());
	// Misma exposicion y color que jugando.
	if (const auto* Suya = P->FindComponentByClass<UCameraComponent>())
	{
		Lente->PostProcessSettings = Suya->PostProcessSettings;
		Lente->PostProcessBlendWeight = Suya->PostProcessBlendWeight;
	}
	Foco = NewObject<UPointLightComponent>(Camara);
	Foco->SetupAttachment(Lente);
	Foco->SetMobility(EComponentMobility::Movable);
	Foco->SetIntensityUnits(ELightUnits::Candelas);
	Foco->SetIntensity(90.f);
	Foco->SetAttenuationRadius(5000.f);
	Foco->SetCastShadows(false);
	Foco->RegisterComponent();
	Foco->SetVisibility(bLuz);
	PC->SetViewTarget(Camara);

	// El personaje espera invisible y a salvo.
	CuerpoAntes = P->GetActorTransform();
	CuerpoBien = CuerpoAntes.GetLocation();
	ZonaEntrada = K->Zona ? int32(K->Zona()) : INDEX_NONE;
	P->GetCharacterMovement()->StopMovementImmediately();
	P->GetCharacterMovement()->SetMovementMode(MOVE_None);
	P->SetActorEnableCollision(false);
	P->SetActorHiddenInGame(true);
	P->DisableInput(PC);
	bInmortalAntes = K->InmortalLab;
	K->InmortalLab = true;
	bQuietosAntes = AEnemigoJE::bTodosQuietos;
	AEnemigoJE::bTodosQuietos = true;

	Entrada = MakeShared<FEntradaCreativo>(this);
	FSlateApplication::Get().RegisterInputPreProcessor(Entrada, 0);
	SAssignNew(Panel, SCreativoPanel, this);
	GEngine->GameViewport->AddViewportWidgetContent(Panel.ToSharedRef(), 95);
	Teclas.Reset();
	Cursor(false);
	UE_LOG(LogTemp, Display, TEXT("CREATIVO entra en %s"), *Lugar.ToCompactString());
	return true;
}

void UCreativoJE::Salir()
{
	if (!bActivo) return;
	if (bAgarre) FinAgarre(true);
	bActivo = false;
	bPideSalir = false;
	Seleccion.Reset();
	Senalada.Reset();
	Marcar(MarcasElegidas, {}, FLinearColor::White);
	Marcar(MarcasMira, {}, FLinearColor::White);
	if (bSucio || bPuntoPendiente) Guardar(true);
	if (FSlateApplication::IsInitialized()) FSlateApplication::Get().UnregisterInputPreProcessor(Entrada);
	Entrada.Reset();
	if (Panel.IsValid() && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(Panel.ToSharedRef());
	Panel.Reset();
	AEnemigoJE::bTodosQuietos = bQuietosAntes;

	auto* PC = GetWorld()->GetFirstPlayerController();
	auto* P = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
	if (P)
	{
		// Aparece bajo la camara si hay suelo en la misma zona; si no, donde estaba.
		FTransform Donde = CuerpoAntes;
		const float Alto = P->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), Radio = P->GetCapsuleComponent()->GetScaledCapsuleRadius();
		FCollisionQueryParams Q(SCENE_QUERY_STAT(CreativoBajar), false, P);
		FHitResult H;
		const auto Forma = FCollisionShape::MakeCapsule(Radio, Alto);
		if (CuerpoBien.Equals(Lugar, 5.) && GetWorld()->SweepSingleByChannel(H, Lugar, Lugar - FVector(0, 0, 3000), FQuat::Identity, ECC_Pawn, Forma, Q)
			&& !H.bStartPenetrating && H.ImpactNormal.Z > .7)
			Donde = FTransform(FRotator(0, Giro.Yaw, 0), H.Location + FVector(0, 0, 3));
		P->SetActorLocationAndRotation(Donde.GetLocation(), Donde.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
		P->SetActorHiddenInGame(false);
		P->SetActorEnableCollision(true);
		P->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		P->EnableInput(PC);
		if (auto* K = P->FindComponentByClass<UKitFilo>()) K->InmortalLab = bInmortalAntes;
	}
	if (PC)
	{
		if (P) PC->SetViewTarget(P);
		PC->SetControlRotation(FRotator(FMath::Clamp(Giro.Pitch, -40., 20.), Giro.Yaw, 0));
		PC->FlushPressedKeys();
		PC->SetShowMouseCursor(false);
		PC->SetInputMode(FInputModeGameOnly());
	}
	if (Camara) Camara->Destroy();
	Camara = nullptr;
	Foco = nullptr;
	UE_LOG(LogTemp, Display, TEXT("CREATIVO sale cambios=%d"), Diseno.Num());
}

void UCreativoJE::Cursor(bool Si)
{
	auto* PC = GetWorld()->GetFirstPlayerController();
	if (!PC) return;
	bCursor = Si;
	Teclas.Reset();
	PC->SetShowMouseCursor(Si);
	if (Si)
	{
		FInputModeGameAndUI Modo;
		Modo.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Modo.SetHideCursorDuringCapture(false);
		PC->SetInputMode(Modo);
	}
	else PC->SetInputMode(FInputModeGameOnly());
}

bool UCreativoJE::TeclaAbajo(const FKey& K, bool bRepite, bool bCtrl, bool bMayus)
{
	Teclas.Add(K);
	const float Paso = Rejilla > 0.f ? Rejilla : 5.f;
	// Las flechas siguen el eje del mundo mas cercano a donde se mira.
	const double Yaw = FMath::GridSnap(Giro.Yaw, 90.);
	const FVector Frente = FRotator(0, Yaw, 0).Vector().GridSnap(1.), Lado = FRotator(0, Yaw + 90, 0).Vector().GridSnap(1.);
	if (K == EKeys::Up) Empujar(Frente * Paso);
	else if (K == EKeys::Down) Empujar(-Frente * Paso);
	else if (K == EKeys::Right) Empujar(Lado * Paso);
	else if (K == EKeys::Left) Empujar(-Lado * Paso);
	else if (K == EKeys::PageUp) Empujar(FVector(0, 0, Paso));
	else if (K == EKeys::PageDown) Empujar(FVector(0, 0, -Paso));
	else if (bCtrl && K == EKeys::Z) { if (bMayus) Rehacer(); else Deshacer(); }
	else if (bCtrl && K == EKeys::Y) Rehacer();
	else if (K == EKeys::Add || K == EKeys::Equals) Escalar(1.05f);
	else if (K == EKeys::Subtract || K == EKeys::Hyphen) Escalar(1.f / 1.05f);
	else if (bRepite) return true;
	else if (bCtrl && K == EKeys::D) { Teclas.Remove(K); Duplicar(); }
	else if (bCtrl && K == EKeys::S) { Teclas.Remove(K); Guardar(true); }
	else if (K == EKeys::R) Girar(EjeGiro, bMayus ? -PasoGiro : PasoGiro);
	else if (K == EKeys::T) EjeGiro = (EjeGiro + 1) % 3;
	else if (K == EKeys::G) { if (bAgarre) FinAgarre(true); else Agarrar(); }
	else if (K == EKeys::V) bPieza = !bPieza;
	else if (K == EKeys::F) Crecer();
	else if (K == EKeys::L) { bLuz = !bLuz; if (Foco) Foco->SetVisibility(bLuz); }
	else if (K == EKeys::X || K == EKeys::Delete) Borrar();
	else if (K == EKeys::Tab) Cursor(!bCursor);
	else if (K == EKeys::Escape)
	{
		if (bAgarre) FinAgarre(false);
		else if (Seleccion.Num()) Soltar();
		else PedirSalir();
	}
	else if (K == EKeys::F7) PedirSalir();
	return true;
}

void UCreativoJE::TeclaArriba(const FKey& K) { Teclas.Remove(K); }

void UCreativoJE::RatonMueve(const FVector2D& D)
{
	const FOpcionesJE& O = FOpcionesJE::Get();
	Giro.Yaw += D.X * .07 * O.Sensibilidad;
	Giro.Pitch = FMath::Clamp(Giro.Pitch - D.Y * .07 * O.Sensibilidad * (O.bInvertirY ? -1. : 1.), -89., 89.);
}

bool UCreativoJE::RatonAbajo(const FKey& Boton, const FVector2D& Pantalla)
{
	if (SobrePanel(Pantalla)) return false;
	if (bCursor) FSlateApplication::Get().SetAllUserFocusToGameViewport();
	else if (GEngine->GameViewport->Viewport && !GEngine->GameViewport->Viewport->HasMouseCapture()) Cursor(false);
	if (Boton == EKeys::RightMouseButton)
	{
		if (bAgarre) FinAgarre(false);
		else Soltar();
	}
	else if (Boton == EKeys::LeftMouseButton)
	{
		if (bAgarre) { FinAgarre(true); return true; }
		const bool bMayus = FSlateApplication::Get().GetModifierKeys().IsShiftDown();
		// Mantener sobre lo ya elegido lo agarra entero, sin volver a elegir.
		FGolpe G;
		const bool bYa = !bMayus && Apuntar(G) && [&]() { for (const FString& Id : Objeto(G)) if (Seleccion.Contains(Id)) return true; return false; }();
		if (!bYa) Elegir(bMayus);
		bClic = !bMayus && Seleccion.Num() > 0;
		HoraClic = FPlatformTime::Seconds();
	}
	return true;
}

void UCreativoJE::RatonArriba(const FKey& Boton)
{
	if (Boton != EKeys::LeftMouseButton) return;
	bClic = false;
	if (bAgarreClic) { bAgarreClic = false; FinAgarre(true); }
}

void UCreativoJE::Rueda(float N)
{
	if (bAgarre) Lejos = FMath::Clamp(Lejos * FMath::Pow(1.1, N), 50., 15000.);
	else Rapidez = FMath::Clamp(Rapidez * FMath::Pow(1.2f, N), .1f, 8.f);
}

void UCreativoJE::Volar(float Dt)
{
	auto Baja = [this](const FKey& K) { return Teclas.Contains(K); };
	const bool bCtrl = Baja(EKeys::LeftControl) || Baja(EKeys::RightControl);
	FVector Deseo = FVector::ZeroVector;
	if (!bCtrl)
	{
		const FRotationMatrix E(Giro);
		Deseo = E.GetUnitAxis(EAxis::X) * (Baja(EKeys::W) - Baja(EKeys::S)) + E.GetUnitAxis(EAxis::Y) * (Baja(EKeys::D) - Baja(EKeys::A));
		Deseo.Z += (Baja(EKeys::E) || Baja(EKeys::SpaceBar)) - Baja(EKeys::Q);
	}
	const bool bRapido = Baja(EKeys::LeftShift) || Baja(EKeys::RightShift);
	Deseo = Deseo.GetClampedToMaxSize(1.) * 1100. * Rapidez * (bRapido ? 3. : 1.);
	// Arranca suave y frena un poco antes.
	Velocidad = FMath::VInterpTo(Velocidad, Deseo, Dt, Deseo.IsZero() ? 9.f : 6.f);
	if (Velocidad.SizeSquared() < 4.) Velocidad = FVector::ZeroVector;
	Lugar += Velocidad * Dt;
	const FQuat Q = FMath::QInterpTo(GiroVisto.Quaternion(), Giro.Quaternion(), Dt, 28.f);
	GiroVisto = Q.Rotator();
	GiroVisto.Roll = 0.;
	Camara->SetActorLocationAndRotation(Lugar, GiroVisto);
}

/** El personaje sigue a la camara sin cambiar de zona, para que el juego no crea que viajo. */
void UCreativoJE::MoverCuerpo()
{
	auto* PC = GetWorld()->GetFirstPlayerController();
	APawn* P = PC ? PC->GetPawn() : nullptr;
	auto* K = P ? P->FindComponentByClass<UKitFilo>() : nullptr;
	if (!K) { PedirSalir(); return; }
	FVector D = Lugar;
	for (TActorIterator<APlanetaMinas> M(GetWorld()); M; ++M)
	{
		// Mas abajo el pozo rescata a quien cae.
		FVector L = M->GetActorTransform().InverseTransformPosition(D);
		if (L.Z < -8500. && L.Z > -12000.) { L.Z = -8500.; D = M->GetActorTransform().TransformPosition(L); }
	}
	P->SetActorLocation(D, false, nullptr, ETeleportType::TeleportPhysics);
	if (K->Zona && int32(K->Zona()) != ZonaEntrada) P->SetActorLocation(CuerpoBien, false, nullptr, ETeleportType::TeleportPhysics);
	else CuerpoBien = D;
}

void UCreativoJE::Tick(float)
{
	const float Dt = FMath::Min(float(FApp::GetDeltaTime()), .05f);
	EsperaBuscar -= Dt;
	if (bBuscar || (Diseno.Num() && EsperaBuscar <= 0.f))
	{
		EsperaBuscar = 1.f;
		bBuscar = false;
		Buscar();
	}
	EsperaVigilar -= Dt;
	if (EsperaVigilar <= 0.f && Fuentes.Num()) { EsperaVigilar = .25f; Vigilar(); }
	if (EsperaChoque > 0.f && !bAgarre && (EsperaChoque -= Dt) <= 0.f) Choques();
	if (PasoPrueba >= 0) Prueba();
	if (!bActivo) return;
	if (bPideSalir) { Salir(); return; }

	Volar(Dt);
	MoverCuerpo();
	if (!bActivo || bPideSalir) return;
	if (bClic && !bAgarre && FPlatformTime::Seconds() - HoraClic > .18)
	{
		bClic = false;
		bAgarreClic = true;
		Agarrar();
	}
	if (bAgarre) MoverAgarre();
	EsperaMira -= Dt;
	if (EsperaMira <= 0.f)
	{
		EsperaMira = .08f;
		Senalada.Reset();
		FGolpe G;
		// En vuelo rapido no hace falta señalar.
		if (!bAgarre && Velocidad.Size() < 2500. && Apuntar(G)) Senalada = Objeto(G);
		Senalada.RemoveAll([this](const FString& Id) { return Seleccion.Contains(Id); });
	}
	VerColor = FMath::Max(0.f, VerColor - (float)FApp::GetDeltaTime());
	Marcar(MarcasElegidas, VerColor > 0.f ? TArray<FString>() : Seleccion, FLinearColor(.1f, 1.f, .7f, .34f));
	Marcar(MarcasMira, Senalada, FLinearColor(1.f, .75f, .3f, .16f));
	if (bSucio && !bAgarre && (EsperaGuardar -= Dt) <= 0.f) Guardar(false);
}

#include "PruebaCreativo.inl"
