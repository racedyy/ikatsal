#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "OWDActivitySubsystem.generated.h"

class AOWDVehiclePawn;

UENUM(BlueprintType)
enum class EOWDActivityType : uint8
{
	None,
	CircuitRace,
	SprintRace,
	DriftChallenge,
	SpeedTrap
};

USTRUCT(BlueprintType)
struct OWDWORLD_API FOWDActivityResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Activity")
	FName ActivityId = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Activity")
	EOWDActivityType Type = EOWDActivityType::None;

	UPROPERTY(BlueprintReadOnly, Category = "Activity")
	float ElapsedSeconds = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Activity")
	float DriftScore = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Activity")
	float PeakSpeedKmh = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Activity")
	int64 CurrencyReward = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Activity")
	bool bCompleted = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOWDOnActivityStarted, FName, ActivityId, EOWDActivityType, Type);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOWDOnActivityFinished, const FOWDActivityResult&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOWDOnDriftScoreUpdated, float, CurrentComboScore, float, TotalDriftScore, float, DriftMultiplier);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOWDOnCheckpointReached, int32, CheckpointIndex, int32, CurrentLap);

/**
 * Manages open-world driving activities: Circuit/Sprint Races, real-time Drift scoring,
 * and Speed Traps, awarding currency through UOWDSaveSubsystem.
 */
UCLASS()
class OWDWORLD_API UOWDActivitySubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	UFUNCTION(BlueprintCallable, Category = "OWD|Activities")
	bool StartActivity(FName ActivityId, EOWDActivityType Type, AOWDVehiclePawn* Participant, int32 TotalCheckpoints, int32 TotalLaps = 1, int64 BaseReward = 5000);

	UFUNCTION(BlueprintCallable, Category = "OWD|Activities")
	void NotifyCheckpointPassed(int32 CheckpointIndex, AOWDVehiclePawn* Vehicle);

	UFUNCTION(BlueprintCallable, Category = "OWD|Activities")
	void TriggerSpeedTrap(FName TrapId, AOWDVehiclePawn* Vehicle, float TargetSpeedKmh, int64 Reward);

	UFUNCTION(BlueprintCallable, Category = "OWD|Activities")
	void CancelActiveActivity();

	UFUNCTION(BlueprintPure, Category = "OWD|Activities")
	bool IsActivityActive() const { return ActiveType != EOWDActivityType::None; }

	UFUNCTION(BlueprintPure, Category = "OWD|Activities")
	float GetElapsedTime() const { return ElapsedSeconds; }

	UFUNCTION(BlueprintPure, Category = "OWD|Activities")
	float GetTotalDriftScore() const { return TotalDriftScore; }

	UPROPERTY(BlueprintAssignable, Category = "OWD|Activities")
	FOWDOnActivityStarted OnActivityStarted;

	UPROPERTY(BlueprintAssignable, Category = "OWD|Activities")
	FOWDOnActivityFinished OnActivityFinished;

	UPROPERTY(BlueprintAssignable, Category = "OWD|Activities")
	FOWDOnDriftScoreUpdated OnDriftScoreUpdated;

	UPROPERTY(BlueprintAssignable, Category = "OWD|Activities")
	FOWDOnCheckpointReached OnCheckpointReached;

private:
	void UpdateDriftTelemetry(float DeltaTime, AOWDVehiclePawn* Vehicle);
	void CompleteActiveActivity(bool bSuccess);

	FName ActiveActivityId = NAME_None;
	EOWDActivityType ActiveType = EOWDActivityType::None;
	TWeakObjectPtr<AOWDVehiclePawn> ActiveVehicle;

	int32 ExpectedCheckpointIndex = 0;
	int32 NumCheckpoints = 0;
	int32 CurrentLap = 1;
	int32 NumLaps = 1;
	int64 ActiveBaseReward = 0;

	float ElapsedSeconds = 0.0f;
	float PeakSpeedKmh = 0.0f;
	float CurrentDriftCombo = 0.0f;
	float TotalDriftScore = 0.0f;
	float DriftMultiplier = 1.0f;
	float DriftGraceTimer = 0.0f;
};
