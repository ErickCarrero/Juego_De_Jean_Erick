// -SinMenu -ValidarVeta -PruebaTension -UserDir=<perfil>: cerca de un enemigo que no lo ve, luego lejos y por fin a la vista.
// Mirar TENSION_JE y TENSION_QA en el log: llamada lejana, aire que baja y silencio antes de la música de combate.
#if !UE_BUILD_SHIPPING
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaTension")))
		{
			auto Quien=MakeShared<TWeakObjectPtr<AEnemigoJE>>();
			// Busca suelo a esa distancia de la criatura y deja ahí al jugador, mirando hacia ella.
			auto Poner=[this,Quien](float Lejos,bool Vista)
			{
				APawn* P=UGameplayStatics::GetPlayerPawn(this,0);
				auto* PC=P ? Cast<APlayerController>(P->GetController()) : nullptr;
				if(!PC) return;
				const AActor* Mina=UGameplayStatics::GetActorOfClass(this,APlanetaMinas::StaticClass());
				FCollisionQueryParams Q(NAME_None,false,P);
				for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
				{
					if(Quien->IsValid() ? *It!=Quien->Get() : !It->EstaVivo() || It->IsHidden() || It->Tipo()!=ETipoEnemigoJE::Normal
						|| (Mina && It->GetDistanceTo(Mina)>15000)) continue; // Los de la sala de entrenamiento no.
					Q.AddIgnoredActor(*It);
					const FVector E=It->GetActorLocation();
					for(int32 I=0;I<48;++I)
					{
						const FVector Lado=FRotator(0,I*7.5f,0).Vector()*Lejos;
						FHitResult H;
						if(!GetWorld()->LineTraceSingleByChannel(H,E+Lado+FVector(0,0,220),E+Lado-FVector(0,0,420),ECC_Visibility,Q) || H.ImpactNormal.Z<.8f) continue;
						const FVector Pie=H.ImpactPoint+FVector(0,0,100);
						FHitResult Muro;
						const bool Tapa=GetWorld()->LineTraceSingleByChannel(Muro,Pie+FVector(0,0,50),E+FVector(0,0,50),ECC_Visibility,Q);
						if(Vista==Tapa) continue;
						const FRotator Hacia(0,(E-Pie).Rotation().Yaw,0);
						if(!P->TeleportTo(Pie,Hacia)) continue;
						PC->SetControlRotation(Hacia);
						*Quien=*It;
						UE_LOG(LogTemp,Display,TEXT("TENSION_QA lugar=%.0f quien=%s tapado=%d"),FVector::Dist(Pie,E),*It->GetName(),Tapa);
						return;
					}
				}
				UE_LOG(LogTemp,Warning,TEXT("TENSION_QA sin lugar a %.0f"),Lejos);
			};
			// Primero cerca y sin que lo vea: después de un combate los demás ya van por el jugador y el aire no baja.
			Despues(3.f,[Poner](){ Poner(1000.f,false); });
			Despues(5.f,[this](){ FotoViaje(TEXT("Tension_cerca")); });
			Despues(7.f,[Poner](){ Poner(3000.f,false); });
			Despues(27.f,[Poner](){ Poner(650.f,true); });
			Despues(33.f,[this](){ FotoViaje(TEXT("Tension_visto")); });
			Despues(35.f,[this](){ UE_LOG(LogTemp,Display,TEXT("TENSION_QA_FIN")); GEngine->Exec(GetWorld(),TEXT("quit")); });
			return;
		}
#endif
