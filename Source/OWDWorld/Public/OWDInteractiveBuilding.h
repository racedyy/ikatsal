#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OWDInteractionInterface.h"
#include "OWDInteractiveBuilding.generated.h"

class UStaticMeshComponent;
class UBoxComponent;

UENUM(BlueprintType)
enum class EOWDBuildingType : uint8
{
	Garage,
	House,
	Apartment,
	ClothingStore,
	Dealership,
	Restaurant,
	GasStation,
	Workshop,
	GeneralShop
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOWDOnBuildingDoorToggled, AOWDInteractiveBuilding*, Building, bool, bDoorOpen);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOWDOnBuildingServiceTriggered, AOWDInteractiveBuilding*, Building, AActor*, Interactor);

/**
 * Enterable open-world building with interactive door, interior activation/streaming,
 * and service interaction hooks (clothing store, dealership, garage, house, gas station).
 */
UCLASS()
class OWDWORLD_API AOWDInteractiveBuilding : public AActor, public IOWDInteractable
{
	GENERATED_BODY()

public:
	AOWDInteractiveBuilding();

	virtual void Tick(float DeltaSeconds) override;

	virtual void GetInteractionOptions_Implementation(AActor* Interactor, TArray<FOWDInteractionOption>& OutOptions) const override;
	virtual bool ExecuteInteraction_Implementation(AActor* Interactor, FName ActionId) override;
	virtual FVector GetInteractionPromptLocation_Implementation() const override;

	UFUNCTION(BlueprintCallable, Category = "OWD|Building")
	void ToggleFrontDoor();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OWD|Building")
	EOWDBuildingType BuildingType = EOWDBuildingType::ClothingStore;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OWD|Building")
	FText BuildingDisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OWD|Building")
	float DoorOpenYawDegrees = 95.0f;

	UPROPERTY(BlueprintReadOnly, Category = "OWD|Building")
	bool bDoorOpen = false;

	UPROPERTY(BlueprintAssignable, Category = "OWD|Building")
	FOWDOnBuildingDoorToggled OnDoorToggled;

	UPROPERTY(BlueprintAssignable, Category = "OWD|Building")
	FOWDOnBuildingServiceTriggered OnServiceTriggered;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Building")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Building")
	TObjectPtr<UStaticMeshComponent> ExteriorMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Building")
	TObjectPtr<UStaticMeshComponent> InteriorMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Building")
	TObjectPtr<USceneComponent> DoorHinge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Building")
	TObjectPtr<UStaticMeshComponent> DoorMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Building")
	TObjectPtr<UBoxComponent> InteriorTrigger;

private:
	float CurrentDoorYaw = 0.0f;
};
