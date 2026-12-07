#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "OWDVehiclePawn.h"
#include "OWDInteractionInterface.h"
#include "OWDTimeAndWeatherSubsystem.h"
#include "OWDHUDWidget.generated.h"

/**
 * Base UMG HUD Widget for OpenWorldDrive.
 * Subclass in Blueprint (WBP_MainHUD) to bind speedometer/tachometer, minimap,
 * interaction prompts, zone banners, and clock/weather indicators.
 */
UCLASS(Abstract, Blueprintable)
class OPENWORLDDRIVE_API UOWDHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintImplementableEvent, Category = "OWD|HUD")
	void OnVehicleTelemetryUpdated(const FOWDVehicleTelemetry& Telemetry);

	UFUNCTION(BlueprintImplementableEvent, Category = "OWD|HUD")
	void OnOnFootStateUpdated(float StaminaNormalized, bool bInVehicle);

	UFUNCTION(BlueprintImplementableEvent, Category = "OWD|HUD")
	void OnInteractionPromptUpdated(AActor* TargetActor, const TArray<FOWDInteractionOption>& Options);

	UFUNCTION(BlueprintImplementableEvent, Category = "OWD|HUD")
	void OnEnvironmentUpdated(float TimeOfDayHours, EOWDWeatherType Weather);

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
};
