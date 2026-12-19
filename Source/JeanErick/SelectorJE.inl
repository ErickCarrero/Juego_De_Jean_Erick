// Fichas de combate. El orden coincide con HabilidadesHud y sus teclas reasignables.
namespace
{
	struct FFichaJE
	{
		const TCHAR* Icono;
		const TCHAR* Nombre;
		const TCHAR* Uso;
		FString Recarga;
		FString Potencia;
		const TCHAR* Efecto;
		FString Detalle;
		const TCHAR* Consejo;
	};

	TArray<FFichaJE> FichasJE(bool Arco)
	{
		using namespace Tempestad;
		if(Arco) return {
			{TEXT("U_Arco"),TEXT("Flecha umbral"),TEXT("Tensa y suelta para disparar."),TEXT("Libre"),
			 TEXT("32 – 90   /   62 m"),TEXT("CARGA   ·   0,72 s"),
			 TEXT("Mantén el disparo para aumentar el daño y la velocidad. El elemento queda fijado al soltar la cuerda."),
			 TEXT("Usa rayo contra grupos y fuego contra un enemigo aislado. Puedes alternar mientras tensas.")},
			{TEXT("U_Daga"),TEXT("Colmillo"),TEXT("En tierra · doble daño por detrás."),TEXT("Libre"),
			 FString::Printf(TEXT("%.0f   /   %.0f por detrás"),Daga,2*Daga),TEXT("SANGRADO   ·   3 s"),
			 FString::Printf(TEXT("Ataca a 1,06 m del cuerpo del rival. En su arco trasero de 120° también pierde %.0f de vida cada 0,5 s. Los cortes renuevan la duración."),Sangrado),
			 TEXT("Ocúltate con la bomba y busca la espalda. Puedes apuñalar mientras cargas un objeto ligero.")},
			{TEXT("U_Guardia"),TEXT("Bomba de humo"),TEXT("Rompe la persecución al detonar."),TEXT("8 s"),
			 TEXT("2 s   /   oculto"),TEXT("INVISIBILIDAD"),
			 TEXT("Arroja un frasco a tus pies. El velo comienza al estallar el humo, medio segundo después de pulsar. Los enemigos pierden tu rastro."),
			 TEXT("Sigues recibiendo daño de proyectiles en vuelo y zonas peligrosas. Sal de la línea de fuego.")},
			{TEXT("U_Arco"),TEXT("Carcaj elemental"),TEXT("Alterna entre rayo y fuego."),TEXT("Libre"),
			 FString::Printf(TEXT("%d saltos   /   %.0f%%"),Saltos,100*Fraccion),TEXT("RAYO   +   FUEGO"),
			 FString::Printf(TEXT("Cada rayo salta hasta 6,5 m al rival visible más cercano sin repetir blanco. El fuego causa %.0f de daño cada 0,5 s durante 3 s."),Quemadura),
			 TEXT("La flecha cambia de color. El fuego renueva la quemadura del mismo rival.")},
			{TEXT("U_Paso"),TEXT("Salto umbral"),TEXT("Teletransporte y daga aturdidora."),TEXT("5 s"),
			 FString::Printf(TEXT("%.0f daño   /   %.0f m"),DanoPaso,Paso/100),TEXT("ATURDIMIENTO   ·   1,5 s"),
			 TEXT("Avanza en la dirección de la cámara o mantén retroceso para saltar hacia atrás. Una daga sale del punto de partida hacia la mira y viaja hasta 30 m."),
			 TEXT("El salto se acorta ante muros y precipicios. Durante 0,3 s eres invulnerable.")},
			{TEXT("U_Corona"),TEXT("Cielo roto"),TEXT("Lluvia de dagas con aura violeta."),FString::Printf(TEXT("%.0f s"),RecargaLluvia),
			 FString::Printf(TEXT("%d × %.0f   /   27 m"),Hojas,DanoLluvia),TEXT("SANGRADO   ·   3 s"),
			 FString::Printf(TEXT("Seis dagas siguen al blanco hasta caer. Cada acierto renueva el sangrado de %.0f de daño cada 0,5 s. Comparte el efecto con Colmillo."),Sangrado),
			 TEXT("Aturde primero con Salto umbral para mantener al rival debajo de la lluvia.")},
			{TEXT("U_Picada"),TEXT("Cénit"),TEXT("En el aire · dispara al soltar."),TEXT("6 s"),
			 TEXT("125 máx.   /   52 m"),TEXT("EXPLOSIÓN   ·   3,2 m"),
			 TEXT("Quedas suspendido hasta 5 s. Suelta para disparar o espera al límite. El daño disminuye hacia el borde de la explosión y la cobertura lo bloquea."),
			 TEXT("Apunta a los pies del grupo. Esta flecha explosiva es independiente del elemento de tu carcaj.")}
		};
		return {
			{TEXT("Corte"),TEXT("Cortes de katana"),TEXT("Encadena tres tajos."),TEXT("Libre"),
			 TEXT("56   +   56   +   98"),TEXT("REMATE   ·   1,2 s"),
			 TEXT("Pulsa varias veces o mantén el ataque. Los dos primeros cortes alcanzan 2,4 m. El tercero llega a 2,8 m, empuja y aturde."),
			 TEXT("Los cortes ligeros dejan una mano libre para transportar una muestra pequeña.")},
			{TEXT("Ruptura"),TEXT("Ruptura"),TEXT("En tierra · mantén para cargar."),TEXT("Libre"),
			 TEXT("126 – 202"),TEXT("CARGA   ·   0,8 s"),
			 TEXT("Carga un corte diagonal para aumentar su daño hasta un 60 %. El golpe empuja al rival y lo aturde durante 1,5 s."),
			 TEXT("Aprovecha la recuperación del enemigo. Los golpes pesados desgastan más su aguante.")},
			{TEXT("Guardia"),TEXT("Guardia de acero"),TEXT("Bloquea o desvía de frente."),TEXT("Libre"),
			 TEXT("112   /   respuesta"),TEXT("DESVÍO   ·   0,3 s"),
			 TEXT("Levanta la guardia justo antes de recibir un golpe frontal bloqueable. Desviarlo activa un contraataque y aturde durante 2,5 s."),
			 TEXT("Mantener la guardia después de esa ventana bloquea el daño frontal, pero te empujarán.")},
			{TEXT("Rodar"),TEXT("Esquiva"),TEXT("Rueda en la dirección de marcha."),TEXT("0,6 s"),
			 TEXT("0,42 s   /   evasión"),TEXT("INVULNERABILIDAD"),
			 TEXT("Esquiva en tierra para evitar daño. Sin una dirección de movimiento ruedas hacia delante. Puedes interrumpir ataques entre impactos."),
			 TEXT("Reserva la esquiva para salir de zonas peligrosas o evitar un ataque imparable.")},
			{TEXT("Paso"),TEXT("Paso fantasma"),TEXT("Cruza la distancia en un instante."),TEXT("5 s"),
			 TEXT("84   /   16 m"),TEXT("ATURDIMIENTO   ·   2 s"),
			 TEXT("Con un enemigo en la mira buscas una salida a su espalda o en un flanco y golpeas al aparecer. Sin blanco te desplazas hasta 6 m."),
			 TEXT("Apunta al tirador que queda detrás del grupo para cerrar la distancia.")},
			{TEXT("Corona"),TEXT("Círculo de filos"),TEXT("Daña a todos los rivales cercanos."),TEXT("12 s"),
			 TEXT("28 por tajo   /   4,5 m"),TEXT("REMATE   ·   84"),
			 TEXT("Durante 3 s cortas cada 0,25 s dentro del círculo y evitas daño. El golpe final aturde a los rivales durante 0,8 s."),
			 TEXT("Actívalo cuando varios enemigos hayan entrado en el círculo. La recarga comienza al terminar.")},
			{TEXT("Picada"),TEXT("Picada"),TEXT("En el aire · golpea al aterrizar."),TEXT("6 s"),
			 TEXT("84   /   2,6 m"),TEXT("ATURDIMIENTO   ·   0,8 s"),
			 TEXT("Cae con la katana en vertical. El golpe alcanza a los enemigos a tu alrededor y los empuja al tocar tierra."),
			 TEXT("Entra desde una pasarela y utiliza el espacio que abre el impacto para cargar Ruptura.")}
		};
	}
}

