#include "Sistema/BotinVeta.h"
#include "Sistema/MejorasNaveJE.h"
#include "MenuCocina.h"

#include "Widgets/Layout/SUniformGridPanel.h"

namespace
{
	struct FAtlasGuia
	{
		TStrongObjectPtr<UTexture2D> Textura;
		FSlateBrush Dibujos[40];
		FAtlasGuia()
		{
			Textura.Reset(FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Slate/Catalogo.png")));
			for(int32 I=0;I<40;++I)
			{
				auto& B=Dibujos[I];
				B.SetResourceObject(Textura.Get());
				B.DrawAs=ESlateBrushDrawType::Image;
				B.ImageSize=FVector2f(64,64);
				B.SetUVRegion(FBox2f(FVector2f((I%8)/8.f,(I/8)/5.f),FVector2f((I%8+1)/8.f,(I/8+1)/5.f)));
			}
		}
	};
	struct FFichaGuia
	{
		int32 Grupo, Icono;
		FString Nombre,Info,Origen,Valor,Estado;
		FLinearColor Color;
	};
	struct FDatosGuia
	{
		TArray<FFichaGuia> Fichas;
		FAtlasGuia Atlas;
		int32 Elegida=0;
		TSharedRef<SWidget> Imagen(int32 Icono,float Lado)
		{
			return SNew(SBox).WidthOverride(Lado).HeightOverride(Lado)
				[SNew(SImage).Image(&Atlas.Dibujos[Icono])];
		}
	};
}

TSharedRef<SWidget> SMenuJuego::CrearCatalogo()
{
	const bool EN=IdiomaJE::Ingles();
	auto* K=Interfaz.IsValid()?Interfaz->Kit():nullptr;
	auto* Equipo=K?K->DatosEquipo():nullptr;
	auto* Partida=K?K->DatosPartida():nullptr;
	const TCHAR* ES[]={TEXT("Todo"),TEXT("Reliquias"),TEXT("Equipo"),TEXT("Mercancía"),TEXT("Llaves"),TEXT("Mejoras"),TEXT("Cocina")};
	const TCHAR* US[]={TEXT("All"),TEXT("Relics"),TEXT("Gear"),TEXT("Cargo"),TEXT("Keys"),TEXT("Upgrades"),TEXT("Kitchen")};
	auto DatosUI=MakeShared<FDatosGuia>();
	auto& Fichas=DatosUI->Fichas;
	auto Fila=[&](int32 Grupo,FString Nombre,FString Info,FString Fuente,FString Valor,FLinearColor Color,int32 Icono,FString Estado=FString())
	{
		if(GrupoCatalogo && GrupoCatalogo!=Grupo) return;
		Fichas.Add(FFichaGuia{Grupo,Icono,Nombre,Info,Fuente,Valor,Estado,Color});
	};

	const TCHAR* RarES[]={TEXT("Común"),TEXT("Poco común"),TEXT("Rara"),TEXT("Épica"),TEXT("Legendaria"),TEXT("Biológica")};
	const TCHAR* RarEN[]={TEXT("Common"),TEXT("Uncommon"),TEXT("Rare"),TEXT("Epic"),TEXT("Legendary"),TEXT("Biological")};
	auto Rareza=[&](int32 I){return FString(EN?RarEN[I]:RarES[I]);};
	const FString SinVenta=EN?TEXT("Not for sale"):TEXT("Sin venta");
	auto Datos=ULibreriaPartidaJE::ObjetosDePartida();
	Datos.Remove(nullptr);
	Datos.Sort([](const UDatosObjetoJE& A,const UDatosObjetoJE& B){return A.Nombre.ToString()<B.Nombre.ToString();});
	for(auto* D:Datos)
	{
		if(!D->IsA<UDatosReliquiaJE>()) continue;
		const int32 N=Partida?Partida->Copias(D):0;
		const bool Cofre=D->PesoAparicion>0 && D->Rareza!=ERarezaJE::Unica;
		const FString Fuente=Cofre?(EN?TEXT("Keyed chest"):TEXT("Cofre con llave")):(EN?TEXT("Special"):TEXT("Especial"));
		const FName Clave=D->GetFName();
		const int32 Icono=Clave==TEXT("PRUEBA_Botas")?0:Clave==TEXT("Veta_Micelio")?1:Clave==TEXT("PRUEBA_Afilador")?2:Clave==TEXT("PRUEBA_Reloj")?3:Clave==TEXT("PRUEBA_Resortes")?4:39;
		Fila(1,IdiomaJE::Tr(D->Nombre.ToString()),IdiomaJE::Tr(D->Descripcion.ToString()),
			Rareza(int32(D->Rareza))+TEXT("   /   ")+Fuente,SinVenta,D->ColorDeRareza(D->Rareza),Icono,FString::Printf(TEXT("×%d"),N));
	}
	for(int32 Id=0;Id<UComponenteEquipoJE::TotalVeta;++Id)
	{
		auto* D=UComponenteEquipoJE::PiezaVeta(Id);
		if(!D) continue;
		FString Nombre=IdiomaJE::Tr(D->Nombre.ToString());
		FString Estado;
		if(Equipo && Equipo->Posee(Id)) Estado=Equipo->Lleva(Id)?(EN?TEXT("   ·   Equipped"):TEXT("   ·   Equipado")):(EN?TEXT("   ·   Owned"):TEXT("   ·   En arsenal"));
		Fila(2,Nombre,IdiomaJE::Tr(D->Descripcion.ToString()),Rareza(int32(D->Rareza))+TEXT("   /   ")+IdiomaJE::Tr(UComponenteEquipoJE::FuenteVeta(Id)),
			SinVenta,D->ColorDeRareza(D->Rareza),5+Id,Estado);
	}
	auto Precio=[](int32 V){return FString::Printf(TEXT("%d cr"),V);};
	const TCHAR* UsoES[]={TEXT("Ingrediente vivo · cocina o venta"),TEXT("Ingrediente térmico · cocina o venta"),
		TEXT("Mineral · venta o entrega por encargo"),TEXT("Carga pesada · requiere ambas manos"),TEXT("Ingrediente vivo · cocina o venta")};
	const TCHAR* UsoEN[]={TEXT("Live ingredient · cook or sell"),TEXT("Thermal ingredient · cook or sell"),
		TEXT("Mineral · sell or deliver for orders"),TEXT("Heavy cargo · requires both hands"),TEXT("Live ingredient · cook or sell")};
	auto Especie=[EN](FName Id)->FString{
		if(EN)
		{
			if(Id==TEXT("Acechador")) return TEXT("Stalker");
			if(Id==TEXT("Fundidor")) return TEXT("Smelter");
			if(Id==TEXT("Polilla")) return TEXT("Moth");
			if(Id==TEXT("Viuda")) return TEXT("Widow");
		}
		return IdiomaJE::Tr(Id.ToString());
	};
	for(int32 I=0;I<UE_ARRAY_COUNT(BotinVeta::Carga);++I)
	{
		const auto& D=BotinVeta::Carga[I];
		TArray<FString> Origen;
		for(const auto& E:BotinVeta::Especies)
			if(E.Indice==I) Origen.Add(Especie(E.Clave)+FString::Printf(TEXT(" %d%%"),E.Porcentaje));
		Fila(3,EN?D.Ingles:D.Nombre,EN?UsoEN[I]:UsoES[I],Origen.IsEmpty()?(EN?TEXT("Mine floor"):TEXT("Suelo de la mina")):FString::Join(Origen,TEXT("  ·  ")),
			I==3?TEXT("15 – 45 cr"):Precio(D.Precio),EstiloUI::Cian,15+I);
	}
	for(const auto& P:BotinNahra::Tabla)
		if(!P.Equipable()) Fila(3,IdiomaJE::Tr(P.Nombre),IdiomaJE::Tr(P.Efecto),TEXT("Nahra   /   50%"),Precio(P.Precio),EstiloUI::Cian,10+P.Id);
	for(int32 I:{0,1,2})
	{
		const TCHAR* Tipos[]={TEXT("Acechador"),TEXT("Fundidor"),TEXT("Polilla")};
		Fila(3,(EN?TEXT("Caged · "):TEXT("Jaula · "))+Especie(Tipos[I]),EN?TEXT("Live specimen · two hands"):TEXT("Espécimen vivo · dos manos"),
			EN?TEXT("Live capture"):TEXT("Captura en vida"),Precio((I==1?45:BotinVeta::Carga[I].Precio)*3),EstiloUI::Cian,22+I);
	}
	for(int32 Grado=0;Grado<3;++Grado)
	{
		const int32 I=Grado==0?0:Grado+1;
		const auto& L=BotinVeta::Llaves;
		const FString Prob=EN?FString::Printf(TEXT("Of keys dropped · regular %d%% / Sentinel %d%% / Iria & Nahra %d%%"),L[0][Grado],L[1][Grado],L[2][Grado]):
			FString::Printf(TEXT("De las llaves obtenidas · normal %d%% / Centinela %d%% / Iria y Nahra %d%%"),L[0][Grado],L[1][Grado],L[2][Grado]);
		Fila(4,(EN?TEXT("Key   /   "):TEXT("Llave   /   "))+Rareza(I),
			(EN?TEXT("Opens one matching chest. Lost on death.\n"):TEXT("Abre un cofre del mismo grado. Se pierde al morir.\n"))+Prob,
			EN?TEXT("Any key · regular 34% / bosses 100%"):TEXT("Cualquier llave · normal 34% / jefes 100%"),SinVenta,UDatosObjetoJE::ColorDeRareza(ERarezaJE(I)),25+Grado);
	}
	if(!GrupoCatalogo || GrupoCatalogo==5)
		for(const auto& M:ULibreriaMejorasNaveJE::Catalogo())
			Fila(5,IdiomaJE::Tr(M.Nombre.ToString()),IdiomaJE::Tr(M.Descripcion.ToString()),
				EN?TEXT("Ship terminal · purchase"):TEXT("Terminal de la nave · compra"),Precio(M.Precio),M.Color,
				M.Id==TEXT("linterna")?28:M.Id==TEXT("escaner")?29:M.Id==TEXT("jaula")?30:M.Id==TEXT("restaurante")?31:M.Id==TEXT("nave")?32:39);
	for(int32 I=0;I<UE_ARRAY_COUNT(CocinaJE::Menu);++I)
	{
		if(I==2) continue; // Receta de partidas antiguas.
		const auto& R=CocinaJE::Menu[I];
		TArray<FString> Ingredientes;
		auto Agregar=[&](int32 N,int32 Id){
			const auto& D=BotinVeta::Carga[Id];
			if(N>0) Ingredientes.Add(FString::Printf(TEXT("%d × %s"),N,EN?D.Ingles:D.Nombre));
		};
		Agregar(R.Hongo,4);
		Agregar(R.Huevo,0);
		Agregar(R.Brasa,1);
		if(R.Paso) Ingredientes.Add(EN?R.Step:R.Paso);
		Fila(6,EN?R.EN:R.ES,FString::Join(Ingredientes,TEXT("   ·   ")),EN?TEXT("Order · payout"):TEXT("Comanda · pago"),Precio(R.Precio),EstiloUI::Cian,I<2?33+I:32+I);
	}
	auto Cabecera=SNew(SHorizontalBox);
	for(int32 G=0;G<UE_ARRAY_COUNT(ES);++G)
	{
		const bool Activo=GrupoCatalogo==G;
		auto B=SNew(SButton).ButtonStyle(&EstiloLimpio).ContentPadding(0).HAlign(HAlign_Fill)
			.OnClicked_Lambda([this,G](){
				if(GrupoCatalogo!=G){ GrupoCatalogo=G; Mostrar(EPantallaMenu::Catalogo); }
				return FReply::Handled();
			});
		TWeakPtr<SButton> W=B;
		B->SetContent(SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).Padding(8,9).HAlign(HAlign_Center)
			.BorderBackgroundColor_Lambda([W,Activo](){
				const auto F=W.Pin();
				return Activo ? EstiloUI::Cian : F && (F->IsHovered() || F->HasKeyboardFocus()) ?
					FLinearColor(.09f,.24f,.30f) : FLinearColor(.025f,.055f,.09f);
			})[EstiloUI::Texto(EN?US[G]:ES[G],16,Activo?EstiloUI::Oscuro:EstiloUI::Claro)]);
		Cabecera->AddSlot().FillWidth(1).Padding(0,0,G==6?0:6,0)[B];
	}
	const int32 Total=Fichas.Num();
	UE_LOG(LogTemp,Display,TEXT("CATALOGO grupo=%d filas=%d atlas=%d"),GrupoCatalogo,Total,DatosUI->Atlas.Textura.IsValid());
	auto Inspector=SNew(SBox).WidthOverride(374);
	TArray<FString> Grupos;
	for(int32 G=0;G<7;++G) Grupos.Add(FString(EN?US[G]:ES[G]).ToUpper());
	auto Elegir=[DatosUI,Inspector,EN,Grupos](int32 I){
		if(!DatosUI->Fichas.IsValidIndex(I)) return;
		DatosUI->Elegida=I;
		const auto& F=DatosUI->Fichas[I];
		const FLinearColor A=F.Color;
		auto Txt=[](const FString& S,int32 Tam,FLinearColor T){
			return SNew(STextBlock).Text(FText::FromString(S)).Font(EstiloUI::Letra(Tam)).WrapTextAt(332).ColorAndOpacity(T);
		};
		const auto Papel=FLinearColor(.012f,.026f,.051f);
		Inspector->SetContent(SNew(SBorder).BorderImage(EstiloUI::Redondo()).BorderBackgroundColor(Papel).Padding(0)
			[SNew(SVerticalBox)
			+SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(4)[SNew(SBorder).BorderImage(EstiloUI::Blanco()).BorderBackgroundColor(A)]]
			+SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(144)[SNew(SOverlay)
				+SOverlay::Slot()[SNew(SBorder).BorderImage(EstiloUI::Blanco()).BorderBackgroundColor(Papel+A*.095f)]
				+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[DatosUI->Imagen(F.Icono,144)]
				+SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(16,12)[Txt(FString::Printf(TEXT("N° %02d"),F.Icono+1),14,A)]
			]]
			+SVerticalBox::Slot().AutoHeight().Padding(18,12,18,3)[Txt(Grupos[F.Grupo]+FString(F.Estado.IsEmpty()?TEXT(""):TEXT("    /    "))+F.Estado,13,A)]
			+SVerticalBox::Slot().AutoHeight().Padding(18,0)[Txt(F.Nombre,23,EstiloUI::Claro)]
			+SVerticalBox::Slot().FillHeight(1).Padding(18,8)[SNew(SScrollBox)+SScrollBox::Slot()[Txt(F.Info,16,EstiloUI::Suave)]]
			+SVerticalBox::Slot().AutoHeight().Padding(18,0,18,6)[Txt(EN?TEXT("SOURCE"):TEXT("ORIGEN"),12,EstiloUI::Suave)]
			+SVerticalBox::Slot().AutoHeight().Padding(18,0,18,12)[Txt(F.Origen,15,A)]
			+SVerticalBox::Slot().AutoHeight()[SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).BorderBackgroundColor(FLinearColor(.036f,.066f,.095f)).Padding(18,10)
				[SNew(SHorizontalBox)
				+SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Txt(EN?TEXT("BASE VALUE"):TEXT("VALOR BASE"),13,EstiloUI::Suave)]
				+SHorizontalBox::Slot().AutoWidth()[Txt(F.Valor,17,EstiloUI::Ambar)]]]]);
	};

	auto Grid=SNew(SUniformGridPanel).SlotPadding(FMargin(3));
	constexpr int32 Columnas=8;
	for(int32 I=0;I<FMath::Max(40,Total);++I)
	{
		auto Celda=SNew(SBox).WidthOverride(82).HeightOverride(82);
		Grid->AddSlot(I%Columnas,I/Columnas)[Celda];
		if(!Fichas.IsValidIndex(I))
		{
			Celda->SetContent(SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).BorderBackgroundColor(FLinearColor(.014f,.026f,.047f))
				.HAlign(HAlign_Center).VAlign(VAlign_Center)[EstiloUI::Texto(TEXT("·"),24,FLinearColor(.06f,.105f,.15f))]);
			continue;
		}
		const auto& F=Fichas[I];
		auto B=SNew(SButton).ButtonStyle(&EstiloLimpio).ContentPadding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
			.ToolTipText(FText::FromString(F.Nombre))
			.OnClicked_Lambda([Elegir,I,Inter=Interfaz](){
				Elegir(I);
				if(Inter.IsValid()) Inter->Sonar(TEXT("Confirmar"));
				return FReply::Handled();
			});
		if(!I) Primero=B;
		TWeakPtr<SButton> W=B;
		auto Fondo=SNew(SOverlay)
			+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[DatosUI->Imagen(F.Icono,70)]
			+SOverlay::Slot().VAlign(VAlign_Bottom).Padding(9,0,9,2)[SNew(SBox).HeightOverride(4)
				[SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).BorderBackgroundColor(F.Color)]];
		if(!F.Estado.IsEmpty() && (F.Grupo==2 || !F.Estado.EndsWith(TEXT("×0"))))
			Fondo->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top)[SNew(SBorder).Padding(4,1).BorderImage(EstiloUI::RedondoChico())
				.BorderBackgroundColor(EstiloUI::Oscuro)[EstiloUI::Texto(F.Grupo==2?FString(TEXT("+")):F.Estado,13,EstiloUI::Cian)]];
		B->SetContent(SNew(SBorder).Padding(3).BorderImage(EstiloUI::RedondoChico())
			.BorderBackgroundColor_Lambda([W,DatosUI,I,A=F.Color](){
				auto Btn=W.Pin();
				if(DatosUI->Elegida==I) return EstiloUI::Ambar;
				if(Btn && (Btn->IsHovered() || Btn->HasKeyboardFocus())) return EstiloUI::Cian;
				return EstiloUI::Alfa(A,.31f);
			})[SNew(SBorder).Padding(0).BorderImage(EstiloUI::RedondoChico())
				.BorderBackgroundColor_Lambda([DatosUI,I,A=F.Color](){
					return DatosUI->Elegida==I?FLinearColor(.19f,.11f,.042f):FLinearColor(.013f+.032f*A.R,.025f+.032f*A.G,.049f+.032f*A.B);
				})[Fondo]]);
		Celda->SetContent(B);
	}
	Elegir(0);
	return CrearPanel(FString(),1200,SNew(SVerticalBox)
		+SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)[SNew(SHorizontalBox)
			+SHorizontalBox::Slot().FillWidth(1)[EstiloUI::Texto(EN?TEXT("FIELD GUIDE"):TEXT("GUÍA DE CAMPO"),22,EstiloUI::Claro)]
			+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[EstiloUI::Texto(EN?FString::Printf(TEXT("%02d ENTRIES    /    Select an icon to inspect"),Total):FString::Printf(TEXT("%02d FICHAS    /    Elige un icono para ver detalles"),Total),15,EstiloUI::Cian)]]
		+SVerticalBox::Slot().AutoHeight()[Cabecera]
		+SVerticalBox::Slot().AutoHeight().Padding(0,14,0,0)[SNew(SBox).HeightOverride(444)[SNew(SHorizontalBox)
			+SHorizontalBox::Slot().FillWidth(1).Padding(0,0,14,0)[SNew(SScrollBox).ScrollWhenFocusChanges(EScrollWhenFocusChanges::InstantScroll)
				+SScrollBox::Slot()[Grid]]
			+SHorizontalBox::Slot().AutoWidth()[Inspector]]]);
}
