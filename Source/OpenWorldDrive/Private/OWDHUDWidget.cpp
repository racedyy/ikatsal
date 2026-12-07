#include "OWDHUDWidget.h"
#include "OWDCharacter.h"
#include "OWDVehiclePawn.h"
#include "GameFramework/PlayerController.h"

void UOWDHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	APlayerController* PC = GetOwningPlayer();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;

	if (const AOWDVehiclePawn* Vehicle = Cast<AOWDVehiclePawn>(Pawn))
	{
		OnVehicleTelemetryUpdated(Vehicle->GetTelemetry());
		OnOnFootStateUpdated(1.0f, true);
	}
	else if (const AOWDCharacter* Char = Cast<AOWDCharacter>(Pawn))
	{
		OnOnFootStateUpdated(Char->GetStaminaNormalized(), false);
	}

	if (UWorld* World = GetWorld())
	{
		if (const UOWDTimeAndWeatherSubsystem* EnvSys = World->GetSubsystem<UOWDTimeAndWeatherSubsystem>())
		{
			OnEnvironmentUpdated(EnvSys->GetTimeOfDay(), EnvSys->GetCurrentWeather());
		}
	}
}