TSharedRef<SWidget> SMenuJuego::CrearPersonajes()
{
	auto* K=Interfaz.IsValid() ? Interfaz->Kit() : nullptr;
	const bool Equipado=K && K->EsArcher();
	const bool Arco=VistaPersonaje==INDEX_NONE ? Equipado : VistaPersonaje==1;
	const FLinearColor Tinta=Arco ? FLinearColor(.72f,.48f,1.f) : EstiloUI::Cian;
	const FLinearColor Fondo=Arco ? FLinearColor(.064f,.038f,.12f) : FLinearColor(.017f,.089f,.099f);
	const FLinearColor Reposo(.014f,.023f,.039f);
	const auto Datos=FichasJE(Arco);
	auto Cabecera=SNew(SHorizontalBox);
	for(int32 I=0;I<2;++I)
	{
		const bool B=I==1;
		const bool Vista=Arco==B;
		const FLinearColor Color=B ? FLinearColor(.72f,.48f,1.f) : EstiloUI::Cian;
		auto Tab=SNew(SButton).ButtonStyle(&EstiloLimpio).ContentPadding(0)
			.OnClicked_Lambda([this,I](){
				VistaPersonaje=I;
				AvisoPersonaje.Reset();
				Mostrar(EPantallaMenu::Personajes);
				return FReply::Handled();
			});
		if(Vista) Primero=Tab;
		TWeakPtr<SButton> Debil=Tab;
		Tab->SetContent(SNew(SBorder).BorderImage(EstiloUI::Redondo()).Padding(2)
			.BorderBackgroundColor_Lambda([Debil,Color,Vista](){
				auto W=Debil.Pin();
				return Vista ? Color : W && (W->IsHovered() || W->HasKeyboardFocus()) ? EstiloUI::Ambar : FLinearColor(.07f,.1f,.14f);
			})
			[SNew(SBorder).BorderImage(EstiloUI::Redondo()).BorderBackgroundColor(Vista ? Fondo:Reposo).Padding(15,8)
			[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[EstiloUI::Texto(B?TEXT("02   ARCHER"):TEXT("01   FILO"),20,Color)]
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(14,0)[EstiloUI::Texto(B?TEXT("UMBRAL   /   DISTANCIA"):TEXT("RONIN   /   CUERPO A CUERPO"),12,EstiloUI::Claro)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[EstiloUI::Texto(Equipado==B ? TEXT("EN USO"):TEXT(""),12,EstiloUI::Ambar)]
			]]);
		Cabecera->AddSlot().FillWidth(1).Padding(B ? 6 : 0,0,B ? 0 : 6,0)[Tab];
	}

	auto Lista=SNew(SVerticalBox);
	auto Detalle=SNew(SBox);
	auto Actual=MakeShared<int32>(INDEX_NONE);
	TArray<FHabilidadHudFilo> Habs;
	if(K) K->HabilidadesHud(Habs);
	auto* PC=K ? Cast<APlayerController>(K->GetOwner()->GetInstigatorController()) : nullptr;
	if(!PC && K) PC=K->GetWorld()->GetFirstPlayerController();
	for(int32 I=0;I<Datos.Num();++I)
	{
		const FFichaJE F=Datos[I];
		FString Tecla=Habs.IsValidIndex(I) ? TeclasDeAccionJE(PC,Habs[I].Accion,false) : FString();
		int32 Separador=0;
		if(Tecla.FindChar('/',Separador)) Tecla=Tecla.Left(Separador).TrimEnd();
		if(Tecla.IsEmpty()) Tecla=TEXT("—");
		if(I==6) Tecla=TEXT("Aire  ")+Tecla;
		auto Inspeccionar=[I,F,Detalle,Actual,Tinta,Fondo](){
			if(*Actual==I) return;
			*Actual=I;
			auto Parrafo=[](const FString& Texto){
				return SNew(STextBlock).Text(FText::FromString(Texto)).WrapTextAt(382.f)
					.Font(EstiloUI::Letra(16,false)).ColorAndOpacity(EstiloUI::Claro).LineHeightPercentage(1.15f);
			};
			Detalle->SetContent(SNew(SBorder).BorderImage(EstiloUI::Redondo()).BorderBackgroundColor(Fondo).Padding(21,18)
				[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[SNew(SEmblemaJE,F.Icono)]
					+ SHorizontalBox::Slot().FillWidth(1).Padding(15,0).VAlign(VAlign_Center)[SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[EstiloUI::Texto(FString::Printf(TEXT("HABILIDAD   /   %02d"),I+1),12,Tinta)]
						+ SVerticalBox::Slot().AutoHeight()[EstiloUI::Texto(F.Nombre,21,EstiloUI::Claro)]]]
				+ SVerticalBox::Slot().AutoHeight().Padding(0,17,0,7)[EstiloUI::Texto(F.Potencia,23,EstiloUI::Ambar)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0,0,0,7)[EstiloUI::Texto(F.Efecto,14,Tinta)]
				+ SVerticalBox::Slot().AutoHeight()[Parrafo(F.Detalle)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0,16,0,6)[EstiloUI::Texto(TEXT("EN COMBATE"),13,Tinta)]
				+ SVerticalBox::Slot().AutoHeight()[Parrafo(F.Consejo)]
				]);
		};
		if(I==(Arco ? 3 : 0)) Inspeccionar();
		auto Fila=SNew(SButton).ButtonStyle(&EstiloLimpio).ContentPadding(0)
			.OnHovered_Lambda(Inspeccionar)
			.OnClicked_Lambda([Inspeccionar](){Inspeccionar();return FReply::Handled();});
		TWeakPtr<SButton> Debil=Fila;
		Fila->SetContent(SNew(SBorder).BorderImage(EstiloUI::Redondo()).Padding(2)
			.BorderBackgroundColor_Lambda([I,Actual,Tinta,Debil](){
				auto W=Debil.Pin();
				return W && W->HasKeyboardFocus() ? EstiloUI::Ambar : *Actual==I ? Tinta : FLinearColor(.033f,.05f,.073f);
			})
			[SNew(SBorder).BorderImage(EstiloUI::Redondo()).Padding(9,4)
				.BorderBackgroundColor_Lambda([I,Actual,Fondo,Reposo](){return *Actual==I ? Fondo : Reposo;})
				[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(45).HeightOverride(45)[SNew(SEmblemaJE,F.Icono)]]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6,0)
					[SNew(SBox).WidthOverride(88).HeightOverride(28)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)[SNew(SBorder).BorderImage(EstiloUI::Redondo()).Padding(9,2).BorderBackgroundColor(FLinearColor(.005f,.012f,.021f))[EstiloUI::Texto(Tecla,14,EstiloUI::Ambar)]]]]
				+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[EstiloUI::Texto(F.Nombre,16,Tinta)]
					+ SVerticalBox::Slot().AutoHeight()[EstiloUI::Texto(F.Uso,14,EstiloUI::Claro,false)]]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8,0)[EstiloUI::Texto(F.Recarga,14,EstiloUI::Suave)]
				]]);
		Lista->AddSlot().AutoHeight().Padding(0,2)[Fila];
	}

	const bool Cambiar=Arco!=Equipado;
	auto Accion=Boton(Cambiar ? (Arco ? TEXT("Elegir Archer") : TEXT("Elegir Filo")) : bPrincipal ? TEXT("Jugar") : TEXT("Continuar"),
		[this,Arco,Cambiar](){
			if(!Interfaz.IsValid()) return;
			if(!Cambiar){ Interfaz->PedirJugar(); return; }
			auto* KitActual=Interfaz->Kit();
			AvisoPersonaje=KitActual && KitActual->ElegirArcher(Arco) ? TEXT("") : TEXT("Suelta la carga y termina tu acción.");
			Mostrar(EPantallaMenu::Personajes);
		});
	auto Panel=SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Cabecera]
		+ SVerticalBox::Slot().AutoHeight().Padding(0,14,0,5)[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1)[EstiloUI::Texto(TEXT("HABILIDADES    /    Selecciona un ataque para ver sus efectos"),14,EstiloUI::Suave)]
			+ SHorizontalBox::Slot().AutoWidth()[EstiloUI::Texto(TEXT("DAÑO Y RECARGA BASE   ·   SIN EQUIPO"),12,EstiloUI::Ambar)]]
		+ SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1)[Lista]
			+ SHorizontalBox::Slot().AutoWidth().Padding(14,2,0,2)[SNew(SBox).WidthOverride(432)[Detalle]]]
		+ SVerticalBox::Slot().AutoHeight().Padding(0,10,0,0)[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Boton(TEXT("Volver"),[this](){Volver();})]
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(8,0)[EstiloUI::Texto(AvisoPersonaje,12,EstiloUI::Ambar)]
			+ SHorizontalBox::Slot().AutoWidth()[Accion]];
	return SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
		[SNew(SBox).WidthOverride(1180.f).Padding(37,30)
		[SNew(SBorder).BorderImage(EstiloUI::Redondo()).BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Oscuro,.98f)).Padding(22,17)[Panel]]];
}
