// -SinMenu -PruebaCreativo -UserDir=<perfil>: entra al modo, elige, mueve, gira, pinta, copia, quita, deshace y guarda.
//   -CreativoMallas=SM_M_Frentes,SM_M_V9Motor   mallas donde probar
//   -CreativoVerifica                           segunda vuelta con el mismo perfil: lo guardado aparece solo
// Registro CREATIVO_*, fotos en Saved/Creativo.
void UCreativoJE::Prueba()
{
	RelojPrueba += FApp::GetDeltaTime();
	static int32 Fallos, Cual;
	static TArray<FString> Mallas;
	static FCambioJE Pieza;
	static FVector Antiguo;
	static double Suma; static int32 Cuadros, Previos;
	Suma += FApp::GetDeltaTime(); ++Cuadros;
	auto Foto = [](const FString& N) { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Creativo") / N + TEXT(".png"), true, false); };
	auto Ver_ = [&](const TCHAR* Que, bool Bien) { Fallos += !Bien; UE_LOG(LogTemp, Display, TEXT("CREATIVO_PRUEBA %s %s ok=%d"), Mallas.IsValidIndex(Cual) ? *Mallas[Cual] : TEXT("-"), Que, Bien); };
	auto Pasa = [&](float Espera) { if (RelojPrueba < Espera) return false; RelojPrueba = 0.f; ++PasoPrueba; return true; };
	auto Choca = [&](const FVector& P, double R)
	{
		FHitResult H;
		FCollisionQueryParams Q;
		if (const auto* PC = GetWorld()->GetFirstPlayerController()) Q.AddIgnoredActor(PC->GetPawn());
		return GetWorld()->SweepSingleByChannel(H, P + FVector(0, 0, 1), P, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(R), Q);
	};
	const bool bVerifica = FParse::Param(FCommandLine::Get(), TEXT("CreativoVerifica"));
	auto Fin = [&]()
	{
		UE_LOG(LogTemp, Display, TEXT("CREATIVO_FIN ok=%d fallos=%d"), Fallos == 0, Fallos);
		PasoPrueba = -1;
		FPlatformMisc::RequestExit(false);
	};
	switch (PasoPrueba)
	{
	case 0:
		if (!Pasa(8.f)) return;
		Fallos = Cual = 0;
		{
			FString L = TEXT("SM_M_Frentes,SM_M_V9Motor");
			FParse::Value(FCommandLine::Get(), TEXT("CreativoMallas="), L, false);
			L.ParseIntoArray(Mallas, TEXT(","));
		}
		UE_LOG(LogTemp, Display, TEXT("CREATIVO_RITMO antes ms=%.2f mem=%lluMB"), 1000. * Suma / Cuadros, FPlatformMemory::GetStats().UsedPhysical / 1048576ull);
		Ver_(TEXT("entrar"), Entrar());
		if (bVerifica)
		{
			Ver_(TEXT("cargado"), Diseno.Num() > 0 && SinSitio() == 0);
			UE_LOG(LogTemp, Display, TEXT("CREATIVO_CARGADO cambios=%d perdidos=%d"), Diseno.Num(), SinSitio());
			PasoPrueba = 20;
		}
		break;
	case 1: // Colocar la camara frente a una pieza mediana que se vea.
	{
		if (!Pasa(.5f)) return;
		if (!Mallas.IsValidIndex(Cual)) { PasoPrueba = 10; return; }
		static int32 Cerca = INDEX_NONE;
		UStaticMeshComponent* C = nullptr;
		for (TActorIterator<AActor> A(GetWorld()); A && !C; ++A)
			A->ForEachComponent<UStaticMeshComponent>(false, [&](UStaticMeshComponent* X) { if (X->GetStaticMesh() && X->GetStaticMesh()->GetName() == Mallas[Cual] && !X->ComponentHasTag(MarcaCreativo)) C = X; });
		// Desde la tienda el juego esconde las mallas grandes de la mina: primero la camara va alla.
		if (C && Cerca != Cual)
		{
			Cerca = Cual;
			Lugar = C->Bounds.Origin;
			PasoPrueba = 1;
			RelojPrueba = -1.5f;
			return;
		}
		const double T0 = FPlatformTime::Seconds();
		const auto I = C ? IslasJE::De(C->GetStaticMesh()) : nullptr;
		Ver_(TEXT("separar"), I.IsValid());
		if (!I) { ++Cual; PasoPrueba = 1; return; }
		UE_LOG(LogTemp, Display, TEXT("CREATIVO_ISLAS %s islas=%d tris=%d ms=%.0f usos=%d visible=%d nanite=%d"), *Mallas[Cual], I->Num(), I->Triangulos.Num(), (FPlatformTime::Seconds() - T0) * 1000., Usos.FindRef(C->GetStaticMesh()), C->IsVisible(), C->GetStaticMesh()->HasValidNaniteData());
		UE_LOG(LogTemp, Display, TEXT("CREATIVO_DONDE %s de %s visible=%d oculto=%d padre=%s duenoOculto=%d lugar=%s"), *C->GetName(), *C->GetOwner()->GetName(), C->GetVisibleFlag(), C->bHiddenInGame, *GetNameSafe(C->GetAttachParent()), C->GetOwner()->IsHidden(), *C->Bounds.Origin.ToCompactString());
		bool bHay = false;
		bPieza = true;
		for (int32 K = 0; K < I->Num() && !bHay; ++K)
		{
			const FBox B = FBox(I->Cajas[K]).TransformBy(C->GetComponentTransform());
			const double Lado = B.GetSize().GetMax();
			if (Lado < 180. || Lado > 520. || B.GetSize().GetMin() < 25.) continue;
			for (int32 V = 0; V < 8 && !bHay; ++V)
			{
				const FVector D = FRotator(-18, V * 45, 0).Vector();
				Lugar = B.GetCenter() - D * 750.;
				Giro = GiroVisto = D.Rotation();
				FGolpe G;
				bHay = Apuntar(G) && G.Comp == C && G.Isla == K;
			}
		}
		Ver_(TEXT("a_la_vista"), bHay);
		if (!bHay) { ++Cual; PasoPrueba = 1; }
		break;
	}
	case 2: if (Pasa(1.5f)) Foto(FString::Printf(TEXT("%d_a_antes"), Cual)); break;
	case 3:
	{
		if (!Pasa(.6f)) return;
		Previos = Diseno.Num();
		Elegir(false);
		Ver_(TEXT("una_pieza"), Seleccion.Num() == 1);
		if (const auto* E = Elegida()) Pieza = *E;
		bPieza = false;
		const double T0 = FPlatformTime::Seconds();
		Elegir(false);
		UE_LOG(LogTemp, Display, TEXT("CREATIVO_OBJETO piezas=%d ms=%.1f"), Seleccion.Num(), (FPlatformTime::Seconds() - T0) * 1000.);
		Ver_(TEXT("objeto"), Seleccion.Contains(Pieza.Id));
		break;
	}
	case 4:
		if (!Pasa(.8f)) return;
		Foto(FString::Printf(TEXT("%d_b_elegido"), Cual));
		Antiguo = CajaElegida().GetCenter();
		UE_LOG(LogTemp, Display, TEXT("CREATIVO_CHOQUE antes=%d"), Choca(Caja(Pieza).GetCenter(), Caja(Pieza).GetSize().GetMax() * .5));
		break;
	case 5:
	{
		if (!Pasa(.6f)) return;
		Empujar(FVector(0, 0, 260));
		Girar(2, 45);
		const FLinearColor Rojo(.8f, .05f, .03f);
		Pintar(&Rojo);
		Ver_(TEXT("mover"), FMath::IsNearlyEqual(CajaElegida().GetCenter().Z, Antiguo.Z + 260., 3.));
		break;
	}
	case 6:
	{
		if (!Pasa(1.6f)) return; // aun sin marca: se ve el color
		Foto(FString::Printf(TEXT("%d_c_movido"), Cual));
		const FCambioJE* N = Ver(Pieza.Id);
		const bool bNuevo = N && Choca(Caja(*N).GetCenter(), Caja(*N).GetSize().GetMax() * .5);
		UE_LOG(LogTemp, Display, TEXT("CREATIVO_CHOQUE viejo=%d nuevo=%d gemelas=%d"), Choca(Caja(Pieza).GetCenter(), Caja(Pieza).GetSize().GetMin() * .5), bNuevo, ConGemela.Num());
		if (Mallas[Cual] == TEXT("SM_M_Frentes")) Ver_(TEXT("choca_en_su_sitio_nuevo"), bNuevo);
		break;
	}
	case 7:
	{
		if (!Pasa(.6f)) return;
		const int32 Antes = Diseno.Num(), Elegidas = Seleccion.Num();
		Duplicar();
		FinAgarre(true);
		Ver_(TEXT("copiar"), Diseno.Num() == Antes + Elegidas);
		Empujar(FVector(0, 0, 200));
		Borrar();
		while (Pasos.Num()) Deshacer();
		Ver_(TEXT("deshacer_todo"), Diseno.Num() == Previos);
		break;
	}
	case 8: if (Pasa(1.2f)) Foto(FString::Printf(TEXT("%d_d_deshecho"), Cual)); break;
	case 9:
		if (!Pasa(.6f)) return;
		while (Rehechos.Num()) Rehacer();
		// La ultima accion fue borrar la copia: queda el original movido y pintado.
		Ver_(TEXT("rehacer"), Diseno.Num() > 0);
		Pasos.Reset();
		Seleccion.Reset();
		++Cual;
		PasoPrueba = Mallas.IsValidIndex(Cual) ? 1 : 10;
		break;
	case 10:
	{
		if (!Pasa(1.f)) return;
		{
			const int32 N = Diseno.Num();
			const bool bPuesto = Colocar(TEXT("Distrito/Forja/SM_D_F9Caja"));
			FinAgarre(true);
			Ver_(TEXT("colocar"), bPuesto && Diseno.Num() == N + 1 && Elegida() && !CajaElegida().GetSize().IsNearlyZero());
			Seleccion.Reset();
			{
				// Cambios cuya pieza ya no esta: se saltan, se cuentan y no tocan otra.
				auto Huella = [&]() { FString H; for (const auto& P : Fuentes) if (!P.Value.Ocultas.IsEmpty() || P.Value.Trozos.Num() || P.Value.bEntera) { TArray<int32> O = P.Value.Ocultas.Array(); O.Sort(); H += FString::Printf(TEXT("%s %d %d;"), *P.Key, P.Value.Trozos.Num(), P.Value.bEntera) + FString::JoinBy(O, TEXT(","), [](int32 X) { return FString::FromInt(X); }); } return H; };
				const FString Antes = Huella();
				const int32 Saltados = SinSitio();
				TArray<FCambioJE> L;
				for (int32 K = 0; K < 5; ++K)
				{
					FCambioJE X = Pieza;
					X.Id = FString::Printf(TEXT("falsa%d"), K);
					X.bBorrado = true;
					if (K == 0) X.IslaCentro.X += 8.;
					if (K == 1) X.IslaTamano.Z += 20.;
					if (K == 2) { X.Tris = 0; X.IslaTamano = FVector(123.); }
					if (K == 3) X.Malla = TEXT("/Game/Restaurante/Mallas/SM_NoExiste.SM_NoExiste");
					if (K == 4) X.Base.AddToTranslation(FVector(0, 0, 700));
					L.Add(X);
				}
				Cambiar(L);
				Ver_(TEXT("pieza_que_ya_no_esta"), SinSitio() == Saltados + 5 && Huella() == Antes);
				UE_LOG(LogTemp, Display, TEXT("CREATIVO_SALTADOS %d de 5, otras_intactas=%d"), SinSitio() - Saltados, Huella() == Antes);
				Deshacer();
				Ver_(TEXT("pieza_que_ya_no_esta_limpia"), SinSitio() == Saltados);
			}
		}
		Ver_(TEXT("guardar"), Guardar(true));
		DisenoJE::FMapa Leido;
		DisenoJE::Cargar(DisenoJE::RutaLocal(), Leido);
		bool bIgual = Leido.Num() == Diseno.Num();
		for (const auto& P : Diseno) bIgual &= Leido.Contains(P.Key) && Leido[P.Key] == P.Value;
		Ver_(TEXT("leer_lo_guardado"), bIgual);
		// Juntar: lo de aqui gana, lo que llega del juego entra y lo no tocado sigue al juego.
		FCambioJE A = Pieza, B = Pieza, D = Pieza;
		A.Id = TEXT("a"); B.Id = TEXT("b"); D.Id = TEXT("d");
		A.bBorrado = B.bBorrado = D.bBorrado = true;
		FCambioJE A2 = A; A2.bBorrado = false; A2.Solido = 1;
		const auto R = DisenoJE::Juntar({ { A.Id, A }, { B.Id, B } }, { { A.Id, A }, { D.Id, D } }, { { A.Id, A2 }, { B.Id, B } });
		Ver_(TEXT("juntar"), R.Num() == 2 && R.Contains(TEXT("a")) && R[TEXT("a")] == A2 && R.Contains(TEXT("d")));
		{
			const auto V = Versiones();
			Ver_(TEXT("historia"), V.Num() > 0 && V[0].Cambios == Diseno.Num());
			const auto Era = Diseno;
			Seleccion.Reset();
			for (const auto& P : Era) Seleccion.Add(P.Key);
			Original();
			if (V.Num()) Restaurar(V[0].Archivo);
			bool bVuelve = Diseno.Num() == Era.Num();
			for (const auto& P : Era) bVuelve &= Diseno.Contains(P.Key) && Diseno[P.Key] == P.Value;
			Ver_(TEXT("restaurar"), bVuelve);
		}
		Publicar(); // solo con -RepoDiseno=<repositorio de practica>
		Suma = 0; Cuadros = 0;
		break;
	}
	case 11:
		if (Enviando() || !Pasa(3.f)) return;
		if (FString R; FParse::Value(FCommandLine::Get(), TEXT("RepoDiseno="), R)) Ver_(TEXT("publicar"), Envio == EEnvio::Llego && SinPublicar() == 0);
		UE_LOG(LogTemp, Display, TEXT("CREATIVO_RITMO modo ms=%.2f mem=%lluMB"), 1000. * Suma / Cuadros, FPlatformMemory::GetStats().UsedPhysical / 1048576ull);
		Teclas.Add(EKeys::W);
		Antiguo = Lugar;
		break;
	case 12:
		if (!Pasa(1.f)) return;
		Teclas.Reset();
		Ver_(TEXT("volar"), FVector::Dist(Lugar, Antiguo) > 400.);
		Cursor(true);
		break;
	case 13: if (Pasa(.8f)) Foto(TEXT("panel")); break;
	case 14:
		if (!Pasa(.8f)) return;
		Salir();
		{
			const APawn* P = GetWorld()->GetFirstPlayerController()->GetPawn();
			Ver_(TEXT("salir"), !bActivo && P && !P->IsHidden() && !UInterfazJE::HayMenu(this));
		}
		break;
	case 15: if (Pasa(1.5f)) { Foto(TEXT("fuera")); } break;
	case 16: if (Pasa(1.f)) Fin(); break;
	case 20: // Mirar lo guardado en la vuelta anterior.
	{
		if (RelojPrueba < 1.f) return;
		RelojPrueba = 0.f; ++PasoPrueba;
		for (const auto& P : Diseno)
			if (!P.Value.bBorrado)
			{
				const FBox B = Caja(P.Value);
				Giro = GiroVisto = FRotator(-18, 45, 0);
				Lugar = B.GetCenter() - Giro.Vector() * 900.;
				break;
			}
		break;
	}
	case 21: if (Pasa(2.f)) Foto(TEXT("cargado")); break;
	case 22: if (Pasa(1.f)) Fin(); break;
	}
}
