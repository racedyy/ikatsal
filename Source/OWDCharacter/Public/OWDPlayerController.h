#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "OWDPlayerController.generated.h"

class UInputMappingContext;

UENUM(BlueprintType)
enum class EOWDInputModeContext : uint8
{
	OnFoot,
	Driving,
	Garage,
	CharacterCreator,
	MenuUI
};

/**
 * Player Controller orchestrating seamless Enhanced Input Mapping Context switching
 * across keyboard, mouse, and gamepad for On-Foot, Driving, Garage, and Character Creator modes.
 */
UCLASS()
class OWDCHARACTER_API AOWDPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "OWD|Input")
	void SwitchInputContext(EOWDInputModeContext NewContext);

	UFUNCTION(BlueprintPure, Category = "OWD|Input")
	EOWDInputModeContext GetActiveInputContext() const { return ActiveContext; }

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input|Contexts")
	TObjectPtr<UInputMappingContext> IMC_OnFoot;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input|Contexts")
	TObjectPtr<UInputMappingContext> IMC_Driving;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input|Contexts")
	TObjectPtr<UInputMappingContext> IMC_Garage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input|Contexts")
	TObjectPtr<UInputMappingContext> IMC_CharacterCreator;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input|Contexts")
	TObjectPtr<UInputMappingContext> IMC_MenuUI;

protected:
	virtual void OnPossess(APawn* InPawn) override;

private:
	EOWDInputModeContext ActiveContext = EOWDInputModeContext::OnFoot;
};
