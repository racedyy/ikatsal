#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "OWDInteractionInterface.generated.h"

USTRUCT(BlueprintType)
struct OWDCORE_API FOWDInteractionOption
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FName ActionId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FText DisplayLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	bool bEnabled = true;
};

UINTERFACE(MinimalAPI, Blueprintable)
class UOWDInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Implemented by any actor the player can interact with on foot or in a vehicle:
 * vehicles (enter seat, open door, open trunk), garages, buildings, doors, shops, NPCs.
 */
class OWDCORE_API IOWDInteractable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void GetInteractionOptions(AActor* Interactor, TArray<FOWDInteractionOption>& OutOptions) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	bool ExecuteInteraction(AActor* Interactor, FName ActionId);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	FVector GetInteractionPromptLocation() const;
};
