// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "JeanErickCharacter.h"
#include "KitFilo.h"
#include "Brasa.h"
#include "MovimientoFilo.h"
#include "CarretillaJE.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "JeanErick.h"
#include "InterfazJE.h"
#include "RedVeta.h"

AJeanErickCharacter::AJeanErickCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void AJeanErickCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AJeanErickCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AJeanErickCharacter::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AJeanErickCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AJeanErickCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AJeanErickCharacter::Look);
	}
	else
	{
		UE_LOG(LogJeanErick, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AJeanErickCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void AJeanErickCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AJeanErickCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		if(auto* K=FindComponentByClass<UKitFilo>(); K && K->VagonGuiado.IsValid() &&
			K->VagonGuiado->Guiar(this,Right,Forward)) return;
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AJeanErickCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw * FOpcionesJE::Get().Sensibilidad);
		AddControllerPitchInput(Pitch * FOpcionesJE::Get().Sensibilidad * (FOpcionesJE::Get().bInvertirY ? -1.f : 1.f));
	}
}

void AJeanErickCharacter::DoJumpStart()
{
	// Un toque antes del aterrizaje se consume una sola vez si se agotó el doble salto.
	// Archer cambia el doble salto por el Blink: sin cargas, el toque también se guarda para el aterrizaje.
	const auto* Kit=FindComponentByClass<UKitFilo>();
	const bool SinAire=Kit && Kit->EsArcher() ? !Kit->PuedeBlink() && !CanJumpWhileFalling() : JumpCurrentCount>=JumpMaxCount;
	if (GetCharacterMovement()->IsFalling() && SinAire)
	{
		SaltoPendienteHasta = GetWorld()->GetTimeSeconds()+0.12;
		return;
	}
	SaltoPendienteHasta=-1;
	SoltarSalto=false;
	Jump();
}

void AJeanErickCharacter::DoJumpEnd()
{
	// Brasa sube al menos un instante aunque sea un toque. Lo corta CheckJumpInput.
	if (const auto* Kit=FindComponentByClass<UKitFilo>(); Kit && Kit->EsBrasa() && bPressedJump && JumpKeyHoldTime<BrasaJE::SaltoMinimo)
	{
		SoltarSalto=true;
		return;
	}
	// signal the character to stop jumping
	StopJumping();
}

bool AJeanErickCharacter::CanJumpWhileFalling() const
{
	return Super::CanJumpWhileFalling() || (JumpCurrentCount==0 && GetWorld() && GetWorld()->GetTimeSeconds()<=GraciaHasta);
}

void AJeanErickCharacter::OnMovementModeChanged(EMovementMode Anterior,uint8 Personalizado)
{
	Super::OnMovementModeChanged(Anterior,Personalizado);
	if (!GetWorld()) return;
	GraciaHasta=Anterior==MOVE_Walking && GetCharacterMovement()->IsFalling() && GetVelocity().Z<=0
		? GetWorld()->GetTimeSeconds()+0.10 : -1.0;
	if (GetCharacterMovement()->MovementMode==MOVE_None) SaltoPendienteHasta=-1;
}

void AJeanErickCharacter::TeleportSucceeded(bool Ensayo)
{
	Super::TeleportSucceeded(Ensayo);
	// En patrulla, los pasos que el invitado dio antes del traslado no deben devolverlo a donde estaba.
	if (Ensayo || !HasAuthority()) return;
	if (const auto* Kit=FindComponentByClass<UKitFilo>(); Kit && Kit->Explorador.IsValid()) Kit->Explorador->Trasladado();
}

void AJeanErickCharacter::CheckJumpInput(float Dt)
{
	if (const auto* Kit=FindComponentByClass<UKitFilo>(); Kit && Kit->bEmpujaCarga)
	{
		StopJumping();
		SaltoPendienteHasta=-1;
		return;
	}
	if (SaltoPendienteHasta>=0 && GetCharacterMovement()->IsMovingOnGround())
	{
		if (GetWorld()->GetTimeSeconds()<=SaltoPendienteHasta && !UInterfazJE::HayMenu(this)) Jump();
		SaltoPendienteHasta=-1;
	}
	if (bPressedJump && GetCharacterMovement()->IsFalling())
		if (auto* Kit=FindComponentByClass<UKitFilo>(); Kit && Kit->EsArcher() &&
			!(JumpCurrentCount==0 && GetWorld()->GetTimeSeconds()<=GraciaHasta))
		{
			// Al repetir pasos por una corrección de red el Blink ya está en la posición del servidor.
			if (!bClientUpdating) Kit->Blink();
			return;
		}
	if (SoltarSalto && !bClientUpdating && (!bPressedJump || JumpKeyHoldTime>=BrasaJE::SaltoMinimo))
	{
		SoltarSalto=false;
		StopJumping();
	}
	// El impulso de Brasa sale solo del tiempo que lleva pulsado: el servidor y las correcciones repiten el mismo.
	if (bPressedJump)
		if (const auto* Kit=FindComponentByClass<UKitFilo>(); Kit && Kit->EsBrasa())
			if (const auto* Mov=FindComponentByClass<UMovimientoFilo>())
				GetCharacterMovement()->JumpZVelocity=(BrasaJE::SaltoBase+BrasaJE::SaltoCrece*JumpKeyHoldTime)*Mov->ImpulsoSalto;
	Super::CheckJumpInput(Dt);
}
