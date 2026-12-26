// Fotos desde puntos escritos en un archivo, para revisar arte sin recompilar:
//   -game -FotosNave -FotosPunto=C:/ruta/vistas.txt
// Cada línea: nombre marco ojoX ojoY ojoZ miraX miraY miraZ [campo] [segundos]
// marco: tienda, nave o veta (coordenadas locales de cada lugar). Las fotos quedan en Saved/FotosNave.
#if !UE_BUILD_SHIPPING
bool ANaveTiendaBlockout::PrepararFotosPunto(APlayerController* PC)
{
	FString Archivo;
	TArray<FString> Lineas;
	if(!PC || !FParse::Value(FCommandLine::Get(),TEXT("FotosPunto="),Archivo)) return false;
	if(!FFileHelper::LoadFileToStringArray(Lineas,*Archivo))
	{
		UE_LOG(LogTemp,Error,TEXT("FOTOS_PUNTO no se pudo leer %s"),*Archivo);
		return false;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto* Cam=GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(),FTransform::Identity,Params);
	if(!Cam) return false;
	Cam->GetCameraComponent()->bConstrainAspectRatio=false;
	TWeakObjectPtr<ACameraActor> CamW(Cam);
	TWeakObjectPtr<APlayerController> PCW(PC);
	if(FParse::Param(FCommandLine::Get(),TEXT("TiendaAbierta"))) Despues(.5f,[this](){ if(!bTiendaAbierta) AbrirCerrarTienda(); });
	// Qué piezas ajenas asoman en el paisaje de la plataforma.
	Despues(3.f,[this]()
	{
		const FBoxSphereBounds Zona(PuntoLocal(FVector(-1900,-3000,0)),FVector(12000),12000);
		for(TObjectIterator<UPrimitiveComponent> It;It;++It)
			if(It->GetWorld()==GetWorld() && It->IsRegistered() && It->IsVisible() && It->Bounds.SphereRadius>1800 && FVector::Dist(It->Bounds.Origin,Zona.Origin)<It->Bounds.SphereRadius+12000)
				UE_LOG(LogTemp,Display,TEXT("FOTO_GRANDE %s %s %s r=%.0f caja=%s"),*GetNameSafe(It->GetOwner()),*It->GetName(),*GetNameSafe(It->IsA<UStaticMeshComponent>()?Cast<UStaticMeshComponent>(*It)->GetStaticMesh():nullptr),It->Bounds.SphereRadius,*GetActorTransform().InverseTransformPosition(It->Bounds.Origin).ToString());
	});
	float Hora=4.f;
	for(const FString& Linea:Lineas)
	{
		TArray<FString> C;
		Linea.ParseIntoArrayWS(C);
		if(C.Num()<8 || C[0].StartsWith(TEXT("#"))) continue;
		auto N=[&C](int32 I){ return FCString::Atod(*C[I]); };
		AActor* Lugar=C[1]==TEXT("nave") ? static_cast<AActor*>(Base.Get()) : C[1]==TEXT("veta") ? static_cast<AActor*>(Planeta.Get()) : this;
		if(!Lugar) continue;
		const FVector Ojo(N(2),N(3),N(4)), Mira(N(5),N(6),N(7));
		const FTransform Pose=FTransform((Mira-Ojo).Rotation(),Ojo)*Lugar->GetActorTransform();
		const float Campo=C.Num()>8 ? N(8) : 75.f;
		const float Espera=C.Num()>9 ? N(9) : 1.f;
		const FString Nombre=C[0];
		Despues(Hora,[CamW,PCW,Pose,Campo]()
		{
			if(!CamW.IsValid() || !PCW.IsValid()) return;
			CamW->SetActorTransform(Pose);
			CamW->GetCameraComponent()->SetFieldOfView(Campo);
			PCW->SetViewTargetWithBlend(CamW.Get(),0.f);
		});
		Despues(Hora+Espera,[this,Nombre](){ FotoNave(Nombre); });
		Hora+=Espera+.25f;
	}
	Despues(Hora+.6f,[this](){ UE_LOG(LogTemp,Display,TEXT("FOTOS_PUNTO_FIN")); GEngine->Exec(GetWorld(),TEXT("quit")); });
	return true;
}
#endif
