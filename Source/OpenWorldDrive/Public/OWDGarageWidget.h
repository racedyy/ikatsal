#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "OWDSaveGame.h"
#include "OWDVehicleDataAssets.h"
#include "OWDGarageWidget.generated.h"

class AOWDGarageStation;

/**
 * UMG Base Widget for the Forza-style Vehicle Customization Garage.
 * Subclass in Blueprint (WBP_GarageUI) to build the minimalist visual layout while C++ handles
 * ContentRegistry queries, live 3D previews, currency checks, and saving.
 */
UCLASS(Abstract, Blueprintable)
class OPENWORLDDRIVE_API UOWDGarageWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "OWD|UI|Garage")
	void BindToGarageStation(AOWDGarageStation* Station);

	UFUNCTION(BlueprintCallable, Category = "OWD|UI|Garage")
	TArray<UOWDVehiclePartDataAsset*> GetPartsForSlot(FGameplayTag SlotTag) const;

	UFUNCTION(BlueprintCallable, Category = "OWD|UI|Garage")
	bool PurchaseAndEquipPart(UOWDVehiclePartDataAsset* PartAsset);

	UFUNCTION(BlueprintCallable, Category = "OWD|UI|Garage")
	void ApplyPaint(FLinearColor PrimaryColor, FLinearColor SecondaryColor, EOWDPaintFinish Finish);

	UFUNCTION(BlueprintCallable, Category = "OWD|UI|Garage")
	void ApplyNeon(bool bEnabled, FLinearColor Color);

	UFUNCTION(BlueprintCallable, Category = "OWD|UI|Garage")
	void ApplyWindowTint(float Tint);

	UFUNCTION(BlueprintCallable, Category = "OWD|UI|Garage")
	void ApplyRideHeight(float OffsetCm);

	UFUNCTION(BlueprintCallable, Category = "OWD|UI|Garage")
	void SaveAndExitGarage();

protected:
	UPROPERTY(BlueprintReadOnly, Category = "OWD|UI|Garage")
	TWeakObjectPtr<AOWDGarageStation> ActiveStation;
};
