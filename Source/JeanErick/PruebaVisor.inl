// -SinMenu -ValidarVeta -PruebaVisor -UserDir=<perfil>: pone criaturas quietas entre la cámara y el jugador y las retira.
// Mirar VISOR_QA y VISOR_QA_FIN ok=1. Fotos Visor_* en Saved/FotosViaje. Comparar con -CriaturasOpacas.
#if !UE_BUILD_SHIPPING
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaVisor")))
		{
			auto Bien=MakeShared<int32>(0);
			auto Rival=MakeShared<TWeakObjectPtr<AEnemigoJE>>();
			auto Visible=[this,Rival]()
			{
				auto* PC=GetWorld()->GetFirstPlayerController();
				const auto* V=PC && PC->PlayerCameraManager ? Cast<UCamaraVeta>(PC->PlayerCameraManager->FindCameraModifierByClass(UCamaraVeta::StaticClass())) : nullptr;
				return V && Rival->IsValid() ? V->VisibleQA(Rival->Get()) : -1.f;
			};
			for(int32 I=0;I<4;++I)
			{
				static const TCHAR* const Nombres[]={TEXT("Acechador"),TEXT("Centinela"),TEXT("Huso"),TEXT("Polilla")};
				const float T=5.f+I*5.f;
				Despues(T,[this,I,Rival]()
				{
					auto* P=UGameplayStatics::GetPlayerPawn(this,0);
					auto* PC=GetWorld()->GetFirstPlayerController();
					if(!P || !PC) return;
					if(Planeta.IsValid()) Planeta->bSinNuevos=true;
					for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It) It->Destroy();
					const FVector Ojo=PC->PlayerCameraManager->GetCameraLocation(), Atras=(Ojo-P->GetActorLocation()).GetSafeNormal2D();
					const FTransform Sitio((-Atras).Rotation(),P->GetActorLocation()+Atras*190.f-FVector(0,0,I==3 ? 40.f : 95.f),FVector(I==1 ? 1.45f : 1.f));
					UClass* Clase=I==2 ? AAracnidoVeta::StaticClass() : I==3 ? APolillaVeta::StaticClass() : AMonstruoPrueba::StaticClass();
					auto* E=GetWorld()->SpawnActorDeferred<AEnemigoJE>(Clase,Sitio,Planeta.Get(),nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
					if(I==1) CastChecked<AMonstruoPrueba>(E)->RangoVeta=ETipoEnemigoJE::MiniJefe;
					if(I==2) CastChecked<AAracnidoVeta>(E)->Casta=AAracnidoVeta::ECasta::Huso;
					E->FinishSpawning(Sitio);
					// Quieta: aquí solo importa lo que se ve.
					E->SetActorTickEnabled(false);
					*Rival=E;
				});
				Despues(T+2.f,[this,I,Bien,Visible]()
				{
					const float V=Visible();
					*Bien+=V>.3f && V<.4f;
					UE_LOG(LogTemp,Display,TEXT("VISOR_QA %s tapando visible=%.2f"),Nombres[I],V);
					FotoViaje(FString::Printf(TEXT("Visor_%s"),Nombres[I]));
				});
				Despues(T+3.f,[this,Rival]()
				{
					auto* P=UGameplayStatics::GetPlayerPawn(this,0);
					if(P && Rival->IsValid()) (*Rival)->SetActorLocation(P->GetActorLocation()+P->GetActorForwardVector()*420.f-FVector(0,0,95));
				});
				Despues(T+4.f,[I,Bien,Visible]()
				{
					const float V=Visible();
					*Bien+=V==1.f;
					UE_LOG(LogTemp,Display,TEXT("VISOR_QA %s delante visible=%.2f"),Nombres[I],V);
				});
			}
			Despues(26.f,[this,Bien](){ UE_LOG(LogTemp,Display,TEXT("VISOR_QA_FIN ok=%d de=%d"),*Bien==8,*Bien); GEngine->Exec(GetWorld(),TEXT("quit")); });
			return;
		}
#endif
