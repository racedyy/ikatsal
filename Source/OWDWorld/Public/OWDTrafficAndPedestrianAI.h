#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "AIController.h"
#include "OWDTrafficAndPedestrianAI.generated.h"

class USplineComponent;

UENUM(BlueprintType)
enum class EOWDTrafficSignalState : uint8
{
	Green,
	Yellow,
	Red
};

UENUM(BlueprintType)
enum class EOWDPedestrianState : uint8
{
	Walking,
	IdleChatting,
	CrossingStreet,
	ReactingToDanger
};

/**
 * Road lane spline for ambient traffic vehicles, with speed limit and traffic signal state.
 */
UCLASS()
class OWDWORLD_API AOWDTrafficSplineRoad : public AActor
{
	GENERATED_BODY()

public:
	AOWDTrafficSplineRoad();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Traffic")
	TObjectPtr<USplineComponent> LaneSpline;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OWD|Traffic")
	float SpeedLimitKmh = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OWD|Traffic")
	EOWDTrafficSignalState EndSignalState = EOWDTrafficSignalState::Green;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OWD|Traffic")
	TArray<TObjectPtr<AOWDTrafficSplineRoad>> NextConnectedLanes;
};

/**
 * AI Controller driving ambient Chaos traffic vehicles along splines,
 * respecting speed limits, red lights, and obstacles ahead.
 */
UCLASS()
class OWDWORLD_API AOWDTrafficAIController : public AAIController
{
	GENERATED_BODY()

public:
	AOWDTrafficAIController();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "OWD|Traffic")
	void AssignRoadSpline(AOWDTrafficSplineRoad* Road, float InitialDistance = 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OWD|Traffic", meta = (ClampMin = "0.7", ClampMax = "1.3"))
	float DriverAggressionFactor = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OWD|Traffic")
	float ObstacleCheckDistanceCm = 900.0f;

private:
	UPROPERTY(Transient)
	TWeakObjectPtr<AOWDTrafficSplineRoad> CurrentRoad;

	float DistanceAlongSpline = 0.0f;
};

/**
 * Ambient open-world Pedestrian NPC using NavMesh roaming with distance-based tick LOD.
 */
UCLASS()
class OWDWORLD_API AOWDPedestrianCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AOWDPedestrianCharacter();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "OWD|Pedestrian")
	void ReactToDanger(FVector DangerOrigin);

	UPROPERTY(BlueprintReadOnly, Category = "OWD|Pedestrian")
	EOWDPedestrianState CurrentState = EOWDPedestrianState::Walking;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OWD|Pedestrian")
	float WanderRadius = 2500.0f;

protected:
	virtual void BeginPlay() override;

private:
	void PickNextDestination();
	void UpdateDistanceLOD();

	float DecisionTimer = 0.0f;
	float LODCheckTimer = 0.0f;
};
