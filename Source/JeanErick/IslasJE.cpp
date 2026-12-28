#include "IslasJE.h"

#include "Async/Async.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodySetup.h"
#include "RenderingThread.h"
#include "RHICommandList.h"
#include "StaticMeshResources.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	using FIslasPtr = TSharedPtr<const FIslasMalla>;
	TMap<TWeakObjectPtr<UStaticMesh>, FIslasPtr> IslasHechas;
	TMap<TWeakObjectPtr<UStaticMesh>, TFuture<FIslasPtr>> IslasHaciendo;

	const FStaticMeshLODResources* Lod0(const UStaticMesh* M)
	{
		const FStaticMeshRenderData* R = M ? M->GetRenderData() : nullptr;
		return R && R->LODResources.Num() ? &R->LODResources[0] : nullptr;
	}

	int32 Raiz(TArray<int32>& Padre, int32 I)
	{
		while (Padre[I] != I) { Padre[I] = Padre[Padre[I]]; I = Padre[I]; }
		return I;
	}

	FIslasPtr Calcular(const FStaticMeshLODResources& L)
	{
		const FPositionVertexBuffer& Pos = L.VertexBuffers.PositionVertexBuffer;
		const FIndexArrayView Ind = L.IndexBuffer.GetArrayView();
		const int32 NV = Pos.GetNumVertices(), NT = Ind.Num() / 3;
		auto R = MakeShared<FIslasMalla>();

		// Las costuras de textura repiten vertices en el mismo sitio: se juntan por posicion (0,1 mm).
		TArray<int32> Padre;
		Padre.SetNumUninitialized(NV);
		TMap<FIntVector, int32> Sitio;
		Sitio.Reserve(NV);
		for (int32 I = 0; I < NV; ++I)
		{
			const FVector3f P = Pos.VertexPosition(I) * 100.f;
			Padre[I] = Sitio.FindOrAdd(FIntVector(FMath::RoundToInt(P.X), FMath::RoundToInt(P.Y), FMath::RoundToInt(P.Z)), I);
		}
		for (int32 T = 0; T < NT; ++T)
		{
			const int32 A = Raiz(Padre, Ind[T * 3]);
			Padre[Raiz(Padre, Ind[T * 3 + 1])] = A;
			Padre[Raiz(Padre, Ind[T * 3 + 2])] = A;
		}

		R->IslaDeVertice.Init(INDEX_NONE, NV);
		TMap<int32, int32> Numero;
		TArray<int32> Cuenta, DeTri;
		DeTri.SetNumUninitialized(NT);
		for (int32 T = 0; T < NT; ++T)
		{
			const int32 G = Raiz(Padre, Ind[T * 3]);
			int32& N = Numero.FindOrAdd(G, INDEX_NONE);
			if (N == INDEX_NONE)
			{
				N = R->Cajas.Add(FBox3f(ForceInit));
				Cuenta.Add(0);
			}
			DeTri[T] = N;
			++Cuenta[N];
			for (int32 K = 0; K < 3; ++K)
			{
				const int32 V = Ind[T * 3 + K];
				R->IslaDeVertice[V] = N;
				R->Cajas[N] += Pos.VertexPosition(V);
			}
		}
		// El indice de solo profundidad puede usar un vertice gemelo que el normal no usa.
		for (int32 I = 0; I < NV; ++I)
			if (R->IslaDeVertice[I] == INDEX_NONE)
				if (const int32* N = Numero.Find(Raiz(Padre, I))) R->IslaDeVertice[I] = *N;

		R->Inicio.SetNumZeroed(Cuenta.Num() + 1);
		for (int32 I = 0; I < Cuenta.Num(); ++I) R->Inicio[I + 1] = R->Inicio[I] + Cuenta[I];
		TArray<int32> Va(R->Inicio);
		R->Triangulos.SetNumUninitialized(NT);
		for (int32 T = 0; T < NT; ++T) R->Triangulos[Va[DeTri[T]]++] = T;
		return R;
	}

	/** Copia el indice con las islas ocultas aplastadas en un punto. */
	void Subir(const FRawStaticIndexBuffer& Buffer, const FIslasMalla& Islas, const TSet<int32>& Cuales)
	{
		const FIndexArrayView Ind = Buffer.GetArrayView();
		if (!Ind.Num() || !Buffer.GetAllowCPUAccess()) return;
		const bool b32 = Buffer.Is32Bit();
		TArray<uint8> Datos;
		Datos.SetNumUninitialized(Ind.Num() * (b32 ? 4 : 2));
		for (int32 T = 0; T + 2 < Ind.Num(); T += 3)
		{
			const bool bFuera = Cuales.Num() && Cuales.Contains(Islas.IslaDeVertice[Ind[T]]);
			for (int32 K = 0; K < 3; ++K)
			{
				const uint32 V = Ind[T + (bFuera ? 0 : K)];
				if (b32) reinterpret_cast<uint32*>(Datos.GetData())[T + K] = V;
				else reinterpret_cast<uint16*>(Datos.GetData())[T + K] = uint16(V);
			}
		}
		ENQUEUE_RENDER_COMMAND(OcultarIslasJE)([B = &Buffer, Datos = MoveTemp(Datos)](FRHICommandListImmediate& RHICmdList)
		{
			if (!B->IndexBufferRHI || B->IndexBufferRHI->GetSize() < uint32(Datos.Num())) return;
			void* P = RHICmdList.LockBuffer(B->IndexBufferRHI, 0, Datos.Num(), RLM_WriteOnly);
			FMemory::Memcpy(P, Datos.GetData(), Datos.Num());
			RHICmdList.UnlockBuffer(B->IndexBufferRHI);
		});
	}
}

