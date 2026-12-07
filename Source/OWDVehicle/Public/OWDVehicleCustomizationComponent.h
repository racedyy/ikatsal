#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "OWDSaveGame.h"
#include "OWDVehicleDataAssets.h"
#include "OWDVehicleCustomizationComponent.generated.h"

class UPointLightComponent;
class UChaosWheeledVehicleMovementComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOWDOnVehicleCustomizationChanged);

/**
 * Real-time 3D vehicle customization component:
 * Paint (Gloss/Matte/Metallic/Chrome), body parts, rims, interior trim,
 * underglow neons, window tint, ride height, and live Chaos performance recalculation.
 */
UCLASS(ClassGroup = (OWD), meta = (BlueprintSpawnableComponent))
class OWDVEHICLE_API UOWDVehicleCustomizationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UOWDVehicleCustomizationComponent();

	UFUNCTION(BlueprintCallable, Category = "OWD|VehicleCustomization")
	void ApplyCustomizationData(const FOWDVehicleCustomizationSaveData& Data);

	UFUNCTION(BlueprintPure, Category = "OWD|VehicleCustomization")
	const FOWDVehicleCustomizationSaveData& GetCustomizationData() const { return CurrentData; }

	UFUNCTION(BlueprintCallable, Category = "OWD|VehicleCustomization")
	void SetPaint(FLinearColor PrimaryColor, FLinearColor SecondaryColor, EOWDPaintFinish Finish);

	UFUNCTION(BlueprintCallable, Category = "OWD|VehicleCustomization")
	void SetNeonUnderglow(bool bEnabled, FLinearColor Color);

	UFUNCTION(BlueprintCallable, Category = "OWD|VehicleCustomization")
	void SetWindowTint(float TintAmount);

	UFUNCTION(BlueprintCallable, Category = "OWD|VehicleCustomization")
	void SetRideHeightOffset(float OffsetCm);

	UFUNCTION(BlueprintCallable, Category = "OWD|VehicleCustomization")
	void SetInteriorStyle(FLinearColor PrimaryColor, FLinearColor AmbientLightColor);

	UFUNCTION(BlueprintCallable, Category = "OWD|VehicleCustomization")
	bool EquipPart(UOWDVehiclePartDataAsset* PartAsset);

	UFUNCTION(BlueprintCallable, Category = "OWD|VehicleCustomization")
	void RemovePartFromSlot(FGameplayTag SlotTag);

	UFUNCTION(BlueprintCallable, Category = "OWD|VehicleCustomization")
	void RecalculatePerformance();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|VehicleCustomization|MaterialSlots")
	int32 BodyPaintMaterialIndex = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|VehicleCustomization|MaterialSlots")
	int32 WindowGlassMaterialIndex = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|VehicleCustomization|MaterialSlots")
	int32 InteriorMaterialIndex = 2;

	UPROPERTY(BlueprintAssignable, Category = "OWD|VehicleCustomization")
	FOWDOnVehicleCustomizationChanged OnCustomizationChanged;

protected:
	virtual void BeginPlay() override;

private:
	void EnsureDynamicMaterials();
	void UpdatePaintMaterials();
	void UpdateGlassMaterial();
	void UpdateInteriorMaterial();
	void UpdateNeonLights();

	UPROPERTY(VisibleAnywhere, Category = "OWD|VehicleCustomization")
	FOWDVehicleCustomizationSaveData CurrentData;

	UPROPERTY(Transient)
	TMap<FGameplayTag, TObjectPtr<UStaticMeshComponent>> AttachedPartMeshes;

	UPROPERTY(Transient)
	TMap<FGameplayTag, TObjectPtr<UOWDVehiclePartDataAsset>> LoadedPartAssets;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BodyPaintMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> WindowGlassMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> InteriorMID;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> NeonLights;

	float CachedBasePeakTorque = 0.0f;
	float CachedBaseMaxRPM = 0.0f;
	float CachedBaseDrag = 0.0f;
	bool bBaseStatsCaptured = false;
};
