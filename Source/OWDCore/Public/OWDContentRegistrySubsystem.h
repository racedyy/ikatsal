#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/StreamableManager.h"
#include "OWDContentRegistrySubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOWDOnContentAssetsLoaded, const TArray<UObject*>&, LoadedAssets);

/**
 * Modular content discovery and async loading registry.
 * Automatically discovers any PrimaryDataAsset (vehicles, parts, clothing, hairstyles, accessories)
 * added to /Game/DataAssets or via GameFeature plugins without hardcoding lists.
 */
UCLASS()
class OWDCORE_API UOWDContentRegistrySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static const FPrimaryAssetType Type_VehicleDefinition;
	static const FPrimaryAssetType Type_VehiclePart;
	static const FPrimaryAssetType Type_CharacterItem;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "OWD|ContentRegistry")
	void RefreshRegistry();

	UFUNCTION(BlueprintPure, Category = "OWD|ContentRegistry")
	TArray<FPrimaryAssetId> GetAssetIdsByType(FPrimaryAssetType AssetType) const;

	UFUNCTION(BlueprintCallable, Category = "OWD|ContentRegistry")
	void LoadAssetsOfTypeAsync(FPrimaryAssetType AssetType, const FOWDOnContentAssetsLoaded& OnComplete);

	UFUNCTION(BlueprintCallable, Category = "OWD|ContentRegistry")
	UObject* LoadAssetSync(const FPrimaryAssetId& AssetId) const;

private:
	TMap<FPrimaryAssetType, TArray<FPrimaryAssetId>> CachedAssetIds;
};