bool UColisionIslasJE::GetPhysicsTriMeshData(FTriMeshCollisionData* Datos, bool)
{
	Datos->Vertices = Vertices;
	Datos->Indices = Triangulos;
	Datos->MaterialIndices.SetNumZeroed(Triangulos.Num());
	Datos->bFlipNormals = true;
	Datos->bDeformableMesh = false;
	Datos->bFastCook = true;
	return true;
}

bool IslasJE::Legible(const UStaticMesh* M)
{
	const FStaticMeshLODResources* L = Lod0(M);
	if (!L || L->IndexBuffer.GetNumIndices() < 3) return false;
#if WITH_EDITOR
	if (M->IsCompiling()) return false;
#else
	if (!M->bAllowCPUAccess) return false;
#endif
	return L->IndexBuffer.GetArrayView().Num() > 0 && L->VertexBuffers.PositionVertexBuffer.GetVertexData() != nullptr;
}

void IslasJE::Preparar(UStaticMesh* M)
{
	if (!M || IslasHechas.Contains(M) || IslasHaciendo.Contains(M) || !Legible(M)) return;
	// La malla no se descarga mientras el hilo la lee.
	IslasHaciendo.Add(M, Async(EAsyncExecution::ThreadPool, [L = Lod0(M)]() { return Calcular(*L); }));
}

TSharedPtr<const FIslasMalla> IslasJE::De(UStaticMesh* M, bool bEsperar)
{
	if (!M) return nullptr;
	if (const FIslasPtr* Ya = IslasHechas.Find(M)) return *Ya;
	Preparar(M);
	TFuture<FIslasPtr>* F = IslasHaciendo.Find(M);
	if (!F || (!bEsperar && !F->IsReady())) return nullptr;
	const FIslasPtr R = F->Get();
	IslasHaciendo.Remove(M);
	IslasHechas.Add(M, R);
	return R;
}

void IslasJE::Vaciar()
{
	for (auto& Par : IslasHaciendo) Par.Value.Wait();
	IslasHaciendo.Reset();
	IslasHechas.Reset();
}

void IslasJE::Muestra(const UStaticMesh* M, const FIslasMalla& Islas, int32 Isla, int32 Maximo, TArray<FVector3f>& Fuera)
{
	Fuera.Reset();
	const FStaticMeshLODResources* L = Lod0(M);
	if (!L) return;
	const FIndexArrayView Ind = L->IndexBuffer.GetArrayView();
	const int32 N = Islas.Tris(Isla) * 3, Salto = FMath::Max(1, N / FMath::Max(1, Maximo));
	for (int32 K = 0; K < N; K += Salto)
		Fuera.Add(L->VertexBuffers.PositionVertexBuffer.VertexPosition(Ind[Islas.Triangulos[Islas.Inicio[Isla] + K / 3] * 3 + K % 3]));
}

bool IslasJE::Rayo(const UStaticMesh* M, const FIslasMalla& Islas, int32 Isla, const FVector& Desde, const FVector& Hasta, double& T, FVector& Normal)
{
	const FStaticMeshLODResources* L = Lod0(M);
	if (!L) return false;
	const FPositionVertexBuffer& Pos = L->VertexBuffers.PositionVertexBuffer;
	const FIndexArrayView Ind = L->IndexBuffer.GetArrayView();
	const FVector Dir = Hasta - Desde;
	bool bToca = false;
	for (int32 I = Islas.Inicio[Isla]; I < Islas.Inicio[Isla + 1]; ++I)
	{
		const int32 Tri = Islas.Triangulos[I] * 3;
		const FVector A(Pos.VertexPosition(Ind[Tri])), B(Pos.VertexPosition(Ind[Tri + 1])), C(Pos.VertexPosition(Ind[Tri + 2]));
		// Moller-Trumbore, por las dos caras.
		const FVector E1 = B - A, E2 = C - A, P = Dir ^ E2;
		const double Det = E1 | P;
		if (FMath::Abs(Det) < 1e-9) continue;
		const FVector S = Desde - A, Q = S ^ E1;
		const double U = (S | P) / Det, V = (Dir | Q) / Det, D = (E2 | Q) / Det;
		if (U < 0 || V < 0 || U + V > 1 || D <= 0 || D >= T) continue;
		T = D;
		Normal = E1 ^ E2;
		if ((Normal | Dir) > 0) Normal = -Normal;
		bToca = true;
	}
	return bToca;
}

