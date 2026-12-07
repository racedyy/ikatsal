#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "OWDTimeAndWeatherSubsystem.generated.h"

class UMaterialParameterCollection;

UENUM(BlueprintType)
enum class EOWDWeatherType : uint8
{
	Clear,
	Overcast,
	Rain,
	Fog,
	Storm
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOWDOnWeatherChanged, EOWDWeatherType, NewWeather, float, RoadWetness);

/**
 * Dynamic 24h Day/Night cycle and Weather subsystem.
 * Drives sun rotation, road wetness & puddles, wind intensity for foliage,
 * atmospheric fog, and live vehicle tire grip multipliers.
 */
UCLASS()
class OWDWORLD_API UOWDTimeAndWeatherSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	UFUNCTION(BlueprintCallable, Category = "OWD|Environment")
	void SetTimeOfDay(float Hours24);

	UFUNCTION(BlueprintPure, Category = "OWD|Environment")
	float GetTimeOfDay() const { return TimeOfDayHours; }

	UFUNCTION(BlueprintPure, Category = "OWD|Environment")
	FRotator GetSunRotation() const;

	UFUNCTION(BlueprintCallable, Category = "OWD|Environment")
	void SetWeather(EOWDWeatherType NewWeather, float TransitionSeconds = 15.0f);

	UFUNCTION(BlueprintPure, Category = "OWD|Environment")
	EOWDWeatherType GetCurrentWeather() const { return CurrentWeather; }

	UFUNCTION(BlueprintPure, Category = "OWD|Environment")
	float GetRoadWetness() const { return RoadWetness; }

	UFUNCTION(BlueprintPure, Category = "OWD|Environment")
	float GetWindIntensity() const { return WindIntensity; }

	UFUNCTION(BlueprintPure, Category = "OWD|Environment")
	float GetVehicleGripMultiplier() const;

	UFUNCTION(BlueprintCallable, Category = "OWD|Environment")
	void SetEnvironmentMPC(UMaterialParameterCollection* InMPC) { EnvironmentMPC = InMPC; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OWD|Environment")
	float TimeScaleGameMinutesPerRealSecond = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OWD|Environment")
	bool bPauseTimeProgression = false;

	UPROPERTY(BlueprintAssignable, Category = "OWD|Environment")
	FOWDOnWeatherChanged OnWeatherChanged;

private:
	void PushToMaterialParameterCollection();
	void PushGripToActiveVehicles();

	float TimeOfDayHours = 10.5f;
	EOWDWeatherType CurrentWeather = EOWDWeatherType::Clear;
	float RoadWetness = 0.0f;
	float TargetRoadWetness = 0.0f;
	float WindIntensity = 0.15f;
	float TargetWindIntensity = 0.15f;
	float FogDensity = 0.02f;
	float TargetFogDensity = 0.02f;
	float WeatherInterpRate = 0.1f;
	float VehicleGripSyncTimer = 0.0f;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialParameterCollection> EnvironmentMPC;
};
