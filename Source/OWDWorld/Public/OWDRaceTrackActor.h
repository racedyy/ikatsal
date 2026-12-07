#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OWDInteractionInterface.h"
#include "OWDActivitySubsystem.h"
#include "OWDRaceTrackActor.generated.h"

class UBoxComponent;
class USplineComponent;

/**
 * Placeable open-world activity trigger & checkpoint track (Circuit Race, Sprint, Drift Zone, or Speed Trap).
 * Players can drive up to the start gate and launch the event freely without a linear story lock.
 */
UCLASS()
class OWDWORLD_API AOWDRaceTrackActor : public AActor, public IOWDInteractable
{
	GENERATED_BODY()

public:
	AOWDRaceTrackActor();

	virtual void GetInteractionOptions_Implementation(AActor* Interactor, TArray<FOWDInteractionOption>& OutOptions) const override;
	virtual bool ExecuteInteraction_Implementation(AActor* Interactor, FName ActionId) override;
	virtual FVector GetInteractionPromptLocation_Implementation() const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OWD|Activity")
	FName ActivityId = TEXT("Downtown_Sprint_01");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OWD|Activity")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OWD|Activity")
	EOWDActivityType ActivityType = EOWDActivityType::SprintRace;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OWD|Activity")
	int32 TotalLaps = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OWD|Activity")
	float SpeedTrapTargetKmh = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OWD|Activity")
	int64 BaseReward = 5000;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OWD|Activity")
	TArray<FVector> CheckpointLocalOffsets;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleStartTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Activity")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Activity")
	TObjectPtr<UBoxComponent> StartGateTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Activity")
	TObjectPtr<USplineComponent> RouteSpline;
};