UStaticMesh* IslasJE::Extraer(UObject* Dueno, UStaticMesh* M, const FIslasMalla& Islas, const TArray<int32>& Cuales)
{
	const FStaticMeshLODResources* L = Lod0(M);
	if (!L || !Cuales.Num()) return nullptr;
	const FStaticMeshVertexBuffers& VB = L->VertexBuffers;
	const FIndexArrayView Ind = L->IndexBuffer.GetArrayView();
	const int32 NumUV = FMath::Max(1, int32(VB.StaticMeshVertexBuffer.GetNumTexCoords()));
	const bool bColores = VB.ColorVertexBuffer.GetNumVertices() == VB.PositionVertexBuffer.GetNumVertices() && VB.ColorVertexBuffer.GetVertexData();

	TArray<int32> PorSeccion;
	TArray<TArray<int32>> Tris;
	Tris.SetNum(L->Sections.Num());
	for (int32 Isla : Cuales)
		for (int32 I = Islas.Inicio[Isla]; I < Islas.Inicio[Isla + 1]; ++I)
		{
			const uint32 T = Islas.Triangulos[I];
			const int32 S = L->Sections.IndexOfByPredicate([T](const FStaticMeshSection& X) { return T * 3 >= X.FirstIndex && T * 3 < X.FirstIndex + X.NumTriangles * 3; });
			if (S != INDEX_NONE) Tris[S].Add(T);
		}

	TArray<FStaticMeshBuildVertex> Verts;
	TArray<uint32> Indices;
	TMap<uint32, uint32> Nuevo;
	auto Render = MakeUnique<FStaticMeshRenderData>();
	Render->AllocateLODResources(1);
	FStaticMeshLODResources& Sale = Render->LODResources[0];
	FBox3f Caja(ForceInit);
	for (int32 S = 0; S < Tris.Num(); ++S)
	{
		if (!Tris[S].Num()) continue;
		FStaticMeshSection& Sec = Sale.Sections.AddDefaulted_GetRef();
		Sec.MaterialIndex = L->Sections[S].MaterialIndex;
		Sec.FirstIndex = Indices.Num();
		Sec.NumTriangles = Tris[S].Num();
		Sec.MinVertexIndex = MAX_uint32;
		Sec.MaxVertexIndex = 0;
		Sec.bEnableCollision = true;
		Sec.bCastShadow = L->Sections[S].bCastShadow;
		for (int32 T : Tris[S]) for (int32 K = 0; K < 3; ++K)
		{
			const uint32 V = Ind[T * 3 + K];
			uint32& N = Nuevo.FindOrAdd(V, MAX_uint32);
			if (N == MAX_uint32)
			{
				N = Verts.Num();
				FStaticMeshBuildVertex& X = Verts.AddZeroed_GetRef();
				X.Position = VB.PositionVertexBuffer.VertexPosition(V);
				X.TangentX = FVector3f(VB.StaticMeshVertexBuffer.VertexTangentX(V));
				X.TangentY = VB.StaticMeshVertexBuffer.VertexTangentY(V);
				X.TangentZ = FVector3f(VB.StaticMeshVertexBuffer.VertexTangentZ(V));
				for (int32 U = 0; U < FMath::Min<int32>(NumUV, MAX_STATIC_TEXCOORDS); ++U) X.UVs[U] = VB.StaticMeshVertexBuffer.GetVertexUV(V, U);
				X.Color = bColores ? VB.ColorVertexBuffer.VertexColor(V) : FColor::White;
				Caja += X.Position;
			}
			Indices.Add(N);
			Sec.MinVertexIndex = FMath::Min(Sec.MinVertexIndex, N);
			Sec.MaxVertexIndex = FMath::Max(Sec.MaxVertexIndex, N);
		}
	}
	if (!Indices.Num()) return nullptr;

	Sale.VertexBuffers.PositionVertexBuffer.Init(Verts);
	FStaticMeshVertexBufferFlags Banderas;
	Banderas.bNeedsCPUAccess = true;
	Banderas.bUseBackwardsCompatibleF16TruncUVs = false;
	Sale.VertexBuffers.StaticMeshVertexBuffer.SetUseFullPrecisionUVs(VB.StaticMeshVertexBuffer.GetUseFullPrecisionUVs());
	Sale.VertexBuffers.StaticMeshVertexBuffer.SetUseHighPrecisionTangentBasis(VB.StaticMeshVertexBuffer.GetUseHighPrecisionTangentBasis());
	Sale.VertexBuffers.StaticMeshVertexBuffer.Init(Verts, NumUV, Banderas);
	Sale.VertexBuffers.ColorVertexBuffer.Init(Verts);
	Sale.bHasColorVertexData = true;
	Sale.IndexBuffer.TrySetAllowCPUAccess(true);
	Sale.IndexBuffer.SetIndices(Indices, EIndexBufferStride::AutoDetect);
	Sale.bBuffersInlined = true;
	Render->ScreenSize[0].Default = 1.f;
	Render->Bounds = FBoxSphereBounds(FBox(Caja));

	auto* R = NewObject<UStaticMesh>(Dueno, NAME_None, RF_Transient);
	R->bAllowCPUAccess = true;
	R->NeverStream = true;
	R->SetStaticMaterials(M->GetStaticMaterials());
	R->SetRenderData(MoveTemp(Render));
	R->InitResources();
	R->CalculateExtendedBounds();
	R->CreateBodySetup();
	return R;
}

