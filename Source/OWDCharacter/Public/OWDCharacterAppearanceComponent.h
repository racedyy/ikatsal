#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "OWDSaveGame.h"
#include "OWDCharacterItemDataAsset.h"
#include "OWDCharacterAppearanceComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOWDOnCharacterAppearanceChanged);

/**
 * Modular Character Appearance & Wardrobe Component.
 * Supports facial & body morph targets, skin/hair/eye color customization,
 * and free combination of modular skeletal clothing and socket-attached accessories.
 */
UCLASS(ClassGroup = (OWD), meta = (BlueprintSpawnableComponent))
class OWDCHARACTER_API UOWDCharacterAppearanceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UOWDCharacterAppearanceComponent();

	UFUNCTION(BlueprintCallable, Category = "OWD|CharacterAppearance")
	void ApplyAppearanceData(const FOWDCharacterAppearanceSaveData& Data);

	UFUNCTION(BlueprintPure, Category = "OWD|CharacterAppearance")
	const FOWDCharacterAppearanceSaveData& GetAppearanceData() const { return CurrentData; }

	UFUNCTION(BlueprintCallable, Category = "OWD|CharacterAppearance")
	void SetMorphTargetValue(FName MorphName, float Value);

	UFUNCTION(BlueprintCallable, Category = "OWD|CharacterAppearance")
	void SetSkinTone(FLinearColor Color);

	UFUNCTION(BlueprintCallable, Category = "OWD|CharacterAppearance")
	void SetHairColor(FLinearColor Color);

	UFUNCTION(BlueprintCallable, Category = "OWD|CharacterAppearance")
	void SetEyeColor(FLinearColor Color);

	UFUNCTION(BlueprintCallable, Category = "OWD|CharacterAppearance")
	bool EquipItem(UOWDCharacterItemDataAsset* ItemAsset);

	UFUNCTION(BlueprintCallable, Category = "OWD|CharacterAppearance")
	void UnequipSlot(FGameplayTag SlotTag);

	UPROPERTY(BlueprintAssignable, Category = "OWD|CharacterAppearance")
	FOWDOnCharacterAppearanceChanged OnAppearanceChanged;

protected:
	virtual void BeginPlay() override;

private:
	USkeletalMeshComponent* GetBaseCharacterMesh() const;
	void RefreshColors();

	UPROPERTY(VisibleAnywhere, Category = "OWD|CharacterAppearance")
	FOWDCharacterAppearanceSaveData CurrentData;

	UPROPERTY(Transient)
	TMap<FGameplayTag, TObjectPtr<USkeletalMeshComponent>> EquippedSkeletalMeshes;

	UPROPERTY(Transient)
	TMap<FGameplayTag, TObjectPtr<UStaticMeshComponent>> EquippedStaticMeshes;
};
