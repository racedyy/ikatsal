#include "OWDPlayerController.h"
#include "OWDCharacter.h"
#include "OWDVehiclePawn.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"

void AOWDPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (Cast<AOWDVehiclePawn>(InPawn))
	{
		SwitchInputContext(EOWDInputModeContext::Driving);
	}
	else if (Cast<AOWDCharacter>(InPawn))
	{
		SwitchInputContext(EOWDInputModeContext::OnFoot);
	}
}

void AOWDPlayerController::SwitchInputContext(EOWDInputModeContext NewContext)
{
	ActiveContext = NewContext;

	ULocalPlayer* LP = GetLocalPlayer();
	if (!LP)
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	if (!InputSubsystem)
	{
		return;
	}

	InputSubsystem->ClearAllMappings();

	UInputMappingContext* TargetIMC = nullptr;
	bool bShowCursor = false;

	switch (NewContext)
	{
	case EOWDInputModeContext::OnFoot:
		TargetIMC = IMC_OnFoot;
		break;
	case EOWDInputModeContext::Driving:
		TargetIMC = IMC_Driving;
		break;
	case EOWDInputModeContext::Garage:
		TargetIMC = IMC_Garage;
		bShowCursor = true;
		break;
	case EOWDInputModeContext::CharacterCreator:
		TargetIMC = IMC_CharacterCreator;
		bShowCursor = true;
		break;
	case EOWDInputModeContext::MenuUI:
		TargetIMC = IMC_MenuUI;
		bShowCursor = true;
		break;
	}

	if (TargetIMC)
	{
		InputSubsystem->AddMappingContext(TargetIMC, 0);
	}

	bShowMouseCursor = bShowCursor;
	if (bShowCursor)
	{
		FInputModeGameAndUI Mode;
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(Mode);
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
	}
}
