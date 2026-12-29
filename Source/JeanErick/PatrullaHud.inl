// Las dos fichas comparten texturas. La ficha pequeña solo muestra retrato,
// nombre de juego y salud. El resto de los datos pertenece al jugador local.
class SFichaPilotoJE final : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SFichaPilotoJE) {}
		SLATE_ARGUMENT(bool, Secundaria)
		SLATE_ARGUMENT(const FSlateBrush*, Caras)
		SLATE_ATTRIBUTE(UKitFilo*, Fuente)
		SLATE_ATTRIBUTE(AExploradorVeta*, EnRed)
		SLATE_ATTRIBUTE(float, Rastro)
	SLATE_END_ARGS()
	void Construct(const FArguments& A)
	{
		Secundaria=A._Secundaria;
		Caras=A._Caras;
		Fuente=A._Fuente;
		EnRed=A._EnRed;
		Rastro=A._Rastro;
	}
	virtual FVector2D ComputeDesiredSize(float) const override
	{
		return Secundaria?FVector2D(292,62):FVector2D(398,100);
	}
	virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& E,
		int32 Capa,const FWidgetStyle&,bool) const override
	{
		const auto* K=Fuente.Get(nullptr);
		const auto* R=EnRed.Get(nullptr);
		if(!K && (!Secundaria || !R)) return Capa;
		const bool Archer=R?R->Arquero:K->EsArcher();
		const bool Niebla=R?R->Papel==2:K->EsVado();
		const bool Horno=R?R->Papel==3:K->EsBrasa();
		const bool Rayo=R?R->Papel==4:K->EsGiro();
		const float Actual=Secundaria && R?R->Salud:K->VidaActual();
		const float Max=FMath::Max(1.f,Secundaria && R?R->SaludMaxima:K->VidaMaxima());
		const float V=FMath::Clamp(Actual/Max,0.f,1.f);
		const FLinearColor Acento=Horno?FLinearColor(1.f,.36f,.09f):Rayo?FLinearColor(.36f,.70f,1.f):Niebla?FLinearColor(.18f,.88f,.78f):Archer?FLinearColor(.70f,.43f,1.f):EstiloUI::Ambar;
		const FLinearColor Tinta=V<=.3f ? FLinearColor(.76f,.041f,.022f) :
			V<=.6f ? FLinearColor(.78f,.29f,.016f) : FLinearColor(.015f,.44f,.33f);
		const FVector2f T(ComputeDesiredSize(1.f));
		const auto Caja=[&](int L,float X,float Y,float W,float H,FLinearColor Col,float Sesgo=-.24f)
		{
			if(W>=.5f) FSlateDrawElement::MakeBox(E,Capa+L,G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(FVector2f(X,Y)),FSlateRenderTransform(FShear2D(Sesgo,0)),FVector2f(.5f,.5f)),EstiloUI::Blanco(),ESlateDrawEffect::None,Col);
		};
		const auto Medida=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		auto Texto=[&](float X,float Y,float W,const FString& S,int Tam,FLinearColor Col,float Alineacion)
		{
			FSlateFontInfo Letra=EstiloUI::Letra(Tam);
			Letra.OutlineSettings.OutlineSize=2;
			Letra.OutlineSettings.OutlineColor=FLinearColor(.002f,.004f,.012f,.9f);
			const FVector2f D(Medida->Measure(S,Letra));
			const float Escala=FMath::Min(1.f,W/FMath::Max(1.f,D.X));
			const FVector2f P(FMath::RoundToFloat(X+(W-D.X*Escala)*Alineacion),FMath::RoundToFloat(Y-D.Y*Escala*.5f));
			FSlateDrawElement::MakeText(E,Capa+6,G.ToPaintGeometry(D,FSlateLayoutTransform(Escala,P+FVector2f(1,1))),
				S,Letra,ESlateDrawEffect::None,FLinearColor(0,0,0,.82f));
			FSlateDrawElement::MakeText(E,Capa+7,G.ToPaintGeometry(D,FSlateLayoutTransform(Escala,P)),S,Letra,ESlateDrawEffect::None,Col);
		};

		const float H=T.Y-6, X=H+14, W=T.X-X-12;
		const auto* Cara=Caras+(Horno?3:Rayo?4:Niebla?2:Archer?1:0);
		const FVector2f Centro(T.Y*.5f,T.Y*.5f);
		if(Cara->GetResourceObject())
		{
			// Recorte circular en las UV. El filete exterior conserva el color de la clase.
			const int I=int(Cara-Caras);
			auto& Recurso=Recursos[I];
			if(!Recurso.IsValid()) Recurso=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*Cara,FVector2f(H,H),1.f);
			TArray<FVector2f> Borde;
			TArray<FSlateVertex> Vertices;
			TArray<SlateIndex> Indices;
			constexpr int N=48;
			Vertices.Reserve(N+1);
			Borde.Reserve(N+1);
			Indices.Reserve(N*3);
			const auto Vertice=[&](FVector2f D)
			{
				Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(),
					Centro+D*(H*.5f),FVector2f(.5f,.5f)+D*.5f,FColor::White));
			};
			Vertice(FVector2f::ZeroVector);
			for(int J=0;J<N;++J)
			{
				const float A=2.f*PI*J/N;
				const FVector2f D(FMath::Cos(A),FMath::Sin(A));
				Vertice(D);
				Borde.Add(Centro+D*(H*.5f));
				Indices.Add(0);
				Indices.Add(J+1);
				Indices.Add((J+1)%N+1);
			}
			Borde.Add(FVector2f(Borde[0]));
			FSlateDrawElement::MakeCustomVerts(E,Capa+1,Recurso,Vertices,Indices,nullptr,0,0);
			FSlateDrawElement::MakeLines(E,Capa+2,G.ToPaintGeometry(),Borde,ESlateDrawEffect::None,EstiloUI::Oscuro,true,6.f);
			FSlateDrawElement::MakeLines(E,Capa+3,G.ToPaintGeometry(),MoveTemp(Borde),ESlateDrawEffect::None,Acento,true,2.4f);
		}
		else Texto(3,T.Y/2,H,Horno?TEXT("B"):Rayo?TEXT("G"):Niebla?TEXT("V"):Archer?TEXT("A"):TEXT("F"),23,Acento,.5f);

		const TCHAR* Suyo=Horno?TEXT("Brasa"):Rayo?TEXT("Giro"):Niebla?TEXT("Vado"):Archer?TEXT("Archer"):TEXT("Filo");
		FString Nombre=Suyo;
		if(R && IsValid(R->Cuerpo))
			if(auto* Estado=R->Cuerpo->GetPlayerState())
				if(!Estado->GetPlayerName().IsEmpty()) Nombre=Estado->GetPlayerName();
		const bool Alias=!Nombre.Equals(Suyo,ESearchCase::IgnoreCase);
		const FString PV=FString::Printf(TEXT("%d / %d"),FMath::CeilToInt(Actual),FMath::RoundToInt(Max));
		if(Secundaria)
		{
			Texto(X,19,W-87,Nombre,16,EstiloUI::Claro,0);
			Texto(X+W-85,19,85,PV,13,V<=.3f?FLinearColor(1,.26f,.18f):FLinearColor::White,1);
		}
		else
		{
			const FString Clase=Horno?(Alias?TEXT("BRASA  /  "):TEXT(""))+IdiomaJE::Tr(TEXT("HORNO")):Rayo?(Alias?TEXT("GIRO  /  "):TEXT(""))+IdiomaJE::Tr(TEXT("TORMENTA")):Niebla?(Alias?TEXT("VADO  /  "):TEXT(""))+IdiomaJE::Tr(TEXT("NIEBLA")):FString(Archer?(Alias?TEXT("ARCHER  /  UMBRAL"):TEXT("UMBRAL")):(Alias?TEXT("FILO  /  RONIN"):TEXT("RONIN")));
			const float Ancho=Alias?133.f:94.f;
			Texto(X,20,W-Ancho-6,Alias?Nombre:Nombre.ToUpper(),18,FLinearColor::White,0);
			Texto(X+W-Ancho,20,Ancho,Clase,12,Acento,1);
			const auto* P=K->DatosPartida();
			const float Exp=P?FMath::Clamp(P->FraccionNivel(),0.f,1.f):0.f;
			Texto(X,81,61,JE_FORMATO("NV  %d", "LV  %d",P?P->Nivel():1),13,Acento,0);
			Caja(2,X+64,76,W-64,10,EstiloUI::Alfa(EstiloUI::Oscuro,.76f));
			Caja(3,X+66,78,(W-68)*Exp,6,Acento);
		}
		const float Y=Secundaria?37.f:39.f,Alto=Secundaria?13.f:27.f;
		Caja(1,X-2,Y-2,W+4,Alto+4,FLinearColor(0,0,.005f,.82f));
		Caja(2,X,Y,W,Alto,FLinearColor(.027f,.05f,.082f));
		if(!Secundaria) Caja(3,X,Y,W*Rastro.Get(0.f),Alto,FLinearColor(.95f,.74f,.44f));
		Caja(4,X,Y,W*V,Alto,Tinta);
		Caja(5,X+Alto*.12f,Y,W*V,2,FLinearColor(1,1,1,.32f),0);
		if(Horno)
		{
			// Calor: una tira fina bajo la vida. Las dos marcas son los pasos que suben el daño.
			const float C=R?R->Brasa.Calor/100.f:K->CalorBrasa()/100.f;
			const bool Vivo=R?(R->Brasa.Estado&2)!=0:K->BlancoBrasa();
			const float Yc=Y+Alto+2.f;
			Caja(5,X,Yc,W,5,FLinearColor(.03f,.018f,.012f,.95f));
			Caja(6,X,Yc,W*C,5,Vivo?FLinearColor(1.f,.92f,.7f):C>=.8f?FLinearColor(1.f,.5f,.06f):C>=.4f?FLinearColor(1.f,.22f,.02f):FLinearColor(.5f,.06f,.012f));
			for(const float Paso:{.4f,.8f}) Caja(6,X+W*Paso,Yc,1.5f,5,FLinearColor(0,0,0,.7f));
		}
		for(int I=1;I<4;++I) Caja(5,X+W*.25f*I,Y,1.5f,Alto,FLinearColor(0,0,0,.46f));
		if(!Secundaria) Texto(X,Y+Alto*.5f,W,PV,15,FLinearColor::White,.5f);
		return Capa+7;
	}
private:
	mutable FSlateResourceHandle Recursos[5];
	const FSlateBrush* Caras=nullptr;
	bool Secundaria=false;
	TAttribute<UKitFilo*> Fuente;
	TAttribute<AExploradorVeta*> EnRed;
	TAttribute<float> Rastro;
};
