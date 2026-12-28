	// Pasiva de Vado (PROVISIONAL): companeros, carga y salida, siempre visibles a traves de las paredes. Lo incluye HudFilo.cpp.
	class SRumboVado : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SRumboVado) {}
			SLATE_ARGUMENT(TWeakObjectPtr<UKitFilo>, Fuente)
		SLATE_END_ARGS()
		void Construct(const FArguments& Args) { Fuente=Args._Fuente; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
		virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& E,
			int32 Capa,const FWidgetStyle&,bool) const override
		{
			TArray<UKitFilo::FMarcaRumbo> Marcas;
			if(!Fuente.IsValid() || !Fuente->EsVado() || Fuente->EstaMuerto()) return Capa;
			auto* Peon=Cast<APawn>(Fuente->GetOwner());
			auto* PC=Peon ? Cast<APlayerController>(Peon->GetController()) : nullptr;
			if(!PC || PC->GetViewTarget()!=Peon) return Capa;
			Fuente->RumboVado(Marcas);
			int32 X=0,Y=0;
			PC->GetViewportSize(X,Y);
			if(auto* LP=PC->GetLocalPlayer()){ X=FMath::RoundToInt(X*LP->Size.X); Y=FMath::RoundToInt(Y*LP->Size.Y); }
			if(X<=0 || Y<=0) return Capa;
			const FVector2f Tam(G.GetLocalSize());
			auto Letra=EstiloUI::Titular(13,0);
			Letra.OutlineSettings.OutlineSize=2;
			Letra.OutlineSettings.OutlineColor=FLinearColor(.006f,.009f,.023f,1);
			TArray<FBox2f> Puestos;
			for(const auto& M:Marcas)
			{
				FVector2D Pixel;
				if(!PC->ProjectWorldLocationToScreen(M.Sitio,Pixel,true)) continue;
				const FVector2f C(Pixel.X*Tam.X/X,Pixel.Y*Tam.Y/Y);
				if(C.X<0 || C.Y<0 || C.X>Tam.X || C.Y>Tam.Y) continue;
				const FLinearColor Color=M.Clase==0 ? FLinearColor(.95f,.42f,.13f) : M.Clase==1 ? EstiloUI::Ambar : FLinearColor(.10f,.90f,.78f);
				auto Linea=[&](TArray<FVector2f> Puntos,float Grosor,FLinearColor Tinta,int32 N){
					for(auto& P:Puntos) P+=C;
					FSlateDrawElement::MakeLines(E,Capa+N,G.ToPaintGeometry(),MoveTemp(Puntos),ESlateDrawEffect::None,Tinta,true,Grosor);
				};
				// Un aro pequeno, y dentro lo que marca: aguja, caja o puerta.
				TArray<FVector2f> Aro, Dentro;
				for(int32 I=0;I<=20;++I) Aro.Add(FVector2f(FMath::Cos(I*PI/10),FMath::Sin(I*PI/10))*13.f);
				if(M.Clase==0) Dentro={{0,-8},{4,0},{0,8},{-4,0},{0,-8}};
				else if(M.Clase==1) Dentro={{-6,-5},{6,-5},{6,6},{-6,6},{-6,-5}};
				else Dentro={{-5,7},{-5,-6},{5,-6},{5,7}};
				Linea(Aro,7.f,EstiloUI::Oscuro,0);
				Linea(Aro,2.6f,Color,1);
				Linea(Dentro,2.2f,Color,1);
				const FString Texto=JE_FORMATO("%s · %d m","%s · %d m",*IdiomaJE::Tr(M.Nombre),int32(FMath::RoundToInt(FVector::Dist(M.Sitio,Peon->GetActorLocation())/100.f)));
				const FVector2f Medida(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Texto,Letra));
				// Dos letreros no se pisan: el segundo baja un renglon.
				FVector2f Donde=C+FVector2f(-Medida.X*.5f,16);
				for(int32 I=0;I<Puestos.Num();++I)
					if(Puestos[I].Intersect(FBox2f(Donde,Donde+Medida))) { Donde.Y=Puestos[I].Max.Y+1; I=-1; }
				Puestos.Add(FBox2f(Donde,Donde+Medida));
				FSlateDrawElement::MakeText(E,Capa+2,G.ToPaintGeometry(Medida,FSlateLayoutTransform(Donde)),Texto,Letra,ESlateDrawEffect::None,Color);
			}
			return Capa+2;
		}
	private:
		TWeakObjectPtr<UKitFilo> Fuente;
	};
