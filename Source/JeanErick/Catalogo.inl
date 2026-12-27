#include "Sistema/BotinVeta.h"
#include "Sistema/MejorasNaveJE.h"
#include "MenuCocina.h"

TSharedRef<SWidget> SMenuJuego::CrearCatalogo()
{
	const bool EN=IdiomaJE::Ingles();
	auto* K=Interfaz.IsValid()?Interfaz->Kit():nullptr;
	auto* Equipo=K?K->DatosEquipo():nullptr;
	auto* Partida=K?K->DatosPartida():nullptr;
	const TCHAR* ES[]={TEXT("Todo"),TEXT("Reliquias"),TEXT("Equipo"),TEXT("Mercancía"),TEXT("Llaves"),TEXT("Mejoras"),TEXT("Cocina")};
	const TCHAR* US[]={TEXT("All"),TEXT("Relics"),TEXT("Gear"),TEXT("Cargo"),TEXT("Keys"),TEXT("Upgrades"),TEXT("Kitchen")};
	auto Barra=SNew(SHorizontalBox);
	for(int32 G=0;G<UE_ARRAY_COUNT(ES);++G)
	{
		const bool Activo=GrupoCatalogo==G;
		auto B=SNew(SButton).ButtonStyle(&EstiloLimpio)
			.OnClicked_Lambda([this,G](){
				GrupoCatalogo=G;
				Mostrar(EPantallaMenu::Catalogo);
				return FReply::Handled();
			});
		if(Activo) Primero=B;
		TWeakPtr<SButton> W=B;
		B->SetContent(SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).Padding(12,8).HAlign(HAlign_Center)
			.BorderBackgroundColor_Lambda([W,Activo](){
				const auto F=W.Pin();
				return Activo ? EstiloUI::Cian : F && (F->IsHovered() || F->HasKeyboardFocus()) ?
					FLinearColor(.09f,.24f,.30f) : FLinearColor(.025f,.055f,.09f);
			})[EstiloUI::Texto(EN?US[G]:ES[G],15,Activo?EstiloUI::Oscuro:EstiloUI::Claro)]);
		Barra->AddSlot().FillWidth(1).Padding(0,0,6,0)[B];
	}
	auto Lista=SNew(SScrollBox).ScrollWhenFocusChanges(EScrollWhenFocusChanges::AnimatedScroll);
	ListaCatalogo=Lista;
	int32 Total=0;
	auto Fila=[&](int32 Grupo,FString Nombre,FString Info,FString Fuente,FString Valor,FLinearColor Color,UDatosObjetoJE* D=nullptr)
	{
		if(GrupoCatalogo && GrupoCatalogo!=Grupo) return;
		++Total;
		TSharedRef<SWidget> Icono=SNew(SBox).WidthOverride(48).HeightOverride(48).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[EstiloUI::Texto(FString::Printf(TEXT("%02d"),Total),18,Color)];
		if(D) Icono=SNew(SObjetoJE).Objeto(D).Lado(48);
		Lista->AddSlot().Padding(0,0,8,5)[SNew(SBorder).BorderImage(EstiloUI::RedondoChico())
			.BorderBackgroundColor(FLinearColor(.013f,.034f,.06f)).Padding(0,0,16,0)
			[SNew(SHorizontalBox)
			+SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(4)[SNew(SBorder).BorderImage(EstiloUI::Blanco()).BorderBackgroundColor(Color)]]
			+SHorizontalBox::Slot().AutoWidth().Padding(12,9).VAlign(VAlign_Center)[Icono]
			+SHorizontalBox::Slot().FillWidth(1).Padding(0,9,12,9).VAlign(VAlign_Center)[SNew(SVerticalBox)
				+SVerticalBox::Slot().AutoHeight()[EstiloUI::Texto(Nombre,16,EstiloUI::Claro)]
				+SVerticalBox::Slot().AutoHeight().Padding(0,3,0,0)[SNew(STextBlock).Font(EstiloUI::Letra(14)).ColorAndOpacity(EstiloUI::Suave)
					.Text(FText::FromString(Info)).WrapTextAt(595.f)]]
			+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(302)[SNew(SVerticalBox)
				+SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[EstiloUI::Texto(Valor,15,EstiloUI::Ambar)]
				+SVerticalBox::Slot().AutoHeight().Padding(0,3,0,0).HAlign(HAlign_Right)[SNew(STextBlock).Font(EstiloUI::Letra(13))
					.Text(FText::FromString(Fuente)).WrapTextAt(300.f).Justification(ETextJustify::Right).ColorAndOpacity(Color)]]]]];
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
		Fila(1,IdiomaJE::Tr(D->Nombre.ToString())+FString::Printf(TEXT("   ×%d"),N),IdiomaJE::Tr(D->Descripcion.ToString()),
			Rareza(int32(D->Rareza))+TEXT("   /   ")+Fuente,SinVenta,D->ColorDeRareza(D->Rareza),D);
	}
	for(int32 Id=0;Id<UComponenteEquipoJE::TotalVeta;++Id)
	{
		auto* D=UComponenteEquipoJE::PiezaVeta(Id);
		if(!D) continue;
		FString Nombre=IdiomaJE::Tr(D->Nombre.ToString());
		if(Equipo && Equipo->Posee(Id)) Nombre+=Equipo->Lleva(Id)?(EN?TEXT("   ·   Equipped"):TEXT("   ·   Equipado")):(EN?TEXT("   ·   Owned"):TEXT("   ·   En arsenal"));
		Fila(2,Nombre,IdiomaJE::Tr(D->Descripcion.ToString()),Rareza(int32(D->Rareza))+TEXT("   /   ")+IdiomaJE::Tr(UComponenteEquipoJE::FuenteVeta(Id)),
			SinVenta,D->ColorDeRareza(D->Rareza),D);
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
			I==3?TEXT("15 – 45 cr"):Precio(D.Precio),EstiloUI::Cian);
	}
	for(const auto& P:BotinNahra::Tabla)
		if(!P.Equipable()) Fila(3,IdiomaJE::Tr(P.Nombre),IdiomaJE::Tr(P.Efecto),TEXT("Nahra   /   50%"),Precio(P.Precio),EstiloUI::Cian);
	for(int32 I:{0,1,2})
	{
		const TCHAR* Tipos[]={TEXT("Acechador"),TEXT("Fundidor"),TEXT("Polilla")};
		Fila(3,(EN?TEXT("Caged · "):TEXT("Jaula · "))+Especie(Tipos[I]),EN?TEXT("Live specimen · two hands"):TEXT("Espécimen vivo · dos manos"),
			EN?TEXT("Live capture"):TEXT("Captura en vida"),Precio((I==1?45:BotinVeta::Carga[I].Precio)*3),EstiloUI::Cian);
	}
	for(int32 Grado=0;Grado<3;++Grado)
	{
		const int32 I=Grado==0?0:Grado+1;
		const auto& L=BotinVeta::Llaves;
		const FString Prob=EN?FString::Printf(TEXT("Of keys dropped · regular %d%% / Sentinel %d%% / Iria & Nahra %d%%"),L[0][Grado],L[1][Grado],L[2][Grado]):
			FString::Printf(TEXT("De las llaves obtenidas · normal %d%% / Centinela %d%% / Iria y Nahra %d%%"),L[0][Grado],L[1][Grado],L[2][Grado]);
		Fila(4,(EN?TEXT("Key   /   "):TEXT("Llave   /   "))+Rareza(I),
			(EN?TEXT("Opens one matching chest. Lost on death.\n"):TEXT("Abre un cofre del mismo grado. Se pierde al morir.\n"))+Prob,
			EN?TEXT("Any key · regular 34% / bosses 100%"):TEXT("Cualquier llave · normal 34% / jefes 100%"),SinVenta,UDatosObjetoJE::ColorDeRareza(ERarezaJE(I)));
	}
	if(!GrupoCatalogo || GrupoCatalogo==5)
		for(const auto& M:ULibreriaMejorasNaveJE::Catalogo())
			Fila(5,IdiomaJE::Tr(M.Nombre.ToString()),IdiomaJE::Tr(M.Descripcion.ToString()),
				EN?TEXT("Ship terminal · purchase"):TEXT("Terminal de la nave · compra"),Precio(M.Precio),M.Color);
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
		Fila(6,EN?R.EN:R.ES,FString::Join(Ingredientes,TEXT("   ·   ")),EN?TEXT("Order · payout"):TEXT("Comanda · pago"),Precio(R.Precio),EstiloUI::Cian);
	}
	UE_LOG(LogTemp,Display,TEXT("CATALOGO grupo=%d filas=%d"),GrupoCatalogo,Total);
	return CrearPanel(FString(),1120,SNew(SVerticalBox)
		+SVerticalBox::Slot().AutoHeight()[Barra]
		+SVerticalBox::Slot().AutoHeight().Padding(0,12)[SNew(SHorizontalBox)
			+SHorizontalBox::Slot().FillWidth(1)[EstiloUI::Texto(EN?FString::Printf(TEXT("FIELD GUIDE     /     %02d ENTRIES"),Total):FString::Printf(TEXT("GUÍA DE CAMPO     /     %02d FICHAS"),Total),13,EstiloUI::Cian)]
			+SHorizontalBox::Slot().AutoWidth()[EstiloUI::Texto(EN?TEXT("BASE VALUE     /     SOURCE"):TEXT("VALOR BASE     /     ORIGEN"),13,EstiloUI::Suave)]]
		+SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(388)[Lista]]);
}
