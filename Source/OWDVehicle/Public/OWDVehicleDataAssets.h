#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "OWDVehicleDataAssets.generated.h"

class AOWDVehiclePawn;

UENUM(BlueprintType)
enum class EOWDVehicleCategory : uint8
{
	Supercar,
	Sports,
	Drift,
	Sedan,
	SUV,
	OffRoad,
	Motorcycle,
	Utility
};

UENUM(BlueprintType)
enum class EOWDDrivetrainType : uint8
{
	RWD,
	FWD,
	AWD
};

USTRUCT(BlueprintType)
struct OWDVEHICLE_API FOWDVehiclePerformanceDelta
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Performance")
	float TorqueMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Performance")
	float MaxRPMBonus = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Performance")
	float BrakeTorqueMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Performance")
	float TireGripMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Performance")
	float SuspensionStiffnessMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Performance")
	float AeroDownforceDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Performance")
	float MassDeltaKg = 0.0f;
};

/**
 * Modular Vehicle Definition DataAsset.
 * Add new cars or motorcycles by creating a DataAsset in /Game/DataAssets/Vehicles or a GameFeature plugin.
 */
UCLASS(BlueprintType)
class OWDVEHICLE_API UOWDVehicleDefinitionDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FText Manufacturer;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	EOWDVehicleCategory Category = EOWDVehicleCategory::Sports;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FGameplayTag VehicleTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	int64 PurchasePrice = 75000;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Assets")
	TSoftClassPtr<AOWDVehiclePawn> VehicleClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Assets")
	TSoftObjectPtr<UTexture2D> Thumbnail;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseSpecs")
	EOWDDrivetrainType Drivetrain = EOWDDrivetrainType::RWD;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseSpecs")
	float BaseMassKg = 1450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseSpecs")
	float BasePeakTorqueNm = 550.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseSpecs")
	float BaseMaxRPM = 8200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseSpecs")
	float BaseDragCoefficient = 0.31f;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("VehicleDefinition"), GetFName());
	}
};

/**
 * Modular Vehicle Part / Upgrade DataAsset (bumpers, spoilers, rims, interior, engine, turbo, etc.).
 */
UCLASS(BlueprintType)
class OWDVEHICLE_API UOWDVehiclePartDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FGameplayTag SlotTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	int64 Price = 2500;

	// Empty container means universal part (e.g., rims, tires, turbo kits)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Compatibility")
	FGameplayTagContainer CompatibleVehicleTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TSoftObjectPtr<UStaticMesh> PartMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	FName AttachSocketName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TSoftObjectPtr<UMaterialInterface> OptionalMaterialOverride;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TSoftObjectPtr<UTexture2D> PreviewIcon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Performance")
	FOWDVehiclePerformanceDelta PerformanceDelta;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("VehiclePart"), GetFName());
	}
};