void IslasJE::Cuerpo(UStaticMesh* M, const FIslasMalla& Islas, const TSet<int32>& Cuales, bool bQuitar, TFunction<void(UBodySetup*)> Listo)
{
	const FStaticMeshLODResources* L = Lod0(M);
	if (!L) return;
	const FIndexArrayView Ind = L->IndexBuffer.GetArrayView();
	auto* Datos = NewObject<UColisionIslasJE>(GetTransientPackage());
	TMap<uint32, int32> Nuevo;
	auto Meter = [&](int32 Isla)
	{
		for (int32 I = Islas.Inicio[Isla]; I < Islas.Inicio[Isla + 1]; ++I)
		{
			int32 V[3];
			for (int32 K = 0; K < 3; ++K)
			{
				const uint32 De = Ind[Islas.Triangulos[I] * 3 + K];
				int32& N = Nuevo.FindOrAdd(De, INDEX_NONE);
				if (N == INDEX_NONE) N = Datos->Vertices.Add(L->VertexBuffers.PositionVertexBuffer.VertexPosition(De));
				V[K] = N;
			}
			FTriIndices& T = Datos->Triangulos.AddDefaulted_GetRef();
			T.v0 = V[0]; T.v1 = V[1]; T.v2 = V[2];
		}
	};
	if (bQuitar) { for (int32 I = 0; I < Islas.Num(); ++I) if (!Cuales.Contains(I)) Meter(I); }
	else for (int32 I : Cuales) Meter(I);

	auto* B = NewObject<UBodySetup>(Datos);
	B->BodySetupGuid = FGuid::NewGuid();
	B->bGenerateMirroredCollision = false;
	B->bDoubleSidedGeometry = true;
	B->CollisionTraceFlag = CTF_UseComplexAsSimple;
	if (!Datos->Triangulos.Num()) { Listo(B); return; }
	if (Datos->Triangulos.Num() < 3000)
	{
		B->bHasCookedCollisionData = true;
		B->InvalidatePhysicsData();
		B->CreatePhysicsMeshes();
		Listo(B);
		return;
	}
	B->CreatePhysicsMeshesAsync(FOnAsyncPhysicsCookFinished::CreateLambda([Vive = TStrongObjectPtr<UBodySetup>(B), Listo](bool bBien)
	{
		if (bBien) Listo(Vive.Get());
		else UE_LOG(LogTemp, Warning, TEXT("CREATIVO no se pudo preparar un choque"));
	}));
}

void IslasJE::Ocultar(UStaticMesh* M, const FIslasMalla& Islas, const TSet<int32>& Cuales)
{
	const FStaticMeshLODResources* L = Lod0(M);
	if (!L) return;
	Subir(L->IndexBuffer, Islas, Cuales);
	Subir(L->DepthOnlyIndexBuffer, Islas, Cuales);
	if (L->AdditionalIndexBuffers)
	{
		Subir(L->AdditionalIndexBuffers->ReversedIndexBuffer, Islas, Cuales);
		Subir(L->AdditionalIndexBuffers->ReversedDepthOnlyIndexBuffer, Islas, Cuales);
	}
}
