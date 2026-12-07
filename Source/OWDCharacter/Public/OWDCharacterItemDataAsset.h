#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "OWDCharacterItemDataAsset.generated.h"

/**
 * Modular Character Clothing, Hairstyle, and Accessory DataAsset (inZOI-style creator).
 * Add new outfits, shoes, hats, glasses, watches, or hairstyles by dropping a DataAsset
 * in /Game/DataAssets/CharacterItems or a GameFeature plugin.
 */
UCLASS(BlueprintType)
class OWDCHARACTER_API UOWDCharacterItemDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FGameplayTag SlotTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	int64 Price = 150;

	// Slots automatically hidden/unequipped when this item is worn (e.g. full helmet hides hat)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Compatibility")
	FGameplayTagContainer IncompatibleSlotTags;

	// Use SkeletalMesh for rigged clothing & hairstyles (synced via SetLeaderPoseComponent)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TSoftObjectPtr<USkeletalMesh> SkeletalMeshAsset;

	// Use StaticMesh + AttachSocketName for rigid accessories (glasses, watches, caps, jewelry)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TSoftObjectPtr<UStaticMesh> StaticMeshAsset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	FName AttachSocketName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TSoftObjectPtr<UMaterialInterface> OptionalMaterialOverride;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TSoftObjectPtr<UTexture2D> PreviewIcon;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("CharacterItem"), GetFName());
	}
};
