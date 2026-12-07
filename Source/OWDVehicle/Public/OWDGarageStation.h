#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OWDInteractionInterface.h"
#include "OWDGarageStation.generated.h"

class UBoxComponent;
class USpringArmComponent;
class UCameraComponent;
class AOWDVehiclePawn;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOWDOnGarageSessionStateChanged, AOWDVehiclePawn*, ActiveVehicle);

/**
 * In-world interactive Garage / Tuning Workshop (Forza Horizon style).
 * Positions the vehicle on the bay pad, activates an orbit showcase camera,
 * and allows real-time 3D inspection and customization of every visual and performance slot.
 */
UCLASS()
class OWDVEHICLE_API AOWDGarageStation : public AActor, public IOWDInteractable
{
	GENERATED_BODY()

public:
	AOWDGarageStation();

	virtual void GetInteractionOptions_Implementation(AActor* Interactor, TArray<FOWDInteractionOption>& OutOptions) const override;
	virtual bool ExecuteInteraction_Implementation(AActor* Interactor, FName ActionId) override;
	virtual FVector GetInteractionPromptLocation_Implementation() const override;

	UFUNCTION(BlueprintCallable, Category = "OWD|Garage")
	bool EnterGarage(AOWDVehiclePawn* Vehicle, APlayerController* PlayerController);

	UFUNCTION(BlueprintCallable, Category = "OWD|Garage")
	void ExitGarage(APlayerController* PlayerController);

	UFUNCTION(BlueprintCallable, Category = "OWD|Garage")
	void OrbitCamera(float DeltaYaw, float DeltaPitch);

	UFUNCTION(BlueprintCallable, Category = "OWD|Garage")
	void ZoomCamera(float DeltaZoom);

	UFUNCTION(BlueprintPure, Category = "OWD|Garage")
	AOWDVehiclePawn* GetCurrentVehicle() const { return CurrentVehicle.Get(); }

	UPROPERTY(BlueprintAssignable, Category = "OWD|Garage")
	FOWDOnGarageSessionStateChanged OnGarageEntered;

	UPROPERTY(BlueprintAssignable, Category = "OWD|Garage")
	FOWDOnGarageSessionStateChanged OnGarageExited;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Garage")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Garage")
	TObjectPtr<UBoxComponent> BayTriggerVolume;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Garage")
	TObjectPtr<USceneComponent> VehicleBayAnchor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Garage")
	TObjectPtr<USpringArmComponent> ShowcaseSpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Garage")
	TObjectPtr<UCameraComponent> ShowcaseCamera;

private:
	UPROPERTY()
	TWeakObjectPtr<AOWDVehiclePawn> CurrentVehicle;
};
