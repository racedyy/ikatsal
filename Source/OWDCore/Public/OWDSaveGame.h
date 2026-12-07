#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "GameplayTagContainer.h"
#include "OWDSaveGame.generated.h"

UENUM(BlueprintType)
enum class EOWDPaintFinish : uint8
{
	Gloss UMETA(DisplayName = "Gloss"),
	Matte UMETA(DisplayName = "Matte"),
	Metallic UMETA(DisplayName = "Metallic"),
	Chrome UMETA(DisplayName = "Chrome")
};

USTRUCT(BlueprintType)
struct OWDCORE_API FOWDVehicleCustomizationSaveData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle")
	FPrimaryAssetId VehicleDefinitionId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle")
	FString CustomPlateText = TEXT("OWD-001");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Paint")
	FLinearColor PrimaryColor = FLinearColor(0.85f, 0.05f, 0.05f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Paint")
	FLinearColor SecondaryColor = FLinearColor(0.08f, 0.08f, 0.08f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Paint")
	EOWDPaintFinish PaintFinish = EOWDPaintFinish::Metallic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Paint")
	FName LiveryId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Appearance")
	bool bNeonEnabled = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Appearance")
	FLinearColor NeonColor = FLinearColor(0.0f, 0.8f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Appearance", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WindowTint = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Suspension", meta = (ClampMin = "-10.0", ClampMax = "10.0"))
	float RideHeightOffsetCm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Interior")
	FLinearColor InteriorPrimaryColor = FLinearColor(0.06f, 0.06f, 0.06f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Interior")
	FLinearColor InteriorAmbientLightColor = FLinearColor(1.0f, 0.45f, 0.1f, 1.0f);

	// Slot GameplayTag -> PrimaryAssetId of equipped UOWDVehiclePartDataAsset
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Parts")
	TMap<FGameplayTag, FPrimaryAssetId> EquippedParts;
};

USTRUCT(BlueprintType)
struct OWDCORE_API FOWDCharacterAppearanceSaveData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	FString CharacterName = TEXT("Driver");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	FName BaseBodyPresetId = TEXT("Default_Male");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Colors")
	FLinearColor SkinTone = FLinearColor(0.75f, 0.56f, 0.44f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Colors")
	FLinearColor HairColor = FLinearColor(0.10f, 0.07f, 0.05f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Colors")
	FLinearColor EyeColor = FLinearColor(0.18f, 0.35f, 0.55f, 1.0f);

	// MorphTargetName -> Value [-1.0, 1.0] for facial features and body proportions
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Morphs")
	TMap<FName, float> MorphTargets;

	// Slot GameplayTag -> PrimaryAssetId of equipped UOWDCharacterItemDataAsset
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Wardrobe")
	TMap<FGameplayTag, FPrimaryAssetId> EquippedItems;
};

UCLASS()
class OWDCORE_API UOWDSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player")
	FTransform PlayerWorldTransform;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player")
	int64 Currency = 50000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player")
	float WorldTimeHours = 10.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	FOWDCharacterAppearanceSaveData CharacterAppearance;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Garage")
	TArray<FOWDVehicleCustomizationSaveData> OwnedVehicles;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Garage")
	int32 ActiveVehicleIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	TArray<FPrimaryAssetId> UnlockedCharacterItems;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	TArray<FPrimaryAssetId> UnlockedVehicleParts;
};
