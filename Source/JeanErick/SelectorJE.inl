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

	TArray<FFichaJE> FichasJE(int32 Quien)
	{
		if(Quien==2)
		{
			using namespace VadoJE;
			return {
			{TEXT("V_Golpe"),TEXT("Golpe lejano"),TEXT("El puño sale por otro aro junto al rival."),TEXT("Libre"),
			 FString::Printf(TEXT("%.0f   +   %.0f   +   %.0f"),Golpe[0],Golpe[1],Golpe[2]),TEXT("ALCANCE   ·   9 m"),
			 TEXT("Golpea su propio aro y el puño aparece por otro, pegado al enemigo de la mira. Pulsa varias veces o mantén el ataque. El tercero sale más grande y aturde 1 s."),
			 TEXT("Alcanza a un rival que se cubre de frente. Si no hay sitio a un lado, el aro busca otro.")},
			{TEXT("V_Cierre"),TEXT("Cierre"),TEXT("Junta los dos aros sobre un enemigo."),FString::Printf(TEXT("%.0f s"),RecargaCierre),
			 FString::Printf(TEXT("%.0f   /   %.0f m"),DanoCierre,AlcanceCierre/100),TEXT("ATURDIMIENTO   ·   1,6 s"),
			 TEXT("En tierra. Un aro nace a cada lado del enemigo de la mira y se cierran sobre él. Lo daña y lo deja aturdido."),
			 TEXT("Úsalo con el rival que más molesta y remátalo con tu equipo. Comparte recarga con Caída.")},
			{TEXT("V_Desvio"),TEXT("Desvío"),TEXT("El disparo entra por un aro y vuelve."),FString::Printf(TEXT("%.0f s"),RecargaDesvio),
			 TEXT("1,5 s   /   daño del disparo"),TEXT("DEVOLUCIÓN"),
			 TEXT("Sostiene un aro delante. Cada proyectil que entra sale por el segundo aro contra quien lo disparó. Te mueves más despacio mientras está abierto."),
			 TEXT("No detiene golpes cuerpo a cuerpo. Atacar o usar otra habilidad lo cierra antes.")},
			{TEXT("V_Niebla"),TEXT("Niebla"),TEXT("Se deshace un instante y esquiva."),FString::Printf(TEXT("%.0f s"),RecargaNiebla),
			 TEXT("0,42 s   /   evasión"),TEXT("INVULNERABILIDAD"),
			 TEXT("En tierra. El cuerpo se vuelve niebla y se desliza hacia donde te mueves. No atraviesa enemigos ni paredes."),
			 TEXT("Guárdala para los ataques imparables o para salir de una zona peligrosa.")},
			{TEXT("V_Paso"),TEXT("Paso doble"),TEXT("Dos portales para todo el equipo."),TEXT("Libre"),
			 TEXT("Sin límite de tiempo ni distancia"),TEXT("PASO DE IDA Y VUELTA"),
			 TEXT("Pulsa una vez para abrir el primer portal, camina y pulsa otra vez para abrir el segundo y conectarlos. Todo el equipo puede cruzar en los dos sentidos. Pulsa de nuevo para cerrarlos. Los enemigos no entran."),
			 TEXT("Deja el primero cerca de la salida y vuelve en un instante. Se cierran si mueres o viajas.")},
			{TEXT("V_Cruce"),TEXT("Encrucijada"),TEXT("Seis aros golpean la zona a la vez."),FString::Printf(TEXT("%.0f s"),RecargaCruce),
			 FString::Printf(TEXT("%.0f   /   %.1f m"),DanoCruce,RadioCruce/100),TEXT("ATURDIMIENTO   ·   1,2 s"),
			 TEXT("Seis aros rodean la zona de la mira, hasta a 14 m, y de cada uno sale un puño. Golpean juntos medio segundo después de pulsar."),
			 TEXT("Lánzala cuando varios rivales estén juntos o después de un Cierre.")},
			{TEXT("V_Caida"),TEXT("Caída"),TEXT("En el aire · cae sobre la zona."),FString::Printf(TEXT("%.0f s"),RecargaCaida),
			 FString::Printf(TEXT("%.0f   /   %.0f m"),DanoCaida,RadioCaida/100),TEXT("ATURDIMIENTO   ·   0,8 s"),
			 TEXT("Entra por un aro bajo sus pies y sale por otro encima del punto de la mira, hasta a 14 m. Golpea a los enemigos al aterrizar."),
			 TEXT("Sirve para entrar en un grupo o para cruzar un hueco. Si no hay sitio, no gastas la recarga.")},
			{TEXT("V_Rumbo"),TEXT("Rumbo"),TEXT("Ve el equipo, la carga y la salida."),TEXT("Siempre"),
			 FString::Printf(TEXT("%.0f m"),Rumbo/100),TEXT("A TRAVÉS DE LAS PAREDES"),
			 TEXT("Marca a tus compañeros, el vagón, las tres cargas sueltas más cercanas y la salida, aunque haya paredes en medio. La aguja del casco señala la salida."),
			 TEXT("Avisa a tu equipo por dónde volver cuando la mina se complique.")}
			};
		}
		if(Quien==3)
		{
			using namespace BrasaJE;
			return {
			{TEXT("B_Punos"),TEXT("Puños de forja"),TEXT("Tres golpes pesados."),TEXT("Libre"),
			 FString::Printf(TEXT("%.0f   +   %.0f   +   %.0f"),Puno[0],Puno[1],Puno[2]),TEXT("ATURDIMIENTO   ·   0,8 s"),
			 TEXT("Golpea a todos los enemigos que tenga delante. El tercer golpe los lanza y los aturde. Con la puerta plantada pega más rápido."),
			 TEXT("Cada golpe que acierta calienta el horno. No pares de pegar.")},
			{TEXT("B_Escoria"),TEXT("Tiro de escoria"),TEXT("Lanza una roca al rojo."),FString::Printf(TEXT("%.0f s"),RecargaEscoria),
			 FString::Printf(TEXT("%.0f   +   %.0f   /   %.0f m"),DanoEscoria,SalpicaEscoria,AlcanceEscoria/100),TEXT("EXPLOSIÓN"),
			 TEXT("En tierra. La roca vuela hacia la mira, golpea al primer enemigo y estalla sobre los que estén cerca."),
			 TEXT("Úsala contra enemigos voladores o para abrir la pelea.")},
			{TEXT("B_Puerta"),TEXT("Puerta del horno"),TEXT("Mantén para alzar el escudo."),TEXT("Libre"),
			 TEXT("Bloqueo frontal"),TEXT("PROTEGE A TU EQUIPO"),
			 TEXT("Detiene los golpes de frente, también los que van hacia un compañero que esté detrás. Cada golpe bloqueado calienta el horno. No detiene ataques imparables."),
			 TEXT("Ponte entre el enemigo y tu compañero.")},
			{TEXT("B_Embestida"),TEXT("Embestida"),TEXT("Carga detrás de la puerta."),FString::Printf(TEXT("%.0f s"),RecargaEmbestida),
			 FString::Printf(TEXT("%.0f   +   %.0f   /   %.0f m"),DanoEmbestida,DanoPared,LargoEmbestida/100),TEXT("EMPUJE"),
			 TEXT("En tierra. Carga hacia la mira, bloquea de frente y se lleva a los enemigos pequeños. Si chocan contra una pared, reciben más daño y quedan aturdidos."),
			 TEXT("Los enemigos grandes frenan la carga, pero también quedan aturdidos.")},
			{TEXT("B_Plantar"),TEXT("Plantar la puerta"),TEXT("Clava el escudo en el suelo."),FString::Printf(TEXT("%.0f s"),RecargaPuerta),
			 FString::Printf(TEXT("%.0f s"),VidaPuerta),TEXT("COBERTURA PARA TODOS"),
			 TEXT("La puerta queda en su sitio y detiene los golpes que intentan cruzarla. Mientras está plantada, Brasa pelea con las manos libres. Pulsa de nuevo para recogerla."),
			 TEXT("Buena para que un arquero dispare a salvo.")},
			{TEXT("B_Desafio"),TEXT("Desafío"),TEXT("Todos van a por Brasa."),FString::Printf(TEXT("%.0f s"),RecargaDesafio),
			 FString::Printf(TEXT("%.0f m   /   %.0f s"),AlcanceDesafio/100,Desafio),TEXT("ESCUDO AL EQUIPO   ·   30"),
			 TEXT("Los enemigos cercanos atacan a Brasa y tus compañeros reciben un escudo. Con el Calor al 100 se convierte en Rojo blanco: durante 8 s cada puñetazo explota y nada te empuja. Después el horno se enfría y Brasa va más lento 3 s."),
			 TEXT("Alza la puerta justo después: todos esos golpes serán Calor.")},
			{TEXT("B_Martillo"),TEXT("Martillazo"),TEXT("En el aire · cae con los puños."),FString::Printf(TEXT("%.0f s"),RecargaMartillo),
			 FString::Printf(TEXT("%.0f   /   %.1f m"),DanoMartillo,RadioMartillo/100),TEXT("ATURDIMIENTO   ·   0,9 s"),
			 TEXT("Cae sobre el enemigo de la mira. El golpe daña y aturde a los que estén cerca."),
			 TEXT("Mantén el salto para subir flotando y cae encima del grupo. Comparte recarga con Tiro de escoria.")},
			{TEXT("B_Calor"),TEXT("Calor"),TEXT("Aguantar lo vuelve más fuerte."),TEXT("Siempre"),
			 TEXT("+30 %   /   +60 %"),TEXT("CON 40 Y 80 DE CALOR"),
			 TEXT("Recibir, bloquear y acertar golpes sube el Calor, y el Calor sube todo su daño. Baja si pasa 5 s sin pelear. Tiene 180 de vida y camina más despacio que los demás."),
			 TEXT("Mira la tira bajo tu vida y las grietas de la armadura.")}
			};
		}
		if(Quien==4)
		{
			using namespace GiroJE;
			return {
			{TEXT("G_Redoble"),TEXT("Redoble"),TEXT("Cada golpe suelta un rayo."),TEXT("Libre"),
			 FString::Printf(TEXT("%.0f + %.0f×2 + %.0f×2 + %.0f"),Combo[0].Toque[0].Dano,Combo[1].Toque[0].Dano,Combo[2].Toque[0].Dano,Combo[3].Toque[0].Dano),TEXT("ATURDIMIENTO   ·   0,7 s"),
			 TEXT("Estocada baja, giro, tirabuzón y voltereta: avanza con cada golpe y el rayo alcanza al enemigo de la mira hasta a 4,8 m. El cuarto salta a dos enemigos más y los aturde."),
			 TEXT("Corre antes de pegar. Cada carga sube el daño de todos tus golpes.")},
			{TEXT("G_Lanza"),TEXT("Punta de lanza"),TEXT("Une las dagas y atraviesa la fila."),FString::Printf(TEXT("%.0f s"),RecargaLanza),
			 FString::Printf(TEXT("%.0f – %.0f   /   %.0f m"),DanoLanza,DanoLanza+Cargas*LanzaPorCarga,LargoLanza/100),TEXT("HASTA 5 ENEMIGOS"),
			 TEXT("En tierra. Se lanza hacia la mira y golpea a cada enemigo que cruza. Gasta todas las cargas y cada una suma daño. Nada te golpea mientras cruzas."),
			 TEXT("Guárdala para cuando tengas las seis cargas y los rivales formen una fila.")},
			{TEXT("G_Imagen"),TEXT("Imagen"),TEXT("Deja un doble de relámpago."),FString::Printf(TEXT("%.0f s"),RecargaImagen),
			 FString::Printf(TEXT("%.0f   /   %.1f m"),DanoImagen,RadioImagen/100),TEXT("SEÑUELO   ·   2,5 s"),
			 TEXT("Los enemigos que te perseguían van hacia el doble. A los 2,5 s estalla, daña a los que estén cerca y los aturde."),
			 TEXT("Déjala en medio del grupo y sal con un quiebro.")},
			{TEXT("G_Quiebro"),TEXT("Doble quiebro"),TEXT("Dos esquivas seguidas."),TEXT("1,5 s"),
			 TEXT("2 usos   /   3,8 m"),TEXT("INVULNERABILIDAD"),
			 TEXT("En tierra. Se desliza en la dirección de marcha tan rápido que solo se ve el rayo. Puedes usarlo dos veces seguidas y cada uso se repone solo."),
			 TEXT("El primero te saca del golpe y el segundo te devuelve a la espalda del rival.")},
			{TEXT("G_Fondo"),TEXT("A fondo"),TEXT("Corre al máximo y llena la carga."),FString::Printf(TEXT("%.0f s"),RecargaFondo),
			 JE_FORMATO("%.0f por roce   /   %.1f m/s", "%.0f per touch   /   %.1f m/s",DanoFondo,VelFondo/100),TEXT("VELOCIDAD   ·   4 s"),
			 TEXT("Durante 4 s corre a 13,5 m/s con las seis cargas y el relámpago dorado. Atraviesa a los enemigos y les da una descarga."),
			 TEXT("Úsala para cruzar la mina o en plena pelea: puedes golpear, quebrar y usar todo lo demás.")},
			{TEXT("G_Vortice"),TEXT("Vórtice"),TEXT("Corre en círculo alrededor de un enemigo."),FString::Printf(TEXT("%.0f s"),RecargaVortice),
			 JE_FORMATO("%.0f por pulso   /   %.0f", "%.0f per pulse   /   %.0f",PulsoVortice,DanoVortice),TEXT("ATRACCIÓN   ·   7 m"),
			 TEXT("Rodea al enemigo de la mira durante 1,6 s, lo levanta y arrastra a los demás hacia el centro. Al final cae un rayo que daña y aturde a todos. Los jefes no se levantan."),
			 TEXT("Junta al grupo para tu equipo. Nada te golpea mientras giras.")},
			{TEXT("G_Taladro"),TEXT("Taladro"),TEXT("En el aire · cae girando."),FString::Printf(TEXT("%.0f s"),RecargaTaladro),
			 FString::Printf(TEXT("%.0f   /   %.1f m"),DanoTaladro,RadioTaladro/100),TEXT("ATURDIMIENTO   ·   0,9 s"),
			 TEXT("Une las dagas y cae como un taladro sobre el enemigo de la mira. El golpe daña y aturde a los que estén cerca."),
			 TEXT("Salta desde una pasarela para abrir la pelea. Comparte recarga con Punta de lanza.")},
			{TEXT("G_Rebufo"),TEXT("Carga de tormenta"),TEXT("Correr te da hasta seis cargas."),TEXT("Siempre"),
			 JE_FORMATO("+%.0f %% por carga", "+%.0f%% per charge",100*PorCarga),TEXT("HASTA   +30 %"),
			 TEXT("Ganas cargas al correr y las pierdes poco a poco si pasas 3 s sin correr. Cada una sube el daño de tus ataques."),
			 TEXT("Mira los rayos de su cuerpo: cuantos más, más carga. Con las seis, usa Punta de lanza.")}
			};
		}
		using namespace Tempestad;
		if(Quien==1) return {
			{TEXT("U_Arco"),TEXT("Flecha umbral"),TEXT("Tensa y suelta para disparar."),TEXT("Libre"),
			 TEXT("32 – 90   /   62 m"),TEXT("CARGA   ·   0,72 s"),
			 TEXT("Mantén el disparo para aumentar el daño y la velocidad. El elemento queda fijado al soltar la cuerda."),
			 TEXT("Usa rayo contra grupos y fuego contra un enemigo aislado. Puedes alternar mientras tensas.")},
			{TEXT("U_Daga"),TEXT("Colmillo"),TEXT("En tierra · doble daño por detrás."),TEXT("Libre"),
			 JE_FORMATO("%.0f   /   %.0f por detrás", "%.0f   /   %.0f from behind",Daga,2*Daga),TEXT("SANGRADO   ·   3 s"),
			 JE_FORMATO("Ataca a 1,06 m del cuerpo del rival. En su arco trasero de 120° también pierde %.0f de vida cada 0,5 s. Los cortes renuevan la duración.", "Strike within 1.06 m of the target. Hitting its rear 120° arc also deals %.0f damage every 0.5 s. Further cuts refresh the bleed.",Sangrado),
			 TEXT("Ocúltate con la bomba y busca la espalda. Puedes apuñalar mientras cargas un objeto ligero.")},
			{TEXT("U_Guardia"),TEXT("Bomba de humo"),TEXT("Rompe la persecución al detonar."),TEXT("8 s"),
			 TEXT("2 s   /   oculto"),TEXT("INVISIBILIDAD"),
			 TEXT("Arroja un frasco a tus pies. El velo comienza al estallar el humo, medio segundo después de pulsar. Los enemigos pierden tu rastro."),
			 TEXT("Sigues recibiendo daño de proyectiles en vuelo y zonas peligrosas. Sal de la línea de fuego.")},
			{TEXT("U_Carcaj"),TEXT("Carcaj elemental"),TEXT("Alterna entre rayo y fuego."),TEXT("Libre"),
			 JE_FORMATO("%d saltos   /   %.0f%%", "%d jumps   /   %.0f%%",Saltos,100*Fraccion),TEXT("RAYO   +   FUEGO"),
			 JE_FORMATO("Cada rayo salta hasta 6,5 m al rival visible más cercano sin repetir blanco. El fuego causa %.0f de daño cada 0,5 s durante 3 s.", "Lightning jumps up to 6.5 m to the nearest visible enemy without hitting anyone twice. Fire deals %.0f damage every 0.5 s for 3 s.",Quemadura),
			 TEXT("La flecha cambia de color. El fuego renueva la quemadura del mismo rival.")},
			{TEXT("U_Paso"),TEXT("Salto umbral"),TEXT("Teletransporte y daga aturdidora."),TEXT("5 s"),
			 JE_FORMATO("%.0f daño   /   %.0f m", "%.0f damage   /   %.0f m",DanoPaso,Paso/100),TEXT("ATURDIMIENTO   ·   1,5 s"),
			 TEXT("Avanza en la dirección de la cámara o mantén retroceso para saltar hacia atrás. Una daga sale del punto de partida hacia la mira y viaja hasta 30 m."),
			 TEXT("El salto se acorta ante muros y precipicios. Durante 0,3 s eres invulnerable.")},
			{TEXT("U_Corona"),TEXT("Cielo roto"),TEXT("Lluvia de dagas con aura violeta."),FString::Printf(TEXT("%.0f s"),RecargaLluvia),
			 FString::Printf(TEXT("%d × %.0f   /   27 m"),Hojas,DanoLluvia),TEXT("SANGRADO   ·   3 s"),
			 JE_FORMATO("Seis dagas siguen al blanco hasta caer. Cada acierto renueva el sangrado de %.0f de daño cada 0,5 s. Comparte el efecto con Colmillo.", "Six daggers track their target until they fall. Each hit refreshes a bleed for %.0f damage every 0.5 s, shared with Fang.",Sangrado),
			 TEXT("Aturde primero con Salto umbral para mantener al rival debajo de la lluvia.")},
			{TEXT("U_Picada"),TEXT("Cénit"),TEXT("En el aire · dispara al soltar."),TEXT("6 s"),
			 TEXT("125 máx.   /   52 m"),TEXT("EXPLOSIÓN   ·   3,2 m"),
			 TEXT("Quedas suspendido hasta 5 s. Suelta para disparar o espera al límite. El daño disminuye hacia el borde de la explosión y la cobertura lo bloquea."),
			 TEXT("Apunta a los pies del grupo. Esta flecha explosiva es independiente del elemento de tu carcaj.")},
			{TEXT("U_Rodar"),TEXT("Blink"),TEXT("En el aire · salta otra vez."),TEXT("2,2 s"),
			 TEXT("2 usos   /   5,25 m"),TEXT("SUSTITUYE AL DOBLE SALTO"),
			 TEXT("Te teletransportas hacia donde te mueves, o hacia arriba si no te mueves. La mira lo sube hasta 5,25 m o lo baja hasta 2,5 m. Corta la caída."),
			 TEXT("Los dos usos vuelven a la vez 2,2 s después del último. Un obstáculo te detiene antes.")}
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
			 TEXT("Con un enemigo en la mira buscas una salida a su espalda o en un flanco y golpeas al aparecer. Sin blanco te desplazas hasta 6 m. En los dos casos nada te golpea durante 0,3 s."),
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
	const int32 Equipado=K ? K->IdPersonaje() : 0;
	const int32 Quien=VistaPersonaje==INDEX_NONE ? Equipado : VistaPersonaje;
	const bool Arco=Quien==1;
	static const FLinearColor Tintas[]={EstiloUI::Ambar,FLinearColor(.79f,.56f,1),FLinearColor(.22f,.92f,.82f),FLinearColor(1.f,.42f,.14f),FLinearColor(.36f,.70f,1.f)};
	const FLinearColor Tinta=Tintas[Quien];
	const FLinearColor Fondo=Quien==3 ? FLinearColor(.17f,.034f,.012f,.97f) : Quien==4 ? FLinearColor(.018f,.052f,.165f,.97f) : Quien==2 ? FLinearColor(.010f,.105f,.098f,.97f) : Arco ? FLinearColor(.087f,.042f,.16f,.97f) : FLinearColor(.145f,.065f,.023f,.97f);
	const FLinearColor Reposo(.006f,.011f,.022f,.45f);
	const FLinearColor Panel(.004f,.009f,.023f,.90f);
	const auto Datos=FichasJE(Quien);
	auto Cabecera=SNew(SHorizontalBox);
	static const TCHAR* Nombres[]={TEXT("FILO"),TEXT("ARCHER"),TEXT("VADO"),TEXT("BRASA"),TEXT("GIRO")};
	static const TCHAR* Oficios[]={TEXT("RONIN"),TEXT("UMBRAL"),TEXT("NIEBLA"),TEXT("HORNO"),TEXT("TORMENTA")};
	static constexpr int32 Elegibles[]={0,1,2,3,4};
	for(const int32 I:Elegibles)
	{
		const bool Vista=Quien==I;
		const FLinearColor Color=Tintas[I];
		auto Tab=SNew(SButton).ButtonStyle(&EstiloLimpio).ContentPadding(0)
			.OnClicked_Lambda([this,I](){
				if(VistaPersonaje==I) return FReply::Handled();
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
			[SNew(SBorder).BorderImage(EstiloUI::Redondo()).BorderBackgroundColor(Vista ? Fondo:Reposo).Padding(4,4,7,4)
			[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)[SNew(SBox).WidthOverride(42).HeightOverride(42)[SNew(SRostroJE,I)]]
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)[EstiloUI::Texto(Nombres[I],16,Color)]]
				+ SVerticalBox::Slot().AutoHeight()[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)[EstiloUI::Texto(Oficios[I],11,EstiloUI::Suave)]]]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)[EstiloUI::Texto(Equipado==I ? TEXT("◆"):TEXT(""),9,Color)]
			]]);
		Cabecera->AddSlot().FillWidth(1).Padding(I ? 3 : 0,0,I<4 ? 3 : 0,0)[Tab];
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
		if(I==7 && Quien<2)
		{
			Tecla=TeclasDeAccionJE(PC,UMovimientoFilo::CargarAccionBase(TEXT("IA_Jump")),false);
			if(Tecla.FindChar('/',Separador)) Tecla=Tecla.Left(Separador).TrimEnd();
		}
		if(Quien>=2 && I==7) Tecla=IdiomaJE::Tr(TEXT("Pasiva"));
		else if(I>=6) Tecla=IdiomaJE::Tr(TEXT("Aire  "))+Tecla;
		auto Inspeccionar=[I,F,Detalle,Actual,Tinta,Fondo](){
			if(*Actual==I) return;
			*Actual=I;
			auto Parrafo=[](const FString& Texto){
				return SNew(STextBlock).Text(IdiomaJE::Texto(Texto)).WrapTextAt(342.f)
					.Font(EstiloUI::Letra(15,false)).ColorAndOpacity(EstiloUI::Claro).LineHeightPercentage(1.15f);
			};
			Detalle->SetContent(SNew(SBorder).BorderImage(EstiloUI::Redondo()).BorderBackgroundColor(FLinearColor(.004f,.009f,.023f,.92f)).Padding(24,24)
				[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[SNew(SEmblemaJE,F.Icono)]
					+ SHorizontalBox::Slot().FillWidth(1).Padding(15,0).VAlign(VAlign_Center)[SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[EstiloUI::Texto(JE_FORMATO("HABILIDAD   /   %02d", "ABILITY   /   %02d",I+1),12,Tinta)]
						+ SVerticalBox::Slot().AutoHeight()[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)[EstiloUI::Texto(F.Nombre,20,EstiloUI::Claro)]]]]
				+ SVerticalBox::Slot().AutoHeight().Padding(0,17,0,7)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)[EstiloUI::Texto(F.Potencia,21,EstiloUI::Ambar)]]
				+ SVerticalBox::Slot().AutoHeight().Padding(0,0,0,7)[EstiloUI::Texto(F.Efecto,13,Tinta)]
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
				return W && W->HasKeyboardFocus() ? EstiloUI::Ambar : *Actual==I ? Tinta : FLinearColor(.009f,.015f,.032f,.36f);
			})
			[SNew(SBorder).BorderImage(EstiloUI::Redondo()).Padding(9,Datos.Num()>7 ? 5 : 9)
				.BorderBackgroundColor_Lambda([I,Actual,Fondo,Reposo](){return *Actual==I ? Fondo : Reposo;})
				[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(Datos.Num()>7 ? 47 : 53).HeightOverride(Datos.Num()>7 ? 47 : 53)[SNew(SEmblemaJE,F.Icono)]]
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(13,0,4,0)[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[EstiloUI::Texto(F.Nombre,16,Tinta)]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4,0,12,0)[EstiloUI::Texto(F.Recarga,12,EstiloUI::Suave)]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).Padding(7,3).BorderBackgroundColor(FLinearColor(.044f,.067f,.107f))[EstiloUI::Texto(Tecla,12,EstiloUI::Claro)]]]
				+ SVerticalBox::Slot().AutoHeight().Padding(0,3,0,0)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)[EstiloUI::Texto(F.Uso,14,EstiloUI::Claro,false)]]]
			]]);
		Lista->AddSlot().AutoHeight().Padding(0,3)[Fila];
	}

	const bool Cambiar=Quien!=Equipado;
	const bool EnRed=K && K->GetWorld()->GetNetMode()!=NM_Standalone;
	const FString Etiqueta=EnRed || !Cambiar ? TEXT("LISTO") : Quien==3 ? TEXT("Elegir Brasa") : Quien==4 ? TEXT("Elegir Giro") : Quien==2 ? TEXT("Elegir Vado") : Arco? TEXT("Elegir Archer"):TEXT("Elegir Filo");
	auto Accion=SNew(SButton).ButtonStyle(&EstiloLimpio).ContentPadding(0)
		.OnClicked_Lambda([this,Quien,Cambiar,EnRed](){
			if(!Interfaz.IsValid()) return FReply::Handled();
			Interfaz->Sonar(TEXT("Confirmar"));
			if(!Cambiar || EnRed) Interfaz->PedirJugar();
			else
			{
				auto* KitActual=Interfaz->Kit();
				AvisoPersonaje=KitActual && KitActual->ElegirPersonaje(Quien) ? TEXT("") : TEXT("Suelta la carga y termina tu acción.");
				Mostrar(EPantallaMenu::Personajes);
			}
			return FReply::Handled();
		});
	TWeakPtr<SButton> Listo=Accion;
	Accion->SetContent(SNew(SBox).WidthOverride(298).HeightOverride(57)
		[SNew(SBorder).BorderImage(EstiloUI::Redondo()).HAlign(HAlign_Center).VAlign(VAlign_Center)
			.BorderBackgroundColor_Lambda([Tinta,Listo](){
				auto B=Listo.Pin();
				return B && (B->IsHovered() || B->HasKeyboardFocus()) ? EstiloUI::Claro : Tinta;
			})
			[SNew(STextBlock).Text(IdiomaJE::Texto(Etiqueta)).Font(EstiloUI::Titular(20,120)).ColorAndOpacity(EstiloUI::Oscuro)]]);
	auto Izquierda=SNew(SBorder).BorderImage(EstiloUI::Redondo()).BorderBackgroundColor(Panel).Padding(18,18)
		[SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0,0,0,16)[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1)[EstiloUI::Texto(TEXT("PERSONAJES"),17,EstiloUI::Claro)]
				+ SHorizontalBox::Slot().AutoWidth()[EstiloUI::Texto(FString::Printf(TEXT("%02d   /   05"),Quien+1),13,Tinta)]]
			+ SVerticalBox::Slot().AutoHeight()[Cabecera]
			+ SVerticalBox::Slot().AutoHeight().Padding(0,20,0,5)[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1)[EstiloUI::Texto(TEXT("HABILIDADES"),15,Tinta)]
				+ SHorizontalBox::Slot().AutoWidth()[EstiloUI::Texto(Quien==3?TEXT("RESISTENCIA"):Quien==4?TEXT("VELOCIDAD"):Quien==2?TEXT("CONTROL"):Arco?TEXT("DISTANCIA"):TEXT("CUERPO A CUERPO"),12,EstiloUI::Suave)]]
			+ SVerticalBox::Slot().AutoHeight()[Lista]];
	auto Derecha=SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(4)[SNew(SBorder).BorderImage(EstiloUI::Blanco()).BorderBackgroundColor(Tinta)]]
		+ SVerticalBox::Slot().AutoHeight()[Detalle]
		+ SVerticalBox::Slot().AutoHeight()[SNew(SBorder).BorderImage(EstiloUI::RedondoChico()).BorderBackgroundColor(Fondo).Padding(20,12)
			[EstiloUI::Texto(TEXT("DAÑO Y RECARGA BASE   ·   SIN EQUIPO"),12,Tinta)]];
	return SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
		[SNew(SBox).WidthOverride(1600.f).HeightOverride(900.f).Clipping(EWidgetClipping::ClipToBounds)
		[SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SEscenarioJE,K,Quien)]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(26,37,0,0)[SNew(SBox).WidthOverride(488)[Izquierda]]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0,104,26,0)[SNew(SBox).WidthOverride(390)[Derecha]]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(64,0,0,22)
			[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,12)
					[EstiloUI::Texto(EnRed && Cambiar ? FString(TEXT("Vista previa · rol de red fijo")) : AvisoPersonaje.IsEmpty()?FString(TEXT("Arrastra para girar")):AvisoPersonaje,14,EstiloUI::Claro)]
				+ SVerticalBox::Slot().AutoHeight()[Accion]]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(26,0,0,22)
				[Boton(TEXT("Volver"),[this](){Volver();})]]];
}
