#include "DificultadJE.h"

#include "../IdiomaJE.h"
#include "../InterfazJE.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> ForzadaJE(TEXT("je.Dificultad"),-1,TEXT("-1 la elegida en el menu, 0 Tranquila, 1 Normal, 2 Dura (PROVISIONAL)"));
static int32 SalaJE_Dificultad=-1;

// PROVISIONAL: nombres, frases y numeros.
static const FDificultadJE FilasJE[]={
	{TEXT("Tranquila"),TEXT("Easy"),
		TEXT("Criaturas más débiles y lentas. Para conocer la mina."),TEXT("Weaker, slower creatures. Good for learning the mine."),
		FLinearColor(.25f,.8f,.42f),
		//vida dano  aviso pausa  resp. tiro  punt. vida/n dano/n olas
		.8f,  .7f,  1.25f,1.3f,  1.6f, .85f, .5f,  .07f,  .03f,  36.f,22.f},
	{TEXT("Normal"),TEXT("Normal"),
		TEXT("La experiencia pensada para una expedición."),TEXT("The expedition as intended."),
		FLinearColor(1.f,.62f,.16f),
		1.f,  1.f,  1.f,  1.f,   1.1f, 1.f,  1.f,  .09f,  .04f,  30.f,17.f},
	// Cerca de como se jugaba antes del 27 de diciembre de 2026.
	{TEXT("Dura"),TEXT("Hard"),
		TEXT("Criaturas resistentes, con buena puntería y casi sin descanso."),TEXT("Tough creatures with sharp aim and almost no breaks."),
		FLinearColor(.95f,.2f,.16f),
		1.45f,1.4f, .7f,  .4f,   0.f,  1.4f, 2.8f, .12f,  .055f, 23.f,12.f}};

int32 DificultadJE::Total() { return UE_ARRAY_COUNT(FilasJE); }
const FDificultadJE& DificultadJE::Fila(int32 I) { return FilasJE[FMath::Clamp(I,0,Total()-1)]; }
FString DificultadJE::Nombre(int32 I) { return IdiomaJE::Ingles()?Fila(I).EN:Fila(I).ES; }
int32 DificultadJE::Elegida() { return FMath::Clamp(FOpcionesJE::Get().Dificultad,0,Total()-1); }

int32 DificultadJE::Indice()
{
	const int32 F=ForzadaJE.GetValueOnGameThread();
	return FMath::Clamp(F>=0?F:SalaJE_Dificultad>=0?SalaJE_Dificultad:Elegida(),0,Total()-1);
}

const FDificultadJE& DificultadJE::Actual() { return FilasJE[Indice()]; }

void DificultadJE::Elegir(int32 I)
{
	FOpcionesJE::Get().Dificultad=FMath::Clamp(I,0,Total()-1);
	FOpcionesJE::Get().Guardar();
	UE_LOG(LogTemp,Display,TEXT("DIFICULTAD elegida=%d en_uso=%d"),Elegida(),Indice());
}

void DificultadJE::FijarSala(int32 I)
{
	SalaJE_Dificultad=I<0?-1:FMath::Min(I,Total()-1);
	if(I>=0) UE_LOG(LogTemp,Display,TEXT("DIFICULTAD sala=%d en_uso=%d"),SalaJE_Dificultad,Indice());
}
