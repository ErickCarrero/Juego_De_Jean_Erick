#include "MandoJE.h"
#include "IdiomaJE.h"
#include "MovimientoFilo.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
	TWeakObjectPtr<const APlayerController> ConMando;

	bool Libre(const APlayerController* PC, const FKey& Boton)
	{
		const APawn* P=PC->GetPawn();
		const auto* Mov=P ? P->FindComponentByClass<UMovimientoFilo>() : nullptr;
		return !Mov || !Mov->UsaBoton(Boton);
	}
}

void MandoJE::Mirar(const APlayerController* PC)
{
	if(!PC) return;
	static const FKey Botones[]={EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_FaceButton_Right,EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_FaceButton_Top,
		EKeys::Gamepad_LeftShoulder,EKeys::Gamepad_RightShoulder,EKeys::Gamepad_LeftTrigger,EKeys::Gamepad_RightTrigger,
		EKeys::Gamepad_LeftThumbstick,EKeys::Gamepad_RightThumbstick,EKeys::Gamepad_Special_Left,EKeys::Gamepad_Special_Right,
		EKeys::Gamepad_DPad_Up,EKeys::Gamepad_DPad_Down,EKeys::Gamepad_DPad_Left,EKeys::Gamepad_DPad_Right};
	static const FKey Palancas[]={EKeys::Gamepad_LeftX,EKeys::Gamepad_LeftY,EKeys::Gamepad_RightX,EKeys::Gamepad_RightY};
	static const FKey Teclas[]={EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::E,EKeys::G,EKeys::Y,EKeys::H,EKeys::F,EKeys::Q,EKeys::C,EKeys::R,
		EKeys::SpaceBar,EKeys::Tab,EKeys::LeftMouseButton,EKeys::RightMouseButton};
	for(const FKey& K:Teclas) if(PC->WasInputKeyJustPressed(K)) { if(ConMando==PC) ConMando.Reset(); return; }
	for(const FKey& K:Botones) if(PC->WasInputKeyJustPressed(K)) { ConMando=PC; return; }
	for(const FKey& K:Palancas) if(FMath::Abs(PC->GetInputAnalogKeyState(K))>.4f) { ConMando=PC; return; }
}

bool MandoJE::EnUso(const APlayerController* PC) { return PC && ConMando==PC; }

bool MandoJE::Pulso(const APlayerController* PC, const FKey& Tecla, const FKey& Boton)
{
	return PC && (PC->WasInputKeyJustPressed(Tecla) || (PC->WasInputKeyJustPressed(Boton) && Libre(PC,Boton)));
}

bool MandoJE::Abajo(const APlayerController* PC, const FKey& Tecla, const FKey& Boton)
{
	return PC && (PC->IsInputKeyDown(Tecla) || (PC->IsInputKeyDown(Boton) && Libre(PC,Boton)));
}

FString MandoJE::Ayuda(const FString& Texto)
{
	const bool EN=IdiomaJE::Ingles();
	FString T=IdiomaJE::Tr(Texto);
	if(!T.Contains(TEXT("["))) return T;
	const TCHAR* Cambios[][3]={
		{TEXT("[E]"),TEXT("[Cruceta arriba]"),TEXT("[D-pad up]")},
		{TEXT("[G]"),TEXT("[Cruceta abajo]"),TEXT("[D-pad down]")},
		{TEXT("[Y]"),TEXT("[Cruceta derecha]"),TEXT("[D-pad right]")},
		{TEXT("[H]"),TEXT("[Cruceta derecha]"),TEXT("[D-pad right]")},
		{TEXT("[O]"),TEXT("[Cruceta izquierda]"),TEXT("[D-pad left]")},
		{TEXT("[W/S]"),TEXT("[Palanca]"),TEXT("[Stick]")},
		{TEXT("[W]"),TEXT("[Palanca adelante]"),TEXT("[Stick up]")},
		{TEXT("[S]"),TEXT("[Palanca atrás]"),TEXT("[Stick down]")},
		{TEXT("Mantén A/D sin W/S"),TEXT("Mantén la palanca a un lado"),TEXT("")},
		{TEXT("Hold A/D without W/S"),TEXT(""),TEXT("Hold the stick sideways")}};
	for(const auto& C:Cambios) T.ReplaceInline(C[0],C[EN?2:1],ESearchCase::CaseSensitive);
	return T;
}
