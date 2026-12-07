#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OWDInteractionInterface.h"
#include "OWDVehicleDataAssets.h"
#include "OWDDealershipStation.generated.h"

class USpringArmComponent;
class UCameraComponent;
class AOWDVehiclePawn;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOWDOnDealershipVehicleSelected, UOWDVehicleDefinitionDataAsset*, SelectedVehicle);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOWDOnDealershipPurchaseResult, UOWDVehicleDefinitionDataAsset*, Vehicle, bool, bSuccess);

/**
 * In-world 3D Vehicle Dealership showroom.
 * Discovers all VehicleDefinition DataAssets via UOWDContentRegistrySubsystem,
 * spawns live 3D preview vehicles on a turntable, and handles purchasing & delivery.
 */
UCLASS()
class OWDVEHICLE_API AOWDDealershipStation : public AActor, public IOWDInteractable
{
	GENERATED_BODY()

public:
	AOWDDealershipStation();

	virtual void GetInteractionOptions_Implementation(AActor* Interactor, TArray<FOWDInteractionOption>& OutOptions) const override;
	virtual bool ExecuteInteraction_Implementation(AActor* Interactor, FName ActionId) override;
	virtual FVector GetInteractionPromptLocation_Implementation() const override;

	UFUNCTION(BlueprintCallable, Category = "OWD|Dealership")
	void OpenShowroom(APlayerController* PlayerController);

	UFUNCTION(BlueprintCallable, Category = "OWD|Dealership")
	void CloseShowroom(APlayerController* PlayerController);

	UFUNCTION(BlueprintCallable, Category = "OWD|Dealership")
	TArray<UOWDVehicleDefinitionDataAsset*> GetAvailableVehicles() const;

	UFUNCTION(BlueprintCallable, Category = "OWD|Dealership")
	void PreviewVehicle(UOWDVehicleDefinitionDataAsset* VehicleDef);

	UFUNCTION(BlueprintCallable, Category = "OWD|Dealership")
	bool PurchaseVehicle(UOWDVehicleDefinitionDataAsset* VehicleDef);

	UFUNCTION(BlueprintCallable, Category = "OWD|Dealership")
	void OrbitShowroomCamera(float DeltaYaw, float DeltaPitch);

	UPROPERTY(BlueprintAssignable, Category = "OWD|Dealership")
	FOWDOnDealershipVehicleSelected OnVehicleSelected;

	UPROPERTY(BlueprintAssignable, Category = "OWD|Dealership")
	FOWDOnDealershipPurchaseResult OnPurchaseResult;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Dealership")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Dealership")
	TObjectPtr<USceneComponent> TurntableAnchor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Dealership")
	TObjectPtr<USceneComponent> DeliverySpawnPoint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Dealership")
	TObjectPtr<USpringArmComponent> ShowroomSpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Dealership")
	TObjectPtr<UCameraComponent> ShowroomCamera;

private:
	UPROPERTY(Transient)
	TObjectPtr<AOWDVehiclePawn> SpawnedPreviewVehicle;

	TWeakObjectPtr<AActor> PreviousViewTarget;
};
