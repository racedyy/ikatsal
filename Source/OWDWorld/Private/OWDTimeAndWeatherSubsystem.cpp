#include "OWDTimeAndWeatherSubsystem.h"
#include "OWDVehiclePawn.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "EngineUtils.h"

TStatId UOWDTimeAndWeatherSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UOWDTimeAndWeatherSubsystem, STATGROUP_Tickables);
}

void UOWDTimeAndWeatherSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bPauseTimeProgression)
	{
		TimeOfDayHours = FMath::Fmod(TimeOfDayHours + (TimeScaleGameMinutesPerRealSecond / 60.0f) * DeltaTime, 24.0f);
		if (TimeOfDayHours < 0.0f)
		{
			TimeOfDayHours += 24.0f;
		}
	}

	RoadWetness = FMath::FInterpTo(RoadWetness, TargetRoadWetness, DeltaTime, WeatherInterpRate);
	WindIntensity = FMath::FInterpTo(WindIntensity, TargetWindIntensity, DeltaTime, WeatherInterpRate);
	FogDensity = FMath::FInterpTo(FogDensity, TargetFogDensity, DeltaTime, WeatherInterpRate);

	PushToMaterialParameterCollection();

	VehicleGripSyncTimer += DeltaTime;
	if (VehicleGripSyncTimer >= 1.0f)
	{
		VehicleGripSyncTimer = 0.0f;
		PushGripToActiveVehicles();
	}
}

void UOWDTimeAndWeatherSubsystem::SetTimeOfDay(float Hours24)
{
	TimeOfDayHours = FMath::Fmod(FMath::Max(0.0f, Hours24), 24.0f);
}

FRotator UOWDTimeAndWeatherSubsystem::GetSunRotation() const
{
	// 6:00 = sunrise (0 deg), 12:00 = zenith (-90 deg pitch), 18:00 = sunset (-180 deg)
	const float Pitch = -((TimeOfDayHours - 6.0f) / 24.0f) * 360.0f;
	return FRotator(Pitch, -35.0f, 0.0f);
}

void UOWDTimeAndWeatherSubsystem::SetWeather(EOWDWeatherType NewWeather, float TransitionSeconds)
{
	CurrentWeather = NewWeather;
	WeatherInterpRate = 1.0f / FMath::Max(1.0f, TransitionSeconds);

	switch (CurrentWeather)
	{
	case EOWDWeatherType::Clear:
		TargetRoadWetness = 0.0f;
		TargetWindIntensity = 0.15f;
		TargetFogDensity = 0.01f;
		break;
	case EOWDWeatherType::Overcast:
		TargetRoadWetness = 0.05f;
		TargetWindIntensity = 0.30f;
		TargetFogDensity = 0.08f;
		break;
	case EOWDWeatherType::Rain:
		TargetRoadWetness = 0.85f;
		TargetWindIntensity = 0.55f;
		TargetFogDensity = 0.20f;
		break;
	case EOWDWeatherType::Fog:
		TargetRoadWetness = 0.20f;
		TargetWindIntensity = 0.10f;
		TargetFogDensity = 0.85f;
		break;
	case EOWDWeatherType::Storm:
		TargetRoadWetness = 1.0f;
		TargetWindIntensity = 1.0f;
		TargetFogDensity = 0.35f;
		break;
	}

	OnWeatherChanged.Broadcast(CurrentWeather, TargetRoadWetness);
}

float UOWDTimeAndWeatherSubsystem::GetVehicleGripMultiplier() const
{
	// Dry asphalt = 1.0, heavy rain/storm puddles = 0.62
	return FMath::Lerp(1.0f, 0.62f, RoadWetness);
}

void UOWDTimeAndWeatherSubsystem::PushToMaterialParameterCollection()
{
	if (!EnvironmentMPC || !GetWorld())
	{
		return;
	}

	UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), EnvironmentMPC, TEXT("RoadWetness"), RoadWetness);
	UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), EnvironmentMPC, TEXT("WindIntensity"), WindIntensity);
	UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), EnvironmentMPC, TEXT("FogDensity"), FogDensity);
	UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), EnvironmentMPC, TEXT("TimeOfDayHours"), TimeOfDayHours);
}

void UOWDTimeAndWeatherSubsystem::PushGripToActiveVehicles()
{
	if (!GetWorld())
	{
		return;
	}

	const float Grip = GetVehicleGripMultiplier();
	for (TActorIterator<AOWDVehiclePawn> It(GetWorld()); It; ++It)
	{
		if (AOWDVehiclePawn* Vehicle = *It)
		{
			Vehicle->SetEnvironmentGripMultiplier(Grip);
		}
	}
}
